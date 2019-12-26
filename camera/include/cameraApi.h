/**
 * @file  cameraApi.h
 * @brief camera提供的API
 * @author Tom 2019-07-26
 */

#ifndef _CAMERA_API_H_
#define _CAMERA_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CAMERA_CONFIG_EXPOSURE_GAIN_MAX      100

/*视频编码格式*/
typedef enum
{
    IM_VIDEO_CODEC_MPEG4 = 1,
    IM_VIDEO_CODEC_H264 = 2,
    IM_VIDEO_CODEC_JPEG = 3,
    IM_VIDEO_CODEC_H265 = 4,
        
}imVideoCodecType_e;

/*编码级别*/
typedef enum
{
    IM_VIDEO_H264_BASELINE = 66, /*BaseLine*/
    IM_VIDEO_H264_EXTENDED = 77, /*Extended*/
    
    IM_VIDEO_H264_PROFILE_MAX,
}imVideoH264Profile_e;

/**
 * @brief 视频编码比特率，单位为bps
 */
typedef enum
{
    IM_VIDEO_BIT_RATE_10_KBPS   = 10000,
    IM_VIDEO_BIT_RATE_64_KBPS   = 64000,
    IM_VIDEO_BIT_RATE_192_KBPS  = 192000,
    IM_VIDEO_BIT_RATE_256_KBPS  = 256000,
    IM_VIDEO_BIT_RATE_384_KBPS  = 384000,
    IM_VIDEO_BIT_RATE_512_KBPS  = 512000,
    IM_VIDEO_BIT_RATE_768_KBPS  = 768000,
    IM_VIDEO_BIT_RATE_1_MBPS  = 1000000,
    IM_VIDEO_BIT_RATE_1_6_MBPS  = 1600000,
    IM_VIDEO_BIT_RATE_2_MBPS  = 2000000,
    IM_VIDEO_BIT_RATE_3_MBPS  = 3000000,
    IM_VIDEO_BIT_RATE_4_MBPS  = 4000000,
    IM_VIDEO_BIT_RATE_5_MBPS  = 5000000,
    IM_VIDEO_BIT_RATE_6_MBPS  = 6000000,
    IM_VIDEO_BIT_RATE_8_MBPS  = 8000000,
    IM_VIDEO_BIT_RATE_10_MBPS  = 10000000,
    IM_VIDEO_BIT_RATE_12_MBPS  = 12000000,
    IM_VIDEO_BIT_RATE_14_MBPS  = 14000000,
    
    IM_VIDEO_BIT_RATE_MAX,
}imVideoBitRate_e;

/**
 * @brief 视频编码帧速率
 */
typedef enum
{
    IM_VIDEO_FRAME_RATE_5_FPS     = 5,
    IM_VIDEO_FRAME_RATE_10_FPS    = 10,
    IM_VIDEO_FRAME_RATE_15_FPS    = 15,
    IM_VIDEO_FRAME_RATE_20_FPS    = 20,
    IM_VIDEO_FRAME_RATE_24_FPS    = 24,
    IM_VIDEO_FRAME_RATE_25_FPS    = 25,
    IM_VIDEO_FRAME_RATE_30_FPS    = 30,
    
    IM_VIDEO_FRAME_RATE_MAX,
}imVideoFrameRate_e;

/**
 * @brief 视频编码分辨率
 */
typedef enum
{
   IM_VIDEO_RESOLUTION_INVALID = -1,
   IM_VIDEO_RESOLUTION_SQCIF,          /*128*96*/
   IM_VIDEO_RESOLUTION_QCIF,           /*172*144*/
   IM_VIDEO_RESOLUTION_QVGA,           /*320*240*/
   IM_VIDEO_RESOLUTION_CIF,            /*352*288*/
   IM_VIDEO_RESOLUTION_VGA,            /*640*480*/
   IM_VIDEO_RESOLUTION_4CIF,           /*704*576*/
   IM_VIDEO_RESOLUTION_720P,           /*1280*720*/
   IM_VIDEO_RESOLUTION_1080P,          /*1920*1080*/

   /* This must be last. */
   IM_VIDEO_RESOLUTION_MAX
}imVideoResolution_e;

/**
 * @brief camera上报给应用层的event名字定义
 */
#define IM_VIDEO_IRCUT_DAYNIGHT_STATE   "IM_VIDEO_IRCUT_DAYNIGHT_STATE"

/**
 * @brief 码流类型
 */
typedef enum {
    IM_VIDEO_NONE_STREAM,
    IM_VIDEO_MAIN_STREAM = 1,
    IM_VIDEO_SUB_STREAM,
    IM_MAX_VIDEO_STREAM_ID
    
}imVideoStreamID_e;

/**
 * @brief enc info
 */
typedef struct
{
    int32_t width;
    int32_t height;
    int32_t fps;
    int32_t bitrate;
    int32_t encType;
    int32_t profile;
    int32_t iFrameIntterval;

}videoConfInfo_t;

typedef struct
{
    int32_t         type;
    unsigned int    length;
    unsigned char*  start;
    
}cameraStreamNalu_t;

typedef struct
{
    unsigned int   chan;
    unsigned char* start;
    int32_t        frame_type;
    unsigned int   length;
    unsigned long long  time_stamp;
    unsigned int        nalu_cnt;
    cameraStreamNalu_t  nalu[20];
    int32_t ref;
    
}cameraH264StreamInfo_t;

/**
 * @brief IR-CUR控制的GPIO的状态定义
 */
typedef enum
{
    IM_VIDEO_IRCUT_STATE_NIGHT = 0,    /**< IRCUT夜晚模式*/
    IM_VIDEO_IRCUT_STATE_DAY = 1,   /**< IRCUT白天模式*/

}cameraIrcutStatus_e;

/**
 * @brief osd info
 */
typedef struct
{
    int32_t colour;
    int32_t alpha;
    int32_t timeMode;
    int32_t textMode;
    int32_t timePosition;
    int32_t textPosition;
    int32_t weekDisplay;
    int32_t timeNorm;
    int32_t osdFont;
    int32_t timeFormat;
    char testInfo[CAMERA_CONFIG_EXPOSURE_GAIN_MAX];   /*osd文本内容*/
    
}OsdConfInfo_t;

status_t cameraModuleInit();
status_t cameraModuleUnInit();

/*******************回调接口，函数指针声明**********************************/
typedef status_t (*vSotCameraWhiteBalanceSetCb)(int32_t mode);
typedef status_t (*vSotCameraExposureSetCb)(int32_t mode, int32_t time, int32_t gain);
typedef status_t (*vSotCameraBrightnessSetCb)(int32_t BrightnessValue);
typedef status_t (*vSotCameraContrastSetCb)(int32_t mode, int32_t ContrastValue);
typedef status_t (*vSotCameraSaturationSetCb)(int32_t mode, int32_t SaturationValue);
typedef status_t (*vSotCameraSharpnessSetCb)(int32_t mode, int32_t SharpnessValue);
typedef status_t (*vSotCameraMirrorAndRotateSetCb)(int32_t MirrorValue, int32_t RotateValue);
typedef status_t (*vSotCameraIrcutDaynightSetCb)(cameraIrcutStatus_e state);

typedef status_t (*vSotCameraParamInitCb)();
typedef status_t (*vSotCameraParamUnInitCb)();
typedef int32_t (*vSotCameraMaxChannelGetCb)();
typedef int32_t (*vSotCameraAvailableChannelGetCb)();
typedef status_t (*vSotCameraDefaultVideoCapabilityGetCb)(int32_t chan, videoConfInfo_t *conf);
typedef status_t (*vSotCameraVideoStartCb)(int32_t chan, videoConfInfo_t *conf);
typedef status_t (*vSotCameraVideoStopCb)(int32_t chan);
typedef status_t (*vSotCameraVideoH264StreamGetCb)(int32_t chan, cameraH264StreamInfo_t *stream, int32_t index);
typedef status_t (*vSotCameraVideoH264StreamWithBlockGetCb)(int32_t chan, cameraH264StreamInfo_t *stream, int32_t index);
typedef status_t (*vSotCameraVideoStreamReleaseCb)(int32_t chan, int32_t index);
typedef status_t (*vSotCameraVideoRequestIDR)();

typedef status_t (*vSotCameraOsdParamSetCb)(OsdConfInfo_t *osdConf);
typedef status_t (*vSotCameraVideostreamParamSetCb)(int32_t chan, videoConfInfo_t *arguments);


/**
* @brief I10Vcamera注册给VSOT平台camera的回调接口函数数据结构
* 
*/
typedef struct 
{
    vSotCameraWhiteBalanceSetCb onCameraWhiteBalanceModeSet;
    vSotCameraExposureSetCb onCameraExposureModeSet;

    vSotCameraBrightnessSetCb onCameraBrightnessModeSet;
    vSotCameraContrastSetCb onCameraContrastModeSet;
    vSotCameraSaturationSetCb onCameraSaturationModeSet;
    vSotCameraSharpnessSetCb onCameraSharpnessModeSet;
    vSotCameraMirrorAndRotateSetCb onCameraMirrorAndRotateModeSet;
    vSotCameraIrcutDaynightSetCb onCameraIrcutDaynightSet;


    vSotCameraParamInitCb onCameraParamInitCb;
    vSotCameraParamUnInitCb onCameraParamUnInitCb;
    vSotCameraMaxChannelGetCb onCameraMaxChannelGetCb;
    vSotCameraAvailableChannelGetCb onCameraAvailableChannelGetCb;
    vSotCameraDefaultVideoCapabilityGetCb onDefaultVideoCapabilityGetCb;
    vSotCameraVideoStartCb onCameraVideoStartCb;
    vSotCameraVideoStopCb onCameraVideoStopCb;
    vSotCameraVideoH264StreamGetCb onCameraH264StreamGetCb;
    vSotCameraVideoH264StreamWithBlockGetCb onCameraH264StreamWithBlockGetCb;
    vSotCameraVideoStreamReleaseCb onCameraStreamReleaseCb;
    vSotCameraVideoRequestIDR onVideoRequestIDRCb;

    vSotCameraOsdParamSetCb onCameraOsdParamSetCb;
    vSotCameraVideostreamParamSetCb onCamerastreamParamSetCb;
        
}cameraCbRegistry_t;

/**
 * @brief 产品注册回调给camera，camera后续的请求通过此回调通知产品执行特定指令
 * @param cb 产品处理camera指令的回调函数
 * @return OK/ERROR 成功/失败
 */
int32_t cameraDevCbRegister(cameraCbRegistry_t *CamCbRegistry);

/**
 * @brief 设置摄像头镜像和反转
 * @param devId 摄像头的编号，从0开始
 * @param MirrorValue
 * @param RotateValue
 * @return OK/ERROR
 */
status_t cameraMirrorAndRotateInternalSet(int32_t devId, int32_t MirrorValue, int32_t RotateValue);

/**
 * @brief 设置摄像头锐度
 * @param devId 摄像头的编号，从0开始
 * @param mode 模式
 * @param value 值
 * @return OK/ERROR
 */
status_t cameraSharpnessInternalSet(int32_t devId, int32_t mode, int32_t value);

/**
 * @brief 设置摄像头饱和度
 * @param devId 摄像头的编号，从0开始
 * @param mode 模式
 * @param value 值
 * @return OK/ERROR
 */
status_t cameraSaturationInternalSet(int32_t devId, int32_t mode, int32_t value);

/**
 * @brief 设置摄像头对比度
 * @param devId 摄像头的编号，从0开始
 * @param mode 模式
 * @param value 值
 * @return OK/ERROR
 */
status_t cameraContrastInternalSet(int32_t devId, int32_t mode, int32_t value);

/**
 * @brief 设置摄像头亮度
 * @param devId 摄像头的编号，从0开始
 * @param value 值
 * @return OK/ERROR
 */
status_t cameraBrightnessInternalSet(int32_t devId, int32_t value);

/**
 * @brief 设置摄像头曝光
 * @param devId 摄像头的编号，从0开始
 * @param mode 模式
 * @return OK/ERROR
 */
status_t cameraExposureInternalSet(int32_t devId, int32_t mode, int32_t time,int32_t gain);

/**
 * @brief 设置摄像头白平衡
 * @param devId 摄像头的编号，从0开始
 * @param mode 模式
 * @return OK/ERROR
 */
status_t cameraWhiteBanInternalSet(int32_t devId, int32_t mode);

/**
 * @brief 强制I帧
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @return OK/ERROR
 */
status_t cameraVideoRequestIFrame(int32_t devId, int32_t chan);

/**
 * @brief 阻塞获取stream数据
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @return OK/ERROR
 */
status_t cameraH264StreamGetWithBlock(int32_t devId, int32_t chan, cameraH264StreamInfo_t *stream, int32_t index);

/**
 * @brief 非阻塞获取stream数据
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @return OK/ERROR
 */
status_t cameraH264StreamGet(int32_t devId, int32_t chan, cameraH264StreamInfo_t *stream, int32_t index);

/**
 * @brief 释放获取的stream数据地址
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @return OK/ERROR
 */
status_t cameraVideoStreamRelease(int32_t devId, int32_t chan, int32_t index);

/**
 * @brief 启动视频捕获处理
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @param conf video分辨率等配置信息，传NULL表示用默认值
 * @return OK/ERROR
 */
status_t cameraVideoStart(int32_t devId, int32_t chan, videoConfInfo_t *conf);

/**
 * @brief 停止视频捕获处理
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @return OK/ERROR
 */
status_t cameraVideoStop(int32_t devId, int32_t chan);

/**
 * @brief 获取可用的通道号
 * @param devId 摄像头的编号，从0开始
 * @return 返回可用的通道chan，从0开始，-1表示没有可用的通道
 */
int32_t cameraAvailableChannelGet(int32_t devId);

/**
 * @brief 获取通道能力集
 * @param devId 摄像头的编号，从0开始
 * @return 返回camera设备支持的通道个数
 */
int32_t cameraMaxChannelGet(int32_t devId);

/**
 * @brief 设置osd相关的参数
 * @param devId 摄像头的编号，从0开始
 * @param osdConf osd相关配置的结构体
 * @return OK/ERROR
 */
status_t cameraOsdConfigSet(int32_t devId, OsdConfInfo_t *osdConf);

/**
 * @brief 获取指定通道的视频配置
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @param conf 保存获取到的video 编解码等配置
 * @return OK/ERROR
 */
status_t cameraDefaultVideoCapabilityGet(int32_t devId, int32_t chan, videoConfInfo_t *conf);

/**
 * @brief 设置指定通道的视频配置
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @param conf 存有videostream配置 fps bitrate 等
 * @return OK/ERROR
 */
status_t cameraVideostreamParamsSet(int32_t devId, int32_t chan, videoConfInfo_t *conf);

#ifdef __cplusplus
 }
#endif
 
#endif
