

#include "webOutput.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "ulist.h"
#include "pfmRing.h"
#include "rc_database.h"
#include "dsskeyCommon.h"
#include "uString.h"
#include "webUnit.h"
#include "relayLogs.h"
#include "storageApi.h"
#include "configApi.h"
#include "relayLogs.h"
#include "imUtils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebOutputLogName = "vsot.web.output";

STATIC int32_t sgWebCurrentOutputIndex = 0;
STATIC int32_t sgWebOutputRingTypeIndex = 0;
STATIC int32_t sgWebOutputDssKeyIndex = 0;
STATIC int32_t sgWebOutputWirelessKeyIndex = 0;

void webOutputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_OUTPUT_NUMS);
    if (num < 0)
    {
        vSotError(imWebOutputLogName, "get output number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }

    vSotDebug(imWebOutputLogName, "num=[%d]\n", num);
    
}

void webDoorNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    if (num < 0)
    {
        vSotError(imWebOutputLogName, "get door number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }

    vSotDebug(imWebOutputLogName, "door num=[%d]\n", num);
    
}


void webOutputIndexInit()
{
    sgWebCurrentOutputIndex = 0;
    return;
}

void webOutputNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (sgWebCurrentOutputIndex+1));
    return;
}

void webOutputEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_ENABLE);
    
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webOutputEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_ENABLE);

    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue);
    return OK;
}

void webOutputEnableSipRegisterFailRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SIP_REGISTER_FAIL);
    
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webOutputEnableSipRegisterFailWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SIP_REGISTER_FAIL);

    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue);
    return OK;
}

void webOutputWaitingTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_WAITING_TIME);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webOutputWaitingTimeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_WAITING_TIME);

    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60105, NULL);
        return ERROR;
    }

    return OK;
}

RLSTATUS webOutputSipResetCodeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_RESET_MODE);
    
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
}

void webOutputSipResetCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_RESET_MODE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
 
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }
}

RLSTATUS webOutputSipLineWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_LINES);
    
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
}

void webOutputSipLineRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_LINES);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, itemValue);

    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", itemValue);
}

void webOutputStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_STATE);
    
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }
}

RLSTATUS webOutputStateWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_STATE);

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void webOutputDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DURATION);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webOutputDurationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DURATION);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf))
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

void webOutputByInputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_IN_ENABLE);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf);
}

RLSTATUS webOutputByInputWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_IN_ENABLE);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pInputBuf);

    return OK;
}

void webOutputDtmfEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));    
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webOutputDtmfEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    
    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_ENABLE);

    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue);
    return OK;
}

void webOutputDtmfCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    memset(itemName, 0 ,sizeof(itemName));    
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_TRIGGER);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf);    
}

RLSTATUS webOutputDtmfCodeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_TRIGGER);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void webOutputDtmfResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_RESET);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf);    
}

RLSTATUS webOutputDtmfResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if (OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_RESET);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void webDtmfResetByRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_MODE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
   
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }
}

RLSTATUS webDtmfResetByWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_MODE);

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void webOutputUriEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));    
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_URI_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webOutputUriEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_URI_ENABLE);

    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue);
    return OK;
}

void webOutputUriValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_URI_TRIGGER);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf);    
}

RLSTATUS webOutputUriValueWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_URI_TRIGGER);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void webOutputUriResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_URI_RESET);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf);    
}

RLSTATUS webOutputUriResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_URI_RESET);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void webOutputSmsEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SMS_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webOutputSmsEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SMS_ENABLE);

    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue);
    return OK;
}

RLSTATUS webOutputInterlockEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_ENABLE_INTERLOCK);

    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue);
    return OK;
}


void webOutputInterlockEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    char pTempString[40];
    memset(itemName, 0 ,sizeof(itemName));

    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_ENABLE_INTERLOCK);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

void webOutputCallEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_CALL_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webOutputCallEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_CALL_ENABLE);
    vSotError(imWebOutputLogName, "itemNameis=[%s]\n", itemName);

    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue);
    vSotError(imWebOutputLogName, "itemNameisa=[%s] %s \n", itemName, pValue);
    return OK;
}

void webOutputSmsCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SMS_TRIGGER);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf);    
}

RLSTATUS webOutputSmsCodeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SMS_TRIGGER);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void webOutputSmsResetRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SMS_RESET);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf);    
}

RLSTATUS webOutputSmsResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SMS_RESET);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void webOutputConfigCallStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_CALL_STATE);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf);
}

RLSTATUS webOutputConfigCallStateWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_CALL_STATE);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pInputBuf);

    return OK;
}

void webOutputHangupEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));    
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_HANGUP_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webOutputHangupEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_HANGUP_ENABLE);

    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue);
    return OK;
}

void webOutputHangupDelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = sgWebCurrentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_HANGUP_DELAY);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webOutputHangupDelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_HANGUP_DELAY);
    
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
}

void webDssKeyConditionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, sgWebCurrentOutputIndex+1, CONFIG_VSOT_OUTPUT_DSSKEY_CONDITION);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
   
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }
}

RLSTATUS webDssKeyConditionWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    int32_t index = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char value[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    memset(value, 0, sizeof(value));

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, value, sizeof(value)))
    {
        index = atoi(value);
    }
    else
    {
        return ERROR;
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DSSKEY_CONDITION);
    memset(value, 0, sizeof(value));

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
}

void webOutputByDsskeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pValue[VSOT_VALUE_MAX_LEN];
    
    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0, sizeof(itemValue));
    memset(pValue, 0, sizeof(pValue));
    
    snprintf(pValue, sizeof(pValue), "%s%d", KVD_InputDsskey, sgWebOutputDssKeyIndex+1);
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, sgWebCurrentOutputIndex+1, CONFIG_VSOT_OUTPUT_DSSKEY_ENABLE);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, itemValue, sizeof(itemValue));

    if (0 == strcmp(pValue, itemValue))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", kVD_SelectedString);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

void webOutputKeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, sgWebCurrentOutputIndex+1, CONFIG_VSOT_OUTPUT_DSSKEY_ENABLE);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pOutputBuf, kMagicMarkupBufferSize);
}

STATIC RLSTATUS webOutputActionWrite(char *itemName, char *value)
{
    char pValue[VSOT_VALUE_MAX_LEN];
    
    if (NULL==itemName || NULL==value)
    {
        return ERROR;
    }

    memset(pValue, 0, sizeof(pValue));

    if (NULL != strstr(value, KVD_InputDsskey) || NULL != strstr(value, KVD_InputWirelessKey))
    {
        snprintf(pValue, sizeof(pValue), "%s", value);
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "None");
    }
    
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue);
    return OK;
}

RLSTATUS webOutputByDsskeyWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    int32_t index = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char value[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    memset(value, 0, sizeof(value));

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, value, sizeof(value)))
    {
        index = atoi(value);
    }
    else
    {
        return ERROR;
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DSSKEY_ENABLE);
    memset(value, 0, sizeof(value));
    snprintf(value, sizeof(value), "%s", (char *)pInputBuf);

    if (strlen(value) > 0)
    {
        uStrToLower(value);
    }
    else
    {
        /* do nothing */
    }

    return webOutputActionWrite(itemName, value);
}


void webOutputDssKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebOutputDssKeyIndex = 0;
}

void webOutputDssKeyIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL != pOutputBuf)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (sgWebOutputDssKeyIndex+1));
    }
}

void webOutputDssKeyPlusRead()
{
    sgWebOutputDssKeyIndex++;
}

void webOutputWirelessKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebOutputWirelessKeyIndex = 0;
}

void webOutputWirelessKeyIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL != pOutputBuf)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (sgWebOutputWirelessKeyIndex+1));
    }
}

void webOutputWirelessKeyPlusRead()
{
    sgWebOutputWirelessKeyIndex++;
}

void webOutputWirelessKeyNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;

    num = configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_WIRELESS_KEY_NUMS);

    if (num < 0)
    {
        vSotError(imWebOutputLogName, "get number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }
}

void webOutputRingTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebOutputRingTypeIndex = 0;
}
void webOutputRingNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    ulist_t *fileList = NULL;
    int32_t num = 0;

    fileList = pfmRingListGet();
    
    if (fileList)
    {
        num = uListSize(fileList);
        if (0 <= num)
        {
            sprintf((char *)pOutputBuf, "%d", num);
        }
        else
        {
            vSotInfo(imWebOutputLogName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(imWebOutputLogName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS webDtmfRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_DTMF_RING, pInputBuf);
    return OK;
}

void webDtmfRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_DTMF_RING, temp);
    
    fileName = uListGet(fileList, sgWebOutputRingTypeIndex);

    if (fileName)
    {
        if (0 == strcmp(fileName, temp))
        {
            snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", kVD_SelectedString);
        }
        else
        {
            *((sbyte *)pOutputBuf) = '\0';
        }
    }
    else
    {
        vSotInfo(imWebOutputLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

RLSTATUS webUriRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_URI_RING, pInputBuf);
    return OK;
}

void webUriRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_URI_RING, temp);
    
    fileName = uListGet(fileList, sgWebOutputRingTypeIndex);
vSotInfo(imWebOutputLogName, "%s:[%s][%s]!\n", __FUNCTION__, fileName, temp);
    if (fileName)
    {
        if (0 == strcmp(fileName, temp))
        {
            snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", kVD_SelectedString);
        }
        else
        {
            *((sbyte *)pOutputBuf) = '\0';
        }
    }
    else
    {
        vSotInfo(imWebOutputLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

RLSTATUS webSmsRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_SMS_RING, pInputBuf);
    return OK;
}

void webSmsRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_SMS_RING, temp);
    
    fileName = uListGet(fileList, sgWebOutputRingTypeIndex);

    if (fileName)
    {
        if (0 == strcmp(fileName, temp))
        {
            snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", kVD_SelectedString);
        }
        else
        {
            *((sbyte *)pOutputBuf) = '\0'; 
        }

    }
    else
    {
        vSotInfo(imWebOutputLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

RLSTATUS webDsskeyRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    if (pInputBuf)
    {
        return configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_DSSKEY_RING, (char *)pInputBuf);
    }
    else
    {
        return ERROR;
    }    
}

void webDsskeyRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char value[FILE_NAME_LEN_MAX];
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebOutputLogName, "param invalid!\n");
        return;
    }
    
    fileList = pfmRingListGet();

    if (NULL == fileList)
    {
        vSotInfo(imWebOutputLogName, "get ring file falied!\n");
        return;
    }
    
    memset(value, 0, sizeof(value));
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_DSSKEY_RING, value, sizeof(value));
    
    fileName = uListGet(fileList, sgWebOutputRingTypeIndex);

    if (fileName)
    {
        if (0 == strcmp(fileName, value))
        {
            snprintf((char *)pOutputBuf,kMagicMarkupBufferSize, "%s", kVD_SelectedString);
        }
        else
        {
            *((sbyte *)pOutputBuf) = '\0'; 
        }

    }
    else
    {
        vSotInfo(imWebOutputLogName, "get ring name falied!\n");
    }
}

void webOutputRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
   
    fileName = uListGet(fileList, sgWebOutputRingTypeIndex);
    
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(imWebOutputLogName, "get ring name falied!\n");
    }
}

void webOutputRingIndexPlusRead()
{
    sgWebOutputRingTypeIndex++;
}

void webOutputIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebCurrentOutputIndex++;
}



/************************************************ EGS Log ************************************/

#define EGS_LOG_PER_PAGE_NUM    10
STATIC int32_t gEgsLogCurPageIndex = 1;
STATIC int32_t gEgsLogMaxPageIndex = 1;
STATIC int32_t gEgsLogTotalNumber = 0;
STATIC sDbResult_t *gWebEgsLogSearchResult = NULL;

static void egsLogRefresh()
{
    sDbResult_t *result;
    int32_t offset = 0;

    if (gWebEgsLogSearchResult)
    {
        relayLogsSearchResultFree(gWebEgsLogSearchResult);
        gWebEgsLogSearchResult = NULL;
    }
    
    offset = (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    result = relayLogsInfoWebDisplay(0, EGS_LOG_PER_PAGE_NUM, offset,NULL);
    if (result == NULL)
    {
        vSotError(imWebOutputLogName, "log search falied!\n");
        return ;
    }
    gWebEgsLogSearchResult = result;
}

void egsLogInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gEgsLogTotalNumber = relayLogsListTotalGetByType(RELAY_LOGS_NORMAL_TABLE);
    if (gEgsLogTotalNumber > 0)
    {
        if (gEgsLogTotalNumber%EGS_LOG_PER_PAGE_NUM == 0)
        {
            gEgsLogMaxPageIndex = gEgsLogTotalNumber/EGS_LOG_PER_PAGE_NUM;
        }
        else
        {
            gEgsLogMaxPageIndex = (gEgsLogTotalNumber/EGS_LOG_PER_PAGE_NUM)+1;
        }
    }
    else
    {
        gEgsLogMaxPageIndex = 1;
    }

    if (gEgsLogCurPageIndex > gEgsLogMaxPageIndex)
    {
        gEgsLogCurPageIndex = 1;
    }

    egsLogRefresh();
    
}


void egsLogTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%u",gEgsLogTotalNumber);
}

RLSTATUS egsLogDelAll(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    relayLogsInfoDelAll();
    return OK;
}

void egsLogPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gEgsLogMaxPageIndex);
}

void egsLogPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gEgsLogCurPageIndex);
}

RLSTATUS egsLogPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    gEgsLogCurPageIndex = atoi(pInputBuf);
    return OK;
}

extern void egsLogTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int logNumber;

    if (gEgsLogTotalNumber > EGS_LOG_PER_PAGE_NUM)
    {
        if ((gEgsLogTotalNumber-(gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM) < EGS_LOG_PER_PAGE_NUM)
        {
            logNumber = (gEgsLogTotalNumber-(gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM);
        }
        else
        {
            logNumber = EGS_LOG_PER_PAGE_NUM;
        }

    }
    else
    {
        logNumber = gEgsLogTotalNumber;
    }
    sprintf(pOutputBuf,"%d",logNumber);
    
}

extern void egsLogRelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebEgsLogSearchResult==NULL || index > gWebEgsLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebEgsLogSearchResult->column);
    sprintf(pOutputBuf, "%d", atoi(gWebEgsLogSearchResult->result[i+1])+1);
}

extern void egsLogResultRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebEgsLogSearchResult==NULL || index > gWebEgsLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebEgsLogSearchResult->column);
    sprintf(pOutputBuf, "%d", atoi(gWebEgsLogSearchResult->result[i+3]));
}


extern void egsLogTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    char timeStr[80];
    int32_t i;

    if(gWebEgsLogSearchResult==NULL || index > gWebEgsLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebEgsLogSearchResult->column);
    imTimetoStr(timeStr, atoi(gWebEgsLogSearchResult->result[i+4]), 80);
    sprintf(pOutputBuf, "%s", timeStr);
}

extern void egsLogNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebEgsLogSearchResult==NULL || index > gWebEgsLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebEgsLogSearchResult->column);
    sprintf(pOutputBuf, "%s", gWebEgsLogSearchResult->result[i+5]);
}

extern void egsLogExtraRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebEgsLogSearchResult==NULL || index > gWebEgsLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebEgsLogSearchResult->column);
    sprintf(pOutputBuf, "%s", gWebEgsLogSearchResult->result[i+6]);
}

extern void egsLogTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebEgsLogSearchResult==NULL || index > gWebEgsLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebEgsLogSearchResult->column);
    sprintf(pOutputBuf, "%d", atoi(gWebEgsLogSearchResult->result[i+2]));
}

extern void egsLogReasonRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebEgsLogSearchResult==NULL || index > gWebEgsLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebEgsLogSearchResult->column);
    sprintf(pOutputBuf, "%d", atoi(gWebEgsLogSearchResult->result[i+10]));
}

extern void egsLogEndRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (gWebEgsLogSearchResult)
    {
        relayLogsSearchResultFree(gWebEgsLogSearchResult);
        gWebEgsLogSearchResult = NULL;
    }
}


