/**
 * @file onvifMain.h
 * @brief onvif 模块注册初始化接口定义
 * @author Zhanglei 2024-12-12
 */


#ifndef _ONVIF_MAIN_H_
#define _ONVIF_MAIN_H_

#include "coreBaseTypes.h"
#include "cameraApi.h"
#include "mmDefs.h"

#ifdef __cplusplus
extern "C"
{
#endif

imVideoCodecType_e onvifVideoStreamCodecGet(int32_t index);

mmVideoResolution_e onvifVideoStreamResolutionGet(int32_t index);

void onvifConvertResolutionToVsize(mmVideoResolution_e resolution, mmVideoSize_t* vsize);

float onvifGetH264LevelByVideoResolution(mmVideoResolution_e resolution);

mmVideoFrameRate_e onvifVideoStreamFrameRateGet(int32_t index);

mmVideoBitRate_e onvifVideoStreamBitrateGet(int32_t index);

int32_t onvifVideoStreamIFrameIntervalGet(int32_t index);

mmVideoH264Profile_e onvifVideoStreamProfileGet(int32_t index);

int onvifH264ProfileLevelGet(mmVideoH264Profile_e profile);

status_t onvifVideoStreamConfigOptionGet(int32_t devId, int32_t chan, cameraStreamConfigOptions_t *param);

status_t onvifVideoRtspServerUrlGet(char *url, int32_t size, int32_t index);

typedef imVideoCodecType_e (*vSotOnvifVideoStreamCodecGetCb)(int32_t index);

typedef mmVideoResolution_e (*vSotOnvifVideoStreamResolutionGetCb)(int32_t index);

typedef void (*vSotOnvifConvertResolutionToVsizeCb)(mmVideoResolution_e resolution, mmVideoSize_t* vsize);

typedef float (*vSotOnvifGetH264LevelByVideoResolutionCb)(mmVideoResolution_e resolution);

typedef mmVideoFrameRate_e (*vSotOnvifVideoStreamFrameRateGetCb)(int32_t index);

typedef mmVideoBitRate_e (*vSotOnVifVideoStreamBitrateGetCb)(int32_t index);

typedef int32_t (*vSotOnvifVideoStreamIFrameIntervalGetCb)(int32_t index);

typedef mmVideoH264Profile_e (*vSotOnvifVideoStreamProfileGetCb)(int32_t index);

typedef int (*vSotOnvifH264ProfileLevelGetCb)(mmVideoH264Profile_e profile);

typedef status_t (*vSotOnvifVideoStreamConfigOptionGetCb)(int32_t devId, int32_t chan, cameraStreamConfigOptions_t *param);

typedef status_t (*vSotOnvifVideoRtspServerUrlGetCb)(char *url, int32_t size, int32_t index);

typedef struct 
{
    vSotOnvifVideoStreamCodecGetCb              onvifVideoStreamCodecGetCb;
    vSotOnvifVideoStreamResolutionGetCb         onvifVideoStreamResolutionGetCb;
    vSotOnvifConvertResolutionToVsizeCb         onvifConvertResolutionToVsizeCb;
    vSotOnvifGetH264LevelByVideoResolutionCb    onvifGetH264LevelByVideoResolutionCb;
    vSotOnvifVideoStreamFrameRateGetCb          onvifVideoStreamFrameRateGetCb;
    vSotOnVifVideoStreamBitrateGetCb            onVifVideoStreamBitrateGetCb;
    vSotOnvifVideoStreamIFrameIntervalGetCb     onvifVideoStreamIFrameIntervalGetCb;
    vSotOnvifVideoStreamProfileGetCb            onvifVideoStreamProfileGetCb;
    vSotOnvifH264ProfileLevelGetCb              onvifH264ProfileLevelGetCb;
    vSotOnvifVideoStreamConfigOptionGetCb       onvifVideoStreamConfigOptionGetCb;
    vSotOnvifVideoRtspServerUrlGetCb            onvifVideoRtspServerUrlGetCb;

}onvifVideoInfoRegister_t;


status_t onvifInfoRegisterCb(onvifVideoInfoRegister_t *onvifCbRegister);

status_t onvifServerModuleInit();
status_t onvifServerModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif
