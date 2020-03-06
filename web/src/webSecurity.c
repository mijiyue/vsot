#include "webSecurity.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "nmApi.h"
#include "cfmApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebTamperLogName = "vsot.web.security";

void webRingDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_RING_DURATION);
  
    sprintf((char *)pOutputBuf, "%d", num);
    
}

RLSTATUS webRingDurationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_RING_DURATION, (char *)pInputBuf))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -9001, NULL);
        return ERROR;
    }
    else
    {
        return OK;
    }
}

void webServerAddrRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ALARM_SERVER, (char *)pOutputBuf);    
}

RLSTATUS webServerAddrWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ALARM_SERVER, (char *)pInputBuf);
    return OK;
}

void webSecurityMassageRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebTamperLogName, "param error!");
        return;
    }
        
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ALARM_MESSAGE, (char *)pOutputBuf, kMagicMarkupBufferSize);    
}

RLSTATUS webSecurityMassageWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{    
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ALARM_MESSAGE, (char *)pInputBuf))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -11, NULL);
        return ERROR;
    }
    else
    {
        return OK;
    }
}

