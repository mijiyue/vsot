/**
 * @file webCallConfig.c
 * @brief vSot webCallConfig 设备定时挂断通话相关信息在网页上的接�? * @author Tom 2019-06-11
 */

#include "webCallConfig.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include "nmApi.h"
#include "cfmApi.h"
#include "rcw_post.h"
#include "webUnit.h"
#include "rc_database.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebCallConfigName = "vsot.web.callConfig";

void webCallConfigTalkDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCallConfigName, "param error!");
        return;
    }

    num = configItemValueGetInteger(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_TAKING_DURATION);
    if (num < 0)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", IM_TALK_DURATION_VALUE_DEFAULT);
        vSotInfo(imWebCallConfigName, "input number get error!\n");
        return;
    }
    snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", num);
}

RLSTATUS webCallConfigTalkDurationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_TAKING_DURATION, (char *)pInputBuf))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -9001, NULL);
        return ERROR;
    }

    return OK;
}  

void webCallConfigLimitTalkRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCallConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CALL_TALKING_HANGUP, 0, CONFIG_VSOT_CALL_TALKING_HANGUP);
    configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, itemName, itemValue,sizeof(itemValue));
    num = atoi(itemValue);
    if (1 == num)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webCallConfigLimitTalkWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char pValue[VSOT_VALUE_MAX_LEN];

    memset(pValue, 0 ,sizeof(pValue));

    if (NULL == pInputBuf)
    {
        vSotInfo( imWebCallConfigName, "param error!");
        return ERROR;
    }
    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }

    configItemValueSet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_TALKING_HANGUP, pValue);
    return OK;
}

void webCallConfigEnableTamperAlarmRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = 0;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCallConfigName, "param error!");
        return;
    }

    configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_ENABLE_TAMPER_ALARM, itemValue, sizeof(itemValue));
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

RLSTATUS webCallConfigEnableTamperAlarmWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int32_t index = 1;
    sbyte pTempString[VSOT_VALUE_MAX_LEN];
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));

    if ( OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, VSOT_VALUE_MAX_LEN))
    {
        index = atoi( pTempString );
    }

    configItemValueSet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_ENABLE_TAMPER_ALARM, (char *)pInputBuf);
    return OK;
}

void webCallConfigEnableLineinRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCallConfigName, "param error!");
        return;
    }

    configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_ENABLE_LINEIN, itemValue, sizeof(itemValue));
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

RLSTATUS webCallConfigEnableLineinWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_ENABLE_LINEIN, (char *)pInputBuf);
    return OK;
}

void webCallConfigEnableLineoutRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCallConfigName, "param error!");
        return;
    }

    configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_ENABLE_LINEOUT, itemValue, sizeof(itemValue));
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

RLSTATUS webCallConfigEnableLineoutWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_ENABLE_LINEOUT, (char *)pInputBuf);
    return OK;
}

void webCallConfigSpeakerSelectModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCallConfigName, "param error!");
        return;
    }

    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SPK_TYPE, itemValue, sizeof(itemValue));
    num = atoi(itemValue);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, VSOT_VALUE_MAX_LEN))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        if (1 == num || 2 == num || 3 == num || 4 == num || 5 == num || 6 == num || 7 == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
        else
        {
            num = 0;
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }
}

RLSTATUS webCallConfigSpeakerSelectModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SPK_TYPE, (char *)pInputBuf);
    return OK;
}

void webCallConfigSpeakerPowerValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCallConfigName, "param error!");
        return;
    }

    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SPK_TYPE, itemValue, sizeof(itemValue));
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

RLSTATUS webCallConfigSpeakerPowerValueWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SPK_TYPE, (char *)pInputBuf);
    return OK;
}

void webCallConfigLineoutTriggerStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_LINEOUT_TRIGGER_STATE_SET, (char *)pOutputBuf);
    return;
}

RLSTATUS webCallConfigLineoutTriggerStateWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_LINEOUT_TRIGGER_STATE_SET, (char *)pInputBuf);
    return OK;
}

void ReadAECState(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pValue[20];
    int32_t index = 1;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    memset(pValue, 0, sizeof(pValue));
    configItemValueGet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_AEC_DISABLE, pValue);
    if(ATOI(pValue))
    {
        uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize,kVD_CheckBoxChecked); 
    }    
    else
    {
        *((sbyte *)pOutputBuf) = '\0'; 
    }
          
    return;
}

RLSTATUS WriteAECState(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char pValue[20];
    int32_t index = 1;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    
    memset(pValue, 0, sizeof(pValue));
    if (0 == STRCMP((sbyte *)pInputBuf , kVD_CheckBoxOn))
    {
        pValue[0] = '1';
    }
    else
    {
        pValue[0] = '0';

    }

    configItemValueSet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_AEC_DISABLE, pValue);

    return OK;
}

void webCallConfig3wSpakerTriggerStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_INTERSPK_TRIGGER_STATE_SET, (char *)pOutputBuf);
    return;
}

RLSTATUS webCallConfig3wSpakerTriggerStateWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_INTERSPK_TRIGGER_STATE_SET, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCallConfigEnable3wSpakerWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_ENABLE_INTERSPK, (char *)pInputBuf);
    return OK;
}

void webCallConfigEnable3wSpakerRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCallConfigName, "param error!");
        return;
    }

    configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_ENABLE_INTERSPK, itemValue, sizeof(itemValue));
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

