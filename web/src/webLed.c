

#include "webLed.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "ulist.h"
#include "pfmRing.h"
#include "rc_database.h"
#include "dsskeyCommon.h"
#include "uString.h"
#include "webUnit.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "sysInfoApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebLedLogName = "vsot.web.led";
STATIC int32_t gEgsLedCurIndex = 1;

void webLedConfigInSavePowerRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLedLogName, "param error!");
        return;
    }
  
    configItemValueGet(CONFIG_VSOT_MODULE_FEATURE, "", CONFIG_VSOT_LED_ENABLE_SAVE_POWER, itemValue);
    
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

RLSTATUS webLedInSavePowerWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, "", CONFIG_VSOT_LED_ENABLE_SAVE_POWER, (char *)pInputBuf);
    return OK;
}

void webLedConfigCardLedRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLedLogName, "param error!");
        return;
    }
  
    configItemValueGet(CONFIG_VSOT_MODULE_FEATURE, "", CONFIG_VSOT_LED_ENABLE_CARD_LED, itemValue);
    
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

RLSTATUS webLedEnableCardLedWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{  
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, "", CONFIG_VSOT_LED_ENABLE_CARD_LED, (char *)pInputBuf);
    return OK;
}

void webLedConfigInUsingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_USING_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedConfigInRingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_RING_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedConfigInNetErrorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_NET_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedOutputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_OUTPUT_CTL);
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

RLSTATUS webLedOutputWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_OUTPUT_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedConfigSipFailRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_REG_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedConfigSipSuccessRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_IDLE_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedInCleanModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_CLEAN_CTL);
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

RLSTATUS webLedInCleanModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_CLEAN_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedInPresenceRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_PRESENCE_CTL);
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

RLSTATUS webLedInPresenceWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_PRESENCE_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedDefaultRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_DEF_CTL);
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

RLSTATUS webLedDefaultModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_DEF_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedInRingColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_RING_COLOR);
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

RLSTATUS webLedInRingColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_RING_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);

    return OK;

}

void webLedConfigInNetworkColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_NET_COLOR);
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

RLSTATUS webLedConfigInNetworkColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_NET_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;

}

void webLedConfigOutputColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_OUTPUT_COLOR);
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

RLSTATUS webLedConfigOutputColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_OUTPUT_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;

}

void webLedConfigInUsingColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_USING_COLOR);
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

RLSTATUS webLedConfigInUsingColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_USING_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);

    return OK;
}

void webLedConfigInSipFailColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_REG_COLOR);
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

RLSTATUS webLedConfigInSipFailColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_REG_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);

    return OK;
}

void webLedInSipSusColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_IDLE_COLOR);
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

RLSTATUS webLedInSipSusColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_IDLE_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);

    return OK;
}

void webLedDefaultColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_DEF_COLOR);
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

RLSTATUS webLedDefaultColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_DEF_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);

    return OK;
}

void webLedInCleanModeColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_CLEAN_COLOR);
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

RLSTATUS webLedInCleanModeColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_CLEAN_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);

    return OK;
}

void webLedInPresenceColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_PRESENCE_COLOR);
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

RLSTATUS webLedInPresenceColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_PRESENCE_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);

    return OK;
}

void webLedSavePowerTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_BACKLIGHTOFFTIME, (char *)pOutputBuf);
}
RLSTATUS webLedSavePowerTimeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char value[8] = {0};

    memset(value, 0, 8);
    sprintf (value, "%s", pInputBuf);
    if (0 > atoi(value) || 120 < atoi(value))
    {
	VD_ERROR_ClearError("IP");
	VD_ERROR_RegisterError("IP", -60014, NULL);
	return ERROR;
    }
	
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_BACKLIGHTOFFTIME, value);
    return OK;
}

void webBacklightSenseDisRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{

    configItemValueGet(CONFIG_VSOT_MODULE_FEATURE, "", CONFIG_VSOT_LED_BACKLIGHT_SENSE_DIS, (char *)pOutputBuf);
}
RLSTATUS webBacklightSenseDisWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, "", CONFIG_VSOT_LED_BACKLIGHT_SENSE_DIS, (char *)pInputBuf))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60013, NULL);
        return ERROR;
    }
    else
    {
        return OK;
    }
    return OK;
}




void egsLedNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",sysInfoGetLedNums());
}

void egsLedIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t totalNum = sysInfoGetLedNums();
    int32_t pageNum = 1;

    if (gEgsLedCurIndex > sysInfoGetLedNums())
    {
        gEgsLedCurIndex = 1;
    }
    sprintf(pOutputBuf,"%d",gEgsLedCurIndex);
 }

RLSTATUS egsLedIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (atoi(pInputBuf) > sysInfoGetLedNums())
    {
        return ERROR;
    }
    gEgsLedCurIndex = atoi(pInputBuf);

    return OK;
}

void webLedMuteRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_MUTE_CTL);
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

RLSTATUS webLedMuteWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_MUTE_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}


void webLedConfigMuteColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_MUTE_COLOR);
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

RLSTATUS webLedConfigMuteColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_MUTE_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;

}

void webLedDndRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_DND_CTL);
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

RLSTATUS webLedDndWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_DND_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}


void webLedConfigDndColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_DND_COLOR);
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

RLSTATUS webLedConfigDndColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_DND_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;

}

void webLedConfigInTryingRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_TRYING_CTL);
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

RLSTATUS webLedInTryingModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{ 
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_TRYING_CTL);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);
    return OK;
}

void webLedInTryingColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = gEgsLedCurIndex;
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_TRYING_COLOR);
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

RLSTATUS webLedInTryingColorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int index = gEgsLedCurIndex;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_LED_PREFIX, index, CONFIG_VSOT_LED_TRYING_COLOR);
    configItemValueSet(CONFIG_VSOT_MODULE_FEATURE, CONFIG_VSOT_LED_MODULE, itemName, (char *)pInputBuf);

    return OK;

}

