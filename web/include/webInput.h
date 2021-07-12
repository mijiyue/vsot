/**
 * @file webInput.h
 * @brief web input模块提供的API
 * @author Candy 2018-12-04
 */
#ifndef _VSOT_WEB_INPUT_H_
#define _VSOT_WEB_INPUT_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 获取输入口个数
 */
void webInputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputIndexInit();
void webInputNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webInputModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webInputDssKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputSwitchKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputSensorKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webDssKeyNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputDssKeyIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputSendSmsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputDssKeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputSendSmsWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
RLSTATUS webInputDssKeyWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webInputRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webTamperRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webInputNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputNameWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webInputRestCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputRestCodeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webTypeTabIndexPlusRead();
void webInputDssKeyPlusRead();


#ifdef __cplusplus
}
#endif

#endif

