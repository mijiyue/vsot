/**
 * @file egsConfigApi.h
 * @brief EGS config模块头文件
 * @author Candy 2020-03-30
 */

#ifndef _EGS_CONFIG_API_H
#define _EGS_CONFIG_API_H

#include "coreBaseTypes.h"
#include "egsApi.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief egs config模块初始化接口
 * @return OK/ERROR
 */
status_t egsConfigInit();

/**
 * @brief egs config模块退出接口
 * @return OK/ERROR
 */
status_t egsConfigUnInit();

int32_t egsConfigFaceTempCheckGet();

#ifdef __cplusplus
}
#endif

#endif

