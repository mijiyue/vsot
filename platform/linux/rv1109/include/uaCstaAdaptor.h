#ifndef UA_CSTA_ADAPTOR_H
#define UA_CSTA_ADAPTOR_H

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif
/* 初始化函数，必须放到sip初始化之后 */
void cstaInit();
void cstaUninit();

/* peerNumber是一个纯号码 */
int32_t uaCstaCallingStart(int32_t callingLine, const char *peerNumber, const char *peerUri);
int32_t uaCstaCallingAlert(int32_t callingLine, const char *peerNumber, const char *peerUri);
int32_t uaCstaCallingConfirm(int32_t callingLine, const char *peerNumber);
int32_t uaCstaCallingFailed(int32_t callingLine, const char *peerNumber);
int32_t uaCstaCallingClose(int32_t callingLine, const char *peerNumber);
int32_t uaCstaCalledClose(int32_t callingLine, const char *peerNumber);
int32_t uaCstaCallingHold(int32_t callingLine, const char *peerNumber);
int32_t uaCstaCallingRetrieved(int32_t callingLine, const char *peerNumber);
int32_t uaCstaCallingDiverted(int32_t callingLine, const char *peerNumber, const char *divertedTo);
int32_t uaCstaCallingTransfered(int32_t callingLine, const char *oldCall, const char *newCall);
int32_t uaCstaCallingTransferSuccess(int32_t callingLine, const char *peerNumber);
int32_t uaCstaCallingTransferFailed(int32_t callingLine, const char *peerNumber, const char *peerUri);
int32_t uaCstaCallingConferenced(int32_t callingLine, const char *activeCall, const char *holdCall);
int32_t uaCstaDndStatusReport(int32_t dndLine, int32_t status);
int32_t cstaFwdAlwaysStatusReport(int32_t reportLine, char *destination, int32_t status);
int32_t cstaMWIStatusReport(int32_t reportLine, int32_t status);
#ifdef __cplusplus
}
#endif

#endif


