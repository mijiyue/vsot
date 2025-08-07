
#ifndef _VSOT_WEB_SERIAL_H_
#define _VSOT_WEB_SERIAL_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webEnableTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webEnableTypeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webBaudRateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webBaudRateWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webIntervalRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webIntervalWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webSerialUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webSerialUrlWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif