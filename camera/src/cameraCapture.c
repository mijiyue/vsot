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

STATIC status_t cameraCaptureDataUploadProcess(char *buffer, int32_t totalLen)
{
    char *serverUrl = NULL;
    char *username = NULL;
    char *password = NULL;
    int32_t serverFd = 0;
    int32_t len = 0;
    
    serverUrl = cameraConfigGetSnapshotUrl(NULL, 0);
    username = cameraConfigGetSnapshotPassword(NULL, 0);
    password = cameraConfigGetSnapshotUsername(NULL, 0);
    serverFd = curlClientWriteOpen(serverUrl, 10, username, password, NULL, NULL, NULL);
    if (serverFd < 0)
    {
        vSotInfo(cameraCaptureName, "%s: serverFd error.", __FUNCTION__);
        return ERROR;
    }

    len = uSocketSafeWriteData(serverFd, buffer, totalLen);
    close(serverFd);

    vSotInfo(cameraCaptureName, "%s: need len=[%d], sendlen=[%d].", __FUNCTION__, totalLen, len);

    return OK;
    
}

STATIC status_t cameraCaptureTriggerProcess(captureTriggerMode_e mode)
{
    int32_t totalLen = 0;
    char *data = NULL;

    vSotInfo(cameraCaptureName, "%s start.\n", __FUNCTION__);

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

    cameraCaptureDataUploadProcess(data, totalLen);

    cameraVideoStreamRelease(0, 2, 0);
    cameraVideoStop(0, 2, 0);
    
    return OK;

}

status_t cameraCaptureTriggerByInputProcess(int32_t inputIndex)
{
    char inputStr[16];

    memset(&inputStr, 0, sizeof(inputStr));
    snprintf(inputStr, sizeof(inputStr), "input%d", inputIndex);
    if (TRUE==cameraConfigCheckCaptureByInput(inputStr))
    {
        return cameraCaptureTriggerProcess(CAPTURE_TRIGGER_BY_INPUT);
    }
    
    return OK;
}

status_t cameraCaptureTriggerByCallProcess(cfmCallState_e state)
{
    char *strState = NULL;

    strState = uMapStringById(cameraCaptureCallStateMap2String, state);
    if (TRUE==cameraConfigCheckCaptureCallState(strState))
    {
        return cameraCaptureTriggerProcess(CAPTURE_TRIGGER_BY_CALL);
    }
    
    return OK;
}

