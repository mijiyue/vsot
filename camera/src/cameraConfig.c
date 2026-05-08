/**
 * @file cameraConfig.c
 * @brief camera模块配置相关处理
 * @author Tom 2019-07-22
 */

#include "cameraConfig.h"
#include "cameraApi.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "ulist.h"
#include "uMem.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define IM_VIDEO_STREAM_NUMS_MAX  (2)
#define IM_VIDEO_FRAME_RATE_MIN   (1)
#define IM_VIDEO_FRAME_RATE_DEFALUT MM_VIDEO_FRAME_RATE_20_FPS 

STATIC configErrNo_e imVideoStreamCodecErrorCheckCB(const char *value);
STATIC configErrNo_e imVideoStreamFrameRateErrorCheckCB(const char *value);
STATIC configErrNo_e imVideoStreamBitRateErrorCheckCB(const char *value);
STATIC configErrNo_e imVideoStreamResolutionErrorCheckCB(const char *value);
STATIC configErrNo_e imVideoStreamProfileErrorCheckCB(const char *value);
STATIC configErrNo_e imVideoStreamIFrameIntervalErrorCheckCB(const char *value);
STATIC configErrNo_e imVideoStreamBitrateControlErrorCheckCB(const char *value);

STATIC configErrNo_e cameraWhiteBalanceErrorCheckCb(const char *value);
STATIC configErrNo_e cameraAutoExposureErrorCheckCb(const char *value);
STATIC configErrNo_e cameraExposureTimeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraExposureGainErrorCheckCb(const char *value);
STATIC configErrNo_e cameraWideDynamicErrorCheckCb(const char *value);
STATIC configErrNo_e cameraWdrRangeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraBrightnessModeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraBrightnessValueErrorCheckCb(const char *value);
STATIC configErrNo_e cameraContrastModeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraContrastValueErrorCheckCb(const char *value);
STATIC configErrNo_e cameraSaturationModeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraSaturationValueErrorCheckCb(const char *value);
STATIC configErrNo_e cameraSharpnessModeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraSharpnessValueErrorCheckCb(const char *value);
STATIC configErrNo_e cameraMirrorErrorCheckCb(const char *value);
STATIC configErrNo_e cameraRotateErrorCheckCb(const char *value);
STATIC configErrNo_e cameraIRCutErrorCheckCb(const char *value);
STATIC configErrNo_e cameraIRSwapErrorCheckCb(const char *value);
STATIC configErrNo_e cameraDayNightModeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraFillLightErrorCheckCb(const char *value);

STATIC configErrNo_e cameraOsdColorModeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraOsdAlphaModeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraEnableOsdTimeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraEnableOsdTextErrorCheckCb(const char *value);
STATIC configErrNo_e cameraOsdTimePositionErrorCheckCb(const char *value);
STATIC configErrNo_e cameraOsdTextPositionErrorCheckCb(const char *value);
STATIC configErrNo_e cameraOsdTimeFormatErrorCheckCb(const char *value);
STATIC configErrNo_e cameraOsdTimeNormErrorCheckCb(const char *value);
STATIC configErrNo_e cameraOsdWeekDispalyErrorCheckCb(const char *value);
STATIC configErrNo_e cameraOsdTextInfoErrorCheckCb(const char *value);
STATIC configErrNo_e cameraOsdTextFontErrorCheckCb(const char *value);
STATIC configErrNo_e cameraCaptureTriggerErrorCheckCb(const char *value);
STATIC configErrNo_e cameraCaptureServerUrlErrorCheckCb(const char *value);
STATIC configErrNo_e cameraCaptureUserNameErrorCheckCb(const char *value);
STATIC configErrNo_e cameraCapturePasswordErrorCheckCb(const char *value);
STATIC configErrNo_e cameraCaptureResolutionErrorCheckCb(const char *value);

STATIC configErrNo_e faceSettingDetectionAndCompareValueErrorCheckCb(const char *value);
STATIC configErrNo_e faceSettingAngleValueErrorCheckCb(const char *value);
STATIC configErrNo_e faceSettingRecognitionWidthValueErrorCheckCb(const char *value);
STATIC configErrNo_e faceSettingRecognitionIntervalValueErrorCheckCb(const char *value);
STATIC configErrNo_e faceSettingRecognitionRepeatsTimesValueErrorCheckCb(const char *value);
STATIC configErrNo_e faceSettingRecognitionModeValueErrorCheckCb(const char *value);
STATIC configErrNo_e faceSettingCaptureAreaValueErrorCheckCb(const char *value);
STATIC configErrNo_e faceSettingPictureQualityValueErrorCheckCb(const char *value);
STATIC configErrNo_e facePictureDisplayModeValueErrorCheckCb(const char *value);
STATIC char *cameraConfigLogName = "vsot.camera.config";

STATIC bool_t gWhiteBalanceChanged[CAMERA_NUMS_MAX];
STATIC bool_t gAutoExposureChanged[CAMERA_NUMS_MAX];
STATIC bool_t gBrightnessChanged[CAMERA_NUMS_MAX];
STATIC bool_t gBrightnessModeChanged[CAMERA_NUMS_MAX];
STATIC bool_t gHdrEnableChanged[CAMERA_NUMS_MAX];
STATIC bool_t gLdcEnableChanged[CAMERA_NUMS_MAX];
STATIC bool_t gContrastChanged[CAMERA_NUMS_MAX];
STATIC bool_t gSaturationChanged[CAMERA_NUMS_MAX];
STATIC bool_t gSharpnessChanged[CAMERA_NUMS_MAX];
STATIC bool_t gMirrorModeChanged[CAMERA_NUMS_MAX];
STATIC bool_t gWideDynamicChanged[CAMERA_NUMS_MAX];
STATIC bool_t gIrcutModeChanged[CAMERA_NUMS_MAX];
STATIC bool_t gDaynightModeChanged[CAMERA_NUMS_MAX];
STATIC bool_t gWideRangeChanged[CAMERA_NUMS_MAX];
STATIC bool_t gFillLightChanged[CAMERA_NUMS_MAX];
STATIC bool_t gCallStreamChanged = FALSE;
STATIC bool_t gCaptureByInputChanged = FALSE;
STATIC bool_t gCaptureByCallChanged = FALSE;
STATIC bool_t gCameraLightSensorTimeChanged = FALSE;

STATIC vSotCameraGlobal_t gCameraGlobal;
STATIC int32_t gCameraGlobalTotalNum = 1;
STATIC configItem_t gCameraGlobalTable[] =
{
    {CONFIG_VSOT_CAMERA_MODE,               (addr_t)&gCameraGlobal.cameraMode,         CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NOT_EXPORT, NULL,                               NULL,          0},
    {CONFIG_VSOT_ENABLE_RTSP_AUTH,          (addr_t)&gCameraGlobal.rtspAuth,           CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_ONLY_IMPORT,NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_CALL_STREAM,        (addr_t)&gCameraGlobal.callStream,         CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_RELAY_ENABLE,       (addr_t)&gCameraGlobal.snapRelayNo,        CONFIG_ITEM_DATA_STRING,   CAMERA_TRIGGER_VALUE_MAX, CONFIG_ITEM_ACCESS_NORMAL,    cameraCaptureTriggerErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_CAMERA_INPUT_ENABLE,       (addr_t)&gCameraGlobal.snapInputNo,        CONFIG_ITEM_DATA_STRING,   CAMERA_TRIGGER_VALUE_MAX, CONFIG_ITEM_ACCESS_NORMAL,    cameraCaptureTriggerErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_CAMERA_KEYWORD_ENABLE,     (addr_t)&gCameraGlobal.snapKeyword,        CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_HUMANOID_ENABLE,    (addr_t)&gCameraGlobal.snapHumanoid,       CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_CALL_STATE,         (addr_t)&gCameraGlobal.snapState,          CONFIG_ITEM_DATA_STRING,   CAMERA_TRIGGER_VALUE_MAX, CONFIG_ITEM_ACCESS_NORMAL,    cameraCaptureTriggerErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_CAMERA_SNAP_VMD,           (addr_t)&gCameraGlobal.snapVMD,            CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_SNAP_SAVE,          (addr_t)&gCameraGlobal.snapSaveMode,       CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_SERVER_URL,         (addr_t)&gCameraGlobal.snapUrl,            CONFIG_ITEM_DATA_STRING,        URL_LEN_MAX,         CONFIG_ITEM_ACCESS_NORMAL,    cameraCaptureServerUrlErrorCheckCb,  NULL,          0},
    {CONFIG_VSOT_CAMERA_USER_NAME,          (addr_t)&gCameraGlobal.snapUser,           CONFIG_ITEM_DATA_STRING,   CAMERA_SNAP_USER_PWD_MAX, CONFIG_ITEM_ACCESS_NORMAL,    cameraCaptureUserNameErrorCheckCb,   NULL,          0},
    {CONFIG_VSOT_CAMERA_PASSWORD,           (addr_t)&gCameraGlobal.snapPwd,            CONFIG_ITEM_DATA_STRING,   CAMERA_SNAP_USER_PWD_MAX, CONFIG_ITEM_ACCESS_NORMAL,    cameraCapturePasswordErrorCheckCb,   NULL,          0},
    {CONFIG_VSOT_ENABLE_HTTP_PREVIEW_FETAURE,   (addr_t)&gCameraGlobal.enableHttpPreview,   CONFIG_ITEM_DATA_INT32,          8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_HTTP_PREVIEW_NAME,         (addr_t)&gCameraGlobal.httpName,           CONFIG_ITEM_DATA_STRING,              8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraCaptureUserNameErrorCheckCb,   NULL,          0},
    {CONFIG_VSOT_HTTP_PREVIEW_PASSWORD,     (addr_t)&gCameraGlobal.httpPwd,            CONFIG_ITEM_DATA_STRING,              8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraCapturePasswordErrorCheckCb,   NULL,          0},
    {CONFIG_VSOT_HTTP_PREVIEW_RESOLUTION,   (addr_t)&gCameraGlobal.httpPreviewResolution,CONFIG_ITEM_DATA_INT32,             8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraCaptureResolutionErrorCheckCb, NULL,          0},
    {CONFIG_VSOT_CAMERA_SERVER_TYPE,        (addr_t)&gCameraGlobal.snapServerType,     CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_LIGHT_SENSOR_TIME,  (addr_t)&gCameraGlobal.lightSensorTime,     CONFIG_ITEM_DATA_INT32,              8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
};

STATIC vSotCameraConfig_t gCameraConfig[CAMERA_NUMS_MAX];
STATIC int32_t gCameraConfDateTotalNum = 1;
STATIC configItem_t gCameraConfigTable[] =
{
    /*name                                               address                           type                                  length         level                         error check                         dscp         group id  */
    {CONFIG_VSOT_CAMERA_WHITE_BALANCE,      (addr_t)&gCameraConfig[0].whiteBalance,        CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraWhiteBalanceErrorCheckCb,      NULL,          0},
    {CONFIG_VSOT_CAMERA_AUTO_EXPOSURE,      (addr_t)&gCameraConfig[0].autoExposure,        CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraAutoExposureErrorCheckCb,      NULL,          0},
    {CONFIG_VSOT_CAMERA_EXPOSURE_TIME,      (addr_t)&gCameraConfig[0].exposureTime,        CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_EXPOSURE_GAIN,      (addr_t)&gCameraConfig[0].exposureGain,        CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_WIDE_DYNAMIC,       (addr_t)&gCameraConfig[0].wideDynamic,         CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraWideDynamicErrorCheckCb,       NULL,          0},
    {CONFIG_VSOT_CAMERA_WIDE_RANGE,         (addr_t)&gCameraConfig[0].wdrRange,            CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraWdrRangeErrorCheckCb,          NULL,          0},
    {CONFIG_VSOT_CAMERA_HDR_ENABLE,         (addr_t)&gCameraConfig[0].hdrEnable,           CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_LDC_ENABLE,         (addr_t)&gCameraConfig[0].ldcEnable,           CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_BRIGHTNESS_MODE,    (addr_t)&gCameraConfig[0].brightnessMode,      CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraBrightnessModeErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_CAMERA_BRIGHTNESS,         (addr_t)&gCameraConfig[0].brightness,          CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraBrightnessValueErrorCheckCb,   NULL,          0},
    {CONFIG_VSOT_CAMERA_CONTRAST_MODE,      (addr_t)&gCameraConfig[0].contrastMode,        CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraContrastModeErrorCheckCb,      NULL,          0},
    {CONFIG_VSOT_CAMERA_CONTRAST,           (addr_t)&gCameraConfig[0].contrast,            CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraContrastValueErrorCheckCb,     NULL,          0},
    {CONFIG_VSOT_CAMERA_SATURATION_MODE,    (addr_t)&gCameraConfig[0].saturationMode,      CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraSaturationModeErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_CAMERA_SATURATION,         (addr_t)&gCameraConfig[0].saturation,          CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraSaturationValueErrorCheckCb,   NULL,          0},
    {CONFIG_VSOT_CAMERA_SHARPNESS_MODE,     (addr_t)&gCameraConfig[0].sharpnessMode,       CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraSharpnessModeErrorCheckCb,     NULL,          0},
    {CONFIG_VSOT_CAMERA_SHARPNESS,          (addr_t)&gCameraConfig[0].sharpness,           CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_ENABLE_MIRROR,      (addr_t)&gCameraConfig[0].mirrorMode,          CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraMirrorErrorCheckCb,            NULL,          0},
    {CONFIG_VSOT_CAMERA_ROTATE,             (addr_t)&gCameraConfig[0].rotate,              CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraRotateErrorCheckCb,            NULL,          0},
    {CONFIG_VSOT_CAMERA_IRCUT_MODE,         (addr_t)&gCameraConfig[0].ircut,               CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_IR_SWAP,            (addr_t)&gCameraConfig[0].irswap,              CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraIRSwapErrorCheckCb,            NULL,          0},
    {CONFIG_VSOT_CAMERA_DAYNIGHT_MODE,      (addr_t)&gCameraConfig[0].daynightMode,        CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_FILL_LIGHT,         (addr_t)&gCameraConfig[0].fillLight,           CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},
    {CONFIG_VSOT_CAMERA_OSD_COLOR,          (addr_t)&gCameraConfig[0].osdColor,            CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraOsdColorModeErrorCheckCb,      NULL,          2},
    {CONFIG_VSOT_CAMERA_OSD_ALPHA,          (addr_t)&gCameraConfig[0].osdAlpha,            CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraOsdAlphaModeErrorCheckCb,      NULL,          2},
    {CONFIG_VSOT_CAMERA_OSD_TIME,           (addr_t)&gCameraConfig[0].osdTime,             CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraEnableOsdTimeErrorCheckCb,     NULL,          2},
    {CONFIG_VSOT_CAMERA_OSD_TEXT,           (addr_t)&gCameraConfig[0].osdText,             CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraEnableOsdTextErrorCheckCb,     NULL,          2},
    {CONFIG_VSOT_CAMERA_OSD_TIME_POSITION,  (addr_t)&gCameraConfig[0].osdTimePosition,     CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraOsdTimePositionErrorCheckCb,   NULL,          2},
    {CONFIG_VSOT_CAMERA_OSD_TEXT_POSITION,  (addr_t)&gCameraConfig[0].osdTextPosition,     CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraOsdTextPositionErrorCheckCb,   NULL,          2},
    {CONFIG_VSOT_CAMERA_OSD_TIME_FORMAT,    (addr_t)&gCameraConfig[0].osdTimeFormat,       CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraOsdTimeFormatErrorCheckCb,     NULL,          2},
    {CONFIG_VSOT_CAMERA_OSD_TIME_NORM,      (addr_t)&gCameraConfig[0].osdTimeNorm,         CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraOsdTimeNormErrorCheckCb,       NULL,          2},
    {CONFIG_VSOT_CAMERA_OSD_WEEK_DISPALY,   (addr_t)&gCameraConfig[0].osdWeekDisplay,      CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraOsdWeekDispalyErrorCheckCb,    NULL,          2},
    {CONFIG_VSOT_CAMERA_OSD_TEXT_INFO,      (addr_t)&gCameraConfig[0].osdTestInfo,         CONFIG_ITEM_DATA_CHAR,   CAMERA_TRIGGER_VALUE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,    cameraOsdTextInfoErrorCheckCb,       NULL,          2},
    {CONFIG_VSOT_CAMERA_OSD_TEXT_FONT,      (addr_t)&gCameraConfig[0].osdTextFont,         CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    cameraOsdTextFontErrorCheckCb,       NULL,          2},
    {CONFIG_VSOT_CAMERA_TYPE,               (addr_t)&gCameraConfig[0].type,                CONFIG_ITEM_DATA_INT32,               8,             CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},

};

STATIC imVideoStreamConfigData_t gImVideoStreamConfig[IM_VIDEO_STREAM_NUMS_MAX];
STATIC int32_t gImVideoStreamConfigDataTotalNum = IM_VIDEO_STREAM_NUMS_MAX;

STATIC bool_t gVideoCodecChanged[CAMERA_NUMS_MAX];

STATIC configErrNo_e cameraCaptureResolutionErrorCheckCb(const char *value)
{
    if ((atoi(value)<=MM_VIDEO_RESOLUTION_INVALID) || (atoi(value)>=MM_VIDEO_RESOLUTION_MAX))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    return CONF_OK;
}

/*保存码流信息*/
STATIC configItem_t gImVideoStreamConfigTable[] =
{
          /*name                                     address                                       type                  length     level                         errorCheck                                 desc      groupId   */
    {CONFIG_IM_VIDEO_STREAM_CODEC_TYPE,      (addr_t)&gImVideoStreamConfig[0].videoCodec,     CONFIG_ITEM_DATA_INT32,          8,        1,   (configItemErrorCheckCb)imVideoStreamCodecErrorCheckCB,            NULL,        1},
    {CONFIG_IM_VIDEO_STREAM_FRAME_RATE,      (addr_t)&gImVideoStreamConfig[0].frameRate,      CONFIG_ITEM_DATA_INT32,          8,        1,   (configItemErrorCheckCb)imVideoStreamFrameRateErrorCheckCB,        NULL,        1},
    {CONFIG_IM_VIDEO_STREAM_BIT_RATE,        (addr_t)&gImVideoStreamConfig[0].bitRate,        CONFIG_ITEM_DATA_INT32,          8,        1,   (configItemErrorCheckCb)imVideoStreamBitRateErrorCheckCB,          NULL,        1},
    {CONFIG_IM_VIDEO_STREAM_RESOLUTION,      (addr_t)&gImVideoStreamConfig[0].resolution,     CONFIG_ITEM_DATA_INT32,          8,        1,   (configItemErrorCheckCb)imVideoStreamResolutionErrorCheckCB,       NULL,        1},
    {CONFIG_IM_VIDEO_STREAM_PROFILE,         (addr_t)&gImVideoStreamConfig[0].profile,        CONFIG_ITEM_DATA_INT32,          8,        1,   (configItemErrorCheckCb)imVideoStreamProfileErrorCheckCB,          NULL,        1},
    {CONFIG_IM_VIDEO_STREAM_INTERVAL,        (addr_t)&gImVideoStreamConfig[0].IInterval,      CONFIG_ITEM_DATA_INT32,          8,        1,   (configItemErrorCheckCb)imVideoStreamIFrameIntervalErrorCheckCB,   NULL,        1},
    {CONFIG_IM_VIDEO_STREAM_BITRATE_CONTROL, (addr_t)&gImVideoStreamConfig[0].bitrateControl, CONFIG_ITEM_DATA_INT32,          8,        1,   (configItemErrorCheckCb)imVideoStreamBitrateControlErrorCheckCB,   NULL,        1},
};

/*人脸设置配置模块*/
STATIC faceSettingConfig_t gFaceSettingConfig;
STATIC int32_t gFaceSettingConfDateTotalNum = 1;

STATIC configItem_t gFaceSettingConfigTable[] = 
{   
                   /*name                                 address                                     type              length                      level                                error check                     dscp group id  */
    {CONFIG_VSOT_FACE_MOTION_DETECTION,      (addr_t)&gFaceSettingConfig.motionDetection,    CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingDetectionAndCompareValueErrorCheckCb,     NULL, 0},
    {CONFIG_VSOT_FACE_COMPARE,               (addr_t)&gFaceSettingConfig.faceCompare,        CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingDetectionAndCompareValueErrorCheckCb,     NULL, 0},
    {CONFIG_VSOT_FACE_MAX_RECOGNITION_ANGLE, (addr_t)&gFaceSettingConfig.maxRecognitionAngle,CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingAngleValueErrorCheckCb,                   NULL, 0},
    {CONFIG_VSOT_FACE_MIN_IDENTIFIED_WIDTH,  (addr_t)&gFaceSettingConfig.minIdentifiedWidth, CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingRecognitionWidthValueErrorCheckCb,        NULL, 0},
    {CONFIG_VSOT_FACE_MAX_IDENTIFIED_WIDTH,  (addr_t)&gFaceSettingConfig.maxIdentifiedWidth, CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingRecognitionWidthValueErrorCheckCb,        NULL, 0},
    {CONFIG_VSOT_FACE_CAPTURE_AREA,          (addr_t)&gFaceSettingConfig.captureArea,        CONFIG_ITEM_DATA_CHAR,  FACE_STRING_MAX_LEN, CONFIG_ITEM_ACCESS_NORMAL,    faceSettingCaptureAreaValueErrorCheckCb,          NULL, 0},
    {CONFIG_VSOT_FACE_TRACKING,              (addr_t)&gFaceSettingConfig.faceTracking,       CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL,              checkBoxErrorCheckCB,                   NULL, 0},
    {CONFIG_VSOT_FACE_DISPLAY_RESULTS,       (addr_t)&gFaceSettingConfig.displayResults,     CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingRecognitionIntervalValueErrorCheckCb,     NULL, 0},
    {CONFIG_VSOT_FACE_IDENTIFIED_INTERVAL,   (addr_t)&gFaceSettingConfig.identifiedInterval, CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingRecognitionIntervalValueErrorCheckCb,     NULL, 0},
    {CONFIG_VSOT_FACE_FAILED_REPEATS_TIMES,  (addr_t)&gFaceSettingConfig.failedRepeatedTimes,CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingRecognitionIntervalValueErrorCheckCb, NULL, 0},
    {CONFIG_VSOT_FACE_PASSES_TIMES,          (addr_t)&gFaceSettingConfig.passesTimes,        CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingRecognitionRepeatsTimesValueErrorCheckCb, NULL, 0},
    {CONFIG_VSOT_FACE_FAILURE_TIMES,         (addr_t)&gFaceSettingConfig.failureTimes,       CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingRecognitionRepeatsTimesValueErrorCheckCb, NULL, 0},
    {CONFIG_VSOT_FACE_IDENTIFIED_MODE,       (addr_t)&gFaceSettingConfig.identifiedMode,     CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL, faceSettingRecognitionModeValueErrorCheckCb,         NULL, 0},
    {CONFIG_VSOT_FACE_WITNESS_CHECK,         (addr_t)&gFaceSettingConfig.witnessCheck,       CONFIG_ITEM_DATA_INT32,        8,            CONFIG_ITEM_ACCESS_NORMAL,              checkBoxErrorCheckCB,                   NULL, 0},
    {CONFIG_VSOT_FACE_SCENE_PICTURE_QUALITY,       (addr_t)&gFaceSettingConfig.scenePictureQuality,     CONFIG_ITEM_DATA_INT32,        8,       CONFIG_ITEM_ACCESS_NORMAL, faceSettingPictureQualityValueErrorCheckCb,          NULL, 0},
    {CONFIG_VSOT_FACE_CAPTURE_PICTURE_QUALITY,     (addr_t)&gFaceSettingConfig.capturePictureQuality,   CONFIG_ITEM_DATA_INT32,        8,       CONFIG_ITEM_ACCESS_NORMAL, faceSettingPictureQualityValueErrorCheckCb,          NULL, 0},
    {CONFIG_VSOT_FACE_PICTURE_DISPLAY_MODE,     (addr_t)&gFaceSettingConfig.facePictureDisplayMode,   CONFIG_ITEM_DATA_INT32,        8,       CONFIG_ITEM_ACCESS_NORMAL, facePictureDisplayModeValueErrorCheckCb,          NULL, 0},
};

#define FACE_CONFIG_ITEM_NUM (sizeof(gFaceSettingConfigTable)/sizeof(configItem_t))


STATIC configErrNo_e imVideoStreamCodecErrorCheckCB(const char *value)
{
    if ((atoi(value)<IM_VIDEO_CODEC_JPEG) || (atoi(value)>IM_VIDEO_CODEC_H265))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e imVideoStreamFrameRateErrorCheckCB(const char *value)
{
    if ((atoi(value)<IM_VIDEO_FRAME_RATE_MIN) || (atoi(value)>MM_VIDEO_FRAME_RATE_MAX))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    return CONF_OK;
}


STATIC configErrNo_e imVideoStreamBitRateErrorCheckCB(const char *value)
{
    if ((atoi(value)<MM_VIDEO_BIT_RATE_10_KBPS) || (atoi(value)>MM_VIDEO_BIT_RATE_MAX))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    return CONF_OK;
}

STATIC configErrNo_e imVideoStreamResolutionErrorCheckCB(const char *value)
{
    if ((atoi(value)<=MM_VIDEO_RESOLUTION_INVALID) || (atoi(value)>=MM_VIDEO_RESOLUTION_MAX))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    return CONF_OK;
}

STATIC configErrNo_e imVideoStreamProfileErrorCheckCB(const char *value)
{
    if ((atoi(value)<MM_VIDEO_PROFILE_H264_BASELINE) || (atoi(value)>MM_VIDEO_PROFILE_H264_HIGH))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e imVideoStreamIFrameIntervalErrorCheckCB(const char *value)
{
    if ((atoi(value)<CAMERA_CONFIG_VIDEO_PARAMETER_MIN) || (atoi(value)>=CAMERA_CONFIG_I_FRAME_INTERVAL_MAX))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e imVideoStreamBitrateControlErrorCheckCB(const char *value)
{
    if ((atoi(value)<IM_VIDEO_BITRATE_CONTROL_VBR) || (atoi(value)>=IM_VIDEO_BITRATE_CONTROL_MAX))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e cameraWhiteBalanceErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_WHITE_BAKANCE_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraAutoExposureErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_AUTO_EXPOSURE_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraExposureTimeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_EXPOSURE_TIME_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraExposureGainErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_EXPOSURE_GAIN_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraWideDynamicErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraWdrRangeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<CAMERA_CONFIG_WDR_RANGE_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraBrightnessModeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraBrightnessValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_BRIGHTNESS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraContrastModeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_IMAGE_MODE_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraSaturationModeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_IMAGE_MODE_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraSharpnessModeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_IMAGE_MODE_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}


STATIC configErrNo_e cameraContrastValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_CONTRAST_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraSaturationValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_SATURATION_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraSharpnessValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_SHARPNESS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraMirrorErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraRotateErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraIRCutErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraFillLightErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraIRSwapErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraDayNightModeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraOsdColorModeErrorCheckCb(const char *value)
{
        if (NULL == value)
        {
            vSotInfo(cameraConfigLogName, "param error!");
            return CONF_EVAL_OUT_OF_RANGE;
        }
        if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_OSD_COLOR_MAX))
        {
            return CONF_OK;
        }
        return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraOsdAlphaModeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_ALPHA_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraEnableOsdTimeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraEnableOsdTextErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraOsdTimePositionErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_AUTO_EXPOSURE_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraOsdTextPositionErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_AUTO_EXPOSURE_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraOsdTimeFormatErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_OSD_FORMAT_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraOsdTimeNormErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraOsdWeekDispalyErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraOsdTextInfoErrorCheckCb(const char *value)
{
    if (strlen(value) >= CAMERA_CONFIG_EXPOSURE_GAIN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}
STATIC configErrNo_e cameraOsdTextFontErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e cameraCaptureTriggerErrorCheckCb(const char *value)
{
    if (strlen(value) >= CAMERA_TRIGGER_VALUE_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e cameraCaptureServerUrlErrorCheckCb(const char *value)
{
    if (strlen(value) >= URL_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e cameraCaptureUserNameErrorCheckCb(const char *value)
{
    if (strlen(value) >= USERNAME_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e cameraCapturePasswordErrorCheckCb(const char *value)
{
    if (strlen(value) >= PASSWORD_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e faceSettingDetectionAndCompareValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value) >= TURN_OFF_LIVE_DETECTION) && (atoi(value) <= HIHNEST_LEVEL_LIVE_DETECTION))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e faceSettingAngleValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if (((atoi(value) >= FACE_RECOGNITION_ANGLE_MIN) && (atoi(value) <= FACE_RECOGNITION_ANGLE_MAX)) || (atoi(value) == 0))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e faceSettingRecognitionWidthValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value) >= FACE_RECOGNITION_WIDTH_MIN) && (atoi(value) <= FACE_RECOGNITION_WIDTH_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e faceSettingRecognitionIntervalValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value) >= FACE_REPEATED_RECOGNITION_MIN) && (atoi(value) <= FACE_REPEATED_RECOGNITION_INTERVAL))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e faceSettingRecognitionRepeatsTimesValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value) >= FACE_REPEATS_TIMES_MIN) && (atoi(value) <= FACE_REPEATS_TIMES_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e faceSettingRecognitionModeValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value) == IDENTIFIED_MODE_SINGLETON) || (atoi(value) == IDENTIFIED_MODE_PAIR))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e faceSettingCaptureAreaValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((strlen(value) >= 0) || (strlen(value) <= FACE_STRING_MAX_LEN))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e faceSettingPictureQualityValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value) >= PICTURE_QUALITY_MIN) && (atoi(value) <= PICTURE_QUALITY_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}
STATIC configErrNo_e facePictureDisplayModeValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value) >= 0) && (atoi(value) <= 1))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC status_t imVideoCallStreamConfigSet(int32_t index)
{
    char value[VSOT_VALUE_MAX_LEN] = {'\0'};
    
    if (index<0 || index>=IM_VIDEO_STREAM_NUMS_MAX)
    {
        vSotInfo(cameraConfigLogName, "index=[%d] error.", index);
        return ERROR;
    }

    snprintf(value, sizeof(value), "%d", gImVideoStreamConfig[index].bitRate);
    configItemValueSet(MM_CONF_TABLE_HEAD, MM_PHONE_CONF_TABLE_HEAD, CONFIG_MM_VIDEO_BIT_RATE, value);

    memset(value, 0, sizeof(value));
    snprintf(value, sizeof(value), "%d", gImVideoStreamConfig[index].resolution);
    configItemValueSet(MM_CONF_TABLE_HEAD, MM_PHONE_CONF_TABLE_HEAD, CONFIG_MM_VIDEO_RESOLUTION, value);

    memset(value, 0, sizeof(value));
    snprintf(value, sizeof(value), "%d", gImVideoStreamConfig[index].frameRate);
    configItemValueSet(MM_CONF_TABLE_HEAD, MM_PHONE_CONF_TABLE_HEAD, CONFIG_MM_VIDEO_FRAME_RATE, value);

    return configApply();
}

STATIC status_t cameraConfigGlobalGroupPostModifyCb(int32_t dataTableIndex)
{
    if (TRUE == gCallStreamChanged)
    {
        #ifdef __IPC_SUPPORT__
        ipcConnectProcess();
        #endif

        if (OK != imVideoCallStreamConfigSet(gCameraGlobal.callStream))
        {
            vSotInfo(cameraConfigLogName, "Call Stream[%d]Set failed", gCameraGlobal.callStream);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Call Stream[%d]Set ok", gCameraGlobal.callStream);
        }
    }
    else
    {
        /*do nothing*/
    }

    if (TRUE == gCameraLightSensorTimeChanged)
    {
        cameraLightSensorTimeSet(gCameraGlobal.lightSensorTime);
    }

    return OK;
    
}

STATIC status_t cameraConfigGlobalGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t cameraConfigGlobalGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    vSotCameraGlobal_t *group = (vSotCameraGlobal_t *)groupCacheAddr;
    char *snapState = NULL;
    char *snapInputNo = NULL;

    if (NULL == group)
    {
        vSotInfo(cameraConfigLogName, "param error!\n");
        return ERROR;
    }

    gCallStreamChanged = FALSE;
    gCaptureByInputChanged = FALSE;
    gCaptureByCallChanged = FALSE;
    gCameraLightSensorTimeChanged = FALSE;

    snapState = (group->snapState != NULL) ? group->snapState : "";
    snapInputNo = (group->snapInputNo != NULL) ? group->snapInputNo : "";

    if (group->callStream != gCameraGlobal.callStream)
    {
        gCallStreamChanged = TRUE;
    }

    if (group->lightSensorTime != gCameraGlobal.lightSensorTime)
    {
        gCameraLightSensorTimeChanged = TRUE;
    }
    
    if (NULL != gCameraGlobal.snapInputNo && 0 != strcasecmp(snapInputNo, gCameraGlobal.snapInputNo))
    {
        gCaptureByInputChanged = TRUE;
    }

    if (NULL != gCameraGlobal.snapState &&  0 != strcasecmp(snapState, gCameraGlobal.snapState))
    {
        gCaptureByCallChanged = TRUE;
    }
    
    return OK;
}

STATIC status_t cameraConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    OsdConfInfo_t osdConfig;

    if (dataTableIndex<0 || dataTableIndex>=gCameraConfDateTotalNum)
    {
        vSotInfo(cameraConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }
        
    memset(&osdConfig, 0, sizeof(OsdConfInfo_t));

    osdConfig.colour = gCameraConfig[dataTableIndex].osdColor;
    osdConfig.alpha = gCameraConfig[dataTableIndex].osdAlpha;
    osdConfig.textMode = gCameraConfig[dataTableIndex].osdText;
    osdConfig.timeMode = gCameraConfig[dataTableIndex].osdTime;
    osdConfig.textPosition = gCameraConfig[dataTableIndex].osdTextPosition;
    osdConfig.timePosition = gCameraConfig[dataTableIndex].osdTimePosition;
    osdConfig.timeNorm = gCameraConfig[dataTableIndex].osdTimeNorm;
    osdConfig.timeFormat = gCameraConfig[dataTableIndex].osdTimeFormat;
    osdConfig.weekDisplay = gCameraConfig[dataTableIndex].osdWeekDisplay;
    osdConfig.osdFont = gCameraConfig[dataTableIndex].osdTextFont;
    uStrSafeCopy(osdConfig.testInfo, sizeof(osdConfig.testInfo), gCameraConfig[dataTableIndex].osdTestInfo);
    
    if (OK != cameraOsdConfigSet(dataTableIndex, &osdConfig))
    {
        vSotInfo(cameraConfigLogName, "cameraOsdConfigSet[%d]Set failed", dataTableIndex+1);
    }
    else
    {
        vSotInfo(cameraConfigLogName, "cameraOsdConfigSet[%d]Set ok", dataTableIndex+1);
    }

    if (OK != cameraCapConfigSet(dataTableIndex))
    {
        vSotInfo(cameraConfigLogName, "cameraCapConfigSet[%d]Set failed", dataTableIndex+1);
    }
    else
    {
        vSotInfo(cameraConfigLogName, "cameraCapConfigSet[%d]Set ok", dataTableIndex+1);
    }

    if (TRUE == gWhiteBalanceChanged[dataTableIndex])
    {
        if (OK != cameraWhiteBanInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].whiteBalance))
        {
            vSotInfo(cameraConfigLogName, "WhiteBalanceMode[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "WhiteBalance[%d]ModeSet ok", dataTableIndex+1);
        }
    }
    if (TRUE == gAutoExposureChanged[dataTableIndex])
    {
        if (OK != cameraExposureInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].autoExposure, gCameraConfig[dataTableIndex].exposureTime, gCameraConfig[dataTableIndex].exposureGain))
        {
            vSotInfo(cameraConfigLogName, "Exposure[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Exposure[%d]Set ok", dataTableIndex+1);
        }
    }
    if (TRUE == gBrightnessChanged[dataTableIndex])
    {
        if (OK != cameraBrightnessInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].brightness))
        {
            vSotInfo(cameraConfigLogName, "Brightness[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Brightness[%d]Set ok", dataTableIndex+1);
        }
    }
    if ((TRUE == gContrastChanged[dataTableIndex]))
    {
        if (OK != cameraContrastInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].contrastMode, gCameraConfig[dataTableIndex].contrast))
        {
            vSotInfo(cameraConfigLogName, "Contrast[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Contrast[%d]Set ok", dataTableIndex+1);
        }
    }
    if ((TRUE == gSaturationChanged[dataTableIndex]))
    {
        if (OK != cameraSaturationInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].saturationMode, gCameraConfig[dataTableIndex].saturation))
        {
            vSotInfo(cameraConfigLogName, "Saturation[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Saturation[%d]Set ok", dataTableIndex+1);
        }
    }
    if ((TRUE == gSharpnessChanged[dataTableIndex]))
    {
        if (OK != cameraSharpnessInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].sharpnessMode, gCameraConfig[dataTableIndex].sharpness))
        {
            vSotInfo(cameraConfigLogName, "Sharpness[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Sharpness[%d]Set ok", dataTableIndex+1);
        }
    }
    if ((TRUE == gMirrorModeChanged[dataTableIndex]))
    {
        if (OK != cameraMirrorAndRotateInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].mirrorMode, gCameraConfig[dataTableIndex].rotate))
        {
            vSotInfo(cameraConfigLogName, "MirrorAndRotate[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "MirrorAndRotate[%d]Set ok", dataTableIndex+1);
        }
    }
    if (TRUE == gIrcutModeChanged[dataTableIndex])
    {
        cameraIrcutConfigChangedProcess(dataTableIndex, gCameraConfig[dataTableIndex].ircut);
    }
    if (TRUE == gWideDynamicChanged[dataTableIndex])
    {
        if (OK != cameraWideDynamicInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].daynightMode, gCameraConfig[dataTableIndex].wideDynamic))
        {
            vSotInfo(cameraConfigLogName, "WideDynamic[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "WideDynamic[%d]Set ok", dataTableIndex+1);
        }
    }
    if (TRUE == gDaynightModeChanged[dataTableIndex])
    {
        cameraDayNightModeConfigChangedProcess(dataTableIndex, gCameraConfig[dataTableIndex].daynightMode);
    }
    if (TRUE == gFillLightChanged[dataTableIndex])
    {
        cameraFillLightConfigChangedProcess(dataTableIndex, gCameraConfig[dataTableIndex].fillLight);
    }
    if (TRUE == gWideRangeChanged[dataTableIndex] || TRUE == gWideDynamicChanged[dataTableIndex])
    {
        if (OK != cameraWideRangeInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].wideDynamic, gCameraConfig[dataTableIndex].wdrRange))
        {
            vSotInfo(cameraConfigLogName, "WideRange[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "WideRange[%d]Set ok", dataTableIndex+1);
        }
    }

    if (TRUE == gBrightnessModeChanged[dataTableIndex] || TRUE == gBrightnessChanged[dataTableIndex])
    {
        if (OK != cameraBrightnessConfigChangedProcess(dataTableIndex, gCameraConfig[dataTableIndex].brightnessMode, gCameraConfig[dataTableIndex].brightness))
        {
            vSotInfo(cameraConfigLogName, "Brightness[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Brightness[%d]Set ok", dataTableIndex+1);
        }
    }

    if (TRUE == gHdrEnableChanged[dataTableIndex])
    {
        if (OK != cameraHdrEnableInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].hdrEnable))
        {
            vSotInfo(cameraConfigLogName, "HdrEnable[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "HdrEnable[%d]Set ok", dataTableIndex+1);
        }
    }

    if (TRUE == gLdcEnableChanged[dataTableIndex])
    {
        if (OK != cameraLdcEnableInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].ldcEnable))
        {
            vSotInfo(cameraConfigLogName, "LdcEnable[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "LdcEnable[%d]Set ok", dataTableIndex+1);
        }
    }

    return OK;
    
}


STATIC status_t cameraConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t cameraConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    vSotCameraConfig_t *group = (vSotCameraConfig_t *)groupCacheAddr;

    if (dataTableIndex<0 || dataTableIndex>=gCameraConfDateTotalNum)
    {
        vSotInfo(cameraConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    if (NULL == group)
    {
        vSotInfo(cameraConfigLogName, "param error!\n");
        return ERROR;
    }

    gWhiteBalanceChanged[dataTableIndex] = FALSE;
    gAutoExposureChanged[dataTableIndex] = FALSE;
    gBrightnessChanged[dataTableIndex] = FALSE;
    gContrastChanged[dataTableIndex] = FALSE;
    gSaturationChanged[dataTableIndex] = FALSE;
    gSharpnessChanged[dataTableIndex] = FALSE;
    gMirrorModeChanged[dataTableIndex] = FALSE;
    gWideDynamicChanged[dataTableIndex] = FALSE;
    gIrcutModeChanged[dataTableIndex] = FALSE;
    gDaynightModeChanged[dataTableIndex] = FALSE;
    gWideRangeChanged[dataTableIndex] = FALSE;
    gFillLightChanged[dataTableIndex] = FALSE;
    gHdrEnableChanged[dataTableIndex] = FALSE;
    gLdcEnableChanged[dataTableIndex] = FALSE;
    gBrightnessModeChanged[dataTableIndex] = FALSE;


    if (group->whiteBalance != gCameraConfig[dataTableIndex].whiteBalance)
    {
        gWhiteBalanceChanged[dataTableIndex] = TRUE;
    }
    if (group->hdrEnable != gCameraConfig[dataTableIndex].hdrEnable)
    {
        gHdrEnableChanged[dataTableIndex] = TRUE;
    }
    if (group->ldcEnable != gCameraConfig[dataTableIndex].ldcEnable)
    {
        gLdcEnableChanged[dataTableIndex] = TRUE;
    }
    if (group->brightnessMode != gCameraConfig[dataTableIndex].brightnessMode)
    {
        gBrightnessModeChanged[dataTableIndex] = TRUE;
    }
    if (group->autoExposure != gCameraConfig[dataTableIndex].autoExposure)
    {
        gAutoExposureChanged[dataTableIndex] = TRUE;
    }
    if (group->exposureTime != gCameraConfig[dataTableIndex].exposureTime)
    {
        gAutoExposureChanged[dataTableIndex] = TRUE;
    }
    if (group->exposureGain != gCameraConfig[dataTableIndex].exposureGain)
    {
        gAutoExposureChanged[dataTableIndex] = TRUE;
    }
    if (group->brightness != gCameraConfig[dataTableIndex].brightness)
    {
        gBrightnessChanged[dataTableIndex] = TRUE;
    }
    if (group->contrastMode != gCameraConfig[dataTableIndex].contrastMode)
    {
        gContrastChanged[dataTableIndex] = TRUE;
    }
    if (group->contrast != gCameraConfig[dataTableIndex].contrast)
    {
        gContrastChanged[dataTableIndex] = TRUE;
    }
    if (group->saturationMode != gCameraConfig[dataTableIndex].saturationMode)
    {
        gSaturationChanged[dataTableIndex] = TRUE;
    }
    if (group->saturation != gCameraConfig[dataTableIndex].saturation)
    {
        gSaturationChanged[dataTableIndex] = TRUE;
    }
    if (group->sharpnessMode != gCameraConfig[dataTableIndex].sharpnessMode)
    {
        gSharpnessChanged[dataTableIndex] = TRUE;
    }
    if (group->sharpness != gCameraConfig[dataTableIndex].sharpness)
    {
        gSharpnessChanged[dataTableIndex] = TRUE;
    }
    if (group->mirrorMode != gCameraConfig[dataTableIndex].mirrorMode)
    {
        gMirrorModeChanged[dataTableIndex] = TRUE;
    }
    if (group->rotate != gCameraConfig[dataTableIndex].rotate)
    {
        gMirrorModeChanged[dataTableIndex] = TRUE;
    }
    if (group->wideDynamic != gCameraConfig[dataTableIndex].wideDynamic)
    {
        gWideDynamicChanged[dataTableIndex] = TRUE;
    }
    if (group->ircut != gCameraConfig[dataTableIndex].ircut)
    {
        gIrcutModeChanged[dataTableIndex] = TRUE;
    }
    if (group->fillLight != gCameraConfig[dataTableIndex].fillLight)
    {
        gFillLightChanged[dataTableIndex] = TRUE;
    }
    if (group->daynightMode != gCameraConfig[dataTableIndex].daynightMode)
    {
        gDaynightModeChanged[dataTableIndex] = TRUE;
    }
    if (group->wdrRange != gCameraConfig[dataTableIndex].wdrRange)
    {
        gWideRangeChanged[dataTableIndex] = TRUE;
    }
    else
    {
        /*do nothing*/
    }
    
    return OK;
}

STATIC int32_t cameraConfigGroupTotalNumberGetCb()
{
    return gCameraConfDateTotalNum;
}


STATIC status_t cameraConfigOsdGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t cameraConfigOsdGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t cameraConfigOsdGroupPostModifyCb(int32_t dataTableIndex)
{
    OsdConfInfo_t osdConfig;

    if (dataTableIndex<0 || dataTableIndex>=gCameraConfDateTotalNum)
    {
        vSotInfo(cameraConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }
        
    memset(&osdConfig, 0, sizeof(OsdConfInfo_t));
    osdConfig.colour = gCameraConfig[dataTableIndex].osdColor;
    osdConfig.alpha = gCameraConfig[dataTableIndex].osdAlpha;
    osdConfig.textMode = gCameraConfig[dataTableIndex].osdText;
    osdConfig.timeMode = gCameraConfig[dataTableIndex].osdTime;
    osdConfig.textPosition = gCameraConfig[dataTableIndex].osdTextPosition;
    osdConfig.timePosition = gCameraConfig[dataTableIndex].osdTimePosition;
    osdConfig.timeNorm = gCameraConfig[dataTableIndex].osdTimeNorm;
    osdConfig.timeFormat = gCameraConfig[dataTableIndex].osdTimeFormat;
    osdConfig.weekDisplay = gCameraConfig[dataTableIndex].osdWeekDisplay;
    osdConfig.osdFont = gCameraConfig[dataTableIndex].osdTextFont;
    uStrSafeCopy(osdConfig.testInfo, sizeof(osdConfig.testInfo), gCameraConfig[dataTableIndex].osdTestInfo);
    
    if (OK != cameraOsdConfigSet(dataTableIndex, &osdConfig))
    {
        vSotInfo(cameraConfigLogName, "cameraOsdConfigSet [%d] Set failed", dataTableIndex+1);
    }
    else
    {
        vSotInfo(cameraConfigLogName, "cameraOsdConfigSet [%d] Set ok", dataTableIndex+1);
    }
    
    return OK;
    
}


STATIC status_t imVideoStreamConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t imVideoStreamConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    imVideoStreamConfigData_t *group = (imVideoStreamConfigData_t *)groupCacheAddr;
        
    if (NULL == group)
    {
        vSotInfo(cameraConfigLogName, "video param error!\n");
        return ERROR;
    }

    if (dataTableIndex<0 || dataTableIndex>=IM_VIDEO_STREAM_NUMS_MAX)
    {
        vSotInfo(cameraConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }
    
    /* 只检查分辨率配置：如果分辨率发生变化且有活跃会话，拒绝修改 */
    if (group->resolution != gImVideoStreamConfig[dataTableIndex].resolution)
    {
        if (cameraVideoStreamHasActive(0, dataTableIndex))
        {
            vSotInfo(cameraConfigLogName, "channel[%d] has active stream, reject resolution modify", dataTableIndex);
            return ERROR;
        }
    }
    
    gVideoCodecChanged[dataTableIndex] = FALSE;

    do
    {
        if (group->videoCodec != gImVideoStreamConfig[dataTableIndex].videoCodec)
        {
            gVideoCodecChanged[dataTableIndex] = TRUE;
            break;
        }
        
        if (group->frameRate != gImVideoStreamConfig[dataTableIndex].frameRate)
        {
            gVideoCodecChanged[dataTableIndex] = TRUE;
            break;
        }
        
        if (group->bitRate != gImVideoStreamConfig[dataTableIndex].bitRate)
        {
            gVideoCodecChanged[dataTableIndex] = TRUE;
            break;
        }
        
        if (group->resolution != gImVideoStreamConfig[dataTableIndex].resolution)
        {
            gVideoCodecChanged[dataTableIndex] = TRUE;
            break;
        }
        
        if (group->profile != gImVideoStreamConfig[dataTableIndex].profile)
        {
            gVideoCodecChanged[dataTableIndex] = TRUE;
            break;
        }
        
        if (group->IInterval != gImVideoStreamConfig[dataTableIndex].IInterval)
        {
            gVideoCodecChanged[dataTableIndex] = TRUE;
            break;
        }

        if (group->bitrateControl != gImVideoStreamConfig[dataTableIndex].bitrateControl)
        {
            gVideoCodecChanged[dataTableIndex] = TRUE;
            break;
        }
        
    }while(0);

    return OK;
}

STATIC status_t imVideoStreamConfigSet(int32_t dataTableIndex)
{
    videoConfInfo_t config;
    int32_t cameracont = 0;
    int32_t total = 0;
    int32_t chan = 0;
    int32_t i = 0;
    int32_t chanMax = 0;
    mmVideoSize_t vsize;

    if (dataTableIndex<0 || dataTableIndex>=IM_VIDEO_STREAM_NUMS_MAX)
    {
        vSotInfo(cameraConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }
    
    memset(&config, 0, sizeof(videoConfInfo_t));
    memset(&vsize, 0, sizeof(mmVideoSize_t));
    cameraConvertResolutionToVsize(gImVideoStreamConfig[dataTableIndex].resolution, &vsize);
    config.width = vsize.width;
    config.height = vsize.height;
    config.profile = gImVideoStreamConfig[dataTableIndex].profile;
    config.encType = gImVideoStreamConfig[dataTableIndex].videoCodec;
    config.bitrate = gImVideoStreamConfig[dataTableIndex].bitRate;
    config.fps = gImVideoStreamConfig[dataTableIndex].frameRate;
    config.iFrameIntterval = gImVideoStreamConfig[dataTableIndex].IInterval;
    config.bitrateControl = gImVideoStreamConfig[dataTableIndex].bitrateControl;

    for(i=0; i<gCameraConfDateTotalNum; i++)
    {
        chanMax = cameraMaxChannelGet(i);
        total += chanMax;
        if(dataTableIndex >= total)
        {
            continue;
        }
        else
        {
            chan = chanMax - (total - dataTableIndex);
            if (OK !=cameraVideostreamParamsSet(i, chan, &config))
            {
                vSotInfo(cameraConfigLogName, "VideoStreamParam[%d]Set failed change is[%d], camera=[%d], total=[%d]", 
                    dataTableIndex+1, chan, i, total);
            }
            else
            {
                vSotInfo(cameraConfigLogName, "VideoStreamParam[%d]Set ok change is[%d], camera=[%d], total=[%d]", 
                    dataTableIndex+1, chan, i, total);
            }
        }
    }
    
    return OK;
}

STATIC status_t imVideoStreamConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex<0 || dataTableIndex>=IM_VIDEO_STREAM_NUMS_MAX)
    {
        vSotInfo(cameraConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }
    
    if ((TRUE == gVideoCodecChanged[dataTableIndex]))
    {
        imVideoStreamConfigSet(dataTableIndex);
        
        if (dataTableIndex == gCameraGlobal.callStream)
        {
            imVideoCallStreamConfigSet(gCameraGlobal.callStream);
        }
    }
    
    return OK;
}

STATIC int32_t imVideoStreamConfigGroupTotalNumberGetCb()
{
    return gImVideoStreamConfigDataTotalNum;
}

STATIC status_t faceSettingConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}

STATIC status_t faceSettingConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t faceSettingConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex<0 || dataTableIndex>=gFaceSettingConfDateTotalNum)
    {
        vSotInfo(cameraConfigLogName, "face setting index=[%d] error.", dataTableIndex);
        return ERROR;
    }
    
    if (OK != faceSettingValueSet(dataTableIndex, &gFaceSettingConfig))
    {
        vSotInfo(cameraConfigLogName, "face config [%d]Set failed", dataTableIndex+1);
    }
    else
    {
        vSotInfo(cameraConfigLogName, "face config [%d]ModeSet ok", dataTableIndex+1);
    }
    
    return OK;
}


STATIC configGroup_t cameraConfigGlobalGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)cameraConfigGlobalGroupModifyCb, 
    (configGroupPreModifyCb)cameraConfigGlobalGroupPreModifyCb, 
    (configGroupPostModifyCb)cameraConfigGlobalGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC configGroup_t cameraConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)cameraConfigGroupModifyCb, 
    (configGroupPreModifyCb)cameraConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)cameraConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    (configGroupTotalNumberGetCb)cameraConfigGroupTotalNumberGetCb,
    },

    {1, FALSE, 
    (configGroupModifyCb)imVideoStreamConfigGroupModifyCb, 
    (configGroupPreModifyCb)imVideoStreamConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)imVideoStreamConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    (configGroupTotalNumberGetCb)imVideoStreamConfigGroupTotalNumberGetCb,
    },

    {2, FALSE, 
    (configGroupModifyCb)cameraConfigOsdGroupModifyCb, 
    (configGroupPreModifyCb)cameraConfigOsdGroupPreModifyCb, 
    (configGroupPostModifyCb)cameraConfigOsdGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC configGroup_t faceSettingConfigGroupTable[] =
{
    {0, FALSE,
    (configGroupModifyCb)faceSettingConfigGroupModifyCb,
    (configGroupPreModifyCb)faceSettingConfigGroupPreModifyCb,
    (configGroupPostModifyCb)faceSettingConfigGroupPostModifyCb,
    NULL,
    NULL,
    NULL,
    NULL,
    },
};


STATIC void cameraConfigGlobalInitByDefault()
{
    memset(&gCameraGlobal, 0, sizeof(vSotCameraGlobal_t));
    gCameraGlobal.rtspAuth = 1;
    gCameraGlobal.enableHttpPreview = 1;
    gCameraGlobal.snapKeyword = 0;
    gCameraGlobal.snapHumanoid = 0;
    gCameraGlobal.lightSensorTime = 10;

    gCameraGlobal.httpName = uStrGetCopy(CAMERA_HTTP_PREVIEW_NAME);
    gCameraGlobal.httpPwd = uStrGetCopy(CAMERA_HTTP_PREVIEW_PASSWORD);

}

STATIC void cameraConfigInitByDefault()
{
    int32_t i = 0;

    memset(&gCameraConfig, 0, (CAMERA_NUMS_MAX*sizeof(vSotCameraConfig_t)));
    for (i=0; i<CAMERA_NUMS_MAX; i++)
    {
        gCameraConfig[i].whiteBalance = 0;
        gCameraConfig[i].rotate = 0;
        gCameraConfig[i].mirrorMode = 0;
        gCameraConfig[i].autoExposure = 0;
        gCameraConfig[i].exposureTime = 0;
        gCameraConfig[i].exposureGain = 0;
        gCameraConfig[i].wideDynamic = 0;
        gCameraConfig[i].wdrRange = 0;
        gCameraConfig[i].type = 0;
        gCameraConfig[i].brightnessMode = 1;
        gCameraConfig[i].brightness = CAMERA_CONFIG_BRIGHTNESS_DEFAULT;
        gCameraConfig[i].hdrEnable = 0;
        gCameraConfig[i].ldcEnable = 0;
        gCameraConfig[i].contrastMode = 0;
        gCameraConfig[i].contrast = CAMERA_CONFIG_CONTRAST_DEFAULT;
        gCameraConfig[i].saturationMode = 0;
        gCameraConfig[i].saturation = CAMERA_CONFIG_SATURATION_DEFAULT;
        gCameraConfig[i].sharpnessMode = 0;
        gCameraConfig[i].sharpness = CAMERA_CONFIG_SHARPNESS_DEFAULT;
        gCameraConfig[i].ircut = 0;
        gCameraConfig[i].irswap = 0;
        gCameraConfig[i].fillLight = 0;
        gCameraConfig[i].daynightMode = 0;
        gCameraConfig[i].osdColor = CAMERA_CONFIG_WHITE_DEFAULT;
        gCameraConfig[i].osdAlpha = CAMERA_CONFIG_OPACITY_DEFAULT;
        gCameraConfig[i].osdText = 0;
        gCameraConfig[i].osdTime = 0;
        gCameraConfig[i].osdTimePosition = 0;
        gCameraConfig[i].osdTextPosition = 0;
        gCameraConfig[i].osdTimeFormat = 0;
        gCameraConfig[i].osdTimeNorm = 0;
        gCameraConfig[i].osdWeekDisplay = 0;
        gCameraConfig[i].osdTextFont = 0;
        uStrSafeCopy(gCameraConfig[i].osdTestInfo, sizeof(gCameraConfig[i].osdTestInfo), CAMERA_CONFIG_OSD_TEXT_INFO_DEFAULT);
        
    }
    memset(gWhiteBalanceChanged, 0, sizeof(gWhiteBalanceChanged));
    memset(gAutoExposureChanged, 0, sizeof(gAutoExposureChanged));
    memset(gBrightnessChanged, 0, sizeof(gBrightnessChanged));
    memset(gContrastChanged, 0, sizeof(gContrastChanged));
    memset(gSaturationChanged, 0, sizeof(gSaturationChanged));
    memset(gSharpnessChanged, 0, sizeof(gSharpnessChanged));
    memset(gMirrorModeChanged, 0, sizeof(gMirrorModeChanged));
    memset(gWideDynamicChanged, 0, sizeof(gWideDynamicChanged));
    memset(gIrcutModeChanged, 0, sizeof(gIrcutModeChanged));
    memset(gDaynightModeChanged, 0, sizeof(gIrcutModeChanged));
    memset(gWideRangeChanged, 0, sizeof(gWideRangeChanged));

}

/**
 * @brief 根据配置设置camera的参数
 */
status_t cameraConfigApply()
{
    int32_t i = 0;
    
    for (i=0; i<gCameraConfDateTotalNum; i++)
    {
        cameraDayNightModeConfigChangedProcess(i, gCameraConfig[i].daynightMode);
        cameraHdrEnableInternalSet(i, gCameraConfig[i].hdrEnable);
        cameraWhiteBanInternalSet(i, gCameraConfig[i].whiteBalance);
        cameraExposureInternalSet(i, gCameraConfig[i].autoExposure, gCameraConfig[i].exposureTime, gCameraConfig[i].exposureGain);
        cameraBrightnessInternalSet(i, gCameraConfig[i].brightness);
        cameraContrastInternalSet(i, gCameraConfig[i].contrastMode, gCameraConfig[i].contrast);
        cameraSaturationInternalSet(i, gCameraConfig[i].saturationMode, gCameraConfig[i].saturation);
        cameraSharpnessInternalSet(i, gCameraConfig[i].sharpnessMode, gCameraConfig[i].sharpness);
        cameraMirrorAndRotateInternalSet(i, gCameraConfig[i].mirrorMode, gCameraConfig[i].rotate);
        cameraWideDynamicInternalSet(i, gCameraConfig[i].daynightMode, gCameraConfig[i].wideDynamic);
        cameraWideRangeInternalSet(i, gCameraConfig[i].wideDynamic, gCameraConfig[i].wdrRange);
        cameraConfigOsdGroupPostModifyCb(i);
        cameraFillLightConfigChangedProcess(i, gCameraConfig[i].fillLight);
        cameraIrcutConfigChangedProcess(i, gCameraConfig[i].ircut);
        cameraBrightnessConfigChangedProcess(i, gCameraConfig[i].brightnessMode, gCameraConfig[i].brightness);
        cameraLdcEnableInternalSet(i, gCameraConfig[i].ldcEnable);
        
    }

    return OK;
}

status_t imVideoStreamConfigApply()
{
    int32_t i = 0;
    
    for (i=0; i<gImVideoStreamConfigDataTotalNum; i++)
    {
        imVideoStreamConfigSet(i);
    }
    imVideoCallStreamConfigSet(gCameraGlobal.callStream);
    return OK;
}

STATIC void imVideoStreamConfigInitByDefault()
{

    memset(&gImVideoStreamConfig, 0, sizeof(imVideoStreamConfigData_t));
    gImVideoStreamConfig[0].videoCodec = IM_VIDEO_CODEC_H264;
    gImVideoStreamConfig[0].frameRate = IM_VIDEO_FRAME_RATE_DEFALUT;
    gImVideoStreamConfig[0].bitRate = MM_VIDEO_BIT_RATE_2_MBPS;
    gImVideoStreamConfig[0].resolution = MM_VIDEO_RESOLUTION_720P;
    gImVideoStreamConfig[0].profile = MM_VIDEO_PROFILE_H264_BASELINE;
    gImVideoStreamConfig[0].IInterval = 50;
    gImVideoStreamConfig[0].bitrateControl = IM_VIDEO_BITRATE_CONTROL_VBR;

    gImVideoStreamConfig[1].videoCodec = IM_VIDEO_CODEC_H264;
    gImVideoStreamConfig[1].frameRate = IM_VIDEO_FRAME_RATE_DEFALUT;
    gImVideoStreamConfig[1].bitRate = MM_VIDEO_BIT_RATE_512_KBPS;
    gImVideoStreamConfig[1].resolution = MM_VIDEO_RESOLUTION_VGA;
    gImVideoStreamConfig[1].profile = MM_VIDEO_PROFILE_H264_BASELINE;
    gImVideoStreamConfig[1].IInterval = 50;
    gImVideoStreamConfig[1].bitrateControl = IM_VIDEO_BITRATE_CONTROL_VBR;
    memset(gVideoCodecChanged, 0, sizeof(gVideoCodecChanged));

}

STATIC void faceSettingConfigInitByDefault()
{    
    gFaceSettingConfig.motionDetection = GENERAL_LEVEL_LIVE_DETECTION;
    gFaceSettingConfig.faceCompare = TURN_OFF_LIVE_DETECTION;
    gFaceSettingConfig.maxRecognitionAngle = 30;
    gFaceSettingConfig.minIdentifiedWidth = 10;
    gFaceSettingConfig.maxIdentifiedWidth = 90;
    uStrSafeCopy(gFaceSettingConfig.captureArea, sizeof(gFaceSettingConfig.captureArea), "");
    gFaceSettingConfig.faceTracking = 1;
    gFaceSettingConfig.displayResults= 2;
    gFaceSettingConfig.identifiedInterval = 2;
    gFaceSettingConfig.failedRepeatedTimes = 2;
    gFaceSettingConfig.passesTimes = 1;
    gFaceSettingConfig.failureTimes = 3;
    gFaceSettingConfig.identifiedMode = IDENTIFIED_MODE_SINGLETON;
    gFaceSettingConfig.witnessCheck = 1;
    gFaceSettingConfig.scenePictureQuality = 1;
    gFaceSettingConfig.capturePictureQuality = 1;
    gFaceSettingConfig.facePictureDisplayMode = 0;
    
}

STATIC addr_t cameraConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotCameraGlobal_t *dataTable;

    dataTable = (vSotCameraGlobal_t *)uMalloc(sizeof(vSotCameraGlobal_t));
    if (dataTable)
    {
        *dataTable = gCameraGlobal;
        dataTable->snapRelayNo = uStrGetCopy(gCameraGlobal.snapRelayNo);
        dataTable->snapInputNo = uStrGetCopy(gCameraGlobal.snapInputNo);
        dataTable->snapState = uStrGetCopy(gCameraGlobal.snapState);
        dataTable->snapUrl = uStrGetCopy(gCameraGlobal.snapUrl);
        dataTable->snapUser = uStrGetCopy(gCameraGlobal.snapUser);
        dataTable->snapPwd = uStrGetCopy(gCameraGlobal.snapPwd);
        dataTable->httpName = uStrGetCopy(gCameraGlobal.httpName);
        dataTable->httpPwd = uStrGetCopy(gCameraGlobal.httpPwd);
    }

    return (addr_t)dataTable;
}

STATIC void cameraConfigTableDestroyCb(addr_t dataTable)
{
    vSotCameraGlobal_t *tmp;

    tmp = (vSotCameraGlobal_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->snapRelayNo);
        uFree(tmp->snapInputNo);
        uFree(tmp->snapState);
        uFree(tmp->snapUrl);
        uFree(tmp->snapUser);
        uFree(tmp->snapPwd);
        uFree(tmp->httpName);
        uFree(tmp->httpPwd);
        uFree(tmp);
    }
}

status_t cameraConfigModuleInit(int32_t nums)
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    gCameraConfDateTotalNum = nums;

    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_CAMM_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_CAMM_ALIAS);
    addModuleAlias(&moduleAlias);

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_CAMM_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    registry.dataTable = (addr_t)&gCameraGlobal;
    registry.dataTableSize = sizeof(vSotCameraGlobal_t);
    registry.dataTableTotal = &gCameraGlobalTotalNum;
    registry.itemTable = gCameraGlobalTable;
    registry.itemTotal = sizeof(gCameraGlobalTable)/sizeof(configItem_t);
    registry.groupTable = cameraConfigGlobalGroupTable;
    registry.groupTotal = sizeof(cameraConfigGlobalGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = cameraConfigGlobalInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = cameraConfigTableCopyCb;
    registry.dataTableDestoryCb = cameraConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(cameraConfigLogName, "camera global config register error!\n");
    }

    if (gCameraGlobal.rtspAuth != -1)
    {
        if (gCameraGlobal.rtspAuth == 0)
        {
            configItemValueSet(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_AUTH, "0");  
        }
        configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_ENABLE_RTSP_AUTH, "-1");
        configApply(); /* 这里不能用 configApplySave 因为可能其他模块配置还没有注册 save 会丢失配置*/
    }

    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_CAMERA_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_CAMERA_ALIAS);
    addModuleAlias(&moduleAlias);

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_CAMM_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_CAMERA_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), CONFIG_VSOT_CAMERA_PREFIX);

    registry.dataTable = (addr_t)&gCameraConfig[0];
    registry.dataTableSize = sizeof(vSotCameraConfig_t);
    registry.dataTableTotal = &gCameraConfDateTotalNum;
    registry.itemTable = gCameraConfigTable;
    registry.itemTotal = sizeof(gCameraConfigTable)/sizeof(configItem_t);
    registry.groupTable = cameraConfigGroupTable;
    registry.groupTotal = sizeof(cameraConfigGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = cameraConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(cameraConfigLogName, "camera config register error!\n");
    }
    else
    {
        /*cameraConfigApply();*/
    }

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_IM_VIDEO_STREAM_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_IM_VIDEO_STREAM_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_CAMM_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_IM_VIDEO_STREAM_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), CONFIG_IM_VIDEO_STREAM_PREFIX);

    registry.dataTable = (addr_t)&gImVideoStreamConfig[0];
    registry.dataTableSize = sizeof(imVideoStreamConfigData_t);
    registry.dataTableTotal = &gImVideoStreamConfigDataTotalNum;
    registry.itemTable = gImVideoStreamConfigTable;
    registry.itemTotal = sizeof(gImVideoStreamConfigTable)/sizeof(configItem_t);
    registry.groupTable = &cameraConfigGroupTable[1];
    registry.groupTotal = sizeof(cameraConfigGroupTable[1])/sizeof(configGroup_t);
    registry.initByDefault = imVideoStreamConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(cameraConfigLogName, "video config register error!\n");
    }
    else
    {
        /*imVideoStreamConfigApply();*/
    }

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_FACE_SETTING);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_FACE_SETTING_ALIAS);
    addModuleAlias(&moduleAlias);


    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_CAMM_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_FACE_SETTING);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");

    registry.dataTable = (addr_t)&gFaceSettingConfig;
    registry.dataTableSize = sizeof(faceSettingConfig_t);
    registry.dataTableTotal = &gFaceSettingConfDateTotalNum;
    registry.itemTable = gFaceSettingConfigTable;
    registry.itemTotal = FACE_CONFIG_ITEM_NUM;
    registry.groupTable = faceSettingConfigGroupTable;
    registry.groupTotal = sizeof(faceSettingConfigGroupTable)/sizeof(configGroup_t);

    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.initByDefault = faceSettingConfigInitByDefault;

    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(cameraConfigLogName, "face setting config register error!\n");
        return ERROR;
    }
    
    return OK;
}

status_t cameraConfigModuleUninit()
{
    moduleConfigUnregister(CONFIG_VSOT_CAMM_MODULE, "");
    moduleConfigUnregister(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST);
    moduleConfigUnregister(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST);
    moduleConfigUnregister(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_FACE_SETTING);
    return OK;
}

int32_t imCameraMode()
{   
    return gCameraGlobal.cameraMode;
}

int32_t imCameraGetCameraType(int32_t devId)
{
    if (0>devId || devId >= gCameraConfDateTotalNum)
    {
        return 0;
    }
    
    return gCameraConfig[devId].type;
}

int32_t imCameraGetIrcutMode(int32_t devId)
{
    if (0>devId || devId>=gCameraConfDateTotalNum)
    {
        return 0;
    }

    return gCameraConfig[devId].ircut;
}

int32_t imCameraGetFillLightMode(int32_t devId)
{
    if (0>devId || devId>=gCameraConfDateTotalNum)
    {
        return 0;
    }

    return gCameraConfig[devId].fillLight;
}

int32_t imCameraGetDayNightMode(int32_t devId)
{
    if (0>devId || devId>=gCameraConfDateTotalNum)
    {
        return 0;
    }

    return gCameraConfig[devId].daynightMode;
}

imVideoCodecType_e imVideoStreamCodecGet(int32_t index)
{
    if (0>index || index >= IM_VIDEO_STREAM_NUMS_MAX)
    {
        return IM_VIDEO_CODEC_H264;
    }
    
    return gImVideoStreamConfig[index].videoCodec;
}

mmVideoFrameRate_e imVideoStreamFrameRateGet(int32_t index)
{
    if (0>index || index >= IM_VIDEO_STREAM_NUMS_MAX)
    {
        return -1;
    }
    
    return gImVideoStreamConfig[index].frameRate;
}

mmVideoBitRate_e imVideoStreamBitrateGet(int32_t index)
{
    if (0>index || index >= IM_VIDEO_STREAM_NUMS_MAX)
    {
        return -1;
    }
    
    return gImVideoStreamConfig[index].bitRate;
}

mmVideoResolution_e imVideoStreamResolutionGet(int32_t index)
{
    if (0>index || index >= IM_VIDEO_STREAM_NUMS_MAX)
    {
        return -1;
    }
    
    return gImVideoStreamConfig[index].resolution;
}

mmVideoH264Profile_e imVideoStreamProfileGet(int32_t index)
{
    if (0>index || index >= IM_VIDEO_STREAM_NUMS_MAX)
    {
        return -1;
    }
    
    return gImVideoStreamConfig[index].profile;
}

int32_t imVideoStreamIFrameIntervalGet(int32_t index)
{
    if (0>index || index >= IM_VIDEO_STREAM_NUMS_MAX)
    {
        return -1;
    }
    
    return gImVideoStreamConfig[index].IInterval;
}

char *cameraConfigGetSnapshotUrl(char *url, int32_t len)
{
    if (url)
    {
        uStrSafeCopy(url, len, (NULL!=gCameraGlobal.snapUrl) ? gCameraGlobal.snapUrl : "");
    }

    return gCameraGlobal.snapUrl;
}

char *cameraConfigGetHttpPreviewPassword(char *pwd, int32_t len)
{
    if (pwd)
    {
        uStrSafeCopy(pwd, len, (NULL!=gCameraGlobal.httpPwd) ? gCameraGlobal.httpPwd : "");
    }

    return gCameraGlobal.httpPwd;
}

char *cameraConfigGetHttpPreviewUsername(char *usr, int32_t len)
{
    if (usr)
    {
        uStrSafeCopy(usr, len, (NULL!=gCameraGlobal.httpName) ? gCameraGlobal.httpName : "");
    }

    return gCameraGlobal.httpName;
}

char *cameraConfigGetSnapshotPassword(char *pwd, int32_t len)
{
    if (pwd)
    {
        uStrSafeCopy(pwd, len, (NULL!=gCameraGlobal.snapPwd) ? gCameraGlobal.snapPwd : "");
    }

    return gCameraGlobal.snapPwd;
}

char *cameraConfigGetSnapshotUsername(char *usr, int32_t len)
{
    if (usr)
    {
        uStrSafeCopy(usr, len, (NULL!=gCameraGlobal.snapUser) ? gCameraGlobal.snapUser : "");
    }

    return gCameraGlobal.snapUser;
}

/**
 * @brief 配置为0表示不启用
 */
bool_t cameraConfigGetCaptureByRelayEnable()
{
    if (NULL==gCameraGlobal.snapRelayNo || 0==strlen(gCameraGlobal.snapRelayNo))
    {
        return FALSE;
    }

    return TRUE;
}

/**
 * @brief 没有配置表示不启用
 */
bool_t cameraConfigGetCaptureByInputEnable()
{
    if (NULL==gCameraGlobal.snapInputNo || 0==strlen(gCameraGlobal.snapInputNo))
    {
        return FALSE;
    }

    return TRUE;
}

/**
 * @brief 是否开启移动侦测抓拍
 */
bool_t cameraConfigGetCaptureByVmdEnable()
{
    if (gCameraGlobal.snapVMD)
    {
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief 抓拍保存方式
 */
int32_t cameraConfigGetCaptureSaveMode()
{
    return gCameraGlobal.snapSaveMode;
}

/**
 * @brief 是否开启关键字抓拍
 */
bool_t cameraConfigGetCaptureByKeywordEnable()
{
    if (gCameraGlobal.snapKeyword)
    {
        return TRUE;
    }

    return FALSE;
}

bool_t cameraConfigGetCaptureByHumanoidEnable()
{
    if (gCameraGlobal.snapHumanoid)
    {
        return TRUE;
    }

    return FALSE;
}

/**
 * @brief 获取抓拍是否启用了指定的继电器触发
 */
bool_t cameraConfigCheckCaptureByRelay(char* relay)
{	
    if (NULL==relay || 0==strlen(relay))
    {
        return FALSE;
    }
	
    if (NULL==gCameraGlobal.snapRelayNo || 0==strlen(gCameraGlobal.snapRelayNo))
    {
        return FALSE;
    }

    if (strstr(gCameraGlobal.snapRelayNo, relay) || strstr(relay, gCameraGlobal.snapRelayNo))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }

}

/**
 * @brief 获取抓拍是否启用了指定的输入口触发
 */
bool_t cameraConfigCheckCaptureByInput(char *input)
{
    if (NULL==input || 0==strlen(input))
    {
        return FALSE;
    }

    if (NULL==gCameraGlobal.snapInputNo || 0==strlen(gCameraGlobal.snapInputNo))
    {
        return FALSE;
    }

    if (strstr(gCameraGlobal.snapInputNo, input))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }

}

/**
 * @brief 没有配置表示不启用
 */
bool_t cameraConfigGetCaptureCallEnable()
{
    if (NULL==gCameraGlobal.snapState || 0==strlen(gCameraGlobal.snapState))
    {
        return FALSE;
    }

    return TRUE;
}

/**
 * @brief 获取指定的输出口是否启用了指定的通话状态触发
 */
bool_t cameraConfigCheckCaptureCallState(char *state)
{
    if (NULL==state || 0==strlen(state))
    {
        return FALSE;
    }

    if (NULL==gCameraGlobal.snapState || 0==strlen(gCameraGlobal.snapState))
    {
        return FALSE;
    }

    if (uStrCaseStr(gCameraGlobal.snapState, state))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }

}

status_t imCameraOsdConfigGet(int32_t devId, OsdConfInfo_t *osdConfig)
{
    if (devId < 0 || devId >= gCameraConfDateTotalNum)
    {
        vSotInfo(cameraConfigLogName, "index=[%d] error.", devId);
        return ERROR;
    }

    osdConfig->colour = gCameraConfig[devId].osdColor;
    osdConfig->alpha = gCameraConfig[devId].osdAlpha;
    osdConfig->textMode = gCameraConfig[devId].osdText;
    osdConfig->timeMode = gCameraConfig[devId].osdTime;
    osdConfig->textPosition = gCameraConfig[devId].osdTextPosition;
    osdConfig->timePosition = gCameraConfig[devId].osdTimePosition;
    osdConfig->timeNorm = gCameraConfig[devId].osdTimeNorm;
    osdConfig->timeFormat = gCameraConfig[devId].osdTimeFormat;
    osdConfig->weekDisplay = gCameraConfig[devId].osdWeekDisplay;
    osdConfig->osdFont = gCameraConfig[devId].osdTextFont;
    uStrSafeCopy(osdConfig->testInfo, sizeof(osdConfig->testInfo), gCameraConfig[devId].osdTestInfo);

    return OK;
}

vSotCameraConfig_t *imCameraConfigGet()
{
    return gCameraConfig;
}

imVideoStreamConfigData_t *imVideoStreamConfigGet()
{
    return gImVideoStreamConfig;
}

/**
 * @brief 服务器类型
 */
int32_t cameraConfigGetSnapshotServerType()
{
    return gCameraGlobal.snapServerType;
}