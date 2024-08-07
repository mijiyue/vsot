/**
 * @file ipCamera.h
 * @brief 声明对IP camera的基本控制接口
 *
*******************************************************************************
我们的SIP设备外挂 RTSP IP CAMERA 规格，适用产品：
  - 可视门禁产品
  - X3 彩屏
  - 网关
 
话机和网关的用法:
对于话机和网关等产品的实现，做主叫，被叫时候，都可以不携带 Video 信息， 
当通话建立后，收到远端的DTMF 控制，启动RTSP 获得IP 摄像头的SDP 参数，
主动发送Revite携带 Video 信息来和远端重新协商SDP，协商成功后，用RTSP和
IP CAMERA 创建视频流，并发送给远端。
 
门禁的用法:
做主叫时候，携带视频 SDP 和远端协商，媒体流创建成功，用RTSP方法获得视频流送给远端。

现有IP CAMERA 的用法: 
不同能力的H264 通过不同 URL 来访问， SDP 里面关于 H264 的能力描述会不同。
一般是 LEVEL 这些参数不一样。

模块划分:
    - rtspClient RTSP 的客户端程序，基于Curl 实现标准的Rtsp客户端，可用RTSP 方法获得信息。提供API
    - rtpRelay   rtp倒手程序
    - ipCamera   IP Camera 模块，可以挂接到目前Platform 2.0 产品里。
                 依赖rtspClient 和 rtpRelay 模块实现 IP Camera 功能。
ipCamera 的功能:
    - 可以创建多个ipCamera实例
    - 可以提供自己的Video Media 描述， 在协商时候用.
    - 一个实例，可以有多个不同的 Video Stream 能力
    - 一个实例，一个时刻向外只提供一个 Video Stream 流
    - 可以按照协商结果启动自己的 Video Media Stream ，选择能力小于等于远端的
    - 可以关闭Video Media Stream
    - 在配置文件保存IP CAMERA 的MEDIA 描述，取过一次，总是存在
*/

/*
视频功能扩充在DSP里，参考D系列代码，完善平台对视频的支持。
 
一、门禁用挂一个固定摄像头
1. 摄像头配置
ipCameraNew
ipCameraAddUrl(主码流URL) 高清
ipCameraAddUrl(子码流URL) 低清
 
2. 扩展 DSP 功能，调用
ipCameraMediaGet
 
获得视频能力，去扩展DSP 能力。 如果不能获得，camera->entry 的sdp 为空，
下次调用时候还是会继续获得。
 
3. 启动和停止视频
ipCameraStreamSet
ipCameraStreamStart
ipCameraStreamStop
 
二、 话机用挂多个摄像头
1. 初始化
ipCameraNew
ipCameraAddUrl(主码流URL) 高清
ipCameraAddUrl(子码流URL) 低清
 
2. 收到DTMF
ipCameraMediaGet
 
3. 启动和停止视频
ipCameraStreamSet
ipCameraStreamStart
ipCameraStreamStop
*******************************************************************************
 */ 
#ifndef _IP_CAMERA_H_
#define _IP_CAMERA_H_

#include "mmDefs.h"

#include "mmRtpRelay.h"
#include "rtspClient.h"
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "ulist.h"
#ifdef __cplusplus
extern "C" {
#endif

#if 0
/**
 * @brief 一个IP Camera可以配置的URL的最大数量
 */
#define IP_CAMERA_URL_NUM_MAX 4
/**
 * @brief IP camera 名称的最大长度
 */
#define IP_CAMERA_NAME_LEN_MAX 20
#endif

typedef int32_t ipCameraStreamId_t;

#if 0
/**
 * @brief 用于管理一个IP camera，需要提供的配置参数
 */
typedef struct {
    char name[IP_CAMERA_NAME_LEN_MAX]; /**< @brief 用于标识该IP camera的名称，不能为空 */
    char url[IP_CAMERA_URL_NUM_MAX][URL_LEN_MAX]; /**< @brief 该IP Camera提供的可以访问的URL的数量 */
    int32_t simStreamNum; /**< @brief 该IP camera可以支持同时访问的stream流的最大数量 */
    char username[USERNAME_LEN_MAX]; /**< @brief 用于认证的用户名，可以为空 */ 
    char password[PASSWORD_LEN_MAX]; /**< @brief 用于认证的密码，可以为空 */ 
    char userAgent[USER_AGENT_LEN_MAX]; /**< @brief User Agent，可以为空 */ 
}ipCameraConfig_t;
#endif

typedef mmRtpRelay_t *(*ipCameraRtpRelayGenerateFuncPtr)(uint16_t relayBindPort, const char *sourceIp, uint16_t sourcePort, const mmStreamParam_t *param);
typedef status_t (*ipCameraRtpRelayUpdateFuncPtr)(mmRtpRelay_t *oldRelay, uint16_t relayBindPort, const char *sourceIp, uint16_t sourcePort, const mmStreamParam_t *param);

/**
 * @brief IP camera的能力级参数，可以参考mmDspParam_t的注释描述
 */
typedef struct {

    int32_t videoStreamNumMax;
    int32_t supportedVideoCodecNum;
    bool_t supportedCodec[MM_MAX_CODECS];
    bool_t supportedVideoResolution[MM_VIDEO_RESOLUTION_MAX];
    int32_t bandWidthMax;
    mmVideoFrameRate_e framerateMax;
    mmCodecH264_t h264Max;
    mmCodecH265_t h265Max;
}ipCameraCapability_t;

typedef struct
{
    mmCodec_e codec;
    mmVideoResolution_e resolution;
    int32_t bandWidthMax;
    mmVideoFrameRate_e framerateMax;
    
    union
    {
        mmCodecH264_t h264;
        mmCodecH265_t h265;
    }codecParam;
}ipCameraStreamParam_t;


/**
 * @brief IP camera可支持的访问码流描述
 */
typedef struct
{
    char *url; /**< @brief 用来访问IP camera的一个stream */
    //rtspMediaParam_t *param; /**< @brief 通过url获取到的该stream的媒体参数 */
    ipCameraStreamParam_t *streamParam;
}ipCameraEntry_t;

/**
 * @brief 用来从IP camera获取RTP，发送到目的端
 */
typedef struct
{   
    int32_t id; /**< @brief stream的ID,通过utils的uIdManager得到 */
    ipCameraEntry_t *entry; /**< @brief 该stream启动时，所用的ip camera的entry */
    rtspClient_t *rtsp; /**< @brief 该stream创建的rtsp client */
    mmRtpRelay_t *relay; /**< @brief 该stream创建的rtp relay，用来中转IP camera的RTP包 */
    
}ipCameraStream_t;


/**
 * @brief 一个IP camera的所有相关参数描述
 */
typedef struct
{
    char *name; /**< @brief 用于标识该IP camera的名称，不能为空 */
    char *username; /**< @brief 用于认证的用户名，可以为空 */ 
    char *password; /**< @brief 用于认证的密码，可以为空 */ 
    char *userAgent; /**< @brief User Agent，可以为空 */ 
    int32_t simStreamNum; /**< @brief 能同时支持的码流的数量，不能为0 */
    mmRtpRelayPortGetCb portGetCb; /**< @brief 动态获取端口的回调函数 */
    ulist_t *entries; /**< @brief 支持的不同的url，及该url相关的参数 */
    ipCameraCapability_t *cap; /**< @brief 根据所有entry的参数，组合出的能力级参数 */
    ulist_t *stream; /**< @brief 创建的所有的码流 ipCameraStream_t*/
    ipCameraRtpRelayGenerateFuncPtr rtpRelayGenerateCb;
    ipCameraRtpRelayUpdateFuncPtr rtpRelayUpdateCb;
}ipCamera_t;
 
/**
 * @brief 创建一个IP Camera
 * @param name 该IP Camera的名称标识，不能为空
 * @param simStreamNum 该IP camera支持的并发访问的最大数量，不能为0
 * @return 成功返回所创建的IP Camera的handle,失败返回ERROR
 */
ipCamera_t *ipCameraNew(const char *name);

/**
 * @brief 销毁一个IP Camera
 * @param camera 要销毁的IP Camera的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraDestroy(ipCamera_t *camera);

/**
 * @brief 以下几个API，用于设置IP camera的一些参数
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraAddUrl(ipCamera_t *camera, const char *url, const ipCameraStreamParam_t *param);
status_t ipCameraDeleteUrl(ipCamera_t *camera, const char *url);
status_t ipCameraSetPortGetCb(ipCamera_t *camera, mmRtpRelayPortGetCb portGetCb);
status_t ipCameraSetUserAgent(ipCamera_t *camera, const char *userAgent);
status_t ipCameraSetUserPasswd(ipCamera_t *camera, const char *user, const char *passwd);
 
/**
 * @brief 销毁一个RTSP client
 * @param rtsp 要销毁的RTSP client的handle
 * @return 成功返回OK,失败返回ERROR
 */
ipCameraCapability_t *ipCameraCapabilityGet(ipCamera_t *camera);

/**
 * @brief 在指定的IP camera上创建一个stream
 * @param camera IP camera的handle
 * @param param 需要创建的stream的参数
 * @return 成功返回所创建爱的stream的ID,失败返回ERROR
 */ 
ipCameraStreamId_t ipCameraStreamCreate(ipCamera_t *camera, const mmStreamParam_t *param); 


/**
 * @brief 在指定的IP camera上，使能一个stream流的发送
 * @param camera IP camera的handle
 * @param streamId 要使能的stream的ID
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraStreamStart(ipCamera_t *camera, ipCameraStreamId_t streamId);
#if 0
/**
 * @brief 在指定的IP camera上，停止一个stream流的发送
 * @param camera IP camera的handle
 * @param streamId 要停止的stream的ID
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraStreamStop(ipCamera_t *camera, ipCameraStreamId_t streamId);
#endif

/**
 * @brief 在指定的IP camera上，预使能一个stream流的发送
 * @param camera IP camera的handle
 * @param streamId 要使能的stream的ID
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraStreamPreStart(ipCamera_t *camera, ipCameraStreamId_t streamId);

/**
 * @brief 在指定的IP camera上，将预使能的一个stream流得到发送
 * @param camera IP camera的handle
 * @param streamId 要使能的stream的ID
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraStreamPlay(ipCamera_t *camera, ipCameraStreamId_t streamId);

/**
 * @brief 销毁指定IP CAMERA上的一个stream
 * @param camera IP camera的handle
 * @param streamId 要销毁的Stream的ID
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraStreamDestroy(ipCamera_t *camera, ipCameraStreamId_t streamId);

/**
 * @brief 修改指定IP CAMERA上的某个stream的参数
 * @param camera IP camera的handle
 * @param streamId 要修改参数的Stream的ID
 * @param param 新的参数
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraStreamModify(ipCamera_t *camera, ipCameraStreamId_t streamId, const mmStreamParam_t *param);

/**
 * @brief 获得stream 的relay 信息
 * @param camera IP camera的handle
 * @param streamId 要使能的stream的ID
 * @return 成功返回stream 的relay 指针,失败返回NULL
 */
mmRtpRelay_t *ipCameraStreamRelayGet(ipCamera_t *camera, ipCameraStreamId_t streamId);

/**
 * @brief 获得stream 的sps 信息
 * @param camera IP camera的handle
 * @param streamId 要使能的stream的ID
 * @param sps 获取sps内容指针
 * @return 成功返回sps大小 ,失败返回0
 */
int32_t ipCameraStreamSpsGet(ipCamera_t *camera, ipCameraStreamId_t streamId, char *sps);

/**
 * @brief 获得stream 的pps 信息
 * @param camera IP camera的handle
 * @param streamId 要使能的stream的ID
 * @param pps 获取pps内容指针
 * @return 成功返回pps大小 ,失败返回0
 */
int32_t ipCameraStreamPpsGet(ipCamera_t *camera, ipCameraStreamId_t streamId, char *pps);


#ifdef __cplusplus
}
#endif

#endif
