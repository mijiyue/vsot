/**
 * @file inputConfig.h
 * @brief input 配置模块提供的API
 * @author Candy 2018-12-04
 */
#ifndef _INPUT_CONFIG_H_
#define _INPUT_CONFIG_H_

#include "coreBaseTypes.h"
#include "imDeviceApi.h"
#include "securityApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    imAlarmMode_e mode;  /*当前模式*/
}inputTimer_t;

/**
 * @brief input config 初始化
 * @param nums 输入口的个数
 * @param OK/ERROR
 */
status_t inputConfigModuleInit(int32_t nums);

/**
 * @brief input config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t inputConfigModuleUnInit();

/*获取input的配置信息*/
int32_t inputConfigGetInputNums();
int32_t inputConfigGetInputEnable(int32_t index);
imInputStatus_e inputConfigGetInputTriggerMode(int32_t index);
int32_t inputConfigCheckInputActionWithDsskey(int32_t index);
bool_t inputConfigCheckInputActionWithSms(int32_t index);
int32_t inputConfigCheckInputActionWithSwitchkey(int32_t index);
int32_t inputConfigCheckInputActionWithDoorSensorkey(int32_t index);
char *inputConfigGetInputRingName(int32_t index, char *name, int32_t maxLen);
char *inputConfigGetInputDeviceName(int32_t index, char *name, int32_t maxLen);
char *inputConfigGetInputResetCode(int32_t index, char *resetCode, int32_t maxLen);
int32_t inputConfigGetInputDuration(int32_t index);
int32_t inputConfigCheckInputActionWithDoorSensorkey(int32_t index);
imAlarmStatus_e inputConfigGetAlarm(int32_t index);
imInputZoneType_e inputZoneConfigGetInputZoneType(int32_t index);

#ifdef __cplusplus
}
#endif

#endif

