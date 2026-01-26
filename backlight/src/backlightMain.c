/**
 * @file backlightMain.c
 * @brief 负责处理屏幕亮灭
 * @author chaoqian.liu 2021-8-05
 */
#include <string.h>
#include <stdio.h>
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "uTimer.h"
#include "backlightApi.h"
#include "coreBaseTypes.h"
#include "imApi.h"
#include "imCoreMain.h"
#include "vSotConfigItem.h"
#include "uEvent.h"
#include "securityApi.h"
#include "vSotBaseDefs.h"
#include "ulist.h"
#include "configApi.h"

#define BLLogName                   "vsot.backlight.backlightApi"


STATIC int32_t gSetBacklightStatusTimerId = 0;
STATIC int32_t gSetScreenSaverTimerId = 0;
STATIC int32_t gPreviousLumina = 0;
STATIC int32_t gIsScreenSaverMode = 0;
STATIC int32_t gScreenSaverTimerInterval = -1;
STATIC int32_t gVMDTrigger = 0;

screenSaverSetCb gScreenSaverSetCbFun = NULL;

ulist_t *gBacklightList = NULL;

STATIC int32_t backlightCtrl(int32_t level)
{
    int32_t ret = 0;
    backlightPwmSetCb Funbacklightcb = NULL;
    int32_t num = 0;
    int32_t pos = 0;
    int32_t pre;

    pre = gPreviousLumina;
    gPreviousLumina = level;

    if (pre != level)
    {
        while (!uListEol(gBacklightList, pos))
        {
            Funbacklightcb = (backlightPwmSetCb)uListGet(gBacklightList, pos);
            if (Funbacklightcb != NULL)
            {
                ret = (Funbacklightcb)(level);
            }

            pos++;
        }
    }
    else
    {
        ret = -1;
        //vSotError(BLLogName, "It must get backlight pwm setting callback function firstly!\n");
    }

    return ret;
}

STATIC int32_t backlightTimeoutProcess(int32_t level)
{
    int32_t ret = backlightCtrl(level);

    gSetBacklightStatusTimerId = 0;
    return ret;
}

STATIC int32_t backlightConfigInfoGet(backlightInfoType type)
{
    int32_t value = 0;
    switch (type)
    {
        case BACKLIGHT_TIME_INTERVAL:
            if(imAppGetCurrentState() == IMCORE_APP_STATE_IDLE && 0 == imCallCallInfoGetActiveCallNum())
            {
                value = configItemValueGetInteger(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_BACKLIGHTOFFTIME);
            }
            else
            {
                value = 0;
            }
            break;
        case BACKLIGHT_NORMAL_LUMIN:
            value = configItemValueGetInteger(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_LCD_LUMINANCE_LEVEL);
            break;
        case BACKLIGHT_ENERGY_SAVING_LUMIN:
            value = configItemValueGetInteger(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_ENABLE_ENERGY_SAVING);
            break;
        default:
            break;
    }
    return value;

} 

void backlightTimerRefresh()
{
    int32_t timeInterval = backlightConfigInfoGet(BACKLIGHT_TIME_INTERVAL);
    
    if (timeInterval >0)
    {
        if (gSetBacklightStatusTimerId > 0)
        {
           uTimerRefreshSec(gSetBacklightStatusTimerId, timeInterval);
        }
        else
        {
            gSetBacklightStatusTimerId = uTimerAddSec((void*)backlightTimeoutProcess, (void *)backlightConfigInfoGet(BACKLIGHT_ENERGY_SAVING_LUMIN), timeInterval);
        }
    }
    else
    {
        if (gSetBacklightStatusTimerId > 0)
        {
            uTimerDel(gSetBacklightStatusTimerId);
            gSetBacklightStatusTimerId = 0;
        }
    }

    backlightCtrl(backlightConfigInfoGet(BACKLIGHT_NORMAL_LUMIN));
}

int32_t backlightPwmSetCbUnRegister(backlightPwmSetCb backlightPwmSetCbFun)
{
    int32_t pos;

    if(NULL != backlightPwmSetCbFun)
    {
        pos = uListPosGetByElement(gBacklightList, (addr_t)backlightPwmSetCbFun);
        if(pos < 0)
        {
            vSotInfo(BLLogName,"pos is not exist\n");
            return ERROR;
        }

        uListRemove(gBacklightList, pos);
        return OK;
    }

    return ERROR;
}

int32_t backlightPwmSetCbRegister(backlightPwmSetCb backlightPwmSetCbFun)
{
    int32_t ret = ERROR;

    if (NULL != backlightPwmSetCbFun)
    {
        if (NULL == gBacklightList)
        {
            gBacklightList = uListInit(0);
        }
        
        uListAppend(gBacklightList, (addr_t)backlightPwmSetCbFun);
        ret = OK;
    }

    return ret;
}

STATIC int32_t screenSaverConfigInfoGet()
{
    int32_t value = configItemValueGetInteger(CONFIG_UI_MODULE, "", CONFIG_UI_TIMEOUT_TO_SCREENSAVER);
    if(gScreenSaverTimerInterval == -1)
        gScreenSaverTimerInterval = value;
    return value;
}


int32_t screeSaverSetCbRegister(screenSaverSetCb screenSaverSetCbFun)
{
    int32_t ret = ERROR;
    if (NULL != screenSaverSetCbFun)
    {
        gScreenSaverSetCbFun= screenSaverSetCbFun;
        ret = OK;
    }
    return ret;
}

STATIC int32_t screenSaverSet(int on)
{
    
    if(gScreenSaverSetCbFun != NULL && gIsScreenSaverMode != on)
    {
        if(imAppGetCurrentState() == IMCORE_APP_STATE_IDLE && 0 == imCallCallInfoGetActiveCallNum())
        {
            if(gScreenSaverSetCbFun(on)<0)
            {
                vSotError(BLLogName," error when set screen save mode\n");
                return ERROR;
            }
            else
            {
                vSotInfo(BLLogName," %s screen save mode\n", on?"enter":"exit");
                gIsScreenSaverMode = on;
                return OK;
            }
        }
        else
        {
            vSotInfo(BLLogName, "app state is %d and call number is %d\n", imAppGetCurrentState(), imCallCallInfoGetActiveCallNum());
        }
    }
    
    return OK;
}

STATIC int32_t screenSaverTimeOutCB(void * param)
{
    gSetScreenSaverTimerId = 0;
    return screenSaverSet(1);
}

int32_t screenSaverWakeUp()
{
    imCoreMsg_t msg;

    //vSotInfo(BLLogName, "%s : wake up lcd and refresh timers.\n", __FUNCTION__);
    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMLCD_EVENT_WAKEUP;

    imCoreMsgSend(&msg);
    return OK;
}

void screenSaverCfgUpdateCb()
{
    int32_t timerInterval = screenSaverConfigInfoGet();
    if(gScreenSaverTimerInterval != timerInterval)
    {
       gScreenSaverTimerInterval = timerInterval;
       if(imAppGetCurrentState() == IMCORE_APP_STATE_IDLE && 0 == imCallCallInfoGetActiveCallNum())
       {
           if(timerInterval > 0)
           {
                vSotInfo(BLLogName,"Set screen save timer to %d\n",timerInterval);
                if (gSetScreenSaverTimerId > 0)
                {
                    uTimerRefreshSec(gSetScreenSaverTimerId, timerInterval);
                }
                else
                {
                    gSetScreenSaverTimerId = uTimerAddSec((void*)screenSaverTimeOutCB, NULL, timerInterval);
                }
           }
           else
           {
                vSotInfo(BLLogName, "timerInterval is 0,  turn on screen now\n");
                if(gIsScreenSaverMode == 1)
                {
                    screenSaverSet(0);
                }
           }
       }
    }
}

void screenSaverTimerRefresh()
{
    int32_t timerInterval = screenSaverConfigInfoGet();
    //vSotInfo(BLLogName,"current app state id is %d\n", imAppGetCurrentState());
    if(imAppGetCurrentState() == IMCORE_APP_STATE_IDLE && 0 == imCallCallInfoGetActiveCallNum())
    {      
        if(timerInterval > 0)
        {
            //vSotInfo(BLLogName, "Set screen save timer to %d\n", timerInterval);
            //vSotInfo(BLLogName, "screen saver timer id is %d\n", gSetScreenSaverTimerId);
            
            if (gSetScreenSaverTimerId > 0)
            {
                uTimerRefreshSec(gSetScreenSaverTimerId, timerInterval);
            }
            else
            {
                gSetScreenSaverTimerId = uTimerAddSec((void*)screenSaverTimeOutCB, NULL, timerInterval);
            }
        }
        else
        {
            if (gSetScreenSaverTimerId > 0)
            {
                vSotInfo(BLLogName,"delet screen saver timer\n");
                uTimerDel(gSetScreenSaverTimerId);
                gSetScreenSaverTimerId = 0;
            }
        }
    }
    else
    {
        vSotInfo(BLLogName,"screen save timer should be cleared when state is %d and have %d call(s)\n", imAppGetCurrentState(), imCallCallInfoGetActiveCallNum());
        if (gSetScreenSaverTimerId > 0)
        {
            uTimerDel(gSetScreenSaverTimerId);
            gSetScreenSaverTimerId = 0;
        }
    }

    //vSotInfo(BLLogName, "current screen saver state is %d.\n", gIsScreenSaverMode);

    if(gIsScreenSaverMode == 1)
    {
        screenSaverSet(0);
    }

}


int32_t VMDEventProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    int32_t distance = 0;
    int32_t senseDist = configItemValueGetInteger(CONFIG_VSOT_MODULE_FEATURE, "", CONFIG_VSOT_LED_BACKLIGHT_SENSE_DIS);
    if(NULL == eventParam)
    {
        vSotInfo(BLLogName,"VMD eventParam is NULL \n");
        return ERROR;
    }

    distance = *(int32_t *)eventParam;

    if (distance > 0 && senseDist > 0 && distance <= senseDist)     // 判断是否在有效人感范围内
    {
        backlightTimerRefresh();
    }
    else
    {
        //do nothing
    }

    return OK;
}



void backlightModuleInit()
{
    if (NULL == gBacklightList)
    {
        gBacklightList = uListInit(0);
    }

    uEventCare("MOTION_DETECTION_EVENT", (EVENTPROCESS)VMDEventProcess, NULL);
}


