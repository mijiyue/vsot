#ifndef H_SYSTEM_SLEEP_MANAGER_API
#define H_SYSTEM_SLEEP_MANAGER_API

#include "coreBaseTypes.h"
#include "osaSleepManager.h"

#ifdef __cplusplus
extern "C" {
#endif

/* SSM: System Sleep Manager */

/* 设置唤醒回调的函数指针定义 */
typedef int (*ssmSetWakeUpCbFuncPtr)(void (*func)(void));

/*
 * @brief 注册设置唤醒回调的函数给ssm模块；
 * @param func 设置唤醒回调的函数；
 * @return 无
 */
void ssmSuspendSetWakeUpCbFuncRegister(ssmSetWakeUpCbFuncPtr func);


/*
 * @brief 注册添加唤醒源函数给ssm模块；
 * @param func 添加唤醒源函数；
 * @return 无
 */
void ssmSuspendAddWakeUpSourceFuncRegister(int (*func)(const char *name, int lock));

/*
 * @brief 注册删除唤醒源函数给ssm模块；
 * @param func 删除唤醒源函数；
 * @return 无
 */
void ssmSuspendDelWakeUpSourceFuncRegister(int (*func)(const char *name));

/*
 * @brief 注册创建定时唤醒的函数给ssm模块；
 * @param func 创建定时唤醒的函数；
 * @return 无
 */
void ssmSuspendCreateWakeUpTimerFuncRegister(int (*func)(int ms));

/*
 * @brief 注册删除定时唤醒定时器的函数给ssm模块；
 * @param func 删除定时唤醒定时器的函数；
 * @return 无
 */
void ssmSuspendDestroyWakeUpTimerFuncRegister(int (*func)(int timerId));

/*
 * @brief 注册添加周期性发送指定数据服务的函数给ssm模块；
 * @param func 添加周期性发送指定数据服务的函数；
 * @return 无
 */
void ssmSuspendAddPeriodicSendFuncRegister(int (*func)(short srcPort, char *dstIp, short dstPort, char *data, int len, int interval));

/*
 * @brief 注册删除周期性发送指定数据服务的函数给ssm模块；
 * @param func 删除周期性发送指定数据服务的函数；
 * @return 无
 */
void ssmSuspendDelPeriodicSendFuncRegister(void (*func)(int id));

/*
 * @brief ssm模块初始化接口；系统软件初始化时调用一次；
 * @return 无
 */
void ssmInit();

/*
 * @brief ssm模块销毁接口；
 * @return 无
 */
void ssmUninit();


#ifdef __cplusplus
}
#endif

#endif


