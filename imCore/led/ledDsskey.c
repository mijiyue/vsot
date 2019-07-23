/**
 * @file ledDsskey.c
 * @brief 负责Dsskey LED灯的处理
 * @author Shawn 2019-06-13
 */

#include "imAppApi.h"
#include "imCoreMain.h"
#include "dmApi.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "configApi.h"
#include "ulist.h"
#include "uMap.h"
#include "uString.h"
#include "dsskeyApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IM_LED_BLINK_FAST_TIMES 3
#define IM_LED_REGISTER_DSSKEY_NAME "vsot"

STATIC uint32_t gLedLockTimerId = 0;
STATIC char *imLedDsskeyLogName = "vsot.imCore.ledDsskey";

STATIC uMapValue_t imLedDsskeyMapHardLed[] = 
{
    {IM_LED_NONE,    DM_LED_NONE},
    {IM_LED_DSSKEY1, DM_LED_DSSKEY1},
    {IM_LED_DSSKEY2, DM_LED_LOCK},
    {IM_LED_DSSKEY3, DM_LED_DSSKEY3},
    {ERROR,          DM_LED_NONE},
};

STATIC char *imLedDsskeyCallStateToString(dsskeyCallStatus_e status)
{
    switch (status)
    {
        case DSS_CALL_REG_FAILED:      return "failed";
        case DSS_CALL_REG_UNREGISTER:  return "unRegister";
        case DSS_CALL_STATE_IDLE:      return "idle";
        case DSS_CALL_STATE_DIALING:   return "dialing";
        case DSS_CALL_STATE_ONGOING:   return "ongoing";
        case DSS_CALL_STATE_RING:      return "ring";
        case DSS_CALL_STATE_TALKING:   return "talking";
        case DSS_CALL_STATE_HOLD:      return "hold";
        default: return "invalid status";
    }
}

STATIC status_t imLedDsskeyCtrl(imLedType_e index, dmLedCtl_e action, dmLedColor_e color)
{
    int32_t on = 0;
    int32_t off = 0;
    dmLedCtl_e dmCmd = DM_LED_CTL_OFF;
    dmLedType_e dmType = DM_LED_NONE;    
    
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

    dmType = uMapValueById(imLedDsskeyMapHardLed, index);

    if (DM_LED_NONE != dmType)
    {
        return dmLedCtl(dmType, dmCmd, color, on, off);
    }
    else
    {
        return ERROR;
    }
}

status_t imLedKeyCallChangedProcess(int32_t keyIndex, dsskeyCallStatus_e status)
{
    imLedType_e ledType = IM_LED_NONE;
    dmLedCtl_e dmCmd = DM_LED_CTL_OFF;
    dmLedColor_e color = DM_LED_COLOR_INVALID;
  
    if (keyIndex<0 || keyIndex>=dsskeySoftDsskeyGetNums())
    {
        vSotWarn(imLedDsskeyLogName, "param invalid!\n");
        return ERROR;
    }

    vSotDebug(imLedDsskeyLogName, "status=[%s],keyIndex=[%d]\n", imLedDsskeyCallStateToString(status), keyIndex);

    ledType = IM_LED_DSSKEY1 + keyIndex;

    switch (status)
    {
        case DSS_CALL_STATE_IDLE:
        case DSS_CALL_REG_UNREGISTER:
        {
            dmCmd = DM_LED_CTL_OFF;
            color = DM_LED_COLOR_GREEN;
            break;
        }
        case DSS_CALL_STATE_DIALING:
        case DSS_CALL_STATE_TALKING:
        {
            dmCmd = DM_LED_CTL_ON;
            color = DM_LED_COLOR_GREEN;
            break;
        }
        case DSS_CALL_STATE_ONGOING:
        case DSS_CALL_STATE_RING:
        {
            dmCmd = DM_LED_CTL_BLINK_FAST;
            color = DM_LED_COLOR_GREEN;
            break;
        }
        case DSS_CALL_STATE_HOLD:
        {
            dmCmd = DM_LED_CTL_BLINK_SLOW;
            color = DM_LED_COLOR_GREEN;
            break;
        }
        default:
        {
            dmCmd = DM_LED_CTL_OFF;
            color = DM_LED_COLOR_GREEN;
            vSotDebug(imLedDsskeyLogName, "status=[%d] not process\n", status);
            break;
        }
    }

    return imLedDsskeyCtrl(ledType, dmCmd, color);
}

STATIC status_t imLedDsskeyCallStateChangedCb(int32_t keyIndex, dsskeyCallStatus_e status)
{
    imCoreMsg_t msg;

    if (keyIndex<0 || keyIndex>=dsskeySoftDsskeyGetNums())
    {
        vSotWarn(imLedDsskeyLogName, "param invalid!\n");
        return ERROR;
    }
    
    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMLED_EVENT_DSSKEY;
    msg.u.ledKeyEvent.type = IMCORE_LED_CALL_CHANGED;
    msg.u.ledKeyEvent.keyIndex = keyIndex;
    msg.u.ledKeyEvent.status = status;

    return imCoreMsgSend(&msg);
}

STATIC status_t imLedLockCtrlTimeOutCb()
{
    imCoreMsg_t msg;
    
    gLedLockTimerId = 0;
    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCMD_EVENT_TIMEOUT;
    msg.u.timerEvent.type = IMCORE_TIMER_LED;
    
    return imCoreMsgSend(&msg);
}

status_t imLedLockCtrlTimeOutProcess()
{
    return imLedDsskeyCtrl(IM_LED_DSSKEY2, DM_LED_CTL_OFF, DM_LED_COLOR_RED);
}

status_t imLedKeyStateChangedProcess(int32_t keyIndex, imLedDsskeyAppChangedEvent_t *appChanged)
{
    imLedType_e ledType = IM_LED_NONE;
    dmLedCtl_e dmCmd = DM_LED_CTL_OFF;
    dmLedColor_e color = DM_LED_COLOR_INVALID;

    if (keyIndex<0 || keyIndex>=dsskeySoftDsskeyGetNums() || NULL==appChanged)
    {
        vSotWarn(imLedDsskeyLogName, "param invalid!\n");
        return ERROR;
    }

    ledType = IM_LED_DSSKEY1 + keyIndex;

    vSotInfo(imLedDsskeyLogName, "type=[%d], keyIndex=[%d]\n", appChanged->type, keyIndex);

    switch (appChanged->type)
    {
        case DSS_APP_ACTIONURL:
        {         
            int32_t timeout = 0;

            timeout = IM_LED_BLINK_FAST_TIMES*(IM_LED_BLINK_FAST_ON_DURATION+IM_LED_BLINK_FAST_OFF_DURATION);

            /* 收到action url事件，闪三次 */
            if (gLedLockTimerId <= 0)
            {
                gLedLockTimerId = uTimerAdd((void*)imLedLockCtrlTimeOutCb, NULL, timeout);
                dmCmd = DM_LED_CTL_BLINK_FAST;
                color = DM_LED_COLOR_RED;
            }
            else
            {
                uTimerRefresh(gLedLockTimerId, timeout);
            }
            break;
        }
        case DSS_APP_MCASTLISTEN:
        {
            if (DSS_KEY_MCAST_LISTEN_RTP == appChanged->mcastListenState)
            {
                dmCmd = DM_LED_CTL_ON;
                color = DM_LED_COLOR_GREEN;
            }
            else
            {
                dmCmd = DM_LED_CTL_OFF;
                color = DM_LED_COLOR_GREEN;
            }
            
            break;
        }
        default:
        {
            dmCmd = DM_LED_CTL_OFF;
            color = DM_LED_COLOR_GREEN;
            vSotDebug(imLedDsskeyLogName, "type=[%d] not process\n", appChanged->type);
            break;
        }
    }

    return imLedDsskeyCtrl(ledType, dmCmd, color);
}

STATIC status_t imLedDsskeyStateChangedCb(int32_t keyIndex, dssAppChangedEvent_t *appChanged)
{
    imCoreMsg_t msg;

    if (keyIndex<0 || keyIndex>=dsskeySoftDsskeyGetNums() || NULL==appChanged)
    {
        vSotWarn(imLedDsskeyLogName, "param invalid!\n");
        return ERROR;
    }
    
    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMLED_EVENT_DSSKEY;
    msg.u.ledKeyEvent.keyIndex = keyIndex;
    msg.u.ledKeyEvent.type = IMCORE_LED_KEY_STATE_CHANGED;
    msg.u.ledKeyEvent.dssAppChangedEvent.type = appChanged->type;

    if (DSS_APP_MCASTLISTEN == appChanged->type)
    {
        msg.u.ledKeyEvent.dssAppChangedEvent.mcastListenState = appChanged->u.mcastListenState;
    }
    
    return imCoreMsgSend(&msg);

}

status_t imLedDsskeyUiCallBackRegister()
{    
    dsskeyUiCbRegistry_t imDsskeyUiCbRegistry;

    memset(&imDsskeyUiCbRegistry, 0, sizeof(dsskeyUiCbRegistry_t));
    uStrSafeCopy(imDsskeyUiCbRegistry.moduleName, sizeof(imDsskeyUiCbRegistry.moduleName), IM_LED_REGISTER_DSSKEY_NAME);

    imDsskeyUiCbRegistry.onCallStateChanged = imLedDsskeyCallStateChangedCb;
    imDsskeyUiCbRegistry.onKeyStateChanged = imLedDsskeyStateChangedCb;
    imDsskeyUiCbRegistry.onKeyEditProcess = NULL;
    imDsskeyUiCbRegistry.onUrlProcess = NULL;
    imDsskeyUiCbRegistry.onApplicationProcess = NULL;
    imDsskeyUiCbRegistry.onLdapProcess = NULL;
    imDsskeyUiCbRegistry.onLineRegInfo = NULL;
    imDsskeyUiCbRegistry.onScaChangedInfo = NULL;
    imDsskeyUiCbRegistry.onXmlPbProcess = NULL;
    imDsskeyUiCbRegistry.onBwPbProcess = NULL;
    imDsskeyUiCbRegistry.onXmlBrowserProcess = NULL;
    imDsskeyUiCbRegistry.onLineRegChanged = NULL;

    return dsskeyUiCallBackRegister(&imDsskeyUiCbRegistry);
}

status_t imLedDsskeyUiCallBackUnRegister()
{
    return dsskeyUiCallBackUnRegister(IM_LED_REGISTER_DSSKEY_NAME);
}

