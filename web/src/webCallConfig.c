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
#include "uString.h"
#include "pfmRing.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebCallConfigName = "vsot.web.callConfig";
STATIC int32_t sgWebOpenDoorSuccessIndex = 0;
STATIC int32_t sgWebOpenDoorFailedIndex = 0;
STATIC int32_t sgWebCloseDoorIndex = 0;
STATIC int32_t sgWebIssuingSuccessIndex = 0;
STATIC int32_t sgWebIssuingFailedIndex = 0;
STATIC int32_t sgWebRevokeCardIndex = 0;
STATIC int32_t sgWebDoorSensorIndex = 0;
STATIC int32_t sgWebRevokeFailedCardIndex = 0;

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
        VD_ERROR_RegisterError("IP", -60013, NULL);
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
    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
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
    if(atoi(pValue))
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
    if (0 == strcmp((sbyte *)pInputBuf , kVD_CheckBoxOn))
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

void webOpenSuccessPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebOpenDoorSuccessIndex = 0;
}

void webOpenSuccessPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
            vSotInfo(imWebCallConfigName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(imWebCallConfigName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS webOpenDoorSuccessPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char pValue[FILE_NAME_LEN_MAX];

    memset(pValue, 0, sizeof(pValue));
    if (0 == strcmp((sbyte *)pInputBuf , "Default"))
    {
        pValue[0] = '1';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Close"))
    {
        pValue[0] = '0';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Voice"))
    {
        pValue[0] = '2';
    }
    else
    {
        configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_OPEN_SUCCESS_PROMPTING, (char *)pInputBuf);
        return OK;
    }

    configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_OPEN_SUCCESS_PROMPTING, pValue);
    return OK;
}

void webOpenSuccessPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    memset(temp, 0, sizeof(temp));

    configItemValueGet(CONFIG_EGS_MODULE, "", CONFIG_EGS_OPEN_SUCCESS_PROMPTING, temp);
    if(0 == strcmp("0", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
        return;
    }
    else if(0 == strcmp("1", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "1");
        return;
    }
    else if(0 == strcmp("2", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "2");
        return;
    }

    fileName = uListGet(fileList, sgWebOpenDoorSuccessIndex);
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
        vSotInfo(imWebCallConfigName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

void webOpenSuccessPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    fileName = uListGet(fileList, sgWebOpenDoorSuccessIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(imWebCallConfigName, "get ring name falied!\n");
    }
}

void webOpenSuccessPromptingIndexPlusPlusRead()
{
    sgWebOpenDoorSuccessIndex++;
}

void webOpenFailedPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebOpenDoorFailedIndex = 0;
}

void webOpenFailedPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
            vSotInfo(imWebCallConfigName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(imWebCallConfigName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS webOpenDoorFailedPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char pValue[FILE_NAME_LEN_MAX];

    memset(pValue, 0, sizeof(pValue));
    if (0 == strcmp((sbyte *)pInputBuf , "Default"))
    {
        pValue[0] = '1';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Close"))
    {
        pValue[0] = '0';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Voice"))
    {
        pValue[0] = '2';
    }
    else
    {
        configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_OPEN_FAILED_PROMPTING, (char *)pInputBuf);
        return OK;
    }

    configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_OPEN_FAILED_PROMPTING, pValue);
    return OK;
}

void webOpenFailedPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_EGS_MODULE, "", CONFIG_EGS_OPEN_FAILED_PROMPTING, temp);
    if(0 == strcmp("0", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
        return;
    }
    else if(0 == strcmp("1", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "1");
        return;
    }
    else if(0 == strcmp("2", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "2");
        return;
    }

    fileName = uListGet(fileList, sgWebOpenDoorFailedIndex);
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
        vSotInfo(imWebCallConfigName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

void webOpenFailedPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    fileName = uListGet(fileList, sgWebOpenDoorFailedIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(imWebCallConfigName, "get ring name falied!\n");
    }
}

void webOpenFailedPromptingIndexPlusPlusRead()
{
    sgWebOpenDoorFailedIndex++;
}

void webCloseDoorPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebCloseDoorIndex = 0;
}

void webCloseDoorPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
            vSotInfo(imWebCallConfigName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(imWebCallConfigName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS webCloseDoorPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char pValue[FILE_NAME_LEN_MAX];

    memset(pValue, 0, sizeof(pValue));
    if (0 == strcmp((sbyte *)pInputBuf , "Default"))
    {
        pValue[0] = '1';
    }
    else if((0 == strcmp((sbyte *)pInputBuf , "Close")))
    {
        pValue[0] = '0';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Voice"))
    {
        pValue[0] = '2';
    }
    else
    {
        configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_CLOSE_DOOR_PROMPTING ,(char *)pInputBuf);
        return OK;
    }

    configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_CLOSE_DOOR_PROMPTING, pValue);
    return OK;
}

void webCloseDoorPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_EGS_MODULE, "", CONFIG_EGS_CLOSE_DOOR_PROMPTING, temp);
    if(0 == strcmp("0", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
        return;
    }
    else if(0 == strcmp("1", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "1");
        return;
    }
    else if(0 == strcmp("2", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "2");
        return;
    }

    fileName = uListGet(fileList, sgWebCloseDoorIndex);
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
        vSotInfo(imWebCallConfigName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

void webCloseDoorPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    fileName = uListGet(fileList, sgWebCloseDoorIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(imWebCallConfigName, "get ring name falied!\n");
    }
}

void webCloseDoorPromptingIndexPlusPlusRead()
{
    sgWebCloseDoorIndex++;
}

void webIssuingSuccessPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebIssuingSuccessIndex = 0;
}

void webIssuingSuccessPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
            vSotInfo(imWebCallConfigName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(imWebCallConfigName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS webIssuingSuccessPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char pValue[FILE_NAME_LEN_MAX];

    memset(pValue, 0, sizeof(pValue));
    if (0 == strcmp((sbyte *)pInputBuf , "Default"))
    {
        pValue[0] = '1';
    }
    else if((0 == strcmp((sbyte *)pInputBuf , "Close")))
    {
        pValue[0] = '0';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Voice"))
    {
        pValue[0] = '2';
    }
    else
    {
        configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_ISSUING_SUCCESS_PROMPTING, (char *)pInputBuf);
        return OK;
    }

    configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_ISSUING_SUCCESS_PROMPTING, pValue);
    return OK;
}

void webIssuingSuccessPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_EGS_MODULE, "", CONFIG_EGS_ISSUING_SUCCESS_PROMPTING, temp);
    if(0 == strcmp("0", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
        return;
    }
    else if(0 == strcmp("1", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "1");
        return;
    }
    else if(0 == strcmp("2", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "2");
        return;
    }

    fileName = uListGet(fileList, sgWebIssuingSuccessIndex);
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
        vSotInfo(imWebCallConfigName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

void webIssuingSuccessPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    fileName = uListGet(fileList, sgWebIssuingSuccessIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(imWebCallConfigName, "get ring name falied!\n");
    }
}

void webIssuingSuccessPromptingIndexPlusPlusRead()
{
    sgWebIssuingSuccessIndex++;
}

void webIssuingFailedPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebIssuingFailedIndex = 0;
}

void webIssuingFailedPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
            vSotInfo(imWebCallConfigName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(imWebCallConfigName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS webIssuingFailedPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char pValue[FILE_NAME_LEN_MAX];

    memset(pValue, 0, sizeof(pValue));
    if (0 == strcmp((sbyte *)pInputBuf , "Default"))
    {
        pValue[0] = '1';
    }
    else if((0 == strcmp((sbyte *)pInputBuf , "Close")))
    {
        pValue[0] = '0';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Voice"))
    {
        pValue[0] = '2';
    }
    else
    {
        configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_ISSUING_FAILED_PROMPTING, (char *)pInputBuf);
        return OK;
    }

    configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_ISSUING_FAILED_PROMPTING, pValue);
    return OK;
}

void webIssuingFailedPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_EGS_MODULE, "", CONFIG_EGS_ISSUING_FAILED_PROMPTING, temp);
    if(0 == strcmp("0", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
        return;
    }
    else if(0 == strcmp("1", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "1");
        return;
    }
    else if(0 == strcmp("2", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "2");
        return;
    }

    fileName = uListGet(fileList, sgWebIssuingFailedIndex);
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
        vSotInfo(imWebCallConfigName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

void webIssuingFailedPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    fileName = uListGet(fileList, sgWebIssuingFailedIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(imWebCallConfigName, "get ring name falied!\n");
    }
}

void webIssuingFailedPromptingIndexPlusPlusRead()
{
    sgWebIssuingFailedIndex++;
}

void webRevokeCardPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebRevokeCardIndex = 0;
}

void webRevokeCardPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
            vSotInfo(imWebCallConfigName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(imWebCallConfigName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS webRevokeCardPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char pValue[FILE_NAME_LEN_MAX];

    memset(pValue, 0, sizeof(pValue));
    if (0 == strcmp((sbyte *)pInputBuf , "Default"))
    {
        pValue[0] = '1';
    }
    else if((0 == strcmp((sbyte *)pInputBuf , "Close")))
    {
        pValue[0] = '0';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Voice"))
    {
        pValue[0] = '2';
    }
    else
    {
        configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_REVOKE_CARD_PROMPTING, (char *)pInputBuf);
        return OK;
    }

    configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_REVOKE_CARD_PROMPTING, pValue);
    return OK;
}

void webRevokeCardPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_EGS_MODULE, "", CONFIG_EGS_REVOKE_CARD_PROMPTING, temp);
    if(0 == strcmp("0", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
        return;
    }
    else if(0 == strcmp("1", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "1");
        return;
    }
    else if(0 == strcmp("2", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "2");
        return;
    }

    fileName = uListGet(fileList, sgWebRevokeCardIndex);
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
        vSotInfo(imWebCallConfigName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

void webRevokeCardPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    fileName = uListGet(fileList, sgWebRevokeCardIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(imWebCallConfigName, "get ring name falied!\n");
    }
}

void webRevokeCardPromptingIndexPlusPlusRead()
{
    sgWebRevokeCardIndex++;
}

void webRevokeCardFailedPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebRevokeFailedCardIndex = 0;
}

void webRevokeCardFailedPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
            vSotInfo(imWebCallConfigName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(imWebCallConfigName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS webRevokeCardFailedPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char pValue[FILE_NAME_LEN_MAX];

    memset(pValue, 0, sizeof(pValue));
    if (0 == strcmp((sbyte *)pInputBuf , "Default"))
    {
        pValue[0] = '1';
    }
    else if((0 == strcmp((sbyte *)pInputBuf , "Close")))
    {
        pValue[0] = '0';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Voice"))
    {
        pValue[0] = '2';
    }
    else
    {
        configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_REVOKE_CARD_FAILED_PROMPTING, (char *)pInputBuf);
        return OK;
    }

    configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_REVOKE_CARD_FAILED_PROMPTING, pValue);
    return OK;
}

void webRevokeCardFailedPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    memset(temp, 0, sizeof(temp));
    configItemValueGet(CONFIG_EGS_MODULE, "", CONFIG_EGS_REVOKE_CARD_FAILED_PROMPTING, temp);
    if(0 == strcmp("0", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
        return;
    }
    else if(0 == strcmp("1", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "1");
        return;
    }
    else if(0 == strcmp("2", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "2");
        return;
    }

    fileName = uListGet(fileList, sgWebRevokeFailedCardIndex);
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
        vSotInfo(imWebCallConfigName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

void webRevokeCardFailedPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    fileName = uListGet(fileList, sgWebRevokeFailedCardIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(imWebCallConfigName, "get ring name falied!\n");
    }
}

void webRevokeCardFailedPromptingIndexPlusPlusRead()
{
    sgWebRevokeFailedCardIndex++;
}

void webDoorSensorPromptingInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebDoorSensorIndex = 0;
}

void webDoorSensorPromptingNumberGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
            vSotInfo(imWebCallConfigName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(imWebCallConfigName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS webDoorSensorPromptingWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char pValue[FILE_NAME_LEN_MAX];

    memset(pValue, 0, sizeof(pValue));
    if (0 == strcmp((sbyte *)pInputBuf , "Default"))
    {
        pValue[0] = '1';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Close"))
    {
        pValue[0] = '0';
    }
    else if(0 == strcmp((sbyte *)pInputBuf , "Voice"))
    {
        pValue[0] = '2';
    }
    else
    {
        configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_DOOR_SENSOR_PROMPTING, (char *)pInputBuf);
        return OK;
    }

    configItemValueSet(CONFIG_EGS_MODULE, "", CONFIG_EGS_DOOR_SENSOR_PROMPTING, pValue);
    return OK;
}

void webDoorSensorPromptingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    memset(temp, 0, sizeof(temp));

    configItemValueGet(CONFIG_EGS_MODULE, "", CONFIG_EGS_DOOR_SENSOR_PROMPTING, temp);
    if(0 == strcmp("0", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
        return;
    }
    else if(0 == strcmp("1", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "1");
        return;
    }
    else if(0 == strcmp("2", temp))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "2");
        return;
    }

    fileName = uListGet(fileList, sgWebDoorSensorIndex);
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
        vSotInfo(imWebCallConfigName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

void webDoorSensorPromptingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();

    fileName = uListGet(fileList, sgWebDoorSensorIndex);
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(imWebCallConfigName, "get ring name falied!\n");
    }
}

void webDoorSensorPromptingIndexPlusPlusRead()
{
    sgWebDoorSensorIndex++;
}


