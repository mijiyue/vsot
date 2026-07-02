/**
 * @file securityMain.c
 * @brief security模块主处理函数
 * @author Candy 2018-12-05
 */

#include "outputApi.h"
#include "inputApi.h"
#include "noiseApi.h"
#include "keywordApi.h"
#include "securityApi.h"
#include "egsApi.h"
#include "securityConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "imCoreMain.h"
#include "imCallApi.h"
#include "imUtils.h"
#include "uString.h"
#include "configApi.h"
#include "uMap.h"
#include "pfmSms.h"
#include "cfmApi.h"
#include "cfmLineConfig.h"
#include "imDeviceApi.h"
#include "imCtiApi.h"
#include "nmApi.h"
#include "uEvent.h"
#include "uTimer.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "osaSem.h"
#include "coreKeyDefs.h"
#include "dsskeyCommon.h"
#include "cfmActionUrlVar.h"
#include "imDeviceApi.h"
#include "onvifServer.h"
#include "ctiApi.h"
#include "tamperApi.h"
#include "mqttApi.h"
#include "duressAlarmApi.h"


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#ifdef __LINUX_OS__
#include <sys/sysinfo.h>
#endif

#define IM_SECURITY_DTMF_LEN            (40)
#define IM_SECURITY_DTMF_INPUT_TIMEOUT  (1000) /*单位毫秒*/
#define IM_SECURITY_DTMF_CLEAR_TIMEOUT  (5000) /*单位毫秒*/
#define IM_SECURITY_SMS_MODULE_NAME      "vSotMsg"
#define IM_SECURITY_TASK_NAME            "imSecurityTask"
#define IM_SECURITY_TASK_PRIORITY        104
#define IM_SECURITY_TASK_STACK_SIZE      4*1024
#define IM_SECURITY_MSG_NUM_MAX          32
#define IM_SECURITY_DSSKEY_STR_LEN       16 
#define IM_SECURITY_MESSAGE_TRIGGER      "$trigger"
#define IM_SECURITY_MESSAGE_TRIGGER_NAME "$triggerName"
#define IM_SECURITY_MESSAGE_MAC          "$mac"
#define IM_SECURITY_MESSAGE_SPLIT        ';'

/**
 * @brief imSecurity收到的事件类型
 */
typedef enum
{
    IM_SECURITY_EVENT_TIMER = 0,    /*定时器超时*/
    IM_SECURITY_EVENT_INPUT,        /*输入口相关*/
    IM_SECURITY_EVENT_OUTPUT,       /*输出口相关*/
    IM_SECURITY_EVENT_TAMPER,       /*防拆相关*/
    IM_SECURITY_EVENT_NOISE,        /*喧哗报警相关*/
    IM_SECURITY_EVENT_KEYWORD,      /*关键字识别相关*/
    IM_SECURITY_EVENT_RING,         /*收到Ring状态变化的事件*/
    IM_SECURITY_EVENT_SMS,          /*收到短消息*/
    IM_SECURITY_EVENT_DTMF,         /*收到DTMF*/
    IM_SECURITY_EVENT_URI,          /*收到ActiveUri*/
    IM_SECURITY_EVENT_CALL,         /*收到通话状态变化的事件*/
    IM_SECURITY_EVENT_ATE_START,    /*ate 开始*/
    IM_SECURITY_EVENT_ATE_EXIT,     /*ate 退出*/
    IM_SECURITY_EVENT_DSSKEY,       /*收到Dsskey键*/
    IM_SECURITY_EVENT_EGS,          /*收到门禁事件*/
    IM_SECURITY_EVENT_VMD,          /*收到移动侦测事件*/
    IM_SECURITY_EVENT_ONVIF,        /*收到ONVIF事件*/
    IM_SECURITY_EVENT_DURESS_ALARM, /*收到胁迫报警事件*/
    IM_SECURITY_EVENT_LINEREG_STATE,/*收到line线注册的事件*/
    IM_SECURITY_EVENT_LINEREG_CONFIG, /*收到输出口line线配置发生改变事件*/
    IM_SECURITY_EVENT_BTKEY,        /*收到bt蓝牙按键*/
    IM_SECURITY_EVENT_SMART_HOME_RELAY, /*智能家居触发输出口*/
}imSecurityEventType_e;

/**
 * @brief 定时器的类型
 */
typedef enum
{
    IM_SECURITY_TIMER_INPUT = 0,   /*输入口定时器*/
    IM_SECURITY_TIMER_DTMF,
    IM_SECURITY_TIMER_OUTPUT_RESET,  /*输出口复位*/
    IM_SECURITY_TIMER_CLEAR, /*清dtmfBuf*/
    IM_SECURITY_TIMER_HANGUP, /*挂机*/
    IM_SECURITY_TIMER_NOISE_AlARM, /*喧哗报警时长*/
    IM_SECURITY_TIMER_NOISE_DECTION, /*喧哗报警间隔*/
    IM_SECURITY_TIMER_KEYWORD_ALARM, /*关键字识别报警时长*/
    IM_SECURITY_TIMER_KEYWORD_DECTION, /*关键字识别间隔*/
}imSecurityTimerType_e;


/**
 * @brief 输入口状态变化的相关信息
 */
typedef struct
{
    int32_t index;  /*发生变化的输入口编号，从0开始*/
    imInputStatus_e state;
    
}imInputChangedEvent_t;

/**
 * @brief 输出口状态变化的相关信息
 */
typedef struct
{
    int32_t index;  /*发生变化的输出口编号，从0开始*/
    imOutputStatus_e state;
    
}imOutputChangedEvent_t;

/**
 * @brief 防拆状态变化的相关信息
 */
typedef struct
{
    imTamperStatus_e state;
    
}imTamperChangedEvent_t;

/**
 * @brief 喧哗报警的相关信息
 */
typedef struct
{
    noiseStatusType_e status;      //喧哗报警状态
}imNoiseReceivedEvent_t;

/**
 * @brief 关键字识别的相关信息
 */
typedef struct
{
    int32_t keywordAlertType;
}imKeywordReceivedEvent_t;

/**
 * @brief Ring状态变化的相关信息
 */
typedef struct
{
    int32_t state;      //当前是否有Ring在播
}imRingReceivedEvent_t;

/**
 * @brief 输出口状态变化的相关信息
 */
typedef struct
{
    int32_t index;  /*发生变化的输出口编号，从0开始*/
    outputTriggerMode_e mode;
    
}imOutputResetEvent_t;

/**
 * @brief 定时器超时
 */
typedef struct
{
    uint32_t timerId;
    imSecurityTimerType_e type;  /*定时器的类型*/
    union
    {
        imOutputResetEvent_t outputReset;  /*输出口复位*/
        int32_t noiseRingStatus;            /*报警铃声状态*/
    }u;
    
}imSecurityTimerEvent_t;

/**
 * @brief DTMF事件信息
 */
typedef struct
{
    char dtmf;
    
}imSecurityDtmfEvent_t;

/**
 * @brief callChanged事件信息
 */
typedef struct
{
    cfmCallState_e state;
    int32_t chan;
    
}imSecurityCallEvent_t;

/**
 * @brief activeUri事件信息
 */
typedef struct
{
    char content[IM_SECURITY_SMS_LEN];
    
}imSecurityUriEvent_t;

/**
 * @brief dsskey事件信息
 */
typedef struct
{
    char dsskeyStr[IM_SECURITY_DSSKEY_STR_LEN];
    
}imSecurityDsskeyEvent_t;

/**
 * @brief btkey事件信息
 */
typedef struct
{
    char btkeyStr[IM_SECURITY_DSSKEY_STR_LEN];
}imSecurityBtkeyEvent_t;

typedef struct
{
    imSmartHomeRelayInfo_t relayInfo;
}imSecuritySmartHomeRelayEvent_t;

typedef struct
{
    int32_t on;
    egsRelayOpenInfo_t *info;
}imSecurityEgsEvent_t;

typedef struct
{
    int32_t value;        /*距离*/
}imSecurityVMDEvent_t;

/**
 * @brief imSecurity接收事件的参数定义 
 */
typedef struct
{
    imSecurityEventType_e event;   /*imSecurity收到的事件类型*/

    union
    {
        imInputChangedEvent_t inputChanged;    /*输入口状态变化*/
        imOutputChangedEvent_t outputChanged;  /*输出口状态变化*/
        imTamperChangedEvent_t tamperChanged;  /*防拆状态变化*/
        imNoiseReceivedEvent_t noiseReceived;  /*收到喧哗事件*/
        imKeywordReceivedEvent_t keywordReceived;  /*收到关键字事件*/
        imRingReceivedEvent_t ringChanged;     /*RING状态发生变化*/
        imSecurityTimerEvent_t timerExpire;    /*定时器超时*/
        imSecuritySmsEvent_t smsReceived;      /*收到短消息事件*/
        imSecurityUriEvent_t uriReceived;      /*收到active uri事件*/
        imSecurityDtmfEvent_t dtmfReceived;    /*收到DTMF事件*/
        imSecurityCallEvent_t callChanged;     /*通话状态发生变化*/
        imSecurityDsskeyEvent_t dsskeyReceived;/*收到dsskey事件*/
        imSecurityEgsEvent_t egsReceived;      /*收到egs模块事件*/
        imSecurityVMDEvent_t vmdReceived;      /*收到移动侦测事件*/
        imSecurityOnvifEvent_t onvifReceived;      /*收到onvif事件*/
        imSecurityLineRegState_t  lineRegState;     /*收到sip注册事件*/
        imOutputLineRegConfigEvent_t outputLineConfig;  /*收到line线配置发生改变事件*/
        imSecurityBtkeyEvent_t btkeyReceived;  /*收到bt蓝牙按键事件*/
        imSecuritySmartHomeRelayEvent_t smartHomeRelay; /*智能家居触发输出口*/
    }u;
    
}imSecurityMsg_t;

typedef struct
{   
    uint32_t dtmfUpdateTimerId;
    uint32_t dtmfClearTimerId;
    int32_t curChan;
    cfmCallState_e curState;
    int32_t inputStatus[INPUT_NUMS_MAX];
    int32_t outputStatus[OUTPUT_NUMS_MAX];
    int32_t tamperStatus;
    char dtmfBuf[IM_SECURITY_DTMF_LEN];
    int32_t vmdStatus;
    uint32_t vmdTimerId;
    uint32_t vmdRingTimerId;
    bool_t vmdFirstDetected;
}imSecutityContext_t;


/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
STATIC status_t imSecurityMsgSend(imSecurityMsg_t *msg);
STATIC status_t imSecurityDtmfClearTimeoutProcess();
STATIC status_t imSecurityAteStartedProcess();
STATIC status_t imSecurityAteExitProcess();
STATIC status_t imSecurityVmdWindowTimeOutProcess();

STATIC char *imsecurityLogName = "vsot.security.main";
STATIC bool_t gsecurityInitialized = FALSE;
STATIC MSG_Q_ID gImSecurityMsgQ = NULL;
STATIC imSecutityContext_t gSecutityContext;
STATIC int32_t gSystemIsStarted = 0;

STATIC uMapString_t imSecutityCallStateMap2String[] =
{
    {CALL_STATE_IDLE,         "IDLE"},
    {CALL_STATE_INCOMING,     "INCOMING"},
    {CALL_STATE_PREDIAL,      "DIALING"},
    {CALL_STATE_DIALING,      "DIALING"},
    {CALL_STATE_TRYING,       "TRYING"},
    {CALL_STATE_ALERTING,     "ALERTING"},
    {CALL_STATE_RING,         "RINGING"},
    {CALL_STATE_TALKING,      "TALKING"},
    {CALL_STATE_HOLDING,      "HOLDING"},
    {CALL_STATE_HELD,         "HELD"},
    {CALL_STATE_TRANSFERRING, "TRANSFERRING"},
    {CALL_STATE_ENDING,       "ENDING"},
    {-1, ""}, 
};

status_t imSecurityNoiseAlarmeIntervalTimeOutInform()
{
    imSecurityMsg_t msg;

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SECURITY_TIMER_NOISE_DECTION;
 
    imSecurityMsgSend(&msg);

    return OK;
}

status_t imSecurityNoiseAlarmRingToneTimeOutInform(int32_t status)
{
    imSecurityMsg_t msg;
    
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SECURITY_TIMER_NOISE_AlARM;
    msg.u.timerExpire.u.noiseRingStatus = status;

    imSecurityMsgSend(&msg);

    return OK;
}

status_t imSecurityKeywordRingToneTimeOutInform()
{
    imSecurityMsg_t msg;

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SECURITY_TIMER_KEYWORD_ALARM;

    imSecurityMsgSend(&msg);
    return OK;
}

status_t imSecurityKeywordAlarmIntervalTimeOutInform()
{
    imSecurityMsg_t msg;

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SECURITY_TIMER_KEYWORD_DECTION;

    imSecurityMsgSend(&msg);
    return OK;
}

status_t imSecurityOutputResetTimeOutInform(int32_t index, outputTriggerMode_e mode)
{
    imSecurityMsg_t msg;

    if (0>index || index>=outputConfigGetOutputNums())
    {
        vSotDebug(imsecurityLogName, "index=[%d] error\n", index);
        return ERROR;
    }
    
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SECURITY_TIMER_OUTPUT_RESET;
    msg.u.timerExpire.u.outputReset.index = index;
    msg.u.timerExpire.u.outputReset.mode = mode;
    
    imSecurityMsgSend(&msg);

    return OK;
}

status_t imSecurityOutputHangupTimeOutInform()
{
    imSecurityMsg_t msg;

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SECURITY_TIMER_HANGUP;
    
    imSecurityMsgSend(&msg);

    return OK;
}

status_t imSecurityOutputLineConfigChangeProcess(imOutputLineRegConfigEvent_t info)
{
    imSecurityMsg_t msg;

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_LINEREG_CONFIG;
    msg.u.outputLineConfig.index = info.index;
    msg.u.outputLineConfig.enableSipLineChanged = info.enableSipLineChanged;
    msg.u.outputLineConfig.sipLineChanged = info.sipLineChanged;
    msg.u.outputLineConfig.waitingTimeChanged = info.waitingTimeChanged;
    msg.u.outputLineConfig.resetCodeChanged = info.resetCodeChanged;

    imSecurityMsgSend(&msg);

    return OK;
}

bool_t imSecurityCheckRingNameIsValid(char *ringName)
{
    if (NULL==ringName || 0==strlen(ringName))
    {
        return FALSE;
    }

    if (0==strcmp(ringName, "0"))
    {
        return FALSE;
    }

    if (0==strcasecmp(ringName, "None"))
    {
        return FALSE;
    }
    
    if (0==strcasecmp(ringName, "Default"))
    {
        return FALSE;
    }

    return TRUE;
}

status_t imSecuritySmsSendRequest(char *prefix, int32_t line, char *number, char *portStr)
{
    int32_t chan = 0;
    char value[SECURITY_MSG_CONFIG_LEN];
    char message[IM_SECURITY_SMS_LEN];
    struct in_addr addr;
    char userStr[40];
    char macStr[40];
    char ipStr[40];
    char desStr[64];
    char triggerName[INPUT_DEVICE_NAME_LEN];
    int32_t index = 0;
    char *ptr = NULL;
    char portStrSms[40];

    if (NULL == prefix)
    {
        memset(value, 0, sizeof(value));
        configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ALARM_MESSAGE, value, sizeof(value));

        if (portStr && strstr(value, IM_SECURITY_MESSAGE_TRIGGER_NAME))
        {
            ptr = uStrCaseStr(portStr, "Input");
            if(ptr && strlen(ptr) > strlen("Input"))
            {
                ptr += strlen("Input");
                index = atoi(ptr);
                if(index > sysInfoGetInputNums() - sysInfoGetAlarmInputNums())//报警输入
                {
                    snprintf(portStrSms, sizeof(portStrSms), "Alarm Input%d", index-sysInfoGetInputNums() + sysInfoGetAlarmInputNums());
                }
                else
                {
                    snprintf(portStrSms, sizeof(portStrSms), "%s", portStr);
                }
                memset(triggerName, 0, sizeof(triggerName));
                inputConfigGetInputDeviceName(index-1, triggerName, sizeof(triggerName));
                uStrReplaceKey(value, sizeof(value), IM_SECURITY_MESSAGE_TRIGGER_NAME, triggerName);
            }
            else
            {
                snprintf(portStrSms, sizeof(portStrSms), "%s", portStr);
                uStrReplaceKey(value, sizeof(value), IM_SECURITY_MESSAGE_TRIGGER_NAME, portStr);
            }
        }
        else if (NULL == portStr)
        {
            uStrReplaceKey(value, sizeof(value), IM_SECURITY_MESSAGE_TRIGGER_NAME, "Name"); 
        }

        if (portStrSms && strstr(value, IM_SECURITY_MESSAGE_TRIGGER))
        {
            uStrReplaceKey(value, sizeof(value), IM_SECURITY_MESSAGE_TRIGGER, portStrSms);
        }

        if (NULL != strstr(value, IM_SECURITY_MESSAGE_MAC))
        {
            memset(macStr, 0, sizeof(macStr));
            nmGetMacAddress(macStr, NM_MAC_ADDR_CHAR_WITH_COLON);
            uStrReplaceKey(value, sizeof(value), IM_SECURITY_MESSAGE_MAC, macStr);
        }
        
        chan = imCallCallInfoGetCurrentChan();
        memset(message, 0, sizeof(message));
        cfmActionUrlVarReplace(value, IM_SECURITY_MESSAGE_SPLIT, message, sizeof(message)-1, chan, cfmFirstVaildLineGet(), NULL, FALSE, NULL);       
    }
    else
    {
        /* 防拆报警指令保持原状，客户有需求再改 */
        memset(ipStr, 0, sizeof(ipStr));
        memset(&addr, 0, sizeof(struct in_addr));
        addr.s_addr = nmGetActiveIp(NULL);
        snprintf(ipStr, sizeof(ipStr), "%s", inet_ntoa(addr));

        memset(macStr, 0, sizeof(macStr));
        nmGetMacAddress(macStr, NM_MAC_ADDR_CHAR_WITH_COLON);

        memset(desStr, 0, sizeof(desStr));
        configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DESCRIPTION, desStr, sizeof(desStr));

        memset(userStr, 0, sizeof(userStr));
        cfmLineConfigGetRegisterNumber(cfmFirstVaildLineGet(), userStr, sizeof(userStr));

        memset(triggerName, 0, sizeof(triggerName));
        inputConfigGetInputDeviceName(index, triggerName, sizeof(triggerName));

        memset(message, 0, sizeof(message));
        snprintf(message, sizeof(message), "%s:Description=%s;SIP User=%s;Mac=%s;IP=%s,Name=%s",
                prefix, desStr, userStr, macStr, ipStr, triggerName);
    }

    vSotInfo(imsecurityLogName, "message=[%s]\n", message);
    
    return pfmSmsSendRequest(0, line, number, message);
    
}

STATIC status_t imSecurityContentClearProcess()
{
    gSecutityContext.curChan = -1;
    gSecutityContext.curState = CALL_STATE_IDLE;
    
    memset(gSecutityContext.dtmfBuf, 0, sizeof(gSecutityContext.dtmfBuf));
    
    if (gSecutityContext.dtmfClearTimerId > 0)
    {
        uTimerDel(gSecutityContext.dtmfClearTimerId);
        gSecutityContext.dtmfClearTimerId = 0;
    }

    if (gSecutityContext.dtmfUpdateTimerId > 0)
    {
        uTimerDel(gSecutityContext.dtmfUpdateTimerId);
        gSecutityContext.dtmfUpdateTimerId = 0;
    }

    /*通话结束把DTMF触发的事件复位*/
    imSecurityOutputResetByCallProcess();

    return OK;
    
}

STATIC status_t imSecurityDtmfUpdateTimeOutInform()
{
    imSecurityMsg_t msg;

    gSecutityContext.dtmfUpdateTimerId = 0;
    
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SECURITY_TIMER_DTMF;
    
    imSecurityMsgSend(&msg);

    return OK;
}

STATIC status_t imSecurityDtmfClearTimeOutInform()
{
    imSecurityMsg_t msg;

    gSecutityContext.dtmfClearTimerId = 0;
    
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SECURITY_TIMER_CLEAR;
    
    imSecurityMsgSend(&msg);

    return OK;
}

STATIC status_t imSecurityDtmfUpdateProcess(char dtmf)
{
    int32_t inputLen = 0;

    if (gSecutityContext.dtmfClearTimerId > 0)
    {
        uTimerDel(gSecutityContext.dtmfClearTimerId);
        gSecutityContext.dtmfClearTimerId = 0;
    }

    inputLen = strlen(gSecutityContext.dtmfBuf);
    if ('#' == dtmf && inputLen > 0)
    {
        /*收到#立即匹配，并清空dtmfBuf*/
        imSecurityOutputTriggerByDtmfProcess(gSecutityContext.dtmfBuf);
        imSecurityDtmfClearTimeoutProcess();
    }
    else
    {
        if (inputLen >= (sizeof(gSecutityContext.dtmfBuf)-1))
        {
            memset(gSecutityContext.dtmfBuf, 0, sizeof(gSecutityContext.dtmfBuf));
            inputLen = 0;
        }
        
        gSecutityContext.dtmfBuf[inputLen] = dtmf;
        gSecutityContext.dtmfBuf[inputLen+1] = '\0';

        if (gSecutityContext.dtmfUpdateTimerId <= 0)
        {
            gSecutityContext.dtmfUpdateTimerId = uTimerAdd((void*)imSecurityDtmfUpdateTimeOutInform, 
                NULL, IM_SECURITY_DTMF_INPUT_TIMEOUT);
        }
        else
        {
            uTimerRefresh(gSecutityContext.dtmfUpdateTimerId, IM_SECURITY_DTMF_INPUT_TIMEOUT);
        }
    }

    return OK;
    
}

STATIC status_t imSecurityDtmfClearTimeoutProcess()
{
    memset(gSecutityContext.dtmfBuf, 0, sizeof(gSecutityContext.dtmfBuf));
    if (gSecutityContext.dtmfClearTimerId > 0)
    {
        uTimerDel(gSecutityContext.dtmfClearTimerId);
    }
    gSecutityContext.dtmfClearTimerId = 0;

    if (gSecutityContext.dtmfUpdateTimerId > 0)
    {
        uTimerDel(gSecutityContext.dtmfUpdateTimerId);
    }
    gSecutityContext.dtmfUpdateTimerId = 0;
    
    return OK;
}

STATIC status_t imSecurityDtmfUpdateTimeOutProcess()
{
    bool_t dtmfMatch = FALSE;
    
    dtmfMatch = imSecurityOutputTriggerByDtmfProcess(gSecutityContext.dtmfBuf);
    if (FALSE==dtmfMatch)
    {
        /*没匹配到5秒之后清空dtmfBuf*/
        if (gSecutityContext.dtmfClearTimerId > 0)
        {
            uTimerRefresh(gSecutityContext.dtmfClearTimerId, IM_SECURITY_DTMF_CLEAR_TIMEOUT);
        }
        else
        {
            gSecutityContext.dtmfClearTimerId = uTimerAdd((void*)imSecurityDtmfClearTimeOutInform, 
                NULL, IM_SECURITY_DTMF_CLEAR_TIMEOUT);
        }
    }
    else
    {
        /*匹配到就立刻清空dtmfBuf*/
        imSecurityDtmfClearTimeoutProcess();
    }

    return OK;
    
}

STATIC status_t imSecurityTimerExpireProcess(imSecurityTimerEvent_t *expire)
{
    imSecurityTimerType_e type = 0;

    if (NULL == expire)
    {
        return ERROR;
    }

    vSotInfo(imsecurityLogName, "timer type=[%d]\n", expire->type);

    type = expire->type;
    if (IM_SECURITY_TIMER_DTMF == type)
    {
        imSecurityDtmfUpdateTimeOutProcess();
    }
    else if (IM_SECURITY_TIMER_OUTPUT_RESET == type)
    {
        imSecurityOutputResetProcess(expire->u.outputReset.index, expire->u.outputReset.mode);
    }
    else if (IM_SECURITY_TIMER_CLEAR == type)
    {
        imSecurityDtmfClearTimeoutProcess();
    }
    else if (IM_SECURITY_TIMER_HANGUP == type)
    {
        imSecurityOutputHangupProcess();
    }
    else if(IM_SECURITY_TIMER_NOISE_AlARM == type)
    {
        imSecurityNoiseAlarmTimeOutProcess(expire->u.noiseRingStatus);
    }
    else if(IM_SECURITY_TIMER_NOISE_DECTION == type)
    {
        imSecurityNoiseAlarmIntervalTimeOutProcess();
    }
    else if(IM_SECURITY_TIMER_KEYWORD_ALARM == type)
    {
        imSecurityKeywordAlarmTimeOutProcess();
    }
    else if(IM_SECURITY_TIMER_KEYWORD_DECTION == type)
    {
        imSecurityKeywordAlarmIntervalTimeOutProcess();
    }

    return OK;
}

STATIC status_t imSecurityVmdTriggerSendSms()
{
    char number[E164_LEN_MAX];
    int32_t line = 0;

    memset(number, 0, sizeof(number));
    securityConfigGetServerAddr(number, sizeof(number));
    if (0==strlen(number))
    {
        vSotDebug(imsecurityLogName, "addr not enable\n");
        return OK;
    }

    if (-1 == imNumberIsIp(number))
    {
        line = cfmFirstVaildLineGet();
    }
    else
    {
        line = 0;
    }
    
    return imSecuritySmsSendRequest(NULL, line, number, "vmd");
    
}

STATIC status_t imSecurityVmdRingToneTimeOutProcess()
{
    imRingToneStop(IM_TONE_VMD_TRIGGER);
    gSecutityContext.vmdRingTimerId = 0;

    return OK;
}

STATIC status_t imSecurityVmdWindowTimeOutProcess()
{
    int32_t status = 0;

    gSecutityContext.vmdTimerId = 0;
    gSecutityContext.vmdStatus = 0;
    gSecutityContext.vmdFirstDetected = FALSE;

    uEventRaise(IM_SECURITY_VMD_TRIGGER, &status, sizeof(int32_t));
    return OK;
}

STATIC status_t imSecurityVmdTriggerProcess()
{
    vCoreKey_e key = KEY_DSSKEY;
    char ringName[40];
    int32_t keyIndex = 0;
    int32_t timeOut = 0;
    int32_t status = 1;

    gSecutityContext.vmdStatus = 1;
    vSotDebug(imsecurityLogName, "start\n");

    if (TRUE==securityConfigCheckVdmActionWithSms())
    {
        imSecurityVmdTriggerSendSms();
    }

    keyIndex = securityConfigCheckVdmActionWithDsskey();
    if (keyIndex > 0)
    {
        dmKeyGenerateJob(key+keyIndex);
    }

    uEventRaise(IM_SECURITY_VMD_TRIGGER, &status, sizeof(int32_t));

    memset(ringName, 0, sizeof(ringName));
    securityConfigGetVmdRingName(ringName, sizeof(ringName));
    if (TRUE == imSecurityCheckRingNameIsValid(ringName))
    {
        timeOut = securityConfigGetRingToneDuration();
        if (gSecutityContext.vmdRingTimerId <= 0)
        {
            gSecutityContext.vmdRingTimerId = uTimerAddSec((void*)imSecurityVmdRingToneTimeOutProcess, NULL, timeOut);
            imRingTonePlay(IM_TONE_VMD_TRIGGER, ringName, NULL);
        }
        else
        {
            /*已经在播了，先停掉，播自己的*/
            imRingToneStop(IM_TONE_VMD_TRIGGER);
            imRingTonePlay(IM_TONE_VMD_TRIGGER, ringName, NULL);
            uTimerRefreshSec(gSecutityContext.vmdRingTimerId, timeOut);
        }
    }
    
}

STATIC status_t imSecurityVmdResetProcess()
{
    int32_t status = 0;

    gSecutityContext.vmdStatus = 0;
    vSotDebug(imsecurityLogName, "start\n");
    
    uEventRaise(IM_SECURITY_VMD_TRIGGER, &status, sizeof(int32_t));
}

STATIC status_t imSecurityVmdProcess(imSecurityVMDEvent_t *event)
{
    int32_t dur = 0;

    if (NULL == event)
    {
        return ERROR;
    }

    dur = securityConfigGetVdmDur();

    vSotDebug(imsecurityLogName, "vmdStatus=[%d],value=[%d],callState=[%d]\n", gSecutityContext.vmdStatus, event->value, gSecutityContext.curState);

    if (event->value > 0 && CALL_STATE_IDLE == gSecutityContext.curState)
    {

        /* 已在本窗口触发过 → 静默期，忽略 */
        if (gSecutityContext.vmdStatus)
        {
            vSotDebug(imsecurityLogName, "in silence, do nothing\n");
            return OK;
        }

        if (dur > 0)
        {
            if (!gSecutityContext.vmdTimerId)
            {
                // 开启一个检测窗口
                gSecutityContext.vmdFirstDetected = FALSE;
                gSecutityContext.vmdTimerId = uTimerAddSec(imSecurityVmdWindowTimeOutProcess, NULL, dur);
                vSotDebug(imsecurityLogName, "window started, dur=%ds\n", dur);
            }

            if (dur <= 3)
            {
                // 短窗口（1~3 秒）：一检测到移动就立即触发 */
                gSecutityContext.vmdFirstDetected = TRUE;
                imSecurityVmdTriggerProcess();
            }
            else
            {
                // 长窗口（>3 秒）：需首次检测 + 最后 3 秒内再次检测才触发 
                int32_t remain = uTimerRemainGet(gSecutityContext.vmdTimerId);

                if (!gSecutityContext.vmdFirstDetected)
                {
                    gSecutityContext.vmdFirstDetected = TRUE;
                }
                else if (remain <= 3000)
                {
                    imSecurityVmdTriggerProcess();
                }
            }
        }
        else
        {
            // dur == 0：每次检测到移动就触发，触发后立即复位等待下一次 
            imSecurityVmdTriggerProcess();
            gSecutityContext.vmdStatus = 0;
        }
    }
    else
    {

        if (CALL_STATE_IDLE != gSecutityContext.curState)
        {
            // 通话中：取消检测窗口，复位报警
            if (gSecutityContext.vmdTimerId > 0)
            {
                uTimerDel(gSecutityContext.vmdTimerId);
                gSecutityContext.vmdTimerId = 0;
                gSecutityContext.vmdFirstDetected = FALSE;
            }
            if (gSecutityContext.vmdStatus)
            {
                imSecurityVmdResetProcess();
            }
        }
        else if (0 >= event->value && 0 == dur)
        {
            // 旧模式（dur=0）：离开范围即复位
            if (gSecutityContext.vmdStatus)
            {
                imSecurityVmdResetProcess();
            }
        }
        // 窗口模式（dur>0）+ 离开范围：不操作，让窗口继续
    }


    return OK;
}

STATIC char *imSecurityEventToString(imSecurityEventType_e event)
{    
    switch(event)
    {
        case IM_SECURITY_EVENT_TIMER:  return "timer";
        case IM_SECURITY_EVENT_INPUT:  return "input";
        case IM_SECURITY_EVENT_OUTPUT: return "output";
        case IM_SECURITY_EVENT_TAMPER: return "tamper";
        case IM_SECURITY_EVENT_SMS:    return "sms";
        case IM_SECURITY_EVENT_URI:    return "active uri";
        case IM_SECURITY_EVENT_DTMF:   return "dtmf";
        case IM_SECURITY_EVENT_CALL:   return "call";
        case IM_SECURITY_EVENT_ATE_EXIT:   return "ate exit";
        case IM_SECURITY_EVENT_ATE_START:  return "ate start";
        case IM_SECURITY_EVENT_DSSKEY: return "dsskey";
        case IM_SECURITY_EVENT_EGS:    return "egs";
        case IM_SECURITY_EVENT_VMD:    return "vmd";
        case IM_SECURITY_EVENT_ONVIF:    return "onvif";
        case IM_SECURITY_EVENT_BTKEY: return "btkey";
        case IM_SECURITY_EVENT_SMART_HOME_RELAY: return "smart home relay";
        default:  return "invalid event";
    }
}

STATIC void imSecurityTaskCenter()
{
    cfmCallState_e state = CALL_STATE_IDLE;
    int32_t curChan = 0;
    imSecurityMsg_t msg;
    
    /*等系统启动之后再执行*/
    while(0==gSystemIsStarted)
    {
        taskDelay(100);
    }

    /*等系统启动完全*/
    taskDelay(300);
    
    while (TRUE)
    {
        memset(&msg, 0, sizeof(imSecurityMsg_t));
        
        msgQReceive(gImSecurityMsgQ, (char *)&msg, sizeof(imSecurityMsg_t), WAIT_FOREVER);

        vSotDebug(imsecurityLogName, "receive msg type=[%s]\n", imSecurityEventToString(msg.event));
        
        if (IM_SECURITY_EVENT_INPUT == msg.event)
        {
            imSecurityInputStateChangedProcess(msg.u.inputChanged.state, msg.u.inputChanged.index);
        }
        else if (IM_SECURITY_EVENT_OUTPUT == msg.event)
        {
            imSecurityOutputStateChangedProcess(msg.u.outputChanged.state, msg.u.outputChanged.index);
        }
        else if (IM_SECURITY_EVENT_TAMPER == msg.event)
        {
            imSecurityTamperStateChangedProcess(msg.u.tamperChanged.state);
        }
        else if (IM_SECURITY_EVENT_NOISE == msg.event)
        {
            imSecurityNoiseAlarmStateChangedProcess(msg.u.noiseReceived.status);
        }
        else if (IM_SECURITY_EVENT_KEYWORD == msg.event)
        {
            imSecurityKeywordStateChangedProcess(msg.u.keywordReceived.keywordAlertType);
        }
        else if (IM_SECURITY_EVENT_RING == msg.event)
        {
            int32_t status = 0;
            
            state = msg.u.ringChanged.state;
            if(state)
            {
                imSecurityNoiseAlarmStopWork();
            }
            else
            {
                imSecurityNoiseAlarmStartWork();
            }
        }
        else if (IM_SECURITY_EVENT_TIMER == msg.event)
        {
            imSecurityTimerExpireProcess(&msg.u.timerExpire);
        }
        else if (IM_SECURITY_EVENT_SMS == msg.event)
        {   
            /*检查是否是输出口的短消息事件*/
            imSecurityOutputTriggerBySmsProcess(msg.u.smsReceived);

            /*检查是否是防拆的短消息事件*/
            imSecurityTamperResetBySmsProcess(msg.u.smsReceived.content);
        }
        else if (IM_SECURITY_EVENT_URI == msg.event)
        {
            imSecurityOutputTriggerByUriProcess(msg.u.uriReceived.content);
            imSecurityTamperResetByUriProcess(msg.u.uriReceived.content);
        }
        else if (IM_SECURITY_EVENT_CALL == msg.event)
        {
            char *strState = NULL;
            cfmCallState_e state = 0;
            int32_t chan = 0;

            state = msg.u.callChanged.state;
            if (state == gSecutityContext.curState)
            {
                vSotDebug(imsecurityLogName, "curState=[%d] not changed", state);
                continue;
            }

            vSotInfo(imsecurityLogName, "curState=[%d]  new state=[%d]", gSecutityContext.curState, state);
            
            gSecutityContext.curState = state;

            /*检查是否需要输出口触发*/
            //strState = uMapStringById(imSecutityCallStateMap2String, state);
            imSecurityOutputTriggerByCallProcess(msg.u.callChanged.chan, state);

            if (CALL_STATE_IDLE == state)
            {
                imSecurityNoiseAlarmStartWork();
                imSecurityContentClearProcess();
                imSecurityKeywordStartWork();
            }
            else
            {
                imSecurityNoiseAlarmStopWork();
                imSecurityKeywordStopWork();
            }
            
        }
        else if (IM_SECURITY_EVENT_DTMF == msg.event)
        {
            imSecurityDtmfUpdateProcess(msg.u.dtmfReceived.dtmf);
        }
        else if (IM_SECURITY_EVENT_ATE_START == msg.event)
        {
            imSecurityAteStartedProcess();
        }
        else if (IM_SECURITY_EVENT_ATE_EXIT == msg.event)
        {
            imSecurityAteExitProcess();
        }
        else if (IM_SECURITY_EVENT_DSSKEY == msg.event)
        {   
            imSecurityOutputTriggerByDsskeyProcess(msg.u.dsskeyReceived.dsskeyStr);
        }
        else if (IM_SECURITY_EVENT_BTKEY == msg.event)
        {
            imSecurityOutputTriggerByBtkeyProcess(msg.u.btkeyReceived.btkeyStr);
        }
        else if (IM_SECURITY_EVENT_EGS == msg.event)
        {            
            imSecurityOutputTriggerByEgsProcess(msg.u.egsReceived.on, msg.u.egsReceived.info);
            if (msg.u.egsReceived.info)
            {
                uFree(msg.u.egsReceived.info);
            }
        }
        else if (IM_SECURITY_EVENT_VMD == msg.event)
        {            
            imSecurityVmdProcess(&msg.u.vmdReceived);
        }
        else if(IM_SECURITY_EVENT_ONVIF == msg.event)
        {
            imSecurityOutputTriggerByOnvifProcess(msg.u.onvifReceived);
        }
        else if(IM_SECURITY_EVENT_DURESS_ALARM == msg.event)
        {
            imSecurityDuressAlarmTriggerProcess();
        }
        else if (IM_SECURITY_EVENT_LINEREG_STATE == msg.event)
        {
            imSecurityOutputTriggerByLineRegProcess(msg.u.lineRegState);
        }
        else if (IM_SECURITY_EVENT_LINEREG_CONFIG == msg.event)
        {
            imSecurityOutputTriggerByLineConfigChangeProcess(msg.u.outputLineConfig);
        }
        else if (IM_SECURITY_EVENT_SMART_HOME_RELAY == msg.event)
        {
            imSecurityOutputTriggerBySmartHomeProcess(msg.u.smartHomeRelay.relayInfo.relayNo,
                msg.u.smartHomeRelay.relayInfo.action);
        }
        else
        {
            vSotInfo(imsecurityLogName, "event error");
        }
        
    }
}

/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
STATIC status_t imSecurityMsgSend(imSecurityMsg_t *msg)
{
    if (!gImSecurityMsgQ)
    {
        vSotWarn(imsecurityLogName, "msgQ is Null.\n");
        return ERROR;
    }

    return msgQSend(gImSecurityMsgQ, (char *)msg, sizeof(imSecurityMsg_t), NO_WAIT, MSG_PRI_NORMAL);
}

STATIC int32_t imSecuritySysStartProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imSecurityOutputStatusInit();
    
    gSystemIsStarted = 1;
    vSotDebug(imsecurityLogName, "phone start");

    return 0;
}

STATIC int32_t imSecurityInputStateChangedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    dmInputRaiseInfo_t *inputInfo = NULL;
    imSecurityMsg_t msg;
    inputInfo = (dmInputRaiseInfo_t *)eventParam;

    if (NULL == inputInfo)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return -1;
    }

    if (0>=inputInfo->index || inputInfo->index>inputConfigGetInputNums())
    {
        vSotDebug(imsecurityLogName, "index=[%d] error\n", inputInfo->index);
        return -1;
    }

    imAlarmMode_e inputAlarmMode = securityConfigGetInputAlarmMode();//是否支持布防模式
    if(IM_ALARM_MODE_NONE == inputAlarmMode)
    {
        if (0==inputConfigGetInputEnable(inputInfo->index-1))
        {
            vSotWarn(imsecurityLogName, "input[%d] not enable\n", inputInfo->index-1);
            return 0;
        }
    }else
    {
        int index = sysInfoGetInputNums() - sysInfoGetAlarmInputNums();
        if(inputInfo->index == index)
        {
            if (0==inputConfigGetInputEnable(inputInfo->index-1))
            {
                vSotWarn(imsecurityLogName, "input[%d] not enable\n", inputInfo->index-1);
                return 0;
            }
        }else
        {
            char itemName[40] = {0};
            char inputList[40] = {0};
            imAlarmStatus_e inputAlarmJudge = 0;
            snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, inputInfo->index, CONFIG_VSOT_INPUT_DEVICE_ALARM);
            inputAlarmJudge = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName);
            if(IM_ALARM_ENABLE != inputAlarmJudge)//非24H都检查是否使能
            {
                if (0 == inputModuleConfigGetInputEnable(inputAlarmMode, inputInfo->index-index-1))
                {
                    vSotWarn(imsecurityLogName, "input[%d] not enable\n", inputInfo->index-index-1);
                    return 0;
                }

                if(imSecurityArmedDelayHdl(inputAlarmMode, inputInfo->index-index-1) == ERROR)
                {
                    vSotWarn(imsecurityLogName, "input[%d] alarm delay not effect\n", inputInfo->index-index-1);
                    return 0;
                }

            }
        }
    }

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_INPUT;
    msg.u.inputChanged.state = inputInfo->inputStatus;
    msg.u.inputChanged.index = inputInfo->index-1;

    imSecurityMsgSend(&msg);

    vSotDebug(imsecurityLogName, "input index=[%d], state=[%d]", inputInfo->index, inputInfo->inputStatus);

    return 0;
    
}

STATIC int32_t imSecurityOutputStateChangedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    dmOutputRaiseInfo_t *outputInfo = NULL;
    imSecurityMsg_t msg;

    outputInfo = (dmOutputRaiseInfo_t *)eventParam;
    if (NULL == outputInfo)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return -1;
    }

    if (0>=outputInfo->index || outputInfo->index>outputConfigGetOutputNums())
    {
        vSotDebug(imsecurityLogName, "index=[%d] error\n", outputInfo->index);
        return -1;
    }

    if (0==outputConfigGetOutputEnable(outputInfo->index-1))
    {
        vSotWarn(imsecurityLogName, "output[%d] not enable\n", outputInfo->index-1);
        return 0;
    }

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_OUTPUT;
    msg.u.outputChanged.state = outputInfo->outputStatus;
    msg.u.outputChanged.index = outputInfo->index-1;

    imSecurityMsgSend(&msg);

    vSotDebug(imsecurityLogName, "output index=[%d], state=[%d]", outputInfo->index, outputInfo->outputStatus);

    return 0;
}

STATIC int32_t imSecurityTamperStateChangedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    dmTamperRaiseInfo_t *tamperInfo = NULL;
    imSecurityMsg_t msg;

    tamperInfo = (dmTamperRaiseInfo_t *)eventParam;
    if (NULL == tamperInfo)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return -1;
    }

    if (0 == tamperConfigGetTamperEnable())
    {
        //vSotDebug(imsecurityLogName, "tamper not enable, state=[%d]", tamperInfo->tamperStatus);
        return 0;
    }

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TAMPER;
    msg.u.tamperChanged.state = tamperInfo->tamperStatus;

    imSecurityMsgSend(&msg);

    vSotInfo(imsecurityLogName, "tamper status=[%d]", tamperInfo->tamperStatus);

    return 0;
}

STATIC int32_t imSecurityNoiseAlarmStateChangedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imSecurityMsg_t msg;
    int32_t state = 0;

    if (NULL == eventParam)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return -1;
    }
    state = *eventParam;

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_NOISE;
    msg.u.noiseReceived.status = state;

    imSecurityMsgSend(&msg);

    return 0;
}

STATIC int32_t imSecurityKeywordStateChangedCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    imSecurityMsg_t msg;
    dmKeywordRaiseInfo_t *KeywordInfo = NULL;

    if (NULL == eventParam)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return -1;
    }
    KeywordInfo = (dmKeywordRaiseInfo_t *)eventParam;

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_KEYWORD;
    msg.u.keywordReceived.keywordAlertType = KeywordInfo->keywordAlertType;

    imSecurityMsgSend(&msg);

    return 0;
}

STATIC int32_t imSecurityRingStateChangedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imSecurityMsg_t msg;
    int32_t state = 0;

    if(NULL == eventParam)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return ERROR;
    }

    state = *eventParam;
    
    msg.event = IM_SECURITY_EVENT_RING;
    msg.u.ringChanged.state = state;

    imSecurityMsgSend(&msg);

    vSotDebug(imsecurityLogName, "ring now is =[%s]", state?"start":"end");

    return 0;
}

STATIC int32_t imSecuritySmsReceivedCb(int32_t line, char *number, char *name, char *message)
{
    imSecurityMsg_t msg;
    
    if (NULL==message || 0==strlen(message))
    {
        vSotWarn(imsecurityLogName, "message invalid\n");
        return -1;
    }

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_SMS;
    msg.u.smsReceived.line = line;
    uStrSafeCopy(msg.u.smsReceived.content, sizeof(msg.u.smsReceived.content), message);
    uStrSafeCopy(msg.u.smsReceived.number, sizeof(msg.u.smsReceived.number), number);

    imSecurityMsgSend(&msg);
    
    vSotDebug(imsecurityLogName, "sms number=[%s], line=[%d], name=[%s], message=[%s]\n", 
        NULL==number?"":number, line, NULL==name?"":name, message);

    return 0;
}


STATIC status_t imSecurityActiveUriReceivedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    char *content = NULL;
    imSecurityMsg_t msg;

    content = (char *)eventParam;
    if (NULL==content || 0==strlen(content))
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return ERROR;
    }

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_URI;
    uStrSafeCopy(msg.u.uriReceived.content, sizeof(msg.u.uriReceived.content), content);

    imSecurityMsgSend(&msg);

    vSotDebug(imsecurityLogName, "uri content=[%s]", content);

    return OK;
}

STATIC status_t imSecurityOnvifReceivedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imSecurityMsg_t msg;
    onvifRelayStatusInfo_t *info = NULL;

    info = (onvifRelayStatusInfo_t *)eventParam;
    if (NULL == info)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return -1;
    }

    memset(&msg, 0, sizeof(imSecurityMsg_t));

    msg.event = IM_SECURITY_EVENT_ONVIF;
    msg.u.onvifReceived.relayIndex = info->relayIndex;
    msg.u.onvifReceived.relayStatus = info->relayStatus;
    imSecurityMsgSend(&msg);

    return OK;
}

STATIC int32_t imSecurityDuressAlarmReceivedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imSecurityMsg_t msg;

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_DURESS_ALARM;

    imSecurityMsgSend(&msg);

    return 0;
}

STATIC status_t imSecurityDsskeyReceivedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    char *dsskeyStr = NULL;
    int32_t num = 0, dsskeyNum = 0, funcNum = 0;
    imSecurityMsg_t msg;
    int32_t wirelessNum = 0;

    dsskeyStr = (char *)eventParam;
    if (NULL==dsskeyStr || 0==strlen(dsskeyStr))
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return ERROR;
    }

    num = dsskeySoftDsskeyGetNums();
    funcNum = configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_FUNCKEY_NUMS);
    wirelessNum = configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_WIRELESS_KEY_NUMS);
    dsskeyNum = atoi (dsskeyStr);
    if (dsskeyNum >= KEY_SOFTDSS_1 && dsskeyNum < (KEY_SOFTDSS_1 + num))
    {
        memset(&msg, 0, sizeof(imSecurityMsg_t));
        msg.event = IM_SECURITY_EVENT_DSSKEY;
        sprintf(dsskeyStr, "dsskey%d", (dsskeyNum - KEY_SOFTDSS_1 + 1));
    }
    else if (dsskeyNum >= KEY_WIRELESS && dsskeyNum < (KEY_WIRELESS + wirelessNum))
    {
        memset(&msg, 0, sizeof(imSecurityMsg_t));
        msg.event = IM_SECURITY_EVENT_DSSKEY;
        sprintf(dsskeyStr, "wirelesskey%d", (dsskeyNum - KEY_WIRELESS + 1));
    }
    else if (dsskeyNum >= KEY_DSSKEY_1 && dsskeyNum < (KEY_DSSKEY_1 + funcNum))
    {
        memset(&msg, 0, sizeof(imSecurityMsg_t));
        msg.event = IM_SECURITY_EVENT_DSSKEY;
        sprintf(dsskeyStr, "dsskey%d", (dsskeyNum - KEY_DSSKEY_1 + 1));
    }
    else
    {
        vSotDebug(imsecurityLogName, "key is not dsskey/wirelesskey");
        return ERROR;
    }
    
    uStrSafeCopy(msg.u.dsskeyReceived.dsskeyStr, sizeof(msg.u.dsskeyReceived.dsskeyStr), dsskeyStr);
    vSotInfo(imsecurityLogName, "dsskeyStr=[%s]", dsskeyStr);
    
    imSecurityMsgSend(&msg);

    return OK;
}

STATIC status_t imSecuritySmartHomeRelayReceivedCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    imSecurityMsg_t msg;
    imSmartHomeRelayInfo_t *relayInfo = NULL;

    if (NULL == eventParam || paramSize < sizeof(imSmartHomeRelayInfo_t))
    {
        return ERROR;
    }

    relayInfo = (imSmartHomeRelayInfo_t *)eventParam;
    if (relayInfo->relayNo <= 0)
    {
        return ERROR;
    }

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_SMART_HOME_RELAY;
    msg.u.smartHomeRelay.relayInfo = *relayInfo;
    imSecurityMsgSend(&msg);

    return OK;
}

STATIC status_t imSecurityBtkeyReceivedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    char *dsskeyStr = NULL;
    imSecurityMsg_t msg;

    dsskeyStr = (char *)eventParam;
    if (NULL==dsskeyStr || 0==strlen(dsskeyStr))
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return ERROR;
    }
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_BTKEY;

    uStrSafeCopy(msg.u.btkeyReceived.btkeyStr, sizeof(msg.u.btkeyReceived.btkeyStr), dsskeyStr);
    vSotInfo(imsecurityLogName, "btkeyStr=[%s]", msg.u.btkeyReceived.btkeyStr);

    imSecurityMsgSend(&msg);

    return OK;
}

STATIC int32_t imSecurityDtmfReceivedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imDtmfInfo_t *info = NULL;
    imSecurityMsg_t msg;

    info = (imDtmfInfo_t *)eventParam;
    if (NULL == info)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return -1;
    }

    if (info->curChan != info->chan)
    {
        /*只处理当前路的DTMF*/
        vSotDebug(imsecurityLogName, "curChan[%d]!=dtmfChan[%d]", info->curChan, info->chan);
        return -1;
    }

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_DTMF;
    msg.u.dtmfReceived.dtmf = info->dtmf;

    imSecurityMsgSend(&msg);

    vSotDebug(imsecurityLogName, "dtmf=[%c]", info->dtmf);

    return 0;
}

STATIC int32_t imSecurityCallStateChangedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imCallInfo_t *info = NULL;
    imSecurityMsg_t msg;

    info = (imCallInfo_t *)eventParam;
    if (NULL == info)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return -1;
    }
    
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_CALL;
    msg.u.callChanged.state = info->currentState;
    msg.u.callChanged.chan = info->currentChan;
    imSecurityMsgSend(&msg);

    vSotDebug(imsecurityLogName, "current state=[%d]", info->currentState);

    return 0;
}

STATIC status_t imSecurityEgsOpenCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imSecurityMsg_t msg;
    egsRelayOpenInfo_t *info = NULL;
    int on,ret;

    info = (egsRelayOpenInfo_t *)eventParam;
    if (NULL == info)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return ERROR;
    }
            
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_EGS;
    msg.u.egsReceived.on = 1;
    msg.u.egsReceived.info = malloc(sizeof(egsRelayOpenInfo_t));
    if (NULL == msg.u.egsReceived.info)
    {
        vSotError(imsecurityLogName, "malloc error\n");
        return ERROR;
    }
    memcpy(msg.u.egsReceived.info, info, sizeof(egsRelayOpenInfo_t));
    
    ret = imSecurityMsgSend(&msg);
    if (ret == ERROR)
    {
        vSotError(imsecurityLogName, "send error\n");
        uFree(msg.u.egsReceived.info);
    }

    return ret;
}

STATIC status_t imSecurityEgsCloseCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imSecurityMsg_t msg;
    egsRelayOpenInfo_t *info = NULL;
    int on,ret;

    info = (egsRelayOpenInfo_t *)eventParam;
    if (NULL == info)
    {
        vSotWarn(imsecurityLogName, "param invalid\n");
        return ERROR;
    }
            
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_EGS;
    msg.u.egsReceived.on = 0;
    msg.u.egsReceived.info = malloc(sizeof(egsRelayOpenInfo_t));
    if (NULL == msg.u.egsReceived.info)
    {
        vSotError(imsecurityLogName, "malloc error\n");
        return ERROR;
    }
    memcpy(msg.u.egsReceived.info, info, sizeof(egsRelayOpenInfo_t));
    
    ret = imSecurityMsgSend(&msg);
    if (ret == ERROR)
    {
        vSotError(imsecurityLogName, "send error\n");
        uFree(msg.u.egsReceived.info);
    }

    return ret;
}



/**
 * @brief ate start process
 */
STATIC status_t imSecurityAteStartedProcess()
{
    return OK;
}

STATIC int32_t imSecurityAteStartEventCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imSecurityMsg_t msg;
    
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_ATE_START;
    
    imSecurityMsgSend(&msg);

    vSotDebug(imsecurityLogName, "ate start !");

    return 0;
}

/**
 * @brief ate exit process
 */
STATIC status_t imSecurityAteExitProcess()
{
    imSecurityOutputResetByAte();
    
    return OK;
}

STATIC int32_t imSecurityAteExitEventCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imSecurityMsg_t msg;
    
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_ATE_EXIT;
    
    imSecurityMsgSend(&msg);

    vSotDebug(imsecurityLogName, "ate exit !");

    return 0;
}

STATIC int32_t imSecurityVmdCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imSecurityMsg_t msg = {0};
    int32_t distance = 0;
    int32_t vmdRange = 0;
    if (NULL == eventParam)
    {
        vSotError(imsecurityLogName, "Invalid event param\n");
        return -1;
    }

    distance = *(int32_t *)eventParam;
    vmdRange = securityConfigGetEnableVdm(); // 实际是 range

    msg.event = IM_SECURITY_EVENT_VMD;

    if (distance > 0 && vmdRange > 0 && distance <= vmdRange) //距离范围内报警
    {
        msg.u.vmdReceived.value = 1;
    }
    else
    {
        msg.u.vmdReceived.value = 0; //范围外复位
    }

    imSecurityMsgSend(&msg);

    return 0;
}

int32_t imSecurityVmdOffCb()
{
    int32_t value = 0;
    imSecurityMsg_t msg;

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_VMD;
    msg.u.vmdReceived.value = 0;

    imSecurityMsgSend(&msg);

    return 0;
}


STATIC status_t infoInputDeviceNumber(char *dotName, char *buf, int32_t size)
{
    if (buf)
    {
        configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_NUMS, buf, size);
        return OK;
    }

    return ERROR;
}

STATIC status_t infoInputDeviceState(char *dotName, char *buf, int32_t size)
{
    int32_t i =0;
    int32_t num = 0;
    int32_t inputNums = 0;
    char inPutNum[5] = {0};
    imInputStatus_e inputStatue = -1;

    if (NULL == buf || NULL == dotName)
    {
        return ERROR;
    }

    inputNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_NUMS);
    
    for(i=0; i<=inputNums; i++)
    {
        sprintf(inPutNum, "%d", i);
        if (NULL != uStrCaseStr(dotName, inPutNum))
        {
            num = atoi(inPutNum);
        }
    }
    
    //inputStatue = imDeviceInputStatusGet(num);
    inputStatue = imSecurityInputStateGet(num-1);
    
    switch (inputStatue)
    {
        case IM_INPUT_STATE_LOW:
        {
            uStrSafeCopy(buf, size, "close");
            break;
        }
        case IM_INPUT_STATE_HIGH:
        {
            uStrSafeCopy(buf, size, "open");
            break;
        }
        default:
        {
            uStrSafeCopy(buf, size, "fail");
            break;
        }
     }
    return OK;
}

STATIC status_t infoOutputDeviceNumber(char *dotName, char *buf, int32_t size)
{
    if (buf)
    {
        configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_OUTPUT_NUMS, buf, size);
        return OK;
    }
    
    return ERROR;
}

STATIC status_t infoOutputDeviceState(char *dotName, char *buf, int32_t size)
{
    int32_t i =0;
    int32_t num = 0; 
    int32_t outputNums = 0;
    char outPutNum[5] = {0};
    imOutputStatus_e outputStatue = -1;

    outputNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_OUTPUT_NUMS);
    
    for(i=0; i<=outputNums; i++)
    {
        sprintf(outPutNum, "%d", i);
        if (NULL != uStrCaseStr(dotName, outPutNum))
        {
            num = atoi(outPutNum);
        }
    }
    //outputStatue = imDeviceOutputStatusGet(num);
    outputStatue = imSecurityOutputStateGet(num-1);

    switch (outputStatue)
    {
        case IM_OUTPUT_STATE_LOW:
        {
            uStrSafeCopy(buf, size, "inactive");
            break;
        }
        case IM_OUTPUT_STATE_HIGH:
        {
            uStrSafeCopy(buf, size, "active");
            break;
        }
        default:
        {
            uStrSafeCopy(buf, size, "fail");
            break;
        }
     }
    return OK;
}

STATIC status_t infoTamperDeviceState(char *dotName, char *buf, int32_t size)
{
    imTamperStatus_e tamperState = -1;

    //tamperState = imDeviceTamperStatusGet();
    tamperState = imSecurityTamperStateGet();
    switch (tamperState)
    {
        case IM_TAMPER_STATE_OFF:
        {
            uStrSafeCopy(buf, size, "close");
            break;
        }
        case IM_TAMPER_STATE_ON:
        {
            uStrSafeCopy(buf, size, "open");
            break;
        }
        default:
        {
            uStrSafeCopy(buf, size, "fail");
            break;
        }
    }
    return OK;
}

STATIC activeUriErr_e imSecurityActiveUriProcess(char* message)
{
    activeUriErr_e ret = ACTIVE_URI_OK;

    if (NULL == message || 0 == strlen(message))
    {
        return ACTIVE_URI_FORMATING_ERROR;
    }

    if (0 == strncmp(message, IM_SECURITY_OUTPUT_URI_PREFIX, strlen(IM_SECURITY_OUTPUT_URI_PREFIX)))
    {
        if (ERROR == imSecurityOutputTriggerByUriProcess(message))
        {
            ret = ACTIVE_URI_EXECUTION_FAIL;
        }
    }
    else if (0 == strncmp(message, IM_SECURITY_TAMPER_URI_PREFIX, strlen(IM_SECURITY_TAMPER_URI_PREFIX)))
    {
        if (ERROR == imSecurityTamperResetByUriProcess(message))
        {
            ret = ACTIVE_URI_EXECUTION_FAIL;
        }
    }
    else
    {
        ret = ACTIVE_URI_FORMATING_ERROR;
    }

    return ret;
}

STATIC int32_t imSecurityPfmEventProcessCb(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    pfmEventChanged_t *pfmEvent = NULL;
    imSecurityMsg_t msg;
    
    pfmEvent = (pfmEventChanged_t*)eventParam;
    if (NULL == pfmEvent)
    {
        vSotDebug(imsecurityLogName, "param invalid\n");
        return -1;
    }

    vSotInfo(imsecurityLogName, "pfmEvent=[%d]\n", pfmEvent->type);
    
    if (PFM_LINE_REG_STATE == pfmEvent->type)
    {
        memset(&msg, 0, sizeof(imSecurityMsg_t));
        msg.event = IM_SECURITY_EVENT_LINEREG_STATE;
        msg.u.lineRegState.line = pfmEvent->u.lineReg.line;
        msg.u.lineRegState.state = pfmEvent->u.lineReg.state;

        imSecurityMsgSend(&msg);
    }

    return OK;
}

STATIC bool_t securityEquipmentCapabilityInit(void)
{
    ulist_t *capabilityList = NULL;
    equipmentSkill_t *capabilityDate = NULL;
    equipmentSkill_t *capabilityDoorPhone = NULL;
    equipmentSkill_t *screenDate = NULL;
    bool_t ret = FALSE;
    int16_t supportScreen = 0;

    capabilityList = uListInit(FALSE);
    capabilityDate = (equipmentSkill_t *)uMalloc(sizeof(equipmentSkill_t));
    if (capabilityDate)
    {
        capabilityDate->version = 1;
        capabilityDate->support = TRUE;
        capabilityDate->name = uStrGetCopy("diagnosis");
        uListAppend(capabilityList, (addr_t)capabilityDate);
    }
    else
    {
        vSotDebug(imsecurityLogName, "diagnosis uMalloc error\n");
    }

    capabilityDoorPhone = (equipmentSkill_t *)uMalloc(sizeof(equipmentSkill_t));
    if (capabilityDoorPhone)
    {
        capabilityDoorPhone->version = 1;
        capabilityDoorPhone->support = TRUE;
        capabilityDoorPhone->name = uStrGetCopy("doorphone");
        uListAppend(capabilityList, (addr_t)capabilityDoorPhone);
    }
    else
    {
        vSotDebug(imsecurityLogName, "doorphone uMalloc error\n");
    }
    
    supportScreen = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SCREEN);
    if (1 == supportScreen)
    {
        screenDate = (equipmentSkill_t *)uMalloc(sizeof(equipmentSkill_t));
        if (screenDate)
        {
            screenDate->version = 1;
            screenDate->support = TRUE;
            screenDate->name = uStrGetCopy("screen");
            uListAppend(capabilityList, (addr_t)screenDate);
        }
        else
        {
            vSotDebug(imsecurityLogName, "screen uMalloc error\n");
        }

    }

    ret = equipmentCapabilityRegister(capabilityList);

    if (capabilityDate)
    {
        uFree(capabilityDate->name);
        capabilityDate->name = NULL;
        uFree(capabilityDate);
        capabilityDate = NULL;
    }

    if (capabilityDoorPhone)
    {
        uFree(capabilityDoorPhone->name);
        capabilityDoorPhone->name=  NULL;
        uFree(capabilityDoorPhone);
        capabilityDoorPhone = NULL;
    }

    if (screenDate && 1 == supportScreen)
    {
        uFree(screenDate->name);
        screenDate->name = NULL;
        uFree(screenDate);
        screenDate = NULL;
    }
    
    uListUninit(capabilityList);

    return ret;
}


/**
 * @brief security输入输出等口的状态获取
 * @param void
 * @param OK/ERROR
 */
status_t securityStateInit()
{
    infoNcRegister("info.io.input.$N", infoInputDeviceNumber);
    infoNcRegister("info.io.input.$N.Status", infoInputDeviceState);
    infoNcRegister("info.io.output.$N", infoOutputDeviceNumber);
    infoNcRegister("info.io.output.$N.Status", infoOutputDeviceState);
    infoNcRegister("info.io.TamperStatus", infoTamperDeviceState);
    
    return OK;
}


/**
 * @brief 布防模式改变通知接口
 * @param void
 * @param OK/ERROR
 */
status_t securityAlarmZoneChangeProcess(imAlarmMode_e mode)
{
    #ifdef __MQTT_SUPPORT__
    mqttClientAlarmZoneChangeSend(mode);
    #endif
    return OK;
}

STATIC char *securityModeToString(imAlarmMode_e mode)
{
    switch(mode)
    {
        case IM_ALARM_MODE_NONE:        return "None";
        case IM_ALARM_MODE_DISARMED:    return "Disarm";
        case IM_ALARM_MODE_HOME:        return "Home";
        case IM_ALARM_MODE_AWAY:        return "Away";
        case IM_ALARM_MODE_NIGHT:       return "Night";
        default:                        return "invalid Mode";
    }
}

/**
 * @brief security模块的布防模式改变后触发url处理函数
 * @param mode 布防模式
 * @param OK/ERROR
 */
status_t securityActionUrlTriggerProcess(imAlarmMode_e mode)
{
    char url[IM_EXTRA_DATA_LEN] = {0};
    char modeStr[16] = {0};
    status_t ret = ERROR;

    ret = configItemValueGetWithLen(CONFIG_MODULE_CTI, "", CONFIG_CTI_ALARM_MODE_URL, url, sizeof(url));
    vSotInfo(imsecurityLogName, "%s: get alarm url = %s", __FUNCTION__, url);
    
    if (ret != OK)
    {
        vSotError(imsecurityLogName, "%s:get action url failed", __FUNCTION__);
        return ERROR;
    }

    if ('\0' != url[0])
    {
        if (strstr(url, "$mode") != NULL)
        {
            snprintf(modeStr, sizeof(modeStr), "%s", securityModeToString(mode));
            uStrReplaceKey(url, sizeof(url), "$mode", modeStr);
        }
        else
        {
            vSotError(imsecurityLogName, "%s: action url does not contain $mode, url = %s", __FUNCTION__, url);
            return ERROR;
        }
        /* 执行url */
        ctiActionUrlWithoutParseMsgSend(url);
        return OK;
    }
    else
    {
        vSotError(imsecurityLogName, "%s: action url not set, url = %s", __FUNCTION__, url);
        return ERROR;
    }
}

/**
 * @brief security模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleInit()
{
    int32_t securityNums = 0;
    int32_t isSupportKeyword = 0;
    
    if (TRUE == gsecurityInitialized)
    {
        vSotInfo(imsecurityLogName, "security already init!\n");
        return OK;
    }

    memset(&gSecutityContext, 0, sizeof(imSecutityContext_t));
    gImSecurityMsgQ = msgQCreate(IM_SECURITY_MSG_NUM_MAX, sizeof(imSecurityMsg_t), MSG_Q_FIFO);

    taskSpawn(IM_SECURITY_TASK_NAME, IM_SECURITY_TASK_PRIORITY, 0, IM_SECURITY_TASK_STACK_SIZE, (FUNCPTR)imSecurityTaskCenter, 
              0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    securityConfigModuleInit();
    securityEquipmentCapabilityInit();
    inputModuleInit();
    inputModuleAlarmInit();
    outputModuleInit();
    tamperModuleInit();
    noiseMoudleInit();
    aiDetectModuleInit();

    isSupportKeyword = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_KEYWORD_SUPPORT);
    if (1 == isSupportKeyword)
    {
        keywordModuleInit();
    }
    duressAlarmMoudleInit();

    uEventCare("VCORE_START_EVENT", (EVENTPROCESS)imSecuritySysStartProcess, NULL);
    uEventCare(IM_DEVICE_INPUT_STATE, (EVENTPROCESS)imSecurityInputStateChangedCb, NULL);
    uEventCare(IM_DEVICE_OUTPUT_STATE, (EVENTPROCESS)imSecurityOutputStateChangedCb, NULL);
    uEventCare(IM_DEVICE_TAMPER_STATE, (EVENTPROCESS)imSecurityTamperStateChangedCb, NULL);
    uEventCare(PFM_EVENT_REPORT_NAME, (EVENTPROCESS)imSecurityPfmEventProcessCb, NULL);

    uEventCare("IM_EVENT_NOISE_CHANGED", (EVENTPROCESS)imSecurityNoiseAlarmStateChangedCb, NULL);
    uEventCare(IM_DEVICE_KEYWORD_STATE, (EVENTPROCESS)imSecurityKeywordStateChangedCb, NULL);
    uEventCare("IM_EVENT_RING_CHANGED", (EVENTPROCESS)imSecurityRingStateChangedCb, NULL);
    uEventCare(IM_EVENT_CALL_CHANGED, (EVENTPROCESS)imSecurityCallStateChangedCb, NULL);
    uEventCare(IM_EVENT_DTMF_RECEIVED, (EVENTPROCESS)imSecurityDtmfReceivedCb, NULL);
    uEventCare(IM_EVENT_ACTIVE_URI_EVENT, (EVENTPROCESS)imSecurityActiveUriReceivedCb, NULL);
    uEventCare(IM_EVENT_RELAY_OPEN, (EVENTPROCESS)imSecurityEgsOpenCb, 0);
    uEventCare(IM_EVENT_RELAY_CLOSE, (EVENTPROCESS)imSecurityEgsCloseCb, 0);
    uEventCare("ate.broadcast.event.ate.start", (EVENTPROCESS)imSecurityAteStartEventCb, NULL);
    uEventCare("ate.broadcast.event.ate.exit", (EVENTPROCESS)imSecurityAteExitEventCb, NULL);
    uEventCare("ate.broadcast.event.ate.exit", (EVENTPROCESS)imSecurityAteExitEventCb, NULL);
    uEventCare(IM_EVENT_DSSKEY_EVENT, (EVENTPROCESS)imSecurityDsskeyReceivedCb, NULL);
    uEventCare(IM_EVENT_SMART_HOME_RELAY_TRIGGER, (EVENTPROCESS)imSecuritySmartHomeRelayReceivedCb, NULL);
    uEventCare("IM_EVENT_BTKEY_EVENT", (EVENTPROCESS)imSecurityBtkeyReceivedCb, NULL);

    uEventCare("IM_EVENT_ONVIF_EVENT", (EVENTPROCESS)imSecurityOnvifReceivedCb, NULL);
    uEventCare(IM_EVENT_DURESS_EVENT, (EVENTPROCESS)imSecurityDuressAlarmReceivedCb, NULL);
    pfmSmsPlainRecvCallBackRegister(IM_SECURITY_SMS_MODULE_NAME, (pfmSmsRecvFunc)imSecuritySmsReceivedCb);
    //ctiActiveUriProcessFuncRegister((ctiActiveUriProcessCb)imSecurityActiveUriReceivedCb);
    uEventCare("MOTION_DETECTION_EVENT", (EVENTPROCESS)imSecurityVmdCb, NULL);
    gsecurityInitialized = TRUE;
    vSotInfo(imsecurityLogName, "security init finished.");
    ctiRegisterPreventTamperStateGetCb(imSecurityTamperStateGet);
    imCtiOutputTriggerRegisterCb(imSecurityActiveUriProcess);
    return OK;
    
    
}

/**
 * @brief security模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleUnInit()
{
    int32_t isSupportKeyword = 0;

    if (FALSE == gsecurityInitialized)
    {
        vSotDebug(imsecurityLogName, "security already uninit!\n");
        return OK;
    }

    noiseMoudleUninit();
    tamperModuleUnInit();
    outputModuleUnInit();
    inputModuleAlarmUnInit();
    inputModuleUnInit();
    securityConfigModuleUnInit();

    isSupportKeyword = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_KEYWORD_SUPPORT);
    if (1 == isSupportKeyword)
    {
        keywordModuleUninit();
    }
    duressAlarmMoudleUninit();
    gsecurityInitialized = FALSE;
    vSotDebug(imsecurityLogName, "security uninit finished!\n");
    
    return OK;
}

