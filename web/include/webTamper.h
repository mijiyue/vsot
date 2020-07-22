

#ifndef _VSOT_WEB_TAMPER_H_
#define _VSOT_WEB_TAMPER_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webTamperSupportRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webTamperEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webTamperEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webTamperCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webTamperCodeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webTamperResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webTamperResetWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
RLSTATUS webTamperRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webTamperStatusResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webTamperStatusResetWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);


#ifdef __cplusplus
}
#endif

#endif

