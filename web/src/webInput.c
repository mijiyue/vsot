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
#include "storageApi.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "sysInfoApi.h"
#include "inputLogsApi.h"
#include "imUtils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WEB_INPUT_SMS_VALUE_MAX 20 

STATIC char *imWebInputLogName = "vsot.web.input";

STATIC int32_t sgWebCurrentInputIndex = 0;
STATIC int32_t sgWebInputRingTypeIndex = 0;
STATIC int32_t sgWebInputDssKeyIndex = 0;
STATIC int32_t sgWebInputSwitchKeyCtrl = 0;
STATIC int32_t sgWebInputSensorKeyCtrl = 0;
STATIC int32_t gWebInputModulePageModeInex = 0;
STATIC int32_t gWebCurrentInputModuleIndex = 0;

STATIC char webInputAction[WEB_INPUT_SMS_VALUE_MAX];
STATIC char webInputSMS[WEB_INPUT_SMS_VALUE_MAX];
STATIC char webInputDssKey[WEB_INPUT_SMS_VALUE_MAX];

STATIC char webVmdSMS[WEB_INPUT_SMS_VALUE_MAX];
STATIC char webVmdDssKey[WEB_INPUT_SMS_VALUE_MAX];


/**
 * @brief 获取输入口,Dsskey,SoftKey的总数
 */
void webInputDssKeyNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;

    /*默认funkey或softkey是携带了input个数*/
    num = configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_FUNCKEY_NUMS);
    num += configItemValueGetInteger(CONFIG_MODULE_PROP, "", CONFIG_PROP_SOFTDSSKEY_NUMS);

    if (num < 0)
    {
        vSotError(imWebInputLogName, "get number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }

    vSotDebug(imWebInputLogName, "num=[%d]\n", num);

}

/**
 * @brief 获取输入口个数
 */
void webInputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_NUMS);
    if (num < 0)
    {
        vSotError(imWebInputLogName, "get input number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }

    vSotDebug(imWebInputLogName, "num=[%d]\n", num);
    
}

/**
 * @brief 获取IO输入口个数
 */
void webInputIONumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = sysInfoGetInputNums() - sysInfoGetAlarmInputNums();
    if (num < 0)
    {
        vSotError(imWebInputLogName, "get input number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }

    vSotDebug(imWebInputLogName, "num=[%d]\n", num);
    
}

/**
 * @brief 获取报警输入口个数
 */
void webInputAlarmNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = sysInfoGetInputNums() - sysInfoGetAlarmInputNums() + 1;
    if (num < 0)
    {
        vSotError(imWebInputLogName, "get input number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }

    vSotDebug(imWebInputLogName, "num=[%d]\n", num);
    
}

void webInputIndexInit()
{
    sgWebCurrentInputIndex = 0;
}

void webInputAlarmIndexInit()
{
    sgWebCurrentInputIndex = sysInfoGetInputNums() - sysInfoGetAlarmInputNums();
}

void webInputAlarmNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (sgWebCurrentInputIndex + 1 - sysInfoGetInputNums() + sysInfoGetAlarmInputNums()));
}

void webInputNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (sgWebCurrentInputIndex+1));
}

void webInputEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char pValue[20];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    memset(pValue, 0 ,sizeof(pValue));
    index = sgWebCurrentInputIndex+1;

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ENABLE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName);
    
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webInputEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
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

    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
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

void webInputDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    char num[40] = {0};
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentInputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DURATION);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName,num);
    memcpy((char *)pOutputBuf,num,strlen(num) + 1);
}

RLSTATUS webInputDurationWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DURATION);

    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, (char *)pInputBuf))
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

void webDescriptionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DESCRIPTION, (char *)pOutputBuf);
}

RLSTATUS webDescriptionWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    return configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DESCRIPTION, (char *)pInputBuf);
}

void webInputModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentInputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_MODE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName);
 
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

RLSTATUS webInputModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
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

void webInputDssKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebInputDssKeyIndex = 0;
    sgWebInputSwitchKeyCtrl = 0;
    sgWebInputSensorKeyCtrl = 0;
}

void webInputSwitchKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebInputSwitchKeyCtrl = 1;
    sgWebInputSensorKeyCtrl = 0;
}

void webInputSensorKeyInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebInputSwitchKeyCtrl = 0;
    sgWebInputSensorKeyCtrl = 1;
}


void webDssKeyNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    num = dsskeySoftDsskeyGetNums();

    sprintf((char *)pOutputBuf, "%d", num);
    
}

void webInputDssKeyIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (sgWebInputDssKeyIndex+1));
}

void webInputActionRead()
{
    char itemName[40];
    int32_t index=0;
      
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentInputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ACTION);
    memset(webInputAction, 0, sizeof(webInputAction));
    configItemValueGetWithLen(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, webInputAction, sizeof(webInputAction));
}

void webInputSendSmsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    webInputActionRead();
    if (NULL != uStrCaseStr(webInputAction, KVD_InputSendSms))
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

void webInputDssKeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pValue[40];

    memset(pValue, 0, sizeof(pValue));

    if (sgWebInputSwitchKeyCtrl)
    {
        snprintf(pValue, sizeof(pValue), "%s%d", KVD_InputSwitch, sgWebInputDssKeyIndex+1);
    }
    else if (sgWebInputSensorKeyCtrl)
    {
        snprintf(pValue, sizeof(pValue), "%s%d", KVD_InputSensor, sgWebInputDssKeyIndex+1);
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s%d", KVD_InputDsskey, sgWebInputDssKeyIndex+1);
    }
    webInputActionRead();
    if (NULL != uStrCaseStr(webInputAction, pValue))
    {
        sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webInputSendSmsWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        memset(webInputSMS, 0, sizeof(webInputSMS));
        snprintf(webInputSMS, sizeof(webInputSMS), "%s", KVD_InputSendSms);
    }
    else
    {
        *(char *)webInputSMS = '\0';
    }
 
    return OK;
}

RLSTATUS webInputDssKeyWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];
    char pValue[WEB_INPUT_SMS_VALUE_MAX];
    memset(pValue, 0, WEB_INPUT_SMS_VALUE_MAX);

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ACTION);
    memset(webInputDssKey, 0, sizeof(webInputDssKey));
    snprintf(webInputDssKey, sizeof(webInputDssKey), "%s", (char *)pInputBuf);
    if (strlen(webInputDssKey) > 0)
    {
        uStrToLower(webInputDssKey);
    }

    if (NULL != uStrCaseStr(webInputSMS, KVD_InputSendSms))
    {
        if (NULL != uStrCaseStr(webInputDssKey, KVD_InputDsskey)
            || NULL != uStrCaseStr(webInputDssKey, KVD_InputSwitch)
            || NULL != uStrCaseStr(webInputDssKey, KVD_InputSensor))
        {
            sprintf(pValue, "%s;%s", webInputSMS, webInputDssKey);
        }
        else
        {
            sprintf(pValue, "%s", webInputSMS);
        }
        memset(webInputSMS, 0, sizeof(webInputSMS));
    }
    else if (NULL != uStrCaseStr(webInputDssKey, KVD_InputDsskey)
        || NULL != uStrCaseStr(webInputDssKey, KVD_InputSwitch)
        || NULL != uStrCaseStr(webInputDssKey, KVD_InputSensor))
    {
        sprintf(pValue, "%s", webInputDssKey);
    }
    else
    {
        sprintf(pValue, "%s", "None");
    }

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, pValue);
    return OK;
}

void webRingTypeTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebInputRingTypeIndex = 0;
}

void webRingTypeNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
            vSotInfo(imWebInputLogName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(imWebInputLogName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS webInputRingSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_RING);

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, pInputBuf);

    return OK;
}

void webRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    memset(itemName, 0, sizeof(itemName));
    sprintf(itemName, "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, sgWebCurrentInputIndex+1, CONFIG_VSOT_INPUT_RING);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, temp);
    
    fileName = uListGet(fileList, sgWebInputRingTypeIndex);

    if(fileName)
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
        vSotInfo(imWebInputLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }   
}

void webInputRingNameGet(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    fileName = uListGet(fileList, sgWebInputRingTypeIndex);
    
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(imWebInputLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }   
}

void webTamperRingSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[40];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_TAMPER_LIST, CONFIG_VSOT_TAMPER_RING, temp);
    
    fileName = uListGet(fileList, sgWebInputRingTypeIndex);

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
        vSotInfo(imWebInputLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }
}

void webTypeTabIndexPlusRead()
{
    sgWebInputRingTypeIndex++;
}

void webInputDssKeyPlusRead()
{
    sgWebInputDssKeyIndex++;
}

void webInputIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sgWebCurrentInputIndex++;
}

void webInputNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentInputIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DEVICE_NAME);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, pOutputBuf);
}

RLSTATUS webInputNameWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    sbyte pTempString[32];
    
    memset(itemName, 0 ,sizeof(itemName));
    memset(pTempString, 0 ,sizeof(pTempString));

    if (OK == WCTOOLS_RetrieveArgument (pArgs, 0, pTempString, 32))
    {
        index = atoi(pTempString);
    }

//    snprintf(pTempString, sizeof(pTempString), "IO_INPUT_AREA_RW(%d)", index);
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DEVICE_NAME);
    return configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, pInputBuf);
}

void webInputRestCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;

    index = sgWebCurrentInputIndex+1;
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DEVICE_RES_CODE);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, pOutputBuf);
}

RLSTATUS webInputRestCodeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    sbyte pTempString[32];

    if (OK == WCTOOLS_RetrieveArgument (pArgs, 0, pTempString, 32))
    {
        index = atoi(pTempString);
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DEVICE_RES_CODE);
    return configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, pInputBuf);
}


void webMotionDetectionSupportRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_VMD);
    if (num)
    {
        sprintf((char *)pOutputBuf, "%d", 1);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", 0);
    }  
    return;
}

void webMotionDetectionRangeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_VMD_RANGE, pOutputBuf);
    return ;
}

RLSTATUS webMotionDetectionRangeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_VMD_RANGE, (char*)pInputBuf))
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

void webMotionDetectionEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ENABLE_VMD, pOutputBuf);
    return ;
}

RLSTATUS webMotionDetectionEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_ENABLE_VMD, (char*)pInputBuf);

}


void webMotionDetectionDurationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_VMD_DURATION, pOutputBuf);
}

RLSTATUS webMotionDetectionDurationWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_VMD_DURATION, (char *)pInputBuf))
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


void webMotionDetectionDssKeyRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char pValue[40];
    char webVmdAction[WEB_INPUT_SMS_VALUE_MAX];

    memset(pValue, 0, sizeof(pValue));
    memset(webVmdAction, 0, sizeof(webVmdAction));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_VMD_ACTION, webVmdAction);
    snprintf(pValue, sizeof(pValue), "%s%d", KVD_InputDsskey, sgWebInputDssKeyIndex+1);
    if (NULL != uStrCaseStr(webVmdAction, pValue))
    {
        sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}


RLSTATUS webMotionDetectionDssKeyWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    sbyte pTempString[20];
    int32_t index = 1;
    char itemName[40];
    char pValue[WEB_INPUT_SMS_VALUE_MAX];
    memset(pValue, 0, WEB_INPUT_SMS_VALUE_MAX);

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, sizeof(pTempString)))
    {
        index = atoi( pTempString );
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ACTION);
    memset(webVmdDssKey, 0, sizeof(webVmdDssKey));
    snprintf(webVmdDssKey, sizeof(webVmdDssKey), "%s", (char *)pInputBuf);
    if (strlen(webVmdDssKey) > 0)
    {
        uStrToLower(webVmdDssKey);
    }

    if (NULL != uStrCaseStr(webVmdSMS, KVD_InputSendSms))
    {
        if (NULL != uStrCaseStr(webVmdDssKey, KVD_InputDsskey))
        {
            sprintf(pValue, "%s;%s", webVmdSMS, webVmdDssKey);
        }
        else
        {
            sprintf(pValue, "%s", webVmdSMS);
        }
        memset(webVmdSMS, 0, sizeof(webVmdSMS));
    }
    else if (NULL != uStrCaseStr(webVmdDssKey, KVD_InputDsskey))
    {
        sprintf(pValue, "%s", webVmdDssKey);
    }
    else
    {
        sprintf(pValue, "%s", "None");
    }

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_VMD_ACTION, pValue);
    return OK;
}

void webMotionDetectionSendSmsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char webVmdAction[WEB_INPUT_SMS_VALUE_MAX];

    memset(webVmdAction, 0, sizeof(webVmdAction));
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_VMD_ACTION, webVmdAction);
    if (NULL != uStrCaseStr(webVmdAction, KVD_InputSendSms))
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webMotionDetectionSendSmsWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    if (0 == strcmp((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        memset(webVmdSMS, 0, sizeof(webVmdSMS));
        snprintf(webVmdSMS, sizeof(webVmdSMS), "%s", KVD_InputSendSms);
    }
    else
    {
        *(char *)webVmdSMS = '\0';
    }
 
    return OK;
}

void webMotionDetectionRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_VMD_RING, temp);
    
    fileName = uListGet(fileList, sgWebInputRingTypeIndex);

    if(fileName)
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
        vSotInfo(imWebInputLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }   
}

RLSTATUS webMotionDetectionRingTypeWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_VMD_RING, pInputBuf);

    return OK;
}

/*input module*/
void webInputModuleIndexInit()
{
    gWebCurrentInputModuleIndex = sysInfoGetInputNums() - sysInfoGetAlarmInputNums();;
}

void webInputModuleNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (gWebCurrentInputModuleIndex+1- sysInfoGetInputNums() + sysInfoGetAlarmInputNums()));
}

void webInputModuleIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebCurrentInputModuleIndex++;
}

void webInputModuleEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char inputList[40];
    char pValue[20];
    int32_t index=0;
    int32_t pageMode = 0;
    int32_t num = 0;

    memset(itemName, 0 ,sizeof(itemName));
    memset(inputList, 0, sizeof(inputList));
    memset(pValue, 0 ,sizeof(pValue));
    pageMode = gWebInputModulePageModeInex+1;
    index = gWebCurrentInputModuleIndex+1  - sysInfoGetInputNums() + sysInfoGetAlarmInputNums();
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUTMODULE_PREFIX, index, CONFIG_VSOT_INPUTMODULE_ENABLE);
    snprintf(inputList, sizeof(inputList), "%s%d%s", CONFIG_VSOT_INPUTMODULE_LIST, pageMode, CONFIG_VSOT_INPUTMODULE_LIST_END);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, inputList, itemName);
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webInputModuleEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char inputList[40];
    char pValue[20];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(inputList, 0, sizeof(inputList));
    memset(pValue, 0, sizeof(pValue));

    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUTMODULE_PREFIX, index, CONFIG_VSOT_INPUTMODULE_ENABLE);
    snprintf(inputList, sizeof(inputList), "%s%d%s", CONFIG_VSOT_INPUTMODULE_LIST, gWebInputModulePageModeInex+1, CONFIG_VSOT_INPUTMODULE_LIST_END);

    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, inputList, itemName, pValue);
    return OK;
}

void webInputModulePageModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", gWebInputModulePageModeInex);
}

RLSTATUS webInputModulePageModeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    gWebInputModulePageModeInex = atoi((char *)pInputBuf);
    return OK;
}

void webInputModuleNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_ALARM_NUMS);
    if (num < 0)
    {
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }
    
}

void webInputAlarmModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;

    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_INPUT_ALARM_MODE);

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


RLSTATUS webInputAlarmModeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
{
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_INPUT_ALARM_MODE, (char *)pInputBuf);
    return OK;
}

void webInputModuleAlarmDelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char inputList[40];
    int32_t index=0;
    int32_t num = 0;
    sbyte4 receivedOption;
    char pTempString[32];

    memset(itemName, 0 ,sizeof(itemName));
    memset(inputList, 0 ,sizeof(inputList));

    index = gWebCurrentInputModuleIndex+1- sysInfoGetInputNums() + sysInfoGetAlarmInputNums();
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUTMODULE_PREFIX, index, CONFIG_VSOT_INPUTMODULE_DEVICE_ALARM_DELAY);
    snprintf(inputList, sizeof(inputList), "%s%d%s", CONFIG_VSOT_INPUTMODULE_LIST, gWebInputModulePageModeInex+1, CONFIG_VSOT_INPUTMODULE_LIST_END);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, inputList, itemName);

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

RLSTATUS webInputModuleAlarmDelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char inputList[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(inputList, 0 ,sizeof(inputList));

    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUTMODULE_PREFIX, index, CONFIG_VSOT_INPUTMODULE_DEVICE_ALARM_DELAY);
    snprintf(inputList, sizeof(inputList), "%s%d%s", CONFIG_VSOT_INPUTMODULE_LIST, gWebInputModulePageModeInex+1, CONFIG_VSOT_INPUTMODULE_LIST_END);
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, inputList, itemName, (char *)pInputBuf))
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

void webInputModuleNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char inputList[40];
    int32_t index=0;

    memset(itemName, 0 ,sizeof(itemName));
    memset(inputList, 0, sizeof(inputList));

    index = gWebCurrentInputModuleIndex+1;

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DEVICE_NAME);
    configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, pOutputBuf);
}

void webInputModuleRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t index=0;
    int32_t num = 0;

    memset(itemName, 0 ,sizeof(itemName));
    index = gWebCurrentInputModuleIndex+1;

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DEVICE_ZONE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName);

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


void webInputModuleArmedDelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    char inputList[40];
    int32_t index=0;
    int32_t num = 0;
    sbyte4 receivedOption;
    char pTempString[32];

    memset(itemName, 0 ,sizeof(itemName));
    memset(inputList, 0 ,sizeof(inputList));

    index = gWebCurrentInputModuleIndex+1- sysInfoGetInputNums() + sysInfoGetAlarmInputNums();
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUTMODULE_PREFIX, index, CONFIG_VSOT_INPUTMODULE_DEVICE_ARMED_DELAY);
    snprintf(inputList, sizeof(inputList), "%s%d%s", CONFIG_VSOT_INPUTMODULE_LIST, gWebInputModulePageModeInex+1, CONFIG_VSOT_INPUTMODULE_LIST_END);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, inputList, itemName);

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

RLSTATUS webInputModuleArmedDelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];
    char inputList[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    memset(inputList, 0 ,sizeof(inputList));

    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUTMODULE_PREFIX, index, CONFIG_VSOT_INPUTMODULE_DEVICE_ARMED_DELAY);
    snprintf(inputList, sizeof(inputList), "%s%d%s", CONFIG_VSOT_INPUTMODULE_LIST, gWebInputModulePageModeInex+1, CONFIG_VSOT_INPUTMODULE_LIST_END);
    if (ERROR == configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, inputList, itemName, (char *)pInputBuf))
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

/*input zone*/
void webInputZoneTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t index=0;
    int32_t num = 0;

    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentInputIndex+1;

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DEVICE_ZONE);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName);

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

RLSTATUS webInputZoneTypeWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DEVICE_ZONE);

    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, (char *)pInputBuf);


    return OK;
}

void webInputZoneAlarmRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));
    index = sgWebCurrentInputIndex+1;

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DEVICE_ALARM);
    num = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName);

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

RLSTATUS webInputZoneAlarmWrite(environment * pEnv, void * pObject, void *pInputBuf, sbyte * pArgs)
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

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_DEVICE_ALARM);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, (char *)pInputBuf);

    return OK;
}

/*input logs*/

/************************************************ input Log ************************************/

#define INPUT_LOG_PER_PAGE_NUM    10
STATIC int32_t gInputLogCurPageIndex = 1;
STATIC int32_t gInputLogMaxPageIndex = 1;
STATIC int32_t gInputLogTotalNumber = 0;
STATIC sDbResult_t *gWebInputLogSearchResult = NULL;

static void webInputLogRefresh()
{
    sDbResult_t *result = NULL;
    int32_t offset = 0;

    if (gWebInputLogSearchResult)
    {
        inputLogsSearchResultFree(gWebInputLogSearchResult);
        gWebInputLogSearchResult = NULL;
    }
    
    offset = (gInputLogCurPageIndex-1)*INPUT_LOG_PER_PAGE_NUM;
    result = inputLogsNormalInfoSearch(SORT_DESC, INPUT_LOG_PER_PAGE_NUM, offset);
    if (result == NULL)
    {
        vSotError(imWebInputLogName, "log search falied!\n");
        return ;
    }
    
    gWebInputLogSearchResult = result;
}

void webInputLogInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gInputLogTotalNumber = inputLogsDbListTotalGet();
    
    if (gInputLogTotalNumber > 0)
    {
        if (gInputLogTotalNumber%INPUT_LOG_PER_PAGE_NUM == 0)
        {
            gInputLogMaxPageIndex = gInputLogTotalNumber/INPUT_LOG_PER_PAGE_NUM;
        }
        else
        {
            gInputLogMaxPageIndex = (gInputLogTotalNumber/INPUT_LOG_PER_PAGE_NUM)+1;
        }
    }
    else
    {
        gInputLogMaxPageIndex = 1;
    }

    if (gInputLogCurPageIndex > gInputLogMaxPageIndex)
    {
        gInputLogCurPageIndex = 1;
    }

    webInputLogRefresh();

}


void webInputLogTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%u",gInputLogTotalNumber);
}

RLSTATUS webInputLogDelAll(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    inputLogsInfoDelAll();
    return OK;
}

void webInputLogPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gInputLogMaxPageIndex);
}

void webInputLogPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gInputLogCurPageIndex);
}

RLSTATUS webInputLogPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    gInputLogCurPageIndex = atoi(pInputBuf);
    return OK;
}

extern void webInputLogTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int logNumber=0;

    if (gInputLogTotalNumber > INPUT_LOG_PER_PAGE_NUM)
    {
        if ((gInputLogTotalNumber-(gInputLogCurPageIndex-1)*INPUT_LOG_PER_PAGE_NUM) < INPUT_LOG_PER_PAGE_NUM)
        {
            logNumber = (gInputLogTotalNumber-(gInputLogCurPageIndex-1)*INPUT_LOG_PER_PAGE_NUM);
        }
        else
        {
            logNumber = INPUT_LOG_PER_PAGE_NUM;
        }

    }
    else
    {
        logNumber = gInputLogTotalNumber;
    }
    sprintf(pOutputBuf,"%d",logNumber);
    
}

extern void webInputLogIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebInputLogSearchResult==NULL || index > gWebInputLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebInputLogSearchResult->column);
    sprintf(pOutputBuf, "%d", atoi(gWebInputLogSearchResult->result[i+1]));
}

extern void webInputLogStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebInputLogSearchResult==NULL || index > gWebInputLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebInputLogSearchResult->column);
    sprintf(pOutputBuf, "%d", atoi(gWebInputLogSearchResult->result[i+2]));
}

extern void webInputLogNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebInputLogSearchResult==NULL || index > gWebInputLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebInputLogSearchResult->column);
    sprintf(pOutputBuf, "%s", gWebInputLogSearchResult->result[i+3]);
}


extern void webInputLogTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    char timeStr[80];
    int32_t i;

    if(gWebInputLogSearchResult==NULL || index > gWebInputLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebInputLogSearchResult->column);
    imTimetoStr(timeStr, atoi(gWebInputLogSearchResult->result[i+4]), 80);
    sprintf(pOutputBuf, "%s", timeStr);
}

extern void webInputLogTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebInputLogSearchResult==NULL || index > gWebInputLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebInputLogSearchResult->column);
    sprintf(pOutputBuf, "%d", atoi(gWebInputLogSearchResult->result[i+5]));
}

/*input logs  end*/



