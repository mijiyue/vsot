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

#define BLLogName                   "vsot.backlight.backlightApi"

STATIC int32_t gSetBacklightStatusTimerId = 0;
STATIC int32_t gSetScreenSaverTimerId = 0;
STATIC int32_t gPreviousLumina = 0;
STATIC int32_t gIsScreenSaverMode = 0;
STATIC int32_t gScreenSaverTimerInterval = -1;

backlightPwmSetCb gBacklightPwmSetCbFun = NULL;
screenSaverSetCb gScreenSaverSetCbFun = NULL;

STATIC int32_t backlightCtrl(int32_t level)
{
    int32_t ret = 0;
    if (NULL != gBacklightPwmSetCbFun)
    {
        if(level != gPreviousLumina)
        {
            gPreviousLumina = level;
            ret = gBacklightPwmSetCbFun(level);
        }
    }
    else
    {
        ret = -1;
        vSotError(BLLogName, "It must get backlight pwm setting callback function firstly!\n");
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
    if(timeInterval >0)
    {
        if (gSetBacklightStatusTimerId > 0)
        {
           uTimerRefreshSec(gSetBacklightStatusTimerId, timeInterval);
        }
        else
        {
            gSetBacklightStatusTimerId = uTimerAddSec((void*)backlightTimeoutProcess, backlightConfigInfoGet(BACKLIGHT_ENERGY_SAVING_LUMIN), timeInterval);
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

int32_t backlightPwmSetCbRegister(backlightPwmSetCb backlightPwmSetCbFun)
{
    int32_t ret = ERROR;
    if (NULL != backlightPwmSetCbFun)
    {
        gBacklightPwmSetCbFun = backlightPwmSetCbFun;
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

    vSotInfo(BLLogName, "%s : wake up lcd and refresh timers.\n", __FUNCTION__);
    printf("%s : wake up lcd and refresh timers.\n", __FUNCTION__);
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
                printf("timerInterval is 0,  turn on screen now\n");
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
    vSotInfo(BLLogName,"current state id is %d\n",imAppGetCurrentState());
    if(imAppGetCurrentState() == IMCORE_APP_STATE_IDLE && 0 == imCallCallInfoGetActiveCallNum())
    {      
        printf("Set screen save timer to %d\n",timerInterval);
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
        vSotInfo(BLLogName,"screen save timer should be cleared when state is %d and have a call\n", imAppGetCurrentState());
        printf("clear screen save timer clear\n");
        if (gSetScreenSaverTimerId > 0)
        {
            uTimerDel(gSetScreenSaverTimerId);
            gSetScreenSaverTimerId = 0;
        }
    }
    
    if(gIsScreenSaverMode == 1)
    {
        screenSaverSet(0);
    }
}

