/**
 * @file sysInfoApi.h
 * @brief sysInfo模块对外提供的接口函数
 * @author Candy 2018-12-03
 */
 
#ifndef _SYSINFO_API_H_
#define _SYSINFO_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 获取系统支持的输入口的个数
 * @param void
 * @return 返回支持的输入口的个数
 */
int32_t sysInfoGetInputNums();

/**
 * @brief 获取产品支持的输出口的个数
 * @param void
 * @return 返回产品支持的输出口的个数
 */
int32_t sysInfoGetOutputNums();

/**
 * @brief 判断是否支持放错
 * @param void
 * @return 返回0不支持防拆，1支持防拆
 */
int32_t sysInfoGetTamperNums();

/**
 * @brief 获取支持的读卡器的个数
 * @param void
 * @return 返回读卡器的个数
 */
int32_t sysInfoGetCardReaderNums();

/**
 * @brief 获取支持的门锁的个数
 * @param void
 * @return 返回支持的门锁的个数
 */
int32_t sysInfoGetDoorNums();

/**
 * @brief sysInfo模块初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoModuleInit();

/**
 * @brief sysInfo模块取消初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif
