/**
 * @file webCameraConfig.c
 * @brief vSot webCameraConfig 相关配置的接口
 * @author Tom 2019-07-22
 */

#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "cameraApi.h"
#include "rc_options.h"
#include "rc_environ.h"
#include "rc_database.h"
#include "rcw_post.h"
#include "webUnit.h"
#include "configItemDefine.h"
#include "uMap.h"
#include "rtspMainApi.h"
#include "configApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WEB_VSOT_CAMERA_LEN   15

STATIC char *imWebCameraConfigName = "vsot.web.cameraConfig";

STATIC int32_t gWebCameraNumsIndex = 0;
STATIC int32_t gWebCameraSnapshotNumsIndex = 0;
STATIC int32_t gWebCameraVideoStreamNumsIndex = 0;
STATIC int32_t gWebCameraResolutionIndex = 0;
STATIC int32_t gWebCameraCurrentInputIndex = 0;
STATIC int32_t gWebCameraCurrentRelayIndex = 0;

STATIC uMapString_t gCameraStatusMap[] = {
      { IPC_STATUS_NONE,            "N/A" },    /*根据配置去取值*/
      { IPC_STATUS_INITIALIZING,    "Initializing" },
      { IPC_STATUS_REBOOTING,       "Rebooting" },
      { IPC_STATUS_CONNECT_FAIL,    "Fail" }, 
      { IPC_STATUS_CONNECT_SUCCESS, "Success" }, 
      { ERROR,                      "Error"  }, 
};

void webCameraNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CAMERA_NUMS);
    if (num < 0)
    {
        vSotError(imWebCameraConfigName, "get camera number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }
    vSotDebug(imWebCameraConfigName, "num=[%d]\n", num);
}

void webCameraNumIndexInit()
{
    gWebCameraNumsIndex = 0;
    return;
}

void webCameraSnapshotNumIndexInit()
{
    gWebCameraSnapshotNumsIndex = 0;
    return;
}

void webCameraInputIndexInit()
{
    gWebCameraCurrentInputIndex = 0;
}

void webCameraInputNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;

    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_NUMS);
    if (num < 0)
    {
        vSotError(imWebCameraConfigName, "get input number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }

    vSotDebug(imWebCameraConfigName, "num=[%d]\n", num);

}

void webCameraInputNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (gWebCameraCurrentInputIndex+1));
}

void webCameraInputIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebCameraCurrentInputIndex++;
}

void webCameraRelayIndexInit()
{
    gWebCameraCurrentRelayIndex = 0;
}

void webCameraRelayNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;

    num = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    if (num < 0)
    {
        vSotError(imWebCameraConfigName, "get relay number falied!\n");
        sprintf((char *)pOutputBuf, "%d", 0);
        return;
    }
    else
    {
        sprintf((char *)pOutputBuf, "%d", num);
    }

    vSotDebug(imWebCameraConfigName, "num=[%d]\n", num);

}

void webCameraRelayNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (gWebCameraCurrentRelayIndex+1));
}

void webCameraRelayIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebCameraCurrentRelayIndex++;
}

void webCameraNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL != pOutputBuf)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (gWebCameraNumsIndex+1));
    }
}

void webCameraSnapshotNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL != pOutputBuf)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (gWebCameraSnapshotNumsIndex+1));
    }
}

void webCameraIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebCameraNumsIndex++;
}

void webCameraSnapshotIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebCameraSnapshotNumsIndex++;
}

void webCameraVideoStreamNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", configGroupTotalNumberGet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST));
}


void webCameraVideoStreamNumIndexInit()
{
    gWebCameraVideoStreamNumsIndex = 0;
    return;
}

void webCameraVideoStreamNumIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL != pOutputBuf)
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (gWebCameraVideoStreamNumsIndex+1));
    }
}

void webCameraVideoStreamNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL != pOutputBuf)
    {
        switch (gWebCameraVideoStreamNumsIndex)
        {
            case 0:
            {
                snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (0));
                break;
            }
            case 1:
            {
                snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (1));
                break;
            }
            case 2:
            {
                snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (0));
                break;
            }
            case 3:
            {
                snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (1));
                break;
            }
            default:
                snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (0));
                break;
        }
    }
}

void webCameraVideoStreamCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL != pOutputBuf)
    {
        switch (gWebCameraVideoStreamNumsIndex)
        {
            case 0:
            case 1:
            {
                snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (4));
                break;
            }
            case 2:
            case 3:
            {
                snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (5));
                break;
            }
            default:
                break;
        }
    }
}


void webCameraVideoStreamIndexPlusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebCameraVideoStreamNumsIndex++;
}

void webVideoEncInitIFrameIntervalRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = gWebCameraVideoStreamNumsIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_INTERVAL);
    num = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webCameraEncInitIFrameIntervalWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_INTERVAL);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, (char *)pInputBuf))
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

void webCameraTextInfoRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = gWebCameraNumsIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TEXT_INFO);
    configItemValueGet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pOutputBuf);
}

RLSTATUS webCameraTextInfoWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TEXT_INFO);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf))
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

void webCameraWDRRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = gWebCameraNumsIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_WIDE_RANGE);
    num = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webCameraWDRWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_WIDE_RANGE);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf))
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

void webCameraSharpnessRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = gWebCameraNumsIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_SHARPNESS);
    num = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webCameraSharpnessWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_SHARPNESS);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf))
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

void webCameraSaturationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = gWebCameraNumsIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_SATURATION);
    num = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webCameraSaturationWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_SATURATION);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf))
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

void webCameraOsdAlphaValueRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = gWebCameraNumsIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_ALPHA);
    num = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webCameraOsdAlphaValueWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_ALPHA);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf))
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

void webCameraContrstRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = gWebCameraNumsIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_CONTRAST);
    num = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webCameraContrstWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_CONTRAST);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf))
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

void webCameraBrightnessRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = gWebCameraNumsIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_BRIGHTNESS);
    num = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webCameraBrightnessWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_BRIGHTNESS);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf))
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

void webCameraExposureGainRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = gWebCameraNumsIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_EXPOSURE_GAIN);
    num = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webCameraExposureGainWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_EXPOSURE_GAIN);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf))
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

void webCameraExposureTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t index=0;
    int32_t num = 0;
    
    memset(itemName, 0 ,sizeof(itemName));  
    index = gWebCameraNumsIndex+1;
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_EXPOSURE_TIME);
    num = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName);
    sprintf((char *)pOutputBuf, "%d", num);   
}

RLSTATUS webCameraExposureTimeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_EXPOSURE_TIME);
    
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf))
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

void webCameraConfigWideDynamiModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_WIDE_DYNAMIC);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigExposureModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_AUTO_EXPOSURE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigEnableRotateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_ROTATE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigEnableMirrorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_ENABLE_MIRROR);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigIRCutModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_IRCUT_MODE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigFillLightRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_FILL_LIGHT);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigIRSwapModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_IR_SWAP);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigDaynightModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_DAYNIGHT_MODE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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



void webVideoConfigMainVideoCodeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraVideoStreamNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_CODEC_TYPE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, itemValue, sizeof(itemValue));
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

void webVideoConfigMainEncodeProfileRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraVideoStreamNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_PROFILE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, itemValue, sizeof(itemValue));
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

void webVideoConfigMainEncFRateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraVideoStreamNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_FRAME_RATE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, itemValue, sizeof(itemValue));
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

void webVideoConfigMainEncBitRateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraVideoStreamNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_BIT_RATE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, itemValue, sizeof(itemValue));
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

void webVideoConfigMainEncResolutionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];
    mmVideoResolution_e resolutionValue = MM_VIDEO_RESOLUTION_INVALID;
    
    memset(itemName, 0 ,sizeof(itemName));
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    index = gWebCameraVideoStreamNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_RESOLUTION);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, itemValue, sizeof(itemValue));
    num = atoi(itemValue);

    *((sbyte *)pOutputBuf) = '\0';
    resolutionValue = cameraVideoResolutionValueGetByIndex(0, gWebCameraVideoStreamNumsIndex, gWebCameraResolutionIndex);

    if (num == resolutionValue)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
    }
}

void webVideoResolutionInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebCameraResolutionIndex = 0;
}

void webVideoResolutionNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    cameraStreamConfigOptions_t param;

    memset(&param, 0, sizeof(cameraStreamConfigOptions_t));
    cameraVideoStreamConfigOptionGet(0, gWebCameraVideoStreamNumsIndex, &param);
    
    num = param.u.h264Opt.sizeResolution;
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

void webVideoResolutionIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    mmVideoResolution_e resolutionValue = MM_VIDEO_RESOLUTION_INVALID;
    
    resolutionValue = cameraVideoResolutionValueGetByIndex(0, gWebCameraVideoStreamNumsIndex, gWebCameraResolutionIndex);
    sprintf((char *)pOutputBuf, "%d", resolutionValue); 
}

void webVideoResolutionIndexPlusRead()
{
    gWebCameraResolutionIndex++;
}

void webVideoResolutionNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    mmVideoResolution_e resolution = MM_VIDEO_RESOLUTION_INVALID;
    char tmp[8] = {'\0'};
    
    resolution = cameraVideoResolutionValueGetByIndex(0, gWebCameraVideoStreamNumsIndex, gWebCameraResolutionIndex);

    switch (resolution)
    {
        case MM_VIDEO_RESOLUTION_SQCIF:
        {
            uStrSafeCopy(tmp, sizeof(tmp), "SQCIF");
            break;
        }
        case MM_VIDEO_RESOLUTION_QCIF:
        {
            uStrSafeCopy(tmp, sizeof(tmp), "QCIF");
            break;
        }
        case MM_VIDEO_RESOLUTION_QVGA:
        {
            uStrSafeCopy(tmp, sizeof(tmp), "QVGA");
            break;
        }
        case MM_VIDEO_RESOLUTION_CIF:
        {
            uStrSafeCopy(tmp, sizeof(tmp), "CIF");
            break;
        }
        case MM_VIDEO_RESOLUTION_VGA:
        {
            uStrSafeCopy(tmp, sizeof(tmp), "VGA");
            break;
        }
        case MM_VIDEO_RESOLUTION_4CIF:
        {
            uStrSafeCopy(tmp, sizeof(tmp), "4CIF");
            break;
        }
        case MM_VIDEO_RESOLUTION_720P:
        {
            uStrSafeCopy(tmp, sizeof(tmp), "720P");
            break;
        }
        case MM_VIDEO_RESOLUTION_1080P:
        {
            uStrSafeCopy(tmp, sizeof(tmp), "1080P");
            break;
        }
        default:
            uStrSafeCopy(tmp, sizeof(tmp), "invalid");
            break;
    }
    
    uStrSafeCopy((char *)pOutputBuf,kMagicMarkupBufferSize, tmp);

    return;
}

void webVideoConfigMainEncBitrateControlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraVideoStreamNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_BITRATE_CONTROL);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigOsdColorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_COLOR);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigEnableOsdTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TIME);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigEnableOsdTextRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TEXT);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigOsdTimePositionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TIME_POSITION);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigOsdTextPositionRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TEXT_POSITION);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigOsdWeekDisplayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_WEEK_DISPALY);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigOsdTimeNormRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TIME_NORM);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigOsdTextFontRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TEXT_FONT);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigOsdTimeFormatRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TIME_FORMAT);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigContrastModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_CONTRAST_MODE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigSaturationModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_SATURATION_MODE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigSharpnessModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_SHARPNESS_MODE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

void webCameraConfigWhiteBalanceModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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

    index = gWebCameraNumsIndex+1;

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_WHITE_BALANCE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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

RLSTATUS webCameraWhiteBalanceModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_WHITE_BALANCE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraContrastModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_CONTRAST_MODE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraSaturationModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_SATURATION_MODE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraSharpnessModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_SHARPNESS_MODE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraEnableMirrorWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_ENABLE_MIRROR);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraEnableRotateWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_ROTATE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraWideDynamicModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_WIDE_DYNAMIC);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraIRCutModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_IRCUT_MODE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraFillLightWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_FILL_LIGHT);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    
    return OK;
}

RLSTATUS webCameraIRswapModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_IR_SWAP);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraDaynightModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_DAYNIGHT_MODE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}



RLSTATUS webVideoMainVideoCodeModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_CODEC_TYPE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webVideoMainEncodeProfileModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_PROFILE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webVideoMainEncFrameRateModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_FRAME_RATE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webVideoMainEncBitRateModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_BIT_RATE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webVideoMainEncResolutionModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int32_t index = 1;
    sbyte pTempString[VSOT_VALUE_MAX_LEN];
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    status_t ret = ERROR;

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, VSOT_VALUE_MAX_LEN))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_RESOLUTION);

    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, (char *)pInputBuf);
    ret = configApply();
    if (ERROR == ret)
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -60106, NULL);
        return ERROR;
    }

    return OK;
}

RLSTATUS webVideoMainEncBitrateControlModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_BITRATE_CONTROL);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraOsdColorModeModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_COLOR);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraEnableOsdTimeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TIME);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraEnableOsdTextWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TEXT);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraOsdTimePositionModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TIME_POSITION);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraOsdTextPositionModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TEXT_POSITION);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraOsdTimeWeekDisplayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_WEEK_DISPALY);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraOsdTimeNormWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TIME_NORM);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraOsdTextFontWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TEXT_FONT);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraOsdTimeFormatModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_OSD_TIME_FORMAT);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraExposureModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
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
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_AUTO_EXPOSURE);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf);
    return OK;
}

void webCameraCallStreamRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];
    
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_CALL_STREAM, itemValue, sizeof(itemValue));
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

void webCameraEnableMjepgRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    sbyte4 receivedOption = 0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];
    
    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_ENABLE_HTTP_PREVIEW_FETAURE, itemValue, sizeof(itemValue));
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

RLSTATUS webCameraEnableMjepgWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_ENABLE_HTTP_PREVIEW_FETAURE, (char *)pInputBuf);
    return OK;
}

void webCameraHttpPreviewUserNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_HTTP_PREVIEW_NAME, (char *)pOutputBuf);
}

RLSTATUS webCameraHttpPreviewUserNameWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_HTTP_PREVIEW_NAME, (char *)pInputBuf))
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

void webCameraHttpPreviewUserPasswordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_HTTP_PREVIEW_PASSWORD, (char *)pOutputBuf);
}

RLSTATUS webCameraHttpPreviewUserPasswordWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_HTTP_PREVIEW_PASSWORD, (char *)pInputBuf))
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

RLSTATUS webCameraCallStreamWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_CALL_STREAM, (char *)pInputBuf);
    return OK;
}

void webCameraSnapshotByRelayRead(environment * pEnv, void * pOutputBuf, void * pObject, sbyte * pArgs)
{
    configItemValueGet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_RELAY_ENABLE, (char *)pOutputBuf);
}

RLSTATUS webCameraSnapshotByRelayWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_RELAY_ENABLE, pInputBuf);

    return OK;
}

void webCameraSnapshotByInputRead(environment * pEnv, void * pOutputBuf, void * pObject, sbyte * pArgs)
{
    configItemValueGet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_INPUT_ENABLE, (char *)pOutputBuf);
}

RLSTATUS webCameraSnapshotByInputWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_INPUT_ENABLE, pInputBuf);

    return OK;
}

void webCameraSnapshotCallStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_CALL_STATE, (char *)pOutputBuf);
}

RLSTATUS webCameraSnapshotCallStateWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_CALL_STATE, pInputBuf);

    return OK;
}

void webCameraSnapshotServerUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_SERVER_URL, (char *)pOutputBuf);
}

RLSTATUS webCameraSnapshotServerUrlWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_SERVER_URL, (char *)pInputBuf))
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

void webCameraSnapshotUserNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_USER_NAME, (char *)pOutputBuf);
}

RLSTATUS webCameraSnapshotUserNameWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_USER_NAME, (char *)pInputBuf))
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

void webCameraSnapshotPasswordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_PASSWORD, (char *)pOutputBuf);
}

RLSTATUS webCameraSnapshotPasswordWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (ERROR == configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_PASSWORD, (char *)pInputBuf))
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

void webCameraSnapshotByVMDRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_SNAP_VMD);
    
    if (1 == num)
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        *((char *)pOutputBuf) = '\0';
    }
}

RLSTATUS webCameraSnapshotByVMDWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    char pValue[20];

    memset(pValue, 0, sizeof(pValue));

    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        snprintf(pValue, sizeof(pValue), "%s", "1");
    }
    else
    {
        snprintf(pValue, sizeof(pValue), "%s", "0");
    }
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_SNAP_VMD, (char *)pValue);
    return OK;
}

void webCameraSnapshotSaveRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_SNAP_SAVE))
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

void webCameraSnapshotServerTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t serverType = 0;
    serverType = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_SERVER_TYPE);

    sprintf((char *)pOutputBuf, "%d", serverType);
    return;    
}

RLSTATUS webCameraSnapshotSaveWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_SNAP_SAVE, (char *)pInputBuf);
    return OK;
}

void webCameraTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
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
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
	
	snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_TYPE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, itemValue, sizeof(itemValue));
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


RLSTATUS webCameraTypeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
	int32_t index = 1;
    char itemValue[VSOT_VALUE_MAX_LEN];
	char itemName[VSOT_ITEM_NAME_MAX_LEN];

	snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_TYPE);
    if (ERROR ==  configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, (char *)pInputBuf))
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

RLSTATUS webNativeCameraModeWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{ 
    if (ERROR ==  configItemValueSet(MM_CONF_TABLE_HEAD, MM_PHONE_CONF_TABLE_HEAD, CONFIG_MM_NATIVE_CAMERA_TYPE, (char *)pInputBuf))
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

void webNativeCameraModeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    int32_t index = 1;
    sbyte4 receivedOption = 0;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char pTempString[VSOT_VALUE_MAX_LEN];

    memset(itemValue, 0 ,sizeof(itemValue));
    memset(pTempString, 0, sizeof(pTempString));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(MM_CONF_TABLE_HEAD,  MM_PHONE_CONF_TABLE_HEAD, CONFIG_MM_NATIVE_CAMERA_TYPE, itemValue, sizeof(itemValue));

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

void webCameraStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    int32_t num = 0;
    int32_t status = 0;
	
    memset(itemName, 0 ,sizeof(itemName));  

    #ifdef __IPC_SUPPORT__
    status = ipcStatusGet();
    #endif

	memcpy((char *)pOutputBuf, uMapStringById(gCameraStatusMap, status), WEB_VSOT_CAMERA_LEN);
}

void ReadCameraType(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
	int32_t index = 1;
    char itemValue[VSOT_VALUE_MAX_LEN];
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }

    memset(itemValue, 0 ,sizeof(itemValue));

	snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_CAMERA_PREFIX, index, CONFIG_VSOT_CAMERA_TYPE);
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST, itemName, pOutputBuf, sizeof(itemValue));
}

void ReadCameraMode(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemValue[VSOT_VALUE_MAX_LEN];
    
    memset(itemValue, 0 ,sizeof(itemValue));

    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_MODE, pOutputBuf, sizeof(itemValue));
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
        vSotInfo(imWebCameraConfigName, "param error!");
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
        vSotInfo(imWebCameraConfigName, "param error!");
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
        vSotInfo(imWebCameraConfigName, "param error!");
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
        vSotInfo(imWebCameraConfigName, "param error!");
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
        vSotInfo(imWebCameraConfigName, "param error!");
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
        vSotInfo(imWebCameraConfigName, "param error!");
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
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
#ifdef __RTSP_SUPPORT__
    rtspServerUrlGet(pOutputBuf, kMagicMarkupBufferSize, 4);
#endif
}

status_t cameraWebInit()
{
    DB_CreateEntry("Camera_InputIndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraInputIndexInit, NULL, NULL, 0);
    DB_CreateEntry("CameraInputLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraInputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("CameraInputNum_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraInputNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CameraInputNum_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraInputIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("Camera_RelayIndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraRelayIndexInit, NULL, NULL, 0);
    DB_CreateEntry("CameraRelayLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraRelayNumsRead, NULL, NULL, 0);
    DB_CreateEntry("CameraRelayNum_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraRelayNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CameraRelayNum_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraRelayIndexPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_NumIndex_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Snapshot_NumIndex_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraSnapshotNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_IndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraNumIndexInit, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Snapshot_IndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraSnapshotNumIndexInit, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Len", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraNumsRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Num_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraNumsRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Num_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Snapshot_Num_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraSnapshotIndexPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_Video_Stream_NumIndex_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Video_Stream_Num_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamNumRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Video_Stream_IndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamNumIndexInit, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Stream_Len", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamNumsRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Stream_Num_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Video_Stream_Code_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamCodeRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_WhiteBalanceSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigWhiteBalanceModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_ExposureSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigExposureModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_WideDynamiSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigWideDynamiModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableRotateSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigEnableRotateRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableMirrorSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigEnableMirrorRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_ContrastModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigContrastModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_SaturationModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigSaturationModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_SharpnessModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigSharpnessModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdColorSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdColorRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOsdTimeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigEnableOsdTimeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOsdTextSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigEnableOsdTextRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTimePositionSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdTimePositionRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTextPositionSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdTextPositionRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOsdWeekDisplaySelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdWeekDisplayRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTimeNormSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdTimeNormRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTextFontSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdTextFontRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTimeFormatSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdTimeFormatRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_IRCutModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigIRCutModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_IRSwapSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigIRSwapModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_DaynightModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigDaynightModeRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_CallStreamSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraCallStreamRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_FillLightSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigFillLightRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableMjepg_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraEnableMjepgRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_MainVideoCodeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainVideoCodeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncodeProfileSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainEncodeProfileRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncFRateSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainEncFRateRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncBitRateSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainEncBitRateRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncResolutionSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainEncResolutionRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncBitrateControlSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainEncBitrateControlRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_ContrastMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraContrastModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_SaturationMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraSaturationModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_SharpnessMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraSharpnessModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_WhiteBalanceMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraWhiteBalanceModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_ExposureModeMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraExposureModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_WideDynamic_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraWideDynamicModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EnableRotate_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableRotateWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EnableMirror_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableMirrorWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OsdColorMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdColorModeModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOsdTime_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableOsdTimeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOsdText_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableOsdTextWrite, NULL, 0);
    DB_CreateEntry("CAMERA_TimePositionMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTimePositionModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_TextPositionMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTextPositionModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_TimeWeekDisplay_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTimeWeekDisplayWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTimeNorm_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTimeNormWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTextFont_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTextFontWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTimeFormatMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTimeFormatModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_IRCut_Mode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraIRCutModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_IR_Swap_Mode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraIRswapModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_DaynightMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraDaynightModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_CallStream_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraCallStreamWrite, NULL, 0);
    DB_CreateEntry("CAMERA_FillLight_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraFillLightWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MjepgEnable_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableMjepgWrite, NULL, 0);
    DB_CreateEntry("VSOT_HttpUserName_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraHttpPreviewUserNameRead, webCameraHttpPreviewUserNameWrite, NULL, 0);
    DB_CreateEntry("VSOT_HttpPassword_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraHttpPreviewUserPasswordRead, webCameraHttpPreviewUserPasswordWrite, NULL, 0);

    DB_CreateEntry("CAMERA_MainVideoCodeMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainVideoCodeModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncodeProfileMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainEncodeProfileModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncFRateMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainEncFrameRateModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncBitRateMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainEncBitRateModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncResolutionMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainEncResolutionModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncBitrateControlMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainEncBitrateControlModeWrite, NULL, 0);


    DB_CreateEntry("CAMERA_ExposureTime_I10V_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraExposureTimeRead, webCameraExposureTimeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_ExposureGain_I10V_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraExposureGainRead, webCameraExposureGainWrite, NULL, 0);
    DB_CreateEntry("CAMERA_ExposureTime_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraExposureTimeRead, webCameraExposureTimeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_ExposureGain_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraExposureGainRead, webCameraExposureGainWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Brightness_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraBrightnessRead, webCameraBrightnessWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Contrst_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraContrstRead, webCameraContrstWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Saturation_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSaturationRead, webCameraSaturationWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Sharpness_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSharpnessRead, webCameraSharpnessWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Sharpness_I10V_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSharpnessRead, webCameraSharpnessWrite, NULL, 0);
    DB_CreateEntry("CAMERA_WDR_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraWDRRead, webCameraWDRWrite, NULL, 0);
    DB_CreateEntry("CAMERA_TextInfo_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraTextInfoRead, webCameraTextInfoWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EncInitIFrameInterval_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webVideoEncInitIFrameIntervalRead, webCameraEncInitIFrameIntervalWrite, NULL, 0);  
    DB_CreateEntry("CAMERA_OsdAlphaValue_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraOsdAlphaValueRead, webCameraOsdAlphaValueWrite, NULL, 0);

    /* rtsp*/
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

    DB_CreateEntry("CameraResolutionInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webVideoResolutionInit, NULL, NULL, 0);
    DB_CreateEntry("CameraResolutionNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webVideoResolutionNumRead, NULL, NULL, 0);
    DB_CreateEntry("CameraResolution_Value_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webVideoResolutionIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CameraResolutionIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webVideoResolutionIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_ResolutionName_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoResolutionNameRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotByInput_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotByInputRead, webCameraSnapshotByInputWrite, NULL, 0);    
    DB_CreateEntry("VSOT_SnapshotByRelay_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotByRelayRead, webCameraSnapshotByRelayWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotCallState_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotCallStateRead, webCameraSnapshotCallStateWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotServerUrl_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotServerUrlRead, webCameraSnapshotServerUrlWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotUserName_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotUserNameRead, webCameraSnapshotUserNameWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotPassword_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotPasswordRead, webCameraSnapshotPasswordWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotByVMD_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotByVMDRead, webCameraSnapshotByVMDWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotSave_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotSaveRead, webCameraSnapshotSaveWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotServerType_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraSnapshotServerTypeRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_ConnectSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraTypeRead, NULL, NULL, 0);
    DB_CreateEntry("IpCamera_Connect_Mode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraTypeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Status_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraStatusRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Type_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, ReadCameraType, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Mode_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, ReadCameraMode, NULL, NULL, 0);
    DB_CreateEntry("Native_Camera_Connect_Mode_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webNativeCameraModeRead, NULL, NULL, 0);
    DB_CreateEntry("Native_Camera_Connect_Mode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webNativeCameraModeWrite, NULL, 0);
}

