#include "webTamper.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "ulist.h"
#include "webUnit.h"
#include "tamperApi.h"
#include "configApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebTamperLogName = "vsot.web.tamper";

void webTamperSupportRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_TAMPER);
    if (!num)
    {
        vSotDebug(imWebTamperLogName, "no tamper !\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }    
}

void webTamperEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_ENABLE);
    
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }
}

RLSTATUS webTamperEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int8_t pValue[8];
    memset(pValue, 0, sizeof(pValue));
    
    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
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
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST , CONFIG_VSOT_TAMPER_ALARM, (char *)pOutputBuf);
}

RLSTATUS webTamperCodeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_ALARM, (char *)pInputBuf);
    return OK;
}

void webTamperResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_RESET, (char *)pOutputBuf);
}

RLSTATUS webTamperResetWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_RESET, (char *)pInputBuf);
    return OK;
}

RLSTATUS webTamperRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_RING, (char *)pInputBuf);
    return OK;
}

void webTamperStatusResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    return;
}

RLSTATUS webTamperStatusResetWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    int32_t num = 0;
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_ENABLE);

    if (1 == num)
    {
        imSecurityTamperResetRequest();
    }
    else
    {
        /*do nothing*/
    }

    return OK;
}

