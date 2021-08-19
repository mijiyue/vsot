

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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebOutputLogName = "vsot.web.output";

STATIC int32_t sgWebCurrentOutputIndex = 0;
STATIC int32_t sgWebOutputRingTypeIndex = 0;
STATIC int32_t sgWebOutputDssKeyIndex = 0;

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

    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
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
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentOutputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_OUTPUT_STATE);
    
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI( pTempString );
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
        VD_ERROR_RegisterError("IP", -9001, NULL);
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

    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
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
        receivedOption = ATOI( pTempString );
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

    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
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

    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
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

    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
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

    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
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

STATIC RLSTATUS webOutputActionWrite(char *itemName, char *value)
{
    char pValue[VSOT_VALUE_MAX_LEN];
    
    if (NULL==itemName || NULL==value)
    {
        return ERROR;
    }

    memset(pValue, 0, sizeof(pValue));

    if (NULL != strstr(value, KVD_InputDsskey))
    {
        snprintf(pValue, sizeof(pValue), "%s", value);
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "NONE");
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
    char temp[20];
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
    char temp[20];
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
    char temp[20];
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
    char value[VSOT_VALUE_MAX_LEN];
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
STATIC relayLogsInfo_t gWebEgsLogInfo;
STATIC int32_t gWebEgsLogInfoIndex = -1;

void egsLogTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%u",relayLogsListTotalGet());
}

RLSTATUS egsLogDelAll(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    relayLogsInfoDelAll();
    gWebEgsLogInfoIndex = -1;
    return OK;
}

STATIC int32_t egsLogPageNumGet()
{
    int32_t totalNum = relayLogsListTotalGet();
    int32_t pageNum = 1;

    if (totalNum > 0)
    {
        if (totalNum%EGS_LOG_PER_PAGE_NUM == 0)
        {
            pageNum = totalNum/EGS_LOG_PER_PAGE_NUM;
        }
        else
        {
            pageNum = (totalNum/EGS_LOG_PER_PAGE_NUM)+1;
        }
    }
    return pageNum;
}


void egsLogPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsLogPageNumGet());
}

void egsLogPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t totalNum = relayLogsListTotalGet();
    int32_t pageNum = 1;

    if (gEgsLogCurPageIndex > egsLogPageNumGet())
    {
        gEgsLogCurPageIndex = 1;
    }
    sprintf(pOutputBuf,"%d",gEgsLogCurPageIndex);
}

RLSTATUS egsLogPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (atoi(pInputBuf) > egsLogPageNumGet())
    {
        return ERROR;
    }
    gEgsLogCurPageIndex = atoi(pInputBuf);
    return OK;
}

extern void egsLogTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int logNumber = relayLogsListTotalGet();

    if (logNumber > EGS_LOG_PER_PAGE_NUM)
    {
        if ((logNumber-(gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM) < EGS_LOG_PER_PAGE_NUM)
        {
            logNumber = (logNumber-(gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM);
        }
        else
        {
            logNumber = EGS_LOG_PER_PAGE_NUM;
        }

    }
    sprintf(pOutputBuf,"%d",logNumber);
}

extern void egsLogRelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsLogCurPageIndex < 1 || relayLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex != index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(relayLogsInfo_t));
        relayLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsLogInfo.relay+1);
}

extern void egsLogResultRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsLogCurPageIndex < 1 || relayLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex != index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(relayLogsInfo_t));
        relayLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsLogInfo.openResult);
}


extern void egsLogTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char timeStr[80];
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsLogCurPageIndex < 1 || relayLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex != index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(relayLogsInfo_t));
        relayLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    imTimetoStr(timeStr, gWebEgsLogInfo.openTime, 80);
    sprintf(pOutputBuf, "%s", timeStr);
}

extern void egsLogNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsLogCurPageIndex < 1 || relayLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex != index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(relayLogsInfo_t));
        relayLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsLogInfo.userName);
}

extern void egsLogExtraRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char timeStr[80];
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;
    int32_t ret,offset=0;

    if(gEgsLogCurPageIndex < 1 || relayLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex != index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(relayLogsInfo_t));
        relayLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsLogInfo.extra);
}

extern void egsLogTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char timeStr[80];
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;
    int32_t ret,offset=0;

    if(gEgsLogCurPageIndex < 1 || relayLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex == index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(relayLogsInfo_t));
        relayLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsLogInfo.openType);
}

