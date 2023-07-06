/**
 * @file osaSem.h
 * @brief semaphore library
 */
#ifndef _OSA_SEM_H_
#define _OSA_SEM_H_

#include "coreBaseTypes.h"

#ifdef __VXWORKS_OS__
#include <semLib.h>
#else

#ifdef __cplusplus
extern "C" {
#endif

typedef addr_t SEM_ID;
typedef int32_t SEM_B_STATE;

/*
**  Timeout options
*/
#define NO_WAIT                         0
#define WAIT_FOREVER                    -1
/*
**  Semaphore Option Flags
*/
#define SEM_EMPTY                       0x00
#define SEM_FULL                        0x01
#define SEM_Q_FIFO                      0x00
#define SEM_Q_PRIORITY                  0x01
#define SEM_DELETE_SAFE                 0x04
#define SEM_INVERSION_SAFE              0x08

/**
 * @brief 释放一个信号量,并唤醒等待队列中的第一个任务
 * @param semaphore 信号量的ID
 * @return 返回OK，如果信号量的ID为非法ID，则返回ERROR
 */
extern status_t semGive(SEM_ID semaphore);

/**
 * @brief 占有一个信号量
 * @param semaphore
 * @param max_wait 获取信号量的等待时间，单位为tick
 *  如果等待获取信号量的时间超过了设定的时间，则返回ERROR
 *  如果设置为NO_WAIT(0)，则无论获取成功与否都立即返回;
 *  如果设置为WAIT_FOREVER(-1)，即一直等待信号量;
 * @return 获取信号量成功则返回OK，信号量ID非法或者超时返回ERROR
 */
extern status_t semTake(SEM_ID semaphore, int32_t max_wait);

/**
 * @brief 解锁所有等待信号量的任务
 * @param semaphore
 * @rerurn semFlush
 */
extern status_t semFlush(SEM_ID semaphore);

/**
 * @brief 删除信号量
 * @param semaphore 信号量ID
 * @return 返回OK，如果信号量ID非法则返回ERROR
 */
extern status_t semDelete(SEM_ID semaphore);

/**
 * @brief 分配并初始化一个二进制信号量
 * @param opt 被该信号量阻塞的任务在信号量被释放时的执行顺序，
 *  可以是SEM_Q_PRIORITY(0x01)或者SEM_Q_FIFO(0x00)
 * @param initial_state 信号量的初始状态可以是SEM_FULL(1)或者SEM_EMPTY(0)
 * @return 返回一个信号量ID作为其它后续任务使用该信号量的的句柄，如果创建失败则返回NULL
 */
extern SEM_ID semBCreate(int32_t opt, SEM_B_STATE initial_state);

/**
 * @brief 分配并初始化一个计数信号量
 * @param opt 被该信号量阻塞的任务的排队机制，
 *  分为SEM_Q_PRIORITY(0x01)和SEM_Q_FIFO(0x00)
 * @param initial_state 信号量的初始计数，必须大于等于0
 * @return 返回信号量ID，如果创建失败则返回NULL
 */
extern SEM_ID semCCreate(int32_t opt, int32_t initial_count);

/**
 * @brief 分配并初始化一个互斥信号量
 * @param opt 被该信号量阻塞的任务的排队机制，
 *  分为SEM_Q_PRIORITY(0x01)和SEM_Q_FIFO(0x00)
 * @return 返回信号量ID
 */
extern SEM_ID semMCreate(int32_t opt);
//extern status_t semMGiveForce(SEM_ID semaphore);

#ifdef __cplusplus
}
#endif

#endif /*__VXWORKS_OS__*/

#endif /*_OSA_SEM_H_*/
