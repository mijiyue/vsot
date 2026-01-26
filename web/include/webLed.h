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

RLSTATUS webLedEnableCardLedWrite(environment *pEnv,void *pObject,	void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInSavePowerWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInUsingModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInRingModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInNetErrorModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInSipFailModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInSipSuccessModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedDefaultModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedOutputWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInCleanModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInPresenceWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInTryingModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);


void webLedConfigCardLedRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigInSavePowerRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigInUsingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigInRingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigInNetErrorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigSipFailRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigSipSuccessRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedDefaultRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedOutputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedInCleanModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedInPresenceRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webLedConfigInTryingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);


RLSTATUS webLedInRingColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedInRingColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webLedConfigInNetworkColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedConfigInNetworkColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webLedConfigInUsingColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedConfigInUsingColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webLedConfigInSipFailColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedConfigInSipFailColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webLedInSipSusColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedInSipSusColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webLedDefaultColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedDefaultColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webLedInCleanModeColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedInCleanModeColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webLedInPresenceColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedInPresenceColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webLedSavePowerTimeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedSavePowerTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webBacklightSenseDisWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webBacklightSenseDisRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void egsLedIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS egsLedIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void egsLedNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS webLedConfigOutputColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedConfigOutputColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webLedMuteRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webLedMuteWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedConfigMuteColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webLedConfigMuteColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webLedDndRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webLedDndWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedConfigDndColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webLedConfigDndColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS webLedInTryingColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webLedInTryingColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);


#ifdef __cplusplus
}
#endif

#endif

