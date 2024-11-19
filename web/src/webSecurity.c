#include "webSecurity.h"
#include "webUnit.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "nmApi.h"
#include "cfmApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebTamperLogName = "vsot.web.security";

void webEnableLogsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ENABLE_LOGS);
    
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webEnableLogsWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    char pValue[20];

    memset(pValue, 0, sizeof(pValue));

    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ENABLE_LOGS, (char *)pValue);
    return OK;
}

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
        VD_ERROR_RegisterError("IP", -60013, NULL);
        return ERROR;
    }
    else
    {
        return OK;
    }
}

void webInputAlarmRingDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_INPUT_ALARM_RINGTONE);
  
    sprintf((char *)pOutputBuf, "%d", num);
    
}

RLSTATUS webInputAlarmRingDurationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_INPUT_ALARM_RINGTONE, (char *)pInputBuf))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60013, NULL);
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
        VD_ERROR_RegisterError("IP", -60015, NULL);
        return ERROR;
    }
    else
    {
        return OK;
    }
}

void webSecurityPassWordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_PASSWD, (char *)pOutputBuf);
}

RLSTATUS webSecurityPassWordWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_PASSWD, (char *)pInputBuf);
    return OK;
}

