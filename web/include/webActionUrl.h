/**
 * @file webActionUrl.h
 * @brief web imCti模块提供的API
 * @author Shawn 2019-01-23
 */
#ifndef _VSOT_WEB_ACTION_URL_H_
#define _VSOT_WEB_ACTION_URL_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webActionUrlIndexInit();
void webActionUrlIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webActionUrlIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webActionUrlInputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webActionUrlInputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webActionUrlInputWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webActionUrlInputRstRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webActionUrlInputRstWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

void webActionUrlOutputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webActionUrlOutputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webActionUrlOutputWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webActionUrlOutputRstRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webActionUrlOutputRstWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

void webActionUrlTamperRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webActionUrlTamperWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

void webActionUrlUartRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webActionUrlUartWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

void webActionUrlDsskeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webActionUrlDsskeyWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

void webActionUrlNoiseRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webActionUrlNoiseWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

void webActionUrlVMDRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webActionUrlVMDWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif

