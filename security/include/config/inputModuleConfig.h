/**
 * @file inputModuleConfig.c
 * @brief inputModule模块配置相关的处理
 * @author hongzhou.chen 2024-11-22
 */

#ifndef _INPUTMODULE_CONFIG_H_
#define _INPUTMODULE_CONFIG_H_

#include "coreBaseTypes.h"
#include "imDeviceApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    imAlarmMode_e mode;  /*当前模式*/
}inputModuleTimer_t;

/**
 * @brief inputModule config 初始化
 * @param nums 输入口的个数
 * @param OK/ERROR
 */
status_t inputModuleConfigModuleInit(int32_t nums);

/**
 * @brief inputModule config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t inputModuleConfigModuleUnInit();

/*获取input的配置信息*/
int32_t inputModuleConfigGetInputNums();
int32_t inputModuleConfigGetInputEnable(imAlarmMode_e mode, int32_t index);
int32_t inputModuleConfigGetAlarmDelay(imAlarmMode_e mode, int32_t index);
int32_t inputModuleConfigGetArmedDelay(imAlarmMode_e mode, int32_t index);
status_t inputModuleSetArmedDelayTime(int32_t index, struct timespec startTime);
status_t inputModuleArmedDelayTimeUpdate();

void inputModuleConfigModuleLockCb(void);
void inputModuleConfigModuleUnlockCb(void);

void inputModuleConfigModuleSemInit(void);
void inputModuleConfigModuleSemUninit(void);

#ifdef __cplusplus
}
#endif

#endif


