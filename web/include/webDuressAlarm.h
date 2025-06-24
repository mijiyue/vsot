
#ifndef _VSOT_WEB_DURESS_H_
#define _VSOT_WEB_DURESS_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webDuressAlarmPwdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webDuressAlarmPwdWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

RLSTATUS webDuressAlarmSendSmsWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webDuressAlarmSendSmsRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );

RLSTATUS webDuressAlarmDsskeyWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webDuressAlarmDsskeyTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webDuressAlarmDssKeyNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webDuressAlarmDsskeySelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webDuressAlarmDsskeyNameGet( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webDuressAlarmDsskeyTabIndexPlusRead();




#ifdef __cplusplus
}
#endif

#endif

