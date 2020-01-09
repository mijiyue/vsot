/**
 * @file imAppMain.c
 * @brief 负责处理非通话相关的事件
 * @author Candy 2018-12-04
 */

#include "imCoreMain.h"
#include "imAppApi.h"
#include "imApi.h"
#include "imCallApi.h"

#include "vSotBaseDefs.h"
#include "pfmEvent.h"
#include "uEvent.h"
#include "tr069Api.h"
#include "tr069Manager.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "pmProtocol.h"
#include "uString.h"
#include "tmApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IM_APP_OUTPUT_MAX 10
#define IM_APP_INPUT_MAX  10
#define IM_APP_PUSH_XML_CMD         "cmd:"
#define IM_APP_PUSH_XML_TIMESET     "timeSet"
#define IM_APP_PUSH_XML_UPDATE      "update"
#define IM_APP_TIME_LEN              16
#define IM_APP_CALENDAR_TIME_LEN_MAX 32
#define IM_APP_TIME_SPLIT_NUM        3
#define IM_APP_TIME_PART_LEN_MAX     8
#define IM_APP_CALENDRA_SPLIT_FLAG   '-'
#define IM_APP_TIME_SPLIT_FLAG       ':'
#define IM_APP_UPDATE_AUTOPROVISION_START  1 
#define IM_APP_XML_VALUE_LEN_MAX     64

typedef enum
{
    IM_APP_CARD_IDLE = 0,
    IM_APP_CARD_ADD,     /*加卡状态*/
    IM_APP_CARD_DELETE,  /*删卡状态*/
    
}imAppCardState_e;

/**
 * @brief 网络相关的信息
 */
typedef struct
{
    bool_t netConnected;
    bool_t isIpConflict;
    
}imAppNetInfo_t;

/**
 * @brief SIP相关的信息
 */
typedef struct
{
    bool_t sipRegister;
    
}imAppSipInfo_t;

/**
 * @brief 输入口相关的信息
 */
typedef struct
{
    bool_t inputTrigger;
    bool_t input[IM_APP_INPUT_MAX];
    
}imAppInputInfo_t;

/**
 * @brief 输出口相关的信息
 */
typedef struct
{
    bool_t outputTrigger;
    bool_t output[IM_APP_OUTPUT_MAX];
    
}imAppOutputInfo_t;

/**
 * @brief 读卡器相关的信息
 */
typedef struct
{
    imAppCardState_e cardState; /*读卡器的状态*/
    
}imAppCardInfo_t;

/**
 * @brief 网络相关的信息
 */
typedef struct
{
    imAppNetInfo_t netInfo;
    imAppSipInfo_t sipInfo;
    imAppInputInfo_t inputInfo;
    imAppOutputInfo_t outputInfo;
    imAppCardInfo_t cardInfo;
    bool_t tamperTrigger;
    bool_t cmdState;
    bool_t ateState;
    bool_t agingTest; /*老化测试*/
    
}imAppEventInfo_t;

typedef void (*imAppXmlExecuteFuncPtr) (char *value); 

/**
 * @brief push xml执行命令的相关信息
 */
typedef struct imAppXmlExecuteCmd
{
    char *cmd;
    imAppXmlExecuteFuncPtr executeFunc;
    
}imAppXmlExecuteCmd_t;

STATIC char *imAppLogName = "vsot.imCore.appMain";
STATIC imAppEventInfo_t gAppEventInfo;
STATIC uStatemachine_t *gAppStateMachine = NULL;

STATIC status_t imAppCfmPortConfigValueSet(int subIndex, const char *Name, int value);
STATIC void imAppCfmPortConfigValueGet(int subIndex, const char *name, int32_t *value);
STATIC void imAppSipLineListValueGet(int index, const char *name, int32_t *value);
STATIC status_t imAppIdleKeyProcess(imCoreKeyEvent_t *keyEvent);
STATIC void imAppIdle(uStatemachine_t *imAppStateMachine);
STATIC void imAppXmlExecuteTimeSet(char *timeStr);
STATIC void imAppXmlExecuteUpdate(char *url);

STATIC imAppXmlExecuteCmd_t imAppXmlExecuteCmds[] = 
{
    {IM_APP_PUSH_XML_TIMESET, imAppXmlExecuteTimeSet},
    {IM_APP_PUSH_XML_UPDATE,  imAppXmlExecuteUpdate},
};

STATIC status_t imAppCfmPortConfigValueSet(int subIndex, const char *name, int value)
{
    int32_t ret = ERROR;
    char itemName[VSOT_ITEM_NAME_MAX_LEN] = {'\0'};
    char itemValue[VSOT_VALUE_MAX_LEN] = {'\0'};

    if (NULL == name)
    {
        return ret;
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", PORT_PREFIX, subIndex, name);
    snprintf(itemValue, sizeof(itemValue), "%d", value);
    ret = configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, itemName, itemValue); 

    if (OK == ret)
    {
        return configApplySave();
    }

    return ret;
}

STATIC void imAppCfmPortConfigValueGet(int subIndex, const char *name, int32_t *value)
{
    char itemName[VSOT_ITEM_NAME_MAX_LEN] = {'\0'};
    char itemValue[VSOT_VALUE_MAX_LEN] = {'\0'};

    if (NULL==name || NULL==value)
    {
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", PORT_PREFIX, subIndex, name);
    configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, itemName, itemValue, VSOT_VALUE_MAX_LEN);
    *value = atoi(itemValue);

    return;
}

STATIC void imAppSipLineListValueGet(int index, const char *name, int32_t *value)
{
    char itemName[VSOT_ITEM_NAME_MAX_LEN] = {'\0'};
    char itemValue[VSOT_VALUE_MAX_LEN] = {'\0'};

    if (NULL==name || NULL==value)
    {
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, index, name);
    configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, itemValue, VSOT_VALUE_MAX_LEN);
    *value = atoi(itemValue);

    return;
}

STATIC status_t imAppIdleKeyProcess(imCoreKeyEvent_t *keyEvent)
{
    int32_t ret = OK;
    int32_t dndMode = 0;
    int32_t value = 0;
    
    if (NULL==keyEvent || KEY_STATUS_RELEASED!=keyEvent->status)
    {
        return ERROR;     
    }

    switch (keyEvent->key)
    {
        case KEY_DNDON:
        {
            imAppCfmPortConfigValueGet(1, CONFIG_CFM_DND_MODE, &dndMode);

            if (DND_OFF == dndMode)
            {
                ret = imAppCfmPortConfigValueSet(1, CONFIG_CFM_DND_MODE, DND_PHONE);
            }
            else if (DND_LINE == dndMode)
            {
                int32_t index = 0;
                int32_t lineNum = pmGetProtocolTotalInstances(SIP_PROTOCOL)-1;
                
                for (index=0; index<lineNum; index++)
                {
                    imAppSipLineListValueGet(index+1, SIP_ENABLE_DND, &value);
                    vSotInfo(imAppLogName, "index=[%d][%d][%d]\n", index+1, value, lineNum);
                    if (!value)
                    {
                        ret = imAppCfmPortConfigValueSet(1, CONFIG_CFM_DND_MODE, DND_PHONE);
                        break;
                    }
                }
            }
            else
            {
                /* do nothing */
            }

            break;
        }
        case KEY_DNDOFF:
        {
            imAppCfmPortConfigValueGet(1, CONFIG_CFM_DND_MODE, &dndMode);
            
            if (dndMode != DND_OFF)
            {
                ret = imAppCfmPortConfigValueSet(1, CONFIG_CFM_DND_MODE, DND_OFF);
            }
            
            break;
        }
        default:
            break;
    }

    return ret;
}

STATIC void imAppIdle(uStatemachine_t *imAppStateMachine)
{
    if (NULL == imAppStateMachine)
    {
        vSotDebug(imAppLogName, "imAppIdle imAppStateMachine get error\n");
        return;
    }
    
    uFsmAdd(imAppStateMachine, IMCALL_EVENT_KEY, IMCORE_APP_STATE_IDLE, (ufsmMethodCb)imAppIdleKeyProcess); 
}

imCoreAppState_e imAppGetCurrentState()
{
    if (TRUE == gAppEventInfo.ateState)
    {
        return IMCORE_APP_STATE_ATE;
    }
    else if (TRUE == gAppEventInfo.cmdState)
    {
        return IMCORE_APP_STATE_CMD;
    }
    else if (TRUE == gAppEventInfo.agingTest)
    {
        return IMCORE_APP_STATE_AGINGTEST;
    }
    
    return IMCORE_APP_STATE_IDLE;
}

void imAppSetCmdState(bool_t value)
{
    gAppEventInfo.cmdState = value;
}

void imAppSetAgingTestState(bool_t value)
{
    gAppEventInfo.agingTest = value;
}

status_t imAppKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    imCoreKeyEvent_t keyEvent;
    imCoreAppState_e curAppState = imAppGetCurrentState();

    memset(&keyEvent, 0, sizeof(imCoreKeyEvent_t));
    keyEvent.key = keyType;
    keyEvent.status = status;

    return uFsmExecute(gAppStateMachine, IMCALL_EVENT_KEY, curAppState, &keyEvent); 
}

/**
 * @brief 系统启动完成需要处理的事情
 */
status_t imAppSystemStartedProcess()
{
    imRingTonePlayWithoutStop(IM_TONE_BOOT);
    
    return OK;
}

/*
 * @brief 监听cfm上报的成功获取IP事件
 * @return OK/ERROR
 */
STATIC status_t imAppIpObtainSuccessCb()
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMAPP_EVENT_IP_OBTAIN_SUCCESS;

    return imCoreMsgSend(&msg);
}

/*
 * @brief 监听cfm上报的DTMF事件
 * @param chan 通话的chan
 * @param 收到的DTMF key
 * @return OK/ERROR
 */
STATIC status_t imAppSystemStartedCb()
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMAPP_EVENT_SYSTEM_STARTED;

    return imCoreMsgSend(&msg);
}

STATIC int32_t imAppPfmEventProcessCb(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    pfmEventChanged_t *pfmEvent = NULL;
    
    pfmEvent = (pfmEventChanged_t*)eventParam;
    if (NULL == pfmEvent)
    {
        vSotDebug(imAppLogName, "param invalid\n");
        return -1;
    }

    vSotInfo(imAppLogName, "pfmEvent=[%d]\n", pfmEvent->type);

    switch (pfmEvent->type)
    {
        case PFM_LINE_REG_STATE:
        {
            if (TRUE==pfmEvent->u.lineReg.allLineError)
            {
                /*所有的线路都注册失败了，通知点灯或者播Tone*/
            }
            
            break;
        }
        case PFM_NEW_UNREAD_MESSAGE:
        case PFM_NEW_UNREAD_MWI:
        case PFM_NEW_UNREAD_CALL:
        case PFM_MUTE_CONFIG_CHANGED:
        case PFM_PHONE_LOCK_CHANGED:
        case PFM_DND_MODE_CHANGED:
        case PFM_LINE_DND_CHANGED:
        case PFM_SPACE_DND_CHANGED:
        case PFM_FWD_CONFIG_CHANGED:
        case PFM_ALWAYS_FWD_CHANGED:
        case PFM_BUSY_FWD_CHANGED:
        case PFM_NOANSWER_FWD_CHANGED:
        case PFM_AUTO_ANSWER_CHANGED:
        {
            break;
        }
        case PFM_IP_CONFLICT:
        {
            /*do nothing*/
            vSotInfo(imAppLogName, "ip \n");
            break;
        }
        case PFM_MSG_SEND_RESULT:
        {
            /*do nothing*/
            vSotInfo(imAppLogName, "send sms result\n");
            break;
        }
        case PFM_BACKLIGHT_CHANGED:
        {
            break;
        }
        case PFM_IP_OBTAIN_SUCCESS:
        {
            imAppIpObtainSuccessCb();
            break;
        }
        case PFM_NET_CONNECTED:
        case PFM_NET_DISCONNECTED:
        case PFM_NET_IP_CHANGED:
        case PFM_IP_OBTAIN_FAILED:
        {
            break;
        }
        case PFM_SYS_REBOOT:
        {
            break;
        }
        case PFM_SYS_STARTED:
        {
            imAppSystemStartedCb();
            break;
        }
        case PFM_STUN_NAT_CHANGED:
        case PFM_AGENT_STATE_CHANGED:
        case PFM_WALLPAPER_CHANGED:
        case PFM_CLICK_TO_TALK_EVENT:
        case PFM_AUTOHEADSET_CONFIG_CHANGED:
        case PFM_MAC_CHECK_RESULT:
        case PFM_PHONE_LOCKDOWN:
        case PFM_MAC_SET_RESULT:
        case PFM_AGENT_SYNC_CHANGED:
        case PFM_DSSICON_CHANGED:
        case PFM_NOTIFY_PUSH_XML:
        case PFM_SSL_CONFIG_CHANGED:
        case PFM_CALL_FORWARDED:
        case PFM_USB_STATUS:
        {
            break;
        }
        default:
        {
            vSotInfo(imAppLogName, "unknown type=[%d]\n", pfmEvent->type);
            break;
        }
    }
    
    return 0;
}

STATIC int32_t imAppTr069EventProcessCb(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    int32_t curCallChan = 0;
    cfmCallState_e curCallState = CALL_STATE_IDLE;
    imCoreAppState_e curAppState = IMCORE_APP_STATE_IDLE;
    tr069Msg_t *tr069Event = NULL;
    
    tr069Event = (tr069Msg_t*)eventParam;
    if (NULL == tr069Event)
    {
        vSotDebug(imAppLogName, "param invalid\n");
        return -1;
    }

    vSotInfo(imAppLogName, "tr069Event=[%d]\n", tr069Event->type);
    curCallChan = imCallCallInfoGetCurrentChan();
    curCallState = imCallCallInfoGetCallState(curCallChan);
    curAppState = imAppGetCurrentState();
    
    switch (tr069Event->type)
    {
        case TR069_ACS_CONNECT_SUCCESS:
        {
            if (CALL_STATE_IDLE==curCallState && IMCORE_APP_STATE_IDLE==curAppState && !getPhoneSilentState())
            {
                char value[20];

                memset(value, 0, sizeof(value));
                configItemValueGet(TR069_CONF_TABLE_HEAD, "", TR069_TONE, value);
                if (atoi(value) > 0)
                {
                    imRingTonePlayWithoutStop(IM_TONE_TR069_CONN_SUCCESS);
                }
            }
            break;
        }
        default:
        {
            vSotInfo(imAppLogName, "tr069 event type=[%d]\n", tr069Event->type);
            break;
        }
    }

    return 0;
}
/**
 * @brief ate start process
 */
status_t imAppAteStartedProcess()
{
    gAppEventInfo.ateState = TRUE;
    
    return OK;
}

STATIC int32_t imAppAteStartEventProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMAPP_EVENT_ATE_START;

    imCoreMsgSend(&msg);
    
    logInfo(imAppLogName, "%s: ate start !\n", __FUNCTION__);
    return 0;
}

status_t imAppIpObtainSuccessProcess()
{
    return imCmdIpObtainSuccessProcess();
}

/**
 * @brief ate exit process
 */
status_t imAppAteExitProcess()
{
    gAppEventInfo.ateState = FALSE;

    imLedDsskeyStateUpdate(0);
    imLedStateUpdateNotify(1, DM_LED_CTL_INVALID, DM_LED_CTL_INVALID);
    
    return OK;
}

STATIC int32_t imAppAteExitEventProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMAPP_EVENT_ATE_EXIT;

    imCoreMsgSend(&msg);
    
    logInfo(imAppLogName, "%s: ate exit!\n", __FUNCTION__);
    
    return 0;
}

/**
 * @brief 版本升级
 * @param url 传入的url字符串(格式举例: "http://172.16.10.31:45678/ipcImage.z")
 */
STATIC void imAppXmlExecuteUpdate(char *url)
{
    char tempUrl[URL_LEN_MAX] = {0};
    char cmdStr[URL_LEN_MAX] = {0};
    char *pValueStr = NULL;
    
    if (NULL==url || 0==strlen(url))
    {
        vSotWarn(imAppLogName, "param error!\n");
        return;
    }

    pValueStr = uStrStripCrlf(url);
    if (NULL == pValueStr)
    {
        vSotWarn(imAppLogName, "param error!\n");
        return; 
    }

    pValueStr = uStrStripDoubleQoute(pValueStr);
    if (NULL == pValueStr)
    {
        vSotWarn(imAppLogName, "param error!\n");
        return; 
    }

    uStrSafeCopy(tempUrl, sizeof(tempUrl), pValueStr);
    snprintf(cmdStr, sizeof(cmdStr), "apPost %d -u %s", IM_APP_UPDATE_AUTOPROVISION_START, tempUrl);
    
    otaUpgradeStatePut(cmdStr, FALSE);
    taskDelay(10);
    exit(0);        
}
/**
 * @brief 设置系统时间
 * @param timeValue 传入的时间字符串(格式举例: "2019-10-29 16:39:00")
 */
STATIC void imAppXmlExecuteTimeSet(char *timeValue)
{
    char calendarStr[IM_APP_TIME_LEN] = {'\0'};
    char timeStr[IM_APP_TIME_LEN] = {'\0'};
    char calendar[IM_APP_TIME_SPLIT_NUM][IM_APP_TIME_PART_LEN_MAX];
    char time[IM_APP_TIME_SPLIT_NUM][IM_APP_TIME_PART_LEN_MAX];
    char valueBuf[IM_APP_CALENDAR_TIME_LEN_MAX] = {'\0'};
    char *space = NULL;
    char *pValueStr = NULL;

    if (NULL==timeValue || 0==strlen(timeValue))
    {
        vSotWarn(imAppLogName, "param error!\n");
        return;
    }

    pValueStr = uStrStripCrlf(timeValue);
    if (NULL == pValueStr)
    {
        vSotWarn(imAppLogName, "param error!\n");
        return; 
    }

    pValueStr = uStrStripDoubleQoute(pValueStr);
    if (NULL == pValueStr)
    {
        vSotWarn(imAppLogName, "param error!\n");
        return; 
    }
    
    uStrSafeCopy(valueBuf, sizeof(valueBuf), pValueStr);

    if (NULL != (space=strchr(valueBuf, ' ')))
    {
        uStrnSafeCopy(calendarStr, sizeof(calendarStr), valueBuf, space-valueBuf);
    }
    else
    {
        vSotWarn(imAppLogName, "value content error!\n");
        return;
    }

    memset(calendar, 0, sizeof(calendar));
    memset(time, 0, sizeof(time));

    uStrListGet(calendarStr, calendar, IM_APP_TIME_SPLIT_NUM, IM_APP_TIME_PART_LEN_MAX, IM_APP_CALENDRA_SPLIT_FLAG);
    pValueStr = space+1;
    while (pValueStr && (' ' == *(pValueStr)))
    {
        pValueStr++;
    }
    
    uStrSafeCopy(timeStr, sizeof(timeStr), pValueStr);
    uStrListGet(timeStr, time, IM_APP_TIME_SPLIT_NUM, IM_APP_TIME_PART_LEN_MAX, IM_APP_TIME_SPLIT_FLAG);

    if (atoi(calendar[0])<1970 || (atoi(calendar[1])<=0||atoi(calendar[1])>12) || (atoi(calendar[2])<=0||atoi(calendar[2])>31))
    {
        vSotWarn(imAppLogName, "calendar error! year = [%s], month = [%s], day = [%s]\n", calendar[0], calendar[1], calendar[2]);
        return;
    }

    if ((atoi(time[0])<0||atoi(time[0])>23) || (atoi(time[1])<0||atoi(time[1])>59) || (atoi(time[2])<0||atoi(time[2])>59))
    {
        vSotWarn(imAppLogName, "time error! hour = [%s], minute = [%s], second = [%s]\n", time[0], time[1], time[2]);
        return;
    }
    
    vSotDebug(imAppLogName, "time info: year = [%s], month = [%s], day = [%s], hour = [%s], minute = [%s], second = [%s]\n", calendar[0], calendar[1], calendar[2], time[0], time[1], time[2]);
    
    /* 手动设置时间取消钩选sntp */
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_ENABLE, "0");

    /* 通过push xml设置时间，不需要通过配置的接口，直接设置就行，并且不需要计算时区，DST */    
    tmSettingTimeManual(atoi(calendar[0]), atoi(calendar[1])-1, atoi(calendar[2]), atoi(time[0]), atoi(time[1]), atoi(time[2]), 0);
    uEventRaise(VCORE_TMSET_EVENT, NULL, 0); 
    configApplySave();
}

STATIC status_t imAppPushXmlExecuteCmd(char *cmd, char *value)
{
    int32_t size = 0;
    int32_t i = 0;
    
    if (NULL == cmd)
    {
        return ERROR;
    }
    
    size = sizeof(imAppXmlExecuteCmds)/sizeof(imAppXmlExecuteCmd_t);
    for (i=0; i<size; i++)
    {
        if (0 == strcasecmp(imAppXmlExecuteCmds[i].cmd, cmd))
        {
            imAppXmlExecuteCmds[i].executeFunc(value);
            return OK;
        }
    }

    return ERROR;
}

/**
 * @brief push xml的执行函数
 * @param item 传入的执行内容字符串(格式举例: URI="cmd:timeSet" time="2019-10-29 16:39:00")
 */
STATIC status_t imAppPushXmlExecuteProcess(char *item)
{
    char cmd[8] = {'\0'};
    char value[IM_APP_XML_VALUE_LEN_MAX] = {'\0'};
    char *pDQouteEnd = NULL;
    char *pCmdStr = NULL;
    
    if (NULL==item || 0==strlen(item))
    {
        vSotWarn(imAppLogName, "param error!\n");
        return ERROR;
    }
        vSotInfo(imAppLogName, "item=[%s]\n", item);

    if (NULL != (pCmdStr=strcasestr(item, IM_APP_PUSH_XML_CMD)))
    {
        char *pValueStr = NULL;

        pDQouteEnd = strchr(pCmdStr, '"');
        if (NULL == pDQouteEnd)
        {
            vSotWarn(imAppLogName, "xml content error!\n");
            return ERROR;
        }

        uStrnSafeCopy(cmd, sizeof(cmd), pCmdStr+strlen(IM_APP_PUSH_XML_CMD), pDQouteEnd-pCmdStr-strlen(IM_APP_PUSH_XML_CMD));

        pValueStr = strchr(pDQouteEnd, '=');
        if (NULL==pValueStr || NULL==pValueStr+1)
        {
            vSotWarn(imAppLogName, "xml content error!\n");
            return ERROR;
        }

        uStrSafeCopy(value, sizeof(value), pValueStr+1);

        vSotWarn(imAppLogName, "cmd=[%s], value=[%s]\n", cmd, value);

        imAppPushXmlExecuteCmd(cmd, value);
    }
    else
    {
        /* do nothing */
    }

    return OK;
}

/**
 * @brief imApp模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleInit()
{
    memset(&gAppEventInfo, 0, sizeof(imAppEventInfo_t));
    uEventCare(PFM_EVENT_REPORT_NAME, imAppPfmEventProcessCb, NULL);
    uEventCare(TR069_MSG_EVENT, imAppTr069EventProcessCb, NULL);
    uEventCare("ate.broadcast.event.ate.start", (EVENTPROCESS)imAppAteStartEventProcess, NULL);
    uEventCare("ate.broadcast.event.ate.exit", (EVENTPROCESS)imAppAteExitEventProcess, NULL);
    pushXmlExecuteProcessCbRegister(imAppPushXmlExecuteProcess);
    gAppStateMachine = uFsmCreate();

    imAppCmd(gAppStateMachine);
    //imAppAte(gAppStateMachine);
    imAppIdle(gAppStateMachine);
    imAppAgingTestEventCbRegister(gAppStateMachine);

    vSotDebug(imAppLogName, "imApp init finished!\n");
    return OK;
}

/**
 * @brief imApp模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleUnInit()
{
    if (gAppStateMachine)
    {
        uFsmDestroy(gAppStateMachine);
        gAppStateMachine = NULL;
    }
        
    vSotDebug(imAppLogName, "imApp Uninit finished!\n");
    
    return OK;
}
