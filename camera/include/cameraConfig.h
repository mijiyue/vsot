/**
 * @file  cameraConfig.h
 * @brief camera 配置提供的API
 * @author Tom 2019-07-22
 */

#ifndef _CAMERA_CONFIG_H_
#define _CAMERA_CONFIG_H_

#include "coreBaseTypes.h"
#include "mmVideoTypes.h"
#include "mmDefs.h"
#include "cameraApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CAMERA_CONFIG_VIDEO_PARAMETER_MIN    0
#define CAMERA_CONFIG_HIDDEN_OPTIONS_MAX     1
#define CAMERA_CONFIG_IMAGE_MODE_OPTIONS_MAX 1
#define CAMERA_CONFIG_WHITE_BAKANCE_MAX      5
#define CAMERA_CONFIG_AUTO_EXPOSURE_MAX      3
#define CAMERA_CONFIG_EXPOSURE_TIME_MAX      15
#define CAMERA_CONFIG_EXPOSURE_GAIN_MAX      100
#define CAMERA_CONFIG_WDR_RANGE_MAX          10
#define CAMERA_CONFIG_BRIGHTNESS_MAX         240
#define CAMERA_CONFIG_CONTRAST_MAX           100
#define CAMERA_CONFIG_SATURATION_MAX         200
#define CAMERA_CONFIG_SHARPNESS_MAX          50

#define CAMERA_CONFIG_I_FRAME_INTERVAL_MAX   500
#define CAMERA_CONFIG_OSD_COLOR_MAX          4
#define CAMERA_CONFIG_OSD_FORMAT_MAX         9
#define CAMERA_CONFIG_OSD_TEXT_INFO_DEFAULT  ""

#define CAMERA_CONFIG_BRIGHTNESS_DEFAULT     104
#define CAMERA_CONFIG_CONTRAST_DEFAULT       17
#define CAMERA_CONFIG_SATURATION_DEFAULT     96
#define CAMERA_CONFIG_SHARPNESS_DEFAULT      6
#define CAMERA_NUMS_MAX  (2)
#define CAMERA_TRIGGER_VALUE_MAX             100


/*
* @brief camera配置模块数据结构
*/
typedef struct 
{
    int32_t whiteBalance;     /*是否开启白平衡*/
    int32_t autoExposure;     /*是否开启自动曝光*/
    int32_t exposureTime;     /*曝光时间*/
    int32_t exposureGain;     /*曝光增益*/
    int32_t wideDynamic;      /*宽动态模式*/
    int32_t wdrRange;         /*宽动态范围*/
    int32_t brightness;       /*亮度数值*/
    int32_t contrastMode;     /*对比度模式*/
    int32_t contrast;         /*对比度数值*/
    int32_t saturationMode;   /*饱和度模式*/
    int32_t saturation;       /*饱和度数值*/
    int32_t sharpnessMode;    /*锐度模式*/
    int32_t sharpness;        /*锐度数值*/
    int32_t mirrorMode;       /*镜像模式*/
    int32_t rotate;           /*旋转*/
    int32_t ircut;            /*IR 切换*/
    int32_t irswap;           /*IR 反序*/
    int32_t daynightMode;     /*昼夜模式*/
    int32_t osdColor;         /*osd红色*/
    int32_t osdAlpha;         /*osd透明度*/
    int32_t osdTime;          /*osd时间日期开关*/
    int32_t osdText;          /*osd文本开关*/
    int32_t osdTimePosition;  /*osd时间日期位置*/
    int32_t osdTextPosition;  /*osd文本位置*/
    int32_t osdTimeFormat;    /*osd时间GOSD格式*/
    int32_t osdTimeNorm;      /*osd时间制式*/
    int32_t osdWeekDisplay;   /*osd星期显示标志*/
    int32_t osdTextFont ;     /*osd文本字体*/
    int32_t type;             /*摄像头类型 0为local 1为external*/
    char osdTestInfo[CAMERA_CONFIG_EXPOSURE_GAIN_MAX];   /*osd文本内容*/
    int32_t enableOnvif;
    int32_t rtspAuth;

}vSotCameraConfig_t;


/**
 * @brief 视频编码分辨率尺寸
 */
typedef enum cameraVideoSize_e
{
    CAMERA_VIDEO_SQCIF_WIDTH  = 128,
    CAMERA_VIDEO_SQCIF_HEIGHT = 96,

    CAMERA_VIDEO_QCIF_WIDTH   = 176,
    CAMERA_VIDEO_QCIF_HEIGHT  = 144,

    CAMERA_VIDEO_QVGA_WIDTH   = 320,
    CAMERA_VIDEO_QVGA_HEIGHT  = 240,

    CAMERA_VIDEO_CIF_WIDTH    = 352,
    CAMERA_VIDEO_CIF_HEIGHT   = 288,

    CAMERA_VIDEO_VGA_WIDTH    = 640,
    CAMERA_VIDEO_VGA_HEIGHT   = 480,

    CAMERA_VIDEO_4CIF_WIDTH   = 704,
    CAMERA_VIDEO_4CIF_HEIGHT  = 576,

    CAMERA_VIDEO_720P_WIDTH   = 1280,
    CAMERA_VIDEO_720P_HEIGHT  = 720,

    CAMERA_VIDEO_1080P_WIDTH  = 1920,
    CAMERA_VIDEO_1080P_HEIGHT = 1080,
}cameraVideoSize_e;

/*
* @brief cameraConfig模块初始化
* @param none
* @return OK/ERROR
*/
status_t cameraConfigModuleInit(int32_t nums);

/*
* @brief 模块释放资源，取消初始化
* @param none
* @return OK/ERROR
*/
status_t cameraConfigModuleUninit();

int32_t imCameraEnableOnvif(int32_t devId);
int32_t imCameraGetCameraType(int32_t devId);
int32_t imCameraEnableRtspAuth(int32_t devId);

imVideoCodecType_e imVideoStreamCodecGet(int32_t index);
mmVideoFrameRate_e imVideoStreamFrameRateGet(int32_t index);
mmVideoBitRate_e imVideoStreamBitrateGet(int32_t index);
mmVideoResolution_e imVideoStreamResolutionGet(int32_t index);
mmVideoH264Profile_e imVideoStreamProfileGet(int32_t index);
int32_t imVideoStreamIFrameIntervalGet(int32_t index);

void cameraConvertResolutionToVsize(mmVideoResolution_e resolution, mmVideoSize_t* vsize);
mmVideoResolution_e cameraConvertVsizeToResolution(mmVideoSize_t *vsize);
float cameraGetH264LevelByVideoResolution(mmVideoResolution_e resolution);
int onvifH264ProfileLevelGetByCameraConfig(mmVideoH264Profile_e profile);

#ifdef __cplusplus
}
#endif

#endif



