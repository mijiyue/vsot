

#ifndef _VSOT_WEB_TAMPER_H_
#define _VSOT_WEB_TAMPER_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webTamperNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webTamperEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webTamperEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webTamperCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webTamperCodeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webTamperResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webTamperResetWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
int32_t webTamperRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);


#ifdef __cplusplus
}
#endif

#endif

