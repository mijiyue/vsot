/**
 * @file webCallConfig.h
 * @brief web 通话超时挂断的API
 * @author Tom 2019-06-11
 */
#ifndef _VSOT_WEB_CALLCONFIG_H_
#define _VSOT_WEB_CALLCONFIG_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define IM_TALK_DURATION_VALUE_DEFAULT 120/*单位秒*/

void webCallConfigTalkDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCallConfigTalkDurationWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webCallConfigLimitTalkRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCallConfigLimitTalkWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCallConfigEnableTamperAlarmRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCallConfigEnableTamperAlarmWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCallConfigEnableLineinRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCallConfigEnableLineinWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCallConfigEnableLineoutRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCallConfigEnableLineoutWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCallConfigLineoutTriggerStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCallConfigLineoutTriggerStateWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void ReadAECState(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS WriteAECState(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCallConfigSpeakerSelectModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCallConfigSpeakerSelectModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCallConfigSpeakerPowerValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCallConfigSpeakerPowerValueWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCameraModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCameraModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCallConfig3wSpakerTriggerStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCallConfig3wSpakerTriggerStateWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webCallConfigEnable3wSpakerWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webCallConfigEnable3wSpakerRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);


#ifdef __cplusplus
}
#endif

#endif
