/**
 * @file webEgs.h
 * @brief webEGS配置的API
 * @author Tom 2020-03-31
 */
 
#ifndef _WEB_EGS_H_
#define _WEB_EGS_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"
#include "egsDbApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

RLSTATUS egsDefaultLoadWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS egsDefaultAddWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS egsDefaultDeleteWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS egsDefaultDeleteAllWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS egsDefaultModifyWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);


void egsLogTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void egsLogPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
    
void egsLogPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsLogPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

extern void egsLogTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsLogRelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsLogResultRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsLogTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsLogNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsLogExtraRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsLogTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

extern void egsProfileTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsProfileIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsProfileTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsProfileNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsProfileDateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsProfileTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsProfileIssTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsProfileAllNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

RLSTATUS egsPwdAdd(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS egsPwdChange(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
RLSTATUS egsPwdDel(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsPwdTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void egsPwdPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void egsPwdPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsPwdPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
extern void egsPwdTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsPwdIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsPwdTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsPwdRelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsPwdModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsPwdTimesRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsPwdNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsPwdPwdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsPwdNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsPwdProfileRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsPwdIssTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);



void egsCardTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void egsCardPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void egsCardPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsCardPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
extern void egsCardTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsCardIdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsCardTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsCardRelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsCardModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsCardTimesRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsCardNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsCardNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsCardProfileRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsCardIssTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);


void egsRelay1ModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsRelay1ModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsRelay2ModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsRelay2ModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsRelay1DutationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsRelay1DutationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsRelay2DutationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsRelay2DutationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsRelay2FollowRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsRelay2FollowWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsRelay2DelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsRelay2DelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsRfidFormatRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsRfidFormatWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsWiegandFormatRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsWiegandFormatWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsOpenHangupRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsOpenHangupWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsHangupDelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsHangupDelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsWiegandModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsWiegandModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsPhantomPwdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsPhantomPwdWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);


void egsEnableDoorSensor1Read(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsEnableDoorSensor1Write(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsEnableDoorSensor2Read(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsEnableDoorSensor2Write(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsDoorSensor1ModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsDoorSensor1ModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsDoorSensor2ModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsDoorSensor2ModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsDoorSensor1DelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsDoorSensor1DelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsDoorSensor2DelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsDoorSensor2DelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void egsRelay1StatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void egsRelay2StatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void egsDoorSensor1StatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void egsDoorSensor2StatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsRelayCtrlWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);


#ifdef __cplusplus
}
#endif

#endif
