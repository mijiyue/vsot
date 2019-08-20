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
    
}cameraCbRegistry_t;

/**
 * @brief 产品注册回调给camera，camera后续的请求通过此回调通知产品执行特定指令
 * @param cb 产品处理camera指令的回调函数
 * @return OK/ERROR 成功/失败
 */
int32_t cameraSetParameterCbRegister(cameraCbRegistry_t *CamCbRegistry);

#ifdef __cplusplus
 }
#endif
 
#endif
