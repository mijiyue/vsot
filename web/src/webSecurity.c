#include "webSecurity.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WEB_SECURITY_SERVER_ADDR_LEN  128

STATIC char *imWebTamperLogName = "vsot.web.security";

void webRingDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_RING_DURATION);
  
    sprintf((char *)pOutputBuf, "%d", num);
    
}

int32_t webRingDurationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int32_t num = 0;
    num = atoi((char *)pInputBuf);
    if (num < 1 || num > 600)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -9001, NULL);
        return ERROR;
    }
    else
    {
        configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_RING_DURATION, (char *)pInputBuf);
        return OK;
    }
}

void webServerAddrRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ALARM_SERVER, (char *)pOutputBuf, WEB_SECURITY_SERVER_ADDR_LEN);    
}

int32_t webServerAddrWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ALARM_SERVER, (char *)pInputBuf);
    return OK;
}

