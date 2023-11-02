/**
 * @file wpTaskManage.h
 * @author  hutieshu
 * @brief 
 * @version 0.1
 * @date 2023-02-01
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#ifndef _WP_TASK_MANAGE_H_
#define _WP_TASK_MANAGE_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 
 * 
 * @return status_t OK/ERROR
 */
status_t wpTaskManageInit();

/**
 * @brief 
 * 
 * @return status_t OK/ERROR
 */
status_t wpTaskManageUninit();


status_t wpAddTask(char *addrId, int32_t type);

/**
 * @brief 任务处理函数,每次执行都是
 * 
 * @return STATIC 
 */
status_t wpTaskHandleProcess();

/**
 * @brief 检测是否是task所关注的,与当前的gWpPlayerId是否相同,相同执行下一个任务
 * 
 * @param playerId 关注的播放器Id
 */
void wpTaskExecNextAudio(int32_t playerId);

/**
 * @brief 检测是否是task所关注的,当前的callChan是否相同,相同执行下一个任务
 * 
 * @param playerId 关注的callChan
 */
void wpTaskExecNextCall(int32_t callChan);

/**
 * @brief 验证当前addrId是否正在执行
 * 
 * @param addrId 目标addrId
 * @return bool_t TRUE(正在执行)/FALSE
 */
bool_t wpTaskIsRuning(char *addrId);

#ifdef __cplusplus
}
#endif


#endif