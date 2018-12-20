

#include "webOutput.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "ulist.h"
#include "pfmRing.h"
#include "rc_database.h"
#include "dsskeyCommon.h"
#include "uString.h"
#include "webUnit.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WEB_OUTPUT_TRIGGER_CODE_MAX 20

STATIC char *imWebOutputLogName = "vsot.web.output";
STATIC int32_t currentOutputIndex;
STATIC int32_t outputRingTypeIndex;

void webOutputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_OUTPUT_NUMS);
    
    sprintf((char *)pOutputBuf, "%d", num);

    vSotWarn(imWebOutputLogName, "num=[%d]\n", num);
    
}

void webOutputIndexInit()
{
    currentOutputIndex = 0;
    return;
}

void webOutputNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (currentOutputIndex+1));
    return;
}

void webOutputEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    memset(itemName, 0 ,sizeof(itemName));
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", WEB_UNIT_CHECKED);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
    return;
}

int32_t webOutputEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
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

    if (0 == STRCMP((sbyte *)pInputBuf, WEB_UNIT_ON))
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

void webOutputStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    sbyte *pMsg;
    int32_t index=0;
    int32_t num = 0;
    memset(itemName, 0 ,sizeof(itemName));
    index = currentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_STATE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
   

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }

    return;
}

int32_t webOutputStateWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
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
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DURATION);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);
    
}

int32_t webOutputDurationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
        configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pInputBuf);
        return OK;
    }
}

void webOutputByInputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    char pValue[40];
    int32_t index=0;
    memset(itemName, 0 ,sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    index = currentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_IN_ENABLE);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue, sizeof(pValue));
   
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        switch(receivedOption)
        {
            case 0 :
                if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_INPUT_INPUT1))
                {
                    sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
                }
                break;
            case 1:
                if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_INPUT_INPUT2))
                {
                    sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
                }
                break;
            case 2:
                if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_INPUT_ALL))
                {
                    sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
                }
                break;
            default:    
                *((sbyte *)pOutputBuf) = '\0';
                break;
        }
    }
}

int32_t webOutputByInputWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_IN_ENABLE);
    
    if (0 == STRCMP((sbyte *)pInputBuf, "none"))
    {
        *(char *)pInputBuf = '\0';
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pInputBuf);

    return OK;
}

void webOutputDtmfEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    memset(itemName, 0 ,sizeof(itemName));
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", WEB_UNIT_CHECKED);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
    return;
}

int32_t webOutputDtmfEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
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

    if (0 == STRCMP((sbyte *)pInputBuf, WEB_UNIT_ON))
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
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_TRIGGER);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf, WEB_OUTPUT_TRIGGER_CODE_MAX);    
}

int32_t webOutputDtmfCodeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_RESET);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf, WEB_OUTPUT_TRIGGER_CODE_MAX);    
}

int32_t webOutputDtmfResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    sbyte *pMsg;
    int32_t index=0;
    int32_t num = 0;
    memset(itemName, 0 ,sizeof(itemName));
    index = currentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_DTMF_MODE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
   

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }

    return;
}

int32_t webDtmfResetByWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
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
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_URI_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", WEB_UNIT_CHECKED);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
    return;
}

int32_t webOutputUriEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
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

    if (0 == STRCMP((sbyte *)pInputBuf, WEB_UNIT_ON))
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
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_URI_TRIGGER);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf, WEB_OUTPUT_TRIGGER_CODE_MAX);    
}

int32_t webOutputUriValueWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_URI_RESET);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf, WEB_OUTPUT_TRIGGER_CODE_MAX);    
}

int32_t webOutputUriResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SMS_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", WEB_UNIT_CHECKED);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
    return;
}

int32_t webOutputSmsEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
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

    if (0 == STRCMP((sbyte *)pInputBuf, WEB_UNIT_ON))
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

void webOutputSmsCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    memset(itemName, 0 ,sizeof(itemName));
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SMS_TRIGGER);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf, WEB_OUTPUT_TRIGGER_CODE_MAX);    
}

int32_t webOutputSmsCodeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    
    index = currentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_SMS_RESET);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, (char *)pOutputBuf, WEB_OUTPUT_TRIGGER_CODE_MAX);    
}

int32_t webOutputSmsResetWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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

void webOutputCallStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    char pValue[40];
    int32_t index=0;
    memset(itemName, 0 ,sizeof(itemName));
    memset(pValue, 0, sizeof(pValue));
    index = currentOutputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_CALL_STATE);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pValue, sizeof(pValue));
   
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
        switch(receivedOption)
        {
            case 0 :
                if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_TALK))
                {
                    sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
                }
                break;
            case 1:
                if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_TALK))
                {
                    if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_RING))
                    {
                        sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
                    }
                }
                break;
            case 2:
                if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_RING))
                {
                    sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
                }
                break;
            case 3:
                if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_DIALING))
                {
                    sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
                }
                break;
            case 4:
                if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_TALK))
                {
                    if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_DIALING))
                    {
                        sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
                    }
                }
                break;
            case 5:
                if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_DIALING))
                {
                    if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_RING))
                    {
                        sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
                    }
                }
                break;
            case 6:
                if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_TALK))
                {
                    if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_DIALING))
                    {
                        if (NULL != uStrCaseStr(pValue, WEB_OUTPUT_CALLSTATE_DIALING))
                        {
                            sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
                        }
                    }
                }
                break;
            default:    
                *((sbyte *)pOutputBuf) = '\0';
                break;
        }
    }
}

int32_t webOutputCallStateWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_CALL_STATE);
    
    if (0 == STRCMP((sbyte *)pInputBuf, "none"))
    {
        *(char *)pInputBuf = '\0';
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, pInputBuf);

    return OK;
}


void webOutputRingTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    outputRingTypeIndex = 0;
}
void webOutputRingNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    sprintf((char *)pOutputBuf, "%d", uListSize(fileList));
}

int32_t webDtmfRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_DTMF_RING, pInputBuf);

    return OK;
}

void webDtmfRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[20];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_DTMF_RING, temp);

    fileName = uListGet(fileList, outputRingTypeIndex);
    if (pfmRingNameCaseCmp(fileName, temp))
    {
        sprintf((char *)pOutputBuf,"%s", WEB_UNIT_SELECTED);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0'; 
    }
}

int32_t webUriRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_URI_RING, pInputBuf);

    return OK;
}

void webUriRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[20];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_URI_RING, temp);

    fileName = uListGet(fileList, outputRingTypeIndex);
    if (pfmRingNameCaseCmp(fileName, temp))
    {
        sprintf((char *)pOutputBuf,"%s", WEB_UNIT_SELECTED);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }
}

int32_t webSmsRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_SMS_RING, pInputBuf);

    return OK;
}

void webSmsRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[20];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_OUTPUT_SMS_RING, temp);
    
    fileName = uListGet(fileList, outputRingTypeIndex);
    if (pfmRingNameCaseCmp(fileName, temp))
    {
        sprintf((char *)pOutputBuf,"%s", WEB_UNIT_SELECTED);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0'; 
    }
}

void webOutputRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    fileName = uListGet(fileList, outputRingTypeIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }

    return;
}

void webOutputRingIndexPlusRead()
{
    outputRingTypeIndex++;
}

void webOutputIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    currentOutputIndex++;
    return;
}

