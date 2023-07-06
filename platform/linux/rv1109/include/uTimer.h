/**
 * @file uTimer.h
 * @brief 声明uTimer的所有接口。
 *
 * uTimer(utils Timer)是一个timer pool，在系统中要定时运行uTimerRun函数，
   来驱动timer的超时，uTimerRun的运行间隔要小于所需的最小的timer的timer超时时间
   并且timer的超时时间，要是uTimerRun运行间隔的整数倍。uTimerInit可以手动运行，
   也可以在第一次添加timer的时候自动运行，手动运行时，可以设置系统timer pool的数量。
 *
 * @author 姜瑞 2015-8-12
 */
#ifndef _U_TIMER_H_
#define _U_TIMER_H_

#include "coreBaseTypes.h"
#ifdef __VXWORKS_OS__
#include "sys/times.h"
#else
#include <sys/time.h>
#endif
#ifdef __cplusplus
extern "C" {
#endif

#define DEFAULT_TIMER_TOTAL         300

/**
 * @brief 添加一个新的timer
 * @param cb timer 超时之后的处理函数
 * @param cb timer 传递给timer超时处理函数的参数
 * @param timeout timer的超时时间，单位为毫秒
 * @return uint32_t timer ID
 */
uint32_t uTimerAdd(void * cb, void *param, long long int timeout);

/**
 * @brief 添加一个新的timer
 * @param cb timer 超时之后的处理函数
 * @param cb timer 传递给timer超时处理函数的参数
 * @param timeout timer的超时时间，单位为秒
 * @return uint32_t timer ID
 */
uint32_t uTimerAddSec(void * cb, void *param, int32_t timeout);

/**
 * @brief 删除一个已经在运行的timer
 * @param timerId 要删除的timer的ID
 * @return 无
 */
void uTimerDel(uint32_t timerId);


/**
 * @brief 获取一个在运行中的timer的剩余超时时间
 * @param timerId timer ID
 * @return 返回剩余的时间
 */
int32_t uTimerRemainGet(uint32_t timerId);

/**
 * @brief 重置已经在工作的timer
 * @param timerId timer ID
 * @param expires 重置后timer的超时时间，之前的剩余时间忽略， 单位为毫秒
 * @return 无.
 */
void uTimerRefresh(uint32_t timerId, int32_t expires);

/**
 * @brief 重置已经在工作的timer
 * @param timerId timer ID
 * @param expires 重置后timer的超时时间，之前的剩余时间忽略， 单位为秒
 * @return 无.
 */
void uTimerRefreshSec(uint32_t timerId, int32_t expires);


/**
 * @brief timer运行的发动机，需要不断校准时钟偏移量，偏移量可以调用
          timerAdjust来计算获取，也可以自己计算.
 * @param time_gap 时间偏移量.
 * @return 无.
 */
void uTimerRun(int32_t time_gap);

/**
 * @brief 用来计算上一次执行uTimerRun和本次执行的实际时间偏移量
 * @param t1 上一次执行uTimerRun的时间，
 * @param t2 本次执行uTimerRun的时间
 * @return 实际的时间偏移量.
 */
uint32_t uTimerAdjust(struct timeval t1, struct timeval t2, uint32_t *usec);

/**
 * @brief 添加一个新的timer,timer的超时时间会根据系统时间不断更新
 * @param cb timer超时之后的处理函数
 * @param param 传递给timer超时处理函数的参数
 * @param timeSec 设置特定事件的执行时间戳
 * @return uint32_t timer ID
 */

uint32_t uTimerEventAdd(void * cb, void *param, time_t timeSec);

/**
 * @brief 检查是否需要更新timer
 * @param elapses 据上次检查过去的时间，单位毫秒(ms)
 * @return void
 */
void checktimeoutCb(uint32_t elapses);

/**
 * @brief 初始化系统timer pool，可以传递系统中最多可以同时启动多个timer，这个函
          数可以不显示的调用，而是在add timer的时候，自动调用，自动调用时，timer
          的最大数量由DEFAULT_TIMER_TOTAL宏来定义.
 * @param timerTotal 系统中最多可以同时运行的timer的数量.
 * @return 无.
 */
void uTimerInit(int32_t timerTotal);

/**
 * @brief timer定时器的心跳；需要外部应用定时执行一次，以便timer进行计时
 * @return 无
 */
void uTimerHeartBeat();

uint32_t uTimerAddSecWithWakeup(void * cb, void *param, int32_t seconds);
uint32_t uTimerAddWithWakeup(void *cb, void *param, long long int ms);
#ifdef __cplusplus
}
#endif

#endif /* _U_TIMER_H_ */
