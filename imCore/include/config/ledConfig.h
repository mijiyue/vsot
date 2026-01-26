/**
 * @file ledConfig.h
 * @brief led灯配置相关的接口
 * @author  Candy 2018-12-18
 */
#ifndef _IM_LED_CONFIG_H_
#define _IM_LED_CONFIG_H_

#include "coreBaseTypes.h"
#include "dmApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

dmLedCtl_e imLedConfigGetDefaultAction(int32_t index);
dmLedColor_e imLedConfigGetDefaultColor(int32_t index);
dmLedCtl_e imLedConfigGetIdleAction(int32_t index);
dmLedColor_e imLedConfigGetIdleColor(int32_t index);
dmLedCtl_e imLedConfigGetMessageAction(int32_t index);
dmLedColor_e imLedConfigGetMessageColor(int32_t index);
dmLedCtl_e imLedConfigGetInUsingAction(int32_t index);
dmLedColor_e imLedConfigGetInUsingColor(int32_t index);
dmLedCtl_e imLedConfigGetRingAction(int32_t index);
dmLedColor_e imLedConfigGetRingColor(int32_t index);
dmLedCtl_e imLedConfigGetHoldAction(int32_t index);
dmLedColor_e imLedConfigGetHoldColor(int32_t index);
dmLedCtl_e imLedConfigGetMuteAction(int32_t index);
dmLedColor_e imLedConfigGetMuteColor(int32_t index);
dmLedCtl_e imLedConfigGetMissedCallAction(int32_t index);
dmLedColor_e imLedConfigGetMissedCallColor(int32_t index);
dmLedCtl_e imLedConfigGetNetAction(int32_t index);
dmLedColor_e imLedConfigGetNetColor(int32_t index);
dmLedCtl_e imLedConfigGetRegAction(int32_t index);
dmLedColor_e imLedConfigGetRegColor(int32_t index);
dmLedCtl_e imLedConfigGetDndAction(int32_t index);
dmLedColor_e imLedConfigGetDndColor(int32_t index);
int32_t imLedConfigGetSavePower();
int32_t imLedConfigGetResetAction(int32_t index);
int32_t imLedConfigGetResetColor(int32_t index);
dmLedCtl_e imLedConfigGetBootAction(int32_t index);
dmLedColor_e imLedConfigGetBootColor(int32_t index);
dmLedCtl_e imLedConfigGetCleanModeAction(int32_t index);
dmLedColor_e imLedConfigGetCleanModeColor(int32_t index);
dmLedCtl_e imLedConfigGetPresenceAction(int32_t index);
dmLedColor_e imLedConfigGetPresenceColor(int32_t index);
int32_t imLedConfigGetEnableCardLed();
int32_t imLedConfigGetBacklightSenseDist();
dmLedCtl_e imLedConfigGetOutputAction(int32_t index);
dmLedColor_e imLedConfigGetOutputColor(int32_t index);
dmLedCtl_e imLedConfigGetTryingAction(int32_t index);
dmLedColor_e imLedConfigGetTryingColor(int32_t index);


/**
 * @brief imLed配置初始化
 * @param nums LED灯的个数
 * @return OK/ERROR
 */
status_t imLedConfigModuleInit(int32_t nums);

/**
 * @brief imLed配置取消初始化
 * @param 无
 * @return OK/ERROR
 */
status_t imLedConfigModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif

