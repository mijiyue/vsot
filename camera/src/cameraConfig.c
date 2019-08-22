/**
 * @file cameraConfig.c
 * @brief camera模块配置相关处理
 * @author Tom 2019-07-22
 */

#include "cameraConfig.h"
#include "cameraApi.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "ulist.h"
#include "uMem.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC configErrNo_e cameraWhiteBalanceErrorCheckCb(const char *value);
STATIC configErrNo_e cameraAutoExposureErrorCheckCb(const char *value);
STATIC configErrNo_e cameraExposureTimeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraExposureGainErrorCheckCb(const char *value);
STATIC configErrNo_e cameraWideDynamicErrorCheckCb(const char *value);
STATIC configErrNo_e cameraWdrRangeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraBrightnessValueErrorCheckCb(const char *value);
STATIC configErrNo_e cameraContrastModeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraContrastValueErrorCheckCb(const char *value);
STATIC configErrNo_e cameraSaturationModeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraSaturationValueErrorCheckCb(const char *value);
STATIC configErrNo_e cameraSharpnessModeErrorCheckCb(const char *value);
STATIC configErrNo_e cameraSharpnessValueErrorCheckCb(const char *value);
STATIC configErrNo_e cameraMirrorErrorCheckCb(const char *value);
STATIC configErrNo_e cameraRotateErrorCheckCb(const char *value);

STATIC char *cameraConfigLogName = "vsot.camera.config";

STATIC bool_t gWhiteBalanceChanged[CAMERA_NUMS_MAX];
STATIC bool_t gAutoExposureChanged[CAMERA_NUMS_MAX];
STATIC bool_t gExposureTimeChanged[CAMERA_NUMS_MAX];
STATIC bool_t gExposureGainChanged[CAMERA_NUMS_MAX];
STATIC bool_t gBrightnessChanged[CAMERA_NUMS_MAX];
STATIC bool_t gContrastModeChanged[CAMERA_NUMS_MAX];
STATIC bool_t gContrastChanged[CAMERA_NUMS_MAX];
STATIC bool_t gSaturationModeChanged[CAMERA_NUMS_MAX];
STATIC bool_t gSaturationChanged[CAMERA_NUMS_MAX];
STATIC bool_t gSharpnessModeChanged[CAMERA_NUMS_MAX];
STATIC bool_t gSharpnessChanged[CAMERA_NUMS_MAX];
STATIC bool_t gMirrorModeChanged[CAMERA_NUMS_MAX];
STATIC bool_t gHorizonFlipChanged[CAMERA_NUMS_MAX];

ulist_t *gCameraCbRegistryList = NULL;

STATIC vSotCameraConfig_t gCameraConfig[CAMERA_NUMS_MAX];
STATIC int32_t gCameraConfDateTotalNum = 1;
STATIC configItem_t gCameraConfigTable[] =
{
    /*name                                               address                          type                     length           level                    error check                         dscp         group id  */
    {CONFIG_VSOT_CAMERA_WHITE_BALANCE,      (addr_t)&gCameraConfig[0].whiteBalance,        CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraWhiteBalanceErrorCheckCb,      NULL,          0},
    {CONFIG_VSOT_CAMERA_AUTO_EXPOSURE,      (addr_t)&gCameraConfig[0].autoExposure,        CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraAutoExposureErrorCheckCb,      NULL,          0},
    {CONFIG_VSOT_CAMERA_EXPOSURE_TIME,      (addr_t)&gCameraConfig[0].exposureTime,        CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraExposureTimeErrorCheckCb,      NULL,          0},
    {CONFIG_VSOT_CAMERA_EXPOSURE_GAIN,      (addr_t)&gCameraConfig[0].exposureGain,        CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraExposureGainErrorCheckCb,      NULL,          0},
    {CONFIG_VSOT_CAMERA_WIDE_DYNAMIC,       (addr_t)&gCameraConfig[0].wideDynamic,         CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraWideDynamicErrorCheckCb,       NULL,          0},
    {CONFIG_VSOT_CAMERA_WIDE_RANGE,         (addr_t)&gCameraConfig[0].wdrRange,            CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraWdrRangeErrorCheckCb,          NULL,          0},
    {CONFIG_VSOT_CAMERA_BRIGHTNESS,         (addr_t)&gCameraConfig[0].brightness,          CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraBrightnessValueErrorCheckCb,   NULL,          0},
    {CONFIG_VSOT_CAMERA_CONTRAST_MODE,      (addr_t)&gCameraConfig[0].contrastMode,        CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraContrastModeErrorCheckCb,      NULL,          0},
    {CONFIG_VSOT_CAMERA_CONTRAST,           (addr_t)&gCameraConfig[0].contrast,            CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraContrastValueErrorCheckCb,     NULL,          0},
    {CONFIG_VSOT_CAMERA_SATURATION_MODE,    (addr_t)&gCameraConfig[0].saturationMode,      CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraSaturationModeErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_CAMERA_SATURATION,         (addr_t)&gCameraConfig[0].saturation,          CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraSaturationValueErrorCheckCb,   NULL,          0},
    {CONFIG_VSOT_CAMERA_SHARPNESS_MODE,     (addr_t)&gCameraConfig[0].sharpnessMode,       CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraSharpnessModeErrorCheckCb,     NULL,          0},
    {CONFIG_VSOT_CAMERA_SHARPNESS,          (addr_t)&gCameraConfig[0].sharpness,           CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraSharpnessValueErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_CAMERA_ENABLE_MIRROR,      (addr_t)&gCameraConfig[0].mirrorMode,          CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraMirrorErrorCheckCb,            NULL,          0},
    {CONFIG_VSOT_CAMERA_ROTATE,             (addr_t)&gCameraConfig[0].rotate,              CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    cameraRotateErrorCheckCb,            NULL,          0},
    {CONFIG_VSOT_CAMERA_TYPE,               (addr_t)&gCameraConfig[0].type,                CONFIG_ITEM_DATA_INT32,       8,      CONFIG_ITEM_ACCESS_NORMAL,    NULL,                                NULL,          0},

};

STATIC configErrNo_e cameraWhiteBalanceErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_WHITE_BAKANCE_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraAutoExposureErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_AUTO_EXPOSURE_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraExposureTimeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_EXPOSURE_TIME_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraExposureGainErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_EXPOSURE_GAIN_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraWideDynamicErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraWdrRangeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_WDR_RANGE_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraBrightnessValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_BRIGHTNESS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraContrastModeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_IMAGE_MODE_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraSaturationModeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_IMAGE_MODE_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraSharpnessModeErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_IMAGE_MODE_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}


STATIC configErrNo_e cameraContrastValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_CONTRAST_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraSaturationValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_SATURATION_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraSharpnessValueErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_SHARPNESS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraMirrorErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e cameraRotateErrorCheckCb(const char *value)
{
    if (NULL == value)
    {
        vSotInfo(cameraConfigLogName, "param error!");
        return CONF_EVAL_OUT_OF_RANGE;
    }
    if ((atoi(value)>=CAMERA_CONFIG_VIDEO_PARAMETER_MIN) && (atoi(value)<=CAMERA_CONFIG_HIDDEN_OPTIONS_MAX))
    {
        return CONF_OK;
    }
    return CONF_EVAL_OUT_OF_RANGE;
}

void cameraCallBackUninit()
{
    cameraCbRegistry_t *cbRegistry = NULL;

    while (!uListEol(gCameraCbRegistryList, 0))
    {
        cbRegistry = (cameraCbRegistry_t *)uListRemove(gCameraCbRegistryList, 0);
        uFree(cbRegistry);
    }

    uListUninit(gCameraCbRegistryList);
}

/********** 外部注册接口 *****************/
int32_t cameraSetParameterCbRegister(cameraCbRegistry_t *camCbRegistry)
{
    
    cameraCbRegistry_t *moduleParam = NULL;

    if (NULL == camCbRegistry )
    {
        logInfo(cameraConfigLogName, "%s: failed: registry is NULL pointer!", __FUNCTION__);
        return ERROR;
    }

    if (NULL == gCameraCbRegistryList)
    {
        gCameraCbRegistryList = uListInit(FALSE);
        if (NULL == gCameraCbRegistryList)
        {
            return ERROR;
        }
    }

    moduleParam = (cameraCbRegistry_t *)uMalloc(sizeof(cameraCbRegistry_t));

    if (NULL == moduleParam)
    {
        return ERROR;
    }

    moduleParam->onCameraWhiteBalanceModeSet = camCbRegistry->onCameraWhiteBalanceModeSet;
    moduleParam->onCameraExposureModeSet = camCbRegistry->onCameraExposureModeSet;
    moduleParam->onCameraBrightnessModeSet = camCbRegistry->onCameraBrightnessModeSet;
    moduleParam->onCameraContrastModeSet = camCbRegistry->onCameraContrastModeSet;
    moduleParam->onCameraSaturationModeSet = camCbRegistry->onCameraSaturationModeSet;
    moduleParam->onCameraSharpnessModeSet = camCbRegistry->onCameraSharpnessModeSet;
    moduleParam->onCameraMirrorAndRotateModeSet = camCbRegistry->onCameraMirrorAndRotateModeSet;

    uListAppend(gCameraCbRegistryList, (addr_t)moduleParam);
    
    return OK;

}

/********* 内部调用接口 ******************/
STATIC status_t cameraWhiteBanInternalSet(int32_t index, int32_t mode)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = uListGet(gCameraCbRegistryList, index);

    if (moduleParam && moduleParam->onCameraWhiteBalanceModeSet)
    {
        return moduleParam->onCameraWhiteBalanceModeSet(mode);
    }

    return OK;
}

STATIC status_t cameraExposureInternalSet(int32_t index, int32_t mode, int32_t time,int32_t gain)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = uListGet(gCameraCbRegistryList, index);

    if (moduleParam && moduleParam->onCameraExposureModeSet)
    {
        return moduleParam->onCameraExposureModeSet(mode, time, gain);
    }

    return OK;
}

STATIC status_t cameraBrightnessInternalSet(int32_t index, int32_t BrightnessValue)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = uListGet(gCameraCbRegistryList, index);
    if (moduleParam && moduleParam->onCameraBrightnessModeSet)
    {
        return moduleParam->onCameraBrightnessModeSet(BrightnessValue);
    }

    return OK;
}

STATIC status_t cameraContrastInternalSet(int32_t index, int32_t mode, int32_t ContrastValue)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = uListGet(gCameraCbRegistryList, index);
    if (moduleParam && moduleParam->onCameraContrastModeSet)
    {
        return moduleParam->onCameraContrastModeSet(mode, ContrastValue);
    }

    return OK;
}

STATIC status_t cameraSaturationInternalSet(int32_t index, int32_t mode, int32_t SaturationValue)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = uListGet(gCameraCbRegistryList, index);
    if (moduleParam && moduleParam->onCameraSaturationModeSet)
    {
        return moduleParam->onCameraSaturationModeSet(mode, SaturationValue);
    }

    return OK;
}

STATIC status_t cameraSharpnessInternalSet(int32_t index, int32_t mode, int32_t SharpnessValue)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = uListGet(gCameraCbRegistryList, index);
    if (moduleParam && moduleParam->onCameraSharpnessModeSet)
    {
        return moduleParam->onCameraSharpnessModeSet(mode, SharpnessValue);
    }

    return OK;

}

STATIC status_t cameraMirrorAndRotateInternalSet(int32_t index, int32_t MirrorValue, int32_t RotateValue)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = uListGet(gCameraCbRegistryList, index);
    if (moduleParam && moduleParam->onCameraMirrorAndRotateModeSet)
    {
        return moduleParam->onCameraMirrorAndRotateModeSet(MirrorValue, RotateValue);
    }

    return OK;
}

STATIC status_t cameraConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex<0 || dataTableIndex>=gCameraConfDateTotalNum)
    {
        vSotInfo(cameraConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    if (TRUE == gWhiteBalanceChanged[dataTableIndex])
    {
        if (OK != cameraWhiteBanInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].whiteBalance))
        {
            vSotInfo(cameraConfigLogName, "WhiteBalanceMode[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "WhiteBalance[%d]ModeSet ok", dataTableIndex+1);
        }
    }
    if ((TRUE == gAutoExposureChanged[dataTableIndex]) || (TRUE == gExposureTimeChanged[dataTableIndex]) || (TRUE == gExposureGainChanged[dataTableIndex]))
    {
        if (OK != cameraExposureInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].autoExposure, gCameraConfig[dataTableIndex].exposureTime, gCameraConfig[dataTableIndex].exposureGain))
        {
            vSotInfo(cameraConfigLogName, "Exposure[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Exposure[%d]Set ok", dataTableIndex+1);
        }
    }
    if (TRUE == gBrightnessChanged[dataTableIndex])
    {
        if (OK != cameraBrightnessInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].brightness))
        {
            vSotInfo(cameraConfigLogName, "Brightness[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Brightness[%d]Set ok", dataTableIndex+1);
        }
    }
    if ((TRUE == gContrastChanged[dataTableIndex]) || (TRUE == gContrastModeChanged[dataTableIndex]))
    {
        if (OK != cameraContrastInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].contrastMode, gCameraConfig[dataTableIndex].contrast))
        {
            vSotInfo(cameraConfigLogName, "Contrast[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Contrast[%d]Set ok", dataTableIndex+1);
        }
    }
    if ((TRUE == gSaturationChanged[dataTableIndex]) || (TRUE == gSaturationModeChanged[dataTableIndex]))
    {
        if (OK != cameraSaturationInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].saturationMode, gCameraConfig[dataTableIndex].saturation))
        {
            vSotInfo(cameraConfigLogName, "Saturation[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Saturation[%d]Set ok", dataTableIndex+1);
        }
    }
    if ((TRUE == gSharpnessChanged[dataTableIndex]) || (TRUE == gSharpnessModeChanged[dataTableIndex]))
    {
        if (OK != cameraSharpnessInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].sharpnessMode, gCameraConfig[dataTableIndex].sharpness))
        {
            vSotInfo(cameraConfigLogName, "Sharpness[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "Sharpness[%d]Set ok", dataTableIndex+1);
        }
    }
    if ((TRUE == gMirrorModeChanged[dataTableIndex]) || (TRUE == gHorizonFlipChanged[dataTableIndex]))
    {
        if (OK != cameraMirrorAndRotateInternalSet(dataTableIndex, gCameraConfig[dataTableIndex].mirrorMode, gCameraConfig[dataTableIndex].rotate))
        {
            vSotInfo(cameraConfigLogName, "MirrorAndRotate[%d]Set failed", dataTableIndex+1);
        }
        else
        {
            vSotInfo(cameraConfigLogName, "MirrorAndRotate[%d]Set ok", dataTableIndex+1);
        }
    }
    else
    {
        /*do nothing*/
    }

}


STATIC status_t cameraConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t cameraConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    vSotCameraConfig_t *group = (vSotCameraConfig_t *)groupCacheAddr;

    if (NULL == group)
    {
        vSotInfo(cameraConfigLogName, "param error!\n");
        return ERROR;
    }

    gWhiteBalanceChanged[dataTableIndex] = FALSE;
    gAutoExposureChanged[dataTableIndex] = FALSE;
    gExposureTimeChanged[dataTableIndex] = FALSE;
    gExposureGainChanged[dataTableIndex] = FALSE;
    gBrightnessChanged[dataTableIndex] = FALSE;
    gContrastModeChanged[dataTableIndex] = FALSE;
    gContrastChanged[dataTableIndex] = FALSE;
    gSaturationModeChanged[dataTableIndex] = FALSE;
    gSaturationChanged[dataTableIndex] = FALSE;
    gSharpnessModeChanged[dataTableIndex] = FALSE;
    gSharpnessChanged[dataTableIndex] = FALSE;
    gMirrorModeChanged[dataTableIndex] = FALSE;
    gHorizonFlipChanged[dataTableIndex] = FALSE;
    if (group->whiteBalance != gCameraConfig[dataTableIndex].whiteBalance)
    {
        gWhiteBalanceChanged[dataTableIndex] = TRUE;
    }
    if (group->autoExposure != gCameraConfig[dataTableIndex].autoExposure)
    {
        gAutoExposureChanged[dataTableIndex] = TRUE;
    }
    if (group->exposureTime != gCameraConfig[dataTableIndex].exposureTime)
    {
        gExposureTimeChanged[dataTableIndex] = TRUE;
    }
    if (group->exposureGain != gCameraConfig[dataTableIndex].exposureGain)
    {
        gExposureGainChanged[dataTableIndex] = TRUE;
    }
    if (group->brightness != gCameraConfig[dataTableIndex].brightness)
    {
        gBrightnessChanged[dataTableIndex] = TRUE;
    }
    if (group->contrastMode != gCameraConfig[dataTableIndex].contrastMode)
    {
        gContrastModeChanged[dataTableIndex] = TRUE;
    }
    if (group->contrast != gCameraConfig[dataTableIndex].contrast)
    {
        gContrastChanged[dataTableIndex] = TRUE;
    }
    if (group->saturationMode != gCameraConfig[dataTableIndex].saturationMode)
    {
        gSaturationModeChanged[dataTableIndex] = TRUE;
    }
    if (group->saturation != gCameraConfig[dataTableIndex].saturation)
    {
        gSaturationChanged[dataTableIndex] = TRUE;
    }
    if (group->sharpnessMode != gCameraConfig[dataTableIndex].sharpnessMode)
    {
        gSharpnessModeChanged[dataTableIndex] = TRUE;
    }
    if (group->sharpness != gCameraConfig[dataTableIndex].sharpness)
    {
        gSharpnessChanged[dataTableIndex] = TRUE;
    }
    if (group->mirrorMode != gCameraConfig[dataTableIndex].mirrorMode)
    {
        gMirrorModeChanged[dataTableIndex] = TRUE;
    }
    if (group->rotate != gCameraConfig[dataTableIndex].rotate)
    {
        gHorizonFlipChanged[dataTableIndex] = TRUE;
    }
    else
    {
        /*do nothing*/
    }
    
    return OK;
}


STATIC configGroup_t cameraConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)cameraConfigGroupModifyCb, 
    (configGroupPreModifyCb)cameraConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)cameraConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void cameraConfigInitByDefault()
{
    int32_t i = 0;

    memset(&gCameraConfig, 0, (CAMERA_NUMS_MAX*sizeof(vSotCameraConfig_t)));
    for (i=0; i<CAMERA_NUMS_MAX; i++)
    {
        gCameraConfig[i].whiteBalance = 0;
        gCameraConfig[i].rotate = 0;
        gCameraConfig[i].mirrorMode = 0;
        gCameraConfig[i].autoExposure = 0;
        gCameraConfig[i].exposureTime = 0;
        gCameraConfig[i].exposureGain = 0;
        gCameraConfig[i].wideDynamic = 0;
        gCameraConfig[i].wdrRange = 0;
        gCameraConfig[i].type = 0;
        gCameraConfig[i].brightness = CAMERA_CONFIG_BRIGHTNESS_DEFAULT;
        gCameraConfig[i].contrastMode = 1;
        gCameraConfig[i].contrast = CAMERA_CONFIG_CONTRAST_DEFAULT;
        gCameraConfig[i].saturationMode = 1;
        gCameraConfig[i].saturation = CAMERA_CONFIG_SATURATION_DEFAULT;
        gCameraConfig[i].sharpnessMode = 1;
        gCameraConfig[i].sharpness = CAMERA_CONFIG_SHARPNESS_DEFAULT;
    }
    memset(gWhiteBalanceChanged, 0, sizeof(gWhiteBalanceChanged));
    memset(gAutoExposureChanged, 0, sizeof(gAutoExposureChanged));
    memset(gExposureTimeChanged, 0, sizeof(gExposureTimeChanged));
    memset(gExposureGainChanged, 0, sizeof(gExposureGainChanged));
    memset(gBrightnessChanged, 0, sizeof(gBrightnessChanged));
    memset(gContrastModeChanged, 0, sizeof(gContrastModeChanged));
    memset(gContrastChanged, 0, sizeof(gContrastChanged));
    memset(gSaturationModeChanged, 0, sizeof(gSaturationModeChanged));
    memset(gSaturationChanged, 0, sizeof(gSaturationChanged));
    memset(gSharpnessModeChanged, 0, sizeof(gSharpnessModeChanged));
    memset(gSharpnessChanged, 0, sizeof(gSharpnessChanged));
    memset(gMirrorModeChanged, 0, sizeof(gMirrorModeChanged));
    memset(gHorizonFlipChanged, 0, sizeof(gHorizonFlipChanged));

}

status_t cameraConfigModuleInit(int32_t nums)
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    gCameraConfDateTotalNum = nums;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_CAMERA_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_CAMERA_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_CAMM_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_CAMERA_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), CONFIG_VSOT_CAMERA_PREFIX);

    registry.dataTable = (addr_t)&gCameraConfig[0];
    registry.dataTableSize = sizeof(vSotCameraConfig_t);
    registry.dataTableTotal = &gCameraConfDateTotalNum;
    registry.itemTable = gCameraConfigTable;
    registry.itemTotal = sizeof(gCameraConfigTable)/sizeof(configItem_t);
    registry.groupTable = cameraConfigGroupTable;
    registry.groupTotal = sizeof(cameraConfigGroupTable)/sizeof(configGroup_t); ;
    registry.initByDefault = cameraConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;


    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(cameraConfigLogName, "camera config register error!\n");
        return ERROR;
    }
    return OK;
}

status_t cameraConfigModuleUninit()
{
    cameraCallBackUninit();
    
    return moduleConfigUnregister(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST);
}
