/**
 * @file wpDeviceManage.h
 * @author hutieshun
 * @brief 用于维护实时的设备列表
 * @version 0.1
 * @date 2023-01-04
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#ifndef _WPDEVICE_MANAGE_H_
#define _WPDEVICE_MANAGE_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "wpConfig.h"
#include "wpApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 设备列表维护的初始化
 * 
 * @return status_t  OK/ERROR
 */
status_t wpDeviceManageInit();

/**
 * @brief 设备列表维护的反初始化
 * 
 * @return status_t  OK/ERROR
 */
status_t wpDeviceManageUninit();

/**
 * @brief 获取已配对的设备的数量
 * 
 * @return int32_t 设备数量,失败-1
 */
int32_t wpGetDeviceNum();

/**
 * @brief 获取设备配对状态
 * 
 * @param addrId 目标设备addrId
 * @return int32_t 
 */
int32_t wpGetDeviceStatus(const char *addrId);

/**
 * @brief 获取设备设定的功能类型
 * 
 * @param addrId 目标设备addrId
 * @return int32_t 
 */
int32_t wpGetDeviceType(const char *addrId);

/**
 * @brief 获取执行对应功能的内容
 * 
 * @param addrId 目标设备addrId
 * @param buf 用来填充value
 * @param size 大小
 * @return const char* 
 */
status_t wpGetDeviceValue(const char *addrId, char *buf, int32_t size);

/**
 * @brief 获取设备功能的执行信息
 * 
 * @param addrId 目标设备addrId
 * @param buf 用来填充Info
 * @param size 大小
 * @return const char* 
 */
status_t wpGetDeviceFuncInfo(const char *addrId, char *buf, int32_t size);

/**
 * @brief 通过addrid去获取已添加设备的优先级
 * 
 * @param addrId 
 * @return int32_t 
 */
wpPriority_e wpGetDevicePriority(char *addrId);

/**
 * @brief 没有收到任何其他设备的消息处理的时候在10秒之内就会关闭这个模式,调用这个refresh接口将会重新刷新自动刷新时间为10s
 * 
 */
void wpRefreshMatchMode();

/**
 * @brief 获取正在配对的设备id
 * 
 */
int32_t wpGetMatchDstIndex();

/**
 * @brief 添加配置中的内容到缓存list中
 * 
 * @param wpInfo 添加的内容
 * @return status_t 
 */
status_t wpDeviceAddProcess(wpInfo_t *wpInfo);

/**
 * @brief 获取配对模式状态
 * 
 * @return wpMatchMode_e 
 */
wpMatchMode_e wpGetMatchMode();

/**
 * @brief 获取当前响应的433按键的addrid
 * 
 * @return const char* 当前响应的按键的addrid
 */
const char *wpGetMatchDstAddrId();

/**
 * @brief 当有按键响应后缓存该按键的addrId
 * 
 * @param dstAddrId 响应的按键的addrid
 */
void wpSetMatchDstAddId(char *dstAddrId);

#ifdef __cplusplus
}
#endif

#endif