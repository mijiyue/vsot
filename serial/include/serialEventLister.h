#ifndef _SERIAL_EVENT_LISTER_H_
#define _SERIAL_EVENT_LISTER_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 启动或停止串口系统
 * 
 * 设置串口系统的启动状态标志。
 * 
 * @param enableMode 启动模式（1为启动，0为停止）
 * @return status_t 成功返回OK
 */
status_t imSerialSystemStart(int32_t enableMode);

/**
 * @brief HTTP事件处理函数
 * 
 * 处理通过HTTP发送串口数据的事件，将事件参数转换为串口消息并发送。
 * 
 * @param eventName 事件名称
 * @param handle 事件句柄
 * @param eventParam 事件参数指针，包含HTTP发送信息
 * @param paramSize 事件参数大小
 * @return int32_t 成功返回OK，失败返回-1
 */
STATIC int32_t imSerialHttpEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize);

/**
 * @brief 系统启动事件处理函数
 * 
 * 处理系统启动事件，设置系统启动标志并记录日志。
 * 
 * @param eventName 事件名称
 * @param handle 事件句柄
 * @param eventParam 事件参数
 * @param paramSize 事件参数大小
 * @return int32_t 总是返回0
 */
STATIC int32_t imSerialSysStartProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize);

/**
 * @brief URL变更事件处理函数
 * 
 * 处理串口URL变更事件，构造配置变更消息并发送。
 * 
 * @param eventName 事件名称
 * @param handle 事件句柄
 * @param eventParam 事件参数
 * @param paramSize 事件参数大小
 * @return int32_t 总是返回0
 */
STATIC int32_t imSerialUrlChangeEventProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize);

/**
 * @brief 串口事件监听器初始化
 * 
 * 注册所有需要监听的串口事件及其处理函数。
 * 
 * @return status_t 成功返回OK
 */
status_t serialEventListerInit();

/**
 * @brief 串口事件监听器反初始化
 * 
 * 注销所有已注册的串口事件及其处理函数。
 * 
 * @return status_t 成功返回OK
 */
status_t serialEventListerUnInit();

#ifdef __cplusplus
}
#endif

#endif
