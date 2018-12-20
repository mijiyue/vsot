
#ifndef _VSOT_WEB_SECURITY_H_
#define _VSOT_WEB_SECURITY_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webRingDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webRingDurationWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webServerAddrRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webServerAddrWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif
