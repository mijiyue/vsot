/**
 * @file webMain.c
 * @brief vSot 网页相关处理
 * @author Candy 2018-12-04
 */

#include "webHttpApi.h"
#include "webInput.h"
#include "webOutput.h"
#include "webTamper.h"
#include "webNoise.h"
#include "webDuressAlarm.h"
#include "webSecurity.h"
#include "webActionUrl.h"
#include "webFdms.h"
#include "webFunckey.h"
#include "webCallConfig.h"
#include "webLed.h"
#include "webApi.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "rc_database.h"
#include "configApi.h"
#include "sysInfoStatus.h"
#include "sysInfoApi.h"
#include "webUnit.h"
#include "rtspMainApi.h"
#include "webSerial.h"
#include "storageApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebLogName = "vsot.web.main";
STATIC bool_t gWebInitialized = FALSE;

/*******************************************  common  *************************************/
RLSTATUS vsotDefaultLoadWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    return OK;
}

RLSTATUS vsotDefaultDeleteAllWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char value[40];

    if (strcmp(pInputBuf, "EgsLogDelete")==0)
    {
        egsLogDelAll(pEnv, pObject, pInputBuf, pArgs);
    }

    if (strcmp(pInputBuf, "InputLogDelete")==0)
    {
        webInputLogDelAll(pEnv, pObject, pInputBuf, pArgs);
    }

    return OK;
}

void webPIDRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_PRODUCT_ID, pOutputBuf);
}

void webPowerTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_POWER_TYPE, pOutputBuf);
}

void webSkipBootToneRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t value = 0;

    if (NULL == pOutputBuf)
    {
        vSotError(imWebLogName, "get skip boot tone failed! pOutputBuf is null\n");
        return;
    }

    value = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SKIP_BOOTTONE);
    if (0 > value)
    {
        vSotError(imWebLogName, "get skip boot tone failed! value error\n");
        return;
    }

    if (1 == value)
    {
        snprintf((char *)pOutputBuf, strlen("CHECKED") + 1, "CHECKED");
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
    
    return;
}

RLSTATUS webSkipBootToneWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char pValue[8];

    memset(pValue, 0, sizeof(pValue));
    if(NULL == pInputBuf)
    {
        vSotError(imWebLogName, "set skip boot tone failed!\n");
        return ERROR;
    }

    if(0 == strncmp((char *)pInputBuf, "ON", 2))
    {
        pValue[0] = '1';
    }
    else
    {
        pValue[0] = '0';
    }
    
    configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SKIP_BOOTTONE, pValue);

    return OK;
}

void webSDCardInfoRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    uint64_t total = 0;
    uint64_t memfree = 0;
    uint64_t MB = 1048576.0;
    char devicePath[64] = {0};
    char mountPath[64] = {0};

    sIoctl(SYSINFO_SD_DEVICE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, devicePath);
    sIoctl(SYSINFO_SD_MOUNT_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, mountPath);

    if (OK == sysGetSDCardInfo(devicePath, mountPath, &total, &memfree))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%llu/%llu(M)", (total/MB - memfree/MB) , (total/MB));
    }
    else
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "N/A");
    }
}
//sbc provision url
void ReadSBCProvisionUrl(environment *pEnv, void *pHtmlOutputBuf, void *pObject, char *pArgs)
{    
    configItemValueGetWithLen(CONFIG_UI_DEFINED_MAIN_MODULE, "", "SBC Provision Url:", pHtmlOutputBuf, kMagicMarkupBufferSize);
}

RLSTATUS WriteSBCProvisionUrl(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_UI_DEFINED_MAIN_MODULE, "", "SBC Provision Url:", pInputBuf);
    return OK;
}

void webCameraEnableOnvifRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLogName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_ONVIF_MODULE, "", CONFIG_VSOT_ENABLE_ONVIF, itemValue, sizeof(itemValue));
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

void webCameraEnableOnvifAuthRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLogName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_ONVIF_MODULE, "", CONFIG_VSOT_ENABLE_ONVIF_AUTH, itemValue, sizeof(itemValue));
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

RLSTATUS webCameraEnableOnvifWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_ONVIF_MODULE, "", CONFIG_VSOT_ENABLE_ONVIF, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraEnableOnvifAuthWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_ONVIF_MODULE, "", CONFIG_VSOT_ENABLE_ONVIF_AUTH, (char *)pInputBuf);
    return OK;
}

void webCameraOnvifUsrnameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
	configItemValueGet(CONFIG_VSOT_ONVIF_MODULE, "", CONFIG_VSOT_ONVIF_SERVER_USER, pOutputBuf);  
}

RLSTATUS webCameraOnvifUsrnameWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    // if(NULL == pInputBuf || strlen(pInputBuf) == 0)
    // {
    //     VD_ERROR_ClearError("IP");
    //     VD_ERROR_RegisterError("IP", -60020, NULL);
    //     return ERROR;
    // }

    if (ERROR == configItemValueSet(CONFIG_VSOT_ONVIF_MODULE, "", CONFIG_VSOT_ONVIF_SERVER_USER, (char *)pInputBuf))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60015, NULL);
        return ERROR;
    }

    return OK;
}

void webCameraOnvifPasswdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs) 
{
	configItemValueGet(CONFIG_VSOT_ONVIF_MODULE, "", CONFIG_VSOT_ONVIF_SERVER_PASSWD, pOutputBuf);  
}

RLSTATUS webCameraOnvifPasswdWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    // if(NULL == pInputBuf || strlen(pInputBuf) == 0)
    // {
    //     VD_ERROR_ClearError("IP");
    //     VD_ERROR_RegisterError("IP", -60020, NULL);
    //     return ERROR;
    // }

    if (ERROR == configItemValueSet(CONFIG_VSOT_ONVIF_MODULE, "", CONFIG_VSOT_ONVIF_SERVER_PASSWD, (char *)pInputBuf))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60015, NULL);
        return ERROR;
    }

    return OK;
}

void webCameraEnableRtspAuthRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLogName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_AUTH, itemValue, sizeof(itemValue));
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

RLSTATUS webCameraEnableRtspAuthWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_AUTH, (char *)pInputBuf);
    return OK;
}

void webCameraRtspEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLogName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_ENABLE_RTSP, itemValue, sizeof(itemValue));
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

RLSTATUS webCameraRtspEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configErrNo_e ret = CONF_OK;

    if (ERROR == configItemValueSet(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_ENABLE_RTSP, (char *)pInputBuf))
    {
        ret = configErrNoGet();

        if (CONF_EPRE_PROC_FAILED == ret)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60019, NULL);
            return ERROR;
        }
    }

    return OK;
}

void webRtspAudioEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLogName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_ENABLE_RTSP_AUDIO, itemValue, sizeof(itemValue));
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

RLSTATUS webRtspAudioEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_ENABLE_RTSP_AUDIO, (char *)pInputBuf);
    return OK;
}

void webRtspUsrnameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
	configItemValueGet(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_SERVER_USER, pOutputBuf);  
}

RLSTATUS webRtspUsrnameWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configErrNo_e ret = CONF_OK;

    if(NULL == pInputBuf || strlen(pInputBuf) == 0)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60018, NULL);
        return ERROR;
    }

    if (ERROR == configItemValueSet(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_SERVER_USER, (char *)pInputBuf))
    {
        ret = configErrNoGet();

        if (CONF_EPRE_PROC_FAILED == ret)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60019, NULL);
            return ERROR;
        }
        else if (ret == CONF_EVAL_OUT_OF_RANGE)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60015, NULL);
            return ERROR;
        }
    }
    
    return OK;
}

void webRtspPasswdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_SERVER_PASSWD, pOutputBuf);  
}

RLSTATUS webRtspPasswdWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configErrNo_e ret = CONF_OK;

    if(NULL == pInputBuf || strlen(pInputBuf) == 0)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60018, NULL);
        return ERROR;
    }

    if (ERROR == configItemValueSet(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_SERVER_PASSWD, (char *)pInputBuf))
    {
        ret = configErrNoGet();

        if (CONF_EPRE_PROC_FAILED == ret)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60019, NULL);
            return ERROR;
        }
        else if (ret == CONF_EVAL_OUT_OF_RANGE)
        {
            VD_ERROR_ClearError("IP");
            VD_ERROR_RegisterError("IP", -60015, NULL);
            return ERROR;
        }
    }

    return OK;
}

void webRtspMainStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLogName, "param error!");
        return;
    }
        
#ifdef __RTSP_SUPPORT__
    rtspServerUrlGet(pOutputBuf, kMagicMarkupBufferSize, 1);
#endif
}

void webRtspSubStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLogName, "param error!");
        return;
    }
#ifdef __RTSP_SUPPORT__
    rtspServerUrlGet(pOutputBuf, kMagicMarkupBufferSize, 2);
#endif
}

void webRtspH265MainStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLogName, "param error!");
        return;
    }
#ifdef __RTSP_SUPPORT__
    rtspServerUrlGet(pOutputBuf, kMagicMarkupBufferSize, 3);
#endif
}

void webRtspH265SubStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebLogName, "param error!");
        return;
    }
#ifdef __RTSP_SUPPORT__
    rtspServerUrlGet(pOutputBuf, kMagicMarkupBufferSize, 4);
#endif
}

RLSTATUS webUiDefaultStandbyModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t defaultStandbyMode = 0;

    defaultStandbyMode = configItemValueGetInteger(CONFIG_UI_MODULE, "", CONFIG_UI_DEFAULT_STANDBY_MODE);
    sprintf((char *)pOutputBuf, "%d", defaultStandbyMode);
    return OK;
}

RLSTATUS webUiDefaultThemeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t defaultTheme = 0;

    defaultTheme = configItemValueGetInteger(CONFIG_UI_MODULE, "", CONFIG_UI_DEFAULT_THEME);
    sprintf((char *)pOutputBuf, "%d", defaultTheme);
    return OK;
}

RLSTATUS webUiDefaultStandbyModeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_UI_MODULE, "", CONFIG_UI_DEFAULT_STANDBY_MODE, (char *)pInputBuf);
    return OK;
}

void webDoorSourceConfigRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t platformType = -1;
    char platformUrl[URL_LEN_MAX] = {0};
    platformType = configItemValueGetInteger(PLATFORM_ACCESS_CONFIG_MODULE, NULL, PLATFORM_ACCESS_SERVER_TYPE);
    configItemValueGetWithLen(PLATFORM_ACCESS_CONFIG_MODULE, NULL,  PLATFORM_ACCESS_URL, platformUrl, URL_LEN_MAX);

    if(2 == platformType && '\0' != platformUrl[0])
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize, "%s", "1");
    }
    else
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize, "%s", "0");
    }
}

/**
 * @brief vSot web 模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t webModuleInit()
{
    if (TRUE == gWebInitialized)
    {
        vSotInfo(imWebLogName, "vsot web already init!\n");
        return OK;
    }
    
    DB_CreateEntry("vSotDefaultLoad", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, vsotDefaultLoadWrite, NULL, 0);
    DB_CreateEntry("vSotDefaultDeleteAll", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, vsotDefaultDeleteAllWrite, NULL, 0);

    DB_CreateEntry("VSOT_PID_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webPIDRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_INPUT_NUMS_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("InputIndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputIndexInit, NULL, NULL, 0);
    DB_CreateEntry("InputLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("InputNum_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("InputNum_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputEnable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputEnableRead, webInputEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_InputDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputDurationRead, webInputDurationWrite, NULL, 0);    
    DB_CreateEntry("Description_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webDescriptionRead, webDescriptionWrite, NULL, 0);
    DB_CreateEntry("VSOT_PowerType_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webPowerTypeRead, NULL, NULL, 0);

    DB_CreateEntry("VSOT_InputModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputModeRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webInputModeWrite, NULL, 0);
    
    DB_CreateEntry("VSOT_InputSendSMS_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputSendSmsRead, webInputSendSmsWrite, NULL, 0);
    DB_CreateEntry("InputDssKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyInit, NULL, NULL, 0);
    DB_CreateEntry("InputSwitchKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputSwitchKeyInit, NULL, NULL, 0);
    DB_CreateEntry("InputSensorKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputSensorKeyInit, NULL, NULL, 0);

    DB_CreateEntry("VSOT_DssKeyNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webDssKeyNumberRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputDsskeySelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputDssKey_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyIndexRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputDssKey_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webInputDssKeyWrite, NULL, 0);
    DB_CreateEntry("InputDssKeyPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyPlusRead, NULL, NULL, 0);

    DB_CreateEntry("VSOT_VMD_SUP_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webMotionDetectionSupportRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_MotionDetecionEnable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webMotionDetectionEnableRead, webMotionDetectionEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_MotionDetecionDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webMotionDetectionDurationRead, webMotionDetectionDurationWrite, NULL, 0);   
    DB_CreateEntry("VSOT_MotionDetecionDssKey_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webMotionDetectionDssKeyWrite, NULL, 0);
    DB_CreateEntry("VSOT_MotionDetecionDsskeySelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webMotionDetectionDssKeyRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_MotionDetecionSendSMS_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webMotionDetectionSendSmsRead, webMotionDetectionSendSmsWrite, NULL, 0);
    DB_CreateEntry("VSOT_MotionDetecionRing_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webMotionDetectionRingTypeSelectRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_MotionDetecionRing_W", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webMotionDetectionRingTypeWrite, NULL, 0);
    
    DB_CreateEntry("VSOT_InputRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webInputRingSelectWrite, NULL, 0);
    DB_CreateEntry("InputRingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webRingTypeTabInit, NULL, NULL, 0);
    DB_CreateEntry("InputRingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webRingTypeNumberRead, NULL, NULL, 0);
    DB_CreateEntry("InputRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webRingTypeSelectRead, NULL, NULL, 0);    
    DB_CreateEntry("VSOT_InputRingType_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputRingNameGet, NULL, NULL, 0);
    DB_CreateEntry("InputRingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webTypeTabIndexPlusRead, NULL, NULL, 0);
    
    DB_CreateEntry("VSOT_ALARM_SUP_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webTamperSupportRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_TamperAlarm_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webTamperEnableRead, webTamperEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_TamperCode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webTamperCodeRead, webTamperCodeWrite, NULL, 0);
    DB_CreateEntry("VSOT_TamperReset_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webTamperResetRead, webTamperResetWrite, NULL, 0);
    DB_CreateEntry("VSOT_TamperStatusReset_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webTamperStatusResetRead, webTamperStatusResetWrite, NULL, 0);

    DB_CreateEntry("VSOT_AlermRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webTamperRingSelectWrite, NULL, 0);
    DB_CreateEntry("AlermRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webTamperRingSelectRead, NULL, NULL, 0);

    DB_CreateEntry("VSOT_EnableLogs_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webEnableLogsRead, webEnableLogsWrite, NULL, 0);
    DB_CreateEntry("VSOT_RingDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webRingDurationRead, webRingDurationWrite, NULL, 0);
    DB_CreateEntry("VSOT_InputRingtoneDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputAlarmRingDurationRead, webInputAlarmRingDurationWrite, NULL, 0);
    DB_CreateEntry("VSOT_ServerAddr_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webServerAddrRead, webServerAddrWrite, NULL, 0);
    DB_CreateEntry("VSOT_Messaage_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webSecurityMassageRead, webSecurityMassageWrite, NULL, 0);

    DB_CreateEntry("VSOT_Input_Name_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputNameRead, webInputNameWrite, NULL, 0);
    DB_CreateEntry("VSOT_RestCode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputRestCodeRead, webInputRestCodeWrite, NULL, 0);

    DB_CreateEntry("VSOT_DOOR_NUMS_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webDoorNumsRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_Output_Nums_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("OutputIndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputIndexInit, NULL, NULL, 0);
    DB_CreateEntry("OutputLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("OutputNum_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("OutputNum_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_OutputEnable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputEnableRead, webOutputEnableWrite, NULL, 0);

    DB_CreateEntry("VSOT_Outputlevel_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webOutputStateRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_OutputState_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webOutputStateWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputDurationRead, webOutputDurationWrite, NULL, 0);

    DB_CreateEntry("VSOT_Output_SipRegisterFail_Enable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputEnableSipRegisterFailRead, webOutputEnableSipRegisterFailWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputWaitingTime_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputWaitingTimeRead, webOutputWaitingTimeWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputResetCode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputSipResetCodeRead, webOutputSipResetCodeWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputSipLine_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webOutputSipLineRead, webOutputSipLineWrite, NULL, 0);

    DB_CreateEntry("VSOT_OutputTrigByDTMF_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputDtmfEnableRead, webOutputDtmfEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDTMFCode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputDtmfCodeRead, webOutputDtmfCodeWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDTMFReset_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputDtmfResetRead, webOutputDtmfResetWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDTMFControl_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webDtmfResetByWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDTMFSelect_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webDtmfResetByRead, NULL, NULL, 0);

    DB_CreateEntry("VSOT_OutputTrigByUri_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputUriEnableRead, webOutputUriEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputTrigByUriCode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputUriValueRead, webOutputUriValueWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputTrigByUriReset_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputUriResetRead, webOutputUriResetWrite, NULL, 0);

    DB_CreateEntry("VSOT_OutputTrigBySMS_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputSmsEnableRead, webOutputSmsEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputSMSCode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputSmsCodeRead, webOutputSmsCodeWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputSMSReset_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputSmsResetRead, webOutputSmsResetWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputTrigByCallState_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputCallEnableRead, webOutputCallEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputEnableInterlock_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputInterlockEnableRead, webOutputInterlockEnableWrite, NULL, 0);
    
    DB_CreateEntry("VSOT_OutputTrigHangup_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputHangupEnableRead, webOutputHangupEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputHangupDelay_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputHangupDelayRead, webOutputHangupDelayWrite, NULL, 0);

    DB_CreateEntry("VSOT_DTMFRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webDtmfRingSelectWrite, NULL, 0);
    DB_CreateEntry("outputRingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputRingTabInit, NULL, NULL, 0);
    DB_CreateEntry("outputRingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputRingNumberRead, NULL, NULL, 0);
    DB_CreateEntry("DTMFRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webDtmfRingSelectRead, NULL, NULL, 0);    
    DB_CreateEntry("VSOT_outputRingType_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webOutputRingNameGet, NULL, NULL, 0);
    DB_CreateEntry("OutputRingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputRingIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_URIRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webUriRingSelectWrite, NULL, 0);
    DB_CreateEntry("URIRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webUriRingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_SMSRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webSmsRingSelectWrite, NULL, 0);
    DB_CreateEntry("SMSRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webSmsRingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_DsskeyRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webDsskeyRingSelectWrite, NULL, 0);
    DB_CreateEntry("DsskeyRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webDsskeyRingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_CallingTriggerStateSets_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webOutputConfigCallStateRead, webOutputConfigCallStateWrite, NULL, 0);

    DB_CreateEntry("VSOT_OutputByInput_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputByInputRead, webOutputByInputWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDsskey_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputKeyRead, webOutputByDsskeyWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDsskeySelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputByDsskeyRead, NULL, NULL, 0);
    DB_CreateEntry("OutputDssKey_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputDssKeyIndexRead, NULL, NULL, 0);
    DB_CreateEntry("OutputDssKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputDssKeyInit, NULL, NULL, 0);
    DB_CreateEntry("OutputDssKeyPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputDssKeyPlusRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_OutputDssKey_Condition_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webDssKeyConditionRead, webDssKeyConditionWrite, NULL, 0);
    DB_CreateEntry("OutputWirelessKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputWirelessKeyInit, NULL, NULL, 0);
    DB_CreateEntry("VSOT_TotalWirelessKeyNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputWirelessKeyNumsRead, NULL, NULL, 0);
    DB_CreateEntry("OutputWirelessKey_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputWirelessKeyIndexRead, NULL, NULL, 0);
    DB_CreateEntry("OutputWirelessKeyPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputWirelessKeyPlusRead, NULL, NULL, 0);

    DB_CreateEntry("AURL_IndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webActionUrlIndexInit, NULL, NULL, 0);
    DB_CreateEntry("AURL_InputLen_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webActionUrlInputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("AURL_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webActionUrlIndexRead, NULL, NULL, 0);
    DB_CreateEntry("AURL_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webActionUrlIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("AURL_Input_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlInputRead, webActionUrlInputWrite, NULL, 0);
    DB_CreateEntry("AURL_InputRst_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlInputRstRead, webActionUrlInputRstWrite, NULL, 0);
    DB_CreateEntry("AURL_OutputLen_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webActionUrlOutputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("AURL_Output_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlOutputRead, webActionUrlOutputWrite, NULL, 0);
    DB_CreateEntry("AURL_OutputRst_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlOutputRstRead, webActionUrlOutputRstWrite, NULL, 0);
    DB_CreateEntry("AURL_Tamper_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlTamperRead, webActionUrlTamperWrite, NULL, 0);
    DB_CreateEntry("AURL_Uart_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlUartRead, webActionUrlUartWrite, NULL, 0);
    DB_CreateEntry("AURL_Noise_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlNoiseRead, webActionUrlNoiseWrite, NULL, 0);
    DB_CreateEntry("AURL_VMD_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlVMDRead, webActionUrlVMDWrite, NULL, 0);

    DB_CreateEntry("FDMS_CommunityName_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCommunityNameRead, NULL, NULL, 0);
    DB_CreateEntry("FDMS_FloorNumber_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webFloorNumberRead, NULL, NULL, 0);
    DB_CreateEntry("FDMS_RoomNumber_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webRoomNumberRead, webFdmsInfoWrite, NULL, 0);

    DB_CreateEntry("VSOT_FunMultiKeyConfig_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webMultiKeyConfigRead, webMultiKeyConfigWrite, NULL, 0);

    DB_CreateEntry("CSG_LimitTalk_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCallConfigLimitTalkRead, webCallConfigLimitTalkWrite, NULL, 0);
    DB_CreateEntry("CSG_TalkDuration_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCallConfigTalkDurationRead, webCallConfigTalkDurationWrite, NULL, 0);
    DB_CreateEntry("CSG_EnableTamperAlarmSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigEnableTamperAlarmRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_EnableTamperAlarm_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigEnableTamperAlarmWrite, NULL, 0);
    DB_CreateEntry("CSG_EnableLineinSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigEnableLineinRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_EnableLinein_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigEnableLineinWrite, NULL, 0);
    DB_CreateEntry("CSG_EnableLineoutSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigEnableLineoutRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_EnableLineout_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigEnableLineoutWrite, NULL, 0);
    DB_CreateEntry("CSG_LineoutTriggerStateSets_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCallConfigLineoutTriggerStateRead, webCallConfigLineoutTriggerStateWrite, NULL, 0);

    DB_CreateEntry("CSG_OpenSuccessPrompting_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webOpenDoorSuccessPromptingWrite, NULL, 0);
    DB_CreateEntry("OpenSuccessPromptingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOpenSuccessPromptingInit, NULL, NULL, 0);
    DB_CreateEntry("OpenSuccessPromptingNumber_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOpenSuccessPromptingNumberGet, NULL, NULL, 0);
    DB_CreateEntry("CSG_OpenSuccessPrompting_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webOpenSuccessPromptingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("CGS_OpenSuccessPrompting_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webOpenSuccessPromptingNameGet, NULL, NULL, 0);
    DB_CreateEntry("OpenSuccessPromptingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOpenSuccessPromptingIndexPlusPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CSG_OpenFailedPrompting_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webOpenDoorFailedPromptingWrite, NULL, 0);
    DB_CreateEntry("OpenFailedPromptingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOpenFailedPromptingInit, NULL, NULL, 0);
    DB_CreateEntry("OpenFailedPromptingNumber_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOpenFailedPromptingNumberGet, NULL, NULL, 0);
    DB_CreateEntry("CSG_OpenFailedPrompting_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webOpenFailedPromptingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("CGS_OpenFailedPrompting_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webOpenFailedPromptingNameGet, NULL, NULL, 0);
    DB_CreateEntry("OpenFailedPromptingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOpenFailedPromptingIndexPlusPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CSG_CloseDoorPrompting_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webCloseDoorPromptingWrite, NULL, 0);
    DB_CreateEntry("CloseDoorPromptingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCloseDoorPromptingInit, NULL, NULL, 0);
    DB_CreateEntry("CloseDoorPromptingNumber_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCloseDoorPromptingNumberGet, NULL, NULL, 0);
    DB_CreateEntry("CSG_CloseDoorPrompting_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCloseDoorPromptingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("CGS_CloseDoorPrompting_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCloseDoorPromptingNameGet, NULL, NULL, 0);
    DB_CreateEntry("CloseDoorPromptingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCloseDoorPromptingIndexPlusPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CSG_IssuingSuccessPrompting_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webIssuingSuccessPromptingWrite, NULL, 0);
    DB_CreateEntry("IssuingSuccessPromptingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webIssuingSuccessPromptingInit, NULL, NULL, 0);
    DB_CreateEntry("IssuingSuccessToneNumber_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webIssuingSuccessPromptingNumberGet, NULL, NULL, 0);
    DB_CreateEntry("CSG_IssuingSuccessPrompting_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webIssuingSuccessPromptingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("CGS_IssuingSuccessPrompting_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webIssuingSuccessPromptingNameGet, NULL, NULL, 0);
    DB_CreateEntry("IssuingSuccessPromptingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webIssuingSuccessPromptingIndexPlusPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CSG_IssuingFailedPrompting_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webIssuingFailedPromptingWrite, NULL, 0);
    DB_CreateEntry("IssuingFailedPromptingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webIssuingFailedPromptingInit, NULL, NULL, 0);
    DB_CreateEntry("IssuingFailedToneNumber_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webIssuingFailedPromptingNumberGet, NULL, NULL, 0);
    DB_CreateEntry("CSG_IssuingFailedPrompting_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webIssuingFailedPromptingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("CGS_IssuingFailedPrompting_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webIssuingFailedPromptingNameGet, NULL, NULL, 0);
    DB_CreateEntry("IssuingFailedPromptingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webIssuingFailedPromptingIndexPlusPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CSG_RevokeCardPrompting_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webRevokeCardPromptingWrite, NULL, 0);
    DB_CreateEntry("RevokePromptingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webRevokeCardPromptingInit, NULL, NULL, 0);
    DB_CreateEntry("RevokeToneNumber_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webRevokeCardPromptingNumberGet, NULL, NULL, 0);
    DB_CreateEntry("CSG_RevokeCardPrompting_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webRevokeCardPromptingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("CGS_RevokeCardPrompting_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webRevokeCardPromptingNameGet, NULL, NULL, 0);
    DB_CreateEntry("RevokeCardPromptingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webRevokeCardPromptingIndexPlusPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CSG_RevokeCardFailedPrompting_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webRevokeCardFailedPromptingWrite, NULL, 0);
    DB_CreateEntry("RevokeFailedPromptingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webRevokeCardFailedPromptingInit, NULL, NULL, 0);
    DB_CreateEntry("RevokeToneFailedNumber_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webRevokeCardFailedPromptingNumberGet, NULL, NULL, 0);
    DB_CreateEntry("CSG_RevokeCardFailedPrompting_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webRevokeCardFailedPromptingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("CGS_RevokeCardFailedPrompting_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webRevokeCardFailedPromptingNameGet, NULL, NULL, 0);
    DB_CreateEntry("RevokeCardFailedPromptingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webRevokeCardFailedPromptingIndexPlusPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CSG_DoorSensorPrompting_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webDoorSensorPromptingWrite, NULL, 0);
    DB_CreateEntry("DoorSensorPromptingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webDoorSensorPromptingInit, NULL, NULL, 0);
    DB_CreateEntry("DoorSensorToneNumber_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webDoorSensorPromptingNumberGet, NULL, NULL, 0);
    DB_CreateEntry("CSG_DoorSensorPrompting_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webDoorSensorPromptingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("CGS_DoorSensorPrompting_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webDoorSensorPromptingNameGet, NULL, NULL, 0);
    DB_CreateEntry("DoorSensorPromptingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webDoorSensorPromptingIndexPlusPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CSG_SPKSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigSpeakerSelectModeRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_SPK_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigSpeakerSelectModeWrite, NULL, 0);
    DB_CreateEntry("CSG_EXT_SPK_POWERSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigSpeakerPowerValueRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_EXT_SPK_POWER_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigSpeakerPowerValueWrite, NULL, 0);
    DB_CreateEntry("CSG_3wSpakerTriggerStateSets_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCallConfig3wSpakerTriggerStateRead, webCallConfig3wSpakerTriggerStateWrite, NULL, 0);
    DB_CreateEntry("CSG_Enable3wSpaker_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigEnable3wSpakerWrite, NULL, 0);
    DB_CreateEntry("CSG_Enable3wSpakerSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigEnable3wSpakerRead, NULL, NULL, 0);

    DB_CreateEntry("LED_In_Card_Led_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webLedConfigCardLedRead, webLedEnableCardLedWrite, NULL, 0);
    DB_CreateEntry("LED_In_Save_Power_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInSavePowerRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Using_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInUsingRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Ring_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInRingRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Net_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInNetErrorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Fail_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigSipFailRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Sus_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigSipSuccessRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Def_Cfg_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedDefaultRead, NULL, NULL, 0);
    DB_CreateEntry("LED_Output_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedOutputRead, NULL, NULL, 0);

    DB_CreateEntry("LED_Mute_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedMuteRead, NULL, NULL, 0);
    DB_CreateEntry("LED_Mute_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedMuteWrite, NULL, 0);
    DB_CreateEntry("LED_Mute_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigMuteColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_Mute_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedConfigMuteColorWrite, NULL, 0);

    DB_CreateEntry("LED_DND_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedDndRead, NULL, NULL, 0);
    DB_CreateEntry("LED_DND_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedDndWrite, NULL, 0);
    DB_CreateEntry("LED_DND_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigDndColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_DND_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedConfigDndColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Clean_Mode_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedInCleanModeRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Presence_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedInPresenceRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Trying_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInTryingRead, NULL, NULL, 0);

    DB_CreateEntry("LED_In_Ring_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedInRingColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Network_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInNetworkColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Using_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInUsingColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Fail_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInSipFailColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Sus_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedInSipSusColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Def_Cfg_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedDefaultColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_Output_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigOutputColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Clean_Mode_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedInCleanModeColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Presence_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedInPresenceColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Trying_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedInTryingColorRead, NULL, NULL, 0);

    DB_CreateEntry("LED_In_Ring_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInRingColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Network_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedConfigInNetworkColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Using_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedConfigInUsingColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Fail_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedConfigInSipFailColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Sus_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInSipSusColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Def_Cfg_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedDefaultColorWrite, NULL, 0);
    DB_CreateEntry("LED_Output_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedConfigOutputColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_CLean_Mode_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInCleanModeColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Presence_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInPresenceColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Trying_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInTryingColorWrite, NULL, 0);

    DB_CreateEntry("LED_SAVEPOWR_TIME_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webLedSavePowerTimeRead, webLedSavePowerTimeWrite, NULL, 0);
    DB_CreateEntry("LED_BACKLIGHT_SENSE_DIS", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webBacklightSenseDisRead, webBacklightSenseDisWrite, NULL, 0);

    DB_CreateEntry("EGS_LEDNum_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLedNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LED_Index_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLedIndexRead, egsLedIndexWrite, NULL, 0);
    
    DB_CreateEntry("SYS_SD_CARD_INFO_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webSDCardInfoRead, NULL, NULL, 0);
    
    DB_CreateEntry("LED_In_Save_Power_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInSavePowerWrite, NULL, 0);
    DB_CreateEntry("LED_In_Ring_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInRingModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Using_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInUsingModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Network_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInNetErrorModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Fail_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInSipFailModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Sus_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInSipSuccessModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Def_Cfg_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedDefaultModeWrite, NULL, 0);
    DB_CreateEntry("LED_Output_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedOutputWrite, NULL, 0);
    DB_CreateEntry("LED_In_CLean_Mode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInCleanModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Presence_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInPresenceWrite, NULL, 0);
    DB_CreateEntry("LED_In_Trying_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInTryingModeWrite, NULL, 0);


    DB_CreateEntry("DSP_DisableAEC_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, ReadAECState, WriteAECState, NULL, 0);

    DB_CreateEntry("CSE_SkipBootTone_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webSkipBootToneRead, webSkipBootToneWrite, NULL, 0);
	DB_CreateEntry("CSE_HttpApiUserName_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webHttpApiUserNameRead, webHttpApiUserNameWrite, NULL, 0);
	DB_CreateEntry("CSE_HttpApiPassWord_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webHttpApiPassWordRead, webHttpApiPassWordWrite, NULL, 0);
	
	DB_CreateEntry("VSOT_SecurityPassWord_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webSecurityPassWordRead, webSecurityPassWordWrite, NULL, 0);

    /*log*/
    DB_CreateEntry("EGS_LogInit_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLogInit, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogCount_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLogTotalNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogPageNum_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLogPageNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogPageIndex", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLogPageIndexRead, egsLogPageIndexWrite, NULL, 0);
    DB_CreateEntry("EGS_LogTabLen_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogTabLen, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogRelay_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogRelayRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogResult_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogResultRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogTimeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogNameRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogExtra_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogExtraRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogTypeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogReason_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogReasonRead, NULL, NULL, 0);
    
    /*onvif*/
    DB_CreateEntry("CAMERA_EnableOnvif_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraEnableOnvifRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOnvifAuth_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraEnableOnvifAuthRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OnvifEnable_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableOnvifWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OnvifEnableAuth_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableOnvifAuthWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OnvifUsrname_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCameraOnvifUsrnameRead, webCameraOnvifUsrnameWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OnvifPasswd_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCameraOnvifPasswdRead, webCameraOnvifPasswdWrite, NULL, 0);

    /*rtsp*/
    DB_CreateEntry("CAMERA_EnableRtspAuth_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraEnableRtspAuthRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_RtspEnableAuth_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableRtspAuthWrite, NULL, 0);
    DB_CreateEntry("VSOT_RTSP_H264_MAIN_URL_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webRtspMainStreamUrlRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_RTSP_H264_SUB_URL_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webRtspSubStreamUrlRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_RTSP_H265_MAIN_URL_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webRtspH265MainStreamUrlRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_RTSP_H265_SUB_URL_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webRtspH265SubStreamUrlRead, NULL, NULL, 0);  
    DB_CreateEntry("CAMERA_RtspEnable_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraRtspEnableWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EnableRtsp_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraRtspEnableRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_RtspUsrname_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webRtspUsrnameRead, webRtspUsrnameWrite, NULL, 0);
    DB_CreateEntry("CAMERA_RtspPasswd_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webRtspPasswdRead, webRtspPasswdWrite, NULL, 0);
    DB_CreateEntry("CAMERA_RtspAudioEnable_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webRtspAudioEnableWrite, NULL, 0);
    DB_CreateEntry("CAMERA_RtspAudioEnable_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webRtspAudioEnableRead, NULL, NULL, 0);

    /*noise*/
    DB_CreateEntry("VSOT_NoiseAlarm_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webNoiseEnableRead, webNoiseEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_NoiseDetectionDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webNoiseDetectionDurRead, webNoiseDetectionDurWrite, NULL, 0);
    DB_CreateEntry("VSOT_NoiseDecibel_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webNoiseDecibelRead, webNoiseDecibelWrite, NULL, 0);
    DB_CreateEntry("VSOT_NoiseRingInterval_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webNoiseRingIntervalRead, webNoiseRingIntervalWrite, NULL, 0);
    DB_CreateEntry("VSOT_NoiseSMS_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webNoiseSendSmsRead, webNoiseSendSmsWrite, NULL, 0);

    DB_CreateEntry("VSOT_NoiseDssKey_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webNoiseDsskeyWrite, NULL, 0);
    DB_CreateEntry("NoiseDsskeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webNoiseDsskeyTabInit, NULL, NULL, 0);
    DB_CreateEntry("NoiseDsskeyNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webNoiseDssKeyNumberRead, NULL, NULL, 0);
    DB_CreateEntry("NoiseDsskey_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webNoiseDsskeySelectRead, NULL, NULL, 0);    
    DB_CreateEntry("VSOT_NoiseDssKey_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webNoiseDsskeyNameGet, NULL, NULL, 0);
    DB_CreateEntry("NoiseDsskeyIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webNoiseDsskeyTabIndexPlusRead, NULL, NULL, 0);

    DB_CreateEntry("VSOT_NoiseRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webNoiseRingWrite, NULL, 0);
    DB_CreateEntry("NoiseRingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webNoiseRingTabInit, NULL, NULL, 0);
    DB_CreateEntry("NoiseRingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webNoiseRingNumberRead, NULL, NULL, 0);
    DB_CreateEntry("NoiseRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webNoiseRingSelectRead, NULL, NULL, 0);    
    DB_CreateEntry("VSOT_NoiseRing_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webNoiseRingNameGet, NULL, NULL, 0);
    DB_CreateEntry("NoiseRingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webNoiseRingTabIndexPlusRead, NULL, NULL, 0);

    /*security duress alarm*/
    DB_CreateEntry("DuressAlarmPwd_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webDuressAlarmPwdRead, webDuressAlarmPwdWrite, NULL, 0);
    DB_CreateEntry("DuressAlarmSms_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webDuressAlarmSendSmsRead, webDuressAlarmSendSmsWrite, NULL, 0);

    DB_CreateEntry("VSOT_DuressAlarmDssKey_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webDuressAlarmDsskeyWrite, NULL, 0);
    DB_CreateEntry("DuressAlarmDsskeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webDuressAlarmDsskeyTabInit, NULL, NULL, 0);
    DB_CreateEntry("DuressAlarmDsskeyNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webDuressAlarmDssKeyNumberRead, NULL, NULL, 0);
    DB_CreateEntry("DuressAlarmDsskey_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webDuressAlarmDsskeySelectRead, NULL, NULL, 0);    
    DB_CreateEntry("VSOT_DuressAlarmDssKey_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webDuressAlarmDsskeyNameGet, NULL, NULL, 0);
    DB_CreateEntry("DuressAlarmDsskeyIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webDuressAlarmDsskeyTabIndexPlusRead, NULL, NULL, 0);


    /*input logs*/
    DB_CreateEntry("INPUT_LogInit_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webInputLogInit, NULL, NULL, 0);
    DB_CreateEntry("INPUT_LogCount_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webInputLogTotalNumRead, NULL, NULL, 0);
    DB_CreateEntry("INPUT_LogPageNum_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webInputLogPageNumRead, NULL, NULL, 0);
    DB_CreateEntry("INPUT_LogPageIndex", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webInputLogPageIndexRead, webInputLogPageIndexWrite, NULL, 0);
    DB_CreateEntry("INPUT_LogTabLen_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webInputLogTabLen, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogEnd_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogEndRead, NULL, NULL, 0);
    
    DB_CreateEntry("INPUT_LogIndex_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webInputLogIndexRead, NULL, NULL, 0);
    DB_CreateEntry("INPUT_LogTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webInputLogTimeRead, NULL, NULL, 0);
    DB_CreateEntry("INPUT_LogName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webInputLogNameRead, NULL, NULL, 0);
    DB_CreateEntry("INPUT_LogStatus_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webInputLogStatusRead, NULL, NULL, 0);
    DB_CreateEntry("INPUT_LogType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webInputLogTypeRead, NULL, NULL, 0);

    DB_CreateEntry("InputAlarmLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputAlarmNumsRead, NULL, NULL, 0);
    DB_CreateEntry("InputIOLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputIONumsRead, NULL, NULL, 0);
    DB_CreateEntry("InputAlarmIndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputAlarmIndexInit, NULL, NULL, 0);
    DB_CreateEntry("InputAlarmNum_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputAlarmNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_TotalDssKeyNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyNumRead, NULL, NULL, 0);

    DB_CreateEntry("SBC_ProvisonUrl_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, ReadSBCProvisionUrl, WriteSBCProvisionUrl, NULL, 0);

    /*input module*/
    DB_CreateEntry("VSOT_pageModeBtn_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputModulePageModeRead, webInputModulePageModeWrite, NULL, 0);
    DB_CreateEntry("VSOT_INPUT_MODULE_NUMS_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputModuleNumsRead, NULL, NULL, 0);
    DB_CreateEntry("InputModuleLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputModuleNumsRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputModuleEnable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputModuleEnableRead, webInputModuleEnableWrite, NULL, 0);
    DB_CreateEntry("InputModuleIndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputModuleIndexInit, NULL, NULL, 0);
    DB_CreateEntry("InputModuleNum_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputModuleNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("InputModuleNum_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputModuleIndexPlusRead, NULL, NULL, 0);

    DB_CreateEntry("VSOT_InputAlarmModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputAlarmModeRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputAlarmMode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webInputAlarmModeWrite, NULL, 0);
    DB_CreateEntry("VSOT_InputAlarmDelaySelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputModuleAlarmDelayRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputAlarmDelay_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webInputModuleAlarmDelayWrite, NULL, 0);
    DB_CreateEntry("VSOT_INPUT_ALARM_NAME_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputModuleNameRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputZoneSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputModuleRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputArmedDelaySelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputModuleArmedDelayRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputArmedDelay_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webInputModuleArmedDelayWrite, NULL, 0);

    /*input zone*/
    DB_CreateEntry("VSOT_InputZoneTypeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputZoneTypeRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputZoneType_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webInputZoneTypeWrite, NULL, 0);
    DB_CreateEntry("VSOT_InputZoneAlarm_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputZoneAlarmRead, webInputZoneAlarmWrite, NULL, 0);
    DB_CreateEntry("VSOT_InputZoneAlarmSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputZoneAlarmRead, NULL, NULL, 0);

    /* UI CONFIG MODULE */
    DB_CreateEntry("UI_StandbyMode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webUiDefaultStandbyModeRead, webUiDefaultStandbyModeWrite, NULL, 0);
    DB_CreateEntry("UI_DefaultTheme_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webUiDefaultThemeRead, NULL, NULL, 0);

    /*serial module*/
    DB_CreateEntry("VSOT_SerialType_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webEnableTypeRead, webEnableTypeWrite, NULL, 0);
    DB_CreateEntry("VSOT_SerialBaudRate_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webBaudRateRead, webBaudRateWrite, NULL, 0);
    DB_CreateEntry("VSOT_SerialInterval_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webIntervalRead, webIntervalWrite, NULL, 0);
    DB_CreateEntry("VSOT_SerialUrlInfo_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webSerialUrlInfoWrite, NULL, 0);
    DB_CreateEntry("VSOT_SerialAgreement_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webSerialAgreementRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_SerialIP_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webSerialIpRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_SerialPort_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webSerialPortRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_SerialHttpInfo_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webSerialHttpInfoRead, NULL, NULL, 0);

    /*FCMS*/
    DB_CreateEntry("Door_Source_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webDoorSourceConfigRead, NULL, NULL, 0);

    vSotDebug(imWebLogName, "web module init finished!");
    return OK;
}


