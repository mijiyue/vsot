#include <stdio.h>
#include <string.h>
#include "logApi.h"
#include "rtspServerApi.h"
#include "uString.h"
#include "configItemDefine.h"
#include "uTimer.h"

static char *rtspServerLogTag = "vsot.rtspServer";
/**
* @brief 清除RTSP 信息
* @param rtsp会话信息
* @return 
*/
void RTSPDiscardMsg(rtspSessionInfo_t *sessionInfo)
{
    if (sessionInfo)
    {
        if (sessionInfo->outSize > 0)    
        {                                     
            memset(sessionInfo->outBuffer, 0, RTSP_BUFFERSIZE+1);
            sessionInfo->outSize = 0;
        }
        memset(sessionInfo->recvBuffer, 0, RTSP_BUFFERSIZE+1);
        sessionInfo->recvSize = 0;
    }
}

/**
* @brief 判断当前rtsp协议是否有效
* @param rtsp会话信息
* @return 
*/
static int RTSPValidResponseMsg(rtspSessionInfo_t *sessionInfo)
{
    char uri[URL_LEN_MAX];
    int pcnt;   
    char method[32];
    char ver[32];
    char hdr[16] = {0};
    unsigned int seq = 0;
    
    memset(method, 0, sizeof(method));
    memset(uri, 0, sizeof(uri));
    memset(ver, 0, sizeof(ver));

    pcnt = sscanf(sessionInfo->recvBuffer, " %31s %511s %31s\r\n", method, uri, ver);
    if (!strncasecmp(ver, "RTSP/", 5))
    {
        return OK;
    }

    if (pcnt < 3)
    {
         return ERROR;
    }

    if (sessionInfo->rtspCseq != seq + 1) /*序列号错误，返回*/
    {
        logError(rtspServerLogTag, "Invalid sequence number returned in response.\n");
        return ERROR;
    }

    return ERROR;
}
/**
* @brief 判断RTSP方法是否有效
* @param rtsp会话信息
* @return 返回请求方法的ID，如果错误，返回-1 
*/
rtspCode_e RTSPValidateMethod(rtspSessionInfo_t *sessionInfo)
{
    char uri[URL_LEN_MAX];
    char method[32];
    char ver[32];
    int pcnt;   /* parameter count */
    char hdr[16] = {0};
    unsigned int seq = 0;
    rtspCode_e code = RTSP_ERROR;
    char *ptr = NULL;
    char *s8Str = NULL;
    uint32_t s32SessionID = 0;
    
    memset(method, 0, sizeof(method));
    memset(uri, 0, sizeof(uri));
    memset(ver, 0, sizeof(ver));

    if (!sessionInfo)
    {
        return code;
    }
    
    if (sessionInfo->recvBuffer[0] == '$')
    {
        // logError(rtspServerLogTag,"sessionInfo recvBuffer is [ %s ]\n", sessionInfo->recvBuffer);
        return RTCP_OR_RTP_PACKET;
    }
    /*按照请求消息的格式解析消息的第一行*/
    if ( (pcnt = sscanf(sessionInfo->recvBuffer, " %31s %511s %31s\r\n", method, uri, ver)) != 3)
    {
        logError(rtspServerLogTag,"RTSP_validate_method recvBuffer is [ %s ]\n", sessionInfo->recvBuffer);
        return ERROR;
    }
    /*如果没有头标记，则错误*/
    ptr = strstr(sessionInfo->recvBuffer, HDR_CSEQ);
    if (!ptr)
    {
        return RTSP_ERROR;
    }
    sscanf(ptr, "CSeq: %ld", &seq);
    
    if (strcmp(method, RTSP_METHOD_STR_OPTIONS) == 0)
    {
        code = RTSP_METHOD_OPTIONS;
    }
    else if (strcmp(method, RTSP_METHOD_STR_DESCRIBE) == 0)
    {
        code = RTSP_METHOD_DESCRIBE;
    }
    else if (strcmp(method, RTSP_METHOD_STR_SETUP) == 0) 
    {
        code = RTSP_METHOD_SETUP;
    }
    else if (strcmp(method, RTSP_METHOD_STR_PLAY) == 0) 
    {
        code = RTSP_METHOD_PLAY;
    }
    else if (strcmp(method, RTSP_METHOD_STR_TEARDOWN) == 0) 
    {
        code = RTSP_METHOD_TEARDOWN;
    }
    else if (strcmp(method, RTSP_METHOD_STR_ANNOUNCE) == 0)
    {
        code = RTSP_METHOD_ANNOUNCE;
    }
    else if (strcmp(method, RTSP_METHOD_STR_GET_PARAMETERS) == 0)
    {
        code = RTSP_METHOD_GET_PARAMETERS;
    }    
    else if (strcmp(method, RTSP_METHOD_STR_PAUSE) == 0) 
    {
        code = RTSP_METHOD_PAUSE;
    }    
    else if (strcmp(method, RTSP_METHOD_STR_RECORD) == 0) 
    {
        code = RTSP_METHOD_RECORD;
    }
    else if (strcmp(method, RTSP_METHOD_STR_REDIRECT) == 0) 
    {
        code = RTSP_METHOD_REDIRECT;
    }
    else if (strcmp(method, RTSP_METHOD_STR_SET_PARAMETER) == 0) 
    {
        code = RTSP_METHOD_SET_PARAMETER;
    }
    
    if (code == RTSP_METHOD_SETUP || code == RTSP_METHOD_DESCRIBE || code == RTSP_METHOD_PLAY)
    {
        memset(sessionInfo->uri, 0, URL_LEN_MAX);
        uStrSafeCopy(sessionInfo->uri, URL_LEN_MAX, uri);
    }
    sessionInfo->rtspCseq = seq;
    return code;
}

status_t rtspInterlvdPacketParse(rtspSessionInfo_t *sessionInfo)
{
    uint16_t *packetLen = NULL;
    struct sockaddr_in rtpOutPeer;
    struct sockaddr_in rtcpOutPeer;
    int rtpSendFd = -1;
    int rtcpSendFd = -1;
    ssize_t bytes_sent = 0;
    uint16_t rtpPort = 0;
    udpInfo_t *udpInfo = NULL;
    char *data = NULL;
    int32_t dataLen = 0;


    if (!sessionInfo || sessionInfo->rtpTransportInfo.type != RTP_AVP_TCP_TYPE)
    {
        return ERROR;
    }
    dataLen = sessionInfo->offset + sessionInfo->recvSize;
    while (dataLen > 0)
    {
        if (sessionInfo->recvBuffer[0] != '$')
        {
            sessionInfo->offset = 0;
            logError(rtspServerLogTag,"%s:%d recvBuffer is [ %c ]\n", __FUNCTION__, __LINE__, sessionInfo->recvBuffer[0]);
            return ERROR;
        }
        packetLen = (uint16_t *)&sessionInfo->recvBuffer[2];

        if (ntohs(*packetLen) > (sessionInfo->offset + sessionInfo->recvSize - 4))/*收到的数据不完整*/
        {
            logError(rtspServerLogTag,"%s:%d len:%d, offset:%d recvSize:%d\n", __FUNCTION__, __LINE__, ntohs(*packetLen), sessionInfo->offset, sessionInfo->recvSize);
            sessionInfo->offset = dataLen;
            return ERROR;
        }
        udpInfo = &(sessionInfo->rtpTransportInfo.audioUdpInfo);
        rtspAudioBackLocalRtpPortGet(&rtpPort);
        if (sessionInfo->recvAudio == TRUE && rtpPort > 0)
        {
            if (((uint8_t)sessionInfo->recvBuffer[1])%2 == 0)
            {
                memset(&rtpOutPeer, 0, sizeof(struct sockaddr_in));
                rtpOutPeer.sin_family = AF_INET;
                rtpOutPeer.sin_addr.s_addr = inet_addr("127.0.0.1");
                rtpOutPeer.sin_port = htons(rtpPort);
                bytes_sent = sendto(udpInfo->rtpFd, sessionInfo->recvBuffer+4, ntohs(*packetLen), 0, (const struct sockaddr *)&rtpOutPeer, sizeof(struct sockaddr_in));
                if (bytes_sent == -1)
                {
                    logDebug(rtspServerLogTag, "%s %d sendto session 0x%x client write error.", __FUNCTION__, __LINE__, sessionInfo->sessionId);
                }
            }
            else
            {        
                memset(&rtcpOutPeer, 0, sizeof(struct sockaddr_in));

                rtcpOutPeer.sin_family = AF_INET;
                rtcpOutPeer.sin_addr.s_addr = inet_addr("127.0.0.1");
                rtcpOutPeer.sin_port = htons(rtpPort+1);
                bytes_sent = sendto(udpInfo->rtcpFd, sessionInfo->recvBuffer+4, ntohs(*packetLen), 0, (const struct sockaddr *)&rtcpOutPeer, sizeof(struct sockaddr_in));
                if (bytes_sent == -1)
                {
                    logDebug(rtspServerLogTag, "%s %d sendto session 0x%x client write error.", __FUNCTION__, __LINE__, sessionInfo->sessionId);
                }
            }

            dataLen = sessionInfo->offset + sessionInfo->recvSize - 4 - ntohs(*packetLen);
            if (dataLen > 0)
            {
                sessionInfo->recvSize -= (4 + ntohs(*packetLen));
                memmove(sessionInfo->recvBuffer, sessionInfo->recvBuffer+4+ntohs(*packetLen), dataLen);
            }
            else
            {
                sessionInfo->offset = 0;
                break;
            }
        }
        else
        {
            sessionInfo->offset = 0;
            break;
        }
    }
    return OK;
}

void rtspServerMsgParse(rtspSessionInfo_t *sessionInfo)
{
    int op;
    rtspCode_e code = RTSP_ERROR;

    //logDebug(rtspServerLogTag,"%s\n", __FUNCTION__);
    if (!sessionInfo)
    {
        return;
    }

    /* 新增：收到任意RTSP消息(含GET_PARAMETER保活)即刷新计时 */
    sessionInfo->lastActiveTime = time(NULL);

    code = RTSPValidateMethod(sessionInfo);

    logDebug(rtspServerLogTag,"RTSP_validate_method is [ %d ]\n", code);
    if (code <= 0) 
    {
        logError(rtspServerLogTag,"Bad Request ");
        sendReply(400, NULL, sessionInfo);
    } 
    else
    {
        if (RTCP_OR_RTP_PACKET == code)/*rtp or rtcp packet*/
        {
            if (sessionInfo->recvAudio == TRUE)
            {
                if ((time(NULL) - sessionInfo->rtspMcastInfo.rtpRecvTimestamp) > sessionInfo->rtspMcastInfo.timeout)
                {
                    rtspRecvNewInComing(TRUE);
                }
            } 
            sessionInfo->rtspMcastInfo.rtpRecvTimestamp = time(NULL);
            rtspInterlvdPacketParse(sessionInfo);
        }
        else
        {
            op = RTSPValidResponseMsg(sessionInfo);     /*检查缓冲区的响应消息是否正确*/
            if (op == OK)
            {
                rtspServerSessionStateUpdate(sessionInfo, code);           /*进入到状态机*/
            }
            sessionInfo->offset = 0;
            
        }
        
    }
}

