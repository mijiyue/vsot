/**
 * @file webFunckey.h
 * @brief web funckey相关的API
 * @author Shawn 2019-06-12
 */
#ifndef _VSOT_WEB_FUNCKEY_H_
#define _VSOT_WEB_FUNCKEY_H_

#include "coreBaseTypes.h"
#include "rc_options.h"
#include "rc_environ.h"

#ifdef __cplusplus
extern "C"
{
#endif
extern void webMultiKeyConfigRead(environment *pEnv, void *pHtmlOutputBuf, void *pObject, char *pArgs);

extern RLSTATUS webMultiKeyConfigWrite(environment *pEnv, void *pDest, void *pHtmlInputBuf, sbyte *pArgs);

#ifdef __cplusplus
}
#endif

#endif


