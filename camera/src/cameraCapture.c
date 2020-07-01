/**
 * @file CameraCapture.c
 * @brief vSot的图像抓拍模块处理函数
 * @author duanxu 2020-05-07
 */

#include "curl_client.h"
#include "cfmApi.h"
#include "coreBaseDefs.h"
#include "vSotConfigItem.h"
#include "uMap.h"
#include "vSotBaseDefs.h"

#include "cameraMain.h"
#include "cameraConfig.h"
#include "cameraApi.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>
#include <fcntl.h>

typedef struct
{
    char numer[64];

}captureCallInfo_t;

typedef struct
{
    char input[64];

}captureInputInfo_t;


typedef struct
{
    captureTriggerMode_e mode;   /*camera capture 触发类型*/

    union
    {
        captureInputInfo_t inputInfo;
        captureCallInfo_t callInfo;
    }u;

}cameraCaptureInfo_t;



STATIC char *cameraCaptureName = "vsot.cameraCapture";

STATIC uMapString_t cameraCaptureCallStateMap2String[] =
{
    {CALL_STATE_IDLE,         "IDLE"},
    {CALL_STATE_INCOMING,     "INCOMING"},
    {CALL_STATE_PREDIAL,      "DIALING"},
    {CALL_STATE_DIALING,      "DIALING"},
    {CALL_STATE_TRYING,       "TRYING"},
    {CALL_STATE_ALERTING,     "ALERTING"},
    {CALL_STATE_RING,         "RINGING"},
    {CALL_STATE_TALKING,      "TALKING"},
    {CALL_STATE_HOLDING,      "HOLDING"},
    {CALL_STATE_HELD,         "HELD"},
    {CALL_STATE_TRANSFERRING, "TRANSFERRING"},
    {CALL_STATE_ENDING,       "ENDING"},
    {-1, ""},
};

STATIC uMapString_t cameraCaptureModeMap2String[] =
{
    {CAPTURE_TRIGGER_BY_INPUT,    "input"},
    {CAPTURE_TRIGGER_BY_CALL,     "call"},
    {-1, ""}, 
};


STATIC status_t cameraCaptureDataUploadProcess(char *buffer, int32_t totalLen, char *fileName)
{
    char url[128];
    char *serverUrl = NULL;
    char *username = NULL;
    char *password = NULL;
    int32_t serverFd = 0;
    int32_t len = 0;
    
    serverUrl = cameraConfigGetSnapshotUrl(NULL, 0);
    username = cameraConfigGetSnapshotPassword(NULL, 0);
    password = cameraConfigGetSnapshotUsername(NULL, 0);

    memset(url, 0, sizeof(url));
    snprintf(url, sizeof(url), "%s/%s", serverUrl, fileName);

    #if 1
    serverFd = curlClientWriteOpen(url, 20, username, password, NULL, NULL, NULL);
    if (serverFd < 0)
    {
        vSotInfo(cameraCaptureName, "%s: serverFd error.", __FUNCTION__);
        return ERROR;
    }

    len = uSocketSafeWriteData(serverFd, buffer, totalLen);
    close(serverFd);
    #else
    serverFd = curlClientPostOpen(url, 20, username, password, NULL, NULL, NULL, buffer);
    if (serverFd < 0)
    {
        vSotInfo(cameraCaptureName, "%s: serverFd error.", __FUNCTION__);
        return ERROR;
    }
    else
    {
        close(serverFd);
    }
    #endif

    vSotInfo(cameraCaptureName, "%s: need len=[%d], sendlen=[%d].", __FUNCTION__, totalLen, len);

    return OK;
    
}

STATIC status_t cameraCaptureTriggerProcess(captureTriggerMode_e mode, cameraCaptureInfo_t *info)
{
    char number[64];
    int32_t totalLen = 0;
    char *data = NULL;
    char fileName[64];
    char timeStr[64];
    time_t now;
    struct tm tmNow;
    int32_t maxChan = 0, chan = 0;

    vSotInfo(cameraCaptureName, "%s start.\n", __FUNCTION__);

    if ((maxChan = cameraMaxChannelGet(0)) == 0)
    {
        vSotInfo(cameraCaptureName, "%s: get maxChan error.", __FUNCTION__);
        return ERROR;
    }
    chan = maxChan - 1;

    if (OK != cameraVideoStart(0, chan, NULL))
    {
        vSotInfo(cameraCaptureName, "%s: video start error.", __FUNCTION__);
        return ERROR;
    }
    
    totalLen = cameraMjpegStreamGetWithBlock(0, NULL, &data);
    if (0==totalLen || NULL==data)
    {
        vSotInfo(cameraCaptureName, "%s: video get error.", __FUNCTION__);
        return ERROR;
    }

    memset(number, 0, sizeof(number));
    switch(mode)
    {
        case CAPTURE_TRIGGER_BY_INPUT:
        {
            if (info)
            {
                uStrSafeCopy(number, sizeof(number), info->u.inputInfo.input);
            }

            break;
        }
        case CAPTURE_TRIGGER_BY_CALL:
        {
            if (info)
            {
                if (NULL != strstr(info->u.callInfo.numer, ":"))
                {
                    uStrReplaceKey(info->u.callInfo.numer, sizeof(info->u.callInfo.numer), ":", "_");
                }

                uStrSafeCopy(number, sizeof(number), info->u.callInfo.numer);
            }

            break;
        }
        default:
        {
            break;
        }
    }

    time(&now);
    localtime_r(&now, &tmNow);
    memset(&fileName, 0, sizeof(fileName));
    memset(&timeStr, 0, sizeof(timeStr));
    strftime(timeStr, sizeof(timeStr), "%Y%m%d%H%M%S", &tmNow);
    snprintf(fileName, sizeof(fileName), "%s_%s_%s.jpeg", uMapStringById(cameraCaptureModeMap2String, mode),timeStr, number);

    cameraCaptureDataUploadProcess(data, totalLen, fileName);

    cameraVideoStreamRelease(0, chan, 0);
    cameraVideoStop(0, chan, 0);
    
    return OK;

}

status_t cameraCaptureTriggerWithData(captureTriggerMode_e mode, int32_t chan, char **captureData)
{
    int32_t totalLen = 0;
    char *data = NULL;
    char *tempPtr = NULL;

    vSotInfo(cameraCaptureName, "%s start chan = %d.\n", __FUNCTION__, chan);

    if (OK != cameraVideoStart(0, 2, NULL))
    {
        vSotInfo(cameraCaptureName, "%s: video start error.", __FUNCTION__);
        return ERROR;
    }

    totalLen = cameraMjpegStreamGetWithBlock(0, NULL, &data);

    if (0==totalLen || NULL==data)
    {
        vSotInfo(cameraCaptureName, "%s: video get error.", __FUNCTION__);
        return ERROR;
    }

    tempPtr = uMalloc(totalLen);
    if (tempPtr)
    {
        memcpy(tempPtr, data, totalLen);
        *captureData = tempPtr;
    }

    cameraVideoStreamRelease(0, 2, 0);
    cameraVideoStop(0, 2, 0);

    return OK;

}


status_t cameraCaptureTriggerByInputProcess(int32_t inputIndex)
{
    char inputStr[16];
    cameraCaptureInfo_t info;

    memset(&inputStr, 0, sizeof(inputStr));
    snprintf(inputStr, sizeof(inputStr), "input%d", inputIndex);

    if (TRUE==cameraConfigCheckCaptureByInput(inputStr))
    {
        memset(&info, 0, sizeof(cameraCaptureInfo_t));
        info.mode = CAPTURE_TRIGGER_BY_INPUT;
        uStrSafeCopy(info.u.inputInfo.input, sizeof(info.u.inputInfo.input), inputStr);
        return cameraCaptureTriggerProcess(CAPTURE_TRIGGER_BY_INPUT, &info);
    }
    
    return OK;
}

status_t cameraCaptureTriggerByCallProcess(cfmCallState_e state, int32_t chan)
{
    char *strState = NULL;
    cfmCallInfo_t *cfmInfo = NULL;
    cameraCaptureInfo_t info;

    strState = uMapStringById(cameraCaptureCallStateMap2String, state);
    if (TRUE==cameraConfigCheckCaptureCallState(strState))
    {
        memset(&info, 0, sizeof(cameraCaptureInfo_t));
        getCallInfo(chan, &cfmInfo);
        if (cfmInfo)
        {
            uStrSafeCopy(info.u.callInfo.numer , sizeof(info.u.callInfo.numer), cfmInfo->remoteNumber);
        }
        info.mode = CAPTURE_TRIGGER_BY_CALL;
        return cameraCaptureTriggerProcess(CAPTURE_TRIGGER_BY_CALL, &info);
    }
    
    return OK;
}

