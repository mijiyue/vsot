#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <netinet/in.h>
#include <errno.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>

//#include "paApi.h"
#include "pmProtocol.h"
#include "mmApi.h"
#include "rtspCallApi.h"
#include "cfmApi.h"
#include "logApi.h"
#include "mcastApi.h"
#include "configItemDefine.h"
#include "rtspMainApi.h"
#include "cJSON.h"

STATIC const char *rtspCallLogTag = "vsot.rtspServer.call";
static rtspRtpPortInfo_t gRtpPortInfo = {0};
STATIC mmCodec_e sRtspCallCodec = MM_CODEC_G711_ALAW;

status_t rtspCloseCall(int32_t callId)
{
    return OK;
}
status_t rtspStartRing(int32_t callId, int32_t ringCode, cJSON *media)
{
    if (callId > 0)
    {
        answerCall(callId, CALL_MEDIA_TYPE_AUDIO);
    }

    return OK;
}
uint16_t rtspGetLocalRtpPort(cJSON* media)
{

    int32_t pos = 0;
    int32_t streamSize = 0;
    uint16_t sendRtpPort = 0;
    uint16_t sendRtcpPort = 0;
    char sendAddr[128] = {'0'};
    char sendAddrType[128] = {'0'};

    if (NULL == media)
    {
        return 0;
    }
#ifdef RTSP_AUDIO_BACKCHANNEL_USE_PA  
    streamSize = paMediaJsonGetStreamSize(media);
    paMediaJsonGetRtpValue(media, 0, sendAddrType, sizeof(sendAddrType), sendAddr, sizeof(sendAddr), &sendRtpPort, &sendRtcpPort);
    logDebug(rtspCallLogTag, "%s: sendAddr = %s, sendRtpPort = %d", __FUNCTION__, sendAddr, sendRtpPort);
#endif
    return sendRtpPort;

}
status_t rtspAnswerCall(int32_t callId, cJSON* media)
{
    rtspRtpPortInfo_t *pRtpPortInfo = &gRtpPortInfo;
    if (!media)
    {
        return ERROR;
    }

    /*media 处理*/
	gRtpPortInfo.localRtpPort = rtspGetLocalRtpPort(media);
    if (gRtpPortInfo.localRtpPort > 0)
    {
        uEventRaise(RTSP_LOCAL_RTP_INFO_INFORM, pRtpPortInfo, sizeof(rtspRtpPortInfo_t));
        gRtpPortInfo.state = TRUE;
    }
    
    return OK;
}
static void rtspAudioBackProtocolRegister()
{
#ifdef RTSP_AUDIO_BACKCHANNEL_USE_PA
	status_t ret = ERROR;

    paProtocolFuncSet_t rtspFunc;

    rtspFunc.closeCall = (pPaCloseCall_f)rtspCloseCall;
    rtspFunc.answerCall = (pPaAnswerCall_f)rtspAnswerCall;
    rtspFunc.startRing = (pPaCallStartRing_f)rtspStartRing;

    ret = paRegisterProtocol(PA_PROTOCOL_ONVIF, NULL, 1, 0, rtspFunc);
    paSetLineRegisterState(PA_PROTOCOL_ONVIF, 0, REGISTER_UNREGISTER, REGISTER_UNAPPLIED);
#endif

}
int32_t rtspAudioBackCallIdGet()
{
    return gRtpPortInfo.callId;
}
int32_t rtspAudioBackCallStatusGet()
{
    return gRtpPortInfo.state;
}
status_t rtspAudioBackLocalRtpPortGet(uint16_t *rtpPort)
{
    if (NULL == rtpPort)
    {
        return ERROR;
    }

    *rtpPort = gRtpPortInfo.localRtpPort;

    return OK;
}

STATIC cJSON *rtspCallNegotiateMedia()
{
    cJSON *media = NULL;
    char mime[MM_CODEC_MIME_LEN_MAX] = {'0'};

    media = paMediaJsonCreate();
    if(NULL == media)
    {
        return media;
    }

    if (ERROR == paMediaJsonAddStreamInfo(media))
    {
        cJSON_Delete(media);
        media = NULL;
        return media;
    }
	gRtpPortInfo.remoteRtpPort = mmRtpPortGet();
    paMediaJsonAddDirectionItem(media, 0, "recvonly");
    paMediaJsonAddStreamTypeItem(media, 0, "audio");
    paMediaJsonAddRtpItem(media, 0, "IP4", "127.0.0.1", gRtpPortInfo.remoteRtpPort, gRtpPortInfo.remoteRtpPort+1);
    mmCodecMimeGet(sRtspCallCodec, mime);
    paMediaJsonAddCodecInfoItem(media, 0, mime, mmCodecPayloadGet(sRtspCallCodec), "");
    logDebug(rtspCallLogTag, "%s:%d gRtpPortInfo.remoteRtpPort = %d", __FUNCTION__, __LINE__, gRtpPortInfo.remoteRtpPort);
	return media;

}

status_t rtspRecvNewInComing(bool_t isTcp)
{
#ifdef RTSP_AUDIO_BACKCHANNEL_USE_PA
    paIncoming_t remoteIncoming;

    if (gRtpPortInfo.callId > 0)
    {
        logError(rtspCallLogTag, "%s:%d gRtpPortInfo.callId = %d", __FUNCTION__, __LINE__, gRtpPortInfo.callId);
        return ERROR;
    }
    logDebug(rtspCallLogTag, "%s:%d gRtpPortInfo.callId = %d", __FUNCTION__, __LINE__, gRtpPortInfo.callId);
    memset(&remoteIncoming, 0, sizeof(paIncoming_t));

    gRtpPortInfo.callId = paCallIdCreate(PA_PROTOCOL_ONVIF);
    remoteIncoming.line = 0;
    uStrSafeCopy(remoteIncoming.remoteNumber, PA_MAX_NUMBER_LEN, "127.0.0.1");
    remoteIncoming.media = rtspCallNegotiateMedia();
    paRecvNewIncoming(gRtpPortInfo.callId, remoteIncoming);
#else
    int32_t volume = 0;
    status_t ret = ERROR;
    rtspRtpPortInfo_t *pRtpPortInfo = &gRtpPortInfo;

    if (0 == gRtpPortInfo.localRtpPort)
    {
        gRtpPortInfo.localRtpPort = mmRtpPortGet();
        if (0 == gRtpPortInfo.localRtpPort)
        {
            return ERROR;
        }
    }
    volume = configItemValueGetInteger(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_VOL);
    if (volume < 0)
    {
        volume = 5;
    }
    ret = mcastSocketCreateCmd(0, MCAST_TYPE_DYNAMIC, "127.0.0.1", gRtpPortInfo.localRtpPort, 0, volume, "rtsp");
    if (FALSE == isTcp)
    {
        uEventRaise(RTSP_LOCAL_RTP_INFO_INFORM, pRtpPortInfo, sizeof(rtspRtpPortInfo_t));
    }
#endif
    return OK;
}
status_t rtspAudioBackCloseCall()
{
    if (gRtpPortInfo.callId < 0)
    {
        logError(rtspCallLogTag, "%s:%d gRtpPortInfo.callId = %d is invalid", __FUNCTION__, __LINE__, gRtpPortInfo.callId);
        return ERROR;
    }
    logDebug(rtspCallLogTag, "%s:%d gRtpPortInfo.callId = %d", __FUNCTION__, __LINE__, gRtpPortInfo.callId);
    closeCall(gRtpPortInfo.callId);
    gRtpPortInfo.callId = -1;
    mmRtpPortFree(gRtpPortInfo.localRtpPort);
    mmRtpPortFree(gRtpPortInfo.remoteRtpPort);
    gRtpPortInfo.localRtpPort = 0;
    gRtpPortInfo.remoteRtpPort = 0;

    return OK;
}

void rtspAudioBackModuleInit()
{
#ifdef RTSP_AUDIO_BACKCHANNEL_USE_PA
    rtspAudioBackProtocolRegister();
    gRtpPortInfo.callId = -1;
#endif
}


