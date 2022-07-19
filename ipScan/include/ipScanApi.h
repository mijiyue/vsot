/**
 * @file ipScanApi.h
 * @brief ipScan模块对外提供的接口
 * @author  duanxu 2019-7-03
 */
#ifndef _IP_SCAN_MAIN_H_
#define _IP_SCAN_MAIN_H_

#include "coreBaseTypes.h"
#include "vSotBaseDefs.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief imScan模块的初始化
 * @param 是否是ipCamera
 * @return OK
 */
status_t ipScanModuleInit(bool_t isIpCamera);

void fdmpClientStart();

#ifdef __cplusplus
}
#endif

#endif
