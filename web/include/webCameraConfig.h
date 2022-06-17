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

#define WEB_VSOT_CAMERA_LEN   15

void webCameraNumIndexInit();
void webCameraSnapshotNumIndexInit();

void webCameraInputIndexInit();
void webCameraInputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraInputNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraInputIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webCameraNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraSnapshotNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webCameraIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraSnapshotIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webCameraVideoStreamNumIndexInit();
void webCameraVideoStreamNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraVideoStreamNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraVideoStreamIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraVideoStreamNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraVideoStreamCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webCameraWDRRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraWDRWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraConfigContrastModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigSaturationModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigSharpnessModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webCameraConfigOsdColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigEnableOsdTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigEnableOsdTextRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigOsdTimePositionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigOsdTextPositionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigOsdWeekDisplayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigOsdTimeNormRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigOsdTextFontRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigOsdTimeFormatRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigIRCutModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigIRSwapModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webVideoConfigMainVideoCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webVideoConfigMainEncodeProfileRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webVideoConfigMainEncFRateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webVideoConfigMainEncBitRateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webVideoConfigMainEncResolutionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webVideoConfigMainEncBitrateControlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webVideoResolutionInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webVideoResolutionNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webVideoResolutionIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webVideoResolutionIndexPlusRead();
void webVideoResolutionNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigFillLightRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webVideoEncInitIFrameIntervalRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraEncInitIFrameIntervalWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraTextInfoRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraTextInfoWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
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
void webCameraOsdAlphaValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraOsdAlphaValueWrite(environment *pEnv,void *pObject,	void *pInputBuf, sbyte *pArgs);
void webCameraConfigWideDynamiModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigExposureModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigWhiteBalanceModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigEnableRotateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigEnableMirrorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCameraConfigDaynightModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraWhiteBalanceModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraExposureModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraWideDynamicModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraEnableMirrorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraEnableRotateWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraContrastModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraSaturationModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraSharpnessModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraDaynightModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraCallStreamWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraCallStreamRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webCameraOsdColorModeModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraEnableOsdTimeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraEnableOsdTextWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraOsdTimePositionModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraOsdTextPositionModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraOsdTimeWeekDisplayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraOsdTimeNormWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraOsdTextFontWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraOsdTimeFormatModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraIRCutModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCameraIRswapModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webVideoMainVideoCodeModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webVideoMainEncodeProfileModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webVideoMainEncFrameRateModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webVideoMainEncBitRateModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webVideoMainEncResolutionModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webVideoMainEncBitrateControlModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webRtspMainStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webRtspSubStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraFillLightWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webRtspH265MainStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webRtspH265SubStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webCameraEnableOnvifRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraEnableOnvifWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webCameraEnableOnvifAuthRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraEnableOnvifAuthWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webCameraEnableRtspAuthRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraEnableRtspAuthWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);


void webCameraSnapshotByInputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraSnapshotByInputWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webCameraSnapshotCallStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraSnapshotCallStateWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webCameraSnapshotServerUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraSnapshotServerUrlWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webCameraSnapshotUserNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraSnapshotUserNameWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webCameraSnapshotPasswordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraSnapshotPasswordWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webCameraSnapshotByVMDRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraSnapshotByVMDWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);

void webCameraSnapshotSaveRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraSnapshotSaveWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webCameraTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraTypeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webNativeCameraModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webNativeCameraModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webCameraStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void ReadCameraType(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void ReadCameraMode(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webCameraEnableMjepgWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraEnableMjepgRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webCameraHttpPreviewUserNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraHttpPreviewUserNameWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webCameraHttpPreviewUserPasswordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraHttpPreviewUserPasswordWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webSDCardInfoRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif
