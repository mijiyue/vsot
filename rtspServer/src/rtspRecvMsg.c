#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <time.h>

#include "cameraApi.h"

#include "uString.h"
#include "rtspServerApi.h"
#include "logApi.h"
#include "nmApi.h"
#include "mmApi.h"
#include "vSotConfigItem.h"

static char *rtspServerRecvLogTag = "vsot.rtspServer.recv";

int32_t cameraSdpInfoGet(int32_t chan, char *buffer)
{
    int32_t resolution = 0;
    
    if (!buffer)
    {
        return -1;
    }

    resolution = imVideoStreamResolutionGet(chan);
    switch (resolution)
    {
        case MM_VIDEO_RESOLUTION_QCIF:
            strcat(buffer, "profile-level-id=42C00A;sprop-parameter-sets=Z0LACo2NUWJkIAAAAwAgAAAFEeEQjUA=,aM4xsg== ");
            break;
        case MM_VIDEO_RESOLUTION_QVGA:
            strcat(buffer, "profile-level-id=42C00B;sprop-parameter-sets=Z0LAC42NUKD5CAAAAwAIAAADAUR4RCNQ,aM4xsg== ");
            break;
        case MM_VIDEO_RESOLUTION_CIF:
            strcat(buffer, "profile-level-id=42C00B;sprop-parameter-sets=Z0LAC42NULBKQgAAAwACAAADAFEeEQjU,aM4xsg== ");
            break;
        case MM_VIDEO_RESOLUTION_VGA:
            strcat(buffer, "profile-level-id=42C016;sprop-parameter-sets=Z0LAFo2NUFAekIAAAAMAgAAAFEeEQjU=,aM4xsg== ");
            break;
        case MM_VIDEO_RESOLUTION_4CIF:
            strcat(buffer, "profile-level-id=42C016;sprop-parameter-sets=Z0LAFo2NUFgJJCAAAAMAIAAABRHhEI1A,aM4xsg== ");
            break;
        case MM_VIDEO_RESOLUTION_720P:
            strcat(buffer, "profile-level-id=42C01F;sprop-parameter-sets=Z0LAH42NUCgC2QgAAAMACAAAAwFEeEQjUA==,aM4xsg== ");
            break;
        case MM_VIDEO_RESOLUTION_1080P:
            strcat(buffer, "profile-level-id=42C028;sprop-parameter-sets=Z0LAKI2NUDwBEvLCAAADAAIAAAMAUR4RCNQ=,aM4xsg== ");
            break;
        default:
            strcat(buffer, "profile-level-id=42C01F;sprop-parameter-sets=Z0LAH42NUCgC2QgAAAMACAAAAwFEeEQjUA==,aM4xsg== ");
            break;
    }

    return 0;
}


// 生成一个32位无符号整数作为RTP时间戳
uint32_t generateRandomRtpTimestamp(void) {
    static uint32_t last_timestamp = 0;
    struct timespec ts;
    
    clock_gettime(CLOCK_MONOTONIC, &ts);
    
    // 将时间转换为毫秒级单位（假设时钟频率为8kHz，即每125微秒一个单位）
    uint32_t current_timestamp = (ts.tv_sec * 1000 + ts.tv_nsec / 1000000) * 8;

    if (current_timestamp <= last_timestamp) {
        current_timestamp = last_timestamp + 1;
    }
    
    last_timestamp = current_timestamp;
    
    return current_timestamp % 0xFFFFFFFF;
}



uint32_t generateSessionId()
{
    struct timeval stNowTmp;
    gettimeofday(&stNowTmp, NULL);
    srand((unsigned int)(stNowTmp.tv_sec * 1000 + stNowTmp.tv_usec / 1000));

    // 生成一个32位的随机数作为Session ID
    uint32_t session_id = (uint32_t)rand();
    // 因为RAND_MAX可能不是2^32 - 1，我们可以通过组合多个rand调用得到一个更均匀分布的32位ID
    if (RAND_MAX < 0xFFFFFFFF) {
        session_id = (session_id << 15) | (rand() & 0x7FFF);
    }

    return session_id;
}
/**************************************************************************************************
**
**把当前时间作为session号
**
**************************************************************************************************/
char *GetSdpId(char *buffer)
{
    time_t t;
    if (!buffer)
    {
        return NULL;
    }
    
    buffer[0]='\0';
    t = time(NULL);
    sprintf(buffer,"%.0f",(float)t+2208988800U);    /*获得NPT时间*/
    
    return buffer;
}

void GetSdpDescr(rtspSessionInfo_t *sessionInfo, char *pDescr)
{
    char pSdpId[128] = {0};
    int32_t cameraNums = 0;
    struct in_addr addr = {0};
    char ip[32] = {0};
    char desStr[10];
    char temp[8] = {0};
    int32_t width = 0, height = 0, chan = 0;

    memset(desStr, 0 ,sizeof(desStr));
    
    addr.s_addr = nmGetActiveIp(NULL);
    inet_ntop(AF_INET, &addr, ip, sizeof(ip));

    GetSdpId(pSdpId);
    
    strcpy(pDescr, "v=0\r\n");
    strcat(pDescr, "o=- ");
    strcat(pDescr, pSdpId);
    strcat(pDescr," ");
    strcat(pDescr, "1");
    strcat(pDescr," IN IP4 ");
    strcat(pDescr, ip);

    strcat(pDescr, "\r\n");
    strcat(pDescr, "s=Fanvil rtsp server\r\n");

    strcat(pDescr, "t=0 0\r\n");
    
    /**** media specific ****/
    cameraNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CAMERA_NUMS);
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_PRODUCT_ID, desStr, sizeof(desStr));

    if ((0 != strcmp(desStr, "3917") && cameraNums > 0) || IPC_STATUS_CONNECT_SUCCESS == ipcStatusGet())
    {
        strcat(pDescr,"m=");
        strcat(pDescr,"video 0");
        strcat(pDescr," RTP/AVP ");
        strcat(pDescr,"96\r\n");
        strcat(pDescr,"b=AS:500\r\n");
        strcat(pDescr, "a=sendonly\r\n");
        strcat(pDescr, "c=IN IP4 0.0.0.0\r\n");
        strcat(pDescr,"a=rtpmap:96");
        strcat(pDescr," ");
        strcat(pDescr,"H264/90000");
        strcat(pDescr, "\r\n");
        strcat(pDescr,"a=fmtp:96 packetization-mode=1;");
        if (strstr(sessionInfo->recvBuffer, RTSP_H264_VIDEO1_STREAM))
        {
            cameraSdpInfoGet(0, pDescr);
        }
        else
        {
            cameraSdpInfoGet(1, pDescr);
        }
        strcat(pDescr, "\r\n");
        strcat(pDescr,"a=control:");
        strcat(pDescr,sessionInfo->uri);
        strcat(pDescr,"/trackID=1");
        strcat(pDescr, "\r\n");
    }
    
    strcat(pDescr,"m=");
    strcat(pDescr,"audio 0");
    strcat(pDescr," RTP/AVP ");
    strcat(pDescr,"0\r\n");
    strcat(pDescr,"b=AS:128\r\n");
    strcat(pDescr,"a=sendonly\r\n");
    strcat(pDescr, "c=IN IP4 0.0.0.0\r\n");
    strcat(pDescr,"a=rtpmap:0 PCMU/8000\r\n");
    strcat(pDescr,"a=control:");
    strcat(pDescr,sessionInfo->uri);
    strcat(pDescr,"/trackID=2");

    strcat(pDescr, "\r\n");
    
    return NULL;
}
int RtspMediaTypeCheck(rtspSessionInfo_t *sessionInfo)
{
    /*局部变量*/
    char *p;
    char trash[255];
    char url[255];
    char method[255];
    char ver[255];
    unsigned int cseq;
    rtspSession_t *list = NULL;
    rtpInfo_t *rtpSession = NULL;

    list = sessionInfo->sessionList;
    if (NULL == strstr(sessionInfo->recvBuffer, "trackID"))
    {
        if (list && list->rtpSession)
        {
            rtpSession = list->rtpSession;
            while (rtpSession)
            {
                if (strstr(rtpSession->url, RTSP_H264_VIDEO1_STREAM))
                {
                    sessionInfo->videoStreamSeq = 1;
                }
                else if (strstr(rtpSession->url, RTSP_H264_VIDEO2_STREAM))
                {
                    sessionInfo->videoStreamSeq = 2;
                }
                else
                {

                }
                if (strstr(rtpSession->url, "trackID=1"))
                {
                    sessionInfo->playVideo = TRUE;
                    sessionInfo->videoCseq = 0;
                    sessionInfo->videoRtpTimeStamp = generateRandomRtpTimestamp();
                    
                }
                else if (strstr(rtpSession->url, "trackID=2"))
                {
                    sessionInfo->playAudio = TRUE;
                    sessionInfo->audioCseq = 0;
                    sessionInfo->audioRtpTimeStamp = generateRandomRtpTimestamp();
                }
                else
                {

                }
                rtpSession = rtpSession->next;
            }
        }
    }
    else
    {
        if (strstr(sessionInfo->recvBuffer, "trackID=1"))
        {
            if (strstr(sessionInfo->recvBuffer, RTSP_H264_VIDEO1_STREAM))
            {
                sessionInfo->videoStreamSeq = 1;
            }
            else if (strstr(sessionInfo->recvBuffer, RTSP_H264_VIDEO2_STREAM))
            {
                sessionInfo->videoStreamSeq = 2;
            }
            else
            {

            }
            sessionInfo->playVideo = TRUE;
            sessionInfo->videoCseq = 0;
            sessionInfo->videoRtpTimeStamp = generateRandomRtpTimestamp();
        }
        else if (strstr(sessionInfo->recvBuffer, "trackID=2"))
        {
            sessionInfo->playAudio = TRUE;
            sessionInfo->audioCseq = 0;
            sessionInfo->audioRtpTimeStamp = generateRandomRtpTimestamp();

        }
    }

    return OK;
}


/*
****************************************************************
*OPTIONS方法的处理
****************************************************************
*/
int RtspOptions(rtspSessionInfo_t *sessionInfo)
{
    char *p = NULL;
    char trash[255] = {0};
    char url[255] = {0};
    char method[255] = {0};
    char ver[255] = {0};
    unsigned int cseq = 0;

    logDebug(rtspServerRecvLogTag,"%s init\n", __FUNCTION__);

    /*序列号*/
    if ((p = strstr(sessionInfo->recvBuffer, HDR_CSEQ)) == NULL) 
    {
        sendReply(400, 0, sessionInfo);/* Bad Request */
        return ERROR;
    } 
    else 
    {
        cseq = getRtspSec(sessionInfo->recvBuffer);
        if (cseq < 0)
        {
            logError(rtspServerRecvLogTag,"%s get cseq error\n", __FUNCTION__);
            return ERROR;
        }
    }
    sendOptionsReply(sessionInfo, cseq);    /*发送消息*/
    
    return OK;
}


/*
****************************************************************
*处理DESCRIBE方法
****************************************************************
*/
int RtspDescribe(rtspSessionInfo_t *sessionInfo)
{    
    int res, offset = 0;
    char object[128] = {0};
    rtspServerError_e ret = RTSP_SERVER_NOERROR;
    rtspDesFormat_e format = RTSP_SDP_FORMAT;
    char descr[4096];

    memset(&(sessionInfo->rtspInfo), 0, sizeof(rtspInfo_t));
    generateSecureRandom(SERVER_IP_LEN, sessionInfo->rtspInfo.nonce); //取16位，但转换成字符串会变成32位
    uStrSafeCopy(sessionInfo->rtspInfo.method, SERVER_IP_LEN, RTSP_METHOD_STR_DESCRIBE);
    ret = authenticationOK(sessionInfo);
    if (ret != RTSP_SERVER_NOERROR)
    {
        return ret;
    }
    /*验证URL */
    switch (parse_url(sessionInfo, object, sizeof(object))) 
    {
        case RTSP_SERVER_REQUEST_ERROR: /*请求错误*/
            sendReply(400, 0, sessionInfo);
            return RTSP_SERVER_REQUEST_ERROR;

        case RTSP_SERVER_INTERNAL_ERROR: /*内部错误*/
            sendReply(500, 0, sessionInfo);
            return RTSP_SERVER_INTERNAL_ERROR;

        case RTSP_SERVER_NOFIND_ERROR:
            sendReply(404, 0, sessionInfo);
            return RTSP_SERVER_NOFIND_ERROR;

        case RTSP_SERVER_DIABLE_ERROR:
            sendReply(403, 0, sessionInfo);
            return RTSP_SERVER_DIABLE_ERROR;

        default:
            break;
    }
    if (strncmp(object, RTSP_H264_URL_FORMAT, strlen(RTSP_H264_URL_FORMAT)) != 0)
    {
        sendReply(400, 0, sessionInfo);
        return RTSP_SERVER_REQUEST_ERROR;
    }

    /*禁止头中有require选项*/
    if (strstr(sessionInfo->recvBuffer, HDR_REQUIRE)) 
    {
        sendReply(551, 0, sessionInfo);   
        return RTSP_SERVER_MEDIA_NOT_SUPPORT;
    }

    if (strstr(sessionInfo->recvBuffer, HDR_ACCEPT) != NULL) 
    {
        if (strstr(sessionInfo->recvBuffer, "application/sdp") != NULL) 
        {
            format = RTSP_SDP_FORMAT;
        } 
        else
        {
            sendReply(551, 0, sessionInfo);   
            return RTSP_SERVER_MEDIA_NOT_SUPPORT;
        }
    }
    
    GetSdpDescr(sessionInfo, descr);

    sendDescribeReply(sessionInfo, object, format, descr);               /*发送DESCRIBE*/
    return RTSP_SERVER_NOERROR;
}

/*
****************************************************************
*处理SETUP方法
****************************************************************
*/
int RtspSetup(rtspSessionInfo_t *sessionInfo)
{
    char s8TranStr[128] = {0}, *s8Str = NULL;
    uint32_t s32SessionID = 0;
    int ret = -1;
    char object[128] = {0};
    char url[255] = {0};
    rtspSession_t *rtspSessionList = NULL;
    rtpInfo_t *rtpSession = NULL, *rtpSessionPrec = NULL;
    uint16_t rtpPort = 0;
    bool_t isAudio = FALSE;
    udpInfo_t *udpInfo = NULL;

    ret = authenticationOK(sessionInfo);
    if (ret != RTSP_SERVER_NOERROR)
    {
        return ret;
    }
    /*验证URL */
    switch (parse_url(sessionInfo, object, sizeof(object))) 
    {
        case RTSP_SERVER_REQUEST_ERROR: /*请求错误*/
            sendReply(400, 0, sessionInfo);
            return RTSP_SERVER_REQUEST_ERROR;

        case RTSP_SERVER_INTERNAL_ERROR: /*内部错误*/
            sendReply(500, 0, sessionInfo);
            return RTSP_SERVER_INTERNAL_ERROR;

        case RTSP_SERVER_NOFIND_ERROR:
            sendReply(404, 0, sessionInfo);
            return RTSP_SERVER_NOFIND_ERROR;

        case RTSP_SERVER_DIABLE_ERROR:
            sendReply(403, 0, sessionInfo);
            return RTSP_SERVER_DIABLE_ERROR;

        default:
            break;
    }
    if (strncmp(object, RTSP_H264_URL_FORMAT, strlen(RTSP_H264_URL_FORMAT)) != 0)
    {
        sendReply(400, 0, sessionInfo);
        return RTSP_SERVER_REQUEST_ERROR;
    }
    if (NULL == strstr(object, "trackID=1") && NULL == strstr(object, "trackID=2"))
    {
        sendReply(400, 0, sessionInfo);
        return RTSP_SERVER_REQUEST_ERROR;
    }

    if (strstr(object, "trackID=2"))
    {
        isAudio = TRUE;
    }
    /* Extract the URL */
    if (!sscanf(sessionInfo->recvBuffer, " %*s %254s ", url))
    {
        sendReply(400, 0, sessionInfo);    /* bad request */
        return RTSP_SERVER_NOERROR;
    }

    if (!sessionInfo->sessionList)
    {
        sessionInfo->sessionList = uMalloc(sizeof(rtspSession_t));
        if (!sessionInfo->sessionList)
        {
            sendReply(400, 0, sessionInfo);    /* bad request */
            return RTSP_SERVER_NOERROR;
        }
    }
    rtspSessionList = sessionInfo->sessionList;
    // Setup the RTP session
    if (!rtspSessionList->rtpSession)
    {
        rtspSessionList->rtpSession = uMalloc(sizeof(rtpInfo_t));
        rtpSession = rtspSessionList->rtpSession;
        uStrSafeCopy(rtpSession->url, sizeof(rtpSession->url), url);
    }
    else 
    {
        for (rtpSession = rtspSessionList->rtpSession; rtpSession != NULL;rtpSession = rtpSession->next)
        {
            rtpSessionPrec = rtpSession;
        }
        rtpSessionPrec->next = uMalloc(sizeof(rtpInfo_t));
        rtpSession = rtpSessionPrec->next;
        uStrSafeCopy(rtpSession->url, sizeof(rtpSession->url), url);
    }
    if ((s8Str = strstr(sessionInfo->recvBuffer, HDR_TRANSPORT)) == NULL)
    {
        sendReply(406, 0, sessionInfo);       // Not Acceptable
        return RTSP_SERVER_NOT_ACCEPTABLE;
    }

    if (sscanf(s8Str, "%*10s %255s", s8TranStr) != 1)
    {
        sendReply(400, 0, sessionInfo);       // Bad Request
        return RTSP_SERVER_BAD_REQUEST;
    }
    if (TRUE == isAudio)
    {
        udpInfo = &(sessionInfo->rtpTransportInfo.audioUdpInfo);
    }
    else
    {
        udpInfo = &(sessionInfo->rtpTransportInfo.videoUdpInfo);
    }
    if((s8Str = strstr(s8TranStr, RTSP_RTP_AVP)))
    {
        s8Str += strlen(RTSP_RTP_AVP);
        if ( *s8Str || (*s8Str == ';') || (*s8Str == ' '))
        {
            if (!strncmp(s8Str, "/TCP", 4))
            {
                sessionInfo->rtpTransportInfo.type = RTP_AVP_TCP_TYPE;
                if( (s8Str = strstr(s8Str, "interleaved")) )
                {
                    s8Str = strstr(s8Str, "=");
                    sscanf(s8Str + 1, "%hu",&(sessionInfo->rtpTransportInfo.interleaved.rtpPort));
                    if ((s8Str = strstr(s8Str, "-")))
                    {
                        sscanf(s8Str + 1, "%hu",&(sessionInfo->rtpTransportInfo.interleaved.rtcpPort));
                    }
                    else
                    {
                        sessionInfo->rtpTransportInfo.interleaved.rtcpPort = sessionInfo->rtpTransportInfo.interleaved.rtpPort + 1;
                    }
                }
                
                if (strstr(s8TranStr, "unicast"))//单播
                {
                    sessionInfo->rtpTransportInfo.is_multicast = FALSE;
                }
                else if (strstr(s8TranStr, "multicast"))
                {
                    sessionInfo->rtpTransportInfo.is_multicast = TRUE;
                }
                else
                {

                }
            }
            else 
            {
                sessionInfo->rtpTransportInfo.type = RTP_AVP_TYPE;
                if (strstr(s8TranStr, "unicast"))//单播
                {
                    sessionInfo->rtpTransportInfo.is_multicast = FALSE;
                }
                else if (strstr(s8TranStr, "multicast"))
                {
                    sessionInfo->rtpTransportInfo.is_multicast = TRUE;
                }
                else
                {

                }
                
                if((s8Str = strstr(s8TranStr, "client_port")))
                {
                    s8Str = strstr(s8TranStr, "=");//pStr="=5004-5005"
                    sscanf(s8Str + 1, "%hu", &(udpInfo->cli_ports.rtpPort));
                    s8Str = strstr(s8TranStr, "-");//pStr="-5005"
                    sscanf(s8Str + 1, "%hu", &(udpInfo->cli_ports.rtcpPort));
                }
                rtpPort = mmRtpPortGet();
                udpInfo->ser_ports.rtpPort = rtpPort;
                udpInfo->ser_ports.rtcpPort = rtpPort+1;
                udpInfo->rtpOutPeer.sin_family = AF_INET;
                udpInfo->rtpOutPeer.sin_addr.s_addr = inet_addr(sessionInfo->clientIp);
                udpInfo->rtpOutPeer.sin_port = htons(udpInfo->cli_ports.rtpPort);
                udpInfo->rtcpOutPeer.sin_family = AF_INET;
                udpInfo->rtcpOutPeer.sin_addr.s_addr = inet_addr(sessionInfo->clientIp);
                udpInfo->rtcpOutPeer.sin_port = htons(udpInfo->cli_ports.rtcpPort);
                udpInfo->rtpFd = 0;
                memset(&sessionInfo->rtpTransportInfo.rtpSerPeer, 0, sizeof(struct sockaddr_in));
                memset(&sessionInfo->rtpTransportInfo.rtcpSerPeer, 0, sizeof(struct sockaddr_in));

                udpOpen(udpInfo->ser_ports.rtpPort, &sessionInfo->rtpTransportInfo.rtpSerPeer, &(udpInfo->rtpFd));
                udpOpen(udpInfo->ser_ports.rtcpPort, &sessionInfo->rtpTransportInfo.rtcpSerPeer, &(udpInfo->rtcpFd));
            }
        }
        else
        {
            logError(rtspServerRecvLogTag,"%s error, s8TranStr:%s\n", __FUNCTION__, s8TranStr);
        }
    }

    if(RTP_NO_TRANSPORT_TYPE == sessionInfo->rtpTransportInfo.type)
    {
        sendReply(461, 0, sessionInfo); 
        return RTSP_SERVER_BAD_REQUEST;
    }

    if ((s8Str = strstr(sessionInfo->recvBuffer, HDR_SESSION)) == NULL)
    {
        s32SessionID = generateSessionId();
        sessionInfo->sessionId = s32SessionID;
    }
    else
    {

    }
    sendSetupReply(sessionInfo);
    return RTSP_SERVER_NOERROR;
}

/*
 ****************************************************************
 *RTSP PLAY请求处理
 ****************************************************************
*/

int RtspPlay(rtspSessionInfo_t *sessionInfo)
{
    int url_is_file = 0;
    char object[255] = {0}, server[255] = {0}, trash[255] = {0};
    char url[255] = {0};
    unsigned short port = 0;
    char *p = NULL, *q = NULL;
    long int session_id = 0;
    int time_taken = 0;
    int ret = -1;

    if (!sessionInfo)
    {
        sendReply(400, 0, sessionInfo);
        return RTSP_SERVER_REQUEST_ERROR;

    }
    /*验证URL */
    switch (parse_url(sessionInfo, object, sizeof(object))) 
    {
        case RTSP_SERVER_REQUEST_ERROR: /*请求错误*/
            sendReply(400, 0, sessionInfo);
            return RTSP_SERVER_REQUEST_ERROR;

        case RTSP_SERVER_INTERNAL_ERROR: /*内部错误*/
            sendReply(500, 0, sessionInfo);
            return RTSP_SERVER_INTERNAL_ERROR;

        case RTSP_SERVER_NOFIND_ERROR:
            sendReply(404, 0, sessionInfo);
            return RTSP_SERVER_NOFIND_ERROR;

        case RTSP_SERVER_DIABLE_ERROR:
            sendReply(403, 0, sessionInfo);
            return RTSP_SERVER_DIABLE_ERROR;

        default:
            break;
    }
    if (strncmp(object, RTSP_H264_URL_FORMAT, strlen(RTSP_H264_URL_FORMAT)) != 0)
    {
        sendReply(400, 0, sessionInfo);
        return RTSP_SERVER_REQUEST_ERROR;
    }
    if ((p = strstr(sessionInfo->recvBuffer, HDR_CSEQ)) == NULL)
    {
        sendReply(400, 0, sessionInfo);    /* Bad Request */
        return RTSP_SERVER_NOERROR;
    } 
    else {
        if (sscanf(p, "%254s %d", trash, &(sessionInfo->rtspCseq)) != 2)
        {
            sendReply(400, 0, sessionInfo);    /* Bad Request */
            return RTSP_SERVER_NOERROR;
        }
    }
    if ((p = strstr(sessionInfo->recvBuffer, HDR_SESSION)) == NULL)
    {
        sendReply(454, 0, sessionInfo);    /* Session Not Found */
        return RTSP_SERVER_NOERROR;
    }
    
    if (!sscanf(sessionInfo->recvBuffer, " %*s %254s ", url))
    {
        sendReply(400, 0, sessionInfo);    /* bad request */
        return RTSP_SERVER_NOERROR;
    }
    RtspMediaTypeCheck(sessionInfo);
    sendPlayReply(sessionInfo);
    
    return RTSP_SERVER_NOERROR;
}

/**************************************************************************************************
**
**
**
**************************************************************************************************/
int RtspTeardown(rtspSessionInfo_t *sessionInfo)
{
    char *pStr = NULL;
    char pTrash[128] = {0};
    char object[128] = {0};
    uint32_t s32SessionId = 0, ret = 0;
    char *end = NULL;

    if (!sessionInfo)
    {
        sendReply(400, 0, sessionInfo);
        return RTSP_SERVER_REQUEST_ERROR;

    }

    /*验证URL */
    switch (parse_url(sessionInfo, object, sizeof(object))) 
    {
        case RTSP_SERVER_REQUEST_ERROR: /*请求错误*/
            sendReply(400, 0, sessionInfo);
            return RTSP_SERVER_REQUEST_ERROR;

        case RTSP_SERVER_INTERNAL_ERROR: /*内部错误*/
            sendReply(500, 0, sessionInfo);
            return RTSP_SERVER_INTERNAL_ERROR;

        case RTSP_SERVER_NOFIND_ERROR:
            sendReply(404, 0, sessionInfo);
            return RTSP_SERVER_NOFIND_ERROR;

        case RTSP_SERVER_DIABLE_ERROR:
            sendReply(403, 0, sessionInfo);
            return RTSP_SERVER_DIABLE_ERROR;

        default:
            break;
    }
    
    if (strncmp(object, RTSP_H264_URL_FORMAT, strlen(RTSP_H264_URL_FORMAT)) != 0)
    {
        sendReply(400, 0, sessionInfo);
        return RTSP_SERVER_REQUEST_ERROR;
    }

    if ((pStr = strstr(sessionInfo->recvBuffer, HDR_CSEQ)) == NULL)
    {
        sendReply(400, 0, sessionInfo);    /* Bad Request */
        return RTSP_SERVER_NOERROR;
    } 
    else {
        if (sscanf(pStr, "%254s %d", pTrash, &(sessionInfo->rtspCseq)) != 2)
        {
            sendReply(400, 0, sessionInfo);    /* Bad Request */
            return RTSP_SERVER_NOERROR;
        }
    }

    if ((pStr = strstr(sessionInfo->recvBuffer, HDR_SESSION)) != NULL)
    {
    
        if (sscanf(pStr, "Session: %16s", pTrash) != 1)
        {
            sendReply(454, 0, sessionInfo);    /* Session Not Found */
            return RTSP_SERVER_NOERROR;
        }
    }

    s32SessionId = strtoul(pTrash, &end, 16);
    if (pStr != end && *end == '\0')
    {
        logDebug(rtspServerRecvLogTag, "Converted session value: %lu\n", s32SessionId);
    }
    else 
    {
        logError(rtspServerRecvLogTag, "Failed to convert the %s value or extra characters were found.\n", pTrash);
    }


    if (sessionInfo->sessionId != s32SessionId)
    {
        sendReply(454, 0, sessionInfo);    /* Session Not Found */
        return RTSP_SERVER_NOERROR;
    }

    sendTeardownReply(sessionInfo);
    return RTSP_SERVER_NOERROR;
}

