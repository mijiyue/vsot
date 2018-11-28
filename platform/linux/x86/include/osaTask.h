/**
 * @file osaTask.h
 * @brief task management library or task information library
 */
#ifndef _OSA_TASK_H_
#define _OSA_TASK_H_

#include "coreBaseTypes.h"

#ifdef __VXWORKS_OS__
#include <taskLib.h>
typedef int taskId_t;
#else

#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef pthread_t taskId_t;

/**
 * @brief 创建并运行任务
 * @param name 任务名
 * @param pri 任务的优先级
 * @param opts 任务的可选项，包括:支持浮点型计算,支持私有环境变量等
 * @param stksize 堆栈加上任务名的总大小，单位为byte
 * @param funcptr 任务对应的函数入口指针
 * @param arg1~arg10 函数参数, 对于linux系统arg10为1表示设置该线程为detached状态, 线程退出时自动回收资源
 * @return 返回任务ID
 */
extern taskId_t taskSpawn(addr_t name, int32_t pri, int32_t opts, int32_t stksize, FUNCPTR entry, int32_t arg1,
                     int32_t arg2, int32_t arg3, int32_t arg4, int32_t arg5, int32_t arg6, int32_t arg7, int32_t arg8,
                     int32_t arg9, int32_t arg10);

/**
 * @brief 删除任务
 * @param tid 任务ID
 * @return 返回OK
 */
extern status_t taskDelete(taskId_t tid);


/**
 * @brief 对指定任务设置优先级
 * @param tid 任务ID
 * @param pri 要设定的任务优先级
 * @param return 成功返回OK，失败返回ERROR
 */
extern status_t taskPrioritySet(taskId_t taskId, int32_t priority);

/**
 * @brief 获取任务的优先级
 * @param tid 任务ID
 * @param priority 获取到的任务优先级
 * @return 返回OK
 */
extern status_t taskPriorityGet(taskId_t taskId, int32_t *priority);

/*
 * @brief 把任务挂起指定的tick数目,从而延迟任务的执行
 * @param interval 要延迟的tick数目
 * @return OK
 */
extern status_t taskDelay(int32_t ticks_to_wait);

/**
 * @brief 根据任务ID获得任务名
 * @param 任务ID
 * @return 任务名
 */
extern addr_t taskName(taskId_t taskId);

/**
 * @brief 根据任务名获取任务ID
 * @param processName 任务名
 * @return 任务ID
 */
extern taskId_t taskNameToId(char *task_name);

/**
 * @brief 获取当前任务ID
 * @return 任务ID
 */
extern taskId_t taskIdSelf(void);

#ifdef __cplusplus
}
#endif

#endif /*__VXWORKS_OS__*/

#endif /*_OSA_TASK_H_*/
