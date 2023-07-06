/**
 * @file osaWd.h
 * @brief watchdog timer library
 */
#ifndef _OSA_WD_H_
#define _OSA_WD_H_

#include "coreBaseTypes.h"

#ifdef __VXWORKS_OS__
#include <wdLib.h>
#else


#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief WDOG structure
 */
typedef addr_t WDOG_ID;

/**
 * @brief 创建一个定时器
 * @return  创建成功返回定时器ID，否则返回NULL.
 */
extern WDOG_ID wdCreate(void);

/**
 * @brief 删除一个定时器.
 * @param wdId  要删除的定时器的ID
 * @return  删除成功返回OK，否则返回ERROR.
 */
extern status_t wdDelete(WDOG_ID wdId);

/**
 * @brief 使能一个定时器.
 * @param wdId  要使能的定时器的ID
 * @param delay 以tick为单位的定时器超时时间
 * @param f     定时器超时所要执行的函数
 * @param parm  定时器超时执行的函数的参数
 * @return  使能成功返回OK,否则返回ERROR.
 */
extern status_t wdStart(WDOG_ID wdId, int32_t delay, FUNCPTR f, addr_t parm);

/**
 * @brief 取消一个已经使能的定时器.
 * @param wdId  要取消的定时器的ID
 * @return  取消成功返回OK，否则返回ERROR.
 */
extern status_t wdCancel(WDOG_ID wdId);

void process_wdog(void);

#ifdef __cplusplus
}
#endif


#endif /*__VXWORKS_OS__*/

#endif /*_OSA_WD_H_*/
