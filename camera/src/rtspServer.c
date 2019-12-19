/**
 * @brief rtsp server 功能实现
 * @file rtspServer.c
 * @author Candy 2019-08-28
 */

#include "cameraApi.h"
#include "logApi.h"
#include "coreBaseTypes.h"
#include "vSotBaseDefs.h"
#include "uMem.h"
#include "nmApi.h"
#include "uString.h"

#include "LiveStreamApi.h"
#include "liveRtspServer.h"

#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>

#define RTSP_FRAME_MAX 32*1024
#define RTSP_URL_LEN_MAX     128
#define RTSP_PROTOCOL        "rtsp://"
#define RTSP_URL_STREAM_TAIL "stream.live1"

STATIC const char *rtspServerLogTag = "rtsp.server";
STATIC char *gBuffer = NULL;
STATIC int32_t gOffset = 0;
STATIC int32_t gIndex = 0;
STATIC int32_t gBuffTotal = 0;
STATIC int32_t gChan = -1;

status_t imVideoRtspServerUrlGet(char *url, int32_t size, imVideoStreamID_e streamId)
{
    char strIp[IP_ADDRESS_LEN_MAX] = {'\0'};
    char serverUrl[RTSP_URL_LEN_MAX] = {'\0'};
    struct in_addr addr;

    if (NULL == url)
    {
        vSotWarn(rtspServerLogTag, "param error!\n");
        return ERROR;
    }
   
    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = nmGetActiveNonVirtualIp(NULL);
    inet_ntoa_b(addr, strIp);

    /* rtsp://172.16.10.104/stream.live1 */
    snprintf(serverUrl, sizeof(serverUrl), "%s%s/%s", RTSP_PROTOCOL, strIp, RTSP_URL_STREAM_TAIL);
    uStrSafeCopy(url, size, serverUrl);
    
    vSotDebug(rtspServerLogTag, "rtsp server url=[%s]\n", url);

    return OK;
}

STATIC status_t imVideoCaptureStart()
{
    gChan = cameraAvailableChannelGet(0);
    if (gChan < 0)
    {
        return ERROR;
    }
    
    return cameraVideoStart(0, gChan, NULL);
}


STATIC status_t imVideoCaptureStop()
{
    cameraVideoStop(0, gChan);
    gChan = ERROR;

    return OK;
}

STATIC int32_t imVideoGetNextFrame(unsigned char *fTo, int32_t fMaxSize, int32_t fNeedIFrame, int32_t *len)
{
    cameraH264StreamInfo_t *h264_stream = NULL;
    int32_t ret = 0;
    int32_t readLen = 0;

    if (gOffset > 0)
    {
        if (fMaxSize >= gOffset)
        {
            memcpy(fTo, gBuffer+gIndex, gOffset);
            readLen = gOffset;
            *len = readLen;

            gOffset = 0;
            gBuffer[0] = '\0';
            gIndex = 0;
            
            return readLen;
        }
        else
        {
            memcpy(fTo, gBuffer+gIndex, fMaxSize);
            *len = fMaxSize;
            gIndex += fMaxSize;
            gOffset -= fMaxSize;

            return fMaxSize;
        }
    }

    if (fNeedIFrame)
    {
        ret = cameraVideoRequestIFrame(0, gChan);
        if (ret != OK)  
        {     
            logInfo(rtspServerLogTag, "cameraVideoRequestIFrame failed with %d\n", ret);
        }   
        else   
        {   
            logDebug(rtspServerLogTag, "cameraVideoRequestIFrame ok. \n");
        }
    }
    
    ret = cameraH264StreamGetWithBlock(0, gChan, &h264_stream);
    if (ret==OK && h264_stream && h264_stream->chan==gChan)
    {
        if (fMaxSize >= h264_stream->length)
        {
            memcpy(fTo, h264_stream->start, h264_stream->length);
            readLen = h264_stream->length;
        }
        else
        {
            if (gBuffTotal >= h264_stream->length)
            {
                memcpy(fTo, h264_stream->start, fMaxSize);
                readLen = fMaxSize;
                memcpy(gBuffer, h264_stream->start+fMaxSize, h264_stream->length-fMaxSize);
                gOffset = h264_stream->length-fMaxSize;
                gIndex = 0;
                
                //printf("read more.\n");
            }
            else
            {
                char *temPtr = NULL;
                temPtr = realloc(gBuffer, h264_stream->length);
                if (NULL == temPtr)
                {
                    /*realloc 失败后，原来地址不清，dothing*/
                }
                else
                {
                    gBuffer = temPtr;
                    gBuffTotal = h264_stream->length;
                    
                    memcpy(fTo, h264_stream->start, fMaxSize);
                    readLen = fMaxSize;
                    memcpy(gBuffer, h264_stream->start+fMaxSize, h264_stream->length-fMaxSize);
                    gOffset = h264_stream->length-fMaxSize;
                    gIndex = 0;
                }
            }
        }
        cameraVideoStreamRelease(0, h264_stream->chan);
    }
    else
    {
        //printf("stream get error\n");
    }

    *len = readLen;

    return readLen;
    
}


/**
 * @brief rtsp server模块初始化处理
 * @param void
 * @return OK/ERROR
 */
status_t vRtspServerModuleInit()
{
    liveStreamParam_t liveStreamCb;

    gBuffTotal = RTSP_FRAME_MAX;
    gBuffer = uMalloc(gBuffTotal);
    if (NULL == gBuffer)
    {
        logInfo(rtspServerLogTag, "%s: malloc error!\n", __FUNCTION__);
        return ERROR;
    }
    
    memset(&liveStreamCb, 0, sizeof(liveStreamParam_t));
    liveStreamCb.startStream = imVideoCaptureStart;
    liveStreamCb.stopStream = imVideoCaptureStop;
    liveStreamCb.getNextFrame = imVideoGetNextFrame;

    liveStreamCallBackRegister(&liveStreamCb);
    
    taskSpawn("vRtspServerTask", 90, 0, 1024*64, (FUNCPTR)rtspServerStart, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
	
    logInfo(rtspServerLogTag, "%s: init finished!\n", __FUNCTION__);
    
    return OK;
    
}

/**
 * @brief rtsp server 模块取消初始化
 * @param void
 * @return OK/ERROR
 */
status_t vRtspServerModuleUnInit()
{    
    return OK;
}

