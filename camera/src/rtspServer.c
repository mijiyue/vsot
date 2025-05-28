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
#include "vSotConfigItem.h"

#include "LiveStreamApi.h"
#include "liveRtspServer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RTSP_FRAME_MAX 32*1024
#define RTSP_STREAM_MAX 4

typedef struct 
{
    int32_t chan;
    int32_t offset; /*buffer占用的空间大小*/
    int32_t index; /*buffer指针当前的位置*/
    int32_t buffTotal; /*buffer总大小*/
    char *buffer;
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

    rtspInfo[streamId].offset = 0;
    if (rtspInfo[streamId].buffer)
    {
        rtspInfo[streamId].buffer[0] = '\0';
    }
    rtspInfo[streamId].index = 0;
    rtspInfo[streamId].chan = -1;
    rtspInfo[streamId].streamNo = -1;
    rtspInfo[streamId].state = 0;
    rtspInfo[streamId].handle = -1;
    
    return OK;
}

STATIC status_t imVideoCaptureStart(int32_t streamId, int32_t *fps)
{
    videoConfInfo_t conf;
    int32_t chan = 0;
    status_t res = ERROR;
    int32_t handle = 0;

    do
    {
        chan = imVideoStreamIdleChanGet();
        if (chan < 0)
        {
            logInfo(rtspServerLogTag, "%s: streamId=[%d] chan=[%d] get error.\n", __FUNCTION__, streamId, chan);
            break;
        }
        
        memset(&conf, 0, sizeof(videoConfInfo_t));
        if (ERROR ==cameraDefaultVideoCapabilityGet(0, streamId, &conf))
        {
            logWarn(rtspServerLogTag, "%s: streamId=[%d] get video capability get error!\n", 
                __FUNCTION__, streamId);
            break;
        }
        
        if (NULL == rtspInfo[chan].buffer)
        {
            rtspInfo[chan].buffer = uMalloc(RTSP_FRAME_MAX);
            if (NULL == rtspInfo[chan].buffer)
            {
                logInfo(rtspServerLogTag, "%s: streamId=[%d] chan=[%d] malloc error!\n", __FUNCTION__, streamId, chan);
                break;
            }
            rtspInfo[chan].buffTotal = RTSP_FRAME_MAX;
        }

        handle = cameraVideoStart(0, streamId, &conf, IM_VIDEO_SOURCE_PREVIEW_RTSP);
        if (handle > 0)
        {
            imRtspInfoInit(chan);
            rtspInfo[chan].state = 1;
            rtspInfo[chan].chan = streamId;
            rtspInfo[chan].streamNo = -1;
            rtspInfo[chan].handle = handle;
            res = chan;

            if (fps)
            {
                *fps = conf.fps;
            }
        }
        else
        {
            uFree(rtspInfo[chan].buffer);
            rtspInfo[chan].buffer = NULL;
            rtspInfo[chan].buffTotal = 0;
        }
        
    }while(0);
    
    logInfo(rtspServerLogTag, "%s: streamId=[%d], chan=[%d] VideoStart res=[%d], handle=[%d]!\n", 
        __FUNCTION__, streamId, chan, res, handle);
    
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
    uFree(rtspInfo[streamId].buffer);
    rtspInfo[streamId].buffer = NULL;
    rtspInfo[streamId].buffTotal = 0;
    logInfo(rtspServerLogTag, "%s: streamId=[%d] VideoStop res=[%d]!\n", __FUNCTION__, streamId, res);

    return OK;
}

STATIC int32_t imVideoGetNextFrame(unsigned char *fTo, int32_t fMaxSize, int32_t fNeedIFrame, int32_t *len, int32_t streamId)
{
    cameraH264StreamInfo_t h264_stream;
    rtspInfo_t *info = NULL;
    int32_t ret = 0;
    int32_t readLen = 0;
    int32_t count = 0;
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
        else   
        {
            info->offset = 0;
            info->buffer[0] = '\0';
            info->index = 0;
            
            logDebug(rtspServerLogTag, "cameraVideoRequestIFrame ok. \n");
        }
    }

    offset = 0;
    readLen = 0;
    count = 0;
    if (info->offset > 0)
    {
        logDebug(rtspServerLogTag, "offset > 0 fMaxSize=[%d]\n", fMaxSize);
        if (fMaxSize >= info->offset)
        {
            memcpy(fTo, info->buffer+info->index, info->offset);
            readLen = info->offset;

            info->offset = 0;
            info->buffer[0] = '\0';
            info->index = 0;
            
            offset = readLen;
        }
        else
        {
            memcpy(fTo, info->buffer+info->index, fMaxSize);
            *len = fMaxSize;
            info->index += fMaxSize;
            info->offset -= fMaxSize;
            
            return fMaxSize;
        }
    }
    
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
                    else /*剩下的存到本地buffer里面*/
                    {
                        int32_t lenth = 0;
                        
                        if (offset < fMaxSize)
                        {
                            memcpy(fTo+offset, h264_stream.nalu[i].start, fMaxSize-offset);
                            readLen += fMaxSize-offset;
                            offset += fMaxSize-offset;
                            lenth = fMaxSize-offset;
                        }

                        if (lenth < h264_stream.nalu[i].length)
                        {
                            if (info->buffTotal-info->offset >= h264_stream.nalu[i].length-lenth)
                            {
                                memcpy(info->buffer+info->offset, h264_stream.nalu[i].start+lenth, h264_stream.nalu[i].length-lenth);
                                info->offset += h264_stream.nalu[i].length-lenth;
                                offset += h264_stream.nalu[i].length-lenth;
                            }
                            else
                            {
                                char *temPtr = NULL;
                                temPtr = realloc(info->buffer, info->buffTotal+h264_stream.nalu[i].length-lenth);
                                if (NULL == temPtr)
                                {
                                    /*realloc 失败后，原来地址不清，dothing*/
                                }
                                else
                                {
                                    info->buffer = temPtr;
                                    info->buffTotal += h264_stream.nalu[i].length-lenth;
                                    
                                    memcpy(info->buffer+info->offset, h264_stream.nalu[i].start+lenth, h264_stream.nalu[i].length-lenth);
                                    info->offset += h264_stream.nalu[i].length-lenth;
                                    offset += h264_stream.nalu[i].length-lenth;
                                }
                            }
                        }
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
                else /*剩下的存到本地buffer里面*/
                {
                    int32_t lenth = 0;
                    
                    if (offset < fMaxSize)
                    {
                        memcpy(fTo+offset, h264_stream.start, fMaxSize-offset);
                        readLen += fMaxSize-offset;
                        offset += fMaxSize-offset;
                        lenth = fMaxSize-offset;
                    }

                    if (lenth < h264_stream.length)
                    {
                        if (info->buffTotal-info->offset >= h264_stream.length-lenth)
                        {
                            memcpy(info->buffer+info->offset, h264_stream.start+lenth, h264_stream.length-lenth);
                            info->offset += h264_stream.length-lenth;
                            offset += h264_stream.length-lenth;
                        }
                        else
                        {
                            char *temPtr = NULL;
                            temPtr = realloc(info->buffer, info->buffTotal+h264_stream.length-lenth);
                            if (NULL == temPtr)
                            {
                                /*realloc 失败后，原来地址不清，dothing*/
                            }
                            else
                            {
                                info->buffer = temPtr;
                                info->buffTotal += h264_stream.length-lenth;
                                
                                memcpy(info->buffer+info->offset, h264_stream.start+lenth, h264_stream.length-lenth);
                                info->offset += h264_stream.length-lenth;
                                offset += h264_stream.length-lenth;
                            }
                        }
                    }
                }
            }
            else
            {
                /*do nothing*/
            }
            
            cameraVideoStreamRelease(0, info->chan, info->streamNo++);

            break;
            
        }
        else
        {
            count++;
            //logInfo(rtspServerLogTag, "%s: streamId=[%d], stream get error\n", __FUNCTION__, streamId);
            if (count < 0)
            {
                taskDelay(0);
                continue;
            }
            else
            {
                break;
            }
        }
    }while(1);
    
    *len = readLen;

    return readLen;
    
}

STATIC int32_t imVideoGetUsrAndPwd(int index, char *usr, int usrLen, char *pwd, int pwdLen)
{
    char itemName[60];
    int32_t level = 0;
    int32_t enableAuth = 0;

    if (NULL == usr || NULL == pwd)
    {
        return -1;
    }

    enableAuth = configItemValueGetInteger(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_AUTH);
    if (1==enableAuth)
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

