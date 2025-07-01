#ifndef _BROADCAST_WEB_H_
#define _BROADCAST_WEB_H_

#include "bcastMain.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

ulist_t *bcastUpgradeRingFileListGet(void);
extern void bcastLineInSupportRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

/***                                  bcast dest                                 ***/
extern void bcastDestTblInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastDestNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastDestReadIndexShow(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastDestReadNameShow(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS bcastDestWriteNameShow(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastDestReadAddrShow(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS bcastDestWriteAddrShow(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastDestReadPortShow(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS bcastDestWritePortShow(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
RLSTATUS bcastDestWriteCodecShow(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void bcastDestCodecNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastDestReadTabIndexPlus();

/***                                 bcast pattern                                ***/
void bcastPatternNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastPatternNameWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
RLSTATUS bcastPatternRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void bcastPatternRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void bcastPatternTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastPatternNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastPatternReadIndexShow(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastPatternTabIndexPlus(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS bcastPatternIndexWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void bcastPatternGroupIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

/***                                  bcast sip                                ***/
extern RLSTATUS bcastSipListEnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastSipListEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastSipIndexWebInit();
void bcastSipNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastSipWebNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastSipWebEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastSipWebEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void bcastSipWebNumerRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastSipWebNumerWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void bcastSipWebDTMFRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastSipWebDTMFWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void bcastSipListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastSipAddrWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void bcastSipAddrRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void BcastSipPlusRead();
RLSTATUS bcastSipModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void bcastSipPatternInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastSipAddrSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastSipPatternRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void BcastSipModePlusRead();
void BcastLocalPlayEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastSipDirectionWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void bcastSipDirectionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastSipRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void bcastSipRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastSipRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void BcastSipRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void bcastSipRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastSipTypeTabIndexPlusRead();
void bcastSipIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastAddrIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
status_t bcastWebModuleInit();
extern RLSTATUS bcastSipActionWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastSipActionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastSipRepeatModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void bcastSipRepeatModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastSipRepeatModeValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastSipRepeatModeValueWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);

/***                             bcast line in                             ***/
extern RLSTATUS bcastLineInListModeWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastLineInListModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS bcastLineInListDirectionWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastLineInListDirectionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastLineInDestRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastLineInDestWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void bcastLineInDestInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastLineInDestSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastLineInDestNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastLineInDestIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastLineInDestNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void BcastLineInDestPlusRead();
RLSTATUS bcastLineInRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void BcastLineInRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void bcastLineInRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastLineInRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastLineInRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastLineInRingTypeTabIndexPlusRead();

/***                             bcast Command                             ***/
extern RLSTATUS bcastCommandListEnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastCommandListEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandIndexWebInit();
void bcastCommandNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandWebNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandWebEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastCommandWebEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void bcastCommandNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastCommandNameWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void bcastCommandUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastCommandUrlWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void bcastCommandDestRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastCommandDestWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void bcastCommandDestListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandDestSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandDestNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandDestIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandDestNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void BcastCommandDestPlusRead();
void bcastCommandPatternInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandPatternIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandPatternRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastCommandPatternWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void bcastCommandPatternSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandPatternNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandPatternNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void BcastCommandPatternPlusRead();
void bcastCommandDirectionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastCommandDirectionWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs);
void BcastCommandRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
RLSTATUS bcastCommandRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void bcastCommandRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandRingTypeTabIndexPlus();
void bcastCommandIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS bcastCommandActionWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastCommandActionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastCommandRepeatModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);
void bcastCommandRepeatModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastCommandReModeValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS bcastCommandReModeValueWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs);

/***                              bcast Time plan                              ***/
extern RLSTATUS bcastTPListEnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastTPListEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS bcastTPPauseListEnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastTPPauseListEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastTPEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastTPCategoryRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastTPDirectionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPRingTypeIndexPlusRead();
void BcastTPRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
void bcastTPDestListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPDestNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPDestIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPDestNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void BcastTPDestPlusRead();
void bcastTPDestSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPPatternListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPPatternNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPPatternIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPPatternNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void BcastTPPatternPlusRead();
void bcastTPPatternSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastTPRepeatRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastTPRepeatDateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS bcastTPStartTimeWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastTPStartTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastTPEndTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPIDRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastTPCurrentDateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS writeAddBcastTimePlan(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern void bcastTPPauseDateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS deleteBcastTimePlanListInfo(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern RLSTATUS deleteBcastTimePlanInfo(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern RLSTATUS modifyBcastTimePlan(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern RLSTATUS writeAddBcastTimePlanPause(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
extern RLSTATUS deleteBcastTimePlanPauseListInfo(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void bcastTPPauseListInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPPauseNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPPauseIDRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPPauseNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastTPPauseStartTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern void bcastTPPauseStopTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPPauseIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
extern RLSTATUS deleteAllBcastTimePlan(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void bcastTPRepeatModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastTPRepeatModeValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

/***                              bcast Key                              ***/

extern RLSTATUS writeAddBcastKey(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);
void bcastKeyDestInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyDestNumsWebRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyDestIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyDestNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyDestPlusRead();
void bcastKeyPatternInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyPatternNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyPatternIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyPatternNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyPatternPlusRead();
void bcastKeyRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyRingTypeTabIndexPlusRead();
void bcastKeyTabInit(environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs);
void getCurrentBcastKeyTabindex(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyNumEntryIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyNumTabIndexPlus();
void bcastKeyKeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyTriggerModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyPlayModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyRepeatValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyDirectionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyDestRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyPatternRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void bcastKeyRingTypeRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs );
extern RLSTATUS bcastKeyTabDelete(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif

