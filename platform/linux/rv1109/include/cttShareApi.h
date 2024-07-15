#ifndef _CTT_SHARE_API_H_
#define _CTT_SHARE_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 数据转发回调函数，负责将指定长度的数据通过指定socket转发出去
 */
typedef void (*saCttHwXmlDataRelayFuncPtr)(int32_t socket, const char *data, int32_t len);
typedef status_t (*saCttHwXmlRawDataRelayFuncPtr)(const char *url, const char *user, const char *passwd, int32_t socket, saCttHwXmlDataRelayFuncPtr relayCb);

/**
 * @brief 华为电话本数据转发回调函数注册接口
 */
void saCttHwXmlRawDataRelayFuncRegister(saCttHwXmlRawDataRelayFuncPtr func);

/**
 * @brief 华为电话本数据转发
 * @param url 服务器地址
 * @param user 用户名
 * @param passwd 密码
 * @param socket 转发目的socket
 * @param relayCb 数据发送接口
 */
status_t saCttHwXmlRawDataRelay(const char *url, const char *user, const char *passwd, int32_t socket, saCttHwXmlDataRelayFuncPtr relayCb);

#ifdef __cplusplus
}
#endif

#endif

