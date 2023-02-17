/**
 * @file webLed.h
 * @brief web noise模块提供的API
 * @author JI.Li  2018-12-04
 */

#ifndef _VSOT_WEB_NOISE_H_
#define _VSOT_WEB_NOISE_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webNoiseEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webNoiseEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webNoiseDetectionDurRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webNoiseDetectionDurWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webNoiseDecibelRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webNoiseDecibelWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webNoiseRingIntervalRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webNoiseRingIntervalWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

RLSTATUS webNoiseSendSmsWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webNoiseSendSmsRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );

RLSTATUS webNoiseDsskeyWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webNoiseDsskeyTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webNoiseDssKeyNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webNoiseDsskeySelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webNoiseDsskeyNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webNoiseDsskeyTabIndexPlusRead();


RLSTATUS webNoiseRingWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webNoiseRingTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webNoiseRingNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webNoiseRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webNoiseRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webNoiseRingTabIndexPlusRead();


#ifdef __cplusplus
}
#endif

#endif

