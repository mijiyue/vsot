/**
 * @file cameraUtils.c
 * @brief vSot的视频管理模块公共处理函数
 * @author Candy 2019-12-27
 */

#include "cameraApi.h"
#include "cameraConfig.h"

#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "ulist.h"
#include "uMem.h"

void cameraConvertResolutionToVsize(mmVideoResolution_e resolution, mmVideoSize_t* vsize)
{
    vsize->width = MM_VIDEO_CIF_WIDTH;
    vsize->height = MM_VIDEO_CIF_HEIGHT;
    switch(resolution)
    {
        case MM_VIDEO_RESOLUTION_4CIF:
            vsize->width = MM_VIDEO_4CIF_WIDTH;
            vsize->height = MM_VIDEO_4CIF_HEIGHT;
        break;
        case MM_VIDEO_RESOLUTION_VGA:
            vsize->width = MM_VIDEO_VGA_WIDTH;
            vsize->height = MM_VIDEO_VGA_HEIGHT;
        break;
        case MM_VIDEO_RESOLUTION_CIF:
            vsize->width = MM_VIDEO_CIF_WIDTH;
            vsize->height = MM_VIDEO_CIF_HEIGHT;
        break;
        case MM_VIDEO_RESOLUTION_QVGA:
            vsize->width = MM_VIDEO_QVGA_WIDTH;
            vsize->height = MM_VIDEO_QVGA_HEIGHT;
        break;
        case MM_VIDEO_RESOLUTION_QCIF:
            vsize->width = MM_VIDEO_QCIF_WIDTH;
            vsize->height = MM_VIDEO_QCIF_HEIGHT;
        break;
        case MM_VIDEO_RESOLUTION_720P:
            vsize->width = MM_VIDEO_720P_WIDTH;
            vsize->height = MM_VIDEO_720P_HEIGHT;
        break;
        case MM_VIDEO_RESOLUTION_1080P:
            vsize->width = MM_VIDEO_1080P_WIDTH;
            vsize->height = MM_VIDEO_1080P_HEIGHT;
        break;
        case MM_VIDEO_RESOLUTION_2K:
            vsize->width = MM_VIDEO_2K_WIDTH;
            vsize->height = MM_VIDEO_2K_HEIGHT;
        break;
    }
}

mmVideoResolution_e cameraConvertVsizeToResolution(mmVideoSize_t *vsize)
{
    mmVideoResolution_e resolution = MM_VIDEO_RESOLUTION_INVALID;
    int32_t width = vsize->width;
    int32_t height = vsize->height;

    if (width == MM_VIDEO_CIF_WIDTH && height == MM_VIDEO_CIF_HEIGHT) 
    {
        resolution = MM_VIDEO_RESOLUTION_CIF;
    }
    else if (width == MM_VIDEO_QCIF_WIDTH && height == MM_VIDEO_QCIF_HEIGHT) 
    {
        resolution = MM_VIDEO_RESOLUTION_QCIF;
    }
    else if (width == MM_VIDEO_4CIF_WIDTH && height == MM_VIDEO_4CIF_HEIGHT) 
    {
        resolution = MM_VIDEO_RESOLUTION_4CIF;
    }
    else if (width == MM_VIDEO_VGA_WIDTH && height == MM_VIDEO_VGA_HEIGHT) 
    {
        resolution = MM_VIDEO_RESOLUTION_VGA;
    }
    else if (width == MM_VIDEO_720P_WIDTH && height == MM_VIDEO_720P_HEIGHT) 
    {
        resolution = MM_VIDEO_RESOLUTION_720P;
    }
    else if (width == MM_VIDEO_1080P_WIDTH && height == MM_VIDEO_1080P_HEIGHT) 
    {
        resolution = MM_VIDEO_RESOLUTION_1080P;
    }
    else if (width == MM_VIDEO_2K_WIDTH && height == MM_VIDEO_2K_HEIGHT)
    {
        resolution = MM_VIDEO_RESOLUTION_2K;
    }
    else 
    {
        resolution = MM_VIDEO_RESOLUTION_INVALID;
    }

    return resolution;
}

float cameraGetH264LevelByVideoResolution(mmVideoResolution_e resolution)
{
    float h264Level = 0;
    
    if ((resolution == MM_VIDEO_RESOLUTION_4CIF) 
        || (resolution == MM_VIDEO_RESOLUTION_VGA))
    {
        h264Level = 3.0;
    }
    else if (resolution == MM_VIDEO_RESOLUTION_CIF)
    {
        h264Level = 1.3;
    }
    else if (resolution == MM_VIDEO_RESOLUTION_QCIF)
    {
        h264Level = 1.1;
    }
    else if (resolution == MM_VIDEO_RESOLUTION_720P)
    {
        h264Level = 3.1;
    }
    else if (resolution == MM_VIDEO_RESOLUTION_1080P)
    {
        h264Level = 4.0;
    }
    else if (resolution == MM_VIDEO_RESOLUTION_2K)
    {
        h264Level = 4.1;
    }
    else
    {
        h264Level = 1.3;
    }

    return h264Level;
}

int onvifH264ProfileLevelGetByCameraConfig(mmVideoH264Profile_e profile)
{
    switch(profile)
    {
        case MM_VIDEO_PROFILE_H264_BASELINE: return 0;
        case MM_VIDEO_PROFILE_H264_MAIN:     return 1;
        case MM_VIDEO_PROFILE_H264_HIGH:     return 3;
        default:  return 0;
    }

    return 0;
}

