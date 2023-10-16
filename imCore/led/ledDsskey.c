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
#include "uTimer.h"
#include "imLedApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IM_LED_BLINK_TIMES 3
#define IM_LED_REGISTER_DSSKEY_NAME "vsot"
#define IM_LED_DSSKEY_MAX 3
#define IM_LED_BLINK_CYCLE_DURATION 1000

typedef enum
{
    IM_DSSKEY_STATUS_DEFAULT,
    IM_DSSKEY_STATUS_INUSING,
    IM_DSSKEY_STATUS_ONGOING,
    IM_DSSKEY_STATUS_RINGING,
    IM_DSSKEY_STATUS_HOLD,
    IM_DSSKEY_STATUS_ACTIONURL,
    IM_DSSKEY_STATUS_MCASTLISTENRTP, 

}imLedDsskeyEventStatus_e;

typedef enum
{
    IM_LED_CTL_INVALID = -1,
    IM_LED_CTL_OFF = 0,
    IM_LED_CTL_ON,
    IM_LED_CTL_BLINK_SLOW,
    IM_LED_CTL_BLINK_FAST,
    IM_LED_CTL_BLINK_THREE_TIMES, 
    
}imLedDsskeyCtl_e;

typedef struct
{
    dmLedColor_e color;
    imLedDsskeyCtl_e action; 
    int32_t changeTimes;
    
}imLedDsskeyCtrl_t;

STATIC int32_t gImLedDsskeyNums = 0;
STATIC uint32_t gLedDsskeyTimerId = 0;

STATIC imLedDsskeyEventStatus_e gLedDsskeyEventStatus[IM_LED_DSSKEY_MAX];
STATIC imLedDsskeyCtrl_t gLedDsskeyCtrl[IM_LED_DSSKEY_MAX];

STATIC uMapValue_t imLedDsskeyMapHardLed[] = 
{
    {IM_LED_NONE,    DM_LED_NONE},
    {IM_LED_DSSKEY1, DM_LED_DSSKEY1},
    {IM_LED_DSSKEY2, DM_LED_LOCK},
    {IM_LED_DSSKEY3, DM_LED_DSSKEY3},
    {ERROR,          DM_LED_NONE},
};

STATIC uMapValue_t imLedDsskeyActionMap[] = 
{
    {IM_LED_CTL_OFF,        DM_LED_CTL_OFF},
    {IM_LED_CTL_ON,         DM_LED_CTL_ON},
    {IM_LED_CTL_BLINK_SLOW, DM_LED_CTL_BLINK_SLOW},
    {IM_LED_CTL_BLINK_FAST, DM_LED_CTL_BLINK_FAST},
    {ERROR,                 DM_LED_CTL_INVALID},
};

STATIC imLedDsskeyCtl_e ledBlinkStatus[IM_LED_DSSKEY_MAX] = {IM_LED_CTL_OFF};

STATIC char *imLedDsskeyLogName = "vsot.imCore.ledDsskey";

extern status_t imLedDsskeyUiCallBackRegister();
extern status_t imLedDsskeyUiCallBackUnRegister();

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

/**
 * @brief 初始化dsskey led的状态
 * @param void
 * @return OK/ERROR
 */
status_t imLedDsskeyStateInit()
{
    int32_t index = 0 ;

    for (index=0; index<gImLedDsskeyNums; index++)
    {
        gLedDsskeyEventStatus[index] = IM_DSSKEY_STATUS_DEFAULT;
    }
      
    return OK;
}

STATIC status_t imLedDsskeyCtrl(imLedType_e index, imLedDsskeyCtl_e action, dmLedColor_e color)
{
    int32_t on = 0;
    int32_t off = 0;
    dmLedCtl_e dmCmd = DM_LED_CTL_OFF;
    dmLedType_e dmType = DM_LED_NONE;  
    status_t ret = ERROR;
    
    if (IM_LED_CTL_BLINK_FAST == action)
    {
        dmCmd = DM_LED_CTL_BLINK_CUSTOMIZED;
        on = IM_LED_BLINK_FAST_ON_DURATION;
        off = IM_LED_BLINK_FAST_OFF_DURATION;
    }
    else if (IM_LED_CTL_BLINK_SLOW == action)
    {
        dmCmd = DM_LED_CTL_BLINK_CUSTOMIZED;
        on = IM_LED_BLINK_SLOW_ON_DURATION;
        off = IM_LED_BLINK_SLOW_OFF_DURATION;
    }   
    else
    {
        dmCmd = uMapValueById(imLedDsskeyActionMap, action);
    }

    dmType = uMapValueById(imLedDsskeyMapHardLed, index);

    if (DM_LED_NONE != dmType)
    {   
        ret = dmLedCtl(dmType, dmCmd, color, on, off);
    }
    else
    {
        ret = ERROR;
    }

    if (ERROR==ret && IM_LED_DSSKEY1==index)
    {
        ret = imLedStateUpdateNotify(IM_LED_INDEX1, dmCmd, color);
    }

    return ret;
}

status_t imLedKeyCallChangedProcess(int32_t keyIndex, dsskeyCallStatus_e status)
{
    imLedDsskeyEventStatus_e eventStatus = IM_DSSKEY_STATUS_DEFAULT;
    imLedType_e ledType = IM_LED_NONE;
  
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
            eventStatus = IM_DSSKEY_STATUS_DEFAULT;
            break;
        }
        case DSS_CALL_STATE_DIALING:
        case DSS_CALL_STATE_TALKING:
        {
            eventStatus = IM_DSSKEY_STATUS_INUSING;
            break;
        }
        case DSS_CALL_STATE_ONGOING:
        {
            eventStatus = IM_DSSKEY_STATUS_ONGOING;
            break;
        }
        case DSS_CALL_STATE_RING:
        {
            eventStatus = IM_DSSKEY_STATUS_RINGING;
            break;
        }
        case DSS_CALL_STATE_HOLD:
        {
            eventStatus = IM_DSSKEY_STATUS_HOLD; 
            break;
        }
        default:
        {
            eventStatus = IM_DSSKEY_STATUS_DEFAULT;
            vSotDebug(imLedDsskeyLogName, "status=[%d] not process\n", eventStatus);
            break;
        }
    }
    
    gLedDsskeyEventStatus[keyIndex] = eventStatus;
    
    return imLedDsskeyStateUpdate(ledType);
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

STATIC status_t imLedDsskeyBlinkCtrlTimeOutCb()
{
    imCoreMsg_t msg;
    
    if (gLedDsskeyTimerId > 0)
    {
        uTimerDel(gLedDsskeyTimerId);
        gLedDsskeyTimerId = 0;
    }
        
    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCMD_EVENT_TIMEOUT;
    msg.u.timerEvent.type = IMCORE_TIMER_LED;
    
    return imCoreMsgSend(&msg);
}
    
STATIC status_t imLedDsskeyBlinkCtrl()
{
    int32_t index = 0;
    bool_t blinkFlag = FALSE;

    for (index=0; index<gImLedDsskeyNums; index++)
    {            
        if (IM_LED_CTL_BLINK_THREE_TIMES == gLedDsskeyCtrl[index].action)
        {
            /* 闪烁三次的处理 */
            if (gLedDsskeyCtrl[index].changeTimes>1)
            {
                ledBlinkStatus[index] = (IM_LED_CTL_OFF==ledBlinkStatus[index] ? IM_LED_CTL_ON : IM_LED_CTL_OFF);
                
                imLedDsskeyCtrl(index+IM_LED_DSSKEY1, ledBlinkStatus[index], gLedDsskeyCtrl[index].color);
                
                gLedDsskeyCtrl[index].changeTimes--;
                blinkFlag = TRUE;
            }
            else
            {
                ledBlinkStatus[index] = IM_LED_CTL_OFF;
                memset(&gLedDsskeyCtrl[index], 0, sizeof(gLedDsskeyCtrl[index]));

                gLedDsskeyEventStatus[index] = IM_DSSKEY_STATUS_DEFAULT;
                imLedDsskeyCtrl(index+IM_LED_DSSKEY1, IM_LED_CTL_OFF, DM_LED_COLOR_GREEN);               
            }
        } 
        vSotDebug(imLedDsskeyLogName, "led=[%d], action=[%d]", index, gLedDsskeyCtrl[index].action);
    }    

    if (gLedDsskeyTimerId > 0)
    {
        uTimerDel(gLedDsskeyTimerId);
        gLedDsskeyTimerId = 0;
    }
 
    if (TRUE == blinkFlag)
    {
        gLedDsskeyTimerId = uTimerAdd(imLedDsskeyBlinkCtrlTimeOutCb, NULL, IM_LED_BLINK_CYCLE_DURATION);
    }
    else
    {
        imLedStateUpdateNotify(IM_LED_INDEX1, DM_LED_CTL_INVALID, DM_LED_CTL_INVALID);
    }

    return OK;
}

status_t imLedDsskeyBlinkCtrlTimeOutProcess()
{
    status_t ret = ERROR;
    
    vSotWarn(imLedDsskeyLogName, "!\n");

    imLedDsskeyBlinkCtrl();

    return OK;
}

status_t imLedKeyStateChangedProcess(int32_t keyIndex, imLedDsskeyAppChangedEvent_t *appChanged)
{
    imLedDsskeyEventStatus_e status = IM_DSSKEY_STATUS_DEFAULT;
    imLedType_e ledType = IM_LED_NONE;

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
            status = IM_DSSKEY_STATUS_ACTIONURL;
            break;
        }
        case DSS_APP_MCASTLISTEN:
        {
            status = IM_DSSKEY_STATUS_MCASTLISTENRTP;            
            break;
        }
        default:
        {
            status = IM_DSSKEY_STATUS_DEFAULT;
            vSotDebug(imLedDsskeyLogName, "type=[%d] not process\n", appChanged->type);
            break;
        }
    }

    gLedDsskeyEventStatus[keyIndex] = status;
        
    return imLedDsskeyStateUpdate(ledType);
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

/**
 * @brief imLedDsskey的初始化API
 * @param void
 * @param OK/ERROR
 */
status_t imLedDsskeyInit()
{    
    int32_t nums = 0;
    
    nums = dsskeySoftDsskeyGetNums();

    if (0 >= nums)
    {
        vSotInfo(imLedDsskeyLogName, "dsskey led number=[%d] get error!\n", nums);
        return OK;
    }
    else if (IM_LED_MAX < nums)
    {
        vSotInfo(imLedDsskeyLogName, "dsskey led number too much!\n");
        nums = IM_LED_MAX;
    }
    else
    {
        /* do nothing */
    }
    
    gImLedDsskeyNums = nums;
    
    imLedDsskeyStateInit();
    imLedDsskeyStateUpdate(0);
    imLedDsskeyUiCallBackRegister();

    return OK;
}

/**
 * @brief imLedDsskey的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imLedDsskeyUnInit()
{
    if (gLedDsskeyTimerId > 0)
    {
        uTimerDel(gLedDsskeyTimerId);
        gLedDsskeyTimerId = 0;
    }

    return OK;
}

STATIC status_t imLedDsskeyGetActionByState(int32_t index, imLedDsskeyCtrl_t *ledDsskeyCtrl)
{
    imLedDsskeyEventStatus_e status = IM_DSSKEY_STATUS_DEFAULT;
        
    if (index<0 || index>=gImLedDsskeyNums || NULL==ledDsskeyCtrl)
    {
        vSotWarn(imLedDsskeyLogName, "params invalid\n");
        return ERROR;    
    }

    memset(ledDsskeyCtrl, 0, sizeof(imLedDsskeyCtrl_t));
    status = gLedDsskeyEventStatus[index];
    /* 通话状态改变 */
    switch (status)
    {
        case IM_DSSKEY_STATUS_INUSING:
        {
            ledDsskeyCtrl->action = IM_LED_CTL_ON;
            ledDsskeyCtrl->color = DM_LED_COLOR_GREEN;
            break;
        }
        case IM_DSSKEY_STATUS_ONGOING:
        case IM_DSSKEY_STATUS_RINGING:
        {
            ledDsskeyCtrl->action = IM_LED_CTL_BLINK_FAST;
            ledDsskeyCtrl->color = DM_LED_COLOR_GREEN;
            break;
        }
        case IM_DSSKEY_STATUS_HOLD:
        {
            ledDsskeyCtrl->action = IM_LED_CTL_BLINK_SLOW;
            ledDsskeyCtrl->color = DM_LED_COLOR_GREEN;
            break;
        }
        case IM_DSSKEY_STATUS_ACTIONURL:
        {
            ledDsskeyCtrl->action = IM_LED_CTL_BLINK_THREE_TIMES;
            ledDsskeyCtrl->color = DM_LED_COLOR_RED;
            ledDsskeyCtrl->changeTimes = 2*IM_LED_BLINK_TIMES;
            break;
        }
        case IM_DSSKEY_STATUS_MCASTLISTENRTP:
        {
            ledDsskeyCtrl->action = IM_LED_CTL_ON;
            ledDsskeyCtrl->color = DM_LED_COLOR_GREEN;
            break;
        }
        default:
        {
            ledDsskeyCtrl->action = IM_LED_CTL_OFF;
            ledDsskeyCtrl->color = DM_LED_COLOR_GREEN;
            break;
        }
        
    }
    
    vSotDebug(imLedDsskeyLogName, "action=[%d], color=[%d]\n", ledDsskeyCtrl->action, ledDsskeyCtrl->color);

    return OK;
}

/**
 * @brief 更新dsskey灯的状态
 * @param void
 * @retrun OK/ERROR
 */
status_t imLedDsskeyStateUpdate(imLedType_e type)
{
    int32_t index = 0;
    bool_t blinkFlag = FALSE;
    
    if (type>=IM_LED_DSSKEY1 && type<(IM_LED_DSSKEY1+gImLedDsskeyNums))
    {      
        index = type-IM_LED_DSSKEY1;
        memset(&gLedDsskeyCtrl[index], 0, sizeof(gLedDsskeyCtrl[index]));
        imLedDsskeyGetActionByState(index, &gLedDsskeyCtrl[index]);

        if (IM_LED_CTL_BLINK_THREE_TIMES == gLedDsskeyCtrl[index].action)
        {
            imLedDsskeyBlinkCtrl();
        }
        else
        {
            imLedDsskeyCtrl(type, gLedDsskeyCtrl[index].action, gLedDsskeyCtrl[index].color);

            if (IM_LED_DSSKEY1 == type)
            {
                imLedStateUpdateNotify(IM_LED_INDEX1, DM_LED_CTL_INVALID, DM_LED_CTL_INVALID);/* T23491 本机或对端挂断后灯灭，根据系统状态更新一下系统灯 */
            }
        }        
    }
    else
    {        
        /* 更新所有dsskey灯的状态 */
        for (index=0; index<gImLedDsskeyNums; index++)
        {        
            memset(&gLedDsskeyCtrl[index], 0, sizeof(gLedDsskeyCtrl[index]));
            imLedDsskeyGetActionByState(index, &gLedDsskeyCtrl[index]);

            if (IM_LED_CTL_BLINK_THREE_TIMES != gLedDsskeyCtrl[index].action)
            {
                imLedDsskeyCtrl(index+IM_LED_DSSKEY1, gLedDsskeyCtrl[index].action, gLedDsskeyCtrl[index].color);
            }   
            else
            {
                /* do nothing */
            }
            vSotDebug(imLedDsskeyLogName, "led=[%d], action=[%d]", index, gLedDsskeyCtrl[index].action);
        }    

        imLedDsskeyBlinkCtrl();
    }
    
    return OK;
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

