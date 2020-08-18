/**
 * @file  uEvent.h
 * @brief 
 *
 * 实现了事件监听，取消监听，事件发生的功能
 *
 * @author Carl
 */
#ifndef  _U_EVENT_H
#define  _U_EVENT_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "coreBaseTypes.h"

typedef int32_t (*EVENTPROCESS)(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize);

/**
 * @brief 监听事件
 *
 * @param eventName       事件名称
 * @param eventProcess    监听事件程序
 * @param handle          操作数据
 *        
 * @return 监听不成功返回FALSE，否则返回TRUE
 *
*/

bool_t uEventCare(char *eventName, EVENTPROCESS eventProcess, void *handle);

/**
 * @brief 取消监听事件
 *
 * @param eventName       事件名称
 * @param eventProcess    监听事件程序
 * @param handle          操作数据
 *        
 * @return 取消监听成功返回TRUE，事件本身不存在返回FALSE
 *
*/

bool_t uEventClear(char *eventName, EVENTPROCESS eventProcess, void *handle);

/**
 * @brief 事件发生函数
 *
 * @param  eventName       事件名称
 * @param eventParam      事件参数
 * @param paramSize       参数大小
 *        
 * @return 事件本身不存在返回FALSE，成功执行返回TRUE
 *
*/

bool_t uEventRaise(char *eventName, int32_t *eventParam,size_t  paramSize);

/**
 * @brief: 初始化event缓冲区，创建了 EVENT_COUNT内存用于存放事件信息
 *
*/
void uEventInit();

/**
 * @brief 释放在系统事件机制中申请的空间
 * @return 无
 *
*/
void uEventUninit();
#ifdef __cplusplus
}
#endif

#endif
