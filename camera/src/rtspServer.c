/**
 * @brief rtsp server 功能实现
 * @file rtspServer.c
 * @author Candy 2019-08-28
 */

#include "cameraApi.h"
#include "cameraConfig.h"
#include "logApi.h"
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "uMem.h"
#include "uString.h"

#include "LiveStreamApi.h"
#include "liveRtspServer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RTSP_STREAM_MAX 4

typedef struct 
{
    int32_t chan;
    int32_t streamNo;
    int32_t state;
    int32_t handle;
    
}rtspInfo_t;

STATIC const char *rtspServerLogTag = "rtsp.server";
STATIC rtspInfo_t rtspInfo[RTSP_STREAM_MAX];

STATIC bool_t imVideoStreamIdIsValid(int32_t streamId)
{
    if (streamId<0 || streamId>=RTSP_STREAM_MAX)
    {
        return FALSE;
    }
    
    return TRUE;
}

STATIC int32_t imVideoStreamIdleChanGet()
{
    int32_t i = 0;
    
    for (i=0; i<RTSP_STREAM_MAX; i++)
    {
        if (0 == rtspInfo[i].state)
        {
            return i;
        }
    }

    return -1;
}

STATIC status_t imRtspInfoInit(int32_t streamId)
{
    if (FALSE == imVideoStreamIdIsValid(streamId))
    {
        logInfo(rtspServerLogTag, "%s: streamId=[%d] error.\n", __FUNCTION__, streamId);
        return ERROR;
    }

    rtspInfo[streamId].chan = -1;
    rtspInfo[streamId].streamNo = -1;
    rtspInfo[streamId].state = 0;
    rtspInfo[streamId].handle = -1;
    
    return OK;
}

STATIC status_t imVideoCaptureStart(int32_t streamChan, int32_t *fps)
{
    videoConfInfo_t conf;
    int32_t streamId = 0;
    status_t res = ERROR;
    int32_t handle = 0;

    do
    {
        streamId = imVideoStreamIdleChanGet();
        if (streamId < 0)
        {
            logWarn(rtspServerLogTag, "%s: streamChan=[%d] streamId=[%d] get error.\n", __FUNCTION__, streamChan, streamId);
            break;
        }
        
        memset(&conf, 0, sizeof(videoConfInfo_t));
        if (ERROR ==cameraDefaultVideoCapabilityGet(0, streamChan, &conf))
        {
            logWarn(rtspServerLogTag, "%s: streamChan=[%d] get video capability get error!\n", 
                __FUNCTION__, streamChan);
            break;
        }
        
        handle = cameraVideoStart(0, streamChan, &conf, IM_VIDEO_SOURCE_PREVIEW_RTSP);
        if (handle > 0)
        {
            rtspInfo[streamId].state = 1;
            rtspInfo[streamId].chan = streamChan;
            rtspInfo[streamId].streamNo = -1;
            rtspInfo[streamId].handle = handle;
            res = streamId;

            if (fps)
            {
                *fps = conf.fps;
            }
        }
        
    }while(0);
    
    logInfo(rtspServerLogTag, "%s: streamChan=[%d], streamId=[%d] VideoStart res=[%d], handle=[%d]!\n", 
        __FUNCTION__, streamChan, streamId, res, handle);
    
    return res;
    
}


STATIC status_t imVideoCaptureStop(int32_t streamId)
{
    status_t res = ERROR;
    
    if (FALSE == imVideoStreamIdIsValid(streamId))
    {
        logInfo(rtspServerLogTag, "%s: streamId=[%d] error\n", __FUNCTION__, streamId);
        return OK;
    }

    if (0 > rtspInfo[streamId].chan)
    {
        logInfo(rtspServerLogTag, "%s: streamId=[%d] already stop\n", __FUNCTION__, streamId);
        return OK;
    }
    
    res = cameraVideoStop(0, rtspInfo[streamId].chan, rtspInfo[streamId].handle);
    imRtspInfoInit(streamId);
    logInfo(rtspServerLogTag, "%s: streamId=[%d] VideoStop res=[%d]!\n", __FUNCTION__, streamId, res);

    return OK;
}

STATIC int32_t imVideoGetNextFrame(unsigned char *fTo, int32_t fMaxSize, int32_t fNeedIFrame, int32_t *len, int32_t streamId)
{
    cameraH264StreamInfo_t h264_stream;
    rtspInfo_t *info = NULL;
    int32_t ret = 0;
    int32_t readLen = 0;
    int32_t offset = 0;
    int32_t i = 0;
    
    if (FALSE == imVideoStreamIdIsValid(streamId))
    {
        logInfo(rtspServerLogTag, "%s: streamId=[%d] error.\n", __FUNCTION__, streamId);
        return readLen;
    }

    info = &rtspInfo[streamId];

    if (fNeedIFrame)
    {
        ret = cameraVideoRequestIFrame(0, info->chan);
        if (ret != OK)  
        { 
            logInfo(rtspServerLogTag, "cameraVideoRequestIFrame failed with %d\n", ret);
        }   
    }

    offset = 0;
    readLen = 0;
    do
    {
        ret = cameraH264StreamGetWithBlock(0, info->chan, &h264_stream, info->streamNo, info->handle);
        if (ret==OK)
        {
            info->streamNo = h264_stream.chan;

            if (h264_stream.nalu_cnt > 0)
            {
                for (i=0; i<h264_stream.nalu_cnt; i++)
                {
                    if (NULL == h264_stream.nalu[i].start || 0==h264_stream.nalu[i].length)
                    {
                        continue;
                    }
                    
                    if (fMaxSize-offset >= h264_stream.nalu[i].length)
                    {
                        memcpy(fTo+offset, h264_stream.nalu[i].start, h264_stream.nalu[i].length);
                        readLen += h264_stream.nalu[i].length;
                        offset += h264_stream.nalu[i].length;

                        continue;
                    }
                    else 
                    {
                        logWarn(rtspServerLogTag, "%s out of free space \n");
                        break;
                    }
                }
            }
            else if (NULL != h264_stream.start)
            {
                if (fMaxSize-offset >= h264_stream.length)
                {
                    memcpy(fTo+offset, h264_stream.start, h264_stream.length);
                    readLen += h264_stream.length;
                    offset += h264_stream.length;
                }
                else 
                {
                    logWarn(rtspServerLogTag, "%s out of free space \n");
                }
            }            
            cameraVideoStreamRelease(0, info->chan, info->streamNo++);
        }
    }while(0);
    
    *len = readLen;

    return readLen;
    
}

STATIC int32_t imVideoGetUsrAndPwd(int index, char *usr, int usrLen, char *pwd, int pwdLen)
{
    char itemName[60];
    int32_t level = 0;

    if (NULL == usr || NULL == pwd)
    {
        return -1;
    }

    if (1==imCameraEnableRtspAuth(0))
    {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", MMI_ACCOUNT_PREFIX, index, MMI_ACCOUNT_LEVEL);
        level = configItemValueGetInteger(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName);

        if (10 == level)
        {
            memset(itemName, 0, sizeof(itemName));
            snprintf(itemName, sizeof(itemName), "%s%d %s", MMI_ACCOUNT_PREFIX, index, MMI_ACCOUNT_NAME);
            configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, usr, usrLen);

            snprintf(itemName, sizeof(itemName), "%s%d %s", MMI_ACCOUNT_PREFIX, index, MMI_ACCOUNT_PASSWORD);
            configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, pwd, pwdLen);

            return 0;
        }
        else
        {
            return -1;
        }
    }

    return -1;

}

STATIC int32_t imVideoGetAccountNum()
{
    int32_t accountNum = 0;
    accountNum = configGroupTotalNumberGet(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD);

    return accountNum;
}

STATIC int32_t rtspServerWaitStart(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    taskSpawn("vRtspServerTask", 90, 0, 1024*64, (FUNCPTR)rtspServerStart, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    logInfo(rtspServerLogTag, "%s: rtsp Server Start !\n", __FUNCTION__);
    return 0;
}


/**
 * @brief rtsp server模块初始化处理
 * @param void
 * @return OK/ERROR
 */
status_t vRtspServerModuleInit()
{
    liveStreamParam_t liveStreamCb;
    char itemName[60];
    char pwd[60];
    char usr[60];
    char *usrName = NULL;
    char *password = NULL;
    int i = 0;

    for (i=0; i<RTSP_STREAM_MAX; i++)
    {
        imRtspInfoInit(i);
    }
    
    memset(&liveStreamCb, 0, sizeof(liveStreamParam_t));
    liveStreamCb.startStream = imVideoCaptureStart;
    liveStreamCb.stopStream = imVideoCaptureStop;
    liveStreamCb.getNextFrame = imVideoGetNextFrame;
    liveStreamCb.getUsrAndPwd = imVideoGetUsrAndPwd;
    liveStreamCb.getAccountNum = imVideoGetAccountNum;

    liveStreamCallBackRegister(&liveStreamCb);

    uEventCare("VCORE_START_EVENT", rtspServerWaitStart, NULL);
    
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

