/**
 * @file rtspClient.h
 * @brief 封装RTSP协议的基本命令，给应用提供更易于理解的接口。所有API为阻塞的。
 *
 *     很多定义采用了MM模块定义的数据结构。
 */
#ifndef _RTSP_CLIENT_H_
#define _RTSP_CLIENT_H_

#include "curlService.h"
#include "mmDefs.h"
#include "osaSocket.h"
#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RTSP_WAIT_RESPONSE_TIMEOUT 10*sysClkRateGet()

/**
 * @brief RTSP Client 正在执行或者最后一次执行的REQUEST
 */
typedef enum {
    RTSP_REQUEST_NONE, /* first in list */
    RTSP_REQUEST_OPTIONS,
    RTSP_REQUEST_DESCRIBE,
    RTSP_REQUEST_ANNOUNCE,
    RTSP_REQUEST_SETUP,
    RTSP_REQUEST_PLAY,
    RTSP_REQUEST_PAUSE,
    RTSP_REQUEST_TEARDOWN,
    RTSP_REQUEST_GET_PARAMETER,
    RTSP_REQUEST_SET_PARAMETER,
    RTSP_REQUEST_RECORD,
    RTSP_REQUEST_RECEIVE,
    RTSP_REQUEST_LAST /* last in list */
}rtspRequest_e;

/**
 * @brief  RTSP Client 当前的状态
 */
typedef enum 
{
    RTSP_TERMINATED = 0,
    RTSP_INIT,
    RTSP_REDIRECT,
}rtspState_e;

/**
 * @brief  RTSP Stream状态
 */
typedef enum 
{
    RTSPC_SESSION_INIT,
    RTSPC_SESSION_READY,
    RTSPC_SESSION_PLAYING,
    RTSPC_SESSION_RECORDING
}rtspClientSessionState_e;

typedef enum
{
    RTSPC_REQ_IDLE,
    RTSPC_REQ_SEND,
    RTSPC_REQ_SUCCESS,
    RTSPC_REQ_FAILED,
}rtspClientReqState_e;

typedef enum
{
    RTSP_CLIENT_WORK_NORMAL = 0,    /* transport为RTP/AVP，rtp采用udp协议 */
    RTSP_CLIENT_WORK_INTERLEAVED,   /* transport为RTP/AVP/TCP，rtp采用tcp协议 */

    RTSP_CLIENT_WORK_MODE_MAX,      /* 总是最后一个 */
}rtspClientWorkMode_e;

/**
 * @brief 每个RTSP码流可以获取到的媒体参数，每个参数的含义，可以参考MM模块的定义。
 */
typedef struct
{     
    char connectionAddr[SOCK_IP_MAX_LEN];

    uint16_t rtpPort;
    uint16_t rtcpPort;

    int32_t rtpSock;    /* 采用tcp协议传输rtp时和本地dsp rtp通信的socket */
    int32_t rtcpSock;

    uint16_t interleavedRtpChannel;
    uint16_t interleavedRtcpChannel;
    
    mmStreamType_e type;
    char *mime;
    int32_t payloadType;
    int32_t ptime;
    mmVideoSize_t encVsize; 
    mmVideoFrameRate_e framerate;

    char *fmtp;

    /* 以下是对应media的控制信息 */
    char *controlUri;       /* 媒体控制uri，每个媒体唯一一个 */
    bool_t independentUri;  /* sdp解析出完整的rtsp url则为TRUE，否则为FALSE */
    rtspRequest_e curRequest;
    rtspClientReqState_e reqState;
    uint16_t clientRtpPort;     /* client接收rtsp服务器媒体rtp的端口 */
    uint16_t clientRtcpPort;    /* client接收rtsp服务器媒体rtcp的端口 */
    char *session;
    rtspClientSessionState_e state;
    int32_t timerId;
    int32_t timeout;
}rtspMediaParam_t;


/**
 * @brief RTSP 客户端的数据结构
 */
typedef struct
{
    SEM_ID mutexSem;    /**< @brief rtsp资源的互斥锁，保护rtsp资源处理的原子性 */
    rtspRequest_e request; /**< @brief  正在执行或者最后一次执行的REQUEST*/ 
    int32_t responseCode;   /**< @brief 本次请求的响应码 */
    rtspState_e state; /**< @brief 状态 */ 
    rtspClientSessionState_e sessionState;
    char *uri; /**< @brief 需要操作的媒体流的URI */ 
    SEM_ID synSem; /**< @brief 用于实现阻塞调用的同步锁  */ 
    
    uint32_t timerId; /**< @brief 用于维持ipCamera的播放  */ 
    int32_t timeout;
    
    curlClient_t *curlClient; /**< @brief 用于实现RTSP协议的CURL client的handle*/ 
    //int32_t serverIp; /**< @brief RTSP server的IP  */ 
    //uint16_t serverRtpPort; /**< @brief RTSP session的所使用的端口  */ 
    char *session; /**< @brief RTSP session的ID  */ 
    
    char *url; /**< @brief 用于和服务器交互的URL */ 
    char *username; /**< @brief 用于认证的用户名 */ 
    char *password; /**< @brief 用于认证的密码 */ 
    char *userAgent; /**< @brief User Agent */ 
    uint16_t clientPort; /**< @brief 接收RTSP服务器发送的媒体流的端口 */ 
    uint16_t bindLocalPort; /**< @brief 建立rtsp连接所绑定/使用的本地起始端口，如果绑定失败会继续尝试其后N个端口（由CURLOPT_LOCALPORTRANGE配置） */

    bool_t supportAggregateControl; /* 支持语音+视频时是否支持aggregate control；根据两个媒体uri判断主机和端口是否一致 */
    char *aggregateControlUrl;  /* 控制所有session的url */
    char *contentBase;
    char *contentLocation;
    
    //rtspMediaParam_t media; /**< @brief RTSP获取的ipcamera媒体能力 */
    int32_t bandWidth;

    bool_t enableInterleaved;   /* 是否启用rtsp cmd和rtp数据交错传输模式 */
    bool_t rtpModeRenegotiable; /* 是否可以重新协商rtp传输协议 */
    curl_write_callback interleavedDataProcessCb;   /* interleaved模式下rtp数据的处理回调函数 */
    void *interleavedDataHandle;    /* interleaved模式下rtp数据处理回调参数 */
    bool_t interleavedRecvStart;    /* interleaved模式下接收处理是否已经开始 */
    int32_t interleavedChannel;     /* interlevaed模式下session所用channel值 */
    
    rtspMediaParam_t *audio;
    rtspMediaParam_t *video;

    char *redirectAddr; /* 重定向url地址 */
}rtspClient_t;


/**
 * @brief 创建一个RTSP client
 * @return 成功返回RTSP client的handle,失败返回NULL
 */
rtspClient_t *rtspClientNew();

/**
 * @brief 销毁一个RTSP client
 * @param rtsp 要销毁的RTSP client的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientDestroy(rtspClient_t *rtsp);

void rtspMediaParamCopy(rtspMediaParam_t *dst, rtspMediaParam_t *src);

void rtspMediaParamFree(rtspMediaParam_t *media);

/**
 * @brief 以下几个API用于设置RTSP client的一些运行参数
 * @param rtsp RTSP client的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientSetUrl(rtspClient_t *rtsp, char *url);
status_t rtspClientSetUserAgent(rtspClient_t *rtsp, char *userAgent);
status_t rtspClientSetClientPort(rtspClient_t *rtsp, mmStreamType_e type, uint16_t clientPort);
status_t rtspClientSetUserPasswd(rtspClient_t *rtsp, char *user, char *passwd);


/**
 * @brief 获取该RTSP client的媒体参数，阻塞函数
 * @param rtsp RTSP client的handle
 * @param media 解析后的媒体参数
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientGetMediaParam(rtspClient_t *rtsp, mmStreamType_e type, rtspMediaParam_t *media);

/**
 * @brief 用于初始化RTSP session
 * @param rtsp RTSP client的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientPrepare(rtspClient_t *rtsp);

/**
 * @brief 用于使能，即让RTSP server开始发送特定媒体的媒体流
 * @param rtsp RTSP client的handle
 * @param type 请求发送媒体数据的媒体类型
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientStreamPlay(rtspClient_t *rtsp, mmStreamType_e type);

/**
 * @brief 用于结束rtsp特定媒体的数据发送，即让RTSP server停止发送媒体流
 * @param rtsp RTSP client的handle
 * @param type 请求停止发送媒体数据的媒体类型
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientStreamStop(rtspClient_t *rtsp, mmStreamType_e type);

/**
 * @brief 用于使能，即让RTSP server开始发送所有支持的媒体流
 * @param rtsp RTSP client的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientStreamPlayAll(rtspClient_t *rtsp);

/**
 * @brief 用于结束所有rtsp支持的媒体流，即让RTSP server停止发送媒体流
 * @param rtsp RTSP client的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientStreamStopAll(rtspClient_t *rtsp);

void rtspClientWorkModeSet(rtspClientWorkMode_e mode);

/**
 * @brief rtsp client功能初始化，需要产品在应用初始化时调用一次
 * @param 无
 * @return 无
 */
void rtspClientInit();

/**
 * @brief rtsp client功能销毁，需要产品在应用结束时调用一次
 * @param 无
 * @return 无
 */
void rtspClientUninit();

status_t rtspClientGetCapability(rtspClient_t *rtsp, bool_t reuseConn);
status_t rtspClientStreamPrepare(rtspClient_t *rtsp, mmStreamType_e type);
void rtspMediaParamResouceRls(rtspMediaParam_t *media);
void rtspClientSetServerIp(rtspClient_t *rtsp, char *ip);
#ifdef __cplusplus
}
#endif

#endif
