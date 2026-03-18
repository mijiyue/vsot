/**
 * @file  cameraApi.h
 * @brief camera提供的API
 * @author Tom 2019-07-26
 */

#ifndef _CAMERA_API_H_
#define _CAMERA_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "mmVideoTypes.h"
#include "mtApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CAMERA_CONFIG_EXPOSURE_GAIN_MAX      100
#define CAMERA_CAPABILITY_MAX  10
#define FACE_STRING_MAX_LEN         100

/**
 * @brief ipcamera power ctrl
 */
typedef void (*ipcPowerCtrlCb)(bool_t);

/**
 * @brief ipcamera network ctrl
 */
typedef void (*ipcLanModeCtrlCb)(int32_t);

typedef enum
{
    IPC_STATUS_NONE,
    IPC_STATUS_INITIALIZING,
    IPC_STATUS_REBOOTING,
    IPC_STATUS_CONNECT_FAIL,
    IPC_STATUS_CONNECT_SUCCESS,
    IPC_STATUS_MAX,
}localIpcStatus_e;

/**
* @brief 注册给ipcamera的回调接口函数数据结构
* 
*/
typedef struct 
{
    ipcPowerCtrlCb ipcPowerCtrl;
    ipcLanModeCtrlCb ipcLanModeCtrl;
}ipcCtrlCbRegistry_t;


typedef enum {
    CAMERA_LOCAL,
    CAMERA_EXTERNAL,
}cameraType_e;

/**
 * @brief 抓拍的存储方式
 */
typedef enum
{
    CAPTURE_SAVE_SERVER = 0,
    CAPTURE_SAVE_SD,
    CAPTURE_SAVE_BOTH,
}captureSaveMode_e;

/**
 * @brief 抓拍上传服务器类型
 */
typedef enum
{
    CAPTURE_SERVER_COMMON = 0,
    CAPTURE_SERVER_FCMS,
}captureServerType_e;

/**
 * @brief 抓拍的触发条件
 */
typedef enum
{
    CAPTURE_TRIGGER_BY_NONE = 0,
    CAPTURE_TRIGGER_BY_INPUT,
    CAPTURE_TRIGGER_BY_CALL,
    CAPTURE_TRIGGER_BY_HTTPAPI,
    CAPTURE_TRIGGER_BY_VMD,    
    CAPTURE_TRIGGER_BY_RELAY,
    CAPTURE_TRIGGER_BY_KEYWORD,
    CAPTURE_TRIGGER_BY_HUMANOID,
}captureTriggerMode_e;

/*视频编码格式*/
typedef enum
{
    IM_VIDEO_CODEC_JPEG = 0,
    IM_VIDEO_CODEC_MPEG4 = 1,
    IM_VIDEO_CODEC_H264 = 2,
    IM_VIDEO_CODEC_H265 = 4,
    
}imVideoCodecType_e;

/**
 * @brief 视频码率控制
 */
typedef enum
{
   IM_VIDEO_BITRATE_CONTROL_VBR,
   IM_VIDEO_BITRATE_CONTROL_CBR,

   IM_VIDEO_BITRATE_CONTROL_MAX,
}imVideoBitrateControl_e;

/**
 * @brief camera上报给应用层的event名字定义
 */
#define IM_VIDEO_IRCUT_DAYNIGHT_STATE   "IM_VIDEO_IRCUT_DAYNIGHT_STATE"

typedef enum
{
   IM_VIDEO_SOURCE_CALL,        /*通话*/
   IM_VIDEO_SOURCE_PREVIEW_RTSP,        /*rtsp*/
   IM_VIDEO_SOURCE_PREVIEW_MJPEG,   /*浏览器 mjpeg*/
   IM_VIDEO_SOURCE_CAPTURE,     /*抓拍*/
}imVideoSource_e;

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
    int32_t bitrateControl;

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
    IM_VIDEO_IRCUT_STATE_SYNC = 2,  /**< IRCUT同步模式*/

}cameraIrcutStatus_e;

/**
 * @brief daynight mode
 */
typedef enum
{
    IM_DAY_NIGHT_STATUS_UNAVALIABLE = -1,  /*初始状态*/
    IM_DAY_NIGHT_STATUS_DAY = 0,      /*白天*/
    IM_DAY_NIGHT_STATUS_NIGHT = 1,    /*晚上*/

}cameraDayNightStatus_e;

/**
 * @brief daynight mode
 */
typedef enum
{
    IM_DAY_NIGHT_MODE_DAY = 0,      /*白天*/
    IM_DAY_NIGHT_MODE_NIGHT = 1,    /*晚上*/
    IM_DAY_NIGHT_MODE_AUTO = 2,     /*自动*/

}cameraDayNightMode_e;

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

typedef struct
{
    int32_t qualityRangeMin;
    int32_t qualityRangeMax;
    int32_t govLengthRangeMin;
    int32_t govLengthRangeMax;
    int32_t frameRateRangeMin;
    int32_t frameRateRangeMax;
    int32_t encodingIntervalMin;
    int32_t encodingIntervalMax;
    int32_t sizeProfile; /*profiles 数组的大小*/
    int32_t profiles[CAMERA_CAPABILITY_MAX];
    int32_t sizeResolution;  /*resolutions数组的大小*/
    int32_t resolutions[CAMERA_CAPABILITY_MAX];

}cameraH264StreamOptions_t;

typedef struct
{
    imVideoCodecType_e codec;
    union
    {
        cameraH264StreamOptions_t h264Opt;
    }u;
    
}cameraStreamConfigOptions_t;

/*活体检测级别和人脸对比*/
typedef enum
{
    TURN_OFF_LIVE_DETECTION=0,         //关活检
    GENERAL_LEVEL_LIVE_DETECTION,      //一般
    HIHNEST_LEVEL_LIVE_DETECTION       //最高
}detectionAndCompareType_e;
/*识别模式*/
typedef enum
{
    IDENTIFIED_MODE_SINGLETON=1, //单人模式
    IDENTIFIED_MODE_PAIR, //双人模式
}identifiedModeType_e;
/*图片质量*/
typedef enum
{
    PICTURE_QUALITY_MIN=1,         //最低
    PICTURE_QUALITY_MAX=100,      //最高
}pictureQualityValue_e;

/*
 * @brief faceSettingConfig配置模块数据结构
 */
typedef struct 
{
    detectionAndCompareType_e motionDetection;//活体检测级别
    detectionAndCompareType_e faceCompare;    //人脸对比
    int32_t maxRecognitionAngle;              //最大人脸识别角度
    int32_t minIdentifiedWidth;           //最小识别宽度
    int32_t maxIdentifiedWidth;           //最大识别宽度
    int32_t wakeUpWidth;                  //唤醒宽度
    char captureArea[FACE_STRING_MAX_LEN];//捕获区域设置
    int32_t faceTracking;                //人脸跟踪
    int32_t displayResults;              //结果显示
    int32_t identifiedInterval;           //重复识别间隔
    int32_t failedRepeatedTimes;          //失败识别重复次数
    int32_t passesTimes;                  //对比通过次数
    int32_t failureTimes;                 //对比失败次数
    identifiedModeType_e identifiedMode;  //识别模式
    int32_t witnessCheck;                 //人证核验
    int32_t scenePictureQuality;          //场景图质量
    int32_t capturePictureQuality;        //抓拍图质量
    int32_t facePictureDisplayMode;       //人脸图片显示模式
}faceSettingConfig_t;
/*人脸设置配置模块 end*/

status_t cameraModuleInit();
status_t cameraModuleUnInit();

/*******************回调接口，函数指针声明**********************************/
typedef status_t (*vSotCameraWhiteBalanceSetCb)(int32_t mode);
typedef status_t (*vSotCameraExposureSetCb)(int32_t mode, int32_t time, int32_t gain);
typedef status_t (*vSotCameraBrightnessSetCb)(int32_t BrightnessValue);
typedef status_t (*vSotCameraBrightnessConfigSetCb)(int32_t mode, int32_t BrightnessValue);
typedef status_t (*vSotCameraHdrEnableSetCb)(int32_t hdrEnable);
typedef status_t (*vSotCameraLdcEnableSetCb)(int32_t ldcEnable);
typedef status_t (*vSotCameraContrastSetCb)(int32_t mode, int32_t ContrastValue);
typedef status_t (*vSotCameraSaturationSetCb)(int32_t mode, int32_t SaturationValue);
typedef status_t (*vSotCameraSharpnessSetCb)(int32_t mode, int32_t SharpnessValue);
typedef status_t (*vSotCameraMirrorAndRotateSetCb)(int32_t MirrorValue, int32_t RotateValue);
typedef status_t (*vSotCameraIrcutSetCb)(int32_t ircutMode);
typedef status_t (*vSotCameraWideDynamicSetCb)(int32_t dayMode, int32_t wdMode);
typedef status_t (*vSotCameraDaynightSetCb)(int32_t dayMode, int32_t wdMode);
typedef status_t (*vSotCameraWideRangeSetCb)(int32_t mode, int32_t WideDynamicValue);
typedef status_t (*vSotCameraFillLightStateSetCb)(int32_t state);

typedef status_t (*vSotCameraParamInitCb)();
typedef status_t (*vSotCameraParamUnInitCb)();
typedef int32_t (*vSotCameraMaxChannelGetCb)();
typedef int32_t (*vSotCameraAvailableChannelGetCb)();
typedef status_t (*vSotCameraDefaultVideoCapabilityGetCb)(int32_t chan, videoConfInfo_t *conf);
typedef status_t (*vSotCameraVideoStartCb)(int32_t chan, videoConfInfo_t *conf, imVideoSource_e source);
typedef status_t (*vSotCameraVideoStopCb)(int32_t chan, int32_t handle);
typedef status_t (*vSotCameraVideoH264StreamGetCb)(int32_t chan, cameraH264StreamInfo_t *stream, int32_t index, int32_t handle);
typedef status_t (*vSotCameraVideoH264StreamWithBlockGetCb)(int32_t chan, cameraH264StreamInfo_t *stream, int32_t index, int32_t handle);
typedef status_t (*vSotCameraVideoStreamReleaseCb)(int32_t chan, int32_t index);
typedef status_t (*vSotCameraVideoRequestIDR)();
typedef int32_t (*vSotCameraVideoMjpegStreamGetCb)(char *path, cameraH264StreamInfo_t *stream, int32_t handle);
typedef status_t (*vSotCameraOsdParamSetCb)(OsdConfInfo_t *osdConf);
typedef status_t (*vSotCameraCapParamSetCb)(void);
typedef status_t (*vSotCameraVideostreamParamSetCb)(int32_t chan, videoConfInfo_t *arguments);
typedef status_t (*vSotCameraStreamOptionGetCb)(int32_t chan, cameraStreamConfigOptions_t *param);
typedef status_t (*vSotFaceConfigSetCb)(faceSettingConfig_t *param);
typedef status_t (*vSotCameraCaptureDataSaveLocalCb)(char *buffer, int32_t totalLen, char *fileName);
typedef status_t (*vSotCameraVideoChanWithSizeCb)(videoConfInfo_t *conf);
typedef bool_t (*vSotCameraVideoStreamHasActiveCb)(int32_t chan);

typedef status_t (*vSotCameraLightSensorTimeSetCb)(int32_t time);

/**
* @brief I10Vcamera注册给VSOT平台camera的回调接口函数数据结构
* 
*/
typedef struct 
{
    vSotCameraWhiteBalanceSetCb onCameraWhiteBalanceModeSet;
    vSotCameraExposureSetCb onCameraExposureModeSet;

    vSotCameraBrightnessSetCb onCameraBrightnessModeSet;
    vSotCameraBrightnessConfigSetCb onCameraBrightnessConfigSet;
    vSotCameraHdrEnableSetCb onCameraHdrEnableSet;
    vSotCameraLdcEnableSetCb onCameraLdcEnableSet;
    vSotCameraContrastSetCb onCameraContrastModeSet;
    vSotCameraSaturationSetCb onCameraSaturationModeSet;
    vSotCameraSharpnessSetCb onCameraSharpnessModeSet;
    vSotCameraMirrorAndRotateSetCb onCameraMirrorAndRotateModeSet;
    vSotCameraIrcutSetCb onCameraIrcutModeSet;
    vSotCameraWideDynamicSetCb onCameraWideDynamicModeSet;
    vSotCameraDaynightSetCb onCameraDaynightModeSet;
    vSotCameraWideRangeSetCb onCameraWideRangeSet;
    vSotCameraFillLightStateSetCb onCameraFillLightStateSet;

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
    vSotCameraCapParamSetCb onCameraCapParamSetCb;
    vSotCameraVideostreamParamSetCb onCamerastreamParamSetCb;
    vSotCameraStreamOptionGetCb onCameraStreamOptionGetCb;
    vSotCameraVideoMjpegStreamGetCb onCameraMjpegStreamGetCb;
    vSotFaceConfigSetCb onFaceConfigSetCb;

    vSotCameraCaptureDataSaveLocalCb onCameraCaptureDataSaveLocalCb;
    vSotCameraVideoChanWithSizeCb onCameraVideoChanGetWithSizeCb;
    vSotCameraVideoStreamHasActiveCb onCameraVideoStreamHasActiveCb;  /*检查是否有活跃流 */
}cameraCbRegistry_t;

status_t cameraLightSensorTimeSetCbRegister(vSotCameraLightSensorTimeSetCb cb);

status_t cameraLightSensorTimeSet(int32_t time);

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
 * @brief 设置摄像头亮度
 * @param devId 摄像头的编号，从0开始
 * @param mode 模式
 * @param value 值
 * @return OK/ERROR
 */
status_t cameraBrightnessConfigChangedProcess(int32_t devId, int32_t mode, int32_t value);

/**
 * @brief 设置摄像头HDR开关
 * @param devId 摄像头的编号，从0开始
 * @param hdrEnable 开关
 * @return OK/ERROR
 */
status_t cameraHdrEnableInternalSet(int32_t devId, int32_t hdrEnable);

/**
 * @brief 设置摄像头畸形矫正ldc开关
 * @param devId 摄像头的编号，从0开始
 * @param ldcEnable 开关
 * @return OK/ERROR
 */
status_t cameraLdcEnableInternalSet(int32_t devId, int32_t ldcEnable);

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
 * @brief 设置Ircut模式
 * @param devId 摄像头的编号，从0开始
 * @param mode 模式
 * @return OK/ERROR
 */
status_t cameraIrcutInternalSet(int32_t devId, int32_t ircutMode);

/**
 * @brief 设置摄像头宽动态模式
 * @param devId 摄像头的编号，从0开始
 * @param mode 模式
 * @return OK/ERROR
 */
status_t cameraWideDynamicInternalSet(int32_t devId, int32_t dayMode, int32_t wdMode);

/**
 * @brief 设置摄像头昼夜模式
 * @param devId 摄像头的编号，从0开始
 * @param mode 模式
 * @return OK/ERROR
 */
status_t cameraDaynightInternalSet(int32_t devId, int32_t daymode, int32_t wdMode);

/**
 * @brief 设置摄像头宽动态范围
 * @param devId 摄像头的编号，从0开始
 * @param mode 模式
 * @param value 宽动态范围值
 * @return OK/ERROR
 */
status_t cameraWideRangeInternalSet(int32_t devId, int32_t mode, int32_t value);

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
status_t cameraH264StreamGetWithBlock(int32_t devId, int32_t chan, cameraH264StreamInfo_t *stream, int32_t index, int32_t handle);

/**
 * @brief 非阻塞获取stream数据
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @return OK/ERROR
 */
status_t cameraH264StreamGet(int32_t devId, int32_t chan, cameraH264StreamInfo_t *stream, int32_t index, int32_t handle);

/**
 * @brief 阻塞获取mjpeg数据
 * @param devId 摄像头编号，从0开始
 * @param path 图像完整路径(路径+完整文件名)
 * @param 获取的数据，需要用cameraVideoStreamRelease释放
 * @return 返回获取到的数据长度
 */
int32_t cameraMjpegStreamGetWithBlock(int32_t devId, char *path, cameraH264StreamInfo_t *stream, int32_t handle);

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
 * @param 来源
 * @return 返回函数调用的唯一标示 handle
 */
status_t cameraVideoStart(int32_t devId, int32_t chan, videoConfInfo_t *conf, imVideoSource_e source);

/**
 * @brief 停止视频捕获处理
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @param handle 函数调用的唯一标示
 * @return OK/ERROR
 */
status_t cameraVideoStop(int32_t devId, int32_t chan, int32_t handle);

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
 * @brief 获取osd相关的参数
 * @param devId 摄像头的编号，从0开始
 * @param osdConf osd相关配置的结构体
 * @return OK/ERROR
 */
status_t imCameraOsdConfigGet(int32_t devId, OsdConfInfo_t *osdConfig);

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

/**
 * @brief 取video相关配置的范围
 * @return OK/ERROR
 */
status_t cameraVideoStreamConfigOptionGet(int32_t devId, int32_t chan, cameraStreamConfigOptions_t *param);

/**
 * @brief 根据下标取video分辨率的值
 * @param devId 摄像头的编号，从0开始
 * @param chan 通道编号，从0开始
 * @param resoIndex 从0开始
 * @return OK/ERROR
 */
mmVideoResolution_e cameraVideoResolutionValueGetByIndex(int32_t devId, int32_t chan, int32_t resoIndex);

bool_t cameraVideoStreamHasActive(int32_t devId, int32_t chan);  /* 检查是否有活跃流 */

status_t cameraCaptureTriggerWithData(captureTriggerMode_e mode, int32_t chan, char **captureData);

status_t cameraPhotoHttpExport(int32_t socket, const char *clientIp, char *query);

status_t cameraVideoChanGetWithSize(int32_t devId, videoConfInfo_t *param);
/**
 * @brief  配置camera
 * @return OK/ERROR
 */
status_t cameraConfigApply();

/**
 * @brief  配置stream
 * @return OK/ERROR
 */
status_t imVideoStreamConfigApply();

/**
 * @brief 注册回调函数
 *
 */
void ipcCtrlCbRegister(ipcCtrlCbRegistry_t *ipcCtrlCb);

/**
 * @brief 获取ipc状态
 *
 */
int32_t ipcStatusGet();
/**
 * @brief 设置人脸识别相关配置
 *
 */
status_t faceSettingValueSet(int32_t devId, faceSettingConfig_t *param);

/**
 * @brief 保存抓拍图片到本地
 * @param devId 摄像头的编号，从0开始
 * @param buffer 图像数据
 * @param totalLen 图像大小
 * @param fileName 图像命名
 * @return OK/ERROR
 */
status_t cameraCaptureDataSaveLocalProcess(int32_t devId, char *buffer, int32_t totalLen, char *fileName);
#ifdef __cplusplus
 }
#endif
 
#endif
