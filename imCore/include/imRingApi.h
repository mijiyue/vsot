/**
 * @file imRingApi.h
 * @brief imRing 铃音API
 * @author  LiJi 2023-10-16
 */
#ifndef _IM_CMD_API_H_
#define _IM_CMD_API_H_

#include "coreBaseTypes.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

bool_t imRingStateGet();
status_t imRingNeedStopCheckByAlertingCallAndTryingCall();
bool_t imRingNeedStopCheckByImcomingCall(int32_t chan);

#ifdef __cplusplus
}
#endif

#endif

