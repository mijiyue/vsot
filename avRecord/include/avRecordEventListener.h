 /**
 * @file avRecodeApi.h
 * @brief AVRECODE 模块的API
 * @author Zhanglei 2025/08/20
 */
 
#ifndef _AV_RECODE_API_H_
#define _AV_RECODE_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 初始化音视频录制事件监听器。
 *
 * 该函数用于注册多个事件监听器，以处理与音视频录制相关的各种事件，包括：
 * - 输入触发事件
 * - 输出触发事件
 * - 人员检测事件
 * - 设备关键词状态事件
 * - 通话状态变化事件
 * - 系统启动事件
 *
 * 每个事件均通过回调函数进行处理，具体逻辑由回调函数实现。
 *
 * @return status_t 返回操作状态码，成功时返回 OK。
 */
status_t avRecordEventListenerInit();

/**
 * @brief 取消初始化音视频录制事件监听器。
 *
 * 该函数用于清理与音视频录制相关的所有事件监听器，包括输入触发、输出触发、人员检测触发和关键词状态事件。
 * 调用此函数后，相关事件将不再被处理。
 *
 * @return status_t 返回操作状态，成功时返回 OK。
 */
status_t avRecordEventListenerUninit();

#ifdef __cplusplus
}
#endif

#endif