/**
 * @file CameraMain.c
 * @brief vSot的视频管理模块主处理函数
 * @author Tom 2019-07-25
 */
#include "cameraApi.h"
#include "onvifMain.h"
#include "cameraMain.h"
#include "cameraConfig.h"
#include "cameraWeb.h"
#include "onvifServer.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "ulist.h"
#include "uMem.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "uEvent.h"
#include "mtHttp.h"
#include "egsMain.h"
#include "outputApi.h"
#include "rtspMainApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define CAMERA_TASK_NAME            "cameraTask"
#define CAMERA_TASK_PRIORITY        104
#define CAMERA_TASK_STACK_SIZE      10*1024
#define CAMERA_MSG_NUM_MAX          32
#define CAMERA_EXTRA_DATA_LEN       128


/**
 * @brief 通话的相关信息
 */
typedef struct
{
    int32_t changedChan;          /**< 变化的通话chan*/
    cfmCallState_e changedState;  /**< 变化的通话状态*/
    int32_t currentChan;          /**< 当前通话chan */
    cfmCallState_e currentState;  /**< 当前通话的状态 */
}cameraCallInfo_t;

typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
    
}cameraInputInfo_t;

/**
 * @brief camera收到的事件类型
 */
typedef enum
{
    CAMERA_EVENT_IRCUT_DAYNIGHT,        /*ircut昼夜模式切换*/
    CAMERA_CAPTURE_EVENT_INPUT,        /*输入口触发抓拍*/
    CAMERA_CAPTURE_EVENT_CALL,         /*通话状态触发抓拍*/
    CAMERA_EVENT_DETECTION_LIGHT,      /*感光检测*/
    CAMERA_CAPTURE_EVENT_VMD,          /*移动侦测*/    
    CAMERA_CAPTURE_EVENT_RELAY,        /*开门触发抓拍*/
    CAMERA_CAPTURE_EVENT_KEYWORD,      /*关键字触发抓拍*/
    CAMERA_CAPTURE_EVENT_HUMANOID,     /*人形识别触发抓拍*/
}cameraEventType_e;


/**
 * @brief IRCUT昼夜模式切换的相关信息
 */
typedef struct
{
    cameraIrcutStatus_e state;

}ircutChangedEvent_t;

/**
 * @brief 输入口状态变化的相关信息
 */
typedef struct
{
    relayIndex_e relayIndex;  /*发生变化的门锁编号，从0开始*/
    char name[128]; /*用户名或者卡号、密码*/

}cameraCaptureRelayChangedEvent_t;

/**
 * @brief 输入口状态变化的相关信息
 */
typedef struct
{
    int32_t index;  /*发生变化的输入口编号，从0开始*/
    int32_t state;

}cameraCaptureInputChangedEvent_t;

/**
 * @brief callChanged事件信息
 */
typedef struct
{
    cfmCallState_e state;
    int32_t chan;

}cameraCaptureCallEvent_t;

typedef struct
{
    int32_t state;

}cameraDetectionLightChangedEvent_t;

/**
 * @brief camera接收事件的参数定义
 */
typedef struct
{
    cameraEventType_e event;   /*camera收到的事件类型*/

    union
    {
        ircutChangedEvent_t ircutChanged;    /*ircut模式切换*/        
        cameraCaptureRelayChangedEvent_t relayChanged;   /*门锁状态变化*/
        cameraCaptureInputChangedEvent_t inputChanged;   /*输入口状态变化*/
        cameraCaptureCallEvent_t callChanged;   /*通话状态发生变化*/
        cameraDetectionLightChangedEvent_t detectionChanged; /*感光检测*/
    }u;

}cameraMsg_t;

STATIC char *cameraMainName = "vsot.cameraMain";
STATIC bool_t gCameraMainInitialized = FALSE;
STATIC ulist_t *gCameraCbRegistryList = NULL;
STATIC MSG_Q_ID gCameraMsgQ = NULL;
STATIC int32_t gDetectionLightStatus = -1;
STATIC vSotCameraLightSensorTimeSetCb gCameraLightSensorTimeSetCb = NULL;

char *cameraOutputModeEventToString(outputTriggerMode_e outputMode)
{
    switch(outputMode)
    {
        case OUTPUT_TRIGGER_BY_SMS:
        {
            return "SMS";
        }
        case OUTPUT_TRIGGER_BY_DTMF:
        {            
            return "DTMF";
        }
        case OUTPUT_TRIGGER_BY_URI:
        {
            return "URL";
        }
        case OUTPUT_TRIGGER_BY_INPUT:
        {
            return "INPUT";
        }
        case OUTPUT_TRIGGER_BY_CALL:
        {
            return "CALL";
        }
        case OUTPUT_TRIGGER_BY_ATE:
        {
            return "ATE";
        }
        case OUTPUT_TRIGGER_BY_DSSKEY:
        {
            return "DSSKEY";
        }
        case OUTPUT_TRIGGER_BY_EGS:
        {
            return "EGS";
        }

        default:
            vSotDebug(cameraMainName, "no such output type = [%d]\n", outputMode);
            return "";
    }
}


bool_t cameraIsLocalIpc()
{
    if (imCameraMode() && CAMERA_LOCAL==imCameraGetCameraType(0))
    {
        return TRUE;
    }
    return FALSE;
}

status_t faceSettingValueSet(int32_t devId, faceSettingConfig_t *param)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);

    if (moduleParam && moduleParam->onFaceConfigSetCb)
    {
        return moduleParam->onFaceConfigSetCb(param);
    }

    return OK;
}

status_t cameraWhiteBanInternalSet(int32_t devId, int32_t mode)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);

    if (moduleParam && moduleParam->onCameraWhiteBalanceModeSet)
    {
        return moduleParam->onCameraWhiteBalanceModeSet(mode);
    }

    return OK;
}

status_t cameraExposureInternalSet(int32_t devId, int32_t mode, int32_t time,int32_t gain)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);

    if (moduleParam && moduleParam->onCameraExposureModeSet)
    {
        return moduleParam->onCameraExposureModeSet(mode, time, gain);
    }

    return OK;
}

status_t cameraBrightnessInternalSet(int32_t devId, int32_t BrightnessValue)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraBrightnessModeSet)
    {
        return moduleParam->onCameraBrightnessModeSet(BrightnessValue);
    }

    return OK;
}

status_t cameraBrightnessConfigChangedProcess(int32_t devId, int32_t mode, int32_t BrightnessValue)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraBrightnessConfigSet)
    {
        return moduleParam->onCameraBrightnessConfigSet(mode, BrightnessValue);
    }

    return OK;
}

status_t cameraHdrEnableInternalSet(int32_t devId, int32_t hdrEnable)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraHdrEnableSet)
    {
        return moduleParam->onCameraHdrEnableSet(hdrEnable);
    }
    return OK;
}

status_t cameraLdcEnableInternalSet(int32_t devId, int32_t ldcEnable)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraLdcEnableSet)
    {
        return moduleParam->onCameraLdcEnableSet(ldcEnable);
    }
    return OK;
}

status_t cameraContrastInternalSet(int32_t devId, int32_t mode, int32_t ContrastValue)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraContrastModeSet)
    {
        return moduleParam->onCameraContrastModeSet(mode, ContrastValue);
    }

    return OK;
}

status_t cameraSaturationInternalSet(int32_t devId, int32_t mode, int32_t SaturationValue)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraSaturationModeSet)
    {
        return moduleParam->onCameraSaturationModeSet(mode, SaturationValue);
    }

    return OK;
}

status_t cameraSharpnessInternalSet(int32_t devId, int32_t mode, int32_t SharpnessValue)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraSharpnessModeSet)
    {
        return moduleParam->onCameraSharpnessModeSet(mode, SharpnessValue);
    }

    return OK;

}

status_t cameraMirrorAndRotateInternalSet(int32_t devId, int32_t MirrorValue, int32_t RotateValue)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraMirrorAndRotateModeSet)
    {
        return moduleParam->onCameraMirrorAndRotateModeSet(MirrorValue, RotateValue);
    }

    return OK;
}

status_t cameraIrcutInternalSet(int32_t devId, int32_t ircutMode)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraIrcutModeSet)
    {
        return moduleParam->onCameraIrcutModeSet(ircutMode);
    }

    return OK;
}

status_t cameraFillLightStateSet(int32_t devId, int32_t state)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraFillLightStateSet)
    {
        return moduleParam->onCameraFillLightStateSet(state);
    }

    return OK;
}

status_t cameraWideDynamicInternalSet(int32_t devId, int32_t dayMode, int32_t wdMode)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraWideDynamicModeSet)
    {
        return moduleParam->onCameraWideDynamicModeSet(dayMode, wdMode);
    }

    return OK;
}

status_t cameraDaynightInternalSet(int32_t devId, int32_t dayMode, int32_t wdMode)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraDaynightModeSet)
    {
        return moduleParam->onCameraDaynightModeSet(dayMode, wdMode);
    }

    return OK;
}

status_t cameraWideRangeInternalSet(int32_t devId, int32_t mode, int32_t value)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraWideRangeSet)
    {
        return moduleParam->onCameraWideRangeSet(mode, value);
    }

    return OK;
}

status_t cameraOsdConfigSet(int32_t devId, OsdConfInfo_t *osdConf)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraOsdParamSetCb)
    {
        return moduleParam->onCameraOsdParamSetCb(osdConf);
    }

    return OK;
}

status_t cameraCapConfigSet(int32_t devId)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraCapParamSetCb)
    {
        return moduleParam->onCameraCapParamSetCb();
    }

    return OK;
}

status_t cameraVideostreamParamsSet(int32_t devId, int32_t chan, videoConfInfo_t *conf)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCamerastreamParamSetCb)
    {
        return moduleParam->onCamerastreamParamSetCb(chan, conf);
    }

    return OK;
}

int32_t cameraMaxChannelGet(int32_t devId)
{
    cameraCbRegistry_t *moduleParam = NULL;

    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraMaxChannelGetCb)
    {
        return moduleParam->onCameraMaxChannelGetCb();
    }

    return 0;
}

status_t cameraVideoRequestIFrame(int32_t devId, int32_t chan)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onVideoRequestIDRCb)
    {
        return moduleParam->onVideoRequestIDRCb(chan);
    }

    return ERROR;
}

status_t cameraH264StreamGetWithBlock(int32_t devId, int32_t chan, cameraH264StreamInfo_t *stream, int32_t index, int32_t handle)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraH264StreamWithBlockGetCb)
    {
        return moduleParam->onCameraH264StreamWithBlockGetCb(chan, stream, index, handle);
    }

    return ERROR;
}

int32_t cameraMjpegStreamGetWithBlock(int32_t devId, char *path, cameraH264StreamInfo_t *stream, int32_t handle)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraMjpegStreamGetCb)
    {
        return moduleParam->onCameraMjpegStreamGetCb(path, stream, handle);
    }

    return 0;
}

status_t cameraH264StreamGet(int32_t devId, int32_t chan, cameraH264StreamInfo_t *stream, int32_t index, int32_t handle)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraH264StreamGetCb)
    {
        return moduleParam->onCameraH264StreamGetCb(chan, stream, index, handle);
    }

    return ERROR;
}

status_t cameraVideoStreamRelease(int32_t devId, int32_t chan, int32_t index)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraStreamReleaseCb)
    {
        return moduleParam->onCameraStreamReleaseCb(chan, index);
    }

    return ERROR;
}

status_t cameraVideoStart(int32_t devId, int32_t chan, videoConfInfo_t *conf, imVideoSource_e source)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraVideoStartCb)
    {
        return moduleParam->onCameraVideoStartCb(chan, conf, source);
    }

    return ERROR;
}

status_t cameraVideoStop(int32_t devId, int32_t chan, int32_t handle)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraVideoStopCb)
    {
        return moduleParam->onCameraVideoStopCb(chan, handle);
    }
    
    return ERROR;
}

status_t cameraDefaultVideoCapabilityGet(int32_t devId, int32_t chan, videoConfInfo_t *conf)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onDefaultVideoCapabilityGetCb)
    {
        return moduleParam->onDefaultVideoCapabilityGetCb(chan, conf);
    }
    
    return ERROR;
}

int32_t cameraAvailableChannelGet(int32_t devId)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraAvailableChannelGetCb)
    {
        return moduleParam->onCameraAvailableChannelGetCb();
    }
    
    return -1;
}

status_t cameraVideoStreamConfigOptionGet(int32_t devId, int32_t chan, cameraStreamConfigOptions_t *param)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraStreamOptionGetCb)
    {
        return moduleParam->onCameraStreamOptionGetCb(chan, param);
    }
    
    return ERROR;
}


status_t cameraCaptureDataSaveLocalProcess(int32_t devId, char *buffer, int32_t totalLen, char *fileName)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraCaptureDataSaveLocalCb)
    {
        return moduleParam->onCameraCaptureDataSaveLocalCb(buffer, totalLen, fileName);
    }

    vSotWarn(cameraMainName, "%s: The current device does not support saving snaps locally", __FUNCTION__);
    return ERROR;
}

mmVideoResolution_e cameraVideoResolutionValueGetByIndex(int32_t devId, int32_t chan, int32_t resoIndex)
{
    cameraStreamConfigOptions_t streamOptions;

    memset(&streamOptions, 0, sizeof(streamOptions));
    if (OK == cameraVideoStreamConfigOptionGet(devId, chan, &streamOptions))
    {
        int32_t index = 0;
        int32_t size = 0;

        size = streamOptions.u.h264Opt.sizeResolution;
 
        if (resoIndex>=0 && resoIndex<size)
        {
            return streamOptions.u.h264Opt.resolutions[resoIndex];
        }
        else
        {
            return MM_VIDEO_RESOLUTION_CIF;
        }
    }
    else
    {
        return MM_VIDEO_RESOLUTION_CIF;
    }
}

status_t cameraLightSensorTimeSet(int32_t time)
{
    if (gCameraLightSensorTimeSetCb)
    {
        return gCameraLightSensorTimeSetCb(time);
    }
    
    return ERROR;
}

/**
 * @brief 检查指定视频通道是否有活跃的流
 * @param devId 设备 ID
 * @param chan 通道号 (0=主码流，1=子码流)
 * @return TRUE - 有活跃流；FALSE - 无活跃流
 */
bool_t cameraVideoStreamHasActive(int32_t devId, int32_t chan)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraVideoStreamHasActiveCb)
    {
        return moduleParam->onCameraVideoStreamHasActiveCb(chan);
    }
    
    return FALSE;
}

status_t cameraLightSensorTimeSetCbRegister(vSotCameraLightSensorTimeSetCb cb)
{
    gCameraLightSensorTimeSetCb = cb;
    return OK;
}

int32_t cameraDevCbRegister(cameraCbRegistry_t *camCbRegistry)
{
    cameraCbRegistry_t *moduleParam = NULL;

    if (NULL == camCbRegistry )
    {
        logInfo(cameraMainName, "%s: failed: registry is NULL pointer!", __FUNCTION__);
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
    
    memcpy(moduleParam, camCbRegistry, sizeof(cameraCbRegistry_t));

    return uListAppend(gCameraCbRegistryList, (addr_t)moduleParam) - 1;

}
status_t cameraVideoChanGetWithSize(int32_t devId, videoConfInfo_t *param)
{
    cameraCbRegistry_t *moduleParam = NULL;
    
    moduleParam = (cameraCbRegistry_t *)uListGet(gCameraCbRegistryList, devId);
    if (moduleParam && moduleParam->onCameraVideoChanGetWithSizeCb)
    {
        return moduleParam->onCameraVideoChanGetWithSizeCb(param);
    }
    
    return ERROR;
}
/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
status_t cameraMsgSend(cameraMsg_t *msg)
{
    if (!gCameraMsgQ)
    {
        vSotWarn(cameraMainName, "msgQ is Null.\n");
        return ERROR;
    }

    return msgQSend(gCameraMsgQ, (char *)msg, sizeof(cameraMsg_t), NO_WAIT, MSG_PRI_NORMAL);
}

STATIC char *cameraEventToString(cameraEventType_e event)
{
    switch(event)
    {
        case CAMERA_EVENT_IRCUT_DAYNIGHT:  return "ircut daynight";
        case CAMERA_CAPTURE_EVENT_INPUT:   return "cameracapture by input";
        case CAMERA_CAPTURE_EVENT_CALL:    return "cameracapture by call state";
        case CAMERA_EVENT_DETECTION_LIGHT: return "detection light";
        case CAMERA_CAPTURE_EVENT_VMD:     return "cameracapture by vmd";
        case CAMERA_CAPTURE_EVENT_RELAY:   return "cameracapture by relay";
        case CAMERA_CAPTURE_EVENT_KEYWORD: return "cameracapture by keyword";
        default:  return "invalid event";
    }
}

STATIC int32_t cameraCaptureCallStateChangedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    cameraMsg_t msg;
    cameraCallInfo_t *info = NULL;

    info = (cameraCallInfo_t *)eventParam;
    if (NULL == info)
    {
        vSotWarn(cameraMainName, "param invalid\n");
        return -1;
    }

    if (TRUE != cameraConfigGetCaptureCallEnable())
    {
        vSotDebug(cameraMainName, "%s call triger not enable", __FUNCTION__);
        return 0;
    }
    
    memset(&msg, 0, sizeof(cameraMsg_t));
    msg.event = CAMERA_CAPTURE_EVENT_CALL;
    msg.u.callChanged.state = info->changedState;
    msg.u.callChanged.chan = info->changedChan;
    
    cameraMsgSend(&msg);

    return 0;

}

STATIC int32_t cameraCaptureTriggerByRelayProcessCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    cameraMsg_t msg;
    imOutputRaiseInfo_t *info = NULL;

    info = (imOutputRaiseInfo_t *)eventParam;
    if (NULL == info)
    {
	return -1;
    }

    if (info->trigger != 1)
    {        
        vSotWarn(cameraMainName, "trigger=[%d] error\n", info->trigger);
        return -1;
    }

    if (0>=info->index || info->index>outputConfigGetOutputNums())
    {
        vSotWarn(cameraMainName, "index=[%d] error\n", info->index);
        return -1;
    }
	
    if (TRUE != cameraConfigGetCaptureByRelayEnable())
    {
	vSotDebug(cameraMainName, "%s relay triger not enable", __FUNCTION__);
	return 0;
    }

    memset(&msg, 0, sizeof(cameraMsg_t));
    msg.event = CAMERA_CAPTURE_EVENT_RELAY;
    msg.u.relayChanged.relayIndex = info->index;
    sprintf (msg.u.relayChanged.name, "relay%d:%s", info->index ,cameraOutputModeEventToString(info->mode));

    cameraMsgSend(&msg);

    return 0;
    
}

STATIC int32_t cameraCaptureTriggerByInputProcessCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    cameraMsg_t msg;
    cameraInputInfo_t *info = NULL;

    info = (cameraInputInfo_t *)eventParam;
    if (NULL == info)
    {
        return -1;
    }

    if (0 == info->trigger)
    {
        vSotDebug(cameraMainName, "%s input reset", __FUNCTION__);
        return 0;
    }

    if (TRUE != cameraConfigGetCaptureByInputEnable())
    {
        vSotDebug(cameraMainName, "%s input triger not enable", __FUNCTION__);
        return 0;
    }
    
    memset(&msg, 0, sizeof(cameraMsg_t));
    msg.event = CAMERA_CAPTURE_EVENT_INPUT;
    msg.u.inputChanged.index = info->index;
    msg.u.inputChanged.state = info->trigger;

    cameraMsgSend(&msg);

    return 0;

}

STATIC int32_t cameraCaptureTriggerByVmdProcessCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    cameraMsg_t msg;
    int32_t on;

    if(NULL == eventParam)
    {
        vSotDebug(cameraMainName, "%s eventParam is NULL\n", __FUNCTION__);
        return ERROR;
    }

    on = *eventParam;
    if (on)
    {
        memset(&msg, 0, sizeof(cameraMsg_t));
        msg.event = CAMERA_CAPTURE_EVENT_VMD;

        cameraMsgSend(&msg);
    }

    return 0;

}

STATIC int32_t cameraCaptureTriggerByKeywordProcessCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    cameraMsg_t msg;

    if(NULL == eventParam)
    {
        vSotDebug(cameraMainName, "%s eventParam is NULL\n", __FUNCTION__);
        return ERROR;
    }

    if (TRUE != cameraConfigGetCaptureByKeywordEnable())
    {
        vSotDebug(cameraMainName, "%s keyword trigger not enable", __FUNCTION__);
        return 0;
    }

    memset(&msg, 0, sizeof(cameraMsg_t));
    msg.event = CAMERA_CAPTURE_EVENT_KEYWORD;

    cameraMsgSend(&msg);

    return 0;
}

STATIC int32_t cameraCaptureTriggerByHumanoidProcessCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    cameraMsg_t msg;

    if(NULL == eventParam)
    {
        vSotDebug(cameraMainName, "%s eventParam is NULL\n", __FUNCTION__);
        return ERROR;
    }

    if (TRUE != cameraConfigGetCaptureByHumanoidEnable())
    {
        vSotDebug(cameraMainName, "%s humanoid trigger not enable", __FUNCTION__);
        return 0;
    }

    memset(&msg, 0, sizeof(cameraMsg_t));
    msg.event = CAMERA_CAPTURE_EVENT_HUMANOID;
    cameraMsgSend(&msg);

    return 0;
}

STATIC int32_t cameraIrCutDaynightCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    cameraMsg_t msg;

    if (NULL == eventParam)
    {
        vSotWarn(cameraMainName, "param invalid\n");
        return -1;
    }

    memset(&msg, 0, sizeof(cameraMsg_t));
    msg.event = CAMERA_EVENT_IRCUT_DAYNIGHT;
    msg.u.ircutChanged.state = *eventParam;

    cameraMsgSend(&msg);

    vSotDebug(cameraMainName, "state=[%d].\n", *eventParam);

    return 0;

}

STATIC int32_t cameraDetectionLightChangedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    cameraMsg_t msg;

    if (NULL == eventParam)
    {
        vSotDebug(cameraMainName, "param invalid\n");
        return -1;
    }

    // T121332 vsot 读取到重复状态后跳过
    // if (gDetectionLightStatus == *eventParam)
    // {
    //     vSotDebug(cameraMainName, "already state=[%d], not process\n", *eventParam);
    //     return 0;
    // }

    memset(&msg, 0, sizeof(cameraMsg_t));
    msg.event = CAMERA_EVENT_DETECTION_LIGHT;
    msg.u.detectionChanged.state = *eventParam;

    cameraMsgSend(&msg);

    vSotDebug(cameraMainName, "state=[%d].\n", *eventParam);

    return 0;

}



STATIC status_t cameraDetectionLightChangedProcess(int32_t state)
{
    int32_t devId = 0;

    vSotDebug(cameraMainName, "state=[%d]\n", state);

    if (0==state) /*白天*/
    {
        /*如果ir-cut是自动模式，关IR-CUR*/
        if (IM_VIDEO_IRCUT_STATE_SYNC == imCameraGetIrcutMode(devId))
        {
            cameraIrcutInternalSet(devId, 1);
        }
        
        /*设置补光灯的状态*/
        if (2 == imCameraGetFillLightMode(devId))
        {
            cameraFillLightStateSet(devId, 0);
        }
        

        /*设置昼夜状态为白天*/
        if (2 == imCameraGetDayNightMode(devId))
        {
            cameraDaynightInternalSet(devId, IM_DAY_NIGHT_STATUS_DAY, 0);
        }
    }
    else
    {
        /*如果ir-cut是自动模式，开IR-CUR*/
        if (IM_VIDEO_IRCUT_STATE_SYNC == imCameraGetIrcutMode(devId))
        {
            cameraIrcutInternalSet(devId, 0);
        }

        if (2 == imCameraGetFillLightMode(devId))
        {
            /*设置补光灯的状态*/
            cameraFillLightStateSet(devId, 1);
        }
        
        /*设置昼夜状态为夜晚*/
        if (2 == imCameraGetDayNightMode(devId))
        {
            cameraDaynightInternalSet(devId, IM_DAY_NIGHT_STATUS_NIGHT, 0);
        }
    }

    gDetectionLightStatus = state;

    return OK;
    
}

STATIC status_t cameraIrcutRequestProcess(int32_t devId, int32_t status)
{
    cameraIrcutInternalSet(devId, status);
}


status_t cameraIrcutConfigChangedProcess(int32_t devId, cameraIrcutStatus_e mode)
{
    if (IM_VIDEO_IRCUT_STATE_SYNC != mode)
    {
        cameraIrcutInternalSet(devId, mode);
    }
    else
    {
        if (-1 != gDetectionLightStatus)
        {
            if (0 == gDetectionLightStatus)/*白天*/
            {
                cameraIrcutInternalSet(devId, 1);
            }
            else
            {
                cameraIrcutInternalSet(devId, 0);
            }
        }
        else
        {
            vSotInfo(cameraMainName, "ircut Can't auto set \n");
        }
    }

    return OK;
    
}

status_t cameraDayNightModeConfigChangedProcess(int32_t devId, cameraDayNightMode_e mode)
{
    int32_t fillLightState = 0;

    if (IM_DAY_NIGHT_MODE_DAY == mode) /*白天*/
    { 
        cameraDaynightInternalSet(devId, IM_DAY_NIGHT_STATUS_DAY, 0);
        cameraFillLightStateSet(devId, IM_DAY_NIGHT_STATUS_DAY);
        cameraIrcutInternalSet(devId, 1);
    }
    else if (IM_DAY_NIGHT_MODE_NIGHT == mode)
    {
        cameraDaynightInternalSet(devId, IM_DAY_NIGHT_STATUS_NIGHT, 0);
        cameraFillLightStateSet(devId, IM_DAY_NIGHT_STATUS_NIGHT);
        cameraIrcutInternalSet(devId, 0);
    }
    else
    {
        /*说明有感光处理, 用感光的更新一下*/
        if (-1 != gDetectionLightStatus)
        {
            if (0 == gDetectionLightStatus)/*白天*/
            {
                cameraDaynightInternalSet(devId, IM_DAY_NIGHT_STATUS_DAY, 0);
                cameraFillLightStateSet(devId, IM_DAY_NIGHT_STATUS_DAY);
                cameraIrcutInternalSet(devId, 1);
            }
            else
            {
                cameraDaynightInternalSet(devId, IM_DAY_NIGHT_STATUS_NIGHT, 0);
                cameraFillLightStateSet(devId, IM_DAY_NIGHT_STATUS_NIGHT);
                cameraIrcutInternalSet(devId, 0);
            }
        }
        else
        {
            vSotInfo(cameraMainName, "dayNight Can't auto set \n");
        }
    }

    return OK;
}

status_t cameraFillLightConfigChangedProcess(int32_t devId, int32_t mode)
{
    if (2 != mode)
    {
        cameraFillLightStateSet(devId, mode);
    }
    else
    {
        if (-1 != gDetectionLightStatus)
        {
            if (0 == gDetectionLightStatus)/*白天*/
            {
                cameraFillLightStateSet(devId, 0);
            }
            else
            {
                cameraFillLightStateSet(devId, 1);
            }
        }
        else
        {
            vSotInfo(cameraMainName, "filLight Can't auto set \n");
        }
    }

    return OK;
}



STATIC void cameraTaskCenter()
{
    cameraMsg_t msg;

    while (TRUE)
    {
        memset(&msg, 0, sizeof(cameraMsg_t));

        msgQReceive(gCameraMsgQ, (char *)&msg, sizeof(cameraMsg_t), WAIT_FOREVER);

        vSotDebug(cameraMainName, "receive msg type=[%s]\n", cameraEventToString(msg.event));

        if (CAMERA_EVENT_IRCUT_DAYNIGHT == msg.event)
        {
            cameraIrcutRequestProcess(0, msg.u.ircutChanged.state);
        }
        else if (CAMERA_CAPTURE_EVENT_RELAY == msg.event)
        {
            cameraCaptureTriggerByRelayProcess(msg.u.relayChanged.relayIndex, msg.u.relayChanged.name);
        }
        else if (CAMERA_CAPTURE_EVENT_INPUT == msg.event)
        {
            cameraCaptureTriggerByInputProcess(msg.u.inputChanged.index);
        }
        else if (CAMERA_CAPTURE_EVENT_CALL == msg.event)
        {
            cameraCaptureTriggerByCallProcess(msg.u.callChanged.state, msg.u.callChanged.chan);
        }
        else if (CAMERA_CAPTURE_EVENT_VMD == msg.event)
        {
            cameraCaptureTriggerByVmdProcess();
        }
        else if (CAMERA_CAPTURE_EVENT_KEYWORD == msg.event)
        {
            cameraCaptureTriggerByKeywordProcess();
        }
        else if (CAMERA_CAPTURE_EVENT_HUMANOID == msg.event)
        {
            cameraCaptureTriggerByHumanoidProcess();
        }
        else if (CAMERA_EVENT_DETECTION_LIGHT == msg.event)
        {
            cameraDetectionLightChangedProcess(msg.u.detectionChanged.state);
        }
        else
        {
            vSotInfo(cameraMainName, "event error");
        }

    }
}

 status_t cameraModuleInit()
{
    int32_t cameraNums = 0;
    onvifVideoInfoRegister_t info;
    rtspVideoInfoRegister_t rtspInfo = {0};

    if (TRUE == gCameraMainInitialized)
    {
        vSotDebug(cameraMainName, "cameraMain already init!\n");
        return OK;
    }

    cameraNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CAMERA_NUMS);
    if (0 > cameraNums)
    {
        vSotInfo(cameraMainName, "camera number get error!\n");
        return OK;
    }
    else if (0 == cameraNums)
    {
        vSotInfo(cameraMainName, "no camera !\n");
        return OK;
    }
    else if (CAMERA_NUMS_MAX < cameraNums)
    {
        vSotInfo(cameraMainName, "camera number too much!, [%d]\n", cameraNums);
        cameraNums = CAMERA_NUMS_MAX;
    }
    else
    {
        /*do nothing*/
    }

    cameraConfigModuleInit(cameraNums);

    if (imCameraMode())/*接的ipcamera外设*/
    {
        #ifdef __IPC_SUPPORT__
        ipcLocalInit();
        #endif
    }
    else
    {
        //vRtspServerModuleInit();
    }

    webModuleInitRegister(cameraWebInit);/*mmiModuleInit 调用要在 cameraModuleInit 之后*/
    
    gCameraMsgQ = msgQCreate(CAMERA_MSG_NUM_MAX, sizeof(cameraMsg_t), MSG_Q_FIFO);
    taskSpawn(CAMERA_TASK_NAME, CAMERA_TASK_PRIORITY, 0, CAMERA_TASK_STACK_SIZE, (FUNCPTR)cameraTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    /*外部通知切换 IR-CUT*/
    uEventCare(IM_VIDEO_IRCUT_DAYNIGHT_STATE, (EVENTPROCESS)cameraIrCutDaynightCb, NULL);
    uEventCare("IM_EVENT_CALL_CHANGED", (EVENTPROCESS)cameraCaptureCallStateChangedCb, NULL);
    uEventCare("IM_SECURITY_INPUT_TRIGGER", (EVENTPROCESS)cameraCaptureTriggerByInputProcessCb, NULL);
    uEventCare("IM_SECURITY_VMD_TRIGGER", (EVENTPROCESS)cameraCaptureTriggerByVmdProcessCb, NULL);
    uEventCare(IM_DEVICE_KEYWORD_STATE, (EVENTPROCESS)cameraCaptureTriggerByKeywordProcessCb, NULL);
    uEventCare(IM_SECURITY_PERSON_DETECT_TRIGGER, (EVENTPROCESS)cameraCaptureTriggerByHumanoidProcessCb, NULL);
    uEventCare("IM_EVENT_DETECTION_LIGHT_CHANGED", (EVENTPROCESS)cameraDetectionLightChangedCb, NULL);
    uEventCare("IM_SECURITY_OUTPUT_TRIGGER", (EVENTPROCESS)cameraCaptureTriggerByRelayProcessCb, NULL);

    mtAddHttpGetFunc(NULL,"/cgi-bin/cameraPhoto",(FUNCPTR)cameraPhotoHttpExport,MT_HTTP_POST_ASYNC);
    imPushXmlMjpegGetRegister(cameraCaptureTriggerWithData);
    imAppAgingTestCameraRegister(cameraVideoCatchStart, cameraVideoCatchStop);
#ifdef __EGS_SUPPORT__
    egsSnapshotCallbackRegister(cameraCaptureSnapshotProcess);
#endif
    gCameraMainInitialized = TRUE;

    memset(&info, 0, sizeof(onvifVideoInfoRegister_t));
    info.onvifVideoStreamCodecGetCb  = imVideoStreamCodecGet;
    info.onvifVideoStreamResolutionGetCb = imVideoStreamResolutionGet;
    info.onvifConvertResolutionToVsizeCb = cameraConvertResolutionToVsize;
    info.onvifGetH264LevelByVideoResolutionCb = cameraGetH264LevelByVideoResolution;
    info.onvifVideoStreamFrameRateGetCb = imVideoStreamFrameRateGet;
    info.onVifVideoStreamBitrateGetCb = imVideoStreamBitrateGet;
    info.onvifVideoStreamIFrameIntervalGetCb = imVideoStreamIFrameIntervalGet;
    info.onvifVideoStreamProfileGetCb = imVideoStreamProfileGet;
    info.onvifH264ProfileLevelGetCb = onvifH264ProfileLevelGetByCameraConfig;
    info.onvifVideoStreamConfigOptionGetCb = cameraVideoStreamConfigOptionGet;
    onvifInfoRegisterCb(&info);

    memset(&rtspInfo, 0, sizeof(rtspVideoInfoRegister_t));
    rtspInfo.rtspVideoStreamCodecGetCb  = imVideoStreamCodecGet;
    rtspInfo.rtspVideoStreamResolutionGetCb = imVideoStreamResolutionGet;
    rtspInfo.rtspConvertResolutionToVsizeCb = cameraConvertResolutionToVsize;
    rtspInfo.rtspGetH264LevelByVideoResolutionCb = cameraGetH264LevelByVideoResolution;
    rtspInfo.rtspVideoStreamFrameRateGetCb = imVideoStreamFrameRateGet;
    rtspInfo.rtspVideoStreamBitrateGetCb = imVideoStreamBitrateGet;
    rtspInfo.rtspVideoStreamIFrameIntervalGetCb = imVideoStreamIFrameIntervalGet;
    rtspInfo.rtspVideoStreamProfileGetCb = imVideoStreamProfileGet;
    rtspInfo.rtspH264ProfileLevelGetCb = onvifH264ProfileLevelGetByCameraConfig;
    rtspInfo.rtspVideoStreamConfigOptionGetCb = cameraVideoStreamConfigOptionGet;
    rtspInfo.rtspGetCameraTypeCb = imCameraGetCameraType;
    rtspInfo.rtspVideoRequestKeyframeCb = cameraVideoRequestIFrame;
    rtspVideoInfoRegisterCb(&rtspInfo);

    vSotDebug(cameraMainName, "cameraMain init finished! cameraNums=[%d]!\n", cameraNums);

    return OK;

}

 /**
  * @brief cameraMain模块的取消初始化函数
  * @param void
  * @param OK/ERROR
  */
 status_t cameraModuleUnInit()
{
    if (FALSE == gCameraMainInitialized)
    {
        vSotDebug(cameraMainName, "cameraMain already uninit!\n");
        return OK;
    }

    cameraConfigModuleUninit();
    
    gCameraMainInitialized = FALSE;
    vSotDebug(cameraMainName, "cameraMain uninit finished!\n");

    return OK;
}

