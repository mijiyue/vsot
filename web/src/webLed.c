

#include "webLed.h"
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

STATIC char *imWebLedLogName = "vsot.web.led";

void webLedConfigInUsingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = 1;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLedLogName, "param error!");
        return;
    }

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_USING_CTL);
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, itemValue, sizeof(itemValue));
    num = atoi(itemValue);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, VSOT_VALUE_MAX_LEN))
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

RLSTATUS webLedInUsingModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = 1;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_USING_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedConfigInRingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = 1;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLedLogName, "param error!");
        return;
    }

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_RING_CTL);
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, itemValue, sizeof(itemValue));
    num = atoi(itemValue);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, VSOT_VALUE_MAX_LEN))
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

RLSTATUS webLedInRingModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{ 
    int index = 1;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_RING_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedConfigInNetErrorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = 1;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLedLogName, "param error!");
        return;
    }

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_NET_CTL);
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, itemValue, sizeof(itemValue));
    num = atoi(itemValue);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, VSOT_VALUE_MAX_LEN))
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

RLSTATUS webLedInNetErrorModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = 1;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_NET_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedConfigSipFailRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = 1;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLedLogName, "param error!");
        return;
    }

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_REG_CTL);
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, itemValue, sizeof(itemValue));
    num = atoi(itemValue);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, VSOT_VALUE_MAX_LEN))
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

RLSTATUS webLedInSipFailModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = 1;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_REG_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedConfigSipSuccessRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = 1;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLedLogName, "param error!");
        return;
    }

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_IDLE_CTL);
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, itemValue, sizeof(itemValue));
    num = atoi(itemValue);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, VSOT_VALUE_MAX_LEN))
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

RLSTATUS webLedInSipSuccessModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{ 
    int index = 1;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_IDLE_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

