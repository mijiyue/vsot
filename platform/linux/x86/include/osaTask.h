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

typedef struct thrPoolJobQueue_t                //任务队列
{
    FUNCPTR                  entry;             //任务对应的函数入口指针
    void                     *arg;              //函数的参数
    int32_t                  pthrIndex;         //0~(thrPoolSize-1) 表示指定某个线程执行,-1表示任意线程都能执行
    struct thrPoolJobQueue_t *nextJobQueue;     //下一个任务的地址
}thrPoolJobQueue_t;

typedef struct thrPool_t                       //线程池
{
    int32_t           thrPoolSize;             //线程池的尺寸
    int32_t           destroyFlag;             //是否销毁的标志
    pthread_t         *pthrIds;                //线程ID数组
    pthread_cond_t    thrPoolCond;             //条件变量
    pthread_mutex_t   thrPoolMutex;            //互斥锁
    thrPoolJobQueue_t *jobQueueHead;           //指向任务队列的指针
}thrPool_t;

typedef pthread_t taskId_t;


/**
 * @brief taskThrPoolAddTask 添加任务到线程池中的任务队列
 * @param thrPool 线程池指针
 * @param entry 任务对应的函数入口指针
 * @param arg 函数entry的参数
 * @param pthrIndex 指定某个线程执行,-1表示任意线程都能执行
 * @return 成功返回0，失败返回-1
 */
extern status_t taskThrPoolAddTask(thrPool_t *thrPool, FUNCPTR entry, void* arg, int32_t pthrIndex);


/**
 * @brief taskThrPoolCreate 创建一个线程池
 * @param thrPoolSize 线程池的尺寸
 * @return 成功返回线程池结构体指针，失败返回NULL
 */
extern thrPool_t *taskThrPoolCreate(int32_t thrPoolSize);


/**
 * @brief taskThrPoolDestroy 销毁线程池
 * @param thrPool 线程池指针
 * @return 成功返回0，失败返回-1
 */
extern status_t taskThrPoolDestroy(thrPool_t *thrPool);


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
