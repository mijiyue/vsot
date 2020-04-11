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

cardReaderMode_e egsConfigCardReaderStatusGet(int32_t index);
int32_t egsConfigFixedPwdLenGet();
char *egsConfigRemoteDialPwdGet(char *pwd, int32_t lenMax);
char *egsConfigRemoteCallPwdGet(char *pwd, int32_t lenMax);
char *egsConfigLocalPwdGet(char *pwd, int32_t lenMax);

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

#ifdef __cplusplus
}
#endif

#endif

