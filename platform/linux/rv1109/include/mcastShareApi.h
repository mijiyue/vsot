#ifndef _MCAST_SHARE_API_H_
#define _MCAST_SHARE_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/** mcast模块信息获取及注册接口 */
typedef int32_t (*saMcastChannelNumsGetFuncPtr)();
typedef int32_t (*saMcastMaxNumsGetFuncPtr)();

/**
 *@brief Mcast channel数获取的回调函数注册接口
 *@param param Mcast相关回调
 *@return OK/ERROR
 */
status_t saMcastChannelNumsGetCbRegister(saMcastChannelNumsGetFuncPtr func);

/**
 *@brief Mcast最大数获取的回调函数注册接口
 *@param param Mcast相关回调
 *@return OK/ERROR
 */
status_t saMcastMaxNumsGetCbRegister(saMcastMaxNumsGetFuncPtr func);

/**
 *@brief 获取Mcast最大数
 */
int32_t saMcastMaxNumsGet();

/**
 *@brief 获取Mcast channel数
 */
int32_t saMcastChannelNumsGet();

#ifdef __cplusplus
}
#endif

#endif

