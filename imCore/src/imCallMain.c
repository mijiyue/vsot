/**
 * @file imCallMain.c
 * @brief 负责处理通话相关的事件
 * @author Candy 2018-12-03
 */

#include "imCoreMain.h"
#include "imCallApi.h"
#include "imApi.h"
#include "imCallConfig.h"
#include "imRingApi.h"

#include "cfmApi.h"
#include "caApi.h"
#include "coreKeyDefs.h"
#include "vSotBaseDefs.h"
#include "ulist.h"
#include "uTimer.h"
#include "uString.h"
#include "nmApi.h"
#include "uMem.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "dsskeyCommon.h"
#include "uEvent.h"
#include "pmProtocol.h"
#include "cfmApi.h"
#include "osaTask.h"
#include "pfmRing.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief 注册到CFM模块的名字
 */
#define IMCALL_REGISTER_CFM_NAME    "vsot"

typedef enum
{
    IM_VOLUME_NONE = 0,
    IM_VOLUME_RING,
    IM_VOLUME_TALK,
    IM_VOLUME_TONE,
    
}imCallVolumeType;

/**
 * @brief imCall维护的每一路通话的信息
 */
typedef struct
{
    int32_t chan;           /*通话ID*/
    cfmCallState_e state;   /* 通话的状态 */
    int32_t cursor;         /*通话的光标位置,UI显示会用*/
    char dialedNumber[E164_LEN_MAX];     /*通话的号码*/
}imCallAttr_t;

/**
 * @brief imCall维护的当前通话的相关信息
 */
typedef struct
{
    int32_t currentChan;    /**< 当前通话chan */
    cfmCallState_e state;   /**< 当前通话的状态 */
    ulist_t *callList;      /**< 按通话建立的前后顺序排列的所有通话Info信息 */
}imCallCallInfo_t;

STATIC imCallCallInfo_t gImCallInfo;
STATIC uint32_t gImCallTalkingTimerId = 0;

STATIC char *imCallLogName = "vsot.imCore.CallMain";


STATIC imCallCbRegistry_t imCallCbStruct = {0};

/**
 * @brief 获取指定call在caInfo中的位置
 * @param chan 查找的call对应的chan信息
 * @return 返回查找的call在callInfo中的位置, 从0开始
 */
STATIC int32_t imCallCallInfoGetCallPos(int32_t chan)
{
    int32_t pos = 0;
    imCallAttr_t *call = NULL;

    pos = 0;
    while (!uListEol(gImCallInfo.callList, pos))
    {
        call = (imCallAttr_t *)uListGet(gImCallInfo.callList, pos);
        if (call && call->chan == chan)
        {
            break;
        }

        pos++;
    }

    if (pos >= uListSize(gImCallInfo.callList))
    {
        return -1;
    }
    else
    {
        return pos;
    }
}

/**
 * @brief 获得当前路通话对应的chan
 * @param 无
 * @return 当前通话的chan信息
 */
int32_t imCallCallInfoGetCurrentChan()
{
    return gImCallInfo.currentChan;
}

/**
 * @brief 设置指定通话为当前路
 * @param chan 要设置为当前路的通话对应的chan
 * @return 无
 */
STATIC void imCallCallInfoSetCurrentChan(int32_t chan)
{
    gImCallInfo.currentChan = chan;
}

/**
 * @brief 获得指定通话chan当前状态
 * @param chan 通话的chan信息
 * @return 对应chan通话的当前状态
 */
cfmCallState_e imCallCallInfoGetCallState(int32_t chan)
{
    int32_t pos = 0;
    imCallAttr_t *call = NULL;

    pos = imCallCallInfoGetCallPos(chan);
    if (pos < 0)
    {
        vSotDebug(imCallLogName, "the call %d is not in the list\n", chan);
        return CALL_STATE_IDLE;
    }

    call = (imCallAttr_t *)uListGet(gImCallInfo.callList, pos);
    if (call)
    {
        return call->state;
    }
    else
    {
        vSotInfo(imCallLogName, " call is null \n"); 
        return CALL_STATE_IDLE;
    }
    
}

/**
 * @brief 设置指定通话的状态
 * @param chan 通话的chan信息
 * @param state 通话的状态
 * @return OK/ERROR
 */
STATIC status_t imCallCallInfoSetCallState(int32_t chan, cfmCallState_e state)
{
    int32_t pos = 0;
    imCallAttr_t *call = NULL;
    
    pos = imCallCallInfoGetCallPos(chan);
    if (pos < 0)
    {
        vSotInfo(imCallLogName, " call get error \n"); 
        return ERROR;
    }

    call = (imCallAttr_t *)uListGet(gImCallInfo.callList, pos);
    if (call)
    {
        call->state = state;
        return OK;
    }
    else
    {
        vSotInfo(imCallLogName, " call is null \n"); 
        return ERROR;
    }
    
}

/**
* @brief callInfo删除已有的call信息
* @param chan 要删除的通话的chan信息
* @return OK/ERROR
*/
STATIC status_t imCallCallInfoDelCallByChan(int32_t chan)
{
    imCallAttr_t *delCall = NULL;
    int32_t pos = 0;
       
    pos = imCallCallInfoGetCallPos(chan);
    if (pos < 0)
    {
        return ERROR;
    }
    
    delCall = (imCallAttr_t *)uListRemove(gImCallInfo.callList, pos);
    uFree(delCall);
    
    return OK;
}

/**
* @brief 获取非Idle的通话数量
* @param 无
* @return active的通话个数
*/
int32_t imCallCallInfoGetActiveCallNum()
{
    int32_t pos = 0;
    imCallAttr_t *call = NULL;
    int32_t activeCalls = 0;

    pos = 0;
    while (!uListEol(gImCallInfo.callList, pos))
    {
        call = (imCallAttr_t *)uListGet(gImCallInfo.callList, pos);
        if (call && CALL_STATE_IDLE != call->state)
        {
            activeCalls++;
        }

        pos++;
    }

    return activeCalls;
}

/**
 * @brief 获取指定通话的方向，来去电或者未接等
 * @param chan 通话的chan
 * @return 返回指定通话的方向
 */
STATIC cfmCallDirection_e imCallCallInfoGetDirection(int32_t chan)
{
    cfmCallInfo_t *cfmInfo = NULL;

    getCallInfo(chan, &cfmInfo);
    if (NULL == cfmInfo)
    {
        vSotInfo(imCallLogName, "get cfm callInfo error\n");
        return CALL_DIR_OUTGOING;
    }

    return cfmInfo->callDirection;
}

/**
 * @brief 获取指定通话的通话号码
 * @param chan 通话的chan
 * @return 返回指定通话的号码，获取失败返回NULL
 */
STATIC char *imCallCallInfoGetRemoteNumber(int32_t chan)
{
    cfmCallInfo_t *cfmInfo = NULL;

    getCallInfo(chan, &cfmInfo);
    if (NULL == cfmInfo)
    {
        vSotInfo(imCallLogName, "get cfm callInfo error\n");
        return NULL;
    }

    return cfmInfo->remoteNumber;
}

/**
 * @brief 通知其他模块通话状态发生变化
 * @param chan 通话的chan
 * @param state 通话状态
 * @return OK/ERROR
 */
STATIC status_t imCallInfoChangedInform(int32_t chan, cfmCallState_e state)
{
    imCallInfo_t changedCall;
    int32_t curChan = 0;

    curChan = imCallCallInfoGetCurrentChan();
    
    memset(&changedCall, 0, sizeof(imCallInfo_t));
    changedCall.changedChan = chan;
    changedCall.changedState = state;
    changedCall.currentChan = curChan;
    changedCall.currentState = imCallCallInfoGetCallState(curChan);

    uEventRaise(IM_EVENT_CALL_CHANGED, (int32_t *)&changedCall, sizeof(imCallInfo_t));

    return OK;
}

/**
 * @brief talkingout定时器到达计时的回调函数
 * @param 无
 * @return 向主线程中的消息队列发送消息，异步处理，OK/ERROR
 */
STATIC status_t imCallTalkingTimeoutCb(int32_t chan)
{
    imCoreMsg_t msg;

    gImCallTalkingTimerId = 0;

    if (chan < 0)
    {
        return ERROR;
    }

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCMD_EVENT_TIMEOUT;
    msg.u.timerEvent.type = IMCORE_TIMER_TALKINGOUT;
    msg.u.callInfo.chan = chan;

    return imCoreMsgSend(&msg);
}


void imCallCbRegister(imCallCbRegistry_t *imCallCb)
{
    if (imCallCb)
    {
        if (imCallCb->onLineOutEnable)
        {
            imCallCbStruct.onLineOutEnable = imCallCb->onLineOutEnable;
        }
        if (imCallCb->onSpkTypeChange)
        {
            imCallCbStruct.onSpkTypeChange = imCallCb->onSpkTypeChange;
        }
        if (imCallCb->onInterSpkEnable)
        {
            imCallCbStruct.onInterSpkEnable= imCallCb->onInterSpkEnable;
        }
        if (imCallCb->onLineInEnable)
        {
            imCallCbStruct.onLineInEnable= imCallCb->onLineInEnable;
        }
        if (imCallCb->onLineInGpioEnable)
        {
            imCallCbStruct.onLineInGpioEnable= imCallCb->onLineInGpioEnable;
        }
    }
}

void imSpkTypeChangeProcess(imSpkType_e type)
{
    if (imCallCbStruct.onSpkTypeChange)
    {
    	imCallCbStruct.onSpkTypeChange(type);
    }
}

/**
 * @brief 开启line out通道
 * @param on 是否开启line out通道
 */
STATIC void imLineOutEnable(bool_t on)
{
    if (imCallCbStruct.onLineOutEnable)
    {
        imCallCbStruct.onLineOutEnable(on);
    }
}


STATIC void imInterSpkEnable(imInterSpkOps_e ops)
{
    if (imCallCbStruct.onInterSpkEnable)
    {
        imCallCbStruct.onInterSpkEnable(ops);
    }
}

void imLineInEnable(bool_t on)
{
    if (imCallCbStruct.onLineInEnable)
    {
        imCallCbStruct.onLineInEnable(on);
    }
}

void imLineInGpioEnable(bool_t on)
{
    if (imCallCbStruct.onLineInGpioEnable)
    {
        imCallCbStruct.onLineInGpioEnable(on);
    }
}

void imLineoutControlProcess(int32_t chan, cfmCallState_e state)
{
    cfmCallInfo_t *callInfo = NULL;
    int32_t curCallLineoutState = 0;
    int32_t curMediaLineoutState = 0;
    addr_t pLineoutTriggerState = imCallConfigGetLineoutTriggerStateSet();

    if (imCallConfigGetEnableLineout())
    {
        if (strstr(pLineoutTriggerState, "All"))
        {
            imLineOutEnable(TRUE);
            return;
        }

        getCallInfo(chan, &callInfo);

        if (CALL_STATE_IDLE != state)
        {
            if (CALL_STATE_TALKING == state)
            {
                if ((CALL_FEATURE_TYPE_INTERCOM == callInfo->dialedNumInfo.featureType) && (strstr(pLineoutTriggerState, "Talking(Intercom)")))
                {
                    curCallLineoutState = 1;
                }
                else if ((pmValidateMulticateProtocolByLine(callInfo->dialedNumInfo.line)) && (strstr(pLineoutTriggerState, "Talking(Mcast)")))
                {
                    curCallLineoutState = 1;
                }
                else if ((pmValidateSipProtocolByLine(callInfo->dialedNumInfo.line)))
                {
                    if ((CALL_DIR_INCOMING == callInfo->callDirection) && (strstr(pLineoutTriggerState, "Talking(Called)") || strstr(pLineoutTriggerState, "Talking(Sip)")))/*兼容之前Talking(Sip)配置*/
                    {
                        curCallLineoutState = 1;
                    }
                    else if ((CALL_DIR_OUTGOING == callInfo->callDirection) && (strstr(pLineoutTriggerState, "Talking(Calling)")))
                    {
                        curCallLineoutState = 1;
                    }
                }
            }
            else if ((strstr(pLineoutTriggerState, "Ringing")) && (CALL_STATE_RING == state))
            {
                curCallLineoutState = 1;
            }
            else if(strstr(pLineoutTriggerState, "Talking(Calling)") && ((CALL_STATE_ALERTING == state) || (CALL_STATE_TRYING == state)))
            {
                curCallLineoutState = 1;
            }
        }

        if ((TRUE == imRingStateGet()) && (strstr(pLineoutTriggerState, "Media")))
        {
            curMediaLineoutState = 1;
        }
    }

    if (curCallLineoutState || curMediaLineoutState)
    {
        imLineOutEnable(TRUE);
    }
    else
    {
        imLineOutEnable(FALSE);
    }
}

/**
 * @brief 收到CallInfo变化的处理
 * @param chan 变化的chan
 * @param state 通话状态
 */
status_t imCallInfoChangedProcess(int32_t chan, cfmCallState_e state)
{
    int32_t pos = 0;
    int32_t time = 0;
    imCallAttr_t *call = NULL;
    int32_t val = 0;

    vSotInfo(imCallLogName, "chan=[%d], state=[%d]\n", chan, state);
    
    if (chan <= 0)
    {
        return ERROR;
    }

    pos = imCallCallInfoGetCallPos(chan);
    if (pos < 0)
    {
        call = (imCallAttr_t *)uMalloc(sizeof(imCallAttr_t));
        if (call)
        {
            call->chan = chan;
            call->state = state;

            uListAppend(gImCallInfo.callList, (addr_t)call);
        }
    }
    else
    {
        call = (imCallAttr_t *)uListGet(gImCallInfo.callList, pos);
        if (call)
        {
            if (call->state == state)
            {                
                return OK;
            }
            call->state = state;
        }
    }
    
    imLineoutControlProcess(chan, state);
    val = imCallConfigGetEnableLinein();
    if (val == IMAPP_LINEIN_TALKING || val == IMAPP_LINEIN_ALL)
    {
        imCoreSetEnableLineIn(LINEIN_ENABLE_ONLY);
    }
    else
    {
        imCoreSetEnableLineIn(LINEIN_DISABLE_ONLY);
    }

    //作为主叫没有接通挂断和拒接需要恢复防拆报警铃声
    if(state == CALL_STATE_ALERTING || state == CALL_STATE_TRYING)
    {
        imRingNeedStopCheckByAlertingCallAndTryingCall();
    }
    else if (state == CALL_STATE_IDLE)
    {
        // IDLE 状态下ring不静音
        if(getPhoneSilentState())
        {
            phoneSilent(!getPhoneSilentState());
        }
    }

    if (imAppGetCurrentState() == IMCORE_APP_STATE_IDLE)    /*通话时状态是IDLE,其它状态下的call change不处理*/
    {
         if ((state == CALL_STATE_IDLE || state == CALL_STATE_TALKING || state == CALL_STATE_RING || state == CALL_STATE_DIALING || state == CALL_STATE_ENDING)
            && TRUE==imRingNeedStopCheckByImcomingCall(chan))/*来电或者挂断时,stop铃声*/
        {
            cfmStopRingWithReason(CFM_RING_REASON_INCOMING);
        }
    }

    if (CALL_STATE_DIALING==state || CALL_STATE_PREDIAL==state)
    {
        cfmCallInfo_t *callInfo = NULL;
        char mac[MAC_LEN_MAX];

        memset(mac, 0, sizeof(mac));
        nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITH_COLON);

        getCallInfo(chan, &callInfo);
        if (TRUE==nmDefaultMacCheck()|| 0==strncmp(mac, RANDOM_MAC, 8))
        {
            closeCall(chan);
            taskDelay(50);
            imAgingTestStartProcess();
        }
        else if (callInfo && 0==strcmp(callInfo->dialedNumInfo.dialedNumber, "#*#*#"))
        {
            closeCall(chan);
            imAgingTestStartProcess();
        }
    }

    imCallInfoChangedInform(chan, state);
    if (CALL_STATE_IDLE == state)
    {
        imCallCallInfoDelCallByChan(chan);

        if (0 == imCallCallInfoGetActiveCallNum())
        {
            imCallCallInfoSetCurrentChan(-1);
            if (imCallConfigGetEnableInterSpk())
            {
                imInterSpkEnable(IM_INTERSPK_OFF);
            }
            imCoreSetEnableLineIn(LINEIN_DISABLE_ONLY);
            imAppStateComeBackIdle();
        }
        
        releaseCall(chan, IMCALL_REGISTER_CFM_NAME);
    }
    else if (CALL_STATE_TALKING == state)
    {
        cfmCallInfo_t *callInfo = NULL;

        if (imCoreGetEnableLineIn())
        {
            imLineInEnable(TRUE);
            imLineInGpioEnable(TRUE);
        }
        else
        {
            imLineInEnable(FALSE);
            imLineInGpioEnable(FALSE);
        }

        time = imCallConfigGetTalkDurationValue();
        if (gImCallTalkingTimerId > 0)
        {
            uTimerDel(gImCallTalkingTimerId);
            gImCallTalkingTimerId = 0;
        }

        if (imCallConfigGetLimitTalkingEnable())
        {
            gImCallTalkingTimerId = uTimerAddSec(imCallTalkingTimeoutCb, (void *)chan, time);
        }

        if (imCallConfigGetEnableInterSpk())
        {
            addr_t pInterSpkTriggerState = imCallConfigGetInterSpkTriggerStateSet();
            getCallInfo(chan, &callInfo);
            if ((CALL_FEATURE_TYPE_INTERCOM == callInfo->dialedNumInfo.featureType) && (strstr(pInterSpkTriggerState, "Talking(Intercom)"))) 
            {
                imInterSpkEnable(IM_INTERSPK_SW_ON);
            }
            else if ((pmValidateMulticateProtocolByLine(callInfo->dialedNumInfo.line)) && (strstr(pInterSpkTriggerState, "Talking(Mcast)")))
            {
                imInterSpkEnable(IM_INTERSPK_SW_ON);
            }
            else if (pmValidateSipProtocolByLine(callInfo->dialedNumInfo.line))
            {
                if ((CALL_DIR_INCOMING == callInfo->callDirection) && (strstr(pInterSpkTriggerState, "Talking(Called)") || strstr(pInterSpkTriggerState, "Talking(Sip)")))/*兼容Talking(Sip)配置*/
                {
                    imInterSpkEnable(IM_INTERSPK_SW_ON);
                }
                else if ((CALL_DIR_OUTGOING == callInfo->callDirection) && (strstr(pInterSpkTriggerState, "Talking(Calling)")))
                {
                    imInterSpkEnable(IM_INTERSPK_SW_ON);
                }
                else
                {
                    imInterSpkEnable(IM_INTERSPK_SW_OFF);
                }
            }
        }
    }
    else if (CALL_STATE_RING == state)
    {
        if (imCallConfigGetEnableInterSpk())
        {
            addr_t pInterSpkTriggerState = imCallConfigGetInterSpkTriggerStateSet();
            if (strstr(pInterSpkTriggerState, "Ringing"))
            {
                imInterSpkEnable(IM_INTERSPK_SW_ON);
            }
            else
            {
                imInterSpkEnable(IM_INTERSPK_SW_OFF);
            }
        }

    }
    else if ((CALL_STATE_ALERTING == state) || (CALL_STATE_TRYING == state) )
    {
        addr_t plineoutTriggerState = imCallConfigGetLineoutTriggerStateSet();
        if (imCallConfigGetEnableInterSpk())
        {
            addr_t pInterSpkTriggerState = imCallConfigGetInterSpkTriggerStateSet();
            if (strstr(pInterSpkTriggerState, "Talking(Calling)"))
            {
                imInterSpkEnable(IM_INTERSPK_SW_ON);
            }
            else
            {
                imInterSpkEnable(IM_INTERSPK_SW_OFF);
            }
        }
        
    }
    else
    {/*Do nothing*/
    }
}

/**
 * @brief 收到call timeout后关闭通话
 * @param chan信息
 */
status_t imCallTalkingTimeOutProcess(int32_t chan)
{
    closeCall(chan);

    return OK;
}

/**
 * @brief 收到call notify的处理
 * @param chan notify的chan信息
 * @param type cfm对ui上报notify的类型
 */
status_t imCallNotifyReceivedProcess(int32_t chan, cfmNotifyType_e type)
{
    cfmCallState_e state = 0;

    state = imCallCallInfoGetCallState(chan);
    vSotInfo(imCallLogName, "notify type=[%d], call state=[%d]\n", type, state);
    
    switch (type)
    {
        case CALL_BAN_OUTGOING:
        {
            if (CALL_STATE_IDLE==state || CALL_STATE_DIALING==state)
            {
                char ringNmae[CONFIG_ITEM_VALUE_LEN_MAX] = {0};
                int32_t ringEnable  = 0;
                char item[CONFIG_ITEM_NAME_LEN_MAX] = {0};

                snprintf(item, CONFIG_ITEM_NAME_LEN_MAX, "%s%d %s", PORT_PREFIX, 1, CONFIG_CFM_BAN_DIAL_OUT_TONE_MODE);
                ringEnable = configItemValueGetInteger(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, item);

                if (ERROR == ringEnable)
                {
                    return OK;
                }

                if (0 == ringEnable)
                {
                    return OK;
                }
                else if (1 == ringEnable)
                {
                    imRingTonePlayWithoutStop(IM_TONE_CALL_END);
                }
                else if (2 == ringEnable)
                {
                    memset(item, 0, sizeof(item));
                    snprintf(item, CONFIG_ITEM_NAME_LEN_MAX, "%s%d %s", PORT_PREFIX, 1, CONFIG_CFM_BAN_DIAL_OUT_TONE);
                    configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, item, ringNmae, CONFIG_ITEM_VALUE_LEN_MAX);
                    if (0 == strlen(ringNmae))
                    {
                        logError(imCallLogName, "%s: ringTone is error format!", __FUNCTION__);
                        return ERROR;
                    }
                    else
                    {
                        imRingTonePlayWithReason(IM_TONE_RING, ringNmae, NULL, 1, CFM_RING_REASON_MAX);
                    }
               } 
            }
            else
            {

            }
            
            break;
        }
        case INFORM_UP_TO_MAX_CALL:
        case LINE_UNAVAILABLE:
        case INFORM_INVALID_CHAN:
        case INFORM_OP_CANNOT_PROCESS:
        case INFORM_NO_ENOUGHT_MEMORY:
        case CALL_BAN_P2P:
        case INFORM_INVALID_NUMINFO:
        {
            if (CALL_STATE_IDLE==state || CALL_STATE_DIALING==state)
            {
                imRingTonePlayWithoutStop(IM_TONE_CALL_END);
            }
            else
            {
                /* do nothing */
            }
            break;
        }
        case CALL_END_WITH_404:
        case CALL_ALERTING_WAIT:
        case CALL_REMOTE_END:
        {
            break;
        }
        default:
        {
            vSotDebug(imCallLogName, "unknown type=[%d]\n", type);
            break;
        }
    }
    return OK;
}
/**
 * @brief 设置当前通话的chan，待机设为-1
 * @param chan 要设置的chan
 * @return OK/ERROR
 */
status_t imCallCurrentChanChangedProcess(int32_t chan)
{
    cfmCallState_e state = 0;
    int32_t curChan = 0;

    curChan = imCallCallInfoGetCurrentChan();
    if (chan == curChan)
    {
        return OK;
    }

    imCallCallInfoSetCurrentChan(chan);

    state = imCallCallInfoGetCallState(chan);

    vSotInfo(imCallLogName, "curChan=[%d], curState=[%d]\n", chan, state);

    imCallInfoChangedInform(chan, state);
    imLineoutControlProcess(chan, state);

    return OK;
}

/**
 * @brief 收到DTMF后的处理
 * @param chan 通话的chan
 * @param dtmf 收到的 DTMF key
 */
status_t imCallDtmfReceivedProcess(int32_t chan, vCoreKey_e dtmf)
{
    imDtmfInfo_t dtmfInfo;

    memset(&dtmfInfo, 0, sizeof(imDtmfInfo_t));
    dtmfInfo.dtmf = dmKeyToChar(dtmf);
    dtmfInfo.chan = chan;
    dtmfInfo.direction = imCallCallInfoGetDirection(chan);
    dtmfInfo.state = imCallCallInfoGetCallState(chan);
    dtmfInfo.curChan = imCallCallInfoGetCurrentChan();
    uStrSafeCopy(dtmfInfo.number, sizeof(dtmfInfo.number), imCallCallInfoGetRemoteNumber(chan));

    uEventRaise(IM_EVENT_DTMF_RECEIVED, (int32_t *)&dtmfInfo, sizeof(imDtmfInfo_t));

    return OK;
}

STATIC cfmAudioDev_e imCallGetVolumeMode()
{
    cfmAudioDev_e mode = 0;

    mode = getPhoneAudioDevMode();
    if (AUDIO_DEV_NONE != mode)
    {
        return mode;
    }
    
    return AUDIO_DEV_HANDFREE;
}

STATIC imCallVolumeType imCallGetVolumeType()
{
    int32_t curChan = 0;
    cfmCallState_e curState = 0;
    
    curChan = imCallCallInfoGetCurrentChan();
    curState = imCallCallInfoGetCallState(curChan);
    
    if (CALL_STATE_RING==curState || CALL_STATE_INCOMING==curState || CALL_STATE_RECEIVED==curState || CALL_STATE_IDLE==curState)
    {
        return IM_VOLUME_RING;
    }
    else if (CALL_STATE_TALKING==curState || CALL_STATE_HOLDING==curState || CALL_STATE_HELD==curState || CALL_STATE_TRANSFERRING==curState)
    {
        return IM_VOLUME_TALK ;
    }
    else
    {
        return IM_VOLUME_TONE;      
    }
}

STATIC int32_t imCallGetOutputVolume()
{
    cfmAudioDev_e mode = imCallGetVolumeMode();
    imCallVolumeType type = imCallGetVolumeType();
    char value[24];

    memset(value, 0, sizeof(value));
    
    if (IM_VOLUME_RING == type)
    {
        switch(mode)
        {
            case AUDIO_DEV_HEADSET:
            {
                if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HEADSET_RINGVOL, value))
                {
                    return (int32_t)strtol(value, NULL, 10);
                }

                break;
            }
            case AUDIO_DEV_HANDFREE:
            {
                if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_RING_VOL, value))
                {
                    return (int32_t)strtol(value, NULL, 10);
                }
                
                break;
            }
            default:
            {
                break;
            }
        }
        
    }
    else if(IM_VOLUME_TALK == type)
    {
        switch(mode)
        {
            case AUDIO_DEV_HEADSET:
            {
                if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HEADSET_VOL, value))
                {
                    return (int)strtol(value, NULL, 10);
                }
                
                break;
            }
            case AUDIO_DEV_HANDSET:
            {
                if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_GENERAL_SPKVOL, value))
                {
                    return (int)strtol(value, NULL, 10);
                }
                
                break;
            }
            case AUDIO_DEV_HANDFREE:
            {
                if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_VOL, value))
                {
                    return (int)strtol(value, NULL, 10);
                }
                
                break;
            }
            default:
            {
                break;
            }
        }
    }
    else if(IM_VOLUME_TONE == type)
    {
        switch(mode)
        {
            case AUDIO_DEV_HEADSET:
            {
                if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HEADSET_TONE_VOL, value))
                {
                    return (int)strtol(value, NULL, 10);
                }
                
                break;
            }
            case AUDIO_DEV_HANDSET:
            {
                if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDSET_TONE_VOL, value))
                {
                    return (int)strtol(value, NULL, 10);
                }
                
                break;
            }
            case AUDIO_DEV_HANDFREE:
            {
                if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_TONE_VOL, value))
                {
                    return (int)strtol(value, NULL, 10);
                }
                
                break;
            }
            default:
            {
                break;
            }
        }

    }
    
    return 0;
    
}

STATIC status_t imCallSetOutputVolume(int32_t volume)
{
    cfmAudioDev_e mode = imCallGetVolumeMode();
    imCallVolumeType type = imCallGetVolumeType();
    char value[24];
    
    if (IM_VOLUME_RING == type)
    {
        memset(value, 0, sizeof(value));
        snprintf(value, sizeof(value), "%d", volume);
        switch(mode)
        {
            case AUDIO_DEV_HEADSET:
            {
                return configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HEADSET_RINGVOL, value);
            }
            case AUDIO_DEV_HANDFREE:
            {
                return configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_RING_VOL, value);
            }
            default:
            {
                return ERROR;
            }
        }
    }
    else if (IM_VOLUME_TALK == type)
    {
        memset(value, 0, sizeof(value));
        snprintf(value, sizeof(value), "%d", volume);
        switch(mode)
        {
            case AUDIO_DEV_HEADSET:
            {
                return configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HEADSET_VOL, value);
            }
            case AUDIO_DEV_HANDSET:
            {
                return configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_GENERAL_SPKVOL, value);
            }
            case AUDIO_DEV_HANDFREE:
            {
                return configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_VOL, value);
            }
            default:
            {
                return ERROR;
            }
        }
    }
    else if(IM_VOLUME_TONE == type)
    {
        memset(value, 0, sizeof(value));
        snprintf(value, sizeof(value), "%d", volume);
        switch(mode)
        {
            case AUDIO_DEV_HEADSET:
            {
                return configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HEADSET_TONE_VOL, value);
            }
            case AUDIO_DEV_HANDSET:
            {
                return configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDSET_TONE_VOL, value);
            }
            case AUDIO_DEV_HANDFREE:
            {
                return configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_TONE_VOL, value);
            }
            default:
            {
                return ERROR;
            }
        }
    }
    return ERROR;
    
}

STATIC int32_t imCallVolumeChangedPlayRing()
{
    char vol[24];
    char ringName[256] = {0};
    char ringPath[256] = {0};
    bool_t  ret = ERROR;
    int32_t volume = 0;
    cfmCallState_e curCallState = CALL_STATE_IDLE;

    curCallState = imCallCallInfoGetCallState(imCallCallInfoGetCurrentChan());
    if (CALL_STATE_IDLE == curCallState)
    {
        if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_RING_VOL, vol))
        {
            volume = (int32_t)strtol(vol, NULL, 10);
        }

        if(!getPhoneSilentState() && 0 < volume)
        {
            configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_RING_TYPE, ringName);

            if (OK == pfmRingNameCheck(ringName, ringPath))
            {
                setPhoneAudioDevMode(AUDIO_DEV_HANDFREE);
                cfmPlayRingWithTimes(ringPath, 1);
                ret = OK;
                vSotDebug(imCallLogName, "ringName=[%s] ringPath=[%s] volume=[%d].\n", ringName, ringPath, volume);
            }
            else
            {
                vSotError(imCallLogName, "ringName=[%s] is not exist.\n", ringName);
            }
        }
        else
        {
            vSotDebug(imCallLogName, "phone silent volume=[%d].\n", volume);
        }
    }
    else
    {
        vSotDebug(imCallLogName, "curCallState is [%d].\n", curCallState);
    }

    return ret;
}

status_t imCallVolumeKeyProcess(bool_t on)
{
    bool_t ret = ERROR;
    int32_t volume = 0;
    
    volume = imCallGetOutputVolume();

    if (TRUE==on)
    {
        volume++;
    }
    else
    {
        volume--;
    }

    if (volume>=0 && volume <=9)
    {
        if (OK == imCallSetOutputVolume(volume))
        {
            ret = configApplySave();
        }
    }

    imCallVolumeChangedPlayRing();

    return ret;
    
}

status_t imCallVolumeCircleLongKeyProcess()
{
    bool_t ret = ERROR;
    int32_t volume = 1;

    if (OK == imCallSetOutputVolume(volume))
    {
        ret = configApplySave();
    }

    imCallVolumeChangedPlayRing();

    return ret; 
}


status_t imCallVolumeCircleKeyProcess()
{
    bool_t ret = ERROR;
    int32_t volume = 0;
    volume = imCallGetOutputVolume();
    imCallVolumeType type = imCallGetVolumeType();
    if (volume >= 9)
    {
        if(IM_VOLUME_RING == type||IM_VOLUME_TONE == type)
        {
            volume = 0;
        }
        else
        {
            volume = 1;
        }
    }
    else
    {
        volume++;
    }
    if (volume>=0 && volume <=9)
    {
        if (OK == imCallSetOutputVolume(volume))
        {
            ret = configApplySave();
        }
    }

    imCallVolumeChangedPlayRing();

    return ret; 
}

/**
 * @brief 通话中按键的处理
 * @param keyType 按键类型
 * @param status 按键状态
 * @return OK/ERROR
 */
status_t imCallKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    char keyValue = 0;
    
    keyValue = dmKeyToChar(keyType);
    caKeyRequest(keyType, status, keyValue);

    return OK;
}

/*
 * @brief 监听cfm通话callInfo变化
 * @param chan 通话的chan
 * @param callInfo cfm保存通话信息的结构体
 * @return OK/ERROR
 */
STATIC status_t imCallInfoChangedCb(int32_t chan, cfmCallInfo_t *cfmCallInfo)
{
    imCoreMsg_t msg;

    if (NULL == cfmCallInfo)
    {
        return ERROR;
    }

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCALL_EVENT_CALL_CHANGED;
    msg.u.callInfo.chan = chan;
    msg.u.callInfo.state =  cfmCallInfo->callState;

    return imCoreMsgSend(&msg);
}

/*
 * @brief 监听cfm上报的notify
 * @param chan notify的chan信息
 * @param notifyType notify的类型
 * @return OK/ERROR
 */
STATIC status_t imCallNotifyCb(int32_t chan, int32_t notifyType)
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCALL_EVENT_CALL_NOTIFY;
    msg.u.callNotifyInfo.chan = chan;
    msg.u.callNotifyInfo.type = notifyType;

    return imCoreMsgSend(&msg);
}

/**
 * @brief 监听cfm按键,并将结果发给主处理任务
 * @param keyType 按键值
 * @param isDown 是按下或者抬起
 * @return OK/ERROR
 */
STATIC int32_t imCallKeyEventNotifyCb(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    imCoreMsg_t msg;
    
    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCALL_EVENT_KEY;
    msg.u.keyEvent.key = keyType;
    msg.u.keyEvent.status = status;

    return imCoreMsgSend(&msg);
}

int32_t imCallKeyEventNotifyCbForUi(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    if((keyType <= KEY_INVALID || keyType >= MAX_KEY_NUM) || 
        (status < KEY_STATUS_PRESSED || status > KEY_STATUS_LONGLONG_CLICKED))
    {
        return ERROR;
    }
    imCallKeyEventNotifyCb(keyType, status);
    return OK;
}

/*
 * @brief 监听cfm当前通话路变化
 * @param chan 通话的chan
 * @return OK/ERROR
 */
STATIC status_t imCallCurrentCallChangedCb(int32_t chan)
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCALL_EVENT_CURRENT_CHANGED;
    msg.u.currentChanged.chan= chan;

    return imCoreMsgSend(&msg);
}

/*
 * @brief 监听cfm上报的DTMF事件
 * @param chan 通话的chan
 * @param 收到的DTMF key
 * @return OK/ERROR
 */
STATIC status_t imCallDtmfReceivedCb(int32_t chan, int32_t dtmf)
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCALL_EVENT_DTMF_RECEIVED;
    msg.u.dtmfRecv.chan = chan;
    msg.u.dtmfRecv.dtmf = dtmf;

    return imCoreMsgSend(&msg);
}

/**
 * @brief imCall向cfm注册自己的回调接口
 * @param 无
 * @return OK/ERROR
 */
STATIC status_t imCallRegisterToCfm()
{
    cfmUiCbRegistry_t imRegistry;

    memset(&imRegistry, 0, sizeof(imRegistry));
    strcpy(imRegistry.moduleName, IMCALL_REGISTER_CFM_NAME);
    imRegistry.onCallInfoChanged = imCallInfoChangedCb;
    imRegistry.onKeyEventNotify = imCallKeyEventNotifyCb;
    imRegistry.onCurrentCallChanged = imCallCurrentCallChangedCb;

    imRegistry.onAudioDeviceModeChanged = NULL;
    imRegistry.onVideoDeviceModeChanged = NULL;
    imRegistry.onCallNotify = imCallNotifyCb;
    imRegistry.onCallreceived = NULL;
    imRegistry.onDTMFReceived = imCallDtmfReceivedCb;
    imRegistry.onConfInfoChanged = NULL;
    
    return cfmUiCbRegister(&imRegistry);
}

/**
 * @brief imCall向cfm注册自己的回调接口
 * @param 无
 * @return OK/ERROR
 */
STATIC status_t imCallRegisterToCfm2()
{
    cfmUiCbRegistry_t imRegistry;

    memset(&imRegistry, 0, sizeof(imRegistry));
    strcpy(imRegistry.moduleName, IMCALL_REGISTER_CFM_NAME);
    imRegistry.onCallInfoChanged = imCallInfoChangedCb;
    imRegistry.onKeyEventNotify = imCoreKeyEventInformCb;
    imRegistry.onCurrentCallChanged = imCallCurrentCallChangedCb;

    imRegistry.onAudioDeviceModeChanged = NULL;
    imRegistry.onVideoDeviceModeChanged = NULL;
    imRegistry.onCallNotify = imCallNotifyCb;
    imRegistry.onCallreceived = NULL;
    imRegistry.onDTMFReceived = imCallDtmfReceivedCb;
    imRegistry.onConfInfoChanged = NULL;
    
    return cfmUiCbRegister(&imRegistry);
}

/**
 * @brief imCall取消注册到CFM
 * @param 无
 * @return OK/ERROR
 */
STATIC status_t imCallUnRegisterToCfm()
{
    return cfmUiCbUnRegister(IMCALL_REGISTER_CFM_NAME);
}

/**
 * @brief 根据chan获取对端号码，检查是否绑定了memory key
 * @param dsskeyIndex dsskey的下标
 * @param chan 当前通话的chan信息
 * @return TRUE/FALSE
 */
bool_t imCallDsskeyNumberBindCheck(int32_t dsskeyIndex, int32_t chan)
{
    dssKeyType_e type = DSS_KEY_TYPE_INVALID;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char value[VSOT_VALUE_MAX_LEN];
    char *remoteNumber = NULL;
    dsskeyInfo_t dsskeyInfo;
    int32_t i = 0;

    remoteNumber = imCallCallInfoGetRemoteNumber(chan);

    if (dsskeyIndex<=0 || dsskeyIndex>dsskeySoftDsskeyGetNums() || NULL==remoteNumber || 0==strlen(remoteNumber))
    {
        return FALSE;
    }
    
    vSotDebug(imCallLogName, "dsskeyIndex=[%d], remoteNumber=[%s].\n", dsskeyIndex, remoteNumber);

    memset(itemName, 0, sizeof(itemName));
    memset(value, 0, sizeof(value));
    memset(&dsskeyInfo, 0, sizeof(dsskeyInfo_t));

    snprintf(itemName, sizeof(itemName), "%s%d %s", DSSKEY_SOFT_PREFIX,dsskeyIndex, CONFIG_DSS_KEY_TYPE);
    configItemValueGetWithLen(CONFIG_DSSKEY_MODULE, CONFIG_DSS_SOFT_KEY_HEADER, itemName, value, sizeof(value));
    type = atoi(value);
    
    if (DSS_KEY_MEMORY!=type && DSS_KEY_MCAST_PAGE!=type)
    {
        return FALSE;
    }

    memset(value, 0, sizeof(value));
    snprintf(itemName, sizeof(itemName), "%s%d %s", DSSKEY_SOFT_PREFIX,dsskeyIndex, CONFIG_DSS_KEY_VALUE);
    configItemValueGetWithLen(CONFIG_DSSKEY_MODULE, CONFIG_DSS_SOFT_KEY_HEADER, itemName, value, sizeof(value));

    dsskeyConfigValueParse(type, value, &dsskeyInfo);

    for (i = 0; i < uListSize(dsskeyInfo.u.memory.numberList); i++)
    {
        if (0 == strcmp(uListGet(dsskeyInfo.u.memory.numberList, i), remoteNumber))
        {
            return TRUE;
        }
        else
        {
            if (FALSE == uListEol(dsskeyInfo.u.memory.numberList, i))
            {
                continue;
            }
            else
            {
                return FALSE;
            }
        }
    }
}

/**
 * @brief imCall模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleInit()
{
    memset(&gImCallInfo, 0, sizeof(imCallCallInfo_t));
    gImCallInfo.callList = uListInit(0);
    
    imCallRegisterToCfm();
    imCallConfigModuleInit();

    vSotDebug(imCallLogName, "imCall init finished!\n");
    
    return OK;
}

/**
 * @brief xgui进行imCall模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleExtInit()
{
    memset(&gImCallInfo, 0, sizeof(imCallCallInfo_t));
    gImCallInfo.callList = uListInit(0);
    
    imCallRegisterToCfm2();
    imCallConfigModuleInit();

    vSotDebug(imCallLogName, "imCall init finished!\n");
    
    return OK;
}

/**
 * @brief imCall模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleUnInit()
{
    imCallUnRegisterToCfm();
    imCallConfigModuleUninit();

    vSotDebug(imCallLogName, "imCall Uninit finished!\n");
    
    return OK;
}


