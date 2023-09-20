/**
 * @file wpApi.h
 * @author hutieshun
 * @brief  无线配对开放给外部的内容 
 * @version 0.1
 * @date 2023-01-03
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#ifndef _WP_API_H_
#define _WP_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "coreKeyDefs.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 配对状态
 * 
 */
typedef enum{
    WP_MATCHMODE_OPEN = 0,  /* 配对模式开启状态 */
    WP_MATCHMODE_CLOSE,     /* 配对模式关闭状态 */
}wpMatchMode_e;

//按键铃声触发回调
typedef void (*wpRingStartCb)(int32_t index);

//设备扫描添加成功后触发的回调
typedef void (*wpDevicePairSuccessCb)(int32_t status);

/**
 * @brief wirelessPair WP 模块初始化
 * 
 * @return status_t 成功返回OK,失败ERROR
 */ 
status_t wpModuleInit();

/**
 * @brief wirelessPair WP 模块反初始化
 * 
 * @return status_t 成功返回OK,失败ERROR
 */ 
status_t wpModuleUninit(); 

/**
 * @brief 按键消息推送,addrId,按键标示,event,按下还是弹起
 * 
 * @param addrId 
 */
void wpKeyProcess(char *addrId, vCoreKeyStatus_e event);

/**
 * @brief 获取能添加设备的最大数目
 * 
 * @return int32_t 返回所支持的device的最大数量
 */
int32_t wpGetDeviceMaxNum();

/**
 * @brief 设置当前的配对模式
 *  
 * @param mode 需要设置的目标模式
 */
void wpSetMatchMode(wpMatchMode_e mode);

/**
 * @brief 清空对应index的设备属性
 * 
 * @param index 将要清空属性的device的index
 */
status_t wpDeleteDevice(int32_t index);

/**
 * @brief 获取该deviceId对应的index
 * 
 * @param deviceId 设备唯一标识
 * @return int32_t 返回index
 */
int32_t wpGetDeviceIndex(const char *deviceId);

/**
 * @brief 记录正在配对的设备index,序号
 * 
 * @param dstIndex 需要设置配对模式的设备的index,序号
 */
void wpSetMatchDstIndex(int32_t dstIndex);

/**
 * @brief 任务执行成功回调注册(当前适用于铃声触发时的回调,通话类的当前需求不需要提示信息)
 * 
 * @param cb 
 */
void wpRingStartCbRegister(wpRingStartCb cb);

/**
 * @brief 设备扫描添加成功回调函数注册
 * 
 * @param cb 
 */
void wpDevicePairSuccessCbRegister(wpDevicePairSuccessCb cb);

/**
 * @brief 通过keyIndex获取相应的无线按键的实际案件序号以及name
 * 
 * @param keyIndex 触发的无线案件的index
 * @param value     缓存序号字符串
 * @param valueSize 大小
 * @param keyName   缓存无线按键name
 * @param nameSize  大小
 * @return status_t OK/ERROR
 */
status_t wpTriggerInfoGetByIndex(vCoreKey_e keyIndex, char *value, int32_t valueSize, char *keyName, char *nameSize);
#ifdef __cplusplus
}
#endif

#endif