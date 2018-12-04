/**
 * @file webInput.h
 * @brief web input模块提供的API
 * @author Candy 2018-12-04
 */
#ifndef _VSOT_WEB_INPUT_H_
#define _VSOT_WEB_INPUT_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 获取输入口个数
 */
void webInputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);


#ifdef __cplusplus
}
#endif

#endif

