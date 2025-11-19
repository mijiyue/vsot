#include <string.h>
#include <stdio.h>

#include "logApi.h"
#include "configItemDefine.h"
#include "vRtspClient.h"
#include "liveRtspClient.h"
#include "LiveStreamApi.h"

typedef enum
{
    RTSP_CLIENT_WORK_MODE_INVILD = -1,
    RTSP_CLIENT_WORK_MODE_UDP = 0,
    RTSP_CLIENT_WORK_MODE_TCP = 1,
    RTSP_CLIENT_WORK_MODE_MAX,
}rtspClientWorkMode_e;

STATIC const char *rtspClientLogTag = "rtsp.client";
STATIC RtpH264DataStreamReceiveCb gReceiveCb = NULL;
STATIC RtpH264DataStreamCloseCb gCloseCb = NULL;
STATIC rtspClientWorkMode_e gRtspClientWorkMode = RTSP_CLIENT_WORK_MODE_INVILD;

STATIC void vRtspClientDataStreamReceiveCb(uint32_t flag, const liveRtspDataStream_t* dataStream)
{
    if (NULL == dataStream || NULL == dataStream->data)
    {
        return;
    }

    if (gReceiveCb)
    {
        gReceiveCb(flag, (const vRtspH264DataStream_t*)dataStream);
    }
    else
    {
        logError(rtspClientLogTag, "%s: param error!\n",  __FUNCTION__);
    }
}

STATIC void vRtspClientDataStreamCloseCb(uint32_t flag)
{
    if (gCloseCb)
    {
        gCloseCb(flag);
    }
    else
    {
        logError(rtspClientLogTag, "%s: param error!\n",  __FUNCTION__);
    }
}

status_t vRtspClientDataStreamCbRegister(RtpH264DataStreamReceiveCb receiveCb, RtpH264DataStreamCloseCb closeCb)
{
    if (NULL == receiveCb)
    {
        logError(rtspClientLogTag, "%s: param error!\n",  __FUNCTION__);
        return ERROR;
    }

    gReceiveCb = receiveCb;
    gCloseCb = closeCb;
    
    logInfo(rtspClientLogTag, "%s: init register!\n",  __FUNCTION__);
    return OK;
}

STATIC int32_t vRtspClientGetRtspClientWorkMode()
{
    int32_t rtspClientWorkMode = 0;

    if (RTSP_CLIENT_WORK_MODE_INVILD < gRtspClientWorkMode && gRtspClientWorkMode < RTSP_CLIENT_WORK_MODE_MAX)
    {
        return gRtspClientWorkMode;
    }

    rtspClientWorkMode = configItemValueGetInteger(RTSP_CONFIG_MODULE, "", RTSP_CLIENT_WORK_MODE);

    return rtspClientWorkMode;
}

uint32_t vRtspClientCreate(const char* url)
{
    uint32_t ret = 0;
    liveRtspDataStreamCb_t dataStreamCb = {0};
    liveStreamClientParam_t liveStreamClientCb;
    if (NULL == url || 0 == strlen(url))
    {
        logError(rtspClientLogTag, "%s: param error!\n",  __FUNCTION__);
        return ret;
    }

    memset(&liveStreamClientCb, 0, sizeof(liveStreamClientParam_t));
    liveStreamClientCb.getRtspClientWorkMode = vRtspClientGetRtspClientWorkMode;
    liveStreamClientCallBackRegister(&liveStreamClientCb);

    dataStreamCb.receiveCb = vRtspClientDataStreamReceiveCb;
    dataStreamCb.closeCb = vRtspClientDataStreamCloseCb;
    ret = liveRtspClientCreate(url, &dataStreamCb);
    if (ret > 0)
    {
        logInfo(rtspClientLogTag, "%s: created successfully!\n",  __FUNCTION__);
    }
    else
    {
        logError(rtspClientLogTag, "%s: created unsuccessfully!\n",  __FUNCTION__);
    }

    if (0 == uStrTailCaseCmp(url, ";udp"))
    {
        gRtspClientWorkMode = RTSP_CLIENT_WORK_MODE_UDP;
    }
    else if (0 == uStrTailCaseCmp(url, ";tcp"))
    {
        gRtspClientWorkMode = RTSP_CLIENT_WORK_MODE_TCP;
    }
    else
    {
        gRtspClientWorkMode = RTSP_CLIENT_WORK_MODE_INVILD;
    }

    return ret;
}

void vRtspClientShutDown(uint32_t flag)
{
    
    if (0 == flag)
    {
        logError(rtspClientLogTag, "%s: param error!\n",  __FUNCTION__);
        return;
    }

    gRtspClientWorkMode = RTSP_CLIENT_WORK_MODE_INVILD;
    liveRtspClientShutDown(flag);
    logInfo(rtspClientLogTag, "%s: shutdown successfully!\n",  __FUNCTION__);
}

void vRtspClientPause(uint32_t flag)
{
    if (0 == flag)
    {
        logError(rtspClientLogTag, "%s: param error!\n",  __FUNCTION__);
        return;
    }

    liveRtspClientPause(flag);
    logInfo(rtspClientLogTag, "%s: Pause successfully!\n",  __FUNCTION__);
}

void vRtspClientContinuePlay(uint32_t flag)
{
    if (0 == flag)
    {
        logError(rtspClientLogTag, "%s: param error!\n",  __FUNCTION__);
    }

    liveRtspClientContinuePlay(flag);
    logInfo(rtspClientLogTag, "%s: ContinuePlay successfully!\n",  __FUNCTION__);
}


