/**
 * @file webNetworkGroup.c
 * @brief 两线产品 PLC 网络分组网页读写接口
 */

#ifdef __NETWORK_GROUP_SUPPORT__

#include "webNetworkGroup.h"
#include "networkGroupApi.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "configApi.h"

#include <stdio.h>
#include <string.h>

STATIC char *gWebNetworkGroupLogName = "vsot.web.networkGroup";

void webNetworkGroupKeyCurrentRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    (void)pEnv;
    (void)pObject;
    (void)pArgs;

    if (pOutputBuf == NULL)
    {
        return;
    }

    if (ERROR == configItemValueGetWithLen(CONFIG_NETWORK_GROUP_MODULE, "",
                                           CONFIG_NETWORK_GROUP_KEY_ITEM, (char *)pOutputBuf,
                                           kMagicMarkupBufferSize))
    {
        vSotError(gWebNetworkGroupLogName, "get network group key failed");
        return;
    }

    if (((char *)pOutputBuf)[0] == '\0')
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", NETWORK_GROUP_KEY_DEFAULT);
    }
}

void webNetworkGroupKeyInputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    (void)pEnv;
    (void)pObject;
    (void)pArgs;

    if (pOutputBuf != NULL)
    {
        ((char *)pOutputBuf)[0] = '\0';
    }
}

RLSTATUS webNetworkGroupKeyWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    const char *raw = "";

    if (pInputBuf != NULL)
    {
        raw = (const char *)pInputBuf;
    }

    (void)pEnv;
    (void)pDest;
    (void)pArgs;

    if (ERROR == configItemValueSet(CONFIG_NETWORK_GROUP_MODULE, "", CONFIG_NETWORK_GROUP_KEY_ITEM, raw))
    {
        vSotError(gWebNetworkGroupLogName, "set network group key failed");
        return ERROR;
    }

    if (ERROR == configApply())
    {
        vSotError(gWebNetworkGroupLogName, "apply network group key failed");
        return ERROR;
    }

    return OK;
}

#endif /* __NETWORK_GROUP_SUPPORT__ */
