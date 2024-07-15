/**
 * @file vcoreReboot.h
 * @brief vcore实现重启功能的api
 * @author songjupo 2016-03-27
 */
 
#ifndef _VCORE_REBOOT_H_
#define _VCORE_REBOOT_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define VCORE_REBOOT_EVENT      "VCORE_REBOOT_EVENT"
#define VCORE_WILL_REBOOT_EVENT      "VCORE_WILL_REBOOT_EVENT"

typedef enum
{
    VCORE_REBOOT_ERR_NONE = 0,
    VCORE_REBOOT_PHONE_BUSY,
    VCORE_REBOOT_ERR_ACTIVE_CALL,
    VCORE_REBOOT_ERR_UPDATING,
    VCORE_REBOOT_ERR_SPECIAL_SUPPLY,
}vcoreRebootErr_e;

/* 重启类型，在调用vcore的重启接口时传递的参数 */
typedef enum
{
    VCORE_REBOOT_SYS = 0,       /* 重启整个系统 */
    VCORE_REBOOT_PROCESS,       /* 重启运行vcore的进程 */
    VCORE_REBOOT_DEVICE,        /* 重启外部设备*/
}vcoreRebootType_e;

/**
 * @brief 系统重启前所要做的必要的清理事情回调函数，由产品根据自己初始化时的动作，
 *        按照相反的顺序做好清理工作
 */
typedef void (*sysUninitFuncPtr)();

/**
 * @brief 产品注册的重启接口，vcore自己不实现具体的重启方法，由产品自己实现，并注册到vcore reboot模块
 * @param type  vcore模块定义的重启类型
 */
typedef void (*sysRebootFuncPtr)(vcoreRebootType_e type);

/**
 * @brief 重启不是任何时候都可以，当模块有重要的事情在进行时想阻止重启立刻生效，
 *        可以注册此接口让vcore在重启前检查是否允许重启，返回值为TRUE则允许，否则不允许
 */
typedef vcoreRebootErr_e (*rebootCheckFuncPtr)();

/* 产品必须注册到vcore reboot模块的回调函数集 */
typedef struct
{
    sysUninitFuncPtr productUninitFunc;
    sysRebootFuncPtr productRebootFunc;
}vcoreRebootCbSet_t;

/**
 * @brief vcore Reboot模块初始化接口
 * @param 无
 * @return 无
 */
void vcoreRebootInit();

/**
 * @brief vcore提供的重启接口，需要重启的模块可以调用此接口
 * @param rebootStyle 重启的类型
 * @return 
 */
vcoreRebootErr_e vcoreReboot(vcoreRebootType_e rebootStyle);

/**
 * @brief 产品注册重启回调接口
 * @param productRebootCbSet 产品注册的清理和重启回调集合
 * @return OK/ERROR
 */
status_t vcoreRebootRegister(vcoreRebootCbSet_t *productRebootCbSet);

/**
 * @brief 尝试重启，能重启则重启，不能直接返回
 * @param rebootStyle 重启的类型
 * @return 
 */
vcoreRebootErr_e vcoreRebootTry(vcoreRebootType_e rebootStyle);

/**
 * @brief 各模块要求vcore重启前必须做的检查回调注册接口
 * @param checkFunc 各模块注册的是否允许重启的回调函数
 * @return OK/ERROR
 */
status_t vcoreRebootCheckFuncRegister(rebootCheckFuncPtr checkFunc);

/**
 * @brief 各模块取消重启检查回调的接口
 * @param checkFunc 各模块注册的是否允许重启的回调函数
 * @return 无
 */
void vcoreRebootCheckFuncUnregister(rebootCheckFuncPtr checkFunc);


#ifdef __cplusplus
}
#endif

#endif
