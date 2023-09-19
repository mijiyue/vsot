#ifndef H_DIAGNOSTICS_API
#define H_DIAGNOSTICS_API

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 开始上传ping结果
 * @param url 上传地址
 * @param username 认证用户名
 * @param password 认证密码
 * @param host 目的主机
 * @param count 次数
 * @return OK/ERROR
 */
status_t diagnosticsUploadPingStart(const char *url, const char *username, const char *password, const char *host, int32_t count);

/**
 * @brief 停止上传ping
 * @return OK/ERROR
 */
status_t diagnosticsUploadPingStop(void);

/**
 * @brief 开始上传traceroute结果
 * @param url 上传地址
 * @param username 认证用户名
 * @param password 认证密码
 * @param host 目的主机
 * @param ttl 最大跃点数
 * @return OK/ERROR
 */
status_t diagnosticsUploadTracerouteStart(const char *url, const char *username, const char *password, const char *host, int32_t ttl);

/**
 * @brief 停止上传traceroute
 * @return OK/ERROR
 */
status_t diagnosticsUploadTracerouteStop(void);

/**
 * @brief 开始上传抓包
 * @param url 上传地址
 * @param username 认证用户名
 * @param password 认证密码
 * @param duration 抓包持续时间，超时停止
 * @return OK/ERROR
 */
status_t diagnosticsUploadPcapStart(const char *url, const char *username, const char *password, int32_t duration);

/**
 * @brief 停止上传抓包
 * @return OK/ERROR
 */
status_t diagnosticsUploadPcapStop(void);

/**
 * @brief 上传日志文件
 * @param url 上传地址
 * @param username 认证用户名
 * @param password 认证密码
 * @return OK/ERROR
 */
status_t diagnosticsUploadLog(const char *url, const char *username, const char *password);

/**
 * @brief 上传主屏副屏截图
 * @param url 上传地址
 * @param username 认证用户名
 * @param password 认证密码
 * @return OK/ERROR
 */
status_t diagnosticsUploadScreenshot(const char *url, const char *username, const char *password);

/**
 * @brief 初始化
 * @return OK/ERROR
 */
status_t diagnosticsInit(void);

/**
 * @brief 去初始化
 * @return OK/ERROR
 */
status_t diagnosticsUninit(void);

#ifdef __cplusplus
}
#endif

#endif

