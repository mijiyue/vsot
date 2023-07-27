/**
 * @file webActionUrl.c
 * @brief vSot imCti 模块在网页上的接口
 * @author Shawn 2019-01-23
 */
#include "webActionUrl.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "imCtiConfig.h"
#include "rc_database.h"
#include "uString.h"
#include "webUnit.h"

#include "configItemDefine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebActionUrlLogName = "vsot.web.aurl";

STATIC int32_t webCurrentAurlIndex = 0;

void webActionUrlIndexInit()
{
    webCurrentAurlIndex = 0;
}

void webActionUrlIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (webCurrentAurlIndex+1));
}

void webActionUrlIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    webCurrentAurlIndex++;
}

void webActionUrlInputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_NUMS);
    if (num < 0)
    {
        vSotError(imWebActionUrlLogName, "get input number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else if (num > IMCTI_INPUT_NUMS_MAX)
    {
        sprintf((char *)pOutputBuf, "%d", IMCTI_INPUT_NUMS_MAX);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }

    vSotDebug(imWebActionUrlLogName, "num=[%d]\n", num);
    
}

void webActionUrlInputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[16];
    
    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, webCurrentAurlIndex+1, CONFIG_VSOT_URL_TEXT);
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, itemName, (char *)pOutputBuf);
}

RLSTATUS webActionUrlInputWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    int32_t index = 0;
    char itemName[16];
    char tmpString[4];
    
    memset(itemName, 0, sizeof(itemName));
    memset(tmpString, 0, sizeof(tmpString));

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, tmpString, sizeof(tmpString)))
    {
        index = ATOI(tmpString);
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_URL_TEXT);
    configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, itemName, (const char *)pInputBuf);
    return OK;
}

void webActionUrlInputRstRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[16];
    
    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d Rst%s", CONFIG_VSOT_INPUT_PREFIX, webCurrentAurlIndex+1, CONFIG_VSOT_URL_TEXT);
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, itemName, (char *)pOutputBuf);
}

RLSTATUS webActionUrlInputRstWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    int32_t index = 0;
    char itemName[16];
    char tmpString[4];
    
    memset(itemName, 0, sizeof(itemName));
    memset(tmpString, 0, sizeof(tmpString));

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, tmpString, sizeof(tmpString)))
    {
        index = ATOI(tmpString);
    }
    snprintf(itemName, sizeof(itemName), "%s%d Rst%s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_URL_TEXT);
    configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, itemName, (const char *)pInputBuf);
    return OK;
}


void webActionUrlOutputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_OUTPUT_NUMS);
    if (num < 0)
    {
        vSotError(imWebActionUrlLogName, "get output number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else if (num > IMCTI_OUTPUT_NUMS_MAX)
    {
        sprintf((char *)pOutputBuf, "%d", IMCTI_OUTPUT_NUMS_MAX);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }

    vSotDebug(imWebActionUrlLogName, "num=[%d]\n", num);
    
}

void webActionUrlOutputRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[16];
    
    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, webCurrentAurlIndex+1, CONFIG_VSOT_URL_TEXT);
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, itemName, (char *)pOutputBuf);
}

RLSTATUS webActionUrlOutputWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    int32_t index = 0;
    char itemName[16];
    char tmpString[4];
    
    memset(itemName, 0, sizeof(itemName));
    memset(tmpString, 0, sizeof(tmpString));

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, tmpString, sizeof(tmpString)))
    {
        index = ATOI(tmpString);
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_URL_TEXT);
    configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, itemName, (const char *)pInputBuf);
    return OK;
}

void webActionUrlOutputRstRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[16];
    
    memset(itemName, 0, sizeof(itemName));
    snprintf(itemName, sizeof(itemName), "%s%d Rst%s", CONFIG_VSOT_OUTPUT_PREFIX, webCurrentAurlIndex+1, CONFIG_VSOT_URL_TEXT);
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, itemName, (char *)pOutputBuf);
}

RLSTATUS webActionUrlOutputRstWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    int32_t index = 0;
    char itemName[16];
    char tmpString[4];
    
    memset(itemName, 0, sizeof(itemName));
    memset(tmpString, 0, sizeof(tmpString));

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, tmpString, sizeof(tmpString)))
    {
        index = ATOI(tmpString);
    }
    snprintf(itemName, sizeof(itemName), "%s%d Rst%s", CONFIG_VSOT_OUTPUT_PREFIX, index, CONFIG_VSOT_URL_TEXT);
    configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, itemName, (const char *)pInputBuf);
    return OK;
}

void webActionUrlTamperRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_TAMPER_URL, (char *)pOutputBuf);
}

RLSTATUS webActionUrlTamperWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_TAMPER_URL, (const char *)pInputBuf);
    return OK;
}

void webActionUrlUartRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_UART_URL, (char *)pOutputBuf);
}

RLSTATUS webActionUrlUartWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_UART_URL, (const char *)pInputBuf);
    return OK;
}

void webActionUrlDsskeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_DSSKEY_URL, (char *)pOutputBuf);
}

RLSTATUS webActionUrlDsskeyWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_DSSKEY_URL, (const char *)pInputBuf);
    return OK;
}

void webActionUrlNoiseRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_NOISE_URL, (char *)pOutputBuf);
}

RLSTATUS webActionUrlNoiseWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_NOISE_URL, (const char *)pInputBuf);
    return OK;
}

void webActionUrlVMDRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_VMD_URL, (char *)pOutputBuf);
}

RLSTATUS webActionUrlVMDWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_VMD_URL, (const char *)pInputBuf);
    return OK;
}

