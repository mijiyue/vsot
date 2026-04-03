#include "bcastApi.h"
#include "bcastSip.h"
#include "logApi.h"
#include "mmApi.h"
#include "storageApi.h"
#include "configItemDefine.h"
#include "configApi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BCAST_DTMF_MAX_LEN           (40)
#define BCAST_DTMF_INPUT_TIMEOUT     (5)        /*单位秒*/

typedef struct
{
    int32_t chan;
    int32_t callStreamId;
    int32_t mcastStreamId;
}bcastSipMcast_t;

typedef struct
{
    bcastSipCheckType_e needCheck;
    int32_t callChan;
    char dtmfBuf[BCAST_DTMF_MAX_LEN];
    char number[E164_LEN_MAX];
    bcastSipMcast_t *sipMcast;
    int32_t recordIndex;
    char recordPath[FILE_PATH_LEN_MAX];
}bcastSipContext_t;

STATIC char *bcastSipLogName = "bcast.sip";

STATIC bcastSipContext_t sipContext;

STATIC bcastRecordCb gBcastRecordCb = NULL;

STATIC status_t bcastSipRingPathGet(bcastSipRingType_e type, char *fullPath)
{
    char fileName[FILE_NAME_LEN_MAX];
    char tmpPath[FILE_PATH_LEN_MAX];
    char language[LANGUAGE_LEN_MAX];

    if (type == BCAST_SIP_RING_INPUT)
    {
        uStrSafeCopy(fileName, FILE_NAME_LEN_MAX, BCAST_RING_INPUT);
    }
    else if (type == BCAST_SIP_RING_FAIL)
    {
        uStrSafeCopy(fileName, FILE_NAME_LEN_MAX, BCAST_RING_FAIL);
    }
    else if (type == BCAST_SIP_RING_SUCCESS)
    {
        uStrSafeCopy(fileName, FILE_NAME_LEN_MAX, BCAST_RING_SUCCESS);
    }
    else if (type == BCAST_SIP_RING_SIP_MCAST)
    {
        uStrSafeCopy(fileName, FILE_NAME_LEN_MAX, BCAST_RING_SIP_MCAST);
    }
    else if (type == BCAST_SIP_RING_RECORD_START)
    {
        uStrSafeCopy(fileName, FILE_NAME_LEN_MAX, BCAST_RING_RECORD_START);
    }
    else if (type == BCAST_SIP_RING_RECORD_STOP)
    {
        uStrSafeCopy(fileName, FILE_NAME_LEN_MAX, BCAST_RING_RECORD_STOP);
    }

    logDebug(bcastSipLogName, "%s fileName=[%s] \n", __FUNCTION__, fileName);

    /*检查用户目录*/
    memset(tmpPath, 0, sizeof(tmpPath));
    snprintf(tmpPath, sizeof(tmpPath), "%s", SDEV_ETC_USER_RING_NAME);
    if (OK == sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        return sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, fullPath);
    }
    
    memset(language, 0, sizeof(language));
    configItemValueGetWithLen(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_DEFAULTLLANGUAGE, language, sizeof(language));
    if (0 == strlen(language))
    {
        uStrSafeCopy(language, sizeof(language), "en");
    }

    /*先检查用户自定义的铃声*/
    memset(tmpPath, 0, sizeof(tmpPath));
    snprintf(tmpPath, sizeof(tmpPath), "%s/%s", SDEV_ETC_DEFALUT_RING_NAME, language);
    if (OK == sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        return sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, fullPath);
    }


    /*如果从当前语言对应目录下找不到，找英文的默认文件*/   
    if (0 != strcmp(language, "en"))
    {
        /*先检查用户自定义的铃声*/
        memset(tmpPath, 0, sizeof(tmpPath));
        snprintf(tmpPath, sizeof(tmpPath), "%s/en", SDEV_ETC_DEFALUT_RING_NAME);
        if (OK == sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_CHECK, NULL))
        {
            return sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, fullPath);
        }
    }
    
    return ERROR;
}


STATIC status_t bcastSipRingPlay(int32_t chan, bcastSipRingType_e type)
{
    char fullPath[FILE_PATH_LEN_MAX];
    
    memset(fullPath, 0, sizeof(fullPath));
    if (bcastSipRingPathGet(type, fullPath) == ERROR)
    {
        logWarn(bcastSipLogName, "%s type=%d file not exist \n", __FUNCTION__, type);
        return ERROR;
    }
    logDebug(bcastSipLogName, "%s type=%d,fullPath=[%s] \n", __FUNCTION__, type, fullPath);

    if (type == BCAST_SIP_RING_INPUT)
    {
        usleep(150*1000);
    }
    
    cfmPlayRingToRemote(chan, fullPath);
    
    return OK;
}

STATIC status_t bcastSipMcastClear()
{
    if (sipContext.sipMcast)
    {
        logInfo(bcastSipLogName, "%s clear \n", __FUNCTION__);
        
        if (sipContext.sipMcast->mcastStreamId > -1)
        {
            if (sipContext.sipMcast->callStreamId > -1)
            {
                mmStreamDetach(sipContext.sipMcast->callStreamId, sipContext.sipMcast->mcastStreamId, MM_TOPMODE_TWOWAYS);
            }

            mmDeviceDetach(sipContext.sipMcast->mcastStreamId);
            mmStreamDestroy(sipContext.sipMcast->mcastStreamId);
        }

        uFree(sipContext.sipMcast);
        sipContext.sipMcast = NULL;
    }
    
    return OK;
}

STATIC status_t bcastSipDtmfClear()
{
    logDebug(bcastSipLogName, "%s \n", __FUNCTION__);

    if (sipContext.needCheck == BCAST_SIP_CHECK_RECORD_STOP)
    {
        if (0 == access(sipContext.recordPath, 0))
        {
            logDebug(bcastSipLogName, "%s remove record file\n", __FUNCTION__);
            remove(sipContext.recordPath);
            memset(sipContext.recordPath, 0, sizeof(sipContext.recordPath));
        }
    }

    sipContext.needCheck = BCAST_SIP_CHECK_NORMAL;
    sipContext.callChan = -1;
    memset(sipContext.dtmfBuf, 0, sizeof(sipContext.dtmfBuf));
    memset(sipContext.number, 0, sizeof(sipContext.number));
    sipContext.recordIndex = 0;
    return OK;
}

STATIC bool_t bcastSipCallNeedCheck(int32_t chan)
{
    int32_t i = 1;
    int32_t listNum = bcastConfSipListNumGet();
    bcastSipConf_t *sipInfo;
    cfmCallInfo_t *callInfo = NULL;
    char number[E164_LEN_MAX];
    char *str;
    bool_t ret = FALSE;
    
    getCallInfo(chan, &callInfo);
    if (callInfo)
    {
        if (callInfo->callDirection == CALL_DIR_INCOMING)
        {
            uStrSafeCopy(number, E164_LEN_MAX, callInfo->remoteNumber);
            str = strchr(number, ':');
            if (str)
            {
                *str = '\0';
            }
            if (!bcastConfigSipEnableGet())
            {
                logInfo(bcastSipLogName, "%s disable \n", __FUNCTION__);
                return FALSE;
            }

            while (i <= listNum)
            {
                sipInfo = bcastConfSipInfoGetByIndex(i, NULL);
                if (sipInfo && sipInfo->Enable)
                {
                    if (strlen(sipInfo->number))
                    {
                        if (strcmp(sipInfo->number, number) == 0)
                        {
                            break;
                        }
                    }
                    else
                    {
                        break;
                    }
                }
                i++;
            }
            
            if (i <= listNum)
            {
                ret = TRUE;
            }
        }
        else
        {
            ret = FALSE;
        }
    }
    else
    {
        logWarn(bcastSipLogName, "%s chan %d call info get fail \n", __FUNCTION__, chan); 
        ret = FALSE;
    }

    logDebug(bcastSipLogName, "%s remoteNumber=[%s] ret=%d \n", __FUNCTION__, number, ret);
    
    return ret;
}


STATIC bool_t bcastSipNoPasswordCheck(int32_t chan)
{
    int32_t i = 1;
    int32_t listNum = bcastConfSipListNumGet();
    bcastSipConf_t *sipInfo;
    cfmCallInfo_t *callInfo = NULL;
    char number[E164_LEN_MAX];
    char *str;

    getCallInfo(chan, &callInfo);
    if (!callInfo || callInfo->callDirection != CALL_DIR_INCOMING)
    {
        return FALSE;
    }

    uStrSafeCopy(number, E164_LEN_MAX, callInfo->remoteNumber);
    str = strchr(number, ':');
    if (str)
    {
        *str = '\0';
    }

    while (i <= listNum)
    {
        sipInfo = bcastConfSipInfoGetByIndex(i, NULL);
        if (sipInfo && sipInfo->Enable && strlen(sipInfo->DTMF) == 0)
        {
            if (strlen(sipInfo->number) == 0)
            {
                /* 列表开启了，没有号码和密码 */
                logDebug(bcastSipLogName, "%s match: no number, no password, i=%d \n", __FUNCTION__, i);
                return TRUE;
            }

            if (strcmp(sipInfo->number, number) == 0)
            {
                /* 列表开启了，号码匹配上，没有密码 */
                logDebug(bcastSipLogName, "%s match: number=[%s], no password, i=%d \n", __FUNCTION__, number, i);
                return TRUE;
            }
        }
        i++;
    }

    return FALSE;
}

STATIC bcastSipResult_e bcastSipDtmfCheck(char *dtmfBuf, char *number, int32_t *index)
{
    int32_t i = 1;
    int32_t listNum = bcastConfSipListNumGet();
    bcastSipConf_t *sipInfo;
    int32_t match = 0;

    while (i <= listNum)
    {
        sipInfo = bcastConfSipInfoGetByIndex(i, NULL);
        if (sipInfo && sipInfo->Enable)
        {
            if (strlen(sipInfo->number))
            {
                if (number && strcmp(sipInfo->number, number)==0)
                {
                    if (strlen(sipInfo->DTMF))
                    {
                        if (dtmfBuf && strcmp(sipInfo->DTMF, dtmfBuf)==0)
                        {
                            match = 1;
                        }
                    }
                    else if (!dtmfBuf || strlen(dtmfBuf)==0)
                    {
                        match = 1;
                    }
                }
            }
            else if (strlen(sipInfo->DTMF))
            {
                if (dtmfBuf && strcmp(sipInfo->DTMF, dtmfBuf) == 0)
                {
                    match = 1;
                }
            }
            else if (!dtmfBuf || strlen(dtmfBuf)==0)
            {
                match = 1;
            }

            if (match)
            {
                logDebug(bcastSipLogName, "%s i=%d,action=%d,dir=%d,pattern=%d,dest=%d \n", 
                    __FUNCTION__, i, sipInfo->action, sipInfo->direction, sipInfo->patternIndex, sipInfo->destIndex);
                *index = i;
                if (sipInfo->action == BC_ACTION_PLAY)
                {
                    if (!sipInfo->patternIndex)
                    {
                        return BCAST_SIP_FAIL;
                    }
                    
                    if (sipInfo->direction!=BCAST_DIR_LOCAL && !sipInfo->destIndex)
                    {
                        return BCAST_SIP_FAIL;
                    }

                    return BCAST_SIP_PLAY;
                }
                else if (sipInfo->action == BC_ACTION_STOP)
                {
                    return BCAST_SIP_STOP;
                }
                else if (sipInfo->action == BC_ACTION_LINEIN_ON)
                {
                    if (sipInfo->direction!=BCAST_DIR_LOCAL && !sipInfo->destIndex)
                    {
                        return BCAST_SIP_FAIL;
                    }
                    return BCAST_SIP_LINEIN_ON;
                }
                else if (sipInfo->action == BC_ACTION_LINEIN_OFF)
                {
                    return BCAST_SIP_LINEIN_OFF;
                }
                else if (sipInfo->action == BC_ACTION_MCSAT)
                {
                    if (!sipInfo->destIndex)
                    {
                        return BCAST_SIP_FAIL;
                    }
                    return BCAST_SIP_MCAST;
                } 
                else if (sipInfo->action == BC_ACTION_RECORD)
                {
                    if (sipInfo->direction!=BCAST_DIR_LOCAL && !sipInfo->destIndex)
                    {
                        return BCAST_SIP_FAIL;
                    }
                    return BCAST_SIP_RECORD;
                }
            }
        }
        i++;
    }
    
    return BCAST_SIP_FAIL;
}

STATIC status_t bcastSipConvertMcast(int32_t chan, int32_t listIndex)
{
    bcastDestConf_t *destInfo;
    bcastSipConf_t *sipInfo;
    mmCodec_e codec;
    char fmtp[MM_CODEC_DESC_LEN_MAX];
    mmDevId_t curDevId = MM_DEV_AUDIO_HANDSFREE;
    mmStreamId_t callStreamId,mcastStreamId;
    mmStreamParam_t mmStreamParam;
    sockIpAddr_t ipAddr;
    uint16_t localPort, remotePort;
    
    if (sipContext.sipMcast)
    {
        bcastSipMcastClear();
    }

    sipInfo = bcastConfSipInfoGetByIndex(listIndex, NULL);
    if (!sipInfo)
    {
        logWarn(bcastSipLogName, "%s sipInfo get error \n", __FUNCTION__);
        return ERROR;
    }
    
    destInfo = bcastConfDestInfoGetByIndex(sipInfo->destIndex, NULL);
    if (!destInfo)
    {
        logWarn(bcastSipLogName, "%s destInfo get error \n", __FUNCTION__);
        return ERROR;
    }

    logInfo(bcastSipLogName, "%s chan=%d,sipIndex=%d,dest=[%s:%d],code=%d \n", 
        __FUNCTION__, chan, listIndex, destInfo->macstAddr, destInfo->port, destInfo->codec);
    
    callStreamId = cfmGetMmStreamIdByMediaType(chan, CALL_MEDIA_TYPE_AUDIO);
    if (callStreamId < 0)
    {
        logError(bcastSipLogName, "%s callStreamId Get error \n", __FUNCTION__);
        return ERROR;
    }
    
    codec = destInfo->codec;
    localPort = mmRtpPortGet();
    remotePort = destInfo->port;
    memset(&mmStreamParam, 0, sizeof(mmStreamParam_t));

    mmStreamParam.codec = codec;
    mmStreamParam.ingressPt = mmCodecPayloadGet(codec);
    mmStreamParam.egressPt = mmStreamParam.ingressPt;

    mmStreamParam.codecInfo.codecNum = 1;
    mmStreamParam.codecInfo.codecParam[0].codec = codec;
    mmStreamParam.codecInfo.codecParam[0].ingressPt = mmStreamParam.ingressPt;
    mmStreamParam.codecInfo.codecParam[0].egressPt = mmStreamParam.egressPt;

    mmStreamParam.direction = MM_DIR_SENDONLY;
    mmStreamParam.type = MM_STREAM_AUDIO;

    memset(&ipAddr, 0, sizeof(ipAddr));
    sockIpAddrPton(destInfo->macstAddr, &ipAddr);
    if (IPVER_IPV4 == ipAddr.ver)
    {
        mmStreamParam.rtp.ver = MM_IPV4;
        mmStreamParam.rtp.remoteAddr.v4 = ntohl(ipAddr.addr.ipv4);
    }
    else if (IPVER_IPV6 == ipAddr.ver)
    {
        mmStreamParam.rtp.ver = MM_IPV6;
        memcpy(mmStreamParam.rtp.remoteAddr.v6, ipAddr.addr.ipv6, sizeof(mmStreamParam.rtp.remoteAddr.v6));
    }
    else
    {
        logError(bcastSipLogName, "%s addr [%s] error \n", __FUNCTION__, destInfo->macstAddr);
        return ERROR;
    }

    mmStreamParam.rtp.localRtpPort = localPort;
    mmStreamParam.rtp.localRtcpPort = localPort+1;
    mmStreamParam.rtp.remoteRtpPort = remotePort;
    mmStreamParam.rtp.remoteRtcpPort = remotePort+1;

    memset(fmtp, 0, sizeof(fmtp));
    mmCodecFmtpGet(curDevId, codec, fmtp);
    mmStreamParamInitWithFmtp(curDevId, &mmStreamParam, codec, fmtp);


    mcastStreamId = mmStreamCreate(&mmStreamParam);
    mmStreamParamResouceRls(&mmStreamParam);
    if (mcastStreamId < 0)
    {
        logError(bcastSipLogName, "%s mcastStreamId create error \n", __FUNCTION__, destInfo->macstAddr);
        return ERROR;
    }

    if (ERROR == mmDeviceAttach(curDevId, mcastStreamId))
    {
        logWarn(bcastSipLogName, "%s, failed to mm device attach.", __FUNCTION__);
        mmStreamDestroy(mcastStreamId);
        return ERROR;
    }

    if (ERROR == mmStreamAttach(callStreamId, mcastStreamId, MM_TOPMODE_TWOWAYS))
    {
        logWarn(bcastSipLogName, "%s, failed to mm stream attach.", __FUNCTION__);
        mmDeviceDetach(mcastStreamId);
        mmStreamDestroy(mcastStreamId);
        return ERROR;
    }
  
    cfmConfAudioBanMicSet(callStreamId, TRUE);

    sipContext.sipMcast = uMalloc(sizeof(bcastSipMcast_t));
    if (!sipContext.sipMcast)
    {
        mmStreamDetach(callStreamId, mcastStreamId, MM_TOPMODE_TWOWAYS);
        mmDeviceDetach(mcastStreamId);
        mmStreamDestroy(mcastStreamId);
        logError(bcastSipLogName, "%s malloc error \n", __FUNCTION__);
        return ERROR;
    }
    else
    {
        sipContext.sipMcast->chan = chan;
        sipContext.sipMcast->callStreamId = callStreamId;
        sipContext.sipMcast->mcastStreamId = mcastStreamId;

        mmAudioDeviceMicMute(MM_DEV_AUDIO_HANDSFREE, 1);

        if (sipInfo->direction == BCAST_DIR_REMOTE)
        {
            //mmAudioDeviceSpkSilent(MM_DEV_AUDIO_HANDSFREE, 1);
        }
    }

    return OK;
}

STATIC status_t bcastSipRecord(int32_t chan, bool_t on)
{
    int32_t callStreamId = cfmGetMmStreamIdByMediaType(chan, CALL_MEDIA_TYPE_AUDIO);
    int32_t dspStreamId = 0;

    if (callStreamId < 0)
    {
        logWarn(bcastSipLogName, "%s callStreamId Get error \n", __FUNCTION__);
        return ERROR;
    }
    
    dspStreamId = mmStreamDspStreamIdGet(callStreamId);
    if (dspStreamId < 0)
    {
        logWarn(bcastSipLogName, "%s dspStreamId Get error \n", __FUNCTION__);
        return ERROR;
    }

    logInfo(bcastSipLogName, "%s on=%d file=[%s]\n", __FUNCTION__, on, sipContext.recordPath);

    if (gBcastRecordCb)
    {
        gBcastRecordCb(dspStreamId, sipContext.recordPath, on);
    }
    return OK;
}


status_t bcastSipDtmfProcess(bcastDtmfEvent_t *dtmfInfo)
{
    int32_t index = 0;
    int32_t inputEnd = 0;
    int32_t inputLen = 0;
    bcastSipResult_e result = BCAST_SIP_FAIL;

    if (NULL == dtmfInfo)
    {
        logWarn(bcastSipLogName, "%s empty info \n", __FUNCTION__);
        return ERROR;
    }
    
    logDebug(bcastSipLogName, "%s dtmf=%c,chan=%d,number=%s\n", 
        __FUNCTION__, dtmfInfo->dtmf, dtmfInfo->chan, dtmfInfo->number);
     
    if (dtmfInfo->chan != sipContext.callChan)
    {
        logDebug(bcastSipLogName, "%s refresh \n", __FUNCTION__);
        bcastSipDtmfClear();
        sipContext.callChan = dtmfInfo->chan;
        if (bcastSipNoPasswordCheck(dtmfInfo->chan))
        {
            logInfo(bcastSipLogName, "%s %s can input \n", __FUNCTION__, dtmfInfo->number);
            sipContext.needCheck = BCAST_SIP_CHECK_NORMAL;
            uStrSafeCopy(sipContext.number, E164_LEN_MAX, dtmfInfo->number);
        }
        else if (bcastSipCallNeedCheck(dtmfInfo->chan))
        {
            logInfo(bcastSipLogName, "%s %s can input \n", __FUNCTION__, dtmfInfo->number);
            sipContext.needCheck = BCAST_SIP_CHECK_NORMAL;
            uStrSafeCopy(sipContext.number, E164_LEN_MAX, dtmfInfo->number);
        }
    }
    
    if (BCAST_SIP_CHECK_RECORD_START == sipContext.needCheck)
    {
        if ('#' == dtmfInfo->dtmf)
        {        
            char timeStr[64];
            time_t now;
            struct tm tmNow;
            
            logInfo(bcastSipLogName, "%s chan %d record start \n", __FUNCTION__, dtmfInfo->chan);
            time(&now);
            localtime_r(&now, &tmNow);
            memset(&timeStr, 0, sizeof(timeStr));
            strftime(timeStr, sizeof(timeStr), "%Y%m%d%H%M%S", &tmNow);
            sprintf(sipContext.recordPath, "%s/%s.wav", BCAST_RECORD_PATH, timeStr);
            bcastSipRecord(dtmfInfo->chan, 1);
            sipContext.needCheck = BCAST_SIP_CHECK_RECORD_STOP;
        }
        else
        {
            logInfo(bcastSipLogName, "%s wait record start, do nothing\n", __FUNCTION__, sipContext.number);
        }
        return OK;
    }
    else if (BCAST_SIP_CHECK_RECORD_STOP == sipContext.needCheck)
    {
        if ('#' == dtmfInfo->dtmf)
        {
            logInfo(bcastSipLogName, "%s chan %d record stop \n", __FUNCTION__, dtmfInfo->chan);
            bcastSipRecord(dtmfInfo->chan, 0);
            bcastSipRingPlay(dtmfInfo->chan, BCAST_SIP_RING_RECORD_STOP);
            bcastMediaAction(BCAST_SOURCE_SIP, BCAST_SOURCE_SIP, 1, sipContext.recordIndex, sipContext.recordPath);
            sipContext.needCheck = BCAST_SIP_CHECK_NORMAL;
            //closeCall(dtmfInfo->chan);
        }
        else
        {
            logInfo(bcastSipLogName, "%s wait record stop, do nothing\n", __FUNCTION__, sipContext.number);
        }
        return OK;
    }

    if ('#' == dtmfInfo->dtmf)
    {
        logDebug(bcastSipLogName, "%s Fixed character \n", __FUNCTION__);
        result = bcastSipDtmfCheck(sipContext.dtmfBuf, dtmfInfo->number, &index);
        if (result != BCAST_SIP_FAIL)
        {
            logInfo(bcastSipLogName, "%s result=%d index=%d \n", __FUNCTION__, result, index);
            if (result == BCAST_SIP_PLAY)
            {
                bcastSipRingPlay(dtmfInfo->chan, BCAST_SIP_RING_SUCCESS);
                bcastMediaAction(BCAST_SOURCE_SIP, BCAST_SOURCE_SIP, 1, index, NULL);
                //closeCall(dtmfInfo->chan);
            }
            else if (result == BCAST_SIP_STOP)
            {
                bcastSipRingPlay(dtmfInfo->chan, BCAST_SIP_RING_SUCCESS);
                bcastMediaAction(BCAST_SOURCE_SIP, BCAST_SOURCE_SIP, 0, index, NULL);
                //closeCall(dtmfInfo->chan);
            }
            else if (result == BCAST_SIP_MCAST)
            {
                bcastSipRingPlay(dtmfInfo->chan, BCAST_SIP_RING_SIP_MCAST);
                sleep(3);
                bcastSipConvertMcast(dtmfInfo->chan, index);
            }
            else if (result == BCAST_SIP_RECORD)
            {
                sipContext.needCheck = BCAST_SIP_CHECK_RECORD_START;
                sipContext.recordIndex = index;
                bcastSipRingPlay(dtmfInfo->chan, BCAST_SIP_RING_RECORD_START); 
                return OK;
            }
            else if (result == BCAST_SIP_LINEIN_ON)
            {
                bcastSipRingPlay(dtmfInfo->chan, BCAST_SIP_RING_SUCCESS);
                bcastLineinCtrl(1, BCAST_SOURCE_SIP, index);
                //closeCall(dtmfInfo->chan);
            }
            else if (result == BCAST_SIP_LINEIN_OFF)
            {
                bcastSipRingPlay(dtmfInfo->chan, BCAST_SIP_RING_SUCCESS);
                bcastLineinCtrl(0, BCAST_SOURCE_SIP, index);
                //closeCall(dtmfInfo->chan);
            }
            
            sipContext.needCheck = 0;
        }
        else
        {
            bcastSipRingPlay(dtmfInfo->chan, BCAST_SIP_RING_FAIL);
        }

        memset(sipContext.dtmfBuf, 0, sizeof(sipContext.dtmfBuf));
    }
    else
    {
        inputLen = strlen(sipContext.dtmfBuf);
        sipContext.dtmfBuf[inputLen] = dtmfInfo->dtmf;
        inputLen++;
        if (inputLen >= BCAST_DTMF_MAX_LEN-1)
        {
            logInfo(bcastSipLogName, "%s Input is too long \n", __FUNCTION__); 
            bcastSipRingPlay(dtmfInfo->chan, BCAST_SIP_RING_INPUT);
            memset(sipContext.dtmfBuf, 0, sizeof(sipContext.dtmfBuf));
        }
    }

    return OK;
}


status_t bcastSipCallChangeProcess(bcastCallEvent_t *eventInfo)
{
    int32_t ret = ERROR; 
    
    if (eventInfo->state == CALL_STATE_IDLE || eventInfo->state == CALL_STATE_ENDING)
    {
        if (eventInfo->state == CALL_STATE_IDLE)
        {
            bcastSipDtmfClear();
        }
        bcastSipMcastClear();
    }
    else if (eventInfo->state == CALL_STATE_TALKING)
    {
        bcastSipDtmfClear();
        if(bcastSipNoPasswordCheck(eventInfo->chan))
        {
            bcastRemoteDtmfReceivedCb(eventInfo->chan, KEY_POUND);
        }
        else if (bcastSipCallNeedCheck(eventInfo->chan))
        {
            logInfo(bcastSipLogName, "%s prompt input dtmf \n", __FUNCTION__); 
            bcastSipRingPlay(eventInfo->chan, BCAST_SIP_RING_INPUT);
        }
    }
    
    return ret;
}


status_t bcastRecordRegister(bcastRecordCb recordCb)
{
    gBcastRecordCb = recordCb;
    return OK;
}
