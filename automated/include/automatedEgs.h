#ifndef _automated_EGS_H_
#define _automated_EGS_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief 初始化自动化测试EGS模块。
 *
 * @return status_t 返回操作状态，成功返回OK。
 */
status_t automatedEgsInit(void);


/**
 * @brief 反初始化自动化测试EGS
 *
 * @return status_t 返回操作状态，成功返回OK
 */
status_t automatedEgsUninit(void);

#ifdef __cplusplus
}
#endif

#endif