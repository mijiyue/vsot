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
 
 #ifdef __cplusplus
 }
 #endif
 
 #endif