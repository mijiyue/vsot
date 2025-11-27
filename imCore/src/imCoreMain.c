/**
 * @file imCoreMain.c
 * @brief vSot的主处理函数
 * @author Candy 2018-12-03
 */

#include "imApi.h"
#include "imAppApi.h"
#include "imCallApi.h"
#include "imCallConfig.h"
#include "imCoreMain.h"
#include "imLedApi.h"
#include "imCmdApi.h"

#include "cfmApi.h"
#include "coreKeyDefs.h"
#include "vSotBaseDefs.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "osaSem.h"
#include "pfmSoftkey.h"
#include "dmApi.h"
#include "vcoreReboot.h"
#include "caApi.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "dsskeyApi.h"
#include "storageReset.h"
#include "imDeviceApi.h"
#include "pfmCallLog.h"
#include "nmApi.h"
#include "osaSystem.h"
#include "uMem.h"

#include "backlightApi.h"
#include "uEvent.h"
#include "uiConfig.h"

#include "vSotConfigItem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IMCORE_TASK_NAME            "imCoreTask"
#define IMCORE_TASK_PRIORITY        104
#define IMCORE_TASK_STACK_SIZE      10*1024
#define IMCORE_MSG_NUM_MAX          128
#define IMCORE_DSSKEY_STR_LEN       16

STATIC char *imCoreLogName = "vsot.imCore.coreMain";
STATIC bool_t gImCoreInitialized = FALSE;
STATIC MSG_Q_ID gImCoreMsgQ = NULL;
STATIC vCoreKey_e gImCoreFristKey = KEY_INVALID;
STATIC lineInAndAecState_e gImCoreSetLineIn = LINEIN_DISABLE_ONLY;
STATIC cfmKeyEventNotifyCb gImCoreKeyCb = NULL;

STATIC void imCoreDndStartProcess()
{
    char itemName[VSOT_ITEM_NAME_MAX_LEN] = {'\0'};
    char itemValue[VSOT_VALUE_MAX_LEN] = {'\0'};
    char setDndValue[VSOT_VALUE_MAX_LEN] = {'\0'};
    
    sprintf(itemName, "%s1 %s", PORT_PREFIX, CONFIG_CFM_DND_MODE);
    configItemValueGet(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, itemName, itemValue);
    if (atoi(itemValue) == 1 || atoi(itemValue) == 2)
    {
        sprintf(setDndValue,"%d", 0);
    }
    else 
    {
        sprintf(setDndValue,"%d", 1);
    }

    configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, itemName, setDndValue);
    configApply();
    configSave();
}

STATIC SOFTKEY_STATE imCoreSoftkeyStateGetByCallState(cfmCallState_e curCallState)
{
    switch(curCallState)
    {
        case CALL_STATE_IDLE:      return SOFTKEY_STATE_IDLE;
        case CALL_STATE_INCOMING:  return SOFTKEY_STATE_IDLE;
        case CALL_STATE_PREDIAL:   return SOFTKEY_STATE_DIALER_PRE;
        case CALL_STATE_DIALING:
        {
            /*取dialing 子状态判断 SOFTKEY_STATE_DIALER_XFER SOFTKEY_STATE_DIALER_CFWD*/
            return SOFTKEY_STATE_DIALER;
        }
        case CALL_STATE_TRYING:    return SOFTKEY_STATE_ALERTING;
        case CALL_STATE_ALERTING:  return SOFTKEY_STATE_ALERTING; 
        case CALL_STATE_RECEIVED:  return SOFTKEY_STATE_IDLE;
        case CALL_STATE_RING:      return SOFTKEY_STATE_RING;
        case CALL_STATE_HELD:
        case CALL_STATE_HOLDING:
        case CALL_STATE_TALKING:
        {
            /*判断是否当前是否是三方，返回SOFTKEY_STATE_CONFERENCE*/
            /*判断是否有后台ring，返回SOFTKEY_STATE_WAITING*/
            return SOFTKEY_STATE_TALKING;
        }
        case CALL_STATE_TRANSFERRING: return SOFTKEY_STATE_XFERALERTING;
        case CALL_STATE_ENDING:    return SOFTKEY_STATE_ENDING;
        default:
        {
            return SOFTKEY_STATE_INVALID;
        }
        
    }
    
}

STATIC vCoreKey_e imCoreSoftkeyGetKeyValue(vCoreKey_e keyType, vCoreKeyStatus_e status, cfmCallState_e curCallState)
{
    SOFTKEY_STATE state = 0;
    softkey_set softkey;
    int32_t index = 0;

    memset(&softkey, 0, sizeof(softkey_set));
    state = imCoreSoftkeyStateGetByCallState(curCallState);
    getSoftkeyValueByState(state, &softkey);

    index = keyType-KEY_SOFT1;
    if (index<0 || index>softkey.count)
    {
        return keyType;
    }

    return softkey.softkeyUnit[index].softkeyValue;
}

STATIC SOFTKEY_STATE imCallStateToProgramKeyState()
{
    cfmCallState_e callState = CALL_STATE_IDLE;
    cfmPhoneState_e phoneState = PHONE_STATE_IDLE;
    int32_t curChan = 0;
    cfmConfInfo_t *confInfo = NULL;

    curChan = currentCallGet();
    confInfo = cfmConfInfoGet(curChan);
    if (NULL != confInfo)
    {
        if(CONF_STATE_RUNNING == confInfo->confState)
        {
            return SOFTKEY_CALL_CLICK;
        }
        else
        {
            return SOFTKEY_DESKTOP_CLICK;
        }
    }

    callState = cfmCallStateGet(curChan);
    switch(callState)
    {
        case CALL_STATE_TRYING:
        case CALL_STATE_ALERTING:
        { 
            return SOFTKEY_ALERTING_CLICK;
        }
        case CALL_STATE_PREDIAL:
        case CALL_STATE_DIALING:
        {
            return SOFTKEY_DIALER_CLICK;
        }
        case CALL_STATE_IDLE:
        case CALL_STATE_ENDING:
        {
            return SOFTKEY_DESKTOP_CLICK;
        }
        case CALL_STATE_RING:
        {
            return SOFTKEY_RING_CLICK;
        }
        case CALL_STATE_TALKING:
        case CALL_STATE_HOLDING:
        case CALL_STATE_HELD:    
        {
            if (caInfoHaveRingCall() > 0)
            {
                return SOFTKEY_RING_CLICK;
            }
            else
            {
                return SOFTKEY_CALL_CLICK;
            }
        }
        default:
        {
            return SOFTKEY_CALL_CLICK;
        }
    }

    return SOFTKEY_STATE_INVALID;
    
}

vCoreKey_e imCoreSoftKeyGetProgramKey(vCoreKey_e key, vCoreKeyStatus_e keyState, SOFTKEY_STATE softState)
{
    vCoreKeyStatus_e status = KEY_STATUS_RELEASED;

    //if (KEY_ARROW_UP==key || KEY_ARROW_DOWN==key || KEY_ARROW_LEFT==key || KEY_ARROW_RIGHT==key)
    if(KEY_RESET != key && KEY_STATUS_LONGLONG_CLICKED != keyState)
    {
        /* 平台不转义press状态的按键，但是vsot需要转义; ptt需要转义LONG_RELEASED状态 */
        if (KEY_STATUS_PRESSED==keyState || KEY_STATUS_LONG_RELEASED==keyState)
        {
            status = KEY_STATUS_RELEASED;
        }
        else
        {
            status = keyState;
        }
        
        return pfmSoftKeyGetProgramKey(key, status, softState);
    }
    return key;

}
/**
 * @brief 所有的按键都经过这里分发
 * @param keyType 按键值
 * @param isDown 按键按下或者抬起
 * @return OK/ERROR
 */
STATIC status_t imCoreKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    int32_t num = 0;
    imCoreAppState_e curAppState = IMCORE_APP_STATE_IDLE;
    cfmCallState_e curCallState = CALL_STATE_IDLE;
    SOFTKEY_STATE softKeyState = SOFTKEY_STATE_INVALID;
    int32_t curCallChan = 0;
    vCoreKey_e newKey = 0;
    vCoreKey_e sosKey = 0;
    vCoreKey_e softDssKey1 = 0;
    int32_t isSosKey = 0;
    char keyString[IMCORE_DSSKEY_STR_LEN] = {'\0'};
    char dsskeyStr[IMCORE_DSSKEY_STR_LEN] = {'\0'};
    imCallTamperReuse_e type = 0;
    char mac[MAC_LEN_MAX];
    cfmConfInfo_t *confInfo = NULL;

    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITH_COLON);
    
    if (gImCoreKeyCb && gImCoreKeyCb(keyType, status)==OK)
    {
        vSotInfo(imCoreLogName, "%s Other module processing.\n", __FUNCTION__);
        return OK;
    }
    
    cfmKeyCodeToString(keyType, keyString, sizeof(keyString));
    vSotDebug(imCoreLogName, "key=[%s].\n", keyString);

    curCallChan = imCallCallInfoGetCurrentChan();
    confInfo = cfmConfInfoGet(curCallChan);
    if(NULL != confInfo)
    {
        if(CONF_STATE_RUNNING == confInfo->confState)
        {
            curCallState = CALL_STATE_TALKING;
        }
        else
        {
            curCallState = CALL_STATE_IDLE;
        }
    }
    else
    {
        curCallState = imCallCallInfoGetCallState(curCallChan);
    }

    curAppState = imAppGetCurrentState();
    if (IMCORE_APP_STATE_IDLE == curAppState)
    {
        /*SOS键 处理*/
        sosKey = imCoreSoftKeyGetProgramKey(keyType, status, SOFTKEY_DESKTOP_CLICK);
        if(KEY_SOFTDSS_1 <= sosKey && sosKey <= KEY_SOFTDSS_MAX)
        {
            dsskeyInfoMemoryKeyGetType(sosKey - KEY_SOFTDSS_1);
            if(MEMORY_FUNC_SOS == dsskeyInfoMemoryKeyGetType(sosKey - KEY_SOFTDSS_1))
            {
                isSosKey = TRUE;
            }
            else
            {
                isSosKey = FALSE;
            }
        }
        else
        {
            isSosKey = FALSE;
        }

        if (TRUE==nmDefaultMacCheck() || 0==strncmp(mac, RANDOM_MAC, 8))
        {
            softDssKey1 = imCoreSoftKeyGetProgramKey(keyType, status, SOFTKEY_DESKTOP_CLICK);
            if(KEY_SOFTDSS_1 == softDssKey1 && KEY_STATUS_RELEASED == status)
            {
                // dmLedCtl(DM_LED_SYSTEM, DM_LED_CTL_ON, DM_LED_COLOR_GREEN, 0, 0);
                // imSpkTypeChangeProcess(IM_EXTERNAL_SPK_8_15);
                // if(0 == configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_RING_VOL, "9"))
                // {
                //     configApplySave();
                // }

                imAgingTestStartProcess();
                gImCoreFristKey = KEY_INVALID;
                return OK;
            }
        }

        softKeyState = imCallStateToProgramKeyState();
        newKey = imCoreSoftKeyGetProgramKey(keyType, status, softKeyState);

        vSotInfo(imCoreLogName, "softKeyState=[%d], newKey=[%d].\n", softKeyState, newKey);
        if(isSosKey == TRUE)
        {
            newKey = sosKey;
        }
        if (newKey != keyType)
        {
            if (status == KEY_STATUS_RELEASED || status == KEY_STATUS_LONG_CLICKED)
            {
                snprintf(dsskeyStr, sizeof(dsskeyStr), "%d",  newKey);   
                uEventRaise(IM_EVENT_DSSKEY_EVENT, (int32_t *)dsskeyStr, sizeof(dsskeyStr));
            }
            
            if (KEY_STATUS_LONG_RELEASED == status && gImCoreFristKey >= KEY_SOFTDSS_1 && gImCoreFristKey <= KEY_EXTERN_MAX)
            {
                newKey = gImCoreFristKey;
            }
            
            if (newKey>=KEY_SOFTDSS_1 && newKey<=KEY_EXTERN_MAX)
            {
                vCoreKeyRaiseInfo_t keyInfo;

                if (KEY_STATUS_PRESSED == status && (gImCoreFristKey < KEY_SOFTDSS_1 || KEY_EXTERN_MAX < gImCoreFristKey))
                {
                    gImCoreFristKey = newKey;
                }

                if (CALL_STATE_IDLE == curCallState && KEY_STATUS_LONG_CLICKED == status)
                {
                    dmKeyGenerateJob(newKey);
                }
                
                memset(&keyInfo, 0, sizeof(vCoreKeyRaiseInfo_t));
                keyInfo.key = newKey;
                keyInfo.keyStatus = status;
                uEventRaise(DM_EVENT_NAME_KEY, (int32_t *)&keyInfo, sizeof(vCoreKeyRaiseInfo_t));

                if ((KEY_STATUS_RELEASED == status || KEY_STATUS_LONG_RELEASED == status) && (gImCoreFristKey == newKey))
                {
                    gImCoreFristKey = KEY_INVALID;
                }

            	return OK;
            }
            else
            {
                keyType = newKey;
            }
        }
    }

    if (KEY_TAMPER == keyType)
    {
        type = imCallConfigGetTamperReuseType();
        if (IMCALL_TAMPER_TAMPER == type)
        {
            if ((status==KEY_STATUS_PRESSED) || (status==KEY_STATUS_LONG_RELEASED))
            {
                imDeviceTamperStatusNotify(IM_TAMPER_STATE_ON);
                return OK;
            }
        }
        else if (IMCALL_TAMPER_HANDSET == type)
        {
            vCoreKeyRaiseInfo_t keyInfo;

            memset(&keyInfo, 0, sizeof(vCoreKeyRaiseInfo_t));
            keyInfo.key = KEY_HANDSET;
            keyInfo.keyStatus = status;
            uEventRaise(DM_EVENT_NAME_KEY, (int32_t *)&keyInfo, sizeof(vCoreKeyRaiseInfo_t));
            return OK;
        }

        return OK;
    }

    if (KEY_INPUT1<=keyType && keyType<=KEY_INPUT_MAX)
    {
        int32_t index = 0;

        index = keyType-KEY_INPUT1+1;
        if ((status==KEY_STATUS_RELEASED) || (status==KEY_STATUS_LONG_RELEASED))
        {
            imDeviceInputStatusNotify(index, IM_INPUT_STATE_HIGH);
        }
        else
        {
            imDeviceInputStatusNotify(index, IM_INPUT_STATE_LOW);
        }

        return OK;
    }

    if (KEY_WIRELESS <= keyType && keyType <= KEY_WIRELESS_MAX)
    {
        snprintf(dsskeyStr, sizeof(dsskeyStr), "%d",  newKey);   
        uEventRaise(IM_EVENT_DSSKEY_EVENT, (int32_t *)dsskeyStr, sizeof(dsskeyStr));
    }

    if (KEY_SENSITIVE == keyType)
    {
        if (KEY_STATUS_RELEASED == status)
        {
            int32_t ioStatus = 1;
            uEventRaise("IM_EVENT_DETECTION_LIGHT_CHANGED", &ioStatus, sizeof(ioStatus));
        }
        else if (KEY_STATUS_PRESSED == status)
        {
            int32_t ioStatus = 0;
            uEventRaise("IM_EVENT_DETECTION_LIGHT_CHANGED", &ioStatus, sizeof(ioStatus));
        }
        else
        {
            /*do nothing*/
        }
        
        return OK;
    }

    if (KEY_VOLUME_DOWN==keyType)
    {
        if (KEY_STATUS_RELEASED==status)
        {
            return imCallVolumeKeyProcess(FALSE);
        }
        else
        {
            if (KEY_STATUS_LONG_CLICKED != status)
            {
                return OK;
            }
        }
    }
    else if (KEY_VOLUME_UP==keyType)
    {
        if (KEY_STATUS_RELEASED==status)
        {
            return imCallVolumeKeyProcess(TRUE);
        }
        else
        {
            return OK;
        }
    }
    if (KEY_VOLUME_CIRCLE==keyType)
    {
        if (KEY_STATUS_RELEASED==status)
        {   
            return imCallVolumeCircleKeyProcess();
        }
        else if(KEY_STATUS_LONG_CLICKED==status)
        {
            return imCallVolumeCircleLongKeyProcess();
        }
        else
        {
            return OK;
        }
    }
    else if (KEY_MUTE==keyType)
    {
        if (KEY_STATUS_RELEASED==status)
        {
            if (CALL_STATE_TALKING==curCallState)
            {
                return phoneMute(!getPhoneMuteState());
            }
            else if (CALL_STATE_IDLE==curCallState || CALL_STATE_RING==curCallState)
            {
                return phoneSilent(!getPhoneSilentState());
            }
        }
        else
        {
            return OK;
        }
    }
    else if (KEY_RESET == keyType)
    {
        if (KEY_STATUS_LONGLONG_CLICKED == status)
        {
            vSotInfo(imCoreLogName, " reset now.......\n");
            storageReset(STORAGE_RESET_ALL);
            imToneAndRingStop();
            sleep(2);
            vSystem("reboot");

            return OK;
        }
        else if (KEY_STATUS_PRESSED == status)
        {
            //do nothing
        }
    }
    
    if (keyType>=KEY_SOFT1 && keyType<=KEY_SOFT10)
    {
        keyType = imCoreSoftkeyGetKeyValue(keyType, status, curCallState);
        
        return dmKeyGenerateProcess(keyType, status);
    }

    vSotDebug(imCoreLogName, "curCallChan=[%d], curCallState=[%d], keyType=[%d], keyStatus=[%d].\n", curCallChan, curCallState, keyType, status);
    
    if (CALL_STATE_IDLE != curCallState)
    {        
        /*通话中的键都给CA处理*/
        return imCallKeyPrcocess(keyType, status);
    }
    else
    {
        curAppState = imAppGetCurrentState();
        if (IMCORE_APP_STATE_IDLE != curAppState)
        {
            /*非通话中的按键都交给APP处理*/
            imAppKeyPrcocess(keyType, status);
        }
        else
        {
            if ((keyType>=KEY_1) && (keyType<=KEY_POUND))
            {
                /*根据配置判断是开门还是拨号*/
                if (0)
                {
                }
                else
                {
                    return imCallKeyPrcocess(keyType, status);
                }
            }
            else if (KEY_DNDON==keyType || KEY_DNDOFF==keyType)
            {
                if (KEY_STATUS_RELEASED==status)
                {
                    return imAppKeyPrcocess(keyType, status);
                }
                else
                {
                    return OK;
                }
            }
            else if (KEY_REBOOT == keyType)
            {
                if (KEY_STATUS_RELEASED==status)
                {
                    vcoreReboot(VCORE_REBOOT_SYS);

                    return OK;
                }
                else
                {
                    return OK;
                }
            }
            else if (KEY_MENU==keyType && KEY_STATUS_LONG_CLICKED==status)
            {
                imCmdStartProcess();
            }
            else if (KEY_VOLUME_DOWN==keyType && KEY_STATUS_LONG_CLICKED==status)
            {
                imReadIPStartProcess();
            }
            else if (KEY_RESET == keyType || KEY_AGING_TEST == keyType)
            {
                if ((KEY_RESET == keyType && KEY_STATUS_RELEASED == status && (TRUE==nmDefaultMacCheck() || 0==strncmp(mac, RANDOM_MAC, 8)))||
                    (KEY_AGING_TEST == keyType && KEY_STATUS_RELEASED == status))/*H1000出厂后老化不需要默认MAC*/
                {
                    dmLedCtl(DM_LED_SYSTEM, DM_LED_CTL_ON, DM_LED_COLOR_GREEN, 0, 0);
                    imSpkTypeChangeProcess(IM_EXTERNAL_SPK_8_15);
                    if(0 == configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_RING_VOL, "9"))
                    {
                        configApplySave();
                    }
                    imAgingTestStartProcess();
                    return OK;
                }
                else if(KEY_RESET == keyType && KEY_STATUS_LONG_CLICKED == status)
                {
                    imCmdStartProcess();
                }
                else
                {
                    return OK;
                }
            }
            else if (KEY_REDIAL == keyType)
            {
                if (KEY_STATUS_RELEASED == status)
                {
                    pfmCallLogInfo_t *callLog = NULL;
                    cfmDialedNumInfo_t numInfo = {0};
            
                    callLog = pfmRedialInfoGet();
                    if (NULL == callLog)
                    {
                        logDebug(imCoreLogName, "%s: getCallLogLastInfo ERROR.\n", __FUNCTION__);
                        return ERROR;
                    }
                    cfmNumInfoInitByNone(&numInfo);
                    numInfo.line = callLog->line;
                    numInfo.cursor = strlen(callLog->number);
                    numInfo.mediaType = CALL_MEDIA_TYPE_DEFAULT;
                    snprintf(numInfo.dialedNumber, sizeof(numInfo.dialedNumber), "%s", callLog->number);
                    uFree(callLog);
                    return makeCall(&numInfo);
                }
                else
                {
                    return OK;
                }
            }
            else if (KEY_DND==keyType && (KEY_STATUS_LONG_CLICKED==status || KEY_STATUS_RELEASED==status))
            {
            	imCoreDndStartProcess();
            }
            else
            {
                return imCallKeyPrcocess(keyType, status);
            }
        }
    }

    return OK;
}


/**
 * @brief imCore收到事件的字符串显示
 * @param event imCore收到的字符串类型
 * @return 返回事件类型的字符串
 */
STATIC char *imCoreEventToString(imCoreEventType_e event)
{
    switch(event)
    {
        case IMCALL_EVENT_KEY:
        {
            return "key event ";
        }
        case IMCALL_EVENT_CALL_CHANGED:
        {
            return "call info changed ";
        }
        case IMCALL_EVENT_CALL_NOTIFY:
        {
            return "call notify";
        }
        case IMCALL_EVENT_CURRENT_CHANGED:
        {
            return "current changed ";
        }
        case IMCALL_NUMBER_UPDATE:
        {
            return "number update";
        }
        case IMCALL_EVENT_DTMF_RECEIVED:
        {
            return "dtmf received";
        }
        case IMCALL_EVENT_CONFIG_CHANGED:
        {
            return "line in config changed";
        }
        case IMAPP_EVENT_SYSTEM_STARTED:
        {
            return "system started";
        }
        case IMCMD_EVENT_TIMEOUT:
        {
            return "cmd time out";
        }
        case IMAPP_EVENT_ATE_EXIT:
        {
            return "ate exit";
        }
        case IMAPP_EVENT_ATE_START:
        {
            return "ate start";
        }
        case IMAPP_EVENT_COMEBACK_IDLE:
        {
            return "state machine comeback idle";
        }
        case IMLED_EVENT_DSSKEY:
        {
            return "led dsskey";
        }
        case IMLED_EVENT_STATE_UPDATE:
        {
            return "led update";
        }
        case IMLCD_EVENT_WAKEUP:
        {
            return "lcd wake up";
        }
        default:
        {
            return "Invalid event ";
        }
    }
    
    return "Invalid event ";
    
}

STATIC status_t configInfoChangeToRefresh(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    configChangeEvent_t *newEventParam = (configChangeEvent_t*)eventParam;
    if ((!strcmp(newEventParam->moduleName, CONFIG_PFM_MODULE)) && (!strcmp(newEventParam->subModuleName, CONFIG_PFM_DISPLAYINPUT)))
    {
        backlightTimerRefresh(); 
    }
    if(!strcmp(newEventParam->moduleName, CONFIG_UI_MODULE))
    {
        screenSaverCfgUpdateCb();  
    }
    return OK;
}

STATIC void imCoreTaskCenter()
{
    cfmCallState_e state = CALL_STATE_IDLE;
    int16_t supportLcd = 0;
    int32_t curChan = 0;
    imCoreMsg_t msg;
    
    while (TRUE)
    {
        memset(&msg, 0, sizeof(imCoreMsg_t));
        msgQReceive(gImCoreMsgQ, (char *)&msg, sizeof(imCoreMsg_t), WAIT_FOREVER);
        vSotDebug(imCoreLogName, "receive msg type= %s;\n", imCoreEventToString(msg.event));
        imAppLineInEchoProcess(msg);
        
        if (IMCALL_EVENT_KEY == msg.event)
        {
            imCoreKeyPrcocess(msg.u.keyEvent.key, msg.u.keyEvent.status);
        }
        else if (IMCALL_EVENT_CURRENT_CHANGED == msg.event)
        {
            imCallCurrentChanChangedProcess(msg.u.currentChanged.chan);
        }
        else if (IMCALL_EVENT_CALL_CHANGED == msg.event)
        {
            if (IMCORE_APP_STATE_CMD==imAppGetCurrentState() && (CALL_STATE_INCOMING==msg.u.callInfo.state || CALL_STATE_TALKING==msg.u.callInfo.state))
            {
                imCmdInterruptedProcess();
            }

            if (IMCORE_APP_STATE_AGINGTEST==imAppGetCurrentState() && (CALL_STATE_INCOMING==msg.u.callInfo.state || CALL_STATE_TALKING==msg.u.callInfo.state))
            {
                imAgingTestExitProcess();
            }
            
            imCallInfoChangedProcess(msg.u.callInfo.chan, msg.u.callInfo.state);
        }
        else if (IMCALL_EVENT_CALL_NOTIFY == msg.event)
        {
            supportLcd = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_LCD);
            if (0 == supportLcd)
            {
                imCallNotifyReceivedProcess(msg.u.callNotifyInfo.chan, msg.u.callNotifyInfo.type);
            }
            else
            {
                /* 室内机产品此处有提示框提示，不需要播放铃声 */
            }
        }
        else if (IMCALL_NUMBER_UPDATE == msg.event)
        {
            
        }
        else if (IMCALL_EVENT_DTMF_RECEIVED == msg.event)
        {
            imCallDtmfReceivedProcess(msg.u.dtmfRecv.chan, msg.u.dtmfRecv.dtmf);
        }
        else if (IMCALL_EVENT_CONFIG_CHANGED == msg.event)
        {

        }
        else if (IMAPP_EVENT_SYSTEM_STARTED == msg.event)
        {
            imAppSystemStartedProcess();
        }
        else if (IMAPP_EVENT_ATE_START == msg.event)
        {
            imAppAteStartedProcess();
        }
        else if (IMAPP_EVENT_ATE_EXIT == msg.event)
        {
            imAppAteExitProcess();
        }
        else if (IMAPP_EVENT_IP_OBTAIN_SUCCESS == msg.event)
        {
            imAppIpObtainSuccessProcess();
        }
        else if (IMAPP_EVENT_NET_CONNETED == msg.event)
        {
            imAppNetConnectedProcess();
        }
        else if (IMAPP_EVENT_NET_DISCONNETCED == msg.event)
        {
            imAppNetDisconnectedProcess();
        }
        else if (IMAPP_EVENT_COMEBACK_IDLE == msg.event)
        {

        }
        else if (IMCMD_EVENT_TIMEOUT == msg.event)
        {
            if (IMCORE_TIMER_CMDEXIT == msg.u.timerEvent.type)
            {
                imCmdTimeOutProcess();
            }
            else if (IMCORE_TIMER_READIP == msg.u.timerEvent.type)
            {
                imCmdReadIpTimerProcess();
            }
            else if (IMCORE_TIMER_TALKINGOUT == msg.u.timerEvent.type)
            {
                imCallTalkingTimeOutProcess(msg.u.callInfo.chan);
            }
            else if (IMCORE_TIMER_LED == msg.u.timerEvent.type)
            {
                imLedDsskeyBlinkCtrlTimeOutProcess();
            }
            else if (IMCORE_TIMER_CMDWAITING == msg.u.timerEvent.type)
            {
                imCmdWaitingTimeOutProcess();
            }
            else
            {
            }
        }
        else if (IMLED_EVENT_DSSKEY == msg.event)
        {            
            if (IMCORE_LED_CALL_CHANGED == msg.u.ledKeyEvent.type)
            {
                imLedKeyCallChangedProcess(msg.u.ledKeyEvent.keyIndex, msg.u.ledKeyEvent.status);
            }
            else if (IMCORE_LED_KEY_STATE_CHANGED == msg.u.ledKeyEvent.type)
            {
                imLedKeyStateChangedProcess(msg.u.ledKeyEvent.keyIndex, &(msg.u.ledKeyEvent.dssAppChangedEvent));
            }
            else
            {
            }
        }
        else if (IMLED_EVENT_STATE_UPDATE == msg.event)
        {
            imLedStateUpdateProcess(msg.u.ledUpdateEvent.index, msg.u.ledUpdateEvent.action, msg.u.ledUpdateEvent.color);
            if(msg.u.ledUpdateEvent.action != DM_LED_CTL_OFF)
            {
                backlightTimerRefresh();
            }
        }
        else if(IMLED_EVENT_SAVE_POWER == msg.event)
        {
            imLedSavePowerProcess(msg.u.ledSavePowerEvent.mode);
        }
        else
        {
            //vSotInfo(imCoreLogName, "event error");
        }

        switch(msg.event)
        {
            case IMCALL_EVENT_CALL_CHANGED:
            {
                backlightTimerRefresh();
                break;
            }
            case IMCALL_EVENT_KEY:
            {
                backlightTimerRefresh();
                break;
            }
            case IMCALL_EVENT_DTMF_RECEIVED:
            case IMAPP_EVENT_SYSTEM_STARTED:
            case IMAPP_EVENT_ATE_START:
            case IMAPP_EVENT_ATE_EXIT:
            case IMAPP_EVENT_COMEBACK_IDLE :
            case IMLED_EVENT_DSSKEY :
            case IMLCD_EVENT_WAKEUP:
            {
                backlightTimerRefresh();
                screenSaverTimerRefresh();
                break;
            }
            default:
            {
                   break;
            }
        }
        
    }
}

/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
status_t imCoreMsgSend(imCoreMsg_t *msg)
{
    if (!gImCoreMsgQ)
    {
        vSotWarn(imCoreLogName, "msgQ is Null.\n");
        return ERROR;
    }

    return msgQSend(gImCoreMsgQ, (char *)msg, sizeof(imCoreMsg_t), NO_WAIT, MSG_PRI_NORMAL);
}

/**
 * @brief imCore配置初始化函数，隐藏用不到的配置项
 * @param void
 * @return OK/ERROR
 */
STATIC status_t imCoreConfigInit()
{
    /* pfm config */
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_SOFTKEY_MODE, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_SOFTKEY_EXIT_STYLE, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_DESKTOP_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_TALKING_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_RINGING_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_ALERTING_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_XALERTING_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_CONFERENCE_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_WAITING_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_DIALERCFWD_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_ENDING_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_DIALERPRE_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_DIALERCALL_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_DIALERXFER_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);
    configItemLevelSet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_ANDROID_DIALERCONF_SOFTKEY, CONFIG_ITEM_ACCESS_NOT_EXPORT);

    return OK;
}


/**
 * @brief imCore模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleInit()
{
    if (TRUE == gImCoreInitialized)
    {
        vSotDebug(imCoreLogName, "imCore already init!\n");
        return OK;
    }
    
    gImCoreMsgQ = msgQCreate(IMCORE_MSG_NUM_MAX, sizeof(imCoreMsg_t), MSG_Q_FIFO);

    taskSpawn(IMCORE_TASK_NAME, IMCORE_TASK_PRIORITY, 0, IMCORE_TASK_STACK_SIZE, (FUNCPTR)imCoreTaskCenter, 
              0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
			  
    imAppModuleInit();
    imCmdModuleInit();
    imCallModuleInit();
    backlightModuleInit();
    imLedModuleInit();
    imCoreConfigInit();
    imRingModuleInit();
    uiConfigModuleInit();
    /*不用cfm处理可编程键*/
    setCallControllerState(FALSE);

    uEventCare(CONFIG_EVENT_NAME, configInfoChangeToRefresh, NULL);
    
    gImCoreInitialized = TRUE;
    vSotDebug(imCoreLogName, "imCore init finished!\n");
    
    return OK;
}

/**
 * @brief xgui进行imCore模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleExtInit()
{
    if (TRUE == gImCoreInitialized)
    {
        vSotDebug(imCoreLogName, "imCore already init!\n");
        return OK;
    }
    
    gImCoreMsgQ = msgQCreate(IMCORE_MSG_NUM_MAX, sizeof(imCoreMsg_t), MSG_Q_FIFO);

    taskSpawn(IMCORE_TASK_NAME, IMCORE_TASK_PRIORITY, 0, IMCORE_TASK_STACK_SIZE, (FUNCPTR)imCoreTaskCenter, 
              0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    
    imAppModuleInit();
    imCallModuleExtInit();
    backlightModuleInit();
    imLedModuleInit();
    imCoreConfigInit();
    imRingModuleInit();
    uiConfigModuleInit();
    /*不用cfm处理可编程键*/
    setCallControllerState(FALSE);

    uEventCare(CONFIG_EVENT_NAME, configInfoChangeToRefresh, NULL);
    
    gImCoreInitialized = TRUE;
    vSotDebug(imCoreLogName, "imCore init finished!\n");
    
    return OK;
}

/**
 * @brief imCore模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCoreModuleUnInit()
{
    if (FALSE == gImCoreInitialized)
    {
        vSotDebug(imCoreLogName, "imCore already uninit!\n");
        return OK;
    }
    
    imCallModuleUnInit();
    imAppModuleUnInit();
    imRingModuleUninit();
    uiConfigModuleUninit();
    gImCoreInitialized = FALSE;
    vSotDebug(imCoreLogName, "imCore uninit finished!\n");
    
    return OK;
}

status_t imCoreGetEnableLineIn()
{
    return gImCoreSetLineIn == LINEIN_DISABLE_ONLY ? FALSE : TRUE;
}

status_t imCoreGetDisableAec()
{
    return gImCoreSetLineIn == LINEIN_ENABLE_AEC_DISABLE ? TRUE : FALSE;
}

status_t imCoreSetEnableLineIn(lineInAndAecState_e stat)
{
    gImCoreSetLineIn = stat;
    return OK;
}

imCoreAppState_e imCoreAppCurrentStateGet()
{
    return imAppGetCurrentState();
}

cfmCallState_e imCoreCfmCallStateGet()
{
    cfmCallState_e curCallState = CALL_STATE_IDLE;
    int32_t curCallChan = 0;
    curCallChan = imCallCallInfoGetCurrentChan();
    curCallState = imCallCallInfoGetCallState(curCallChan);
    return curCallState;
}

lineInAndAecState_e imCoreGetLineInState()
{
    return gImCoreSetLineIn;
}

vCoreKey_e imAppLineInEchoGetKey(vCoreKey_e keyType, vCoreKeyStatus_e keyStatus)
{
    SOFTKEY_STATE softKeyState = SOFTKEY_STATE_INVALID;

    softKeyState = imCallStateToProgramKeyState();
    return imCoreSoftKeyGetProgramKey(keyType, keyStatus, softKeyState);
}

void imCoreKeyCbRegister(cfmKeyEventNotifyCb cb)
{
    gImCoreKeyCb = cb;
}

int32_t imCoreKeyEventInformCb(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    if (gImCoreKeyCb)
    {
        return gImCoreKeyCb(keyType, status);
    }
    else
    {
        return ERROR;
    }
}

