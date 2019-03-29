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
    struct in_addr addr;
    char number[40];
    char macStr[40];
    char ipStr[40];
    char desStr[40];
    int32_t line = 0;
    
    line = cfmFirstVaildLineGet();

    memset(ipStr, 0, sizeof(ipStr));
    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = nmGetActiveIp(NULL);
    snprintf(ipStr, sizeof(ipStr), "%s", inet_ntoa(addr));

    memset(macStr, 0, sizeof(macStr));
    nmGetMacAddress(macStr, NM_MAC_ADDR_CHAR_WITH_COLON);

    memset(desStr, 0, sizeof(desStr));
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DESCRIPTION, desStr, sizeof(desStr));

    memset(number, 0, sizeof(number));
    cfmLineConfigGetRegisterNumber(line, number, sizeof(number));

    sprintf((char *)pOutputBuf, "Alarm_Info:Description=%s;SIP User=%s;Mac=%s;IP=%s;port=Input",
        desStr, number, macStr, ipStr);
}

