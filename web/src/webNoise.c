
#include "webNoise.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "ulist.h"
#include "pfmRing.h"
#include "rc_database.h"
#include "dsskeyCommon.h"
#include "uString.h"
#include "webUnit.h"
#include "configApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC int32_t gWebNoiseDsskeyIndex = 0;
STATIC int32_t gWebNoiseRingIndex = 0;

void webNoiseEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_ENABLE);
    
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }
}

RLSTATUS webNoiseEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_ENABLE, pValue);
    return OK;
}

void webNoiseDetectionDurRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_DETECTION_DUR, pOutputBuf);
}

RLSTATUS webNoiseDetectionDurWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_DETECTION_DUR, pInputBuf))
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

void webNoiseDecibelRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_DECIBEL, pOutputBuf);
}

RLSTATUS webNoiseDecibelWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_DECIBEL, pInputBuf))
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

void webNoiseRingIntervalRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_INTERVAL, pOutputBuf);
}

RLSTATUS webNoiseRingIntervalWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_INTERVAL, pInputBuf))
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

RLSTATUS webNoiseSendSmsWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    char  pValue[8];

    memset(pValue, 0, sizeof(pValue));
    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        pValue[0] = '1';
    }
    else
    {
        pValue[0] = '0';
    }
    return configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_MESSAGE, pValue);
}

void webNoiseSendSmsRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char temp[FILE_NAME_LEN_MAX];

    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_MESSAGE, temp);
    if (atoi(temp) == TRUE)
    {
        uStrSafeCopy((sbyte *)pOutputBuf,kMagicMarkupBufferSize, kVD_CheckBoxChecked);  
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';      
    }

    return;
}

RLSTATUS webNoiseDsskeyWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    uStrToLower((char *)pInputBuf);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_DSSKEY, (char *)pInputBuf);
    return OK;
}

void webNoiseDsskeyTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebNoiseDsskeyIndex = 0;
}

void webNoiseDssKeyNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    num = dsskeySoftDsskeyGetNums();
    sprintf((char *)pOutputBuf, "%d", num);
}

void webNoiseDsskeySelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char temp[FILE_NAME_LEN_MAX];
    char pValue[FILE_NAME_LEN_MAX];

    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_DSSKEY, temp);

    snprintf(pValue, sizeof(pValue), "dsskey%d", gWebNoiseDsskeyIndex+1);

    if(0 == strcmp("none", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
        return;
    }

    if (0 == strcmp(pValue, temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", kVD_SelectedString);
    }
    else
    {
        *((sbyte *)pOutputBuf) = '\0';
    }
}

void webNoiseDsskeyNameGet( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    sprintf((char *)pOutputBuf, "%d", (gWebNoiseDsskeyIndex+1));
}

void webNoiseDsskeyTabIndexPlusRead()
{
    gWebNoiseDsskeyIndex++;
}

RLSTATUS webNoiseRingWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_RING, (char *)pInputBuf);
    return OK;
}

void webNoiseRingTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebNoiseRingIndex = 0;
}

void webNoiseRingNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        return;
    }
}

void webNoiseRingSelectRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char value[FILE_NAME_LEN_MAX];
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    if (NULL == pOutputBuf)
    {
        return;
    }

    fileList = pfmRingListGet();
    if (NULL == fileList)
    {
        return;
    }
    
    memset(value, 0, sizeof(value));
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_NOISE_LIST, CONFIG_VSOT_NOISE_ALARM_RING, value, sizeof(value));
    
    fileName = uListGet(fileList, gWebNoiseRingIndex);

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
}

void webNoiseRingNameGet( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{   
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
   
    fileName = uListGet(fileList, gWebNoiseRingIndex);
    
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
    }
}

void webNoiseRingTabIndexPlusRead()
{
    gWebNoiseRingIndex++;
}


