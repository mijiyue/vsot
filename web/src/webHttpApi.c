#include "webHttpApi.h"
#include "coreBaseDefs.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "rc_database.h"
#include "uString.h"
#include "webUnit.h"

#include "configApi.h"
#include "configItemDefine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


void webHttpApiUserNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
	configItemValueGet(CONFIG_PFM_MODULE, CONFIG_VSOT_HTTPAPI_LIST, CONFIG_VOST_HTTPAPI_USERNAME, pOutputBuf);  
}

RLSTATUS webHttpApiUserNameWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if(NULL == pInputBuf || strlen(pInputBuf) == 0)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60016, NULL);
        return ERROR;
    }

    if (strlen(pInputBuf) > USERNAME_LEN_MAX)
    {
		VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60015, NULL);
        return ERROR;
    }
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_VSOT_HTTPAPI_LIST, CONFIG_VOST_HTTPAPI_USERNAME, pInputBuf);

    return OK;
}

void webHttpApiPassWordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
	configItemValueGet(CONFIG_PFM_MODULE, CONFIG_VSOT_HTTPAPI_LIST, CONFIG_VOST_HTTPAPI_PASSWORD, pOutputBuf);
}

RLSTATUS webHttpApiPassWordWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if(NULL == pInputBuf || strlen(pInputBuf) == 0)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60016, NULL);
        return ERROR;
    }

    if (strlen(pInputBuf) > PASSWORD_LEN_MAX)
    {
		VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60015, NULL);
        return ERROR;
    }
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_VSOT_HTTPAPI_LIST, CONFIG_VOST_HTTPAPI_PASSWORD, pInputBuf);

    return OK;
}
