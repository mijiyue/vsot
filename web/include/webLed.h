/**
 * @file webLed.h
 * @brief web input模块提供的API
 * @author Candy 2018-12-04
 */
#ifndef _VSOT_WEB_LED_H_
#define _VSOT_WEB_LED_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

RLSTATUS webLedInUsingModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInRingModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInNetErrorModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInSipFailModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInSipSuccessModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webLedConfigInUsingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigInRingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigInNetErrorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigSipFailRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigSipSuccessRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif

