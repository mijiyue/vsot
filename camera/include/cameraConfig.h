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
#define CAMERA_CONFIG_WDR_RANGE_MAX          11
#define CAMERA_CONFIG_BRIGHTNESS_MAX         240
#define CAMERA_CONFIG_CONTRAST_MAX           100
#define CAMERA_CONFIG_SATURATION_MAX         200
#define CAMERA_CONFIG_SHARPNESS_MAX          50
#define CAMERA_CONFIG_ALPHA_MAX              255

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
#define CAMERA_CONFIG_OPACITY_DEFAULT        255
#define CAMERA_CONFIG_WHITE_DEFAULT          1
#define CAMERA_CONFIG_FONT_DEFAULT           1
#define CAMERA_SNAP_USER_PWD_MAX             40


/*
* @brief camera全局配置模块数据结构
*/
typedef struct 
{
    int32_t cameraMode;          /*用与区分camera 类型，0 表示本身是camera，1 表示是外接的ipcamera*/
    int32_t enableOnvif;
    int32_t onvifAuth;
    int32_t rtspAuth;
    int32_t enableHttpPreview;
    int32_t callStream;       /*视频通话使用的码流 0为主码流 1为子码流*/
    char snapInputNo[CAMERA_TRIGGER_VALUE_MAX];    /*使用哪一个输入口触发，空字符串表示没有启用*/
    char snapState[CAMERA_TRIGGER_VALUE_MAX];  /*使用哪种通话状态触发, 空字符串表示没有，如果有多个用;号分割*/
    int32_t snapVMD;                          /*视频移动侦测触发 Video Motion Detection*/
    int32_t snapSaveMode;                     /*抓拍存储 0:server 1:SD 2:both*/
    char snapUrl[URL_LEN_MAX];               /*服务器的url*/
    char snapUser[USERNAME_LEN_MAX];           /*服务器的用户名*/
    char snapPwd[PASSWORD_LEN_MAX];           /*服务器的密码*/
}vSotCameraGlobal_t;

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
    int32_t fillLight;        /*补光灯*/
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
    
}vSotCameraConfig_t;

typedef struct
{
    imVideoCodecType_e videoCodec;   /*编码格式*/
    int32_t frameRate;    /*帧率*/
    mmVideoBitRate_e bitRate;        /*码率*/
    mmVideoResolution_e resolution;  /*视频分辨率*/
    mmVideoH264Profile_e profile;    /*编码级别*/
    int32_t IInterval;  /*I 帧间隔*/
    imVideoBitrateControl_e bitrateControl; /*码率控制*/
    
}imVideoStreamConfigData_t;

/*人脸设置配置模块 begin*/
#define FACE_STRING_MAX_LEN         100
#define FACE_RECOGNITION_ANGLE_MAX  60 
#define FACE_MIN                    1 
#define FACE_RECOGNITION_WIDTH_MAX  800
#define FACE_REPEATED_RECOGNITION_INTERVAL    3600
#define FACE_REPEATS_TIMES_MAX      10

/*活体检测级别和人脸对比*/
typedef enum
{
    BALANCE_OR_OFF_LINE=1, //均衡
    SMOOTH_OR_ON_LINE,    //流畅
    STEADY_OR_ON_OFF_LINE     //稳健
}detectionAndCompareType_e;
/*识别模式*/
typedef enum
{
    IDENTIFIED_MODE_SINGLETON=1, //单人模式
    IDENTIFIED_MODE_PAIR, //双人模式
}identifiedModeType_e;

/*
 * @brief faceSettingConfig配置模块数据结构
 */
typedef struct 
{
    detectionAndCompareType_e motionDetection;//活体检测级别
    detectionAndCompareType_e faceCompare;    //人脸对比
    int32_t angleUpDown;                  //刷脸角度上下
    int32_t angleLeftRight;               //刷脸角度左右
    int32_t minIdentifiedWidth;           //最小识别宽度
    int32_t maxIdentifiedWidth;           //最大识别宽度
    char captureArea[FACE_STRING_MAX_LEN];//捕获区域设置
    int32_t faceTracking;                //人脸跟踪
    int32_t displayResults;              //结果显示
    int32_t identifiedInterval;           //重复识别间隔
    int32_t failedRepeatedTimes;          //失败识别重复次数
    int32_t passesTimes;                  //对比通过次数
    int32_t failureTimes;                 //对比失败次数
    identifiedModeType_e identifiedMode;  //识别模式
    int32_t witnessCheck;                //人证核验
}faceSettingConfig_t;
/*人脸设置配置模块 end*/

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
int32_t imCameraEnableOnvifAuth(int32_t devId);
int32_t imCameraGetIrcutMode(int32_t devId);
int32_t imCameraGetFillLightMode(int32_t devId);
int32_t imCameraGetDayNightMode(int32_t devId);
status_t cameraIrcutConfigChangedProcess(int32_t devId, cameraIrcutStatus_e mode);
status_t cameraDayNightModeConfigChangedProcess(int32_t devId, cameraDayNightMode_e mode);
status_t cameraFillLightConfigChangedProcess(int32_t devId, int32_t mode);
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

bool_t cameraConfigGetCaptureByInputEnable();
bool_t cameraConfigCheckCaptureByInput(char *input);
bool_t cameraConfigGetCaptureCallEnable();
bool_t cameraConfigCheckCaptureCallState(char *state);

char *cameraConfigGetSnapshotUrl(char *url, int32_t len);
char *cameraConfigGetSnapshotPassword(char *pwd, int32_t len);
char *cameraConfigGetSnapshotUsername(char *usr, int32_t len);

#ifdef __cplusplus
}
#endif

#endif



