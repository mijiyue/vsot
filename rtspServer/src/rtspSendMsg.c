#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include "logApi.h"
#include "uMem.h"
#include "rtspServerApi.h"
#include "rtspMainApi.h"
#include "rtspConfig.h"

STATIC const char *rtspSendLogTag = "vsot.rtsp.send";
#define DEFAULT_TTL 255

int bwrite(char *buffer, unsigned short len, rtspSessionInfo_t *sessionInfo)
{
    if (!buffer)
    {
        return ERROR;
    }
    
    /*检查是否有缓冲溢出*/
    if ((sessionInfo->outSize + len) > (int) sizeof(sessionInfo->outBuffer)) 
    {
        logError(rtspSendLogTag,"bwrite(): not enough free space in out message buffer.\n");
        return ERROR;
    }
    /*填充数据*/    
    memcpy(&(sessionInfo->outBuffer[sessionInfo->outSize]), buffer, len);
    sessionInfo->outBuffer[sessionInfo->outSize + len] = '\0';
    sessionInfo->outSize += len;
    
    //logError(rtspSendLogTag,"buffer is [ %s ], outBuffer is [ %s ]\n", buffer, sessionInfo->outBuffer);

    return OK;
}

int sendReply(int err, char *addon, rtspSessionInfo_t *sessionInfo)
{
    unsigned int len;
    char *b;
    char *p;
    int res;
    char method[32];
    char object[256];
    char ver[32];


    if (addon != NULL) 
    {
        len = 256 + strlen(addon);
    } 
    else 
    {
        len = 256;
    }

    b = (char *) uMalloc(len);
    if (b == NULL) 
    {
        logError(rtspSendLogTag,"send_reply(): memory allocation error.\n");
        return ERROR;
    }
    memset(b, 0, len);
    /*按照协议格式填充数据*/
    if (addon && strlen(addon) != 0)
    {
        sprintf(b, "%s %d %s"RTSP_EL"CSeq: %d"RTSP_EL"%s"RTSP_EL, RTSP_VER, err, get_stat(err), getRtspSec(sessionInfo->recvBuffer),addon);
    }
    else
    {
        sprintf(b, "%s %d %s"RTSP_EL"CSeq: %d"RTSP_EL, RTSP_VER, err, get_stat(err), getRtspSec(sessionInfo->recvBuffer));
    }

    strcat(b, RTSP_EL);

    /*将数据写入到缓冲区中*/
    res = bwrite(b, (unsigned short) strlen(b), sessionInfo);
    uFree(b);


    return res;
}
/**
* @brief rtsp option方法的响应
* @param rtsp会话信息
* @return 
*/
int sendOptionsReply(rtspSessionInfo_t *sessionInfo, long cseq)
{
    char r[1024] = {0};
    
    sprintf(r, "%s %d %s"RTSP_EL"CSeq: %ld"RTSP_EL, RTSP_VER, 200, get_stat(200), cseq);
    add_time_stamp(r);
    strcat(r, "Public: OPTIONS,DESCRIBE,SETUP,PLAY,TEARDOWN,GET_PARAMETER"RTSP_EL);
    strcat(r, RTSP_EL);
    
    bwrite(r, (unsigned short) strlen(r), sessionInfo);

    return OK;
}
/**
* @brief rtsp Describe方法的响应
* @param rtsp会话信息
* @return 
*/
int sendDescribeReply(rtspSessionInfo_t *sessionInfo, char *object, rtspDesFormat_e format, char *descr)
{
    char *r = NULL;            /* 用于获取响应缓冲指针*/
    char *mb = NULL;           /* 消息头缓冲指针*/
    int mb_len;

    struct in_addr addr = {0};
    char ip[32] = {0};

    addr.s_addr = nmGetActiveIp(NULL);
    inet_ntop(AF_INET, &addr, ip, sizeof(ip));
    
    /* 分配空间，处理内部错误*/
    mb_len = 2048;
    mb = malloc(mb_len);
    r = malloc(mb_len + 1512);
    if (!r || !mb) 
    {
        sendReply(500, 0, sessionInfo);    /* internal server error */
        if (r) 
        {
            free(r);
        }
        if (mb) 
        {
            free(mb);
        }
        return ERROR;
    }

    /*构造describe消息串*/
    sprintf(r, "%s %d %s"RTSP_EL"CSeq: %d"RTSP_EL, RTSP_VER, 200, get_stat(200), getRtspSec(sessionInfo->recvBuffer));
    add_time_stamp(r);
    
    switch (format) 
    {
        /*处理会话描述协议格式，如果添加新的SDP,在这里添加*/
        case RTSP_SDP_FORMAT:
        {
            strcat(r, "Content-Type: application/sdp"RTSP_EL);   /*实体头，表示实体类型*/
            break;
        }
    }

    sprintf(r + strlen(r), "Content-Base: rtsp://%s/%s/"RTSP_EL, ip, object);
    sprintf(r + strlen(r), "Content-Length: %d"RTSP_EL, strlen(descr));
    strcat(r, RTSP_EL);

    /*加上消息体*/
    strcat(r, descr);
    bwrite(r, (unsigned short) strlen(r), sessionInfo);

    free(mb);
    free(r);

    return RTSP_SERVER_NOERROR;
}

/**
* @brief rtsp setup方法的响应
* @param rtsp会话信息
* @return 
*/
int sendSetupReply(rtspSessionInfo_t *sessionInfo)
{
    char s8Str[1024] = {0};
    int w_pos = 0;
    udpInfo_t *udpInfo = NULL;

    if (!sessionInfo)
    {
        return -1;
    }
    
    struct in_addr addr = {0};
    char ip[32] = {0};

    addr.s_addr = nmGetActiveIp(NULL);
    inet_ntop(AF_INET, &addr, ip, sizeof(ip));
    
    if (strstr(sessionInfo->recvBuffer, "trackID=2") || strstr(sessionInfo->recvBuffer, "trackID=3"))
    {
        udpInfo = &(sessionInfo->rtpTransportInfo.audioUdpInfo);
    }
    else
    {
        udpInfo = &(sessionInfo->rtpTransportInfo.videoUdpInfo);
    }

    sprintf(s8Str, "%s %d %s"RTSP_EL"CSeq: %d"RTSP_EL, RTSP_VER, 200, get_stat(200), sessionInfo->rtspCseq);
    add_time_stamp(s8Str);
    w_pos = strlen(s8Str);
    {
        int32_t timeout = rtspServerGetSessionTimeout();
        if (timeout > 0)
        {
            w_pos += sprintf(s8Str + w_pos, "Session: %X;timeout=%d"RTSP_EL, (sessionInfo->sessionId), timeout);
        }
        else
        {
            w_pos += sprintf(s8Str + w_pos, "Session: %X"RTSP_EL, (sessionInfo->sessionId));
        }
    }
    w_pos += sprintf(s8Str + w_pos, "Transport: ");
    switch (sessionInfo->rtpTransportInfo.type)
    {
        case RTP_AVP_TYPE:
            if (sessionInfo->rtpTransportInfo.is_multicast)
            {
                w_pos += sprintf(s8Str + w_pos, "RTP/AVP;multicast;ttl=%d;destination=%s;source=%s;port=%d-%d"RTSP_EL, (int)DEFAULT_TTL, sessionInfo->clientIp, ip, 
                                                      udpInfo->cli_ports.rtpPort, udpInfo->cli_ports.rtcpPort);
            }
            else
            {
                w_pos += sprintf(s8Str + w_pos, "RTP/AVP;unicast;destination=%s;source=%s;client_port=%d-%d;server_port=%d-%d"RTSP_EL,sessionInfo->clientIp, ip, udpInfo->cli_ports.rtpPort,\
                                        udpInfo->cli_ports.rtcpPort,udpInfo->ser_ports.rtpPort, udpInfo->ser_ports.rtcpPort);
            }

            break;

        case RTP_AVP_TCP_TYPE:
           w_pos += sprintf(s8Str + w_pos, "RTP/AVP/TCP;%s;interleaved=%d-%d"RTSP_EL, \
                    sessionInfo->rtpTransportInfo.is_multicast?"multicast":"unicast",sessionInfo->rtpTransportInfo.interleaved.rtpPort, sessionInfo->rtpTransportInfo.interleaved.rtcpPort);
            break;

        default:
            break;
    }
    
    w_pos += sprintf(s8Str + w_pos, RTSP_EL);
    bwrite(s8Str, (unsigned short) strlen(s8Str), sessionInfo);

    return RTSP_SERVER_NOERROR;
}
/**
* @brief play方法的响应
* @param rtsp会话信息
* @return 
*/
int sendPlayReply(rtspSessionInfo_t *sessionInfo)
{
    char s8Str[1024] = {0};
    char temp[30] = {0};
    rtpInfo_t *p = NULL;
    int w_pos = 0;

    if (!sessionInfo || !sessionInfo->sessionList)
    {
        return -1;
    }
    p = sessionInfo->sessionList->rtpSession;

    if (!p)
    {
        return -1;
    }
    /* build a reply message */
    sprintf(s8Str, "%s %d %s"RTSP_EL"CSeq: %d"RTSP_EL, RTSP_VER, 200, get_stat(200), sessionInfo->rtspCseq);
    add_time_stamp(s8Str);
    w_pos = strlen(s8Str);
    {
        int32_t timeout = rtspServerGetSessionTimeout();
        if (timeout > 0)
        {
            w_pos += sprintf(s8Str + w_pos, "Session: %X;timeout=%d"RTSP_EL, (sessionInfo->sessionId), timeout);
        }
        else
        {
            w_pos += sprintf(s8Str + w_pos, "Session: %X"RTSP_EL, (sessionInfo->sessionId));
        }
    }
    if (RTSP_REQUIRE_ONVIF_AUDIO_BACKCHANNEL != sessionInfo->rtspRequireType)
    {
        w_pos += sprintf(s8Str + w_pos, "RTP-info: ");
        do {
            if (sessionInfo->playAudio == TRUE && strstr(p->url, "trackID=2"))
            {
                w_pos += sprintf(s8Str + w_pos, "url=%s;seq=%d;rtptime=%u", p->url, sessionInfo->audioCseq, sessionInfo->audioRtpTimeStamp);
                if (p->next != NULL)
                {
                    w_pos += sprintf(s8Str + w_pos, ", ");
                }
                else
                {
                    w_pos += sprintf(s8Str + w_pos, RTSP_EL);
                }
            }

            if (sessionInfo->playVideo == TRUE && strstr(p->url, "trackID=1"))
            {
                w_pos += sprintf(s8Str + w_pos, "url=%s;seq=%d;rtptime=%u", p->url, sessionInfo->videoCseq, sessionInfo->videoRtpTimeStamp);
                if (p->next != NULL)
                {
                    w_pos += sprintf(s8Str + w_pos, ", ");
                }
                else
                {
                    w_pos += sprintf(s8Str + w_pos, RTSP_EL);
                }
            }

            p = p->next;
        } while (p != NULL);

    }
    // end of message
    w_pos += sprintf(s8Str + w_pos, RTSP_EL);
    //bwrite(s8Str, (unsigned short) strlen(s8Str), sessionInfo);
    tcpWrite(sessionInfo->clientSocket, s8Str, (unsigned short) strlen(s8Str));


    return RTSP_SERVER_NOERROR;
}

/**
* @brief teardown方法的响应
* @param rtsp会话信息
* @return 
*/
int sendTeardownReply(rtspSessionInfo_t *sessionInfo)
{
    char s8Str[1024] = {0};
    char temp[30] = {0};
    int w_pos = 0;

    if (!sessionInfo)
    {
        return -1;
    }

    sprintf(s8Str, "%s %d %s"RTSP_EL"CSeq: %d"RTSP_EL, RTSP_VER, 200, get_stat(200), sessionInfo->rtspCseq);
    add_time_stamp(s8Str);

    w_pos = strlen(s8Str);
    w_pos += sprintf(s8Str + w_pos, "Session: %X"RTSP_EL, (sessionInfo->sessionId));
    w_pos += sprintf(s8Str + w_pos, RTSP_EL);
    bwrite(s8Str, (unsigned short) strlen(s8Str), sessionInfo);

    return RTSP_SERVER_NOERROR;
}

/**
* @brief Get parameter方法的响应
* @param rtsp会话信息
* @return 
*/
int sendGetParametersReply(rtspSessionInfo_t *sessionInfo)
{
    char s8Str[1024] = {0};
    char temp[30] = {0};
    int w_pos = 0;

    if (!sessionInfo)
    {
        return -1;
    }

    sprintf(s8Str, "%s %d %s"RTSP_EL"CSeq: %d"RTSP_EL, RTSP_VER, 200, get_stat(200), sessionInfo->rtspCseq);
    add_time_stamp(s8Str);
    strcat(s8Str, RTSP_EL);
    bwrite(s8Str, (unsigned short) strlen(s8Str), sessionInfo);

    return RTSP_SERVER_NOERROR;
}
