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

#define BLLogName                   "vsot.backlight.backlightApi"

STATIC int32_t gSetBacklightStatusTimerId = 0;
backlightPwmSetCb gBacklightPwmSetCbFun = NULL;

STATIC int32_t backlightCtrl(int32_t level)
{
    int32_t ret = 0;
    if (NULL != gBacklightPwmSetCbFun)
    {
        ret = gBacklightPwmSetCbFun(level);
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
            value = configItemValueGetInteger(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_BACKLIGHTOFFTIME);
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
    if (gSetBacklightStatusTimerId > 0)
    {
       uTimerRefreshSec(gSetBacklightStatusTimerId, timeInterval);
    }
    else
    {
        if (timeInterval > 0)
        {
            gSetBacklightStatusTimerId = uTimerAddSec((void*)backlightTimeoutProcess, backlightConfigInfoGet(BACKLIGHT_ENERGY_SAVING_LUMIN), timeInterval);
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

