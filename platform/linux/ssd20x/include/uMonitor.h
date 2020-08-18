#ifndef HEADER_UTIL_MONITOR
#define HEADER_UTIL_MONITOR

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 启动对特定模块某一个接口的监测
 * @param moduleName 启动监测的模块名
 * @param funcAddr 监测的函数地址
 * @param expires 模块设定的函数执行最长时间限制，单位:ms
 * @return OK/ERROR 成功或失败
 */
status_t uMonitorStart(char *moduleName, addr_t funcAddr, unsigned long curMs, int32_t expires);

/**
 * @brief 结束对特定模块某一个接口的监测，如果超过启动时设定的时间限制，则输出Warning Log
 * @param moduleName 启动监测的模块名
 * @param funcAddr 监测的函数地址
 * @return OK/ERROR 成功或失败
 */
status_t uMonitorStop(char *moduleName, addr_t funcAddr, unsigned long curMs);

/**
 * @brief uMonitor模块初始化，创建监测线程，接收监测事件
 * @param 无
 * @return 无
 */
void uMonitorInit();

/**
 * @brief uMonitor模块销毁接口，退出线程，释放资源
 * @param 无
 * @return 无
 */
void uMonitorUninit();

#ifdef __cplusplus
}
#endif

#endif

