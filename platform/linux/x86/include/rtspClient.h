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
typedef enum {
    RTSP_NONE,
    RTSP_INIT,
    RTSP_READY,
    RTSP_PLAYING,
    RTSP_RECORDING
}rtspState_e;

/**
 * @brief 每个RTSP码流可以获取到的媒体参数，每个参数的含义，可以参考MM模块的定义。
 */
typedef struct
{  
    int32_t connectionAddr;     /* sdp connection address, 主机字节序 */
    mmCodec_e codec;      
    int32_t payloadType;
    int32_t bandWidth;
    mmVideoSize_t encVsize; 
    mmVideoFrameRate_e framerate;
    union{
        mmCodecH264_t h264;
    }codecParam;    
}rtspMediaParam_t;

/**
 * @brief RTSP 客户端的数据结构
 */
typedef struct
{
    SEM_ID mutexSem;    /**< @brief rtsp资源的互斥锁，保护rtsp资源处理的原子性 */
    rtspRequest_e request; /**< @brief  正在执行或者最后一次执行的REQUEST*/ 
    rtspState_e state; /**< @brief 状态 */ 
    char *uri; /**< @brief 需要操作的媒体流的URI */ 
    SEM_ID synSem; /**< @brief 用于实现阻塞调用的同步锁  */ 
    uint32_t timerId; /**< @brief 用于维持ipCamera的播放  */ 
    curlClient_t *curlClient; /**< @brief 用于实现RTSP协议的CURL client的hanlde*/ 
    int32_t serverIp; /**< @brief RTSP server的IP  */ 
    uint16_t serverRtpPort; /**< @brief RTSP session的所使用的端口  */ 
    char *session; /**< @brief RTSP session的ID  */ 
    
    char *url; /**< @brief 用于和服务器交互的URL */ 
    char *username; /**< @brief 用于认证的用户名 */ 
    char *password; /**< @brief 用于认证的密码 */ 
    char *userAgent; /**< @brief User Agent */ 
    uint16_t clientPort; /**< @brief 接收RTSP服务器发送的媒体流的端口 */ 

    rtspMediaParam_t media; /**< @brief RTSP获取的ipcamera媒体能力 */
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

/**
 * @brief 以下几个API用于设置RTSP client的一些运行参数
 * @param rtsp RTSP client的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientSetUrl(rtspClient_t *rtsp, char *url);
status_t rtspClientSetUserAgent(rtspClient_t *rtsp, char *userAgent);
status_t rtspClientSetClientPort(rtspClient_t *rtsp, uint16_t clientPort);
status_t rtspClientSetUserPasswd(rtspClient_t *rtsp, char *user, char *passwd);


/**
 * @brief 获取该RTSP client的媒体参数，阻塞函数
 * @param rtsp RTSP client的handle
 * @param media 解析后的媒体参数
 * @param reuseConn curl建立的tcp连接是否允许重用
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientGetMediaParam(rtspClient_t *rtsp, rtspMediaParam_t *media, bool_t reuseConn);

/**
 * @brief 用于初始化RTSP session
 * @param rtsp RTSP client的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientPrepare(rtspClient_t *rtsp);

/**
 * @brief 用于使能，即让RTSP server开始发送媒体流
 * @param rtsp RTSP client的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientStart(rtspClient_t *rtsp);

/**
 * @brief 用于结束，即让RTSP server停止发送媒体流
 * @param rtsp RTSP client的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t rtspClientStop(rtspClient_t *rtsp);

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


#ifdef __cplusplus
}
#endif

#endif
