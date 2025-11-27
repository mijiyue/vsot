

#ifndef _VSOT_WEB_OUTPUT_H_
#define _VSOT_WEB_OUTPUT_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webDoorNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webOutputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputIndexInit();
void webOutputNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputStateWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webOutputDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputDurationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webInputDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webInputDurationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webDescriptionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webDescriptionWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputByInputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputByInputWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webOutputDtmfEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputDtmfEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputDtmfCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputDtmfCodeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputDtmfResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputDtmfResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webDtmfResetByRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webDtmfResetByWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webOutputUriEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputUriEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputUriValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputUriValueWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputUriResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputUriResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputSmsEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputSmsEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputSmsCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputSmsCodeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputSmsResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputSmsResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputDssKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputDssKeyIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputDssKeyPlusRead();
void webOutputWirelessKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputWirelessKeyNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputWirelessKeyIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputWirelessKeyPlusRead();
void webOutputKeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputRingTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputRingNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webDtmfRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webDtmfRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
RLSTATUS webUriRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webUriRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
RLSTATUS webSmsRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webSmsRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
RLSTATUS webDsskeyRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webDsskeyRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webOutputRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOutputCallStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputCallStateWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webOutputByDsskeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputByDsskeyWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webOutputConfigCallStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputConfigCallStateWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputCallEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputCallEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputInterlockEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputInterlockEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputEnableSipRegisterFailRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputEnableSipRegisterFailWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputWaitingTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputWaitingTimeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void webOutputSipResetCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputSipResetCodeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webOutputSipLineRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputSipLineWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webDssKeyConditionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webDssKeyConditionWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

void webOutputHangupEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputHangupEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void webOutputHangupDelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOutputHangupDelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

void webOutputRingIndexPlusRead();

void webOpenSuccessPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOpenSuccessPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOpenDoorSuccessPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webOpenSuccessPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webOpenSuccessPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOpenFailedPromptingIndexPlusPlusRead();

void webOpenFailedPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOpenFailedPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webOpenDoorFailedPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webOpenFailedPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webOpenFailedPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webOpenSuccessPromptingIndexPlusPlusRead();

void webCloseDoorPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCloseDoorPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webCloseDoorPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webCloseDoorPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webCloseDoorPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webCloseDoorPromptingIndexPlusPlusRead();

void webIssuingSuccessPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webIssuingSuccessPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webIssuingSuccessPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webIssuingSuccessPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webIssuingSuccessPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webIssuingSuccessPromptingIndexPlusPlusRead();

void webIssuingFailedPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webIssuingFailedPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webIssuingFailedPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webIssuingFailedPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webIssuingFailedPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webIssuingFailedPromptingIndexPlusPlusRead();

void webRevokeCardPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webRevokeCardPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webRevokeCardPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webRevokeCardPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webRevokeCardPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webRevokeCardPromptingIndexPlusPlusRead();

void webRevokeCardFailedPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webRevokeCardFailedPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webRevokeCardFailedPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webRevokeCardFailedPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webRevokeCardFailedPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webRevokeCardFailedPromptingIndexPlusPlusRead();

void webDoorSensorPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webDoorSensorPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webDoorSensorPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void webDoorSensorPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void webDoorSensorPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webDoorSensorPromptingIndexPlusPlusRead();


void egsLogInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void egsLogTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS egsLogDelAll(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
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
extern void egsLogReasonRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void egsLogEndRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif

