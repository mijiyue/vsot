/**
 * @file imAppMain.c
 * @brief 负责处理非通话相关的事件
 * @author Candy 2018-12-04
 */

#include "imCoreMain.h"
#include "imAppApi.h"
#include "imApi.h"
#include "imCallApi.h"
#include "imCallConfig.h"

#include "nmApi.h"
#include "vSotBaseDefs.h"
#include "pfmEvent.h"
#include "uEvent.h"
#include "tr069Api.h"
#include "tr069Manager.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "pmProtocol.h"
#include "vSotConfigItem.h"
#include "osaTask.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IM_APP_ECHO_START_TIMEOUT 6
#define IM_APP_ECHO_ONIDLE_TIMEOUT 1

/**
 * @brief 网络相关的信息
 */
typedef struct
{
    bool_t cmdState;
    bool_t ateState;
    bool_t agingTest; /*老化测试*/
    bool_t echoState; /*local line in echo state*/
    bool_t netRingState;
    
}imAppEventInfo_t;

STATIC char *imAppLogName = "vsot.imCore.appMain";
STATIC imAppEventInfo_t gAppEventInfo;
STATIC uStatemachine_t *gAppStateMachine = NULL;

STATIC status_t imAppCfmPortConfigValueSet(int subIndex, const char *Name, int value);
STATIC void imAppCfmPortConfigValueGet(int subIndex, const char *name, int32_t *value);
STATIC void imAppSipLineListValueGet(int index, const char *name, int32_t *value);
STATIC status_t imAppIdleKeyProcess(imCoreKeyEvent_t *keyEvent);
STATIC void imAppIdle(uStatemachine_t *imAppStateMachine);
STATIC int32_t imAppNetStateIsExist(nmNetworkState_e state);
void imAppNetEventUpdate();


STATIC status_t imAppNetStateUpdate(imCoreEventType_e netEvent)
{
    imCoreMsg_t msg;
    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = netEvent;
    imCoreMsgSend(&msg);
    
    return OK;
}

STATIC status_t imAppNetConnectedEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    imAppNetStateUpdate(IMAPP_EVENT_NET_CONNETED); 
    uEventClear(NM_EVENT_NET_CONNECTED, imAppNetConnectedEventProcess, NULL);
    return OK;
}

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

status_t imAppStateComeBackIdle()
{
    imCoreMsg_t msg;

    vSotInfo(imAppLogName, "%s : state machine come back idle.\n", __FUNCTION__);
    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMAPP_EVENT_COMEBACK_IDLE;

    imCoreMsgSend(&msg);
    return OK;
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
    else if (TRUE == gAppEventInfo.echoState)
    {
        return IMCORE_APP_STATE_LINEIN_ECHO;
    }
    
    return IMCORE_APP_STATE_IDLE;
}

void imAppSetCmdState(bool_t value)
{
    gAppEventInfo.cmdState = value;

    if (imAppGetCurrentState() == IMCORE_APP_STATE_IDLE)
    {
        imAppStateComeBackIdle();
    }
}

void imAppSetAgingTestState(bool_t value)
{
    gAppEventInfo.agingTest = value;
}

void imAppSetLineInEchoState(bool_t value)
{
    gAppEventInfo.echoState = value;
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

STATIC void *imAppLineInEchoStart()
{
    uFsmExecute(gAppStateMachine, IMAPP_EVENT_SYSTEM_STARTED, imAppGetCurrentState(), NULL);
}

STATIC void *imAppLineInEchoOnIdle()
{
    uFsmExecute(gAppStateMachine, IMAPP_EVENT_COMEBACK_IDLE, imAppGetCurrentState(), NULL);
}


status_t imAppLineInEchoProcess(imCoreMsg_t msg)
{
    switch (msg.event)
    {
        case IMAPP_EVENT_SYSTEM_STARTED:
        {
            uTimerAddSec((void *)imAppLineInEchoStart, NULL, IM_APP_ECHO_START_TIMEOUT);
            break;
        }
        case IMCALL_EVENT_CALL_CHANGED:
        case IMCALL_EVENT_CONFIG_CHANGED:
        case IMAPP_EVENT_ATE_START:
        {
            uFsmExecute(gAppStateMachine, msg.event, imAppGetCurrentState(), NULL);
            break;
        }
        case IMAPP_EVENT_COMEBACK_IDLE:
        {
            uTimerAddSec((void *)imAppLineInEchoOnIdle, NULL, IM_APP_ECHO_ONIDLE_TIMEOUT);
            break;
        }
    }

    return OK;
}

status_t imAppGetSystemRingPath(char* fullPath, int32_t size)
{    
    char configName[CONFIG_ITEM_NAME_LEN_MAX] = {0};
    char configValue[CONFIG_ITEM_VALUE_LEN_MAX] = {0};

    if (fullPath == NULL || size <= 0)
    {     
        vSotDebug(imAppLogName, "Invalid argument !\n");
        return ERROR;
    }
    
    snprintf(configName, sizeof(configName), "P1 %s", CONFIG_CFM_BOOT_UP_TONE);
    configItemValueGet(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, configName, configValue);  

    if (strcmp(configValue, "0") == 0)
    {
        return OK;
    }
    else if (strcmp(configValue, "1") == 0)
    {
        snprintf(fullPath, size, "%s", imToneRingNameGetByType(IM_TONE_BOOT));
    }
    else 
    {
        snprintf(fullPath, size, "%s", configValue);
    }
    
    return OK;
}

/**
 * @brief 系统启动完成需要处理的事情
 */
status_t imAppSystemStartedProcess()
{
    char fullPath[FILE_PATH_LEN_MAX];
    
    if (gAppEventInfo.ateState == TRUE)
    {
        return OK;
    }

    memset(fullPath, 0, sizeof(fullPath));
    imAppGetSystemRingPath(fullPath, sizeof(fullPath));
    
    if(strlen(fullPath) == 0)
    {
       imAppNetEventUpdate();
    }
    else
    {       
       gAppEventInfo.netRingState = TRUE;
       if (OK != imRingTonePlayWithTimes(IM_TONE_BOOT, fullPath, NULL, 1))
       {
          imAppNetEventUpdate();
       }
    }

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
    char fullPath[FILE_PATH_LEN_MAX];
    char ringName[FILE_PATH_LEN_MAX];
    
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
        case PFM_RING_RESULT:
        {
            imRingToneEndNotify(pfmEvent);
            if (gAppEventInfo.netRingState == TRUE && gAppEventInfo.ateState == FALSE)
            {
                memset(ringName, 0, FILE_PATH_LEN_MAX);
                memset(ringName, 0, FILE_PATH_LEN_MAX);
                imAppGetSystemRingPath(ringName, sizeof(ringName));                
                pfmRingNameCheck(ringName, fullPath);
                if (strcmp(fullPath, pfmEvent->u.ringResult.ringPath) == 0)
                {
                    imAppNetEventUpdate();
                }
            }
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

STATIC int32_t imAppNetStateIsExist(nmNetworkState_e state)
{
    nmNetType_e i;
    int32_t num = 0;
    nmNetworkInfo_t* network;
    
    for (i = 0; i < NM_NET_TYPE_MAX; i++)
    {
        network = nmGetNetworkInfo(i);
        if (network == NULL)
        {
            continue;
        }

        if (network->mState == state)
        {
            num++;
        }
    }

    return num;
}

void imAppNetEventUpdate()
{        
    gAppEventInfo.netRingState = FALSE;
    
    if (imAppNetStateIsExist(NM_STATE_CONNECTED) > 0)
    {
        imAppNetStateUpdate(IMAPP_EVENT_NET_CONNETED);
    }
    else
    {
        imAppNetStateUpdate(IMAPP_EVENT_NET_DISCONNETCED);
        uEventCare(NM_EVENT_NET_CONNECTED, imAppNetConnectedEventProcess, NULL);
    }
}

status_t imAppNetConnectedProcess()
{
    char configName[CONFIG_ITEM_NAME_LEN_MAX] = {0};
    char configValue[CONFIG_ITEM_VALUE_LEN_MAX] = {0};    
    char fullPath[FILE_PATH_LEN_MAX];

    if (gAppEventInfo.ateState == TRUE)
    {
        return OK;
    }

    snprintf(configName, sizeof(configName), "P1 %s", CONFIG_CFM_NETWORK_CONNECTED_TONE);
    configItemValueGet(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, configName, configValue);  
    if(strcmp("0", configValue) == 0)
    {
       return OK;
    }

    if(strcmp("1", configValue) == 0)
    {
       memset(fullPath, 0, FILE_PATH_LEN_MAX);
       snprintf(configValue,CONFIG_ITEM_VALUE_LEN_MAX, "%s", imToneRingNameGetByType(IM_TONE_NET_CONN));
	   imToneGetRingPathByCurrentLang(configValue, fullPath, sizeof(fullPath));

	   if (strlen(fullPath) == 0 || OK != imRingTonePlayWithTimes(IM_TONE_NET_CONN, configValue, fullPath, 1))
	   {
	      vSotDebug(imAppLogName, "play net conneted ring error\n");
	   }
    }
    else
    {
	   imRingTonePlayWithTimes(IM_TONE_NET_CONN, configValue, NULL, 1);
    }
    
    return OK;
}

status_t imAppNetDisconnectedProcess()
{
    char configName[CONFIG_ITEM_NAME_LEN_MAX] = {0};
    char configValue[CONFIG_ITEM_VALUE_LEN_MAX] = {0};
    char language[64] = {0};
    char fullPath[FILE_PATH_LEN_MAX];

    if (gAppEventInfo.ateState == TRUE)
    {
        return OK;
    }
    
    snprintf(configName, sizeof(configName), "P1 %s", CONFIG_CFM_NETWORK_DISCONNECT_TONE);
    configItemValueGet(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, configName, configValue);  
    if(strcmp("0", configValue) == 0)
    {
       return OK;
    }

    if(strcmp("1", configValue) == 0)
    {
       memset(fullPath, 0, FILE_PATH_LEN_MAX);
	   configItemValueGetWithLen(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_DEFAULTLLANGUAGE, language, sizeof(language));
	   if (0 == strlen(language) || 0 == strcmp(language, "en"))
	   {
	       snprintf(configValue,CONFIG_ITEM_VALUE_LEN_MAX, "%s", "networkDisconncted.wav");
	       imToneGetRingPathByCurrentLang(configValue, fullPath, sizeof(fullPath));
	   }
	   else
	   {
	       snprintf(configValue,CONFIG_ITEM_VALUE_LEN_MAX, "%s", "netDisconnect.wav");
	       imToneGetRingPathByCurrentLang(configValue, fullPath, sizeof(fullPath));
	   }

	   if (strlen(fullPath) == 0 || OK != imRingTonePlayWithTimes(IM_TONE_NET_DISCONN, configValue, fullPath, 1))
          {
	      vSotDebug(imAppLogName, "play net Disconnet ring error\n");
	   }
    }
    else
    {
	   imRingTonePlayWithTimes(IM_TONE_NET_DISCONN, configValue, NULL, 1);
    }

    return OK;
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
    
    if (imAppGetCurrentState() == IMCORE_APP_STATE_IDLE)
    {
        imAppStateComeBackIdle();
    }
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

STATIC void imAppLineInEchoStartCb(void *arg)
{
    int32_t val = imCallConfigGetEnableLinein();
    int32_t curCallChan = imCallCallInfoGetCurrentChan();
    cfmCallState_e curCallState = imCallCallInfoGetCallState(curCallChan);

    logInfo(imAppLogName, "%s: line in val = [%d] : curCallState = [%d].\n", __FUNCTION__, val, curCallState);

    if ((val == IMAPP_LINEIN_LOCAL_PLAYBACK || val == IMAPP_LINEIN_ALL) && (curCallState == CALL_STATE_IDLE))
    {
        logInfo(imAppLogName, "%s: line in voice echo start.\n", __FUNCTION__);
        imCoreSetEnableLineIn(LINEIN_ENABLE_AEC_DISABLE);            /*使能line in,关闭AEC*/
        imAppSetLineInEchoState(TRUE);          /*进入line in echo 状态*/
        imLineInVoiceEcho(TRUE);                /*开启回环*/
        imLineoutControlProcess(curCallChan, curCallState); /*判断是否开始lineout*/
    }
}

void imAppLineInEchoStopUnconditional(void *arg)
{
    logInfo(imAppLogName, "%s: line in voice echo stop.\n", __FUNCTION__);
    imLineInVoiceEcho(FALSE);
    imAppSetLineInEchoState(FALSE);
    imCoreSetEnableLineIn(LINEIN_DISABLE_ONLY);   /*关闭line in*/
}

STATIC void imAppLineInEchoStopCb(void *arg)
{
    int32_t val = imCallConfigGetEnableLinein();
    if (val == IMAPP_LINEIN_DISABLE || val == IMAPP_LINEIN_TALKING)
    {
        imAppLineInEchoStopUnconditional(NULL);
    }
}

STATIC status_t imAppLineInEchoVolumeProcess(bool_t on)
{
    int32_t volume = 0;
    char vol[2];

    volume = configItemValueGetInteger(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_VOL);

    if (TRUE == on)
    {
        volume++;
    }
    else
    {
        volume--;
    }

    if (volume>=0 && volume <=9)
    {
        memset(vol, 0, sizeof(vol));
        snprintf(vol, sizeof(vol), "%d", volume);
        if (OK == configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_VOL, vol))
        {
            return configApplySave();
        }
    }

    return OK;
}


STATIC void imAppLineInEchoKeyCb(imCoreKeyEvent_t *keyEvent)
{
    vCoreKey_e newKey = 0;
    int32_t volume = 0;

    if (keyEvent == NULL)
    {
        return;
    }
    newKey = keyEvent->key;
    newKey = imAppLineInEchoGetKey(keyEvent->key, keyEvent->status);
    if (newKey != keyEvent->key)
    {
        if (newKey == KEY_VOLUME_DOWN && keyEvent->status == KEY_STATUS_RELEASED)
        {
            imAppLineInEchoVolumeProcess(FALSE);
        }
        else if (newKey == KEY_VOLUME_UP && keyEvent->status == KEY_STATUS_RELEASED)
        {
            imAppLineInEchoVolumeProcess(TRUE);
        }
    }

    if (newKey != KEY_VOLUME_DOWN && newKey != KEY_VOLUME_UP && keyEvent->status == KEY_STATUS_RELEASED)
    {
        logInfo(imAppLogName, "%s: stop echo when another key pressed.\n", __FUNCTION__);
        imAppLineInEchoStopUnconditional(NULL);
    }
}

STATIC void imAppLineInEcho(uStatemachine_t *imAppStateMachine)
{
    if (NULL == imAppStateMachine)
    {
        vSotError(imAppLogName, "imAppCmd imAppStateMachine get error.\n");
        return;
    }

    uFsmAdd(imAppStateMachine, IMAPP_EVENT_SYSTEM_STARTED, IMCORE_APP_STATE_IDLE, (ufsmMethodCb)imAppLineInEchoStartCb);
    uFsmAdd(imAppStateMachine, IMCALL_EVENT_CONFIG_CHANGED, IMCORE_APP_STATE_LINEIN_ECHO, (ufsmMethodCb)imAppLineInEchoStopCb);
    uFsmAdd(imAppStateMachine, IMCALL_EVENT_CONFIG_CHANGED, IMCORE_APP_STATE_IDLE, (ufsmMethodCb)imAppLineInEchoStartCb);
    uFsmAdd(imAppStateMachine, IMCALL_EVENT_CALL_CHANGED, IMCORE_APP_STATE_LINEIN_ECHO, (ufsmMethodCb)imAppLineInEchoStopUnconditional);
    uFsmAdd(imAppStateMachine, IMAPP_EVENT_ATE_START, IMCORE_APP_STATE_LINEIN_ECHO, (ufsmMethodCb)imAppLineInEchoStopUnconditional);
    uFsmAdd(imAppStateMachine, IMAPP_EVENT_COMEBACK_IDLE, IMCORE_APP_STATE_IDLE, (ufsmMethodCb)imAppLineInEchoStartCb);
    uFsmAdd(imAppStateMachine, IMCALL_EVENT_KEY, IMCORE_APP_STATE_LINEIN_ECHO, (ufsmMethodCb)imAppLineInEchoKeyCb);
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
    uEventCare("ate.broadcast.event.localate.start", (EVENTPROCESS)imAppAteStartEventProcess, NULL);
    uEventCare("ate.broadcast.event.localate.exit", (EVENTPROCESS)imAppAteExitEventProcess, NULL);
    gAppStateMachine = uFsmCreate();

    imAppCmd(gAppStateMachine);
    //imAppAte(gAppStateMachine);
    imAppIdle(gAppStateMachine);
    imAppLineInEcho(gAppStateMachine);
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
