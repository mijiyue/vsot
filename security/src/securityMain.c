/**
 * @file securityMain.c
 * @brief security模块主处理函数
 * @author Candy 2018-12-05
 */

#include "outputApi.h"
#include "inputApi.h"
#include "securityApi.h"
#include "securityConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "imCall.h"
#include "imUtils.h"
#include "uString.h"
#include "configApi.h"
#include "uMap.h"
#include "amApi.h"
#include "cfmApi.h"
#include "cfmLineConfig.h"
#include "ctiApi.h"
#include "dmApi.h"
#include "nmApi.h"
#include "uEvent.h"
#include "uTimer.h"
#include "osaMsg.h"
#include "osaTask.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#ifdef __LINUX_OS__
#include <sys/sysinfo.h>
#endif

#define IM_SECURITY_NUMBER_LEN           40
#define IM_SECURITY_SMS_LEN             (512)
#define IM_SECURITY_DTMF_LEN            (40)
#define IM_SECURITY_DTMF_INPUT_TIMEOUT  (1000) /*单位毫秒*/
#define IM_SECURITY_DTMF_CLEAR_TIMEOUT  (5000) /*单位毫秒*/
#define IM_SECURITY_SMS_MODULE_NAME      "vSotMsg"
#define IM_SECURITY_OUTPUT_SMS_PREFIX    "ALERT="
#define IM_SECURITY_OUTPUT_URI_PREFIX    "output"
#define IM_SECURITY_OUTPUT_INPUT_PREFIX  "input"
#define IM_SECURITY_TASK_NAME            "imSecurityTask"
#define IM_SECURITY_TASK_PRIORITY        104
#define IM_SECURITY_TASK_STACK_SIZE      4*1024
#define IM_SECURITY_MSG_NUM_MAX          32


/**
 * @brief imSecurity收到的事件类型
 */
typedef enum
{
    IM_SECURITY_EVENT_TIMER = 0,    /*定时器超时*/
    IM_SECURITY_EVENT_INPUT,        /*输入口相关*/
    IM_SECURITY_EVENT_OUTPUT,       /*输出口相关*/
    IM_SECURITY_EVENT_TAMPER,       /*防拆相关*/
    IM_SECURITY_EVENT_SMS,          /*收到短消息*/
    IM_SECURITY_EVENT_DTMF,         /*收到DTMF*/
    IM_SECURITY_EVENT_URI,          /*收到ActiveUri*/
    IM_SECURITY_EVENT_CALL,         /*收到通话状态变化的事件*/
    
}imSecurityEventType_e;

/**
 * @brief 定时器的类型
 */
typedef enum
{
    IM_SECURITY_TIMER_INPUT = 0,   /*输入口定时器*/
    IM_SECURITY_TIMER_DTMF,
    
}imSecurityTimerType_e;



/**
 * @brief 输入口状态变化的相关信息
 */
typedef struct
{
    int32_t index;  /*发生变化的输入口编号，从0开始*/
    dmInputStatus_e state;
    
}imInputChangedEvent_t;

/**
 * @brief 输出口状态变化的相关信息
 */
typedef struct
{
    int32_t index;  /*发生变化的输出口编号，从0开始*/
    dmOutputStatus_e state;
    
}imOutputChangedEvent_t;

/**
 * @brief 防拆状态变化的相关信息
 */
typedef struct
{
    dmTamperStatus_e state;
    
}imTamperChangedEvent_t;

/**
 * @brief 输入口状态变化的相关信息
 */
typedef struct
{
    uint32_t timerId;
    imSecurityTimerType_e type;  /*定时器的类型*/
    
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
    
}imSecurityCallEvent_t;

/**
 * @brief 短消息事件信息
 */
typedef struct
{
    int32_t line;
    char number[IM_SECURITY_NUMBER_LEN];
    char content[IM_SECURITY_SMS_LEN];
    
}imSecuritySmsEvent_t;

/**
 * @brief activeUri事件信息
 */
typedef struct
{
    char content[IM_SECURITY_SMS_LEN];
    
}imSecurityUriEvent_t;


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
        imSecurityTimerEvent_t timerExpire;    /*定时器超时*/
        imSecuritySmsEvent_t smsReceived;      /*收到短消息事件*/
        imSecurityUriEvent_t uriReceived;      /*收到active uri事件*/
        imSecurityDtmfEvent_t dtmfReceived;    /*收到DTMF事件*/
        imSecurityCallEvent_t callChanged;     /*通话状态发生变化*/
        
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
    
}imSecutityContext_t;


/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
STATIC status_t imSecurityMsgSend(imSecurityMsg_t *msg);

STATIC char *imsecurityLogName = "vsot.security.main";
STATIC bool_t gsecurityInitialized = FALSE;
STATIC MSG_Q_ID gImSecurityMsgQ = NULL;
STATIC imSecutityContext_t gSecutityContext;

STATIC uMapString_t imSecutityCallStateMap2String[] =
{
    {CALL_STATE_IDLE,         "IDLE"},
    {CALL_STATE_INCOMING,     "INCOMING"},
    {CALL_STATE_PREDIAL,      "DIALING"},
    {CALL_STATE_DIALING,      "DIALING"},
    {CALL_STATE_TRYING,       "TRYING"},
    {CALL_STATE_ALERTING,     "ALERTING"},
    {CALL_STATE_RING,         "RING"},
    {CALL_STATE_TALKING,      "TALKING"},
    {CALL_STATE_HOLDING,      "HOLDING"},
    {CALL_STATE_HELD,         "HELD"},
    {CALL_STATE_TRANSFERRING, "TRANSFERRING"},
    {CALL_STATE_ENDING,       "ENDING"},
    {-1, ""}, 
};

/*其他接口*/

bool_t imSecurityCheckRingIsValid(char *ringName)
{
    if (NULL==ringName || 0==strlen(ringName))
    {
        return FALSE;
    }

    if (0==strcmp(ringName, "0"))
    {
        return FALSE;
    }

    if (0==strcasecmp(ringName, "NONE"))
    {
        return FALSE;
    }

    return TRUE;
}


/** ----------------主动发起的事件处理------------------------- **/
status_t imSecuritySmsSendRequest(char *prefix, int32_t line, char *number, char *portStr)
{
    char message[IM_SECURITY_SMS_LEN];
    struct in_addr addr;
    char userStr[40];
    char macStr[40];
    char ipStr[40];
    char desStr[40];

    if (NULL==prefix || 0==strlen(prefix))
    {
        vSotDebug(imsecurityLogName, "prefix error\n");
        return ERROR;
    }

    memset(ipStr, 0, sizeof(ipStr));
    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = nmGetActiveIp(NULL);
    snprintf(ipStr, sizeof(ipStr), "%s", inet_ntoa(addr));

    memset(macStr, 0, sizeof(macStr));
    nmGetMacAddress(macStr, NM_MAC_ADDR_CHAR_WITH_COLON);

    memset(desStr, 0, sizeof(desStr));
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DESCRIPTION, desStr, sizeof(desStr));

    memset(userStr, 0, sizeof(userStr));
    cfmLineConfigGetRegisterUser(line, userStr);

    if (portStr)
    {
        memset(message, 0, sizeof(message));
        snprintf(message, sizeof(message), "%s:Description=%s;SIP User=%s;Mac=%s;IP=%s;port=%s", 
            prefix, desStr, userStr, macStr, ipStr, portStr);
    }
    else
    {
        memset(message, 0, sizeof(message));
        snprintf(message, sizeof(message), "%s:Description=%s;SIP User=%s;Mac=%s;IP=%s", 
                prefix, desStr, userStr, macStr, ipStr);
    }
    
    return amSendSms(line, number, message, 0);
    
}


/**--------------收到事件的解析处理-------------**/

STATIC status_t imSecurityOutputStateChangedProcess(dmOutputStatus_e state, int32_t index)
{
    if (0>index || index>=outputConfigGetOutputNums())
    {
        vSotDebug(imsecurityLogName, "index=[%d] error\n", index);
        return ERROR;
    }
    
    if (state == gSecutityContext.outputStatus[index])
    {
        vSotDebug(imsecurityLogName, "state=[%d] not changed\n", state);
        return OK;
    }

    gSecutityContext.outputStatus[index] = state;

    vSotDebug(imsecurityLogName, "output[%d] state=[%d] changed\n", index, state);
    
    return OK;
}

STATIC status_t imSecurityTamperStateChangedProcess(dmTamperStatus_e state)
{
    gSecutityContext.tamperStatus = state;

    if (DM_TAMPER_STATE_ON == state)
    {
        imSecurityTamperTriggerProcess();
    }
    else if (DM_TAMPER_STATE_OFF == state)
    {
        imSecurityTamperResetProcess();
    }
    else
    {
        vSotInfo(imsecurityLogName, "state=[%d] not process\n", state);
    }
    
    return OK;
}

STATIC status_t imSecurityInputStateChangedProcess(dmInputStatus_e state, int32_t index)
{
    char inputStr[32];
    int32_t outputNums = 0;
    int32_t i = 0;
    bool_t inputTrigger = FALSE;
    
    if (0>index || index>=inputConfigGetInputNums())
    {
        vSotDebug(imsecurityLogName, "index=[%d] error\n", index);
        return ERROR;
    }

    gSecutityContext.inputStatus[index] = state;

    /*输入口处理*/
    if (state == inputConfigGetInputTriggerMode(index))
    {
        inputTrigger = TRUE;
        imSecurityInputTriggerProcess(index);
    }
    else
    {
        inputTrigger = FALSE;
        imSecurityInputResetProcess(index);
    }

    memset(inputStr, 0, sizeof(inputStr));
    snprintf(inputStr, sizeof(inputStr), "%s%d", IM_SECURITY_OUTPUT_INPUT_PREFIX, index+1);

    /*输出口处理*/
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputByInputEnable(i))
        {
            if (TRUE==outputConfigCheckOutputByInput(i, inputStr))
            {
                if (TRUE==inputTrigger)
                {
                    imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_INPUT);
                }
                else
                {
                    imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_INPUT);
                }
            }
            else
            {
                vSotDebug(imsecurityLogName, "message=[%s] not process", inputStr);
            }
        }
        else
        {
            vSotDebug(imsecurityLogName, "output[%d] not enable input[%d]", i, index);
        }
    }
    
    return OK;
}

STATIC status_t imSecuritySmsReceivedProcess(int32_t line, char *number, char *message)
{
    int32_t smsPrefixLen = 0;

    if (NULL==message || 0==strlen(message))
    {
        vSotDebug(imsecurityLogName, "param error");
        return ERROR;
    }
    
    /*检查是否是输出口的短消息事件*/
    smsPrefixLen = strlen(IM_SECURITY_OUTPUT_SMS_PREFIX);
    if (0==strncasecmp(message, IM_SECURITY_OUTPUT_SMS_PREFIX, smsPrefixLen))
    {
        int32_t i = 0;
        int32_t outputNums = 0;

        outputNums = outputConfigGetOutputNums();
        for (i=0; i<outputNums; i++)
        {
            if (outputConfigGetOutputSmsEnable(i))
            {
                if (TRUE==outputConfigCheckOutputSmsCode(i, message+smsPrefixLen))
                {
                    imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_SMS);
                }
                else if (TRUE==outputConfigCheckOutputSmsReset(i, message+smsPrefixLen))
                {
                    imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_SMS);
                }
                else
                {
                    /*do nothing*/
                    vSotDebug(imsecurityLogName, "message=[%s] not process", message+smsPrefixLen);
                }
            }
            else
            {
                vSotDebug(imsecurityLogName, "output[%d] not enable SMS", i);
            }
            
        }
    }
    else
    {
        /*检查是否是防拆的短消息事件*/
        if (tamperConfigGetTamperEnable())
        {
            if (TRUE == tamperConfigCheckTamperReset(message))
            {
                imSecurityTamperResetProcess();
            }
            else
            {
                vSotDebug(imsecurityLogName, "message=[%s] not process.", message);
            }
        }
        else
        {
            vSotDebug(imsecurityLogName, "tamper not enable");
        }
    }

    return OK;
}

STATIC status_t imSecurityUriReceivedProcess(char *message)
{
    char *pMsg = NULL;
    char *ptr = NULL;
    int32_t index = 0;
    
    if (NULL==message || 0==strlen(message))
    {
        vSotDebug(imsecurityLogName, "param error");
        return ERROR;
    }

    ptr = strstr(message, IM_SECURITY_OUTPUT_URI_PREFIX);
    if (NULL == ptr)
    {
        vSotInfo(imsecurityLogName, "message parse error");
        return ERROR;
    }
    
    ptr += strlen(IM_SECURITY_OUTPUT_URI_PREFIX);
    ptr++;
    index = atoi(ptr);
    if (index <=0 || index>outputConfigGetOutputNums())
    {
        vSotInfo(imsecurityLogName, "index=[%d] error", index);
        return ERROR;
    }

    if (0==outputConfigGetOutputUriEnable(index))
    {
        vSotInfo(imsecurityLogName, "index=[%d] not enable uri", index);
        return OK;
    }
    
    pMsg = strchr(ptr, '=');
    if (NULL == pMsg)
    {
        vSotInfo(imsecurityLogName, "message value parse error");
        return ERROR;
    }
    
    uStrStripCrlf(pMsg);
    if (TRUE==outputConfigCheckOutputUriCode(index, pMsg))
    {
        imSecurityOutputTriggerProcess(index, OUTPUT_TRIGGER_BY_URI);
    }
    else if (TRUE==outputConfigCheckOutputUriReset(index, pMsg))
    {
        imSecurityOutputResetProcess(index, OUTPUT_TRIGGER_BY_URI);
    }
    else
    {
        /*do nothing*/
        vSotDebug(imsecurityLogName, "message=[%s] not process", pMsg);
    }
    
    return OK;
    
}

STATIC status_t imSecurityDtmfUpdateTimeOutInform(uint32_t timerId)
{
    imSecurityMsg_t msg;
    
    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TIMER;
    msg.u.timerExpire.timerId = timerId;
    msg.u.timerExpire.type = IM_SECURITY_TIMER_DTMF;
    
    imSecurityMsgSend(&msg);

    gSecutityContext.dtmfUpdateTimerId = 0;
    
    vSotDebug(imsecurityLogName, "timerId=[%d]\n", timerId);

    return 0;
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
    if (inputLen >= (sizeof(gSecutityContext.dtmfBuf)-1))
    {
        memset(gSecutityContext.dtmfBuf, 0, sizeof(gSecutityContext.dtmfBuf));
        inputLen = 0;
    }
    
    gSecutityContext.dtmfBuf[inputLen] = dtmf;

    if (gSecutityContext.dtmfUpdateTimerId <= 0)
    {
        gSecutityContext.dtmfUpdateTimerId = uTimerAdd((void*)imSecurityDtmfUpdateTimeOutInform, 
            (void*)gSecutityContext.dtmfUpdateTimerId, IM_SECURITY_DTMF_INPUT_TIMEOUT);
    }
    else
    {
        uTimerRefresh(gSecutityContext.dtmfUpdateTimerId, IM_SECURITY_DTMF_INPUT_TIMEOUT);
    }

    return OK;
    
}

STATIC status_t imSecurityCallStateChangedProcess(cfmCallState_e state)
{
    int32_t outputNums = 0;
    int32_t i = 0;
    char *strState = NULL;
    
    if (state == gSecutityContext.curState)
    {
        vSotDebug(imsecurityLogName, "curState=[%d] not changed", state);
        return OK;
    }

    gSecutityContext.curState = state;

    strState = uMapStringById(imSecutityCallStateMap2String, state);
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputCallEnable(i))
        {
            if (TRUE==outputConfigCheckOutputCallState(i, strState))
            {
                imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_CALL);
            }
            else
            {
                imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_CALL);
            }
        }
        else
        {
            vSotDebug(imsecurityLogName, "output[%d] not enable Call", i);
        }
    }

    return OK;
}

STATIC status_t imSecurityDtmfClearTimeoutProcess()
{
    memset(gSecutityContext.dtmfBuf, 0, sizeof(gSecutityContext.dtmfBuf));
    gSecutityContext.dtmfClearTimerId = 0;
    
    return OK;
}

STATIC status_t imSecurityDtmfUpdateTimeOutProcess()
{
    bool_t dtmfMatch = FALSE;
    int32_t outputNums = 0;
    int32_t i = 0;
    
    outputNums = outputConfigGetOutputNums();
    for (i=0; i<outputNums; i++)
    {
        if (outputConfigGetOutputDtmfEnable(i))
        {
            if (TRUE==outputConfigCheckOutputDtmfCode(i, gSecutityContext.dtmfBuf))
            {
                dtmfMatch = TRUE;
                imSecurityOutputTriggerProcess(i, OUTPUT_TRIGGER_BY_DTMF);
            }
            else if (TRUE==outputConfigCheckOutputDtmfReset(i, gSecutityContext.dtmfBuf))
            {
                dtmfMatch = TRUE;
                imSecurityOutputResetProcess(i, OUTPUT_TRIGGER_BY_DTMF);
            }
            else
            {
                vSotDebug(imsecurityLogName, "message=[%s] not process", gSecutityContext.dtmfBuf);
            }
        }
        else
        {
            vSotDebug(imsecurityLogName, "output[%d] not enable DTMF", i);
        }
        
    }
    
    if (FALSE==dtmfMatch)
    {
        gSecutityContext.dtmfClearTimerId = uTimerAdd((void*)imSecurityDtmfClearTimeoutProcess, 
            NULL, IM_SECURITY_DTMF_CLEAR_TIMEOUT);
    }

    return OK;
    
}

STATIC status_t imSecurityTimerExpireProcess(uint32_t timerId, imSecurityTimerType_e type)
{
    if (IM_SECURITY_TIMER_DTMF == type)
    {
        imSecurityDtmfUpdateTimeOutProcess();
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
        default:  return "invalid event";
    }
}

STATIC void imSecurityTaskCenter()
{
    cfmCallState_e state = CALL_STATE_IDLE;
    int32_t curChan = 0;
    imSecurityMsg_t msg;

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
        else if (IM_SECURITY_EVENT_TIMER == msg.event)
        {
            imSecurityTimerExpireProcess(msg.u.timerExpire.timerId, msg.u.timerExpire.type);
        }
        else if (IM_SECURITY_EVENT_SMS == msg.event)
        {
            imSecuritySmsReceivedProcess(msg.u.smsReceived.line, msg.u.smsReceived.number, msg.u.smsReceived.content);
        }
        else if (IM_SECURITY_EVENT_URI == msg.event)
        {
            imSecurityUriReceivedProcess(msg.u.uriReceived.content);
        }
        else if (IM_SECURITY_EVENT_CALL == msg.event)
        {
            imSecurityCallStateChangedProcess(msg.u.callChanged.state);
        }
        else if (IM_SECURITY_EVENT_DTMF == msg.event)
        {
            imSecurityDtmfUpdateProcess(msg.u.dtmfReceived.dtmf);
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

    if (inputInfo->inputStatus == gSecutityContext.inputStatus[inputInfo->index-1])
    {
        vSotDebug(imsecurityLogName, "state=[%d] not changed\n", inputInfo->inputStatus);
        return 0;
    }

    if (0==inputConfigGetInputEnable(inputInfo->index-1))
    {
        vSotWarn(imsecurityLogName, "input[%d] not enable\n", inputInfo->index-1);
        return 0;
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

    if (tamperInfo->tamperStatus == gSecutityContext.tamperStatus)
    {
        vSotDebug(imsecurityLogName, "state=[%d] not changed\n", tamperInfo->tamperStatus);
        return 0;
    }

    if (0 == tamperConfigGetTamperEnable())
    {
        vSotWarn(imsecurityLogName, "tamper not enable, state=[%d]", tamperInfo->tamperStatus);
        return 0;
    }

    memset(&msg, 0, sizeof(imSecurityMsg_t));
    msg.event = IM_SECURITY_EVENT_TAMPER;
    msg.u.tamperChanged.state = tamperInfo->tamperStatus;

    imSecurityMsgSend(&msg);

    vSotDebug(imsecurityLogName, "tamper status=[%d]", tamperInfo->tamperStatus);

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


STATIC status_t imSecurityActiveUriReceivedCb(char *content)
{
    imSecurityMsg_t msg;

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
    imSecurityMsgSend(&msg);

    vSotDebug(imsecurityLogName, "current state=[%d]", info->currentState);

    return 0;
}


/**
 * @brief security模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleInit()
{
    int32_t securityNums = 0;
    
    if (TRUE == gsecurityInitialized)
    {
        vSotDebug(imsecurityLogName, "security already init!\n");
        return OK;
    }

    memset(&gSecutityContext, 0, sizeof(imSecutityContext_t));
    gImSecurityMsgQ = msgQCreate(IM_SECURITY_MSG_NUM_MAX, sizeof(imSecurityMsg_t), MSG_Q_FIFO);

    taskSpawn(IM_SECURITY_TASK_NAME, IM_SECURITY_TASK_PRIORITY, 0, IM_SECURITY_TASK_STACK_SIZE, (FUNCPTR)imSecurityTaskCenter, 
              0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    securityConfigModuleInit();
    inputModuleInit();
    outputModuleInit();
    tamperModuleInit();

    uEventCare("VCORE_START_EVENT", (EVENTPROCESS)imSecuritySysStartProcess, NULL);
    uEventCare(DM_EVENT_INPUT_STATE, (EVENTPROCESS)imSecurityInputStateChangedCb, NULL);
    uEventCare(DM_EVENT_OUTPUT_STATE, (EVENTPROCESS)imSecurityOutputStateChangedCb, NULL);
    uEventCare(DM_EVENT_TAMPER_STATE, (EVENTPROCESS)imSecurityTamperStateChangedCb, NULL);

    uEventCare(IM_EVENT_CALL_CHANGED, (EVENTPROCESS)imSecurityCallStateChangedCb, NULL);
    uEventCare(IM_EVENT_DTMF_RECEIVED, (EVENTPROCESS)imSecurityDtmfReceivedCb, NULL);

    amSmsPlainRecvCallBackRegister(IM_SECURITY_SMS_MODULE_NAME, (amSmsRecvFunc)imSecuritySmsReceivedCb);
    //ctiActiveUriProcessFuncRegister((ctiActiveUriProcessCb)imSecurityActiveUriReceivedCb);

    gsecurityInitialized = TRUE;
    vSotDebug(imsecurityLogName, "security init finished.");

    return OK;
    
    
}

/**
 * @brief security模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleUnInit()
{
    if (FALSE == gsecurityInitialized)
    {
        vSotDebug(imsecurityLogName, "security already uninit!\n");
        return OK;
    }

    tamperModuleUnInit();
    outputModuleUnInit();
    inputModuleUnInit();
    securityConfigModuleUnInit();

    gsecurityInitialized = FALSE;
    vSotDebug(imsecurityLogName, "security uninit finished!\n");
    
    return OK;
}

