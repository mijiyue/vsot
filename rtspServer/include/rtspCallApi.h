/**
 * @file  rtspCallApi.h
 * @brief rtsp 配置提供的API
 * @author LIZONGPENG 2025-04-22
 */

 #ifndef _RTSP_CALL_API_H_
 #define _RTSP_CALL_API_H_
 
 #include "coreBaseTypes.h"
 
 #ifdef __cplusplus
 extern "C" {
 #endif

#define RTSP_LOCAL_RTP_INFO_INFORM "RTSP_LOCAL_RTP_INFO_INFORM"

typedef struct
{
    int32_t callId;
    uint16_t localRtpPort;
    uint16_t remoteRtpPort;
    bool_t state;
}rtspRtpPortInfo_t;
/*
 * @brief 获取rtsp AudioBack call id
 */
int32_t rtspAudioBackCallIdGet();
/*
 * @brief rtsp AudioBack incoming处理
 */
status_t rtspRecvNewInComing(bool_t isTcp);
 /*
 * @brief rtsp 音频接收模块初始化
 */
 void rtspAudioBackModuleInit();
  /*
 * @brief rtsp close call
 * @return 成功返回0，失败返回非0*/
status_t rtspAudioBackCloseCall();
 /*
 * @brief rtsp 音频接收模块获取本地rtp端口
 * @param[out] rtpPort rtp端口
 * @return 成功返回0，失败返回非0
 */
 status_t rtspAudioBackLocalRtpPortGet(uint16_t *rtpPort);
 
 #ifdef __cplusplus
 }
 #endif
 
 #endif