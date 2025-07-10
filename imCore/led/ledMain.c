/**
 * @file ledMain.c
 * @brief 负责LED灯的主处理
 * @author Candy 2018-12-18
 */

#include "ledConfig.h"
#include "imAppApi.h"
#include "imCallApi.h"
#include "imCoreMain.h"
#include "cfmApi.h"
#include "dmApi.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "configApi.h"
#include "pfmEvent.h"
#include "uTimer.h"
//#include "pfmSms.h"
//#include "pfmMwi.h"
#include "pmProtocol.h"
#include "nmApi.h"
#include "ulist.h"
#include "uMem.h"
#include "uEvent.h"
#include "uMap.h"
#include "uString.h"
#include "dsskeyApi.h"
#include "backlightApi.h"
#include "securityApi.h"
#include "sysInfoApi.h"
#include "imLedApi.h"
#include "ledConfig.h"
#include "dsskeyCommon.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IM_LED_SYS_STARTUP_TIMEOUT  2000 /*单位毫秒*/

STATIC void imReadCardLedOffProcess(int status);

typedef struct
{
    bool_t ethernetDown;     /*网线没插入*/
    bool_t netDisconnected;  /*网络断开*/
    bool_t ipConflict;       /*IP 冲突*/
    bool_t sipRegFailed;     /*注册失败*/
    bool_t missedCall; /*有未接来电*/
    bool_t newMessage; /*有未读短信息*/
    bool_t newMwi;     /*有未读MWI*/
    bool_t inUsing;    /*dialing或者talking状态*/
    bool_t hold;       /*holding或者held状态*/
    bool_t ring;       /*来电*/
    bool_t mute;       /*talking mute*/
    bool_t ringMute;   /*ringing mute*/
    bool_t bootPrompt; /*开机提示*/
    bool_t agingtestMark; /*老化测试标志   */
    bool_t resetPhone; /*恢复出厂提示   */
    bool_t dndStatus;  /*DND状态*/
    bool_t outputStatus;  /*output状态*/
    bool_t cleanMode;  /*清洁模式*/
    bool_t presence;   /*护士在场*/
    bool_t trying;     /*trying状态*/
    bool_t ncsIsTrying; /*ncs trying状态*/
}imLedEventInfo_t;

/**
 * @brief imLed维护的当前通话的相关信息
 */
typedef struct
{
    int32_t chan;           /**< 通话chan */
    cfmCallState_e state;   /**< 通话的状态 */
}imLedCallInfo_t;

typedef struct
{
    dsskeyNcsSubType_e ncsCallState;
    bool_t ncsIsPresence;
    bool_t ncsIsCleanMode;
    bool_t ncsIsTrying;
}imLedNcsStateInfo_t;

STATIC imLedEventInfo_t gImLedInfo;
STATIC int32_t gImLedNums = 0;
STATIC ulist_t *gLedCallList = NULL;  /*通话列表 */
STATIC uint32_t cardTimeId = 0;
STATIC uint32_t backTimeId = 0;
STATIC char *imLedLogName = "vsot.imCore.ledMain";
STATIC int32_t gImLedOutputStatus[10] = {0};

STATIC uMapValue_t imLedMapHardLed[] =
{
    {IM_LED_NONE,    DM_LED_NONE},
    {IM_LED_INDEX1,  DM_LED_CUSTOM1},
    {IM_LED_INDEX2,  DM_LED_CUSTOM2},
    {IM_LED_INDEX3,  DM_LED_CUSTOM3},
    {IM_LED_INDEX4,  DM_LED_CUSTOM4},
    {IM_LED_INDEX5,  DM_LED_CUSTOM5},
    {ERROR,          DM_LED_NONE},
};

void imLedCustomerUpadteOffNotify()
{
    int i = 1;
    int num = sysInfoGetLedNums();
    for(i = 1; i <= num; i++)
    {
        imLedStateUpdateNotify(i, DM_LED_CTL_OFF, 0);
    }
}

void imLedCustomerUpadteNotify()
{
    int i = 1;
    int num = sysInfoGetLedNums();
    for(i = 1; i <= num; i++)
    {
        imLedStateUpdateNotify(i, DM_LED_CTL_INVALID, DM_LED_CTL_INVALID);
    }
}

STATIC void imLedSysStartupCompleted()
{
    gImLedInfo.bootPrompt = FALSE;

    imLedCustomerUpadteNotify();
}


/**
 * @brief 初始化通话相关的状态,均设置为FALSE
 * @param void
 * @return OK/ERROR
 */
STATIC status_t imLedWithCallStateDefault()
{
    gImLedInfo.hold = FALSE;
    gImLedInfo.inUsing = FALSE;
    gImLedInfo.ring = FALSE;
    gImLedInfo.trying = FALSE;

    return OK;
}

/**
 * @brief 根据通话状态设置灯的状态值
 * @param state 通话状态
 * @return void
 */
STATIC status_t imLedWithCallStateSet(cfmCallState_e state)
{
    switch (state)
    {
        case CALL_STATE_DIALING:
        case CALL_STATE_ALERTING:
        case CALL_STATE_TRYING:
            gImLedInfo.trying = TRUE;
            break;
        case CALL_STATE_TRANSFERRING:
        case CALL_STATE_TALKING:
        case CALL_STATE_ENDING:
        {
            gImLedInfo.inUsing = TRUE;
            break;
        }
        case CALL_STATE_HELD:
        case CALL_STATE_HOLDING:
        {
            gImLedInfo.hold = TRUE;
            gImLedInfo.inUsing = TRUE;
            break;
        }
        case CALL_STATE_RING:
        {
            gImLedInfo.ring = TRUE;
            break;
        }
        default:
        {
            break;
        }
    }

    return OK;
}

STATIC void imLedStateShow()
{
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.netDisconnected?"netDisconnected":"not netDisconnected");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.ethernetDown?"ethernetDown":"not ethernetDown");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.sipRegFailed?"sipRegFailed":"not sipRegFailed");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.hold?"hold":"not hold");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.inUsing?"talking":"not talking");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.missedCall?"missedCall":"not missedCall");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.mute?"mute":"not mute");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.ringMute?"ringMute":"ring not mute");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.newMessage?"message":"not message");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.newMwi?"newMwi":"not newMwi");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.ring?"ring":"not ring");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.agingtestMark?"agingtestMark":"not agingtestMark");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.dndStatus?"dndStatus":"not dndStatus");
    vSotDebug(imLedLogName, "is %s\n", gImLedInfo.outputStatus?"outputStatus":"not outputStatus");
}

char *imLedActionToString(dmLedCtl_e action)
{
    switch (action)
    {
        case DM_LED_CTL_OFF:            return "off";
        case DM_LED_CTL_ON:             return "on";
        case DM_LED_CTL_BLINK_SLOW:     return "slow";
        case DM_LED_CTL_BLINK_FAST:     return "fast";
        default:  return "invalid";
    }
}

STATIC status_t imLedCtrl(imLedType_e index, dmLedCtl_e action, dmLedColor_e color)
{
    dmLedCtl_e dmCmd = DM_LED_CTL_OFF;
    dmLedType_e dmType = 0;
    int32_t on = 0;
    int32_t off = 0;

    if (DM_LED_CTL_BLINK_FAST == action)
    {
        dmCmd = DM_LED_CTL_BLINK_CUSTOMIZED;
        on = IM_LED_BLINK_FAST_ON_DURATION;
        off = IM_LED_BLINK_FAST_OFF_DURATION;
    }
    else if (DM_LED_CTL_BLINK_SLOW == action)
    {
        dmCmd = DM_LED_CTL_BLINK_CUSTOMIZED;
        on = IM_LED_BLINK_SLOW_ON_DURATION;
        off = IM_LED_BLINK_SLOW_OFF_DURATION;
    }   
    else
    {
        dmCmd = action;
    }

    dmType = uMapValueById(imLedMapHardLed, index);
    
    return dmLedCtl(dmType, dmCmd, color, on, off);
    
}

/**
 * @brief 根据话机状态获取灯的配置值
 * @param void
 * @return 返回配置的值
 */
STATIC status_t imLedGetActionByState(int32_t index, int32_t *action, int32_t *color)
{
    int32_t value = 0;
    int32_t val = 0;

    if (NULL==color || NULL==action)
    {
        return ERROR;
    }

    if(gImLedInfo.resetPhone)
    {
        value = imLedConfigGetResetAction(index);
        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetResetColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    if (gImLedInfo.agingtestMark)
    {
        *action = DM_LED_CTL_INVALID;
        *color = DM_LED_COLOR_INVALID;
        return OK;
    }

    if (gImLedInfo.bootPrompt)
    {
        value = imLedConfigGetBootAction(index);
        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetBootColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }
    //clean mode
    if (gImLedInfo.cleanMode)
    {
        value = imLedConfigGetCleanModeAction(index);
        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetCleanModeColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    if(gImLedInfo.outputStatus)
    {
        value = imLedConfigGetOutputAction(index);
        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetOutputColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    if ((gImLedInfo.ethernetDown && gImLedInfo.netDisconnected) || gImLedInfo.netDisconnected || gImLedInfo.ipConflict)
    {
        value = imLedConfigGetNetAction(index);
        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetNetColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    if (TRUE == gImLedInfo.sipRegFailed)
    {
        value = imLedConfigGetRegAction(index);

        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetRegColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    //presence
    if (gImLedInfo.presence)
    {
        value = imLedConfigGetPresenceAction(index);

        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetPresenceColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    if (gImLedInfo.trying || gImLedInfo.ncsIsTrying)
    {
        value = imLedConfigGetTryingAction(index);

        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetTryingColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    if (gImLedInfo.ring)
    {
        value = imLedConfigGetRingAction(index);

        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetRingColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    if (gImLedInfo.hold)
    {
        value = imLedConfigGetHoldAction(index);

        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetHoldColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    if (gImLedInfo.mute || gImLedInfo.ringMute)
    {
        value = imLedConfigGetMuteAction(index);

        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetMuteColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    if (gImLedInfo.inUsing)
    {
        value = imLedConfigGetInUsingAction(index);

        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetInUsingColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

    if (gImLedInfo.dndStatus)
    {
    	value = imLedConfigGetDndAction(index);

    	if (value >= DM_LED_CTL_OFF)
    	{
            val = imLedConfigGetDndColor(index);

    	    *action = value;
    	    *color = val;

    	    return OK;
    	}
    	
    }
    
    if (FALSE == gImLedInfo.sipRegFailed)
    {
        value = imLedConfigGetIdleAction(index);

        if (value >= DM_LED_CTL_OFF)
        {
            val = imLedConfigGetIdleColor(index);

            *action = value;
            *color = val;

            return OK;
        }
    }

#if 0
    if (gImLedInfo.missedCall)
    {
        value = imLedConfigGetMissedCallAction(index);
        if (value > DM_LED_CTL_OFF)
        {
            val = imLedConfigGetMissedCallColor(index);
            
            *action = value;
            *color = val;
            
            return OK;
        }
    }
    
    if (gImLedInfo.newMessage || gImLedInfo.newMwi)
    {
        value = imLedConfigGetMessageAction(index);
        if (value > DM_LED_CTL_OFF)
        {
            val = imLedConfigGetMessageColor(index);
            
            *action = value;
            *color = val;
            
            return OK;
        }
    }
#endif

    value = imLedConfigGetDefaultAction(index);
    val = imLedConfigGetDefaultColor(index);
    *action = value;
    *color = val;

    return OK;
}

void imLedSetLedInfoAgingState(bool_t setValue)
{
    gImLedInfo.agingtestMark = setValue;
    if(setValue)
    {
        imLedStateSet(IM_LED_INDEX1,DM_LED_CTL_BLINK_SLOW,DM_LED_COLOR_GREEN);
    }
    else
    {
        imLedCustomerUpadteNotify();
    }
}

status_t imLedStateUpdateByState(imLedType_e index)
{
    int32_t action = 0;
    int32_t color = 0;
    int32_t i = 0;

    //imLedStateShow();
    if (index>IM_LED_NONE && index<=gImLedNums)
    {
        imLedGetActionByState(index-1, &action, &color);
        imLedCtrl(index, action, color);
        vSotDebug(imLedLogName, "action=[%s]", imLedActionToString(action));
    }
    else
    {
        /*更新所有的灯*/
        for (i=1; i<=gImLedNums; i++)
        {
            imLedGetActionByState(i-1, &action, &color);
            imLedCtrl(i, action, color);
            vSotDebug(imLedLogName, "led=[%d], action=[%s]", i, imLedActionToString(action));
        }
    }

    return OK;
}

status_t imFunctionLedCtl(bool_t mode)
{
    if(mode)
    {
        dmLedCtl(DM_LED_KEYBOARD, DM_LED_CTL_ON, 0, 0, 0);
        if (imLedConfigGetEnableCardLed())
        {
            dmLedCtl(DM_LED_CARD_READER1, DM_LED_CTL_ON, 0, 0, 0);
        }
        dmLedCtl(DM_LED_CUSTOM9, DM_LED_CTL_ON, DM_LED_COLOR_GREEN, 0, 0);
        dmLedCtl(DM_LED_CUSTOM10, DM_LED_CTL_ON, DM_LED_COLOR_RED, 0, 0);
    }
    else
    {
        dmLedCtl(DM_LED_KEYBOARD, DM_LED_CTL_OFF, 0, 0, 0);
        dmLedCtl(DM_LED_CARD_READER1, DM_LED_CTL_OFF, 0, 0, 0);
        dmLedCtl(DM_LED_CUSTOM9, DM_LED_CTL_OFF, DM_LED_COLOR_GREEN, 0, 0);
        dmLedCtl(DM_LED_CUSTOM10, DM_LED_CTL_OFF, DM_LED_COLOR_RED, 0, 0);
    }

    return OK;
}

/**
 * @brief 更新灯的状态
 * @param index 灯的编号，从1开始
 * @retrun OK/ERROR
 */
status_t imLedStateUpdateProcess(imLedType_e index, dmLedCtl_e action, dmLedColor_e color)
{
    if (action>=0 && color>=0)
    {
        imLedStateSet(index, action, color);
    }
    else
    {
        imLedStateUpdateByState(index);
    }

    return OK;
}

/**
 * @brief 节能模式的处理
 * @param mode 节能模式状态
 * @retrun OK/ERROR
 */
status_t imLedSavePowerProcess(bool_t mode)
{
    imFunctionLedCtl(mode);
    return OK;
}

/**
 * @brief 用指定的动作设置灯的状态
 * @param index 灯的编号，从1开始
 * @param action 要设置的动作，快闪，慢闪，常亮，灭
 * @param color 灯的颜色
 * @retrun OK/ERROR
 */
status_t imLedStateSet(imLedType_e index, dmLedCtl_e action, dmLedColor_e color)
{
    return imLedCtrl(index, action, color);
}

STATIC int32_t imLedCheckAllLineRegisterState()
{
    int32_t regState = 0;
    int32_t maxLine = 0;
    int32_t line = 0;
    int32_t sum = 0;


    maxLine = pmConfigGetSipLineNums() - 1;
    for (line=1; line<=maxLine; line++)
    {
        pmGetRegisterStatebyLine(line, &regState, NULL);
        if (REGISTER_SUCESS==regState)
        {
            return FALSE;
        }
        else if (REGISTER_UNREGISTER==regState)
        {
            sum++;
        }
    }

    if (maxLine==sum)
    {
        return -1;
    }

    return TRUE;
}

STATIC int32_t imLedDndState()
{
    char itemName[VSOT_ITEM_NAME_MAX_LEN] = {'\0'};
    char itemValue[VSOT_VALUE_MAX_LEN] = {'\0'};

    sprintf (itemName, "%s1 %s", PORT_PREFIX, CONFIG_CFM_DND_MODE);
    configItemValueGet(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, itemName, itemValue);
    if (atoi(itemValue) == 1 || atoi(itemValue) == 2)
    {
    	return TRUE;
    }

    return FALSE;
}


STATIC status_t imLedStateInit()
{
    if (TRUE == nmIsNetworkAvailable())
    {
        gImLedInfo.netDisconnected = FALSE;
        gImLedInfo.ethernetDown = FALSE;
    }
    else
    {
        gImLedInfo.netDisconnected = TRUE;
        if (DM_ETH_LINK_CONNECTED == dmEthLinkStatusGet())
        {
            gImLedInfo.ethernetDown = FALSE;
        }
        else
        {
            gImLedInfo.ethernetDown = TRUE;
        }
    }

    if (TRUE == imLedCheckAllLineRegisterState())
    {
        gImLedInfo.sipRegFailed = TRUE;
    }
    else if(FALSE == imLedCheckAllLineRegisterState())
    {
        gImLedInfo.sipRegFailed = FALSE;
    }
    else
    {
        gImLedInfo.sipRegFailed = -1;
    }

    if (TRUE == imLedDndState())
    {
        gImLedInfo.dndStatus = TRUE;
    }
    else
    {
        gImLedInfo.dndStatus = FALSE;
    }

    #if 0
    if (getCallLogIdBySearchType(GET_ALL_MISS_CALL_UNREAD, NULL) > 0)
    {
        gImLedInfo.missedCall = TRUE;
    }
    else
    {
        gImLedInfo.missedCall = FALSE;
    }

    if (getReceivedUnreadSms(NULL) > 0)
    {
        gImLedInfo.newMessage = TRUE;
    }
    else
    {
        gImLedInfo.newMessage = FALSE;
    }

    if (pfmMwiGetNewMessageNums() > 0)
    {
        gImLedInfo.newMwi = TRUE;
    }
    else
    {
        gImLedInfo.newMwi = FALSE;
    }
    #endif

    return OK;
    
}

STATIC int32_t imLedPfmEventProcessCb(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    pfmEventChanged_t *pfmEvent = NULL;

    pfmEvent = (pfmEventChanged_t*)eventParam;
    if (NULL == pfmEvent)
    {
        vSotDebug(imLedLogName, "param invalid\n");
        return -1;
    }
    switch (pfmEvent->type)
    {
        case PFM_LINE_REG_STATE:
        {
            if (TRUE == imLedCheckAllLineRegisterState())
            {
                /*所有的线路都注册失败了*/
                gImLedInfo.sipRegFailed = TRUE;
            }
            else if(FALSE == imLedCheckAllLineRegisterState())
            {
                /*所有的线路中有一路注册成功*/
                gImLedInfo.sipRegFailed = FALSE;
            }
            else
            {
                gImLedInfo.sipRegFailed = -1;
            }
            break;
        }
        case PFM_NEW_UNREAD_MESSAGE:
        {
            if (pfmEvent->u.sms.nums > 0)
            {
                gImLedInfo.newMessage = TRUE;
            }
            else
            {
                gImLedInfo.newMessage = FALSE;
            }
            
            break;
        }
        case PFM_NEW_UNREAD_MWI:
        {
            if (pfmEvent->u.mwi.nums > 0)
            {
                gImLedInfo.newMwi = TRUE;
            }
            else
            {
                gImLedInfo.newMwi = FALSE;
            }
            
            break;
        }
        case PFM_NEW_UNREAD_CALL:
        {
            if (pfmEvent->u.call.nums > 0)
            {
                gImLedInfo.missedCall = TRUE;
            }
            else
            {
                gImLedInfo.missedCall = FALSE;
            }
            
            break;
        }
        case PFM_NET_CONNECTED:
        {
            /*网线插上*/
            gImLedInfo.ethernetDown = FALSE;
            break;
        }
        case PFM_NET_DISCONNECTED:
        {
            /*网线断开*/
            gImLedInfo.ethernetDown = TRUE;
            break;
        }
        case PFM_IP_OBTAIN_SUCCESS:
        {
            gImLedInfo.netDisconnected = FALSE;
            break;
        }
        case PFM_IP_OBTAIN_FAILED:
        {
            if (TRUE == nmIsNetworkAvailable())
            {
                gImLedInfo.netDisconnected = FALSE;
            }
            else
            {
                gImLedInfo.netDisconnected = TRUE;
            }
            
            break;
        }
        case PFM_SYS_STARTED:
        {
            /*进入待机，快闪一次*/
            gImLedInfo.bootPrompt = TRUE;
            uTimerAdd((void*)imLedSysStartupCompleted, NULL, IM_LED_SYS_STARTUP_TIMEOUT);
            imLedStateInit();
            break;
        }
    	case PFM_IP_CONFLICT:
        {
            gImLedInfo.ipConflict = pfmEventGetIpConfictState();
            break;
        }
        case PFM_DND_MODE_CHANGED:
        {
            if (TRUE == imLedDndState())
            {
                gImLedInfo.dndStatus = TRUE;
            }
            else 
            {
                gImLedInfo.dndStatus = FALSE;
            }

            break;
        }
        case PFM_MUTE_CONFIG_CHANGED:
        {
            if(TRUE == pfmEvent->u.mute.state)
            {
                gImLedInfo.ringMute = TRUE;
            }
            else
            {
                gImLedInfo.ringMute = FALSE;
            }

            break;
        }
        default:
        {
            vSotDebug(imLedLogName, "type=[%d] not process\n", pfmEvent->type);
            return 0;
        }
    }

    imLedCustomerUpadteNotify();

    return 0;
}

STATIC int32_t imLedNcsEventProcessCb(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    imLedNcsStateInfo_t* ncsState = NULL;
    ncsState = (imLedNcsStateInfo_t*)eventParam;

    if(gImLedInfo.cleanMode != ncsState->ncsIsCleanMode)
    {
        gImLedInfo.cleanMode = ncsState->ncsIsCleanMode;
    }
    if(gImLedInfo.presence != ncsState->ncsIsPresence)
    {
        gImLedInfo.presence = ncsState->ncsIsPresence;
    }
    if(gImLedInfo.ncsIsTrying != ncsState->ncsIsTrying)
    {
        gImLedInfo.ncsIsTrying = ncsState->ncsIsTrying;
    }

    imLedStateUpdateNotify(IM_LED_INDEX1, DM_LED_CTL_INVALID, DM_LED_CTL_INVALID);
}
status_t imLedSavePowerUpdateNotify(bool_t mode)
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMLED_EVENT_SAVE_POWER;
    msg.u.ledSavePowerEvent.mode = mode;

    return imCoreMsgSend(&msg);
}

status_t imLedStateUpdateNotify(imLedType_e index, dmLedCtl_e action, dmLedColor_e color)
{
    imCoreMsg_t msg;

    if (index < IM_LED_NONE)
    {
        return ERROR;
    }

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMLED_EVENT_STATE_UPDATE;
    msg.u.ledUpdateEvent.index = index;
    msg.u.ledUpdateEvent.action = action;
    msg.u.ledUpdateEvent.color = color;
    
    return imCoreMsgSend(&msg);
}
/**
 * @brief 根据通话状态设置灯的状态
 * @param chan 
 * @retrun OK/ERROR
 */
STATIC status_t imLedWithCallStateUpdate()
{
    int32_t pos = 0;
    imLedCallInfo_t *call = NULL;
    
    pos = 0;
    while (!uListEol(gLedCallList, pos))
    {
        call = (imLedCallInfo_t *)uListGet(gLedCallList, pos);
        if (call)
        {
            imLedWithCallStateSet(call->state);
        }
        
        pos++;
    }

    return OK;
}

/**
* @brief 删除已有的call信息
* @param chan 要删除的通话的chan信息
* @return OK/ERROR
*/
STATIC status_t imLedCallDelCallByChan(int32_t chan)
{
    int32_t pos = 0;
    imLedCallInfo_t *call = NULL;
    
    pos = 0;
    while (!uListEol(gLedCallList, pos))
    {
        call = (imLedCallInfo_t *)uListGet(gLedCallList, pos);
        if (call && call->chan == chan)
        {
            uListRemove(gLedCallList, pos);
            uFree(call);
            break;
        }
        
        pos++;
    }

    return OK;
    
}

/**
* @brief 更新通话状态
* @param chan 通话的chan
* @param state 通话状态
* @return OK/ERROR
*/
STATIC status_t imLedCallSetCallState(int32_t chan, cfmCallState_e state)
{
    int32_t pos = 0;
    imLedCallInfo_t *call = NULL;

    pos = 0;
    while (!uListEol(gLedCallList, pos))
    {
        call = (imLedCallInfo_t *)uListGet(gLedCallList, pos);
        if (call && call->chan == chan)
        {
            call->state = state;
            return OK;
        }

        pos++;
    }

    call = (imLedCallInfo_t *)uMalloc(sizeof(imLedCallInfo_t));
    if (NULL == call)
    {
        logInfo(imLedLogName, "No memory available!!!\n");
        return OK;
    }

    call->chan = chan;
    call->state = state;
    
    if (uListAppend(gLedCallList, (addr_t)call) < 0)
    {
        uFree(call);
    }

    return OK;

}


STATIC int32_t imLedEventResetPhoneProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    storageResetType_e resetType;
    resetType = (storageResetType_e)eventParam;

    if (resetType == STORAGE_RESET_ALL)
    {
        gImLedInfo.resetPhone = TRUE;
        imLedStateUpdateNotify(0, DM_LED_CTL_INVALID, 0);
    }
}

STATIC void imReadCardLedOnProcess(int status)
{    
    dmLedCtl(DM_LED_CARD_READER1, status, 0, 0, 0);
    cardTimeId = 0;    
    if (0 == imLedConfigGetEnableCardLed())
    {
        cardTimeId = uTimerAdd((void*)imReadCardLedOffProcess, (void *)DM_LED_CTL_OFF, 400);
    }
}

STATIC void imReadCardLedOffProcess(int status)
{    
    dmLedCtl(DM_LED_CARD_READER1, status, 0, 0, 0);
    if (imLedConfigGetEnableCardLed())
    {
        cardTimeId = uTimerAdd((void*)imReadCardLedOnProcess, (void *)DM_LED_CTL_ON, 400);
    }
    else
    {
        cardTimeId = 0;    
    }
}

STATIC int32_t imLedEventReceiveCardProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{    
    if (cardTimeId == 0)
    {
        imLedStateUpdateNotify(0, DM_LED_CTL_INVALID, 0);
        if (imLedConfigGetEnableCardLed())
        {
            cardTimeId = uTimerAdd((void*)imReadCardLedOffProcess, (void*)DM_LED_CTL_OFF, 200);
        }
        else
        {            
            cardTimeId = uTimerAdd((void*)imReadCardLedOnProcess, (void*)DM_LED_CTL_ON, 200);
        }
    }
}

STATIC int32_t imLedEventReceiveOutputProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{    
    imOutputRaiseInfo_t *info = NULL;
    int value=0, i=0;

    info = (imOutputRaiseInfo_t *)eventParam;
    if (NULL == info)
    {
        return -1;
    }

    if (0>=info->index || info->index>outputConfigGetOutputNums())
    {
        return -1;
    }

    gImLedOutputStatus[info->index-1] = info->trigger;
    
    for(i = 0; i < outputConfigGetOutputNums(); i++)
    {
        value += gImLedOutputStatus[i];
    }

    if(value > 0)
    {
        gImLedInfo.outputStatus = TRUE;
    }
    else
    {
        gImLedInfo.outputStatus = FALSE;
    }

    imLedCustomerUpadteNotify();
}

status_t imLedMuteKeyStateSet(bool_t state)
{
    cfmPhoneState_e phoneState = getPhoneState();

    if (TRUE == state)
    {
        if (PHONE_STATE_TALKING==phoneState)
        {
            /*通话中的mute*/
            gImLedInfo.mute = TRUE;
        }
        else
        {
            /*算异常情况，暂不处理*/
        }
    }
    else
    {
        if (PHONE_STATE_TALKING==phoneState)
        {
            /*通话中解除mute*/
            gImLedInfo.mute = FALSE;
        }
        else
        {
            /*可能是通话结束解除mute，此时应该判断一下silent的状态*/
            gImLedInfo.mute = FALSE;
        }
    }

    imLedCustomerUpadteNotify();

    return OK;
}

STATIC int32_t imLedEventReceiveMuteProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    if(NULL == eventParam)
    {
        vSotWarn(imLedLogName, "%s param invalid\n",__func__);
        return ERROR;
    }

    if (getPhoneMuteState())
    {
        imLedMuteKeyStateSet(TRUE);
    }
    else
    {
        imLedMuteKeyStateSet(FALSE);
    }

    return 0;
}

STATIC void imBackLedOnProcess()
{
    dmLedCtl(DM_LED_CUSTOM10, DM_LED_CTL_ON, DM_LED_COLOR_GREEN, 0, 0);
    backTimeId = 0;
}

STATIC void imBackLedOffProcess()
{
    if (backTimeId == 0)
    {
        dmLedCtl(DM_LED_CUSTOM10, DM_LED_CTL_OFF, DM_LED_COLOR_GREEN, 0, 0);
        backTimeId = uTimerAdd((void*)imBackLedOnProcess, 0, 1000);
    }
}

STATIC void imCallLedProcess(cfmCallState_e state)
{
    if (state == CALL_STATE_TRYING || state == CALL_STATE_ALERTING || state == CALL_STATE_DIALING || state == CALL_STATE_TALKING || state == CALL_STATE_RING)
    {
        dmLedCtl(DM_LED_CUSTOM9, DM_LED_CTL_ON, DM_LED_COLOR_RED, 0, 0);
    }
    else
    {
        dmLedCtl(DM_LED_CUSTOM9, DM_LED_CTL_ON, DM_LED_COLOR_GREEN, 0, 0);
    }

    if (state == CALL_STATE_IDLE)
    {
        imBackLedOffProcess();
    }
}


STATIC int32_t imLedCallStateChangedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    imCallInfo_t *info = NULL;
    int index = 1;

    info = (imCallInfo_t *)eventParam;
    if (NULL == info)
    {
        vSotWarn(imLedLogName, "param invalid\n");
        return -1;
    }

    imCallLedProcess(info->changedState);

    if (CALL_STATE_IDLE == info->changedState)
    {
        imLedCallDelCallByChan(info->changedChan);
    }
    else
    {
        imLedCallSetCallState(info->changedChan, info->changedState);
    }

    if(CALL_STATE_RING != info->changedState)
    {
        if(TRUE == gImLedInfo.ringMute)
        {
            gImLedInfo.ringMute = FALSE;
        }
    }

    imLedWithCallStateDefault();
    imLedWithCallStateUpdate();
    
    imLedCustomerUpadteNotify();
    return 0;
}

int32_t ledSavePower(int32_t level)
{
    int value = 0;
    bool_t savePowerMode = 0;
    value = imLedConfigGetSavePower();
    if(value != 1)
    {
        vSotDebug(imLedLogName, "imLed is not save power mode!\n");
        return ERROR;
    }

    value = configItemValueGetInteger(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_LCD_LUMINANCE_LEVEL);

    if(value != level)
    {
        savePowerMode = 0;
        imLedCustomerUpadteOffNotify();
    }
    else
    {
        savePowerMode = 1;
        imLedCustomerUpadteNotify();
    }

    imLedSavePowerUpdateNotify(savePowerMode);
    return OK;
}

status_t imLedSavePowerModePorcess(int mode)
{
    if(mode)
    {
        imLedSavePowerRegister();
    }
    else
    {
        imLedSavePowerUnRegister();
    }
}

status_t imLedCardLedModePorcess(int mode)
{
    if (mode)
    {
        imLedCustomerUpadteNotify();
        imLedSavePowerUpdateNotify(mode);
    }
    else 
    {
        dmLedCtl(DM_LED_CARD_READER1, DM_LED_CTL_OFF, 0, 0, 0);
    }
}

status_t imLedSavePowerUnRegister()
{
    backlightPwmSetCbUnRegister(ledSavePower);
    imLedSavePowerUpdateNotify(TRUE);
}

status_t imLedSavePowerRegister()
{
    if(TRUE == imLedConfigGetSavePower())    
    {
        backlightPwmSetCbRegister(ledSavePower);
    }
}

/**
 * @brief imLed模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imLedModuleInit()
{
    int32_t nums = 0;
    
    nums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_LED_NUMS);
    if (0 >= nums)
    {
        vSotInfo(imLedLogName, "led number=[%d] get error!\n", nums);
        return OK;
    }
    else if (IM_LED_MAX < nums)
    {
        vSotInfo(imLedLogName, "led number too much!\n");
        nums = IM_LED_MAX;
    }
    
    gImLedNums = nums;

    memset(&gImLedInfo, 0, sizeof(imLedEventInfo_t));
    gLedCallList = uListInit(FALSE);

    imLedConfigModuleInit(gImLedNums);

    imLedSavePowerRegister();

    if (0 == imLedConfigGetEnableCardLed())
    {
        dmLedCtl(DM_LED_CARD_READER1, DM_LED_CTL_OFF, 0, 0, 0);
    }

    gImLedInfo.sipRegFailed = -1;
    gImLedInfo.ncsIsTrying = FALSE;
    uEventCare(PFM_EVENT_REPORT_NAME, (EVENTPROCESS)imLedPfmEventProcessCb, NULL);
    uEventCare(IM_EVENT_CALL_CHANGED, (EVENTPROCESS)imLedCallStateChangedCb, NULL);
    uEventCare(STORAGE_RESET_EVENT_NAME, (EVENTPROCESS)imLedEventResetPhoneProcess, NULL);
    uEventCare(IM_SECURITY_RECEIVE_CARD_TRIGGER, (EVENTPROCESS)imLedEventReceiveCardProcess, NULL);
    uEventCare(IM_SECURITY_OUTPUT_TRIGGER, (EVENTPROCESS)imLedEventReceiveOutputProcess, NULL);
    uEventCare(CFM_BROADCAST_EVENT_PHONE_MUTE_STATE_CHANGED, (EVENTPROCESS)imLedEventReceiveMuteProcess, NULL);
    uEventCare("NCS_STATE_CHANGED", (EVENTPROCESS)imLedNcsEventProcessCb, NULL);
    //imLedDsskeyInit();    /*目前没有产品在用 先不处理*/

    vSotDebug(imLedLogName, "imLed init finished, num=[%d]!\n", gImLedNums);
    
    return OK;
}

/**
 * @brief imLed模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imLedModuleUnInit()
{
    imLedConfigModuleUnInit();
    imLedDsskeyUiCallBackUnRegister();
    vSotDebug(imLedLogName, "imLed Uninit finished!\n");
    
    return OK;
}

