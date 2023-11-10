/**
 * @file backlightApi.h
 * @brief backlight模块对外提供的接口
 * @author chaoqian.liu 2021-8-05
 */
#ifndef _BACKLIGHT_API_H_
#define _BACKLIGHT_API_H_

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    BACKLIGHT_TIME_INTERVAL=0,
    BACKLIGHT_NORMAL_LUMIN,
    BACKLIGHT_ENERGY_SAVING_LUMIN
}backlightInfoType;

typedef int32_t (*backlightPwmSetCb)(int32_t);
typedef int32_t (*screenSaverSetCb)(int32_t);
typedef int32_t (*infraredLightModeSetCb)(int32_t);
typedef int32_t (*whiteLightModeSetCb)(int32_t);

/**
 * @brief 注册一个处理pwm的回调函数
 * @param backlightPwmSetCbFun 处理pwm的回调函数
 * @return 无
 */
int32_t backlightPwmSetCbRegister(backlightPwmSetCb backlightPwmSetCbFun);

/**
 * @brief 注册一个处理infraredLightMode的回调函数
 * @param infraredLightModeSetCbFun 处理infraredLightMode的回调函数
 * @return 无
 */
int32_t infraredLightModeSetCbRegister(infraredLightModeSetCb infraredLightModeSetCbFun);

/**
 * @brief 注册一个处理whiteLightMode的回调函数
 * @param whiteLightModeSetCbFun 处理whiteLightMode的回调函数
 * @return 无
 */
int32_t whiteLightModeSetCbRegister(whiteLightModeSetCb whiteLightModeSetCbFun);

/**
 * @brief 刷新backlight的timer
 * @return 无
 */
void backlightTimerRefresh(void);

int32_t screeSaverSetCbRegister(screenSaverSetCb screenSaverSetCbFun);

void screenSaverTimerRefresh();

int32_t screenSaverWakeUp();

void screenSaverCfgUpdateCb(void);

void backlightModuleInit();

int32_t backlightPwmSetCbUnRegister(backlightPwmSetCb backlightPwmSetCbFun);

#ifdef __cplusplus
}
#endif

#endif

