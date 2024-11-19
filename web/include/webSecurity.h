
#ifndef _VSOT_WEB_SECURITY_H_
#define _VSOT_WEB_SECURITY_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webEnableLogsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webEnableLogsWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webRingDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webRingDurationWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webServerAddrRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webServerAddrWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webSecurityMassageRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webSecurityMassageWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webSecurityPassWordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webSecurityPassWordWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webInputAlarmRingDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputAlarmRingDurationWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif
