/**
 * @file rtspMainApi.h
 * @brief rtsp Server提供给外界的接口以及结构定义
 * @author zongpeng,li 2024-11-12
 */

#ifndef _RTSP_MAIN_API_H_
#define _RTSP_MAIN_API_H_
#include "mmApi.h"
#include "cameraApi.h"



#ifdef __cplusplus
extern "C" {
#endif

typedef imVideoCodecType_e (*vSotRtspVideoStreamCodecGetCb)(int32_t index);

typedef mmVideoResolution_e (*vSotRtspVideoStreamResolutionGetCb)(int32_t index);

typedef void (*vSotRtspConvertResolutionToVsizeCb)(mmVideoResolution_e resolution, mmVideoSize_t* vsize);

typedef float (*vSotRtspGetH264LevelByVideoResolutionCb)(mmVideoResolution_e resolution);

typedef mmVideoFrameRate_e (*vSotRtspVideoStreamFrameRateGetCb)(int32_t index);

typedef mmVideoBitRate_e (*vSotRtspVideoStreamBitrateGetCb)(int32_t index);

typedef int32_t (*vSotRtspVideoStreamIFrameIntervalGetCb)(int32_t index);

typedef mmVideoH264Profile_e (*vSotRtspVideoStreamProfileGetCb)(int32_t index);

typedef int (*vSotRtspH264ProfileLevelGetCb)(mmVideoH264Profile_e profile);

typedef status_t (*vSotRtspVideoStreamConfigOptionGetCb)(int32_t devId, int32_t chan, cameraStreamConfigOptions_t *param);

typedef int (*vSotRtspGetCameraTypeCb)(int32_t devId);

typedef struct 
{
    vSotRtspVideoStreamCodecGetCb              rtspVideoStreamCodecGetCb;
    vSotRtspVideoStreamResolutionGetCb         rtspVideoStreamResolutionGetCb;
    vSotRtspConvertResolutionToVsizeCb         rtspConvertResolutionToVsizeCb;
    vSotRtspGetH264LevelByVideoResolutionCb    rtspGetH264LevelByVideoResolutionCb;
    vSotRtspVideoStreamFrameRateGetCb          rtspVideoStreamFrameRateGetCb;
    vSotRtspVideoStreamBitrateGetCb            rtspVideoStreamBitrateGetCb;
    vSotRtspVideoStreamIFrameIntervalGetCb     rtspVideoStreamIFrameIntervalGetCb;
    vSotRtspVideoStreamProfileGetCb            rtspVideoStreamProfileGetCb;
    vSotRtspH264ProfileLevelGetCb              rtspH264ProfileLevelGetCb;
    vSotRtspVideoStreamConfigOptionGetCb       rtspVideoStreamConfigOptionGetCb;
    vSotRtspGetCameraTypeCb                    rtspGetCameraTypeCb;

}rtspVideoInfoRegister_t;


status_t rtspVideoInfoRegisterCb(rtspVideoInfoRegister_t *rtspCbRegister);
/**
 * @brief rtsp server模块初始化处理
 * @param void
 * @return OK/ERROR
 */
status_t rtspServerModuleInit();
void add_time_stamp(char *b);
status_t rtspServerMmaRegister(mmStreamOps_t *streamOps, mmDeviceOps_t *DeviceOps);

status_t rtspServerUrlGet(char *url, int32_t size, int32_t index);
status_t rtspConfigModuleInit();


#ifdef __cplusplus
}
#endif

#endif


