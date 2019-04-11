/**
 * @file sysInfoStatus.h
 * @brief sysInfo 设备状态信息对外提供的接口函数
 * @author Shawn 2019-03-26
 */
 
#ifndef _SYSINFO_STATUS_H_
#define _SYSINFO_STATUS_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 设备状态信息初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoStatusInit();

/**
 * @brief 设备状态信息取消初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoStatusUnInit();

#ifdef __cplusplus
}
#endif

#endif

