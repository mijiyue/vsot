#include "bcastMain.h"
#include "bcastWeb.h"
#include "bcastSip.h"
#include "bcastSchedule.h"
#include "bcastLinein.h"
#include "bcastKey.h"

#include "imApi.h"
#include "imCoreMain.h"
#include "vSotConfigItem.h"

#include "logApi.h"
#include "configItemDefine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *bcastMainLogName = "bcast.main";

STATIC MSG_Q_ID gBcastMsgQ = NULL;

STATIC bcastContextInfo_t *bcastContextInfo;

const char *bcastStatusStrGet(bcastStatus_e status)
{
    switch(status)
    {
        case BCAST_STATUS_NORMAL:         return "NORMAL";
        case BCAST_STATUS_CALL_PAUSE:     return "CALL PAUSE";
        default:                        return "Unknown Status";
    }    
}

const char *bcastEventStrGet(bcastEventType_e event)
{
    switch(event)
    {
        case BCAST_EVENT_DTMF:         return "DTMF";
        case BCAST_EVENT_CALL:         return "CALL";
        case BCAST_EVENT_ACTIVE_URI:   return "ACTIVE_URI";
        case BCAST_EVENT_MEDIA:        return "MEDIA";
        case BCAST_EVENT_NOTIFY:       return "NOTIFY";
        case BCAST_EVENT_TIMEOUT:      return "TIMEOUT";
        case BCAST_EVENT_KEY:          return "KEY";
        default:                       return "Unknown Event";
    }    
}

const char *bcastSourceStrGet(bcastSourceType_e source)
{
    switch(source)
    {
        case BCAST_SOURCE_SIP:          return "SIP";
        case BCAST_SOURCE_SHEDULE:      return "SHEDULE";
        case BCAST_SOURCE_COMMOND:      return "COMMOND";
        case BCAST_SOURCE_LINEIN:       return "LINEIN";
        case BCAST_SOURCE_KEY:          return "KEY";
        default:                        return "Unknown Source";
    }    
}

STATIC status_t bcastPlayInfoFree(bcastPlayInfo_t *playInfo)
{
    int32_t pos = 0;
    char *element;

    if (playInfo->timerId)
    {
        uTimerDel(playInfo->timerId);
        playInfo->timerId = 0;
    }
    
    while (!uListEol(playInfo->fileList, pos))
    {
        uListRemoveAndFree(playInfo->fileList, pos, NULL);
        pos++;
    }
    uListUninit(playInfo->fileList);
    if (strlen(playInfo->recordPath))
    {
        remove(playInfo->recordPath);
    }
    uFree(playInfo);
    playInfo = NULL;

    return OK;
}

STATIC status_t bcastMsgSend(bcastMsgInfo_t *msg)
{
    if (!gBcastMsgQ)
    {
        logWarn(bcastMainLogName, "msgQ is Null.\n");
        return ERROR;
    }

    return msgQSend(gBcastMsgQ, (char *)msg, sizeof(bcastMsgInfo_t), NO_WAIT, MSG_PRI_NORMAL);
}

STATIC status_t bcastMediaTimeout(bcastPlayInfo_t *playInfo)
{
    bcastMsgInfo_t msg;
    
    playInfo->timerId = 0;
    memset(&msg, 0, sizeof(bcastMsgInfo_t));
    msg.event = BCAST_EVENT_TIMEOUT;
    msg.param = playInfo;
    bcastMsgSend(&msg);
}

STATIC status_t bcastPlayMusicToRemote(bcastPlayInfo_t *playInfo, const char *musicFile, mmCodec_e codec, cfmAudioDev_e playDev, const char *dstAddr, uint16_t dstPort, bool_t playToLocal, int32_t playTimes)
{
    mmStreamParam_t streamParam;
    sockIpAddr_t addr;
    char fmtp[MM_CODEC_DESC_LEN_MAX];
    mmDevId_t mmLocalDevice = MM_DEV_INVALID;
    mmStreamId_t streamId = -1;
    
    memset(&addr, 0, sizeof(addr));
    if (sockIpAddrPton(dstAddr, &addr) != SEC_OK)
    {
        logWarn(bcastMainLogName, "%s: Invalid destination address[%s]", __FUNCTION__, dstAddr?dstAddr:"");
        return ERROR;
    }

    memset(&streamParam, 0, sizeof(streamParam));
    streamParam.codec = codec;
    streamParam.playLimit = playTimes;
    streamParam.playToLocal = 1/*playToLocal*/;
    if (playToLocal)
    {
        streamParam.direction = MM_DIR_SENDRECV;
    }
    else
    {
        streamParam.direction = MM_DIR_SENDONLY;
        streamParam.media.audio.remoteMute = TRUE;
    }

    streamParam.egressPt = mmCodecPayloadGet(codec);
    streamParam.ingressPt = streamParam.egressPt;
    streamParam.type = MM_STREAM_AUDIO;
    streamParam.source = MM_MEDIA_SRC_FILE;
    streamParam.playFile = uStrGetCopy(musicFile);
    streamParam.rtp.localRtpPort = mmRtpPortGet();
    streamParam.rtp.localRtcpPort = streamParam.rtp.localRtpPort+1;
    streamParam.rtp.remoteRtpPort = dstPort;
    streamParam.rtp.remoteRtcpPort = dstPort+1;
    if (IPVER_IPV4 == addr.ver)
    {
        streamParam.rtp.ver = MM_IPV4;
        streamParam.rtp.remoteAddr.v4 = ntohl(addr.addr.ipv4);
    }
    else
    {
        streamParam.rtp.ver = MM_IPV6;
        memcpy(&streamParam.rtp.remoteAddr.v6, &addr.addr.ipv6, sizeof(streamParam.rtp.remoteAddr.v6));
    }

    mmLocalDevice = cfmGetMmDevId(playDev);
    
    memset(fmtp, 0, sizeof(fmtp));
    mmCodecFmtpGet(mmLocalDevice, codec, fmtp);
    mmStreamParamInitWithFmtp(mmLocalDevice, &streamParam, codec, fmtp);

    streamId = mmStreamCreate(&streamParam);
    mmStreamParamResouceRls(&streamParam);
    if (streamId < 0)
    {
        mmRtpPortFree(streamParam.rtp.localRtpPort);
        logWarn(bcastMainLogName, "%s stream create fail .\n", __FUNCTION__);
        return ERROR;
    }

    if (ERROR == mmDeviceAttach(mmLocalDevice, streamId))
    {
        mmStreamDestroy(streamId);
        mmRtpPortFree(streamParam.rtp.localRtpPort);
        logWarn(bcastMainLogName, "%s stream attach fail .\n", __FUNCTION__);
        return ERROR;
    }
    
    playInfo->localPort = streamParam.rtp.localRtpPort;
    playInfo->streamId = streamId;
    
    logDebug(bcastMainLogName, "%s success source %s index %d streamId %d.\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex, streamId);
    return OK;
}

STATIC status_t bcastPlayMusicToLocal(bcastPlayInfo_t *playInfo, const char *musicFile, cfmAudioDev_e playDev, int32_t playTimes)
{
    mmStreamParam_t param;
    mmStreamId_t streamId = -1;
    int32_t sampleRate;

    memset(&param, 0, sizeof(mmStreamParam_t));
    param.playLimit = playTimes;
    param.playToLocal = 1;
    param.direction = MM_DIR_RECVONLY;
    param.type = MM_STREAM_AUDIO;
    param.source = MM_MEDIA_SRC_FILE;
    param.playFile = uStrGetCopy(musicFile);
    param.codec = MM_CODEC_OPUS;
    param.codecInfo.codecNum = 1;
    param.codecInfo.codecParam[0].codec = MM_CODEC_OPUS;
    param.codecInfo.codecParam[0].ingressPt = 107;
    param.codecInfo.codecParam[0].egressPt = 107;
    param.media.audio.ptime = 20;
    param.rtp.ver = MM_IPV4;
    param.rtp.localRtpPort = mmRtpPortGet();
    param.rtp.localRtcpPort = param.rtp.localRtpPort + 1;
    param.ingressPt = 107;
    param.rtp.remoteAddr.v4 = htonl(inet_addr("127.0.0.1"));
    param.rtp.remoteRtpPort = param.rtp.localRtpPort;
    param.rtp.remoteRtcpPort = param.rtp.localRtpPort + 1;
    param.egressPt = 107;
    param.media.audio.dtmf.mode = MM_DTMF_2833;
    param.media.audio.dtmf.ingressPt = 101;
    param.media.audio.dtmf.egressPt = 101;

    sampleRate = configItemValueGetInteger(MM_CONF_TABLE_HEAD, "", CONFIG_MM_OPUS_SAMPLE_RATE);
    param.media.audio.codec.opus.sampleRate = sampleRate;
    
    streamId = mmStreamCreate(&param);
    if (streamId < 0)
    {
        mmRtpPortFree(param.rtp.localRtpPort);
        mmRtpPortFree(param.rtp.remoteRtpPort);
        logWarn(bcastMainLogName, "%s stream create fail .\n", __FUNCTION__);
        return ERROR;
    }

    if (mmDeviceAttach(MM_DEV_AUDIO_HANDSFREE, streamId) == ERROR)
    {
        mmStreamDestroy(streamId);
        mmRtpPortFree(param.rtp.localRtpPort);
        mmRtpPortFree(param.rtp.remoteRtpPort);
        logWarn(bcastMainLogName, "%s stream attach fail .\n", __FUNCTION__);
        return ERROR;
    }
    
    playInfo->streamId = streamId;
    playInfo->localPort = param.rtp.localRtpPort;
    
    logDebug(bcastMainLogName, "%s success source %s index %d streamId %d.\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex, streamId);
    
    return OK;
}

STATIC status_t bcastLineinCfgProcess(bool_t on, bcastPlayType_e playType)
{
    imAppLineInState_e state;
    imAppLineInState_e newState;
    char newStateStr[4] = {0};
    
    newState = state = configItemValueGetInteger(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_ENABLE_LINEIN);
    if (on)
    {
        if (playType == BCAST_PLAY_FILE_LOCAL)
        {
            if (state == IMAPP_LINEIN_DISABLE)
            {
                newState = IMAPP_LINEIN_LOCAL_PLAYBACK;
            }
            else if (state == IMAPP_LINEIN_TALKING)
            {
                newState = IMAPP_LINEIN_ALL;
            }
        }
        else
        {
            if (state == IMAPP_LINEIN_LOCAL_PLAYBACK)
            {
                newState = IMAPP_LINEIN_DISABLE;
            }
            else if (state == IMAPP_LINEIN_ALL)
            {
                newState = IMAPP_LINEIN_TALKING;
            }

            imCoreSetEnableLineIn(LINEIN_ENABLE_AEC_DISABLE);
            imLineInEnable(TRUE);
            imLineInGpioEnable(TRUE);
        }
    }
    else
    {
        if (state == IMAPP_LINEIN_LOCAL_PLAYBACK)
        {
            newState = IMAPP_LINEIN_DISABLE;
        }
        else if (state == IMAPP_LINEIN_ALL)
        {
            newState = IMAPP_LINEIN_TALKING;
        }

        if (playType != BCAST_PLAY_FILE_LOCAL)
        {
            imCoreSetEnableLineIn(LINEIN_DISABLE_ONLY);
            imLineInEnable(FALSE);
            imLineInGpioEnable(FALSE);
        }
    }

    if (newState != state)
    {
        logInfo(bcastMainLogName, "%s oldState=%d, newState=%d.\n", __FUNCTION__, state, newState);
        sprintf(newStateStr, "%d", newState);
        configItemValueSet(CONFIG_CFM_MODULE, CONFIG_VSOT_IMCALL_LIST, CONFIG_VSOT_CALL_ENABLE_LINEIN, newStateStr);
        configApply();
    }

    return OK;
}

STATIC status_t bcastLineinToRemote(bcastPlayInfo_t *playInfo, mmCodec_e codec, cfmAudioDev_e playDev, const char *dstAddr, uint16_t dstPort)
{
    mmStreamParam_t streamParam;
    sockIpAddr_t addr;
    char fmtp[MM_CODEC_DESC_LEN_MAX];
    mmDevId_t mmLocalDevice = MM_DEV_INVALID;
    mmStreamId_t streamId = -1;

    memset(&addr, 0, sizeof(addr));
    if (sockIpAddrPton(dstAddr, &addr) != SEC_OK)
    {
        logWarn(bcastMainLogName, "%s: Invalid destination address[%s]", __FUNCTION__, dstAddr?dstAddr:"");
        return ERROR;
    }

    memset(&streamParam, 0, sizeof(streamParam));
    streamParam.codec = codec;
    streamParam.direction = MM_DIR_SENDONLY;
    streamParam.egressPt = mmCodecPayloadGet(codec);
    streamParam.ingressPt = streamParam.egressPt;
    streamParam.type = MM_STREAM_AUDIO;
    streamParam.rtp.localRtpPort = mmRtpPortGet();
    streamParam.rtp.localRtcpPort = streamParam.rtp.localRtpPort+1;
    streamParam.rtp.remoteRtpPort = dstPort;
    streamParam.rtp.remoteRtcpPort = dstPort+1;
    streamParam.media.audio.remoteMute = TRUE;
    if (IPVER_IPV4 == addr.ver)
    {
        streamParam.rtp.ver = MM_IPV4;
        streamParam.rtp.remoteAddr.v4 = ntohl(addr.addr.ipv4);
    }
    else
    {
        streamParam.rtp.ver = MM_IPV6;
        memcpy(&streamParam.rtp.remoteAddr.v6, &addr.addr.ipv6, sizeof(streamParam.rtp.remoteAddr.v6));
    }

    mmLocalDevice = cfmGetMmDevId(playDev);
    
    memset(fmtp, 0, sizeof(fmtp));
    mmCodecFmtpGet(mmLocalDevice, codec, fmtp);
    mmStreamParamInitWithFmtp(mmLocalDevice, &streamParam, codec, fmtp);

    streamId = mmStreamCreate(&streamParam);
    mmStreamParamResouceRls(&streamParam);
    
    if (streamId < 0)
    {
        mmRtpPortFree(streamParam.rtp.localRtpPort);
        logWarn(bcastMainLogName, "%s stream create fail .\n", __FUNCTION__);
        return ERROR;
    }

    if (ERROR == mmDeviceAttach(mmLocalDevice, streamId))
    {
        mmStreamDestroy(streamId);
        mmRtpPortFree(streamParam.rtp.localRtpPort);
        logWarn(bcastMainLogName, "%s stream attach fail .\n", __FUNCTION__);
        return ERROR;
    }

    playInfo->streamId = streamId;
    playInfo->localPort = streamParam.rtp.localRtpPort;

    bcastLineinCfgProcess(TRUE, playInfo->playType);

    logDebug(bcastMainLogName, "%s success streamId %d.\n", __FUNCTION__, streamId);
    return OK;
}

STATIC status_t bcastLineinToLocal(bcastPlayInfo_t *playInfo)
{
    bcastLineinCfgProcess(TRUE, playInfo->playType);
    logDebug(bcastMainLogName, "%s success .\n", __FUNCTION__);
    return OK;
}

STATIC bcastPlayInfo_t *bcastMediaGetByNotify(bcastNotifyEvent_t *eventInfo)
{
    int32_t size=0, i=0;
    bcastPlayInfo_t *tempPlayInfo=NULL, *playInfo = NULL;
    char *file = NULL;
    
    size = uListSize(bcastContextInfo->playList);
    while (i < size)
    {
        tempPlayInfo = uListGet(bcastContextInfo->playList, i);
        if (tempPlayInfo)
        {
            if (tempPlayInfo->status==BCAST_PLAYING || tempPlayInfo->status==BCAST_PLAY_LOCAL_PAUSE)
            {
                #if 0
                if (tempPlayInfo->playPrompt == PROMPT_PLAYING)
                {
                    if (strstr(eventInfo->ringPath, tempPlayInfo->promptTone))
                    {
                        playInfo = tempPlayInfo;
                        break;
                    }
                }
                else
                {
                    if (tempPlayInfo->source==BCAST_SOURCE_SIP &&  strlen(tempPlayInfo->recordPath))
                    {
                        if (strstr(eventInfo->ringPath, tempPlayInfo->recordPath))
                        {
                            playInfo = tempPlayInfo;
                            break;
                        }
                    }
                    else
                    {
                        file = uListGet(tempPlayInfo->fileList, tempPlayInfo->curPlayIndex);
                        if (file && strstr(eventInfo->ringPath, file))
                        {
                            playInfo = tempPlayInfo;
                            break;
                        }
                    }
                }
                #endif

                if (eventInfo->streamId == tempPlayInfo->streamId)
                {
                    playInfo = tempPlayInfo;
                    break;
                }
            }
        }
        i++;
    }

    return playInfo;
}

STATIC bool_t bcastMediaHaveLocalPlay()
{
    int32_t pos = 0;
    bcastPlayInfo_t *tempPlayInfo = NULL;

    while (!uListEol(bcastContextInfo->playList, pos))
    {
        tempPlayInfo = uListGet(bcastContextInfo->playList, pos);
        if (tempPlayInfo && tempPlayInfo->status==BCAST_PLAYING && tempPlayInfo->playType!=BCAST_PLAY_FILE_REMOTE)
        {
            return TRUE;
        }
        pos++;
    }

    return FALSE;
}

STATIC status_t bcastMediaDel(bcastPlayInfo_t *playInfo)
{
    int32_t pos = 0;
    bcastPlayInfo_t *tempPlayInfo = NULL;
    bool_t find = FALSE;

    if (!playInfo)
    {
        logWarn(bcastMainLogName, "%s param error \n", __FUNCTION__);
        return ERROR;
    }

    logInfo(bcastMainLogName, "%s source=%s index=%d .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);

    while (!uListEol(bcastContextInfo->playList, pos))
    {
        tempPlayInfo = uListGet(bcastContextInfo->playList, pos);
        if (tempPlayInfo && tempPlayInfo==playInfo)
        {
            uListRemove(bcastContextInfo->playList, pos);
            find = TRUE;
            break;
        }
        pos++;
    }

    if (!find)
    {
        logWarn(bcastMainLogName, "%s source=%s index=%d playList not found.\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
    }
    
    bcastPlayInfoFree(playInfo);

    return ERROR;
}

STATIC status_t bcastMediaStop(bcastPlayInfo_t *playInfo)
{
    if (playInfo)
    {
        logInfo(bcastMainLogName, "%s stop source=%s index=%d.\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);

        if (playInfo->source == BCAST_SOURCE_LINEIN)
        {
            bcastLineinCfgProcess(FALSE, playInfo->playType);
        }
        
        if (playInfo->streamId >= 0)
        {
            logDebug(bcastMainLogName, "%s stop streamId=%d \n", __FUNCTION__, playInfo->streamId);
            mmStreamDestroy(playInfo->streamId);
            playInfo->streamId = -1;
            if (playInfo->localPort)
            {
                mmRtpPortFree(playInfo->localPort);
                playInfo->localPort = 0;
            }
            if (playInfo->remotePort)
            {
                mmRtpPortFree(playInfo->remotePort);
                playInfo->remotePort = 0;
            }
        }     
        else
        {
            logDebug(bcastMainLogName, "%s not play \n", __FUNCTION__);
        }
        playInfo->status = BCAST_PLAY_STOP;
    }    
}

STATIC status_t bcastMediaPlay(bcastPlayInfo_t *playInfo)
{
    int32_t ret = ERROR;
    char fullPath[FILE_PATH_LEN_MAX];   
    bool_t playPrompt = FALSE;
    int32_t localPause = 0;
    char *file = NULL;
    int32_t curCallChan = imCallCallInfoGetCurrentChan();
    cfmCallState_e curCallState = imCallCallInfoGetCallState(curCallChan);

    if (!playInfo)
    {
        logInfo(bcastMainLogName, "%s no playInfo .\n", __FUNCTION__);
        return ERROR;
    }
    
    logInfo(bcastMainLogName, "%s play source=%s index=%d playType=%d.\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex, playInfo->playType); 

    memset(fullPath, 0, sizeof(fullPath));
    if (PROMPT_PLAY_NONE==playInfo->playPrompt && strlen(playInfo->promptTone))
    {
        pfmRingNameCheck(playInfo->promptTone, fullPath);
        if (strlen(fullPath) == 0)
        {
            logWarn(bcastMainLogName, "%s promptTone=[%s] not exist .\n", __FUNCTION__, playInfo->promptTone);
        }
        else
        {
            playPrompt = 1;
        }
    }
    
    if (!playPrompt)
    {
        if (playInfo->source==BCAST_SOURCE_SIP && strlen(playInfo->recordPath))
        {
            logInfo(bcastMainLogName, "%s play record [%s]\n", __FUNCTION__, playInfo->recordPath);
            if (0 == access(playInfo->recordPath, 0))
            {
                uStrSafeCopy(fullPath, FILE_PATH_LEN_MAX, playInfo->recordPath);
            }
        }
        else if (playInfo->source != BCAST_SOURCE_LINEIN)
        {
            file = uListGet(playInfo->fileList, playInfo->curPlayIndex);
            if (file)
            {
                logInfo(bcastMainLogName, "%s play file [%s]\n", __FUNCTION__, file);
                pfmRingNameCheck(file, fullPath);
            }
        }
    }

    if (strlen(fullPath) == 0)
    {
        if (playInfo->source != BCAST_SOURCE_LINEIN)
        {
            logWarn(bcastMainLogName, "%s fullPath empty \n", __FUNCTION__);
            return ERROR;
        }
    }

    if (bcastContextInfo->status==BCAST_STATUS_CALL_PAUSE || bcastMediaHaveLocalPlay())
    {
        localPause = 1;
    }
    
    imLineoutControlProcess(curCallChan, curCallState);

    if (playInfo->playType == BCAST_PLAY_FILE_LOCAL)
    {
        if (localPause)
        {
            logInfo(bcastMainLogName, "%s call pause, do nothing .\n", __FUNCTION__);
            playInfo->status = BCAST_PLAY_PAUSE;
            return OK;
        }
            
        if (playPrompt)
        {
            ret = bcastPlayMusicToLocal(playInfo, fullPath, AUDIO_DEV_HANDFREE, 1);
            if (ret == ERROR)
            {
                logWarn(bcastMainLogName, "%s local play prompt fail.\n", __FUNCTION__);
                return ERROR;
            }
            logDebug(bcastMainLogName, "%s local play prompt success.\n", __FUNCTION__);
        }
        else
        {
            if (playInfo->source == BCAST_SOURCE_LINEIN)
            {
                ret = bcastLineinToLocal(playInfo);
                if (ret == ERROR)
                {
                    logWarn(bcastMainLogName, "%s local play linein fail.\n", __FUNCTION__);
                    return ERROR;
                }
            }
            else
            {
                ret = bcastPlayMusicToLocal(playInfo, fullPath, AUDIO_DEV_HANDFREE, 1);
                if (ret == ERROR)
                {
                    logWarn(bcastMainLogName, "%s local play fail.\n", __FUNCTION__);
                    return ERROR;
                }
                
                if (playInfo->playMode==BC_PLAY_MODE_DURATION && playInfo->timerId==0 && playInfo->timeValue!=0)
                {
                    playInfo->timerId = uTimerAddSec(bcastMediaTimeout, playInfo, playInfo->timeValue);
                }
            }
            logDebug(bcastMainLogName, "%s local play ring success.\n", __FUNCTION__);
        }
        playInfo->status = BCAST_PLAYING;
    }
    else
    {
        int32_t localPlay = 0;
        if (playInfo->source==BCAST_SOURCE_LINEIN && bcastContextInfo->status==BCAST_STATUS_CALL_PAUSE) /*有通话存在，linein 无法启动*/
        {
            playInfo->status = BCAST_PLAY_PAUSE;
            return OK;
        }
        
        if (playInfo->playType == BCAST_PLAY_FILE_BOTH)
        {
            if (localPause)
            {
                playInfo->status = BCAST_PLAY_LOCAL_PAUSE;
            }
            else
            {
                localPlay = 1;
                playInfo->status = BCAST_PLAYING;
            }
        }
        else
        {
            playInfo->status = BCAST_PLAYING;
        }

        logDebug(bcastMainLogName, "%s playMode=%d,timeValue=%d,dest=[%s:%d],codec=%d,localPlay=%d.\n", 
            __FUNCTION__, playInfo->playMode, playInfo->timeValue, playInfo->destInfo.macstAddr, 
            playInfo->destInfo.port, playInfo->destInfo.codec, localPlay);
        
        if (playPrompt)
        {        
            ret = bcastPlayMusicToRemote(playInfo, fullPath, playInfo->destInfo.codec, AUDIO_DEV_HANDFREE, playInfo->destInfo.macstAddr, playInfo->destInfo.port, localPlay, 1);
            if (ret == ERROR)
            {
                logWarn(bcastMainLogName, "%s remote prompt play fail.\n", __FUNCTION__);
                return ERROR;
            }
            logDebug(bcastMainLogName, "%s remote play prompt success streamId=%d \n", __FUNCTION__, playInfo->streamId);
        }
        else
        {
            if (playInfo->source == BCAST_SOURCE_LINEIN)
            {
                ret = bcastLineinToRemote(playInfo, playInfo->destInfo.codec, AUDIO_DEV_HANDFREE, playInfo->destInfo.macstAddr, playInfo->destInfo.port);
                if (ret == ERROR)
                {
                    logWarn(bcastMainLogName, "%s remote linein play fail.\n", __FUNCTION__);
                    return ERROR;
                }
            }
            else
            {
                if (bcastPlayMusicToRemote(playInfo, fullPath, playInfo->destInfo.codec, AUDIO_DEV_HANDFREE, playInfo->destInfo.macstAddr, playInfo->destInfo.port, localPlay, 1) == ERROR)
                {
                    logWarn(bcastMainLogName, "%s remote duraction play fail.\n", __FUNCTION__);
                    return ERROR;
                }

                if (playInfo->playMode==BC_PLAY_MODE_DURATION && playInfo->timerId==0 && playInfo->timeValue!=0)
                {
                    playInfo->timerId = uTimerAddSec(bcastMediaTimeout, playInfo, playInfo->timeValue);
                }
            }
            
            logDebug(bcastMainLogName, "%s remote play ring success streamId=%d \n", __FUNCTION__, playInfo->streamId);
        }
    }

    if (playPrompt)
    {
        playInfo->playPrompt = PROMPT_PLAYING;
    }
    return OK;
}

STATIC status_t bcastMediaLocalPlay()
{
    bcastPlayInfo_t *playInfo=NULL;
    int32_t pos = 0;
    mmStreamParam_t *streamParam = NULL;

    if (bcastContextInfo->status == BCAST_STATUS_CALL_PAUSE)
    {
        return OK;
    }

    if (bcastMediaHaveLocalPlay())
    {
        logInfo(bcastMainLogName, "%s already local play.\n", __FUNCTION__);
        return OK;
    }

    while (!uListEol(bcastContextInfo->playList, pos))
    {
        playInfo = uListGet(bcastContextInfo->playList, pos);
        if (playInfo && playInfo->status!=BCAST_PLAYING)
        {
            logInfo(bcastMainLogName, "%s source %s index %d local play .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
            if (playInfo->status == BCAST_PLAY_PAUSE)
            {
                if (bcastMediaPlay(playInfo) == ERROR)
                {
                    logWarn(bcastMainLogName, "%s source %s index %d play fail .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                    bcastMediaDel(playInfo);
                }
                else
                {
                    break;
                }
            }
            else
            {
                streamParam = mmStreamGetParam(playInfo->streamId);
                if (streamParam)
                {
                    streamParam->playToLocal = 1;
                    streamParam->direction = MM_DIR_SENDRECV;
                    mmStreamUpdate(playInfo->streamId, streamParam);
                    mmStreamParamDestroy(streamParam);
                    playInfo->status = BCAST_PLAYING;
                    break;
                }
                else
                {
                    logWarn(bcastMainLogName, "%s source %s index %d streamParam get fail .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                    bcastMediaStop(playInfo);
                    bcastMediaDel(playInfo);
                }
            }
        }
        pos++;
    }
    
    return OK;
}

bool_t bcastPlayRingStateGet(bcastSourceType_e source,int32_t listIndex)
{
    int32_t pos = 0;
    bcastPlayInfo_t *playInfo = NULL;

    while (!uListEol(bcastContextInfo->playList, pos))
    {
        playInfo = uListGet(bcastContextInfo->playList, pos);
        if (!playInfo)
        {
            pos++;
            continue;
        }
        if (playInfo->source == source && playInfo->listIndex == listIndex)
        {
            logDebug(bcastMainLogName, "%s: Playing item found (listIndex=%d)",__FUNCTION__, playInfo->listIndex);
            return TRUE;
        }
        pos++;
    }
    return FALSE;
}

STATIC void bcastMediaStopSource(bcastSourceType_e source, int32_t listIndex)
{
    int32_t pos = 0;
    bcastPlayInfo_t *playInfo = NULL;
    bool_t localNeedResumt = FALSE;

    while (!uListEol(bcastContextInfo->playList, pos))
    {
        playInfo = uListGet(bcastContextInfo->playList, pos);
        if (playInfo)
        {
            if (source != BCAST_SOURCE_MAX)
            {
                if (playInfo->source != source)
                {
                    pos++;
                    continue;
                }
                if (listIndex!=-1 && playInfo->listIndex!=listIndex)
                {
                    pos++;
                    continue;
                }
            }
            
            logInfo(bcastMainLogName, "%s remove source %s listIndex=%d\n", __FUNCTION__, bcastSourceStrGet(source), listIndex);
            if (playInfo->status==BCAST_PLAYING && playInfo->playType!=BCAST_PLAY_FILE_REMOTE)
            {
                localNeedResumt = TRUE;
            }
            bcastMediaStop(playInfo);
            uListRemove(bcastContextInfo->playList, pos);
            bcastPlayInfoFree(playInfo);
            continue;
        }
        pos++;
    }

    if (localNeedResumt)
    {
        bcastMediaLocalPlay();
    }

    return ;
}

STATIC status_t bcastMediaCallResume()
{
    bcastPlayInfo_t *playInfo=NULL;
    int32_t pos = 0;
    int32_t localResume = 0;
    mmStreamParam_t *streamParam = NULL;

    if (bcastContextInfo->status != BCAST_STATUS_CALL_PAUSE)
    {
        return OK;
    }
    bcastContextInfo->status = BCAST_STATUS_NORMAL;

    logInfo(bcastMainLogName, "%s resume process .\n", __FUNCTION__);

    while (!uListEol(bcastContextInfo->playList, pos))
    {
        playInfo = uListGet(bcastContextInfo->playList, pos);
        if (playInfo && playInfo->status!=BCAST_PLAYING)
        {
            if (playInfo->source == BCAST_SOURCE_LINEIN)
            {
                if (playInfo->playType==BCAST_PLAY_FILE_REMOTE || !localResume)
                {                    
                    if (bcastMediaPlay(playInfo) == OK)
                    {
                        logInfo(bcastMainLogName, "%s source %s index %d resume .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                        if (playInfo->playType == BCAST_PLAY_FILE_LOCAL)
                        {
                            localResume = 1;
                        }
                    }
                    else
                    {
                        logInfo(bcastMainLogName, "%s source %s index %d resume fail .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                        bcastMediaDel(playInfo);
                    }
                }
            }
            else if (playInfo->playType != BCAST_PLAY_FILE_REMOTE && !localResume)
            {
                if (playInfo->playType == BCAST_PLAY_FILE_LOCAL)
                {
                    if (bcastMediaPlay(playInfo) == OK)
                    {
                        logInfo(bcastMainLogName, "%s source %s index %d resume .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                        localResume = 1;
                    }
                    else
                    {
                        logInfo(bcastMainLogName, "%s source %s index %d resume fail .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                        bcastMediaDel(playInfo);
                    }
                }
                else
                {
                    logInfo(bcastMainLogName, "%s source %s index %d resume local .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                    streamParam = mmStreamGetParam(playInfo->streamId);
                    if (streamParam)
                    {
                        streamParam->direction = MM_DIR_SENDRECV;
                        mmStreamUpdate(playInfo->streamId, streamParam);
                        mmStreamParamDestroy(streamParam);
                        playInfo->status = BCAST_PLAYING;
                        localResume = 1;
                    }
                    else
                    {
                        logWarn(bcastMainLogName, "%s source %s index %d streamParam get fail .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                        bcastMediaStop(playInfo);
                        bcastMediaDel(playInfo);
                    }
                }                     
            }
        }
        pos++;
    }
    
    return OK;
}

STATIC status_t bcastMediaCallPause()
{
    bcastPlayInfo_t *playInfo=NULL;
    int32_t pos = 0;
    mmStreamParam_t *streamParam = NULL;

    if (bcastContextInfo->status == BCAST_STATUS_CALL_PAUSE)
    {
        return OK;
    }
    bcastContextInfo->status = BCAST_STATUS_CALL_PAUSE;
    
    logInfo(bcastMainLogName, "%s pause process .\n", __FUNCTION__);

    while (!uListEol(bcastContextInfo->playList, pos))
    {
        playInfo = uListGet(bcastContextInfo->playList, pos);
        if (playInfo && playInfo->status==BCAST_PLAYING)
        {
            if (playInfo->source == BCAST_SOURCE_LINEIN || playInfo->playType == BCAST_PLAY_FILE_LOCAL)
            {
                logInfo(bcastMainLogName, "%s source %s index %d pause.\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                bcastMediaStop(playInfo);
                playInfo->status = BCAST_PLAY_PAUSE;
            }
            else if (playInfo->playType == BCAST_PLAY_FILE_BOTH)
            {
                logInfo(bcastMainLogName, "%s source %s index %d local pause.\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                streamParam = mmStreamGetParam(playInfo->streamId);
                if (streamParam)
                {
                    streamParam->direction = MM_DIR_SENDONLY;
                    mmStreamUpdate(playInfo->streamId, streamParam);
                    mmStreamParamDestroy(streamParam);
                    playInfo->status = BCAST_PLAY_LOCAL_PAUSE;
                }
                else
                {
                    logWarn(bcastMainLogName, "%s streamParam get fail .\n", __FUNCTION__);
                    bcastMediaStop(playInfo);
                    bcastMediaDel(playInfo);
                }
            }
        }
        pos++;
    }
    
    return OK;
}

STATIC status_t bcastMediaSipProcess(bool_t start, int32_t listIndex, char *recordPath)
{
    bcastSipConf_t sipInfo, *tempSipInfo;
    bcastPatternConf_t patternInfo;
    bcastPlayInfo_t *playInfo;
    char fileArray[BCAST_RING_LIST_MAX][FILE_NAME_LEN_MAX];
    int32_t fileNum;
    char *file = NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    int32_t i = 0;
    
    logInfo(bcastMainLogName, "%s start=%d listIndex=%d .\n", __FUNCTION__, start, listIndex);
   
    if (start)
    {
        bcastMediaStopSource(BCAST_SOURCE_SIP, listIndex);
        
        memset(&sipInfo, 0, sizeof(bcastSipConf_t));
        tempSipInfo = bcastConfSipInfoGetByIndex(listIndex, &sipInfo);
        if (!tempSipInfo)
        {
            logWarn(bcastMainLogName, "%s sipInfo get fail .\n", __FUNCTION__);
            return ERROR;
        }

        if (!sipInfo.patternIndex)
        {
            logWarn(bcastMainLogName, "%s pattern index error .\n", __FUNCTION__);
            return ERROR;
        } 

        if (sipInfo.direction!=BCAST_DIR_LOCAL && !sipInfo.destIndex)
        {
            logWarn(bcastMainLogName, "%s dest index fail \n", __FUNCTION__);
            return ERROR;
        }
        
        playInfo = uMalloc(sizeof(bcastPlayInfo_t));
        if (!playInfo)
        {
            logWarn(bcastMainLogName, "%s playInfo malloc error .\n", __FUNCTION__);
            return ERROR;
        }
        
        playInfo->source = BCAST_SOURCE_SIP;
        playInfo->listIndex = listIndex;
        playInfo->streamId = -1;
        playInfo->fileList = uListInit(FALSE);
        if (strlen(sipInfo.ringType) && strcmp(sipInfo.ringType, "0"))
        {
            uStrSafeCopy(playInfo->promptTone, FILE_NAME_LEN_MAX, sipInfo.ringType);
        }

        if (recordPath && strlen(recordPath))
        {
            uStrSafeCopy(playInfo->recordPath, FILE_PATH_LEN_MAX, recordPath);
        }
        else
        {
            memset(&patternInfo, 0, sizeof(bcastPatternConf_t));
            bcastConfPatternInfoGetByIndex(sipInfo.patternIndex, &patternInfo);
            if (strlen(patternInfo.ringType) == 0)
            {
                bcastPlayInfoFree(playInfo);
                logWarn(bcastMainLogName, "%s ring list empty .\n", __FUNCTION__);
                return ERROR;
            }
            
            fileNum = uStrListGet(patternInfo.ringType, fileArray, BCAST_RING_LIST_MAX, FILE_NAME_LEN_MAX, ';');
            i = 0;
            while (i < fileNum)
            {
                memset(fullPath, 0, FILE_PATH_LEN_MAX);
                pfmRingNameCheck(fileArray[i], fullPath);
                if (strlen(fullPath))
                {
                    file = uStrGetCopy(fileArray[i]);
                    uListAppend(playInfo->fileList, (addr_t)file);
                }
                else
                {
                    logWarn(bcastMainLogName, "%s file [%s] not exist .\n", __FUNCTION__, fileArray[i]);
                }
                i++;
            }
            
            if (uListSize(playInfo->fileList) <= 0)
            {
                bcastPlayInfoFree(playInfo);
                logWarn(bcastMainLogName, "%s fileList empty .\n", __FUNCTION__);
                return ERROR;
            }
        }

        playInfo->playMode = sipInfo.ringMode;
        playInfo->timeValue = sipInfo.ringModeValue;
        
        if (sipInfo.direction == BCAST_DIR_LOCAL)
        {
            playInfo->playType = BCAST_PLAY_FILE_LOCAL;
        }
        else if (sipInfo.direction == BCAST_DIR_REMOTE)
        {
            playInfo->playType = BCAST_PLAY_FILE_REMOTE;
        }
        else
        {
            playInfo->playType = BCAST_PLAY_FILE_BOTH;
        }

        bcastConfDestInfoGetByIndex(sipInfo.destIndex, &playInfo->destInfo);
        if (bcastMediaPlay(playInfo) == OK)
        {
            uListAppend(bcastContextInfo->playList, playInfo);
        }
        else
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s play fail .\n", __FUNCTION__);
        }
    }
    else
    {
        bcastMediaStopSource(BCAST_SOURCE_SIP, -1);
    }

    return OK;
}

STATIC status_t bcastMediaScheduleProcess(bool_t start, int32_t listIndex)
{
    bcastTimePlanConf_t timeplanInfo, *tempTimeplanInfo;
    bcastPatternConf_t patternInfo;
    bcastPlayInfo_t *playInfo;
    char fileArray[BCAST_RING_LIST_MAX][FILE_NAME_LEN_MAX];
    int32_t fileNum;
    char *file = NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    int32_t i = 0;
    
    logInfo(bcastMainLogName, "%s start=%d listIndex=%d .\n", __FUNCTION__, start, listIndex);    
    
    if (start)
    {
        bcastMediaStopSource(BCAST_SOURCE_SHEDULE, listIndex);
        
        memset(&timeplanInfo, 0, sizeof(bcastTimePlanConf_t));
        tempTimeplanInfo = bcastConfTimeplanInfoGetByIndex(listIndex, &timeplanInfo);
        if (!tempTimeplanInfo)
        {
            logWarn(bcastMainLogName, "%s sipInfo get fail .\n", __FUNCTION__);
            return ERROR;
        }
        
        if (!timeplanInfo.patternIndex)
        {
            logWarn(bcastMainLogName, "%s pattern index error .\n", __FUNCTION__);
            return ERROR;
        }

        if (timeplanInfo.direction!=BCAST_DIR_LOCAL && !timeplanInfo.destIndex)
        {
            logWarn(bcastMainLogName, "%s dest index fail \n", __FUNCTION__);
            return ERROR;
        }
        
        playInfo = uMalloc(sizeof(bcastPlayInfo_t));
        if (!playInfo)
        {
            logWarn(bcastMainLogName, "%s playInfo malloc error .\n", __FUNCTION__);
            return ERROR;
        }
        playInfo->source = BCAST_SOURCE_SHEDULE;
        playInfo->listIndex = listIndex;
        playInfo->streamId = -1;
        playInfo->fileList = uListInit(FALSE);
        if (timeplanInfo.ringType && strlen(timeplanInfo.ringType) && strcmp(timeplanInfo.ringType, "0"))
        {
            uStrSafeCopy(playInfo->promptTone, FILE_NAME_LEN_MAX, timeplanInfo.ringType);
        }

        memset(&patternInfo, 0, sizeof(bcastPatternConf_t));
        bcastConfPatternInfoGetByIndex(timeplanInfo.patternIndex, &patternInfo);
        if (strlen(patternInfo.ringType) == 0)
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s ring list empty .\n", __FUNCTION__);
            return ERROR;
        }
        fileNum = uStrListGet(patternInfo.ringType, fileArray, BCAST_RING_LIST_MAX, FILE_NAME_LEN_MAX, ';');
        i = 0;
        while (i < fileNum)
        {
            memset(fullPath, 0, FILE_PATH_LEN_MAX);
            pfmRingNameCheck(fileArray[i], fullPath);
            if (strlen(fullPath))
            {
                file = uStrGetCopy(fileArray[i]);
                uListAppend(playInfo->fileList, (addr_t)file);
            }
            else
            {
                logWarn(bcastMainLogName, "%s file [%s] not exist .\n", __FUNCTION__, fileArray[i]);
            }
            i++;
        }
        if (uListSize(playInfo->fileList) <= 0)
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s fileList empty .\n", __FUNCTION__);
            return ERROR;
        }

        playInfo->playMode = timeplanInfo.ringMode;
        playInfo->timeValue = timeplanInfo.ringModeValue;
        
        if (timeplanInfo.direction == BCAST_DIR_LOCAL)
        {
            playInfo->playType = BCAST_PLAY_FILE_LOCAL;
        }
        else if (timeplanInfo.direction == BCAST_DIR_REMOTE)
        {
            playInfo->playType = BCAST_PLAY_FILE_REMOTE;
        }
        else
        {
            playInfo->playType = BCAST_PLAY_FILE_BOTH;
        }

        bcastConfDestInfoGetByIndex(timeplanInfo.destIndex, &playInfo->destInfo);

        if (bcastMediaPlay(playInfo) == OK)
        {
            uListAppend(bcastContextInfo->playList, playInfo);
        }
        else
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s play fail .\n", __FUNCTION__);
        }
    }
    else
    {
        bcastMediaStopSource(BCAST_SOURCE_SHEDULE, -1);
    }

    return OK;
}

STATIC status_t bcastMediaCommondProcess(bool_t start, int32_t listIndex)
{
    bcastCommandConf_t cmdInfo, *tempCmdInfo;
    bcastPatternConf_t patternInfo;
    bcastPlayInfo_t *playInfo;
    char fileArray[BCAST_RING_LIST_MAX][FILE_NAME_LEN_MAX];
    int32_t fileNum;
    char *file = NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    int32_t i = 0;
    
    logInfo(bcastMainLogName, "%s start=%d listIndex=%d .\n", __FUNCTION__, start, listIndex);

    if (start)
    {
        bcastMediaStopSource(BCAST_SOURCE_COMMOND, listIndex);
        
        memset(&cmdInfo, 0, sizeof(bcastCommandConf_t));
        tempCmdInfo = bcastConfCommandInfoGetByIndex(listIndex, &cmdInfo);
        if (!tempCmdInfo)
        {
            logWarn(bcastMainLogName, "%s cmdInfo get fail .\n", __FUNCTION__);
            return ERROR;
        }
        
        if (!cmdInfo.patternIndex)
        {
            logWarn(bcastMainLogName, "%s pattern index error .\n", __FUNCTION__);
            return ERROR;
        }

        if (cmdInfo.direction!=BCAST_DIR_LOCAL && !cmdInfo.destIndex)
        {
            logWarn(bcastMainLogName, "%s dest index fail \n", __FUNCTION__);
            return ERROR;
        }
        
        playInfo = uMalloc(sizeof(bcastPlayInfo_t));
        if (!playInfo)
        {
            logWarn(bcastMainLogName, "%s playInfo malloc error .\n", __FUNCTION__);
            return ERROR;
        }
        
        playInfo->source = BCAST_SOURCE_COMMOND;
        playInfo->listIndex = listIndex;
        playInfo->streamId = -1;
        playInfo->fileList = uListInit(FALSE);
        if (strlen(cmdInfo.ringType) && strcmp(cmdInfo.ringType, "0"))
        {
            uStrSafeCopy(playInfo->promptTone, FILE_NAME_LEN_MAX, cmdInfo.ringType);
        }

        memset(&patternInfo, 0, sizeof(bcastPatternConf_t));
        bcastConfPatternInfoGetByIndex(cmdInfo.patternIndex, &patternInfo);
        if (strlen(patternInfo.ringType) == 0)
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s ring list empty .\n", __FUNCTION__);
            return ERROR;
        }
        fileNum = uStrListGet(patternInfo.ringType, fileArray, BCAST_RING_LIST_MAX, FILE_NAME_LEN_MAX, ';');
        i = 0;
        while (i < fileNum)
        {
            memset(fullPath, 0, FILE_PATH_LEN_MAX);
            pfmRingNameCheck(fileArray[i], fullPath);
            if (strlen(fullPath))
            {
                file = uStrGetCopy(fileArray[i]);
                uListAppend(playInfo->fileList, (addr_t)file);
            }
            else
            {
                logWarn(bcastMainLogName, "%s file [%s] not exist .\n", __FUNCTION__, fileArray[i]);
            }
            i++;
        }
        if (uListSize(playInfo->fileList) <= 0)
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s fileList empty .\n", __FUNCTION__);
            return ERROR;
        }

        playInfo->playMode = cmdInfo.ringMode;
        playInfo->timeValue = cmdInfo.ringModeValue;
        
        if (cmdInfo.direction == BCAST_DIR_LOCAL)
        {
            playInfo->playType = BCAST_PLAY_FILE_LOCAL;
        }
        else if (cmdInfo.direction == BCAST_DIR_REMOTE)
        {
            playInfo->playType = BCAST_PLAY_FILE_REMOTE;
        }
        else
        {
            playInfo->playType = BCAST_PLAY_FILE_BOTH;
        }

        bcastConfDestInfoGetByIndex(cmdInfo.destIndex, &playInfo->destInfo);

        if (bcastMediaPlay(playInfo) == OK)
        {
            uListAppend(bcastContextInfo->playList, playInfo);
        }
        else
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s play fail .\n", __FUNCTION__);
        }
    }
    else
    {
        bcastMediaStopSource(BCAST_SOURCE_COMMOND, -1);
    }

    return OK;
}

STATIC status_t bcastMediaLineinProcess(bool_t start, bcastSourceType_e ctrlSource, int32_t listIndex)
{
    bcastPlayInfo_t *playInfo;
    int32_t destIndex = 0;
    int32_t ret;
    char ringType[FILE_NAME_LEN_MAX];
    int32_t direction = BCAST_DIR_LOCAL;
    
    logInfo(bcastMainLogName, "%s start=%d .\n", __FUNCTION__, start);

    bcastMediaStopSource(BCAST_SOURCE_LINEIN, -1);
    
    if (start)
    {
        memset(ringType, 0, sizeof(ringType));
        if (ctrlSource == BCAST_SOURCE_LINEIN)
        {
            direction = bcastConfigLineinDirectionGet();
            if (direction != BCAST_DIR_LOCAL)
            {
                destIndex = bcastConfLineinDestIndexGet();
            }
            bcastConfLineinPlaytypeGet(ringType, FILE_NAME_LEN_MAX);
        }
        else if (ctrlSource == BCAST_SOURCE_SIP)
        {
            bcastSipConf_t *sipInfo = bcastConfSipInfoGetByIndex(listIndex, NULL);
            if (!sipInfo)
            {
                logWarn(bcastMainLogName, "%s sipInfo get fail .\n", __FUNCTION__);
                return ERROR;
            }
            
            direction = sipInfo->direction;
            if (direction != BCAST_DIR_LOCAL)
            {
                destIndex = sipInfo->destIndex;
            }
            uStrSafeCopy(ringType, FILE_NAME_LEN_MAX, sipInfo->ringType);
        }
        else if (ctrlSource == BCAST_SOURCE_COMMOND)
        {
            bcastCommandConf_t *cmdInfo = bcastConfCommandInfoGetByIndex(listIndex, NULL);
            if (!cmdInfo)
            {
                logWarn(bcastMainLogName, "%s cmdInfo get fail .\n", __FUNCTION__);
                return ERROR;
            }
            
            direction = cmdInfo->direction;
            if (direction != BCAST_DIR_LOCAL)
            {
                destIndex = cmdInfo->destIndex;
            }
            uStrSafeCopy(ringType, FILE_NAME_LEN_MAX, cmdInfo->ringType);
        }
        else
        {
            logInfo(bcastMainLogName, "%s do nothing .\n", __FUNCTION__);
            return ERROR;
        }

        if (direction!=BCAST_DIR_LOCAL && !destIndex)
        {
            logWarn(bcastMainLogName, "%s destIndex fail .\n", __FUNCTION__);
            return ERROR;
        }

        playInfo = uMalloc(sizeof(bcastPlayInfo_t));
        if (!playInfo)
        {
            logWarn(bcastMainLogName, "%s playInfo malloc error .\n", __FUNCTION__);
            return ERROR;
        }
        
        playInfo->source = BCAST_SOURCE_LINEIN;
        playInfo->streamId = -1;
        uStrSafeCopy(playInfo->promptTone, FILE_NAME_LEN_MAX, ringType);
        
        if (direction == BCAST_DIR_LOCAL)
        {
            playInfo->playType = BCAST_PLAY_FILE_LOCAL;
        }
        else
        {
            playInfo->playType = BCAST_PLAY_FILE_REMOTE;
            bcastConfDestInfoGetByIndex(destIndex, &playInfo->destInfo);
        }

        if (bcastMediaPlay(playInfo) == OK)
        {
            uListAppend(bcastContextInfo->playList, playInfo);
        }
        else
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s play fail .\n", __FUNCTION__);
        }
    }

    return OK;
}

STATIC status_t bcastMediaKeyProcess(bool_t start, int32_t listIndex)
{
    bcastKeyConfig_t keyInfo, *tempKeyInfo;
    bcastPatternConf_t patternInfo;
    bcastPlayInfo_t *playInfo;
    char fileArray[BCAST_RING_LIST_MAX][FILE_NAME_LEN_MAX];
    int32_t fileNum;
    char *file = NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    int32_t i = 0;
    
    logInfo(bcastMainLogName, "%s start=%d listIndex=%d .\n", __FUNCTION__, start, listIndex);

    if (start)
    {
        bcastMediaStopSource(BCAST_SOURCE_KEY, listIndex);
        memset(&keyInfo, 0, sizeof(bcastKeyConfig_t));
        tempKeyInfo = bcastConfKeyInfoGetByIndex(listIndex, &keyInfo);
        if (!tempKeyInfo)
        {
            logWarn(bcastMainLogName, "%s keyInfo get fail .\n", __FUNCTION__);
            return ERROR;
        }
        
        if (!keyInfo.patternIndex)
        {
            logWarn(bcastMainLogName, "%s pattern index error .\n", __FUNCTION__);
            return ERROR;
        }

        if (keyInfo.direction!=BCAST_DIR_LOCAL && !keyInfo.destIndex)
        {
            logWarn(bcastMainLogName, "%s dest index fail \n", __FUNCTION__);
            return ERROR;
        }

        playInfo = uMalloc(sizeof(bcastPlayInfo_t));
        if (!playInfo)
        {
            logWarn(bcastMainLogName, "%s playInfo malloc error .\n", __FUNCTION__);
            return ERROR;
        }

        playInfo->source = BCAST_SOURCE_KEY;
        playInfo->listIndex = listIndex;
        playInfo->streamId = -1;
        playInfo->fileList = uListInit(FALSE);
        if (keyInfo.ringType && strlen(keyInfo.ringType) && strcmp(keyInfo.ringType, "0"))
        {
            uStrSafeCopy(playInfo->promptTone, FILE_NAME_LEN_MAX, keyInfo.ringType);
        }

        memset(&patternInfo, 0, sizeof(bcastPatternConf_t));
        bcastConfPatternInfoGetByIndex(keyInfo.patternIndex, &patternInfo);
        if (strlen(patternInfo.ringType) == 0)
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s ring list empty .\n", __FUNCTION__);
            return ERROR;
        }
        fileNum = uStrListGet(patternInfo.ringType, fileArray, BCAST_RING_LIST_MAX, FILE_NAME_LEN_MAX, ';');
        i = 0;
        while (i < fileNum)
        {
            memset(fullPath, 0, FILE_PATH_LEN_MAX);
            pfmRingNameCheck(fileArray[i], fullPath);
            if (strlen(fullPath))
            {
                file = uStrGetCopy(fileArray[i]);
                uListAppend(playInfo->fileList, (addr_t)file);
            }
            else
            {
                logWarn(bcastMainLogName, "%s file [%s] not exist .\n", __FUNCTION__, fileArray[i]);
            }
            i++;
        }
        if (uListSize(playInfo->fileList) <= 0)
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s fileList empty .\n", __FUNCTION__);
            return ERROR;
        }

        playInfo->playMode = keyInfo.ringMode;
        playInfo->timeValue = keyInfo.ringModeValue;
        
        if (keyInfo.direction == BCAST_DIR_LOCAL)
        {
            playInfo->playType = BCAST_PLAY_FILE_LOCAL;
        }
        else if (keyInfo.direction == BCAST_DIR_REMOTE)
        {
            playInfo->playType = BCAST_PLAY_FILE_REMOTE;
        }
        else
        {
            playInfo->playType = BCAST_PLAY_FILE_BOTH;
        }

        bcastConfDestInfoGetByIndex(keyInfo.destIndex, &playInfo->destInfo);

        if (bcastMediaPlay(playInfo) == OK)
        {
            uListAppend(bcastContextInfo->playList, playInfo);
        }
        else
        {
            bcastPlayInfoFree(playInfo);
            logWarn(bcastMainLogName, "%s play fail .\n", __FUNCTION__);
        }
    }
    else
    {
        bcastMediaStopSource(BCAST_SOURCE_KEY, -1);
    }

    return OK;
}



STATIC status_t bcastMediaEventProcess(bcastMediaEvent_t *eventInfo)
{
    logInfo(bcastMainLogName, "%s source=%s, current status %s.\n", __FUNCTION__, bcastSourceStrGet(eventInfo->source), bcastStatusStrGet(bcastContextInfo->status));

    if (BCAST_SOURCE_SIP == eventInfo->source)
    {
        bcastMediaSipProcess(eventInfo->start, eventInfo->listIndex, eventInfo->recordPath);
    }
    else if (BCAST_SOURCE_SHEDULE == eventInfo->source)
    {
        bcastMediaScheduleProcess(eventInfo->start, eventInfo->listIndex);
    }
    else if (BCAST_SOURCE_COMMOND == eventInfo->source)
    {
        bcastMediaCommondProcess(eventInfo->start, eventInfo->listIndex);
    }
    else if (BCAST_SOURCE_LINEIN == eventInfo->source)
    {
        bcastMediaLineinProcess(eventInfo->start, eventInfo->ctrlSource, eventInfo->listIndex);
    }
    else if (BCAST_SOURCE_KEY == eventInfo->source)
    {
        bcastMediaKeyProcess(eventInfo->start, eventInfo->listIndex);
    }
    
    return OK;
}

STATIC status_t bcastNotifyEventProcess(bcastNotifyEvent_t *eventInfo)
{
    bcastPlayInfo_t *playInfo = NULL;
    int32_t pos=0, size=0;
    char *file;
    char fullPath[FILE_PATH_LEN_MAX];

    if (uListSize(bcastContextInfo->playList) == 0)
    {
        return OK;
    }

    playInfo = bcastMediaGetByNotify(eventInfo);
    if (!playInfo)
    {
        logInfo(bcastMainLogName, "%s streamId %d ring [%s] playInfo Not found .\n", __FUNCTION__, eventInfo->streamId, eventInfo->ringPath);
        return OK;
    }

    logInfo(bcastMainLogName, "%s source %s index %d ring [%s] finish. streamId=%d\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex, eventInfo->ringPath, eventInfo->streamId);

    bcastMediaStop(playInfo);
    if (playInfo->playPrompt == PROMPT_PLAYING)
    {
        playInfo->playPrompt = PROMPT_PLAY_COMPLETE;
    }
    else
    {
        if (playInfo->source==BCAST_SOURCE_SIP &&  strlen(playInfo->recordPath))
        {
            playInfo->playTimes++;
            if (playInfo->playMode==BC_PLAY_MODE_TIMES  && playInfo->timeValue!=0 && playInfo->playTimes>=playInfo->timeValue )
            {
                logInfo(bcastMainLogName, "%s source %s index %d Play limit %d reached .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex, playInfo->playTimes);
                bcastMediaDel(playInfo);
                bcastMediaLocalPlay();
                return OK;
            }
        }
        else 
        {
            size = uListSize(playInfo->fileList);
            playInfo->curPlayIndex++;
            pos = playInfo->curPlayIndex;
            while (pos < size)
            {
                file = uListGet(playInfo->fileList, pos);
                if (file)
                {
                    memset(fullPath, 0, FILE_PATH_LEN_MAX);
                    pfmRingNameCheck(file, fullPath);
                    if (strlen(fullPath))
                    {
                        break;
                    }
                }
                pos++;
            }
            
            if (pos >= size)
            {
                playInfo->playTimes++;
                if (playInfo->playMode==BC_PLAY_MODE_TIMES && playInfo->timeValue!=0 && playInfo->playTimes>=playInfo->timeValue)
                {
                    logInfo(bcastMainLogName, "%s source %s index %d Play limit %d reached .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex, playInfo->playTimes);
                    bcastMediaDel(playInfo);
                    bcastMediaLocalPlay();
                    return OK;
                }
                pos = 0;
                while (pos < playInfo->curPlayIndex)
                {
                    file = uListGet(playInfo->fileList, pos);
                    if (file)
                    {
                        memset(fullPath, 0, FILE_PATH_LEN_MAX);
                        pfmRingNameCheck(file, fullPath);
                        if (strlen(fullPath))
                        {
                            break;
                        }
                    }
                    pos++;
                }
                
                if (pos >= playInfo->curPlayIndex)
                {
                    logWarn(bcastMainLogName, "%s source %s index %d play file not exist.\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
                    bcastMediaDel(playInfo);
                    bcastMediaLocalPlay();
                    return OK;
                }
            }

            playInfo->curPlayIndex = pos;
        }
    }
    
    if (bcastMediaPlay(playInfo) == ERROR)
    {
        logWarn(bcastMainLogName, "%s source %s index %d play fail .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);
        bcastMediaDel(playInfo);
        bcastMediaLocalPlay();
    }

    return OK;
}

STATIC status_t bcastTimeoutEventProcess(bcastPlayInfo_t *playInfo)
{
    logInfo(bcastMainLogName, "%s source %s index %d .\n", __FUNCTION__, bcastSourceStrGet(playInfo->source), playInfo->listIndex);

    bcastMediaStop(playInfo);

    bcastMediaDel(playInfo);
    bcastMediaLocalPlay();

    return OK;
}

STATIC status_t bcastDtmfEventProcess(bcastDtmfEvent_t *eventInfo)
{
    bcastSipDtmfProcess(eventInfo);
    return OK;
}

STATIC status_t bcastCallEventProcess(bcastCallEvent_t *eventInfo)
{
    logDebug(bcastMainLogName, "%s chan=%d, state=%d", __FUNCTION__, eventInfo->chan, eventInfo->state);

    if (bcastContextInfo->chan==eventInfo->chan && bcastContextInfo->callState==eventInfo->state)
    {
        logDebug(bcastMainLogName, "%s state no change ", __FUNCTION__);
        return OK;
    }
    bcastContextInfo->chan = eventInfo->chan;
    bcastContextInfo->callState = eventInfo->state;

    if (eventInfo->state != CALL_STATE_IDLE)
    {
        bcastMediaCallPause();
    }

    bcastSipCallChangeProcess(eventInfo);
    
    if (eventInfo->state == CALL_STATE_IDLE)
    {
        bcastMediaCallResume();
    }

    return OK;
}

STATIC status_t bcastActiveUriEventProcess(bcastActiveUriEvent_t *eventInfo)
{
    bcastCommandRecvProcess(eventInfo->queryString);
    return OK;
}

STATIC status_t bcastKeyEventProcess(bcastKeyEvent_t *eventInfo)
{
    bcastKeyRecvProcess(eventInfo->keyType, eventInfo->status);
    return OK;
}

STATIC void bcastTaskCenter()
{
    bcastMsgInfo_t msg;

    while (TRUE)
    {
        memset(&msg, 0, sizeof(bcastMsgInfo_t));
        msgQReceive(gBcastMsgQ, (char *)&msg, sizeof(bcastMsgInfo_t), WAIT_FOREVER);
        logDebug(bcastMainLogName, "%s event=%s,currentStatue=[%s]", __FUNCTION__, bcastEventStrGet(msg.event), bcastStatusStrGet(bcastContextInfo->status));
        switch (msg.event)
        {
            case BCAST_EVENT_DTMF:
            {
                bcastDtmfEvent_t *dtmfEvent = (bcastDtmfEvent_t *)(msg.param);
                if (dtmfEvent)
                {
                    bcastDtmfEventProcess(dtmfEvent);
                }
                break;
            }
            case BCAST_EVENT_CALL:
            {
                bcastCallEvent_t *callEvent = (bcastCallEvent_t *)(msg.param);
                if (callEvent)
                {
                    bcastCallEventProcess(callEvent);
                }
                break;
            }
            case BCAST_EVENT_ACTIVE_URI:
            {
                bcastActiveUriEvent_t *uriEvent = (bcastCallEvent_t *)(msg.param);
                bcastActiveUriEventProcess(uriEvent);
                break;
            }
            case BCAST_EVENT_MEDIA:
            {
                bcastMediaEvent_t *mediaEvent = (bcastMediaEvent_t *)(msg.param);
                if (mediaEvent)
                {
                    bcastMediaEventProcess(mediaEvent);
                }
                break;
            }
            case BCAST_EVENT_NOTIFY:
            {
                bcastNotifyEvent_t *notifyEvent = (bcastNotifyEvent_t *)(msg.param);
                if (notifyEvent)
                {
                    bcastNotifyEventProcess(notifyEvent);
                }
                break;
            }
            case BCAST_EVENT_TIMEOUT:
            {
                bcastPlayInfo_t *playInfo = (bcastPlayInfo_t *)(msg.param);
                bcastTimeoutEventProcess(playInfo);
                msg.param = NULL; /*超时传的参数并非malloc的 不需要释放*/
                break;
            }
            case BCAST_EVENT_KEY:
            {
                bcastKeyEvent_t *keyEvent = (bcastKeyEvent_t *)(msg.param);
                if (keyEvent)
                {
                    bcastKeyEventProcess(keyEvent);
                }
                break;
            }
            default:
            {
                logWarn(bcastMainLogName, "event unknow");
            }
        }
        uFree(msg.param);
    }
}

status_t bcastRemoteDtmfReceivedCb(int32_t chan, vCoreKey_e dtmf)
{
    bcastMsgInfo_t msg;
    char* p;
    cfmCallInfo_t *callInfo = NULL;
    bcastDtmfEvent_t *dtmfEvent;
        
    dtmfEvent = uMalloc(sizeof(bcastDtmfEvent_t));
    if (!dtmfEvent)
    {
        logWarn(bcastMainLogName, "%s malloc fail ", __FUNCTION__);
        return ERROR;
    }
    memset(&msg, 0, sizeof(bcastMsgInfo_t));
    msg.event = BCAST_EVENT_DTMF;
    msg.param = dtmfEvent;
    dtmfEvent->chan = chan;
    dtmfEvent->dtmf = dmKeyToChar(dtmf);
    getCallInfo(chan, &callInfo);
    
    if (callInfo)
    {
        if (callInfo->callDirection == CALL_DIR_INCOMING)
        {
            if (0 > imNumberIsIp(callInfo->remoteNumber))
            { 
                uStrSafeCopy(dtmfEvent->number, E164_LEN_MAX, callInfo->remoteNumber);
            }
            else 
            { 
                p = strchr(callInfo->remoteNumber, ':');
                if (p) 
                {
                    uStrnSafeCopy(dtmfEvent->number, E164_LEN_MAX, callInfo->remoteNumber, p-callInfo->remoteNumber); 
                } 
                else 
                { 
                    uStrSafeCopy(dtmfEvent->number, E164_LEN_MAX, callInfo->remoteNumber); 
                }
            }
        }
        else
        {
            if (0 > imNumberIsIp(callInfo->dialedNumInfo.dialedNumber))
            { 
                uStrSafeCopy(dtmfEvent->number, E164_LEN_MAX, callInfo->dialedNumInfo.dialedNumber);
            }
            else 
            { 
                p = strchr(callInfo->dialedNumInfo.dialedNumber, ':');
                if (p) 
                {
                    uStrnSafeCopy(dtmfEvent->number, E164_LEN_MAX, callInfo->dialedNumInfo.dialedNumber, p-callInfo->dialedNumInfo.dialedNumber); 
                } 
                else 
                { 
                    uStrSafeCopy(dtmfEvent->number, E164_LEN_MAX, callInfo->dialedNumInfo.dialedNumber); 
                }
            }
        }
    }
    
    if (bcastMsgSend(&msg) == ERROR)
    {
        uFree(msg.param);
        logWarn(bcastMainLogName, "%s msg send error ", __FUNCTION__);
    }
    return OK;
}

STATIC status_t bcastCallInfoChangedCb(int32_t chan, cfmCallInfo_t *callInfo)
{
    bcastMsgInfo_t msg;
    bcastCallEvent_t *callEvent;
    
    //logDebug(bcastMainLogName, "%s chan=%d,status=%d", __FUNCTION__, chan, callInfo->callState); 
    if (callInfo->callState == CALL_STATE_IDLE)
    {
        releaseCall(chan, "bcast");
    }

    callEvent = uMalloc(sizeof(bcastCallEvent_t));
    if (!callEvent)
    {
        logWarn(bcastMainLogName, "%s malloc fail ", __FUNCTION__);
        return ERROR;
    }
    
    memset(&msg, 0, sizeof(bcastMsgInfo_t));
    msg.event = BCAST_EVENT_CALL;
    msg.param = callEvent;
    callEvent->chan = chan;
    callEvent->state = callInfo->callState;
    if (bcastMsgSend(&msg) == ERROR)
    {
        uFree(msg.param);
        logWarn(bcastMainLogName, "%s msg send error ", __FUNCTION__);
    }
    return OK;
}

/**
 * @brief 监听cfm按键,并将结果发给主处理任务
 * @param keyType 按键值
 * @param isDown 是按下或者抬起
 * @return OK/ERROR
 */
STATIC int32_t bcastKeyEventNotifyCb(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    bcastMsgInfo_t msg;
    bcastKeyEvent_t *keyEvent;
    keyEvent = uMalloc(sizeof(bcastKeyEvent_t));
    if (!keyEvent)
    {
        logWarn(bcastMainLogName, "%s malloc fail ", __FUNCTION__);
        return ERROR;
    }
    
    memset(&msg, 0, sizeof(bcastMsgInfo_t));
    msg.event = BCAST_EVENT_KEY;
    msg.param = keyEvent;
    keyEvent->keyType = keyType;
    keyEvent->status = status;
    if (bcastMsgSend(&msg) == ERROR)
    {
        uFree(msg.param);
        logWarn(bcastMainLogName, "%s msg send error ", __FUNCTION__);
    }
    return OK;
}

STATIC status_t bcastCallRegisterToCfm()
{
status_t ret = 0;
    cfmUiCbRegistry_t egsRegistry;
    memset(&egsRegistry, 0, sizeof(egsRegistry));
    strcpy(egsRegistry.moduleName, "bcast");
    egsRegistry.onDTMFReceived = bcastRemoteDtmfReceivedCb;
    egsRegistry.onCallInfoChanged = bcastCallInfoChangedCb;
    egsRegistry.onKeyEventNotify = bcastKeyEventNotifyCb;
    return cfmUiCbRegister(&egsRegistry);
}

STATIC status_t bcastActiveUriCb(char *url, char *queryString, char *messageType, char *messageBody, int bodyBufferLen)
{
    bcastMsgInfo_t msg;
    bcastActiveUriEvent_t *uriEvent;
    
    logDebug(bcastMainLogName, "%s ", __FUNCTION__); 
    
    uriEvent = uMalloc(sizeof(bcastActiveUriEvent_t));
    if (!uriEvent)
    {
        logWarn(bcastMainLogName, "%s malloc fail ", __FUNCTION__);
        return ERROR;
    }
    
    memset(&msg, 0, sizeof(bcastMsgInfo_t));
    msg.event = BCAST_EVENT_ACTIVE_URI;
    msg.param = uriEvent;
    uStrSafeCopy(uriEvent->queryString, URL_LEN_MAX, queryString);
    if (bcastMsgSend(&msg) == ERROR)
    {
        uFree(msg.param);
        logWarn(bcastMainLogName, "%s msg send error ", __FUNCTION__);
        return ERROR;
    }
    
    return OK;
}

STATIC status_t bcastPfmEventProcessCb(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    pfmEventChanged_t *pfmEvent = NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    char ringName[FILE_PATH_LEN_MAX];
    
    pfmEvent = (pfmEventChanged_t*)eventParam;
    if (NULL == pfmEvent)
    {
        logWarn(bcastMainLogName, "%s param invalid\n", __FUNCTION__);
        return ERROR;
    }

    //logDebug(bcastMainLogName, "%s pfmEvent=[%d]\n", __FUNCTION__, pfmEvent->type);

    switch (pfmEvent->type)
    {
        case PFM_RING_RESULT:
        {
            bcastMsgInfo_t msg;
            bcastNotifyEvent_t *notifyEvent;

            notifyEvent = uMalloc(sizeof(bcastNotifyEvent_t));
            if (!notifyEvent)
            {
                logWarn(bcastMainLogName, "%s malloc fail ", __FUNCTION__);
                return ERROR;
            }
            
            memset(&msg, 0, sizeof(bcastMsgInfo_t));
            msg.event = BCAST_EVENT_NOTIFY;
            msg.param = notifyEvent;
            notifyEvent->streamId = pfmEvent->u.ringResult.streamId;
            uStrSafeCopy(notifyEvent->ringPath, FILE_PATH_LEN_MAX, pfmEvent->u.ringResult.ringPath);

            if (bcastMsgSend(&msg) == ERROR)
            {
                uFree(msg.param);
                logWarn(bcastMainLogName, "%s msg send error ", __FUNCTION__);
            }
    
            break;
        }
        default:
        {
            break;
        }
    }
    
    return OK;
}


status_t bcastMediaAction(bcastSourceType_e source, bcastSourceType_e ctrlSource, bool_t start, int32_t listIndex, char *recordPath)
{
    bcastMsgInfo_t msg;
    bcastMediaEvent_t *mediaEvent;
    
    logDebug(bcastMainLogName, "%s source=%s,start=%d,index=%d ", __FUNCTION__, bcastSourceStrGet(source), start, listIndex); 
    
    mediaEvent = uMalloc(sizeof(bcastMediaEvent_t));
    if (!mediaEvent)
    {
        logWarn(bcastMainLogName, "%s malloc fail ", __FUNCTION__);
        return ERROR;
    }
    memset(&msg, 0, sizeof(bcastMsgInfo_t));
    msg.event = BCAST_EVENT_MEDIA;
    msg.param = mediaEvent;
    mediaEvent->source = source;
    mediaEvent->ctrlSource = ctrlSource;
    mediaEvent->start = start;
    mediaEvent->listIndex = listIndex;
    if (recordPath)
    {
        uStrSafeCopy(mediaEvent->recordPath, FILE_PATH_LEN_MAX, recordPath);
    }
    if (bcastMsgSend(&msg) == ERROR)
    {
        uFree(msg.param);
        logWarn(bcastMainLogName, "%s msg send error ", __FUNCTION__);
        return ERROR;
    }
    
    return OK;
}

STATIC int32_t bcastEventSysStartProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    uTimerAddSec(bcastScheduleInit, NULL, 5);
    uTimerAddSec(bcastLineinInit, NULL, 5);
    return 0;
}


/**
 * @brief broadcast模块的初始化
 * @return OK/ERROR
 */
status_t broadcastModuleInit()
{    
    pfmTimePlanProc_t proc;

    logInfo(bcastMainLogName, "%s ", __FUNCTION__); 
    
    bcastContextInfo = uMalloc(sizeof(bcastContextInfo_t));
    bcastContextInfo->playList = uListInit(0);
    
    webModuleInitRegister(bcastWebModuleInit);

    bcastConfigInit();
    
    gBcastMsgQ = msgQCreate(50, sizeof(bcastMsgInfo_t), MSG_Q_FIFO);

    taskSpawn("bcastTask", 100, 0, 64*1024, (FUNCPTR)bcastTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    bcastCallRegisterToCfm();   
        
    mtAddHttpGetFunc(NULL, BCAST_HTTP_API,(FUNCPTR)bcastActiveUriCb, MT_HTTP_GET_SYNC_AUTO_RSP);

    uEventCare(PFM_EVENT_REPORT_NAME, bcastPfmEventProcessCb, NULL);

    uEventCare("VCORE_START_EVENT", bcastEventSysStartProcess, NULL);

    bcastLineinCfgProcess(FALSE, BCAST_PLAY_FILE_LOCAL); /*如果开了的话，先把本地linein回环关闭*/

    logInfo(bcastMainLogName, "bcast init finished.");
    return OK;
}

