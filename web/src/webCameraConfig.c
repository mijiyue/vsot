/**
 * @file webCameraConfig.c
 * @brief vSot webCameraConfig 相关配置的接口
 * @author Tom 2019-07-22
 */

#include "webCameraConfig.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "cameraApi.h"

#include "nmApi.h"
#include "cfmApi.h"
#include "rcw_post.h"
#include "webUnit.h"
#include "rc_database.h"
#include "uMap.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebCameraConfigName = "vsot.web.cameraConfig";

STATIC int32_t gWebCameraNumsIndex = 0;
STATIC int32_t gWebCameraSnapshotNumsIndex = 0;
STATIC int32_t gWebCameraVideoStreamNumsIndex = 0;
STATIC int32_t gWebCameraResolutionIndex = 0;
STATIC int32_t gWebCameraCurrentInputIndex = 0;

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
    static int count = 0;
    
    if (NULL != pOutputBuf)
    {
        if (count <= 1)
        {
            snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (4));
        }
        else if (count == 2)
        {
            snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (5));
        }   
        else
        {
            snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d", (5));
            count = -1;
        }
    }
    count++;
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
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_ENABLE_ONVIF, itemValue, sizeof(itemValue));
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
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
    
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_ENABLE_ONVIF_AUTH, itemValue, sizeof(itemValue));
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
    
    configItemValueGetWithLen(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_ENABLE_RTSP_AUTH, itemValue, sizeof(itemValue));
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

RLSTATUS webCameraEnableOnvifWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_ENABLE_ONVIF, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraEnableOnvifAuthWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_ENABLE_ONVIF_AUTH, (char *)pInputBuf);
    return OK;
}

RLSTATUS webCameraEnableRtspAuthWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_ENABLE_RTSP_AUTH, (char *)pInputBuf);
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

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, VSOT_VALUE_MAX_LEN))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_IM_VIDEO_STREAM_PREFIX, index, CONFIG_IM_VIDEO_STREAM_RESOLUTION);
    configItemValueSet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST, itemName, (char *)pInputBuf);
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

void webRtspMainStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
        
    imVideoRtspServerUrlGet(pOutputBuf, kMagicMarkupBufferSize, 1);
}

void webRtspSubStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
        
    imVideoRtspServerUrlGet(pOutputBuf, kMagicMarkupBufferSize, 2);
}

void webRtspH265MainStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
        
    imVideoRtspServerUrlGet(pOutputBuf, kMagicMarkupBufferSize, 3);
}

void webRtspH265SubStreamUrlRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (NULL == pOutputBuf)
    {
        vSotInfo(imWebCameraConfigName, "param error!");
        return;
    }
        
    imVideoRtspServerUrlGet(pOutputBuf, kMagicMarkupBufferSize, 4);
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

    status = ipcStatusGet();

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


void webSDCardInfoRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    uint64_t total = 0;
    uint64_t memfree = 0;
    uint64_t MB = 1048576.0;

    if (OK == sysGetSDCardInfo(&total, &memfree))
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%d/%d(M)", (int)(total/MB - memfree/MB) , (int)(total/MB));
    }
    else
    {
        snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", "N/A");
    }
}

