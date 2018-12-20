

#ifndef _VSOT_WEB_OUTPUT_H_
#define _VSOT_WEB_OUTPUT_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webOutputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputIndexInit();
void webOutputNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputStateWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webOutputDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputDurationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputByInputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputByInputWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webOutputDtmfEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputDtmfEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputDtmfCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputDtmfCodeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputDtmfResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputDtmfResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webDtmfResetByRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webDtmfResetByWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webOutputUriEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputUriEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputUriValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputUriValueWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputUriResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputUriResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputSmsEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputSmsEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputSmsCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputSmsCodeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputSmsResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputSmsResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputRingTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputRingNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webDtmfRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webDtmfRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
int32_t webUriRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webUriRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
int32_t webSmsRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webSmsRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webOutputRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputCallStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
int32_t webOutputCallStateWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webOutputRingIndexPlusRead();


#ifdef __cplusplus
}
#endif

#endif

