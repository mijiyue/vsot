#ifndef _VSOT_WEB_HTTPAPI_H_
#define _VSOT_WEB_HTTPAPI_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif

void webHttpApiUserNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webHttpApiUserNameWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);
void webHttpApiPassWordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs);
RLSTATUS webHttpApiPassWordWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif
