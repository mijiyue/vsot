/**
 * @file  rtspConfig.h
 * @brief rtsp 配置提供的API
 * @author ZhangLei 2025-03-14
 */

 #ifndef _RTSP_CONFIG_H_
 #define _RTSP_CONFIG_H_
 
 #include "coreBaseTypes.h"
 
 #ifdef __cplusplus
 extern "C" {
 #endif
 
 int32_t rtspServerEnableRtspAudio();
 int32_t rtspServerEnableRtspAuth();

 /**
 * @brief 获取 RTSP 服务器使能状态
 * 
 * @return int32_t RTSP 服务器的使能状态
 *         - 0: RTSP 服务器禁用
 *         - 1: RTSP 服务器使能
 */
int32_t rtspServerEnableRtsp();


/**
 * @brief 获取 RTSP 服务器用户名
 * 
 * @return const char* 返回 RTSP 服务器的用户名字符串
 * 
 * @note 该函数从全局配置结构体 gRtspGlobal 中获取用户名
 */
const char* rtspServerGetUser();

/**
 * @brief 获取 RTSP 服务器密码
 * 
 * @return const char* 返回 RTSP 服务器密码字符串
 * 
 * @note 该函数返回全局配置中存储的 RTSP 服务器密码
 */
const char* rtspServerGetPasswd();

/**
 * @brief 获取 RTSP 会话保活超时时间
 * @return int32_t 超时秒数；0=禁用超时检测(不通告timeout、不做超时断开)
 */
int32_t rtspServerGetSessionTimeout();
 
#ifdef __cplusplus
 }
 #endif
 
 #endif