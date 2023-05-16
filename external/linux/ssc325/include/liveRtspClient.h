#ifndef LIVE_RTSP_CLIENT_API_H
#define LIVE_RTSP_CLIENT_API_H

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
}liveRtspDataStream_t;

typedef const void (*DataStreamReceiveCb)(unsigned int flag, const liveRtspDataStream_t* dataStream);
typedef const void (*DataStreamCloseCb)(unsigned int flag);

typedef struct
{
    DataStreamReceiveCb receiveCb;
    DataStreamCloseCb closeCb;
}liveRtspDataStreamCb_t;

/* 
 *liveRtspClientCreate
 *创建一个rtsp client。
 *@param {const char*} url, rtsp server 的地址。
 *@return 当前rtsp 的标识， 0未创建成功。
*/
unsigned int liveRtspClientCreate(const char* url, liveRtspDataStreamCb_t* dataStreamCb);

/*
 *liveRtspClientShutDown
 *关闭当前rtsp client。
 *@param {unsigned int} flag, 当前rtsp的标识。
 *@return 无。
*/
void liveRtspClientShutDown(unsigned int flag);

/*
 *liveRtspClientPause
 *暂停当前rtsp client。
 *@param {unsigned int} flag, 当前rtsp的标识。
 *@return 无。
*/
void liveRtspClientPause(unsigned int flag);

/*
 *liveRtspClientContinuePlay
 *继续播放当前rtsp client。
 *@param {unsigned int} flag, 当前rtsp的标识。
 *@return 无。
*/
void liveRtspClientContinuePlay(unsigned int flag);

#ifdef __cplusplus
}
#endif

#endif

