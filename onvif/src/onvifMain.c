/**
 * @file onvifMain.c
 * @brief onvif 初始化相关接口实现
 * @author ZhangLei 2024-12-12
 */


#include "onvifMain.h"
#include "onvifServer.h"
#include "onvifConfig.h"
#include "uEvent.h"
#include "logApi.h"
#include "nmApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC onvifVideoInfoRegister_t gOnvifCb;
STATIC char *onvifMainLogName = "vsot.onvif.main";

status_t onvifInfoRegisterCb(onvifVideoInfoRegister_t *onvifCbRegister)
{
    if (NULL == onvifCbRegister)
    {
        logWarn(onvifMainLogName, "%s: param error \n", __FUNCTION__);
        return ERROR;
    }

    memcpy(&gOnvifCb, onvifCbRegister, sizeof(onvifVideoInfoRegister_t));
    return OK;
}

imVideoCodecType_e onvifVideoStreamCodecGet(int32_t index)
{
    if (gOnvifCb.onvifVideoStreamCodecGetCb)
    { 
        return gOnvifCb.onvifVideoStreamCodecGetCb(index);
    }

    return IM_VIDEO_CODEC_H264;
}

mmVideoResolution_e onvifVideoStreamResolutionGet(int32_t index)
{
    if (gOnvifCb.onvifVideoStreamResolutionGetCb)
    { 
        return gOnvifCb.onvifVideoStreamResolutionGetCb(index);
    }

    return -1;
}

void onvifConvertResolutionToVsize(mmVideoResolution_e resolution, mmVideoSize_t* vsize)
{
    if (gOnvifCb.onvifConvertResolutionToVsizeCb)
    { 
        gOnvifCb.onvifConvertResolutionToVsizeCb(resolution, vsize);
    }
}

float onvifGetH264LevelByVideoResolution(mmVideoResolution_e resolution)
{
    if (gOnvifCb.onvifGetH264LevelByVideoResolutionCb)
    { 
        return gOnvifCb.onvifGetH264LevelByVideoResolutionCb(resolution);
    }

    return 0;
}

mmVideoFrameRate_e onvifVideoStreamFrameRateGet(int32_t index)
{
    if (gOnvifCb.onvifVideoStreamFrameRateGetCb)
    {
        return gOnvifCb.onvifVideoStreamFrameRateGetCb(index);
    }

    return -1;
}

mmVideoBitRate_e onvifVideoStreamBitrateGet(int32_t index)
{
    if (gOnvifCb.onVifVideoStreamBitrateGetCb)
    {
        return gOnvifCb.onVifVideoStreamBitrateGetCb(index);
    }
    
    return -1;
}

int32_t onvifVideoStreamIFrameIntervalGet(int32_t index)
{
    if (gOnvifCb.onvifVideoStreamIFrameIntervalGetCb)
    {
        return gOnvifCb.onvifVideoStreamIFrameIntervalGetCb(index);
    }
    
    return -1;
}

mmVideoH264Profile_e onvifVideoStreamProfileGet(int32_t index)
{
    if (gOnvifCb.onvifVideoStreamProfileGetCb)
    {
        return gOnvifCb.onvifVideoStreamProfileGetCb(index);
    }
    
    return -1;
}

int onvifH264ProfileLevelGet(mmVideoH264Profile_e profile)
{
    if (gOnvifCb.onvifH264ProfileLevelGetCb)
    {
        return gOnvifCb.onvifH264ProfileLevelGetCb(profile);
    }
    
    return 0;
}

status_t onvifVideoStreamConfigOptionGet(int32_t devId, int32_t chan, cameraStreamConfigOptions_t *param)
{
    if (gOnvifCb.onvifVideoStreamConfigOptionGetCb)
    {
        return gOnvifCb.onvifVideoStreamConfigOptionGetCb(devId, chan, param);
    }
    
    return ERROR;
}

status_t onvifVideoRtspServerUrlGet(char *url, int32_t size, int32_t index)
{
    if (gOnvifCb.onvifVideoRtspServerUrlGetCb)
    {
        return gOnvifCb.onvifVideoRtspServerUrlGetCb(url, size, index);
    }
    
    return ERROR;
}

STATIC int32_t onvifServerGetNetworkSatusEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    onvifServerRestart();
    onvifLog("onvif server start !\n");
    uEventClear("NM_EVENT_NET_CONNECTED", onvifServerGetNetworkSatusEventProcess, NULL);

    return 0;
}

STATIC int32_t onvifServerWaitStart(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    if (TRUE != nmIsNetworkAvailable())
    {
        uEventCare("NM_EVENT_NET_CONNECTED", (EVENTPROCESS)onvifServerGetNetworkSatusEventProcess, NULL);
    }
    else
    {
        onvifServerRestart();
        onvifLog("onvif server start !\n");
    }
    return 0;
}


status_t onvifServerModuleInit()
{
    onvifConfigModuleInit();
    onvifServerCbRegister();

    onvifServerInitByDefault();

    if (0==imOnvifEnableOnvif())
    {
        onvifLog("onvifServerModuleInit, onvif not enable.\n");
        return OK;
    }

    if (TRUE != nmIsNetworkAvailable())
    {
        uEventCare("NM_EVENT_NET_CONNECTED", (EVENTPROCESS)onvifServerGetNetworkSatusEventProcess, NULL);
    }
    else
    {
        onvifServerRestart();
    }
    onvifLog("onvifServerModuleInit... OK.\n");

    return OK;
}

status_t onvifServerModuleUnInit()
{
    onvifServerStop();
    
    onvifServerCbUnRegister();
    
    onvifConfigModuleUninit();

    onvifLog("onvifServerEndProcess.\n");
    
    return OK;
}

