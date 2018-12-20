/**
 * @file webInput.c
 * @brief vSot input 模块在网页上的接口
 * @author Candy 2018-12-04
 */

#include "webInput.h"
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

#define WEB_INPUT_TRIGGER_VALUE_MAX 40
#define WEB_INPUT_SMS_VALUE_MAX 20 

STATIC char *imWebInputLogName = "vsot.web.input";
STATIC int32_t currentInputIndex;
STATIC char webInputAction[WEB_INPUT_SMS_VALUE_MAX];
STATIC char webInputSMS[WEB_INPUT_SMS_VALUE_MAX];
STATIC char webInputDssKey[WEB_INPUT_SMS_VALUE_MAX];

/**
 * @brief 获取输入口个数
 */
void webInputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_NUMS);
    
    sprintf((char *)pOutputBuf, "%d", num);

    vSotDebug(imWebInputLogName, "num=[%d]\n", num);
    
}

void webInputIndexInit()
{
    currentInputIndex = 0;
    return;
}

void webInputNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (currentInputIndex+1));
    return;
}

void webInputEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char pValue[20];
    int32_t index=0;
    int32_t num = 0;
    memset(itemName, 0 ,sizeof(itemName));
    memset(pValue, 0 ,sizeof(pValue));
    
    index = currentInputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName);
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

int32_t webInputEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ENABLE);

    if (0 == STRCMP((sbyte *)pInputBuf, WEB_UNIT_ON))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, pValue);
    return OK;
}

void webInputModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    sbyte *pMsg;
    int32_t index=0;
    int32_t num = 0;
    memset(itemName, 0 ,sizeof(itemName));
    index = currentInputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_MODE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName);
   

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

int32_t webInputModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_MODE);

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, (char *)pInputBuf);
    return OK;
}

/* input action */
static int32_t inputDssKeyIndex = 0;

void webInputDssKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    inputDssKeyIndex = 0;
    
}
void webDssKeyNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    num = dsskeyGetFuncKeyNums();

    sprintf((char *)pOutputBuf, "%d", num);
    
}

void webInputDssKeyIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (inputDssKeyIndex+1));
    return;
}

void webInputActionRead()
{
    char itemName[40];
    int32_t index=0;
    
    
    memset(itemName, 0 ,sizeof(itemName));
    
    index = currentInputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ACTION);
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, webInputAction, sizeof(webInputAction));
}

void webInputSendSmsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    webInputActionRead();
    if (NULL != uStrCaseStr(webInputAction, WEB_INPUT_SEND_SMS))
    {
        sprintf((char *)pOutputBuf, "%s", WEB_UNIT_CHECKED);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

void webInputDssKeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pValue[WEB_INPUT_TRIGGER_VALUE_MAX];
    sprintf(pValue, "%s%d", WEB_INPUT_DSSKEY, inputDssKeyIndex+1);
    webInputActionRead();
    if (NULL != uStrCaseStr(webInputAction, pValue))
    {
        sprintf((char *)pOutputBuf, "%s", WEB_UNIT_SELECTED);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

int32_t webInputSendSmsWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];
    char pDss[20];
    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ACTION);

    if (0 == STRCMP((sbyte *)pInputBuf, WEB_UNIT_ON))
    {
        snprintf(webInputSMS, sizeof(webInputSMS), "%s", WEB_INPUT_SEND_SMS);
    }
    else
    {
        *(char *)webInputSMS = '\0';
    }
    webInputActionWrite(itemName);
    return OK;
}

int32_t webInputDssKeyWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ACTION);
    snprintf(webInputDssKey, sizeof(webInputDssKey), "%s", (char *)pInputBuf);
    webInputActionWrite(itemName);
    return OK;
}

int32_t webInputActionWrite( sbyte * itemName)
{
    char pValue[WEB_INPUT_SMS_VALUE_MAX];
    memset(pValue, 0, WEB_INPUT_SMS_VALUE_MAX);
   
    if (NULL != uStrCaseStr(webInputSMS, WEB_INPUT_SEND_SMS))
    {
        if (NULL != uStrCaseStr(webInputDssKey, WEB_INPUT_DSSKEY))
        {
            sprintf(pValue, "%s;%s", webInputSMS, webInputDssKey);
        }
        else
        {
            sprintf(pValue, "%s", webInputSMS);
        }
    }
    else if (NULL != uStrCaseStr(webInputDssKey, WEB_INPUT_DSSKEY))
    {
        sprintf(pValue, "%s", webInputDssKey);
    }
    else
    {
        sprintf(pValue, "%s", "NONE");
    }
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, pValue);
    return OK;
}

/* Input Ring Type */
static int32_t inputRingTypeIndex = 0;

void webRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    inputRingTypeIndex = 0;
}
void webRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    sprintf((char *)pOutputBuf, "%d", uListSize(fileList));
}

int32_t webInputRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_RING);

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, pInputBuf);

    return OK;
}

void webRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char itemName[40];
    char temp[20];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, currentInputIndex+1, CONFIG_VSOT_INPUT_RING);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, temp);

    fileName = uListGet(fileList, inputRingTypeIndex);
    if (pfmRingNameCaseCmp(fileName, temp))
    {
        sprintf((char *)pOutputBuf,"%s", WEB_UNIT_SELECTED);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }
}
void webInputRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    fileName = uListGet(fileList, inputRingTypeIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }

    return;
}

void webTamperRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[40];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_RING, temp);

    fileName = uListGet(fileList, inputRingTypeIndex);
    if (pfmRingNameCaseCmp(fileName, temp))
    {
        sprintf((char *)pOutputBuf,"%s", WEB_UNIT_SELECTED);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0'; 
    }
}

void webTypeTabIndexPlusRead()
{
    inputRingTypeIndex++;
}

void webInputDssKeyPlusRead()
{
    inputDssKeyIndex++;
}

void webInputIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    currentInputIndex++;
    return;
}
