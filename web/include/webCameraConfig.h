/**
 * @file webCameraConfig.h
 * @brief webCamera配置的API
 * @author Tom 2019-07-23
 */
 
#ifndef _VSOT_WEB_CAMERACONFIG_H_
#define _VSOT_WEB_CAMERACONFIG_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webCameraNumIndexInit();
void webCameraNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraWDRRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraWDRWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraConfigContrastModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigSaturationModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigSharpnessModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraSharpnessRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraSharpnessWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraSaturationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraSaturationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraContrstRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraContrstWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraBrightnessRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraBrightnessWrite(environment *pEnv,void *pObject,	void *pInputBuf, sbyte *pArgs);
void webCameraExposureGainRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraExposureGainWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraExposureTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraExposureTimeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraConfigWideDynamiModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigExposureModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigWhiteBalanceModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigEnableRotateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigEnableMirrorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraWhiteBalanceModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraExposureModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraWideDynamicModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraEnableMirrorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraEnableRotateWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraContrastModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraSaturationModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraSharpnessModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);



#ifdef __cplusplus
}
#endif

#endif
