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

void webMotionDetectionSupportRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webMotionDetectionEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webMotionDetectionEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);

void webMotionDetectionRangeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webMotionDetectionRangeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);

void webMotionDetectionDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webMotionDetectionDurationWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);

void webMotionDetectionDssKeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webMotionDetectionDssKeyWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);

void webMotionDetectionSendSmsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webMotionDetectionSendSmsWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);

void webMotionDetectionRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
RLSTATUS webMotionDetectionRingTypeWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

/*input module*/
void webInputModuleIndexInit();
void webInputModuleNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputModuleIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webInputModuleAlarmDelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputModuleAlarmDelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webInputModuleNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputModuleRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputModuleNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webInputModuleEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputModuleEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);

void webInputModulePageModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputModulePageModeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);

void webInputModuleArmedDelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputModuleArmedDelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

/*input zone*/
void webInputAlarmModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputAlarmModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);

void webInputZoneTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputZoneTypeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);

void webInputZoneAlarmRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputZoneAlarmWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);


/*input logs*/
void webInputLogInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputLogTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputLogDelAll(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webInputLogPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputLogPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputLogPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
extern void webInputLogTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

extern void webInputLogIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void webInputLogStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void webInputLogTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void webInputLogNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void webInputLogTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);


void webInputAlarmNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputIONumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webInputAlarmIndexInit();
void webInputAlarmNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webInputDssKeyNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif

