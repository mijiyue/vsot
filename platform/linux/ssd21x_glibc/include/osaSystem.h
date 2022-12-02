/**
 * @file osaSystem.h
 * @brief os adapter
 */
#ifndef _OSASYSTEM_H_
#define _OSASYSTEM_H_

#include "coreBaseTypes.h"

#ifdef __VXWORKS_OS__
#include <vxWorks.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef int32_t (*osSystemFuncPtr)(const char *cmd);

/**
 * @brief 产品替换osaSystem接口实际执行的函数
 * @param cb 产品提供的执行shell命令的回调函数
 * @return 无
 */
void osaRegisterSystemCb(osSystemFuncPtr cb);

/**
 * @brief 启动shell解释cmd；
 *        默认是linux的system函数，产品可以通过osaRegisterSystemCb改变当前函数执行接口
 * @param cmd
 *        若为NULL，直接返回OK，不启动shell
 *        若为非NULL，就启动shell
 * @return 如果启动失败，则返回ERROR；如果启动成功，则返回shell的返回值
 */
int32_t osaSystem(const char *cmd);

/**
 * @brief vfork方式实现cmd命令执行接口；不同于system的fork方式执行，适用于低内存设备
 * @param cmd 要执行的shell命令
 * @return 如果启动失败，则返回ERROR；如果启动成功，则返回shell的返回值
 */
int32_t vSystem(const char *cmd);


#ifdef __cplusplus
}
#endif

#endif /*_OSASYSTEM_H_*/
