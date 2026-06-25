/**
 * @file webNetworkGroup.h
 * @brief 两线产品 PLC 网络分组网页读写接口
 */
#ifndef _VSOT_WEB_NETWORK_GROUP_H_
#define _VSOT_WEB_NETWORK_GROUP_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef __NETWORK_GROUP_SUPPORT__

void webNetworkGroupKeyCurrentRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
void webNetworkGroupKeyInputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webNetworkGroupKeyWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs);

#endif /* __NETWORK_GROUP_SUPPORT__ */

#ifdef __cplusplus
}
#endif

#endif /* _VSOT_WEB_NETWORK_GROUP_H_ */
