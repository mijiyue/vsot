#include "webTamper.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "ulist.h"
#include "webUnit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WEB_TAMPER_CODE_MAX  40

STATIC char *imWebTamperLogName = "vsot.web.tamper";
STATIC int32_t webTamperRingTypeIndex;

void webTamperNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_TAMPER);
    
    sprintf((char *)pOutputBuf, "%d", num);

    vSotWarn(imWebTamperLogName, "num=[%d]\n", num);
    
}

void webTamperEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_ENABLE);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", WEB_UNIT_CHECKED);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }
    return;
}

int32_t webTamperEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int8_t pValue[8];
    memset(pValue, 0, sizeof(pValue));
    if (0 == STRCMP((sbyte *)pInputBuf, WEB_UNIT_ON))
    {
        sprintf(pValue, "%s", "1");
    }
    else
    {
        sprintf(pValue, "%s", "0");
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_ENABLE, pValue);
    return OK;
}

void webTamperCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST , CONFIG_VSOT_TAMPER_ALARM, (char *)pOutputBuf, WEB_TAMPER_CODE_MAX);
}

int32_t webTamperCodeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_ALARM, (char *)pInputBuf);
    return OK;
}

void webTamperResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_RESET, (char *)pOutputBuf, WEB_TAMPER_CODE_MAX);
}

int32_t webTamperResetWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_RESET, (char *)pInputBuf);
    return OK;
}

int32_t webTamperRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_RING, (char *)pInputBuf);

    return OK;
}


