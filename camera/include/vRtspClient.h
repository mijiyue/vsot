#ifndef _VSOT_RTSP_CLIENT_H_
#define _VSOT_RTSP_CLIENT_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
    unsigned char* data;
    int32_t dataLenght;
    unsigned char* sps;
    int32_t spsLen;
    unsigned char* pps;
    int32_t ppsLen;
    char* rtspUrl;
    int32_t width;
    int32_t height;
    int32_t fps;
    struct timeval timeStamp;
}vRtspH264DataStream_t;

typedef const void (*RtpH264DataStreamReceiveCb)(uint32_t flag, const vRtspH264DataStream_t* data);
typedef const void (*RtpH264DataStreamCloseCb)(uint32_t flag);

/*
 *vRtspClientDataStreamReceiveCbRegister
 *注册接收流的回调函数。
 *@param {RtpH264DataStreamReceiveCb} receiveCb, 接收数据流的回调函数。
 *@param {RtpH264DataStreamCloseCb} closeCb, 关闭数据流的回调函数。
 *@return OK代表初始化成功，ERROR代表初始化失败。
*/
status_t vRtspClientDataStreamCbRegister(RtpH264DataStreamReceiveCb receiveCb, RtpH264DataStreamCloseCb closeCb);

/*
 *vRtspClientCreate
 *创建一个rtsp client。
 *@param {const char*} url, rtsp server 的地址。
 *@return rtsp client的标识。
*/
uint32_t vRtspClientCreate(const char* url);

/*
 *vRtspClientShutDown
 *关闭当前rtsp client。
 *@param {uint32_t} flag, rtsp server 的标识。
 *@return 无。
*/
void vRtspClientShutDown(uint32_t flag);

/*
 *vRtspClientPause
 *暂停当前rtsp client。
 *@param {uint32_t} flag, rtsp server 的标识。
 *@return 无。
*/
void vRtspClientPause(uint32_t flag);

/*
 *vRtspClientContinuePlay
 *继续播放当前rtsp client。
 *@param {uint32_t} flag, rtsp server 的标识。
 *@return 无。
*/
void vRtspClientContinuePlay(uint32_t flag);

#ifdef __cplusplus
}
#endif

#endif

