/**
 * @file puiApi.h
 * @brief 平台UI，包括power led 等的处理
 * @author Candy 2016-05-30
 */
#ifndef _PUI_API_H_
#define _PUI_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define  PUI_POWERLED_REPORT_NAME    "PUI_POWERLED_REPORT_NAME"
#define  PUI_KEYLED_REPORT_NAME      "PUI_KEYLED_REPORT_NAME"

/**
 * @brief 硬按键灯的类型
 */
typedef enum
{
    PUI_KEYLED_HANDFREE,  /*手柄灯*/
    PUI_KEYLED_HEADSET,   /*耳机灯*/
    PUI_KEYLED_MUTE,      /*mute灯*/
    PUI_KEYLED_MWI,       /*mwi灯*/
    
}puiKeyLedType_e;

typedef struct
{
    bool_t state;  /*状态有无*/
    
}puiKeyLedState_t;

/**
 * @brief 上报给UI的硬按键灯的状态
 */
typedef struct
{
    puiKeyLedType_e type;

    union
    {
        puiKeyLedState_t keyState;
    }u;
    
}puiKeyLedStateChanged_t;

/**
 * @brief 根据话机状态获取电源灯配置值
 * @param void
 * @return 返回电源灯的状态
 */
int32_t puiPowerLedGetValue(int32_t *color);

/**
 * @brief 设置进入屏保时的状态
 * @param state 如果进入屏保 就设为TRUE
 * @return void
 */
void puiPowerLedPowerSavingStateSet(bool_t state);

/**
 * @brief 设置DND状态
 * @param state 如果开启DND就设为TRUE
 * @return void
 */
void puiPowerLedDndStateSet(bool_t state);

/**
 * @brief 平台UI模块的初始化，入口
 * @param void
 * @return 无
 */
void puiModuleInit();

/**
 * @brief 平台UI模块的取消初始化函数
 * @param void
 * @return 无
 */
void puiModuleUnInit();

/**
 * @brief 版本升级开始时的处理
 * @param void
 * @return 无
 */
void puiPowerLedFirmwareUpgradeBegin();

/**
 * @brief 版本升级结束时的处理
 * @param void
 * @return 无
 */
void puiPowerLedFirmwareUpgradeFinish();

#ifdef __cplusplus
}
#endif

#endif

