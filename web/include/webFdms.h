/**
 * @file webWifi.h
 * @brief web 设备位置相关信息的API
 * @author Shawn 2019-01-23
 */
#ifndef _VSOT_WEB_FDMS_H_
#define _VSOT_WEB_FDMS_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif
void webCommunityNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webFloorNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

void webRoomNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);

extern RLSTATUS webFdmsInfoWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif


