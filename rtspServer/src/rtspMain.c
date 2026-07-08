#include "rtspServerApi.h"
#include "configItemDefine.h"
#include "logApi.h"
#include "ulist.h"
#include "uMem.h"
#include "uIdManager.h"
#include "uString.h"
#include "osaSem.h"
#include "mmVideoTypes.h"
#include "rtspMainApi.h"
#include "vSotConfigItem.h"
#include "rtspConfig.h"
#include "rtspMainApi.h"
#include "rtspServerTcp.h"
#include "configApi.h"
#include "rtspCallApi.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <netinet/in.h>
#include <errno.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <netinet/tcp.h>
#include <sys/ioctl.h>



STATIC const char *rtspServerLogTag = "vsot.rtspServer.main";
static rtspServerContext_t *gRtspServerContext = NULL;
#define RTSP_MEDIA_DATA_RTP            8900
#define RTSP_MEDIA_DATA_RTCP           8901
#define RTSP_MEDIA_DATA_VIDEO1_RTP     8902
#define RTSP_MEDIA_DATA_VIDEO1_RTCP    8903
#define RTSP_MEDIA_DATA_VIDEO2_RTP     8904
#define RTSP_MEDIA_DATA_VIDEO2_RTCP    8905


#define RTSP_MEDIA_DATA_LOCAL_RTP            8700
#define RTSP_MEDIA_DATA_LOCAL_RTCP           8701
#define RTSP_MEDIA_DATA_VIDEO_LOCAL_RTP      8702
#define RTSP_MEDIA_DATA_VIDEO_LOCAL_RTCP     8703
#define RTSP_MEDIA_DATA_VIDEO1_LOCAL_RTP     RTSP_MEDIA_DATA_VIDEO_LOCAL_RTP
#define RTSP_MEDIA_DATA_VIDEO1_LOCAL_RTCP    RTSP_MEDIA_DATA_VIDEO_LOCAL_RTCP

#define AUDIO_RTP_TIMESTAMP_OFFSET         160
#define VIDEO_RTP_TIMESTAMP_OFFSET         4500

#define RTP_VERSION   2


static int16_t gRtspAudioMediaStart = -1;
static int16_t gRtspAudioBackMediaStart = -1;
static int16_t gRtspVideoMediaStart[VIDEO_STREAM_NUM_MAX] = {-1, -1};

static mmStreamId_t gMmVideoStreamId[VIDEO_STREAM_NUM_MAX] = {0};
static mmStreamId_t gMmAudioStreamId = -1;
static mmStreamId_t gMmAudioBackChannelStreamId = -1;

STATIC mmStreamOps_t gMmaStreamOpsFunc = {0};
STATIC mmDeviceOps_t gMmaDeviceOpsFunc = {0};
STATIC rtspVideoInfoRegister_t gRtspVideoCb;
pthread_mutex_t gRtspSessionListmutex;


typedef imVideoCodecType_e (*vSotRtspVideoStreamCodecGetCb)(int32_t index);

typedef mmVideoResolution_e (*vSotRtspVideoStreamResolutionGetCb)(int32_t index);

typedef void (*vSotRtspConvertResolutionToVsizeCb)(mmVideoResolution_e resolution, mmVideoSize_t* vsize);

typedef float (*vSotRtspGetH264LevelByVideoResolutionCb)(mmVideoResolution_e resolution);

typedef mmVideoFrameRate_e (*vSotRtspVideoStreamFrameRateGetCb)(int32_t index);

typedef mmVideoBitRate_e (*vSotRtspVideoStreamBitrateGetCb)(int32_t index);

typedef int32_t (*vSotRtspVideoStreamIFrameIntervalGetCb)(int32_t index);

typedef mmVideoH264Profile_e (*vSotRtspVideoStreamProfileGetCb)(int32_t index);

typedef int (*vSotRtspH264ProfileLevelGetCb)(mmVideoH264Profile_e profile);

typedef status_t (*vSotRtspVideoStreamConfigOptionGetCb)(int32_t devId, int32_t chan, cameraStreamConfigOptions_t *param);

void rtspSessionListUnlock()
{
    pthread_mutex_unlock(&gRtspSessionListmutex);
}

void rtspSessionListLock()
{
    pthread_mutex_lock(&gRtspSessionListmutex);
}

status_t rtspServerMmaRegister(mmStreamOps_t *streamOps, mmDeviceOps_t *DeviceOps)
{
    if (streamOps)
    {
        memcpy(&gMmaStreamOpsFunc, streamOps, sizeof(mmStreamOps_t));
    }

    if (DeviceOps)
    {
        memcpy(&gMmaDeviceOpsFunc, DeviceOps, sizeof(mmDeviceOps_t));
    }
    return OK;
}

status_t rtspVideoInfoRegisterCb(rtspVideoInfoRegister_t *rtspCbRegister)
{
    if (NULL == rtspCbRegister)
    {
        logWarn(rtspServerLogTag, "%s: param error \n", __FUNCTION__);
        return ERROR;
    }

    memcpy(&gRtspVideoCb, rtspCbRegister, sizeof(rtspVideoInfoRegister_t));
    return OK;
}

int32_t rtspServerGetCameraType(int32_t devId)
{
    if (NULL != gRtspVideoCb.rtspGetCameraTypeCb)
    {
        return gRtspVideoCb.rtspGetCameraTypeCb(devId);
    }

    return 0;
}

void add_time_stamp(char *b)
{
    struct tm *t;
    time_t now;


    now = time(NULL);
    t = gmtime(&now);
    strftime(b + strlen(b), 38, "Date: %a, %d %b %Y %H:%M:%S GMT"RTSP_EL, t);
}
int set_socket_reuse_options(int sockfd)
{
    int optval = 1;
    int ret;
    int send_buffer_size = 512*1024;

    // 设置 SO_REUSEADDR
    if ((ret = setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval))) < 0)
    {
        return ret;
    }

    // 设置 SO_REUSEPORT（如果定义）
    if ((ret = setsockopt(sockfd, SOL_SOCKET, SO_REUSEPORT, &optval, sizeof(optval))) < 0)
    {
        return ret;
    }
    if ((ret = setsockopt(sockfd, SOL_SOCKET, SO_SNDBUF, &send_buffer_size, sizeof(send_buffer_size))) < 0)
    {
        return ret;
    }
    return 0;
}
/**
 * @brief 设置TCP套接字的keepalive选项
 * @param sockfd 需要设置keepalive选项的套接字文件描述符
 * @return 返回0表示设置成功
 */
int setTcpSocketKeepaliveoptions(int sockfd)
{
    int keepalive = 1;          // 开启TCP KeepAlive功能
    int keepidle = 180;         // 3min 无活动后开始探测
    int keepcnt = 3;            // 探测次数
    int keepintvl = 10;         // 探测间隔

    setsockopt(sockfd, SOL_SOCKET, SO_KEEPALIVE, (void *)&keepalive, sizeof(keepalive));
    setsockopt(sockfd, SOL_TCP, TCP_KEEPIDLE, (void *) &keepidle, sizeof (keepidle));
    setsockopt(sockfd, SOL_TCP, TCP_KEEPCNT, (void *)&keepcnt, sizeof (keepcnt));
    setsockopt(sockfd, SOL_TCP, TCP_KEEPINTVL, (void *)&keepintvl, sizeof (keepintvl));
    return 0;
}
int32_t cameraResolutionValueGet(int32_t chan, int32_t *width, int32_t *height)
{
    int32_t resolution = MM_VIDEO_RESOLUTION_720P;
    
    if (!width || !height)
    {
        return -1;
    }

    if (gRtspVideoCb.rtspVideoStreamResolutionGetCb)
    {
        resolution = gRtspVideoCb.rtspVideoStreamResolutionGetCb(chan);
    }

    switch (resolution)
    {
        case MM_VIDEO_RESOLUTION_SQCIF:
            *width = 128;
            *height = 96;
            break;
        case MM_VIDEO_RESOLUTION_QCIF:
            *width = 176;
            *height = 144;
            break;
        case MM_VIDEO_RESOLUTION_QVGA:
            *width = 320;
            *height = 240;
            break;
        case MM_VIDEO_RESOLUTION_CIF:
            *width = 352;
            *height = 288;
            break;
        case MM_VIDEO_RESOLUTION_VGA:
            *width = 640;
            *height = 480;
            break;
        case MM_VIDEO_RESOLUTION_4CIF:
            *width = 704;
            *height = 576;
            break;
        case MM_VIDEO_RESOLUTION_720P:
            *width = 1280;
            *height = 720;
            break;
        case MM_VIDEO_RESOLUTION_1080P:
            *width = 1920;
            *height = 1080;
            break;
        case MM_VIDEO_RESOLUTION_2K:
            *width = 2560;
            *height = 1440;
            break;
        default:
            *width = 1280;
            *height = 720;
            break;
    }

    return 0;
}
int32_t cameraSdpInfoGet(int32_t chan, char *buffer)
{
    int32_t resolution = MM_VIDEO_RESOLUTION_VGA;
    
    if (!buffer)
    {
        return -1;
    }

    if (gRtspVideoCb.rtspVideoStreamResolutionGetCb)
    {
        resolution = gRtspVideoCb.rtspVideoStreamResolutionGetCb(chan);
    }

    switch (resolution)
    {
        case MM_VIDEO_RESOLUTION_QCIF:
            strcat(buffer, "profile-level-id=42C00A;sprop-parameter-sets=Z0LACo2NUWJkIAAAAwAgAAAFEeEQjUA=,aM4xsg==");
            break;
        case MM_VIDEO_RESOLUTION_QVGA:
            strcat(buffer, "profile-level-id=42C00B;sprop-parameter-sets=Z0LAC42NUKD5CAAAAwAIAAADAUR4RCNQ,aM4xsg==");
            break;
        case MM_VIDEO_RESOLUTION_CIF:
            strcat(buffer, "profile-level-id=42C00B;sprop-parameter-sets=Z0LAC42NULBKQgAAAwACAAADAFEeEQjU,aM4xsg==");
            break;
        case MM_VIDEO_RESOLUTION_VGA:
            strcat(buffer, "profile-level-id=42C016;sprop-parameter-sets=Z0LAFo2NUFAekIAAAAMAgAAAFEeEQjU=,aM4xsg==");
            break;
        case MM_VIDEO_RESOLUTION_4CIF:
            strcat(buffer, "profile-level-id=42C016;sprop-parameter-sets=Z0LAFo2NUFgJJCAAAAMAIAAABRHhEI1A,aM4xsg==");
            break;
        case MM_VIDEO_RESOLUTION_720P:
            strcat(buffer, "profile-level-id=42C01F;sprop-parameter-sets=Z0LAH42NUCgC2QgAAAMACAAAAwFEeEQjUA==,aM4xsg==");
            break;
        case MM_VIDEO_RESOLUTION_1080P:
            strcat(buffer, "profile-level-id=42C028;sprop-parameter-sets=Z0LAKI2NUDwBEvLCAAADAAIAAAMAUR4RCNQ=,aM4xsg==");
            break;
        default:
            strcat(buffer, "profile-level-id=42C01F;sprop-parameter-sets=Z0LAH42NUCgC2QgAAAMACAAAAwFEeEQjUA==,aM4xsg==");
            break;
    }

    return 0;
}
mmH264Level_e getH264LevelByVideoResolution(mmVideoResolution_e resolution)
{
    mmH264Level_e h264Level;
    
    if ((resolution == MM_VIDEO_RESOLUTION_4CIF) 
        || (resolution == MM_VIDEO_RESOLUTION_VGA))
    {
        h264Level = MM_H264_LEVEL_3_0;
    }
    else if (resolution == MM_VIDEO_RESOLUTION_CIF)
    {
        h264Level = MM_H264_LEVEL_1_3;
    }
    else if (resolution == MM_VIDEO_RESOLUTION_QCIF)
    {
        h264Level = MM_H264_LEVEL_1_1;
    }
    else if (resolution == MM_VIDEO_RESOLUTION_720P)
    {
        h264Level = MM_H264_LEVEL_3_1;
    }
    else if (resolution == MM_VIDEO_RESOLUTION_1080P)
    {
        h264Level = MM_H264_LEVEL_4_0;
    }
    else
    {
        h264Level = MM_H264_LEVEL_1_3;
    }

    return h264Level;
}
int udpLocalPortOpen(uint16_t port, struct sockaddr *s_addr, int16_t *fd)
{
    struct sockaddr_in s = {0};
    int on = 1;//,v=1;
    struct in_addr addr = {0};
    char ip[32] = {0};

    if (!*fd)
    {
        if ((*fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
        {
            return ERROR;
        }
        // set to non-blocking
        if (ioctl(*fd, FIONBIO, &on) < 0) 
        {
            close(*fd);
            return ERROR;
        }
    }

    s.sin_family = AF_INET;
    s.sin_addr.s_addr = inet_addr("127.0.0.1");
    s.sin_port = htons(port);
    if (bind(*fd, (struct sockaddr *) &s, sizeof(s)))
    {
        close(*fd);
        return ERROR;
    }
    *s_addr = *((struct sockaddr *) &s);
    
    return OK;
}
status_t rtspAudioBackDataRelayFdCreat(int *rtpFd, int *rtcpFd, uint16_t port)
{
    struct sockaddr_in rtpSerPeer, rtcpSerPeer;

    if (!rtpFd || !rtcpFd)
    {
        return ERROR;
    }

    memset(&rtpSerPeer, 0, sizeof(struct sockaddr_in));
    memset(&rtcpSerPeer, 0, sizeof(struct sockaddr_in));
    
    udpLocalPortOpen(port, &rtpSerPeer, rtpFd);
    udpLocalPortOpen(port+1, &rtcpSerPeer, rtcpFd);
}

void *readAudioBackChannelDataFromSocket(void *arg)
{
    int sockfd = 0, sockfdRtcpFd = 0,rtpSendFd = 0, maxFd = 0, rtcpSendFd = 0;
    uint16_t pos = 0, port = 0;
    struct sockaddr_in client_addr = {0};
    struct sockaddr_in server_addr = {0};
    rtspSessionInfo_t *sessionInfo = NULL;
    udpInfo_t *udpInfo = NULL;
    char buffer[2*1024] = {0};
    int32_t size = sizeof(buffer);
    fd_set readfds; 
    struct timeval timeout;
    int activity = 0;
    ulist_t *sessionList = NULL;
    bool_t recvAudio = FALSE;
    socklen_t addr_len = sizeof(client_addr);
    int32_t len = 0;
    ssize_t bytes_sent = 0;
    struct sockaddr_in rtpOutPeer;
    struct sockaddr_in rtcpOutPeer;
    char *data = NULL;

    rtspRtpPortInfo_t *rtpPort = (rtspRtpPortInfo_t *)arg;
    sessionList = gRtspServerContext->sessionList;

    if (!rtpPort)
    {
        return NULL;
    }
    pos = 0;
    rtspSessionListLock();
    while (sessionList && !uListEol(sessionList, pos) && gRtspServerContext->valid)
    {
        sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
        if (sessionInfo && sessionInfo->recvAudio == TRUE)
        {
            recvAudio = TRUE;
            rtspSessionListUnlock();
            break;
        }
        pos++;
    }
    rtspSessionListUnlock();

    if (recvAudio == FALSE || !sessionInfo || sessionInfo->rtpTransportInfo.type == RTP_AVP_TCP_TYPE)
    {
        logInfo(rtspServerLogTag, "%s :%d no session need audio back data, detach audio phread.", __FUNCTION__, __LINE__);
        return NULL;
    }
    udpInfo = &sessionInfo->rtpTransportInfo.audioUdpInfo;
    sockfd = udpInfo->rtpFd;
    sockfdRtcpFd = udpInfo->rtcpFd;

    if (sockfd > 0)
    {
        set_socket_reuse_options(sockfd);
    }
    else
    {
        udpOpen(udpInfo->ser_ports.rtpPort, &sessionInfo->rtpTransportInfo.rtpSerPeer, &(udpInfo->rtpFd));
        udpConnect(&udpInfo->rtpOutPeer, &(udpInfo->rtpFd));
    }
    
    if (sockfdRtcpFd > 0)
    {
        set_socket_reuse_options(sockfdRtcpFd);
    }
    else
    {
        udpOpen(udpInfo->ser_ports.rtcpPort, &sessionInfo->rtpTransportInfo.rtcpSerPeer, &(udpInfo->rtcpFd));
        udpConnect(&udpInfo->rtcpOutPeer, &(udpInfo->rtcpFd));
    }

    if (sockfdRtcpFd > sockfd)
    {
        maxFd = sockfdRtcpFd + 1;
    }
    else
    {
        maxFd = sockfd + 1;
    }
    data = buffer+4;
    size -= 4;
    port = mmRtpPortGet();
    rtspAudioBackDataRelayFdCreat(&rtpSendFd, &rtcpSendFd, port);
 
    memset(&rtpOutPeer, 0, sizeof(struct sockaddr_in));
    memset(&rtcpOutPeer, 0, sizeof(struct sockaddr_in));
    rtpOutPeer.sin_family = AF_INET;
    rtpOutPeer.sin_addr.s_addr = inet_addr("127.0.0.1");
    rtpOutPeer.sin_port = htons(rtpPort->localRtpPort);
    rtcpOutPeer.sin_family = AF_INET;
    rtcpOutPeer.sin_addr.s_addr = inet_addr("127.0.0.1");
    rtcpOutPeer.sin_port = htons(rtpPort->localRtpPort+1);
    
    sessionInfo->rtspMcastInfo.timeout = configItemValueGetInteger(MCAST_CONF_TABLE_HEAD, MCAST_DYNAMIC_TABLE_HEAD, MCAST_DYNAMIC_IDLE_EXPIRES);
    if (sessionInfo->rtspMcastInfo.timeout > 0)
    {
        sessionInfo->rtspMcastInfo.timeout -= 1;
    }

    while (1)
    {
        timeout.tv_sec = 5;
        timeout.tv_usec = 0;
        recvAudio = FALSE;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        FD_SET(sockfdRtcpFd, &readfds);

        activity = select(maxFd, &readfds, NULL, NULL, &timeout);

        if (activity <= 0)
        {
            if (0 == uListSize(sessionList))
            {
                logInfo(rtspServerLogTag, "%s :%d not need audio data, detach audio phread.", __FUNCTION__, __LINE__);
                break;
            }
        #ifdef RTSP_AUDIO_BACKCHANNEL_USE_PA
            if (rtspAudioBackCallIdGet() < 0)
            {
                break;
            }
        #endif
            pos = 0;
            rtspSessionListLock();
            while (sessionList && !uListEol(sessionList, pos) && gRtspServerContext->valid)
            {
                sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
                if (sessionInfo && sessionInfo->recvAudio == TRUE)
                {
                    recvAudio = TRUE;
                    break;
                }
                pos++;
            }
            rtspSessionListUnlock();
            if (recvAudio == FALSE)
            {
                logInfo(rtspServerLogTag, "%s :%d no session need audio back data, detach audio phread.", __FUNCTION__, __LINE__);
                break;
            }
            continue;
        }

        memset(data, 0, size);
        if (FD_ISSET(sockfd, &readfds))
        {
            len = recvfrom(sockfd, data, size, 0, (struct sockaddr *)&client_addr, &addr_len);
            if (len > 0)
            {
                if ((time(NULL) - sessionInfo->rtspMcastInfo.rtpRecvTimestamp) > sessionInfo->rtspMcastInfo.timeout)
                {
                    if (sessionInfo->rtspMcastInfo.rtpRecvTimestamp > 0)
                    {
                        rtspRecvNewInComing(FALSE);
                    }
                }
                
                sessionInfo->rtspMcastInfo.rtpRecvTimestamp = time(NULL);
                bytes_sent = sendto(rtpSendFd, data, len, 0, (const struct sockaddr *)&rtpOutPeer, sizeof(struct sockaddr_in));
                if (bytes_sent == -1 && EINVAL == errno)
                {
                    logDebug(rtspServerLogTag, "%s %d sendto session 0x%x client write error.", __FUNCTION__, __LINE__, sessionInfo->sessionId);
                }
            }

        }

        memset(data, 0, size);
        if (FD_ISSET(sockfdRtcpFd, &readfds))
        {
            len = recvfrom(sockfdRtcpFd, data, size, 0, (struct sockaddr *)&client_addr, &addr_len);
            if (len > 0)
            {
                bytes_sent = sendto(rtcpSendFd, data, len, 0, (const struct sockaddr *)&rtcpOutPeer, sizeof(struct sockaddr_in));
                if (bytes_sent == -1 && EINVAL == errno)
                {
                    logDebug(rtspServerLogTag, "%s %d sendto session 0x%x client write error.", __FUNCTION__, __LINE__, sessionInfo->sessionId);
                }
            }

        }

    }
    close(rtpSendFd);
    close(rtcpSendFd);
    mmRtpPortFree(port);
    gRtspAudioBackMediaStart = -1;
}
int32_t  rtspStartAudioBackRtpThread(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    rtspRtpPortInfo_t *rtpPort = (rtspRtpPortInfo_t *)eventParam;
    pthread_t tRtpThread;
    pthread_attr_t attr;
    struct sched_param param = { .sched_priority = 50};

    if (rtpPort)
    {
        pthread_attr_init(&attr);
        pthread_attr_setschedpolicy(&attr, SCHED_FIFO);
        pthread_attr_setschedparam(&attr, &param);
        pthread_create(&tRtpThread, &attr, readAudioBackChannelDataFromSocket, rtpPort);
    
        pthread_detach(tRtpThread);
    }
    return 0;
}

/** RTP 固定头最短 12 字节，含 CSRC 时 payload 起始后移。返回 0 表示无法解析。 */
STATIC size_t rtspRtpPayloadOffset(const uint8_t *rtp, uint16_t rtpLen)
{
    size_t off = 12u + (size_t)(rtp[0] & 0x0Fu) * 4u;
    return (rtpLen > off) ? off : 0u;
}

/**
 * 非 IDR 的图像 VCL 不转发；6/7/8 仍转发；见到 IDR 起点则 *sawIdrStart=TRUE。
 * 判断类型覆盖单 NAL、STAP-A、FU-A
 */
STATIC bool_t rtspRtpH264IdrGate(const uint8_t *rtp, uint16_t rtpLen, bool_t *sawIdrStart)
{
    size_t off = rtspRtpPayloadOffset(rtp, rtpLen);
    uint8_t nalType;

    *sawIdrStart = FALSE;
    if (off == 0u)
    {
        return FALSE;
    }
    nalType = rtp[off] & 0x1Fu;

    if (nalType >= 1u && nalType <= 23u) //单 NAL
    {
        if (nalType == 6u || nalType == 7u || nalType == 8u)
        {
            return TRUE;
        }
        if (nalType == 5u)
        {
            *sawIdrStart = TRUE;
            return TRUE;
        }
        return FALSE;
    }
    else if (nalType == 24u) //STAP-A
    {
        size_t i = 1u;
        bool_t hasIdr = FALSE;
        bool_t hasAux = FALSE;

        while (i + 2u <= (size_t)(rtpLen - off))
        {
            uint16_t sz = ((uint16_t)rtp[off + i] << 8) | (uint16_t)rtp[off + i + 1u];
            i += 2u;
            if (sz == 0u || off + i + sz > (size_t)rtpLen)
            {
                return FALSE;
            }
            {
                uint8_t nt = rtp[off + i] & 0x1Fu;
                if (nt == 5u)
                {
                    hasIdr = TRUE;
                }
                else if (nt == 6u || nt == 7u || nt == 8u)
                {
                    hasAux = TRUE;
                }
            }
            i += sz;
        }
        if (hasIdr)
        {
            *sawIdrStart = TRUE;
            return TRUE;
        }
        return hasAux;
    }
    else if (nalType == 28u && (size_t)(rtpLen - off) >= 2u) //FU-A分片
    {
        uint8_t fu = rtp[off + 1u];
        if ((fu & 0x80u) != 0u && (fu & 0x1Fu) == 5u)
        {
            *sawIdrStart = TRUE;
            return TRUE;
        }
    }
    return FALSE;
}

STATIC bool_t rtspSessionVideoShouldSendRtp(rtspSessionInfo_t *sessionInfo, const uint8_t *rtp, uint16_t rtpLen)
{
    bool_t sawIdrStart = FALSE;

    if (!sessionInfo->videoWaitIdr)
    {
        return TRUE;
    }
    if (!rtspRtpH264IdrGate(rtp, rtpLen, &sawIdrStart))
    {
        return FALSE;
    }
    if (sawIdrStart)
    {
        sessionInfo->videoWaitIdr = FALSE;
    }
    return TRUE;
}

void *readAudioFromSocket(void)
{
    int sockfd = 0, sockfdRtcpFd = 0,rtpSendFd = 0, maxFd = 0;
    struct sockaddr_in client_addr = {0};
    struct sockaddr_in server_addr = {0};
    struct sockaddr_in serverRtcpaddr = {0};
    struct sockaddr_in sendToaddr = {0};
    struct sockaddr_in srcaddr = {0};
    socklen_t addr_len = sizeof(client_addr);
    char buffer[2*1024] = {0};
    int32_t size = sizeof(buffer);
    rtspSessionInfo_t *sessionInfo = NULL;
    ulist_t *sessionList = NULL;
    int32_t pos = 0;
    uint16_t ret = -1;
    fd_set readfds; 
    struct timeval timeout;
    bool_t playAudio = FALSE;
    uint16_t len = 0, networkOrder = 0;
    int activity = 0;
    char *data = NULL;
    ssize_t bytes_sent = 0;
    uint16_t audioCseq = 0;
    uint32_t audioRtpTimeStamp = 0;
    uint32_t audioSSRC = 0;
    uint32_t audioCurRtpTimeStamp = 0;
    uint32_t currRtpTimeStamp = 0, prevRtpTimeStamp = 0;
    
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0 || NULL == gRtspServerContext)
    {
        return NULL;
    }

    set_socket_reuse_options(sockfd);

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");// 本地回环地址
    server_addr.sin_port = htons(RTSP_MEDIA_DATA_RTP);
    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        close(sockfd);
        return NULL;
    }

    if ((sockfdRtcpFd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
        close(sockfd);
        return NULL;
    }

    set_socket_reuse_options(sockfdRtcpFd);

    memset(&serverRtcpaddr, 0, sizeof(serverRtcpaddr));
    serverRtcpaddr.sin_family = AF_INET;
    serverRtcpaddr.sin_addr.s_addr = inet_addr("127.0.0.1");// 本地回环地址
    serverRtcpaddr.sin_port = htons(RTSP_MEDIA_DATA_RTCP);
    if (bind(sockfdRtcpFd, (const struct sockaddr *)&serverRtcpaddr, sizeof(serverRtcpaddr)) < 0)
    {
        close(sockfdRtcpFd);
        return NULL;
    }

    if (sockfdRtcpFd > sockfd)
    {
        maxFd = sockfdRtcpFd + 1;
    }
    else
    {
        maxFd = sockfd + 1;
    }
    sessionList = gRtspServerContext->sessionList;
    data = buffer+4;
    while (1)
    {
        timeout.tv_sec = 5;
        timeout.tv_usec = 0;
        playAudio = FALSE;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        FD_SET(sockfdRtcpFd, &readfds);

        activity = select(maxFd, &readfds, NULL, NULL, &timeout);

        if (activity <= 0)
        {
            if (0 == uListSize(sessionList) || gMmAudioStreamId < 0)
            {
                logInfo(rtspServerLogTag, "%s :%d not need audio data, detach audio phread.", __FUNCTION__, __LINE__);
                break;
            }
            pos = 0;
            rtspSessionListLock();
            while (sessionList && !uListEol(sessionList, pos) && gRtspServerContext->valid)
            {
                sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
                if (sessionInfo && sessionInfo->playAudio == TRUE)
                {
                    playAudio = TRUE;
                    rtspSessionListUnlock();
                    break;
                }
                pos++;
            }
            rtspSessionListUnlock();
            if (playAudio == FALSE)
            {
                logInfo(rtspServerLogTag, "%s :%d no session need audio data, detach audio phread.", __FUNCTION__, __LINE__);
                break;
            }
            continue;
        }

        memset(data, 0, size);
        if (FD_ISSET(sockfd, &readfds))
        {
            len = recvfrom(sockfd, data, size, 0, (struct sockaddr *)&client_addr, &addr_len);
            if (len > 0)
            {
                pos = 0;
                audioCurRtpTimeStamp = 0;
                playAudio = FALSE;
                memcpy(&audioCurRtpTimeStamp, data+4, sizeof(uint32_t));
                rtspSessionListLock();
                if (gRtspServerContext)
                {
                    sessionList = gRtspServerContext->sessionList;
                }
                else
                {
                    sessionList = NULL;
                }
                while (sessionList && !uListEol(sessionList, pos) && gRtspServerContext->valid)
                {
                    sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
                    if (sessionInfo  && sessionInfo->curState == RTSP_STATE_PLAYING)
                    { 
                        if (sessionInfo->rtpTransportInfo.type == RTP_AVP_TYPE && sessionInfo->playAudio == TRUE)
                        {
                            playAudio = TRUE;
                            rtpSendFd = sessionInfo->rtpTransportInfo.audioUdpInfo.rtpFd;
                            audioCseq = htons(sessionInfo->audioCseq);
                            
                            if (sessionInfo->audioLastRtpTimeStamp != audioCurRtpTimeStamp)
                            {
                                if (sessionInfo->audioLastRtpTimeStamp != 0)
                                {
                                    currRtpTimeStamp = htonl(audioCurRtpTimeStamp);
                                    prevRtpTimeStamp = htonl(sessionInfo->audioLastRtpTimeStamp);
                                    
                                    if (currRtpTimeStamp < prevRtpTimeStamp)
                                    {
                                        sessionInfo->audioRtpTimeStamp += (0xFFFFFFFF - prevRtpTimeStamp + currRtpTimeStamp);
                                    }
                                    else
                                    {
                                        sessionInfo->audioRtpTimeStamp += (currRtpTimeStamp - prevRtpTimeStamp);
                                    }             
                                }
                                sessionInfo->audioLastRtpTimeStamp = audioCurRtpTimeStamp;
                            }
                            audioRtpTimeStamp = htonl(sessionInfo->audioRtpTimeStamp);
                            audioSSRC = htonl(sessionInfo->audioSSRC);
                            
                            memcpy(data+2, &audioCseq, sizeof(uint16_t));
                            memcpy(data+4, &audioRtpTimeStamp, sizeof(uint32_t));
                            memcpy(data+8, &audioSSRC, sizeof(uint32_t));
                            bytes_sent = sendto(rtpSendFd, data, len, 0, (const struct sockaddr *)&sessionInfo->rtpTransportInfo.audioUdpInfo.rtpOutPeer, sizeof(struct sockaddr_in));
                            if (bytes_sent == -1 && EINVAL == errno)
                            {
                                logDebug(rtspServerLogTag, "%s %d sendto session 0x%x client write error.", __FUNCTION__, __LINE__, sessionInfo->sessionId);
                            }
                            sessionInfo->audioCseq++;

                        }
                        else if (sessionInfo->rtpTransportInfo.type == RTP_AVP_TCP_TYPE && sessionInfo->playAudio == TRUE)
                        {
                            playAudio = TRUE;
                            buffer[0] = 0x24;
                            buffer[1] = 0x02;
                            networkOrder = htons(len);
                            memcpy(buffer+2, &networkOrder, sizeof(uint16_t));
                            audioCseq = htons(sessionInfo->audioCseq);

                            if (sessionInfo->audioLastRtpTimeStamp != audioCurRtpTimeStamp)
                            {
                                if (sessionInfo->audioLastRtpTimeStamp != 0)
                                {
                                    currRtpTimeStamp = htonl(audioCurRtpTimeStamp);
                                    prevRtpTimeStamp = htonl(sessionInfo->audioLastRtpTimeStamp);
                                    if (currRtpTimeStamp < prevRtpTimeStamp)
                                    {
                                        sessionInfo->audioRtpTimeStamp += (0xFFFFFFFF - prevRtpTimeStamp + currRtpTimeStamp);
                                        logDebug(rtspServerLogTag, "%s %d prevRtpTimeStamp:%lu, currRtpTimeStamp:%lu, audioRtpTimeStamp:%lu\n", 
                                                                    __FUNCTION__, __LINE__, prevRtpTimeStamp, currRtpTimeStamp, sessionInfo->audioRtpTimeStamp);
                                    }
                                    else
                                    {
                                        sessionInfo->audioRtpTimeStamp += (currRtpTimeStamp - prevRtpTimeStamp);
                                    }
                                }
                                sessionInfo->audioLastRtpTimeStamp = audioCurRtpTimeStamp;
                            }
                            audioRtpTimeStamp = htonl(sessionInfo->audioRtpTimeStamp);
                            audioSSRC = htonl(sessionInfo->audioSSRC);

                            memcpy(data+2, &audioCseq, sizeof(uint16_t));
                            memcpy(data+4, &audioRtpTimeStamp, sizeof(uint32_t));
                            memcpy(data+8, &audioSSRC, sizeof(uint32_t));
                            ret = tcpWrite(sessionInfo->clientSocket, buffer, len+4);
                            if (ret != OK)
                            {
                                logInfo(rtspServerLogTag, "%s session 0x%x client write error.", __FUNCTION__, sessionInfo->sessionId);
                            }
                            sessionInfo->audioCseq++;

                        }
                    }
                    pos++;
                }
                rtspSessionListUnlock();
                if (FALSE == playAudio)
                {
                    break;
                }

            }
            len = 0;
            memset(buffer, 0, sizeof(buffer));
        }
        
        if (FD_ISSET(sockfdRtcpFd, &readfds))
        {
            len = recvfrom(sockfdRtcpFd, data, size, 0, (struct sockaddr *)&client_addr, &addr_len);
            if (len > 0)
            {
                pos = 0;
                playAudio = FALSE;
                
                rtspSessionListLock();
                if (gRtspServerContext)
                {
                    sessionList = gRtspServerContext->sessionList;
                }
                else
                {
                    sessionList = NULL;
                }
                while (sessionList && !uListEol(sessionList, pos) && gRtspServerContext->valid)
                {
                    sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
                    if (sessionInfo && sessionInfo->curState == RTSP_STATE_PLAYING)
                    { 
                        if (sessionInfo->rtpTransportInfo.type == RTP_AVP_TYPE && sessionInfo->playAudio == TRUE)
                        {
                            playAudio = TRUE;
                            rtpSendFd = sessionInfo->rtpTransportInfo.audioUdpInfo.rtcpFd;
                            audioRtpTimeStamp = htonl(sessionInfo->audioRtpTimeStamp);
                            audioSSRC = htonl(sessionInfo->audioSSRC);
                            memcpy(data+4, &audioSSRC, sizeof(uint32_t));
                            memcpy(data+16, &audioRtpTimeStamp, sizeof(uint32_t));
                            if (len > 28)
                            {
                                memcpy(data+28, &audioSSRC, sizeof(uint32_t));
                            }
                            bytes_sent = sendto(rtpSendFd, data, len, 0, (const struct sockaddr *)&sessionInfo->rtpTransportInfo.audioUdpInfo.rtcpOutPeer, sizeof(struct sockaddr_in));
                            if (bytes_sent == -1 || bytes_sent != len)
                            {
                                logDebug(rtspServerLogTag, "%s Warning: Not all data was sent, only %zd out of %zu bytes.", __FUNCTION__, bytes_sent, len);
                            }
                            
                        }
                        else if (sessionInfo->rtpTransportInfo.type == RTP_AVP_TCP_TYPE && sessionInfo->playAudio == TRUE)
                        {
                            playAudio = TRUE;
                            buffer[0] = 0x24;
                            buffer[1] = 0x03;
                            networkOrder = htons(len);
                            memcpy(buffer+2, &networkOrder, sizeof(uint16_t));
                            audioRtpTimeStamp = htonl(sessionInfo->audioRtpTimeStamp);
                            audioSSRC = htonl(sessionInfo->audioSSRC);
                            memcpy(data+4, &audioSSRC, sizeof(uint32_t));
                            memcpy(data+16, &audioRtpTimeStamp, sizeof(uint32_t));
                            if (len > 28)
                            {
                                memcpy(data+28, &audioSSRC, sizeof(uint32_t));
                            }
                            ret = tcpWrite(sessionInfo->clientSocket, buffer, len+4);
                            if (ret != OK)
                            {
                                logDebug(rtspServerLogTag, "%s session 0x%x client write error.", __FUNCTION__, sessionInfo->sessionId);
                            }
                        }
                    }
                    pos++;
                }
                rtspSessionListUnlock();
                if (FALSE == playAudio)
                {
                    break;
                }
            }
            memset(buffer, 0, sizeof(buffer));
        }
    }

    close(sockfd);
    close(sockfdRtcpFd);
    gRtspAudioMediaStart = -1;
    logInfo(rtspServerLogTag, "%s stop success", __FUNCTION__);
    return NULL;
}

void *readVideoFromSocket(void *arg)
{
    uint8_t chan = *(uint8_t *)arg;
    int sockfd = 0, rtpSendFd = 0, sockfdRtcpFd = 0, maxFd = 0;
    struct sockaddr_in client_addr = {0};
    struct sockaddr_in server_addr = {0};
    struct sockaddr_in sendToaddr = {0};
    struct sockaddr_in serverRtcpaddr = {0};
    struct sockaddr_in srcaddr = {0};
    socklen_t addr_len = sizeof(client_addr);
    char buffer[2*1024] = {0};
    rtspSessionInfo_t *sessionInfo = NULL;
    ulist_t *sessionList = NULL;
    int32_t pos;
    uint16_t ret = -1;
    uint16_t seq = 0, preseq = 0, net_seq = 0;
    fd_set readfds; 
    bool_t playVideo = FALSE;
    uint16_t len = 0, networkOrder = 0;
    char *data = NULL;
    int32_t size = sizeof(buffer);
    ssize_t bytes_sent = 0;
    struct timeval timeout;
    FILE *yuv_file = NULL;
    uint16_t videoCseq = 0;
    uint32_t videoRtpTimeStamp = 0;
    uint32_t videoSSRC = 0;
    uint32_t videoCurrRtpTimeStamp = 0;
    uint32_t currRtpTimeStamp = 0, prevRtpTimeStamp = 0;
    bool_t isIpcamera = FALSE;
    
#ifdef __IPC_SUPPORT__
    if (IPC_STATUS_CONNECT_SUCCESS == ipcStatusGet())
    {
        isIpcamera = TRUE;
    }
#endif  
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0 || NULL == gRtspServerContext)
    {
        return NULL;
    }

    set_socket_reuse_options(sockfd);

    int rcv_buf_size = 1024 * 1024; // 1 MB
    if (setsockopt(sockfd, SOL_SOCKET, SO_RCVBUF, &rcv_buf_size, sizeof(int)) == -1) 
    {
        fprintf(stderr, "Set SO_RCVBUF fail: %s\n", strerror(errno));
        return -1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = inet_addr("127.0.0.1");// 本地回环地址
    if (1 == chan)
    {
        server_addr.sin_port = htons(RTSP_MEDIA_DATA_VIDEO1_RTP);
    }
    else if (2 == chan)
    {
        server_addr.sin_port = htons(RTSP_MEDIA_DATA_VIDEO2_RTP);
    }
    else 
    {
        return NULL;
    }
    
    if (bind(sockfd, (const struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        close(sockfd);
        return NULL;
    }

    if ((sockfdRtcpFd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
    {
       close(sockfd);
       return NULL;
    }

    set_socket_reuse_options(sockfdRtcpFd);

    memset(&serverRtcpaddr, 0, sizeof(serverRtcpaddr));
    serverRtcpaddr.sin_family = AF_INET;
    serverRtcpaddr.sin_addr.s_addr = inet_addr("127.0.0.1");// 本地回环地址
    if (1 == chan)
    {
        serverRtcpaddr.sin_port = htons(RTSP_MEDIA_DATA_VIDEO1_RTCP);
    }
    else if (2 == chan)
    {
        serverRtcpaddr.sin_port = htons(RTSP_MEDIA_DATA_VIDEO2_RTCP);
    }
    else 
    {
        serverRtcpaddr.sin_port = htons(RTSP_MEDIA_DATA_VIDEO1_RTCP);
    }

    if (bind(sockfdRtcpFd, (const struct sockaddr *)&serverRtcpaddr, sizeof(serverRtcpaddr)) < 0)
    {
       close(sockfdRtcpFd);
       close(sockfd);
       return NULL;
    }

    if (sockfdRtcpFd > sockfd)
    {
       maxFd = sockfdRtcpFd + 1;
    }
    else
    {
       maxFd = sockfd + 1;
    }
    data = buffer + 4;
    size -= 4;
    while (1) 
    {
        timeout.tv_sec = 5;
        timeout.tv_usec = 0;
        FD_ZERO(&readfds);
        FD_SET(sockfd, &readfds);
        FD_SET(sockfdRtcpFd, &readfds);

        int activity = select(maxFd, &readfds, NULL, NULL, &timeout);

        if (activity <= 0)
        {
            if (0 == uListSize(sessionList) || gMmVideoStreamId[chan-1] < 0)
            {
                logInfo(rtspServerLogTag, "%s :%d not need video data, detach video phread.", __FUNCTION__, __LINE__);
                break;
            }
            pos = 0;
            rtspSessionListLock();
            while (sessionList && !uListEol(sessionList, pos) && gRtspServerContext->valid)
            {
                sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
                if (sessionInfo && sessionInfo->playVideo == TRUE)
                {
                    playVideo = TRUE;
                    rtspSessionListUnlock();
                    break;
                }
                pos++;
            }
            rtspSessionListUnlock();
            if (playVideo == FALSE)
            {
                logInfo(rtspServerLogTag, "%s :%d no session need video data, detach video phread.", __FUNCTION__, __LINE__);
                break;
            }

            if (TRUE == isIpcamera)
            {
                logError(rtspServerLogTag, "%s ip camera connect fail!!!!.", __FUNCTION__);
                break;
            }
            else
            {
                continue;
            }
        }

        memset(data, 0, size);
        if (FD_ISSET(sockfd, &readfds))
        {
            len = recvfrom(sockfd, data, size, 0, (struct sockaddr *)&client_addr, &addr_len);
            if (len > 0)
            {
                pos = 0;
                videoCurrRtpTimeStamp = 0;
                memcpy(&videoCurrRtpTimeStamp, data+4, sizeof(uint32_t));
                memcpy(&net_seq, data+2, sizeof(uint16_t));
                seq = ntohs(net_seq);

                if (seq != 0 && seq != preseq + 1)
                {
                    logError(rtspServerLogTag, "%s seq error, preseq:%d, seq:%d.", __FUNCTION__, preseq, seq);
                }
                preseq = seq;

                playVideo = FALSE;
                rtspSessionListLock();
                if (gRtspServerContext)
                {
                    sessionList = gRtspServerContext->sessionList;
                }
                else
                {
                    sessionList = NULL;
                }
                while (sessionList && !uListEol(sessionList, pos) && gRtspServerContext->valid)
                {
                    sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
                    
                    if (sessionInfo  && sessionInfo->curState == RTSP_STATE_PLAYING)
                    { 
                        if (sessionInfo->rtpTransportInfo.type == RTP_AVP_TYPE && sessionInfo->playVideo == TRUE && sessionInfo->videoStreamSeq == chan)
                        {
                            playVideo = TRUE;
                            if (!rtspSessionVideoShouldSendRtp(sessionInfo, (const uint8_t *)data, len))
                            {
                                pos++;
                                continue;
                            }
                            rtpSendFd = sessionInfo->rtpTransportInfo.videoUdpInfo.rtpFd;
                            videoCseq = htons(sessionInfo->videoCseq);
                            
                            
                            if (sessionInfo->videoLastRtpTimeStamp != videoCurrRtpTimeStamp)
                            {
                                if (sessionInfo->videoLastRtpTimeStamp != 0)
                                {
                                    currRtpTimeStamp = htonl(videoCurrRtpTimeStamp);
                                    prevRtpTimeStamp = htonl(sessionInfo->videoLastRtpTimeStamp);
                                    if (currRtpTimeStamp < prevRtpTimeStamp)
                                    {
                                        sessionInfo->videoRtpTimeStamp += (0xFFFFFFFF - prevRtpTimeStamp + currRtpTimeStamp);
                                        logDebug(rtspServerLogTag, "%s %d prevRtpTimeStamp:%lu, currRtpTimeStamp:%lu, videoRtpTimeStamp:%lu\n", 
                                                                    __FUNCTION__, __LINE__, prevRtpTimeStamp, currRtpTimeStamp, sessionInfo->videoRtpTimeStamp);
                                    }
                                    else
                                    {
                                        sessionInfo->videoRtpTimeStamp += (currRtpTimeStamp - prevRtpTimeStamp);
                                    }
                                    
                                }
                                sessionInfo->videoLastRtpTimeStamp = videoCurrRtpTimeStamp;
                            }
                            videoRtpTimeStamp = htonl(sessionInfo->videoRtpTimeStamp);
                            videoSSRC = htonl(sessionInfo->videoSSRC);

                            memcpy(data+2, &videoCseq, sizeof(uint16_t));
                            memcpy(data+4, &videoRtpTimeStamp, sizeof(uint32_t));
                            memcpy(data+8, &videoSSRC, sizeof(uint32_t));
                            bytes_sent = sendto(rtpSendFd, data, len, 0, (const struct sockaddr *)&sessionInfo->rtpTransportInfo.videoUdpInfo.rtpOutPeer, sizeof(struct sockaddr_in));
                            if (bytes_sent == -1 && EINVAL == errno)
                            {
                                logDebug(rtspServerLogTag, "%s %d sendto session 0x%x client write error.", __FUNCTION__, __LINE__, sessionInfo->sessionId);
                            }
                            sessionInfo->videoCseq++;
                            
                        }
                        else if (sessionInfo->rtpTransportInfo.type == RTP_AVP_TCP_TYPE && sessionInfo->playVideo == TRUE && sessionInfo->videoStreamSeq == chan)
                        {
                            playVideo = TRUE;
                            if (!rtspSessionVideoShouldSendRtp(sessionInfo, (const uint8_t *)data, len))
                            {
                                pos++;
                                continue;
                            }
                            buffer[0] = 0x24;
                            buffer[1] = 0;
                            networkOrder = htons(len);
                            memcpy(buffer+2, &networkOrder, sizeof(uint16_t));
                            videoCseq = htons(sessionInfo->videoCseq);

                            if (sessionInfo->videoLastRtpTimeStamp != videoCurrRtpTimeStamp)
                            {
                                if (sessionInfo->videoLastRtpTimeStamp != 0)
                                {
                                    currRtpTimeStamp = htonl(videoCurrRtpTimeStamp);
                                    prevRtpTimeStamp = htonl(sessionInfo->videoLastRtpTimeStamp);
                                    if (currRtpTimeStamp < prevRtpTimeStamp)
                                    {
                                        sessionInfo->videoRtpTimeStamp += (0xFFFFFFFF - prevRtpTimeStamp + currRtpTimeStamp);
                                        logDebug(rtspServerLogTag, "%s %d prevRtpTimeStamp:%lu, currRtpTimeStamp:%lu, videoRtpTimeStamp:%lu\n", 
                                                                __FUNCTION__, __LINE__, prevRtpTimeStamp, currRtpTimeStamp, sessionInfo->videoRtpTimeStamp);
                                    }
                                    else
                                    {
                                        sessionInfo->videoRtpTimeStamp += (currRtpTimeStamp - prevRtpTimeStamp);
                                    }
                                }
                                sessionInfo->videoLastRtpTimeStamp = videoCurrRtpTimeStamp;
                            }
                            videoRtpTimeStamp = htonl(sessionInfo->videoRtpTimeStamp);
                            videoSSRC = htonl(sessionInfo->videoSSRC);
                            memcpy(data+2, &videoCseq, sizeof(uint16_t));
                            memcpy(data+4, &videoRtpTimeStamp, sizeof(uint32_t));
                            memcpy(data+8, &videoSSRC, sizeof(uint32_t));
                            ret = tcpWrite(sessionInfo->clientSocket, buffer, len+4);
                            if (ret != OK)
                            {
                                logInfo(rtspServerLogTag, "%s session 0x%x client write error.", __FUNCTION__, sessionInfo->sessionId);
                            }
                            sessionInfo->videoCseq++;

                        }
                    }
                    pos++;
                    
                }
                rtspSessionListUnlock();
                if (playVideo == FALSE)
                {
                    memset(buffer, 0, sizeof(buffer));
                    logInfo(rtspServerLogTag, "%s no session need video data.", __FUNCTION__);
                    break;
                }

            }

            len = 0;
            memset(buffer, 0, sizeof(buffer));
        }
        
        if (FD_ISSET(sockfdRtcpFd, &readfds))
        {
            len = recvfrom(sockfdRtcpFd, data, size, 0, (struct sockaddr *)&client_addr, &addr_len);
            if (len > 0)
            {
                pos = 0;
                playVideo = FALSE;

                rtspSessionListLock();
                if (gRtspServerContext)
                {
                    sessionList = gRtspServerContext->sessionList;
                }
                else
                {
                    sessionList = NULL;
                }
                while (sessionList && !uListEol(sessionList, pos) && gRtspServerContext->valid)
                {
                    sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
                    if (sessionInfo && sessionInfo->curState == RTSP_STATE_PLAYING)
                    { 
                        if (sessionInfo->rtpTransportInfo.type == RTP_AVP_TYPE && sessionInfo->playVideo == TRUE && sessionInfo->videoStreamSeq == chan)
                        {
                            playVideo = TRUE;
                            rtpSendFd = sessionInfo->rtpTransportInfo.videoUdpInfo.rtcpFd;
                            videoRtpTimeStamp = htonl(sessionInfo->videoRtpTimeStamp);
                            videoSSRC = htonl(sessionInfo->videoSSRC);
                            memcpy(data+4, &videoSSRC, sizeof(uint32_t));
                            memcpy(data+16, &videoRtpTimeStamp, sizeof(uint32_t));
                            if (len > 28)
                            {
                                memcpy(data+28, &videoSSRC, sizeof(uint32_t));
                            }
                            bytes_sent = sendto(rtpSendFd, data, len, 0, (const struct sockaddr *)&sessionInfo->rtpTransportInfo.videoUdpInfo.rtcpOutPeer, sizeof(struct sockaddr_in));
                            if (bytes_sent == -1 || bytes_sent != len)
                            {
                                logDebug(rtspServerLogTag, "%s Warning: Not all data was sent, only %zd out of %zu bytes.", __FUNCTION__, bytes_sent, len);
                            }
                        }
                        else if (sessionInfo->rtpTransportInfo.type == RTP_AVP_TCP_TYPE && sessionInfo->playVideo == TRUE && sessionInfo->videoStreamSeq == chan)
                        {
                            playVideo = TRUE;
                            buffer[0] = 0x24;
                            buffer[1] = 0x01;
                            networkOrder = htons(len);
                            memcpy(buffer+2, &networkOrder, sizeof(uint16_t));
                            videoRtpTimeStamp = htonl(sessionInfo->videoRtpTimeStamp);
                            videoSSRC = htonl(sessionInfo->videoSSRC);
                            memcpy(data+4, &videoSSRC, sizeof(uint32_t));
                            memcpy(data+16, &videoRtpTimeStamp, sizeof(uint32_t));
                            if (len > 28)
                            {
                                memcpy(data+28, &videoSSRC, sizeof(uint32_t));
                            }
                            ret = tcpWrite(sessionInfo->clientSocket, buffer, len+4);
                            if (ret != OK)
                            {
                               logInfo(rtspServerLogTag, "%s session 0x%x client write error.", __FUNCTION__, sessionInfo->sessionId);
                            }
                        }
                    }
                    pos++;
                }
                rtspSessionListUnlock();
                if (playVideo == FALSE)
                {
                    memset(buffer, 0, sizeof(buffer));
                    logInfo(rtspServerLogTag, "%s no session need video data.", __FUNCTION__);
                    break;
                }
            }
            memset(buffer, 0, sizeof(buffer));
        }
    }

    close(sockfd);
    close(sockfdRtcpFd);
    gRtspVideoMediaStart[chan-1] = -1;
    logInfo(rtspServerLogTag, "%s stop success", __FUNCTION__);
    return NULL;
}
STATIC void rtspMediaStreamDestoryCheck(rtspSessionInfo_t *sessionInfo)
{
    int videoChan = 0;
    if (!sessionInfo || !gRtspServerContext)
    {
        return ;
    }

    if (sessionInfo->videoStreamSeq > 0)
    {
        videoChan = sessionInfo->videoStreamSeq-1;
    }

    if (sessionInfo->playAudio == TRUE && gRtspServerContext->audioStreamNum > 0)
    {
        gRtspServerContext->audioStreamNum--;
    }

    if (sessionInfo->playVideo == TRUE && gRtspServerContext->videoStreamNum[videoChan] > 0)
    {
        gRtspServerContext->videoStreamNum[videoChan]--;
    }

    if (gRtspServerContext->audioStreamNum <= 0 && gMmAudioStreamId >= 0)
    {
        if (gMmaDeviceOpsFunc.detach)
        {
            gMmaDeviceOpsFunc.detach(MM_DEV_AUDIO_HANDSFREE, gMmAudioStreamId);
        }
        if (gMmaStreamOpsFunc.destroy)
        {
            gMmaStreamOpsFunc.destroy(gMmAudioStreamId);
        }
        logInfo(rtspServerLogTag, "%s destory audio stream Success . mmStreamId=%d", __FUNCTION__, gMmAudioStreamId);
        gMmAudioStreamId = -1;
    }

    if (gRtspServerContext->videoStreamNum[videoChan] <= 0 && gMmVideoStreamId[videoChan] >= 0)
    {
        mmDeviceDetach(gMmVideoStreamId[videoChan]);
        mmStreamDestroy(gMmVideoStreamId[videoChan]);
        logInfo(rtspServerLogTag, "%s destory video stream Success mmStreamId=%d", __FUNCTION__, gMmVideoStreamId[videoChan]);
        gMmVideoStreamId[videoChan] = -1;
    }
#ifdef RTSP_AUDIO_BACKCHANNEL_USE_PA
    if (sessionInfo->recvAudio == TRUE)
    {
        rtspAudioBackCloseCall();
    }
#endif

}
STATIC void rtspAudioMediaStart(rtspSessionInfo_t *sessionInfo)
{
    mmStreamParam_t param = {0};
    mmStreamId_t mmStreamId = 0;
    pthread_t read_thread;
    status_t ret = ERROR;

    
    if (!sessionInfo || gMmAudioStreamId >= 0)
    {
        logInfo(rtspServerLogTag, "%s no need create audio stream . mmStreamId=%d", __FUNCTION__, gMmAudioStreamId);
        return;
    }
    
    memset(&param, 0, sizeof(mmStreamParam_t));
    param.type = MM_STREAM_AUDIO;
    param.codec = MM_CODEC_G711_ULAW;
    param.codecInfo.codecNum = 1;
    param.codecInfo.codecParam[0].codec = MM_CODEC_G711_ULAW;
    param.codecInfo.codecParam[0].ingressPt = 0;
    param.codecInfo.codecParam[0].egressPt = 0;
    param.media.audio.ptime = 20;
    param.rtp.ver = MM_IPV4;
    param.rtp.localRtpPort = RTSP_MEDIA_DATA_LOCAL_RTP;
    param.rtp.localRtcpPort = RTSP_MEDIA_DATA_LOCAL_RTCP;
    param.ingressPt = 0;
    param.rtp.remoteAddr.v4 = htonl((inet_addr("127.0.0.1")));
    param.rtp.remoteRtpPort = RTSP_MEDIA_DATA_RTP;
    param.rtp.remoteRtcpPort = RTSP_MEDIA_DATA_RTCP;
    param.egressPt = 0;
    param.direction = MM_DIR_SENDONLY;
    
    if (gMmaStreamOpsFunc.create)
    {
        gMmAudioStreamId = gMmaStreamOpsFunc.create(MM_DEV_AUDIO_HANDSFREE, &param);
    }
    if (gMmaDeviceOpsFunc.attach && gMmAudioStreamId >= 0)
    {
        ret = gMmaDeviceOpsFunc.attach(MM_DEV_AUDIO_HANDSFREE, gMmAudioStreamId);
    }

    if (OK == ret && gRtspAudioMediaStart < 0)
    {
        if (pthread_create(&read_thread, NULL, readAudioFromSocket, NULL) != 0)
        {
            return ;
        }
        pthread_setname_np(read_thread, "rtspAudioThread");
        pthread_detach(read_thread);
        gRtspAudioMediaStart = 1;
        logInfo(rtspServerLogTag, "%s Success . mmStreamId=%d", __FUNCTION__, gMmAudioStreamId);
    }
    
}
STATIC void rtspVideoMediaStart(rtspSessionInfo_t *sessionInfo)
{
    mmStreamParam_t param = {0};
    mmStreamId_t mmStreamId = 0;
    uint8_t chan = 0;
    int32_t width = 0, height = 0;
    char desStr[10];
    pthread_t read_thread;
    status_t ret = ERROR;
    
    if (!sessionInfo)
    {
        return;
    }
    
    chan = sessionInfo->videoStreamSeq-1;
    if (gMmVideoStreamId[chan] >= 0)
    {
        /* 第二路及以后客户端：共用 MMA 码流，须请求 IDR 并等首个 IDR */
        if (gRtspVideoCb.rtspVideoRequestKeyframeCb)
        {
            ret = gRtspVideoCb.rtspVideoRequestKeyframeCb(0, chan);
            if (OK == ret)
            {
                logDebug(rtspServerLogTag, "%s reuse stream chan %d request keyframe ok", __FUNCTION__, chan);
            }
            else
            {
                logWarn(rtspServerLogTag, "%s reuse stream chan %d request keyframe fail ret=%d", __FUNCTION__, chan, ret);
            }
        }
        if (sessionInfo->playVideo)
        {
            sessionInfo->videoWaitIdr = TRUE;
        }
        return;
    }

    memset(&param, 0, sizeof(mmStreamParam_t));

    param.type = MM_STREAM_VIDEO;
    param.codec = MM_CODEC_H264;
    param.codecInfo.codecNum = 1;
    param.codecInfo.codecParam[0].codec = MM_CODEC_H264;
    param.codecInfo.codecParam[0].ingressPt = 96;
    param.codecInfo.codecParam[0].egressPt = 96;
    param.rtp.ver = MM_IPV4;
    param.ingressPt = 96;
    param.rtp.remoteAddr.v4 = htonl((inet_addr("127.0.0.1")));
    if (sessionInfo->videoStreamSeq == 1)
    {
        param.rtp.localRtpPort = RTSP_MEDIA_DATA_VIDEO_LOCAL_RTP;
        param.rtp.localRtcpPort = RTSP_MEDIA_DATA_VIDEO_LOCAL_RTCP;
        param.rtp.remoteRtpPort = RTSP_MEDIA_DATA_VIDEO1_RTP;
        param.rtp.remoteRtcpPort = RTSP_MEDIA_DATA_VIDEO1_RTCP;
    }
    else
    {
        param.rtp.localRtpPort = RTSP_MEDIA_DATA_VIDEO1_LOCAL_RTP;
        param.rtp.localRtcpPort = RTSP_MEDIA_DATA_VIDEO1_LOCAL_RTCP;
        param.rtp.remoteRtpPort = RTSP_MEDIA_DATA_VIDEO2_RTP;
        param.rtp.remoteRtcpPort = RTSP_MEDIA_DATA_VIDEO2_RTCP;
    }

    param.egressPt = 96;
    param.direction = MM_DIR_SENDONLY;
    cameraResolutionValueGet(chan, &width, &height);
    param.media.video.encVsize.width = width;
    param.media.video.encVsize.height = height;
    if (gRtspVideoCb.rtspVideoStreamBitrateGetCb)
    {
        param.media.video.encTargetBitrate = gRtspVideoCb.rtspVideoStreamBitrateGetCb(chan);
    }
    if (gRtspVideoCb.rtspVideoStreamFrameRateGetCb)
    {
        param.media.video.encTargetFramerate = gRtspVideoCb.rtspVideoStreamFrameRateGetCb(chan);
    }
    
    if (gRtspVideoCb.rtspVideoStreamProfileGetCb)
    {
        param.media.video.codec.h264.profile = gRtspVideoCb.rtspVideoStreamProfileGetCb(chan);
    }
    
    if (gRtspVideoCb.rtspVideoStreamResolutionGetCb)
    {
        param.media.video.codec.h264.level = getH264LevelByVideoResolution(gRtspVideoCb.rtspVideoStreamResolutionGetCb(chan));
    }
    
    param.media.video.codec.h264.packetizationMode = MM_H264_PACK_MODE_SINGLE_NAL_UNIT;

#ifdef __IPC_SUPPORT__
    if (IPC_STATUS_CONNECT_SUCCESS == ipcStatusGet())
    {
        gMmVideoStreamId[chan] = mmStreamCreate(&param);
        ret = mmDeviceAttach(MM_DEV_VIDEO_IPCAMERA1, gMmVideoStreamId[chan]);
    }
#else
    memset(desStr, 0 ,sizeof(desStr));
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_PRODUCT_ID, desStr, sizeof(desStr));
    if (0 != strcmp(desStr, "3917"))/*pa2s*/
    {
        gMmVideoStreamId[chan] = mmStreamCreate(&param);
        ret = mmDeviceAttach(MM_DEV_VIDEO_FRONT_CAMERA, gMmVideoStreamId[chan]);
    }  
#endif
    if (OK == ret && gRtspVideoMediaStart[chan] < 0)
    {
        if (pthread_create(&read_thread, NULL, readVideoFromSocket, &sessionInfo->videoStreamSeq) != 0)
        {
            return ;
        }
        pthread_setname_np(read_thread, "rtspVideoThread");
        pthread_detach(read_thread);
        
        gRtspVideoMediaStart[chan] = 1;
        logInfo(rtspServerLogTag, "%s Success . mmStreamId=%d", __FUNCTION__, gMmVideoStreamId[chan]);
    }
    if (sessionInfo->playVideo)
    {
        sessionInfo->videoWaitIdr = TRUE;
    }

    return;
}

STATIC void rtspServerUnlock(SEM_ID sem)
{
    if (sem)
    {
        semGive(sem);
    }
}

STATIC void rtspServerLock(SEM_ID sem)
{
    if (sem)
    {
        semTake(sem, WAIT_FOREVER);
    }
}

bool_t rtspServerExistBySessionID(rtspSessionInfo_t *session)
{
    int32_t pos;

    if(!gRtspServerContext)
    {
        return FALSE;
    }

    ulist_t *sessionList = gRtspServerContext->sessionList;
    rtspSessionInfo_t *sessionInfo = NULL;
    
    if (!session)
    {
        return FALSE;
    }

    pos = 0;
    while (!uListEol(sessionList, pos))
    {
        sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
        if (sessionInfo && sessionInfo->sessionId==session->sessionId && sessionInfo->clientSocket != session->clientSocket)
        {
            memcpy(&session->rtpTransportInfo,  &sessionInfo->rtpTransportInfo, sizeof(rtpTransportInfo_t));
            return TRUE;
        }
        pos++;
    }
    return FALSE;
}
STATIC bool_t rtspServerSessionExistBySocket(ulist_t *sessionList, int32_t socket)
{
    int32_t pos;
    rtspSessionInfo_t *sessionInfo = NULL;
        
    pos = 0;
    while (!uListEol(sessionList, pos))
    {
        sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
        if (sessionInfo && sessionInfo->clientSocket==socket)
        {
            return TRUE;
        }
        pos++;
    }
    return FALSE;
}
/**
* @brief rtsp server会话状态更新
* @param rtsp会话信息
* @return 
*/
void rtspServerSessionStateUpdate(rtspSessionInfo_t *sessionInfo, rtspCode_e code)
{  
    if (code<=RTSP_ERROR || code>=RTSP_CODE_MAX || !gRtspServerContext)
    {
        return;
    }
    
    logDebug(rtspServerLogTag,"rtsp serrver last state :%d, curState:%d, code:%d\n", sessionInfo->lastState, sessionInfo->curState, code);
    
    sessionInfo->lastState = sessionInfo->curState;
    
    switch (sessionInfo->curState) 
    {
        case RTSP_STATE_INIT:
        {
            switch (code)
            {
                case RTSP_METHOD_SETUP:
                {
                    if (RtspSetup(sessionInfo) == RTSP_SERVER_NOERROR)
                    {
                        sessionInfo->curState = RTSP_STATE_READY;
                    }
                    break;
                }
                case RTSP_METHOD_OPTIONS:
                {
                    if (RtspOptions(sessionInfo) == RTSP_SERVER_NOERROR)
                    {
                        sessionInfo->curState = RTSP_STATE_INIT; 
                    }
                    break;
                }
                case RTSP_METHOD_DESCRIBE:
                {
                    if (RtspDescribe(sessionInfo) == RTSP_SERVER_NOERROR)
                    {
                        sessionInfo->curState = RTSP_STATE_INIT; 
                    }
                    break;
                }
                case RTSP_METHOD_TEARDOWN:
                {
                    if (RtspTeardown(sessionInfo) != RTSP_SERVER_NOERROR)
                    {
                        logInfo(rtspServerLogTag, "%s RtspTeardown error", __FUNCTION__);
                    }
                    rtspMediaStreamDestoryCheck(sessionInfo);
                    sessionInfo->playAudio = FALSE;
                    sessionInfo->playVideo = FALSE;
                    sessionInfo->curState = RTSP_STATE_TEARDOWN;
                    break;
                }
                case RTSP_METHOD_PLAY:
                {
                    if (RtspPlay(sessionInfo) == RTSP_SERVER_NOERROR)
                    {
                        sessionInfo->curState = RTSP_STATE_PLAYING;
                        if (sessionInfo->playAudio == TRUE)
                        {
                            rtspAudioMediaStart(sessionInfo);
                            gRtspServerContext->audioStreamNum++;
                        }
                        if (sessionInfo->playVideo == TRUE)
                        {
                            rtspVideoMediaStart(sessionInfo);
                            gRtspServerContext->videoStreamNum[sessionInfo->videoStreamSeq-1]++;
                        }
                        
                    }
                    break;                        
                }
                case RTSP_METHOD_GET_PARAMETERS:
                {
                    RtspGetParameter(sessionInfo);
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }                  
        case RTSP_STATE_READY:
        {
            switch (code) 
            {
                case RTSP_METHOD_PLAY:
                {
                    if (RtspPlay(sessionInfo) == RTSP_SERVER_NOERROR)
                    {
                        sessionInfo->curState = RTSP_STATE_PLAYING;
                        if (sessionInfo->playAudio == TRUE)
                        {
                            rtspAudioMediaStart(sessionInfo);
                            gRtspServerContext->audioStreamNum++;
                        }
                        if (sessionInfo->playVideo == TRUE)
                        {
                            rtspVideoMediaStart(sessionInfo);
                            gRtspServerContext->videoStreamNum[sessionInfo->videoStreamSeq-1]++;
                        }
                    }
                    break;                        
                }
                case RTSP_METHOD_SETUP:                                         
                {
                    if (RtspSetup(sessionInfo) == RTSP_SERVER_NOERROR)
                    {
                        sessionInfo->curState = RTSP_STATE_READY;
                    }
                    break;
                }
                case RTSP_METHOD_OPTIONS:
                {
                    if (RtspOptions(sessionInfo) == RTSP_SERVER_NOERROR)
                    {
                        //sessionInfo->curState = RTSP_STATE_INIT; 
                    }
                    break;
                }
                case RTSP_METHOD_TEARDOWN:
                {
                    if (RtspTeardown(sessionInfo) != RTSP_SERVER_NOERROR)
                    {
                        logInfo(rtspServerLogTag, "%s RtspTeardown error", __FUNCTION__);
                    }
                    rtspMediaStreamDestoryCheck(sessionInfo);
                    sessionInfo->playAudio = FALSE;
                    sessionInfo->playVideo = FALSE;
                    sessionInfo->curState = RTSP_STATE_INIT;
                    break;
                }
                case RTSP_METHOD_GET_PARAMETERS:
                {
                    RtspGetParameter(sessionInfo);
                    break;
                }
                default:
                    break;
            }
            break;
        }
        case RTSP_STATE_PLAYING:
        {
            switch (code)
            {
                case RTSP_METHOD_PAUSE:  
                {                 
                    sessionInfo->curState = RTSP_STATE_READY;
                    break;
                }
                case RTSP_METHOD_TEARDOWN:
                {
                    if (RtspTeardown(sessionInfo) != RTSP_SERVER_NOERROR)
                    {
                        logInfo(rtspServerLogTag, "%s RtspTeardown error", __FUNCTION__);
                    }
                    rtspMediaStreamDestoryCheck(sessionInfo);
                    sessionInfo->playAudio = FALSE;
                    sessionInfo->playVideo = FALSE;
                    sessionInfo->curState = RTSP_STATE_INIT;
                    break;
                }
                case RTSP_METHOD_OPTIONS:
                {
                    if (RtspOptions(sessionInfo) == RTSP_SERVER_NOERROR)
                    {
                        //sessionInfo->curState = RTSP_STATE_INIT; 
                    }
                    break;
                }
                case RTSP_METHOD_GET_PARAMETERS:
                {
                    RtspGetParameter(sessionInfo);
                    break;
                }
                default:
                    break;
            }
            
            break;
        }
        default:
        {        
           break;
        }
    }
    
}
void freeRtpSessionList(rtpInfo_t *rtpSession)
{
    rtpInfo_t *current = rtpSession;
    rtpInfo_t *temp = NULL;

    while (current != NULL)
    {
        temp = current;
        current = current->next;
        uFree(temp);
    }
}

STATIC void rtpSessionDestroy(rtspSessionInfo_t *sessionInfo)
{
    rtspSession_t *sessionList = NULL;

    if (!sessionInfo)
    {
        return ;
    }
    sessionList = sessionInfo->sessionList;
    if (sessionList)
    {
        freeRtpSessionList(sessionList->rtpSession);
        uFree(sessionList); // 释放 sessionList 本身
    }

    return ;
}

STATIC void rtspServerSessionDestroy(rtspServerContext_t *serverContext, int32_t sessionId)
{
    int32_t pos;
    rtspSessionInfo_t *sessionInfo = NULL;

    pos = 0;
    rtspSessionListLock();
    while (!uListEol(serverContext->sessionList, pos))
    {
        sessionInfo = (rtspSessionInfo_t *)uListGet(serverContext->sessionList, pos);
        if (sessionInfo && sessionInfo->sessionId==sessionId)
        {
            uListRemove(serverContext->sessionList, pos);
            uIdReleaseModuleUniqueId(serverContext->name, sessionId);
            close(sessionInfo->clientSocket);

            if (sessionInfo->rtpTransportInfo.audioUdpInfo.rtpFd > 0)
            {
                close(sessionInfo->rtpTransportInfo.audioUdpInfo.rtpFd);
                sessionInfo->rtpTransportInfo.audioUdpInfo.rtpFd = -1;
                mmRtpPortFree(sessionInfo->rtpTransportInfo.audioUdpInfo.ser_ports.rtpPort);
            }
            
            if (sessionInfo->rtpTransportInfo.audioUdpInfo.rtcpFd > 0)
            {
                close(sessionInfo->rtpTransportInfo.audioUdpInfo.rtcpFd);
                sessionInfo->rtpTransportInfo.audioUdpInfo.rtcpFd  = -1;
            }
            
            
            if (sessionInfo->rtpTransportInfo.videoUdpInfo.rtpFd > 0)
            {
                close(sessionInfo->rtpTransportInfo.videoUdpInfo.rtpFd);
                sessionInfo->rtpTransportInfo.videoUdpInfo.rtpFd = -1;
                mmRtpPortFree(sessionInfo->rtpTransportInfo.videoUdpInfo.ser_ports.rtpPort);
            }
            
            if (sessionInfo->rtpTransportInfo.videoUdpInfo.rtcpFd > 0)
            {
                close(sessionInfo->rtpTransportInfo.videoUdpInfo.rtcpFd);
                sessionInfo->rtpTransportInfo.videoUdpInfo.rtcpFd = -1;
            }
#ifdef RTSP_AUDIO_BACKCHANNEL_USE_PA
            if (TRUE == sessionInfo->recvAudio && 0 < rtspAudioBackCallIdGet())
            {
                rtspAudioBackCloseCall();
            }
#endif
            rtpSessionDestroy(sessionInfo);
            uFree(sessionInfo);
            sessionInfo = NULL;
            rtspSessionListUnlock();
            logInfo(rtspServerLogTag, "%s Success . sessionId=%d", __FUNCTION__, sessionId);
            return;
        }
        else
        {
            pos++;
        }
    }
    
    rtspSessionListUnlock();

    logInfo(rtspServerLogTag, "%s Fail . sessionId=%d not exist", __FUNCTION__, sessionId);
    
    return;
}

STATIC void rtspServerSessionDestroyBySocket(rtspServerContext_t *serverContext, uint16_t socket)
{
    int32_t pos;
    rtspSessionInfo_t *sessionInfo = NULL;

    pos = 0;
    rtspSessionListLock();
    while (!uListEol(serverContext->sessionList, pos))
    {   
        sessionInfo = (rtspSessionInfo_t *)uListGet(serverContext->sessionList, pos);
        if (sessionInfo && sessionInfo->clientSocket==socket)
        {
            uListRemove(serverContext->sessionList, pos);
            uIdReleaseModuleUniqueId(serverContext->name, sessionInfo->sessionId);
            close(sessionInfo->clientSocket);
            if (sessionInfo->playAudio == TRUE)
            {
                if (sessionInfo->rtpTransportInfo.audioUdpInfo.rtpFd > 0)
                {
                    close(sessionInfo->rtpTransportInfo.audioUdpInfo.rtpFd);
                    sessionInfo->rtpTransportInfo.audioUdpInfo.rtpFd = -1;
                    mmRtpPortFree(sessionInfo->rtpTransportInfo.audioUdpInfo.ser_ports.rtpPort);
                }
                
                if (sessionInfo->rtpTransportInfo.audioUdpInfo.rtcpFd > 0)
                {
                    close(sessionInfo->rtpTransportInfo.audioUdpInfo.rtcpFd);
                    sessionInfo->rtpTransportInfo.audioUdpInfo.rtcpFd  = -1;
                }
            }
            if (sessionInfo->playVideo == TRUE)
            {
                if (sessionInfo->rtpTransportInfo.videoUdpInfo.rtpFd > 0)
                {
                    close(sessionInfo->rtpTransportInfo.videoUdpInfo.rtpFd);
                    sessionInfo->rtpTransportInfo.videoUdpInfo.rtpFd = -1;
                    mmRtpPortFree(sessionInfo->rtpTransportInfo.videoUdpInfo.ser_ports.rtpPort);
                }
                
                if (sessionInfo->rtpTransportInfo.videoUdpInfo.rtcpFd > 0)
                {
                    close(sessionInfo->rtpTransportInfo.videoUdpInfo.rtcpFd);
                    sessionInfo->rtpTransportInfo.videoUdpInfo.rtcpFd = -1;
                }
            }
            logInfo(rtspServerLogTag, "%s remove sessionId=%d success", __FUNCTION__, sessionInfo->sessionId);
            rtpSessionDestroy(sessionInfo);
            uFree(sessionInfo);
            sessionInfo = NULL;
            rtspSessionListUnlock();
            return;
        }
        else
        {
            pos++;
        }
    }
    rtspSessionListUnlock();
    logInfo(rtspServerLogTag, "%s Fail . sessionId=%d not exist", __FUNCTION__, sessionInfo->sessionId);
    
    return;
}

STATIC rtspSessionInfo_t *rtspServerSessionCreate(rtspServerContext_t *serverContext, int32_t clientSocket, char *clientIp)
{
    rtspSessionInfo_t *sessionInfo = NULL;

    sessionInfo = uMalloc(sizeof(rtspSessionInfo_t));
    if (NULL == sessionInfo)
    {
        logError(rtspServerLogTag, "%s malloc fail .", __FUNCTION__);
        return NULL;
    }
    memset(sessionInfo, 0, sizeof(rtspSessionInfo_t));
    //sessionInfo->sessionId = uIdGetModuleAvailableUniqueId(serverContext->name);
    sessionInfo->clientSocket = clientSocket;
    uStrSafeCopy(sessionInfo->clientIp, SERVER_IP_LEN, clientIp);
    uStrSafeCopy(sessionInfo->serverUser, USERNAME_LEN_MAX, serverContext->serverUser);
    uStrSafeCopy(sessionInfo->serverPwd, PASSWORD_LEN_MAX, serverContext->serverPwd);

    /* 新增：初始化保活计时基准 */
    sessionInfo->lastActiveTime = time(NULL);

    logDebug(rtspServerLogTag, "%s Success ", __FUNCTION__);
    
    return sessionInfo;
}
/**
* @brief rtsp server 事件循环
* @param 
* @return 
*/
STATIC void rtspServerScheduling(rtspServerContext_t *serverContext)
{
    ulist_t *sessionList = NULL;
    int32_t pos, i = 0;
    rtspSessionInfo_t *sessionInfo = NULL;
    int32_t ret;
    rtspServerUpdateType_e type = RTSP_UPDATE_NONE;

    sessionList = serverContext->sessionList;
    pos = 0;
    while(!uListEol(sessionList, pos) && serverContext->valid)
    {
        
        sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
        if (sessionInfo)
        {
            /* 新增：RTSP会话保活超时检测(timeout=0时禁用) */
            int32_t timeout = rtspServerGetSessionTimeout();
            if (timeout > 0 && (time(NULL) - sessionInfo->lastActiveTime) > timeout)
            {
                logInfo(rtspServerLogTag,
                    "%s session=%d keepalive timeout(%lds > %ds), teardown.",
                    __FUNCTION__, sessionInfo->sessionId,
                    (long)(time(NULL) - sessionInfo->lastActiveTime), timeout);
                goto DISCONNECT;
            }

            type = RTSP_UPDATE_NONE;
            if (sessionInfo->offset < RTSP_BUFFERSIZE)
            {
                memset(sessionInfo->recvBuffer+sessionInfo->offset, 0, RTSP_BUFFERSIZE-sessionInfo->offset);
            }
            else
            {
                memset(sessionInfo->recvBuffer, 0, RTSP_BUFFERSIZE);
                sessionInfo->offset = 0;
            }
            /*read client*/
            ret = tcpRead(sessionInfo->clientSocket, sessionInfo->recvBuffer+sessionInfo->offset, RTSP_BUFFERSIZE-sessionInfo->offset, &sessionInfo->recvSize);
            if (ret == OK)
            {   
                if (sessionInfo->recvSize > 0)
                {
                    logDebug(rtspServerLogTag, "%s session=%lu client read new msg. size=%d.", __FUNCTION__, sessionInfo->sessionId, sessionInfo->recvSize);
                    rtspSessionListLock();
                    rtspServerMsgParse(sessionInfo);
                    rtspSessionListUnlock();
                }
            }
            else
            {
                logInfo(rtspServerLogTag, "%s session=%d client read error.", __FUNCTION__, sessionInfo->sessionId);
                goto DISCONNECT;
            }
            /*write client*/
            if (sessionInfo->outSize > 0)
            {
                ret = tcpWrite(sessionInfo->clientSocket, sessionInfo->outBuffer, sessionInfo->outSize);
                if (ret == OK)
                {
                    logDebug(rtspServerLogTag, "%s session %d client write Ok.", 
                        __FUNCTION__, sessionInfo->sessionId);
                    sessionInfo->outSize = 0;
                }
                else
                {
                    logDebug(rtspServerLogTag, "%s session %d client write error.", 
                        __FUNCTION__, sessionInfo->sessionId);
                    goto DISCONNECT;
                }
            }

            if (RTSP_STATE_INIT == sessionInfo->curState && sessionInfo->lastState != sessionInfo->curState)
            {
                logInfo(rtspServerLogTag, "%s session %d teardown.", 
                    __FUNCTION__, sessionInfo->sessionId);
                goto DISCONNECT;
            }

            if (RTSP_STATE_TEARDOWN == sessionInfo->curState)
            {
                pos++;
                rtspServerSessionDestroyBySocket(serverContext, sessionInfo->clientSocket);
                continue;
            }
        }

        pos++;
        continue;

        DISCONNECT:
        rtspServerSessionDestroy(serverContext, sessionInfo->sessionId);
    }

}

int32_t rtspServerGetSessionSize()
{
    int number = 0;

    if (!gRtspServerContext)
    {
        return 0;
    }
    rtspSessionListLock();
    number = uListSize(gRtspServerContext->sessionList);
    rtspSessionListUnlock();

    return number;
}

/**
* @brief rtsp server总处理函数
* @param rtsp server信息
* @return 
*/
STATIC void rtspServerTask(rtspServerContext_t *serverContext)
{
    int32_t acceptSocket;
    char *clientIp;
    rtspSessionInfo_t *sessionInfo = NULL;
    int i = 0;
    
    if (NULL == serverContext || NULL == gRtspServerContext)
    {
        logError(rtspServerLogTag, "%s serverContext is NULL !", __FUNCTION__);
        return ;
    }
    
    logInfo(rtspServerLogTag, "%s server name %s.", __FUNCTION__, serverContext->name);
    
    serverContext->state = RTSP_SERVER_STATE_RUNNING;
    while (serverContext->valid)
    {               
        clientIp = NULL;
        
        acceptSocket = tcpAccept(serverContext->listenSocket, &clientIp);
        if (acceptSocket > 0)
        {        
            logDebug(rtspServerLogTag, "%s have new client connection %d .current size %d", __FUNCTION__, acceptSocket, uListSize(serverContext->sessionList));
            if (rtspServerSessionExistBySocket(serverContext->sessionList, acceptSocket))
            {
                logInfo(rtspServerLogTag, "%s socket %d existing.", __FUNCTION__, acceptSocket);
            }
            else if (uListSize(serverContext->sessionList) >= serverContext->maxSessionNum)
            {
                close(acceptSocket);
                logInfo(rtspServerLogTag, "%s session full.", __FUNCTION__);
            }
            else
            {   
                sessionInfo = rtspServerSessionCreate(serverContext, acceptSocket, clientIp);
                if (NULL == sessionInfo)
                {
                    close(acceptSocket);
                    logInfo(rtspServerLogTag, "%s session create fail.", __FUNCTION__);
                }
                else
                {
                    logInfo(rtspServerLogTag, "%s session create Success.", __FUNCTION__);
                    rtspSessionListLock();
                    uListAppend(serverContext->sessionList, (addr_t)sessionInfo);
                    rtspSessionListUnlock();
                    setTcpSocketKeepaliveoptions(acceptSocket);
                }
            }
        }

        if (clientIp)
        {
            uFree(clientIp);
            clientIp = NULL;
        }

        if (uListSize(serverContext->sessionList) > 0)
        {
            rtspServerScheduling(serverContext);
        }
        else
        {
            if (gMmAudioStreamId >= 0)
            {
                if (gMmaDeviceOpsFunc.detach)
                {
                    gMmaDeviceOpsFunc.detach(MM_DEV_AUDIO_HANDSFREE, gMmAudioStreamId);
                }
                if (gMmaStreamOpsFunc.destroy)
                {
                    gMmaStreamOpsFunc.destroy(gMmAudioStreamId);
                }
                
                gMmAudioStreamId = -1;
                gRtspServerContext->audioStreamNum = 0;
            }

            for (i = 0; i < VIDEO_STREAM_NUM_MAX; i++)
            {
                if (gMmVideoStreamId[i] >= 0)
                {
                    mmDeviceDetach(gMmVideoStreamId[i]);
                    mmStreamDestroy(gMmVideoStreamId[i]);
                    gMmVideoStreamId[i] = -1;
                    gRtspServerContext->videoStreamNum[i] = 0;
                }
            }

            taskDelay(5);
        }
    } 

    while(!uListEol(serverContext->sessionList, 0))
    {
        sessionInfo = (rtspSessionInfo_t *)uListGet(serverContext->sessionList, 0);
        if (sessionInfo)
        {
            if (sessionInfo->valid == 0)
            {
                rtspServerSessionDestroy(serverContext, sessionInfo->sessionId);
            }
        }
        else
        {
            uListRemove(serverContext->sessionList, 0);
        }
    }
    
    logInfo(rtspServerLogTag, "%s Stop .", __FUNCTION__);
    serverContext->state = RTSP_SERVER_STATE_IDLE;
}

rtspServerContext_t *rtspServerContextNew(char *name, char *serverIp, uint32_t serverPort, char *user, char *password)
{
    rtspServerContext_t *serverContext = NULL;
    int i = 0;

    if ((NULL == name) ||(strlen(name) <= 0))
    {
        logError(rtspServerLogTag, "%s name is NULL.", __FUNCTION__);
        return NULL;
    }

    serverContext = (rtspServerContext_t *)uMalloc(sizeof(rtspServerContext_t));
    if (NULL == serverContext)
    {
        logError(rtspServerLogTag, "%s context malloc failed !", __FUNCTION__);
        return NULL;
    }

    serverContext->valid = 1;
    serverContext->state = RTSP_SERVER_STATE_IDLE;
    serverContext->synSem = semBCreate(SEM_Q_FIFO, SEM_FULL);
    uStrSafeCopy(serverContext->name, SERVER_NAME_LEN, name);
    serverContext->maxSessionNum = 10;
    uStrSafeCopy(serverContext->serverIp, SERVER_IP_LEN, serverIp);
    serverContext->serverPort = serverPort;
    uStrSafeCopy(serverContext->serverUser, USERNAME_LEN_MAX, user);
    uStrSafeCopy(serverContext->serverPwd, PASSWORD_LEN_MAX, password);
    serverContext->sessionList = uListInit(FALSE);
    uIdRegisterUniqueIdModule(name, 0, serverContext->maxSessionNum+1);
    serverContext->audioStreamNum = 0;
    for (i = 0; i < VIDEO_STREAM_NUM_MAX; i++)
    {
       serverContext->videoStreamNum[i] = 0;
    }
    logInfo(rtspServerLogTag, "%s Success ! name=%s. ", __FUNCTION__, name);
    return serverContext;
}

status_t rtspServerExecute(rtspServerContext_t *serverContext)
{
    int32_t socket;
    char taskName[512];

    if (NULL == serverContext)
    {
        logError(rtspServerLogTag, "%s serverContext is NULL !", __FUNCTION__);
        return ERROR;
    }

    logDebug(rtspServerLogTag, "%s Start ! name=%s", __FUNCTION__, serverContext->name);

    rtspServerLock(serverContext->synSem);

    if (serverContext->valid==0 || RTSP_SERVER_STATE_IDLE!=serverContext->state)
    {
        logInfo(rtspServerLogTag, "%s rtsp server already running !", __FUNCTION__);
        rtspServerUnlock(serverContext->synSem);
        return OK;
    }

    socket = tcpListen(serverContext->serverPort);
    if (socket < 0)
    {
        logError(rtspServerLogTag, "%s tcpListen fail !", __FUNCTION__);
        rtspServerUnlock(serverContext->synSem);
        return ERROR;
    }
    serverContext->listenSocket = socket;

    memset(taskName, 0, sizeof(taskName));
    sprintf(taskName, "T_%s", serverContext->name);
    taskSpawn(taskName, 210, 0, 16*1024, (FUNCPTR)rtspServerTask, (int)serverContext,1,2,3,4,5,6,7,8,9);

    rtspServerUnlock(serverContext->synSem);

    logInfo(rtspServerLogTag, "%s Success ! name=%s", __FUNCTION__, serverContext->name);
    return OK;
}

status_t rtspServerDestroy(rtspServerContext_t *serverContext)
{
    int32_t pos;
    rtspSessionInfo_t *sessionInfo = NULL;
    
    if (NULL == serverContext)
    {
        logError(rtspServerLogTag, "%s serverContext is NULL !", __FUNCTION__);
        return ERROR;
    }

    logInfo(rtspServerLogTag, "%s Start ! name=%s", __FUNCTION__, serverContext->name);
    
    rtspServerLock(serverContext->synSem);

    serverContext->valid = 0;
    while(serverContext->state != RTSP_SERVER_STATE_IDLE)
    {
        taskDelay(5);
    }

    uListUninit(serverContext->sessionList);
    
    uIdUnregisterUniqueIdModule(serverContext->name);

    semDelete(serverContext->synSem);

    close(serverContext->listenSocket);

    uFree(serverContext);
    serverContext = NULL;

    logInfo(rtspServerLogTag, "%s Success !", __FUNCTION__);
    return OK;

}

status_t rtspServerUpdateUerAndPasswd(char *user, char *password)
{
    if (NULL == user || NULL == password || NULL == gRtspServerContext)
    {
        logError(rtspServerLogTag, "%s user or password is NULL !", __FUNCTION__);
        return ERROR;
    }

    logDebug(rtspServerLogTag, "%s newUser=%s, newPassword=%s", __FUNCTION__, user, password);

    if (0 != strcmp(user, gRtspServerContext->serverUser))
    {
        uStrSafeCopy(gRtspServerContext->serverUser, USERNAME_LEN_MAX, user);
    }

    if (0 != strcmp(password, gRtspServerContext->serverPwd))
    {
        uStrSafeCopy(gRtspServerContext->serverPwd, PASSWORD_LEN_MAX, password);
    }
    
    return OK;
}


static void rtspServerStart()
{
    struct in_addr addr;
    char  wanIp[20];
    char username[64];
    char password[64];
    int32_t accountNum = 0;
    int32_t i = 1;
    int32_t level = 0;

    if (gRtspServerContext)
    {
        rtspServerDestroy(gRtspServerContext);
        gRtspServerContext = NULL;
    }
        
    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = nmGetActiveNonVirtualIp(NULL);
    inet_ntoa_b(addr, wanIp);

    uStrSafeCopy(username, sizeof(username), rtspServerGetUser());
    uStrSafeCopy(password, sizeof(password), rtspServerGetPasswd());
    
    gRtspServerContext = rtspServerContextNew("rtspServer", wanIp, 554, username, password);
    rtspServerExecute(gRtspServerContext);

    
}

status_t rtspServerUrlGet(char *url, int32_t size, int32_t index)
{
    struct in_addr addr;
    char strIp[64];
    char itemName[60];
    char pwd[60];
    char usr[60];

    if (NULL == url)
    {
        return ERROR;
    }

    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = nmGetActiveNonVirtualIp(NULL);
    inet_ntoa_b(addr, strIp);
    
    if (1==rtspServerEnableRtspAuth())
    {
        // uStrSafeCopy(usr,sizeof(usr), rtspServerGetUser());
        // uStrSafeCopy(pwd,sizeof(pwd), rtspServerGetPasswd());

        if (1 == index || 2 == index)
        {
            /*rtsp://usr:pwd@172.16.10.104/h264/stream.live1*/
            snprintf(url, size, "rtsp://%s:554/h264/stream.live%d", strIp, index-1);

        }
        else if (3 == index || 4 == index)
        {
            snprintf(url, size, "rtsp://%s:554/h265/stream.live%d", strIp, index-3);
        }
        else
        {
            snprintf(url, size, "rtsp://%s:554/stream.live%d", strIp, index-1);
        }
    }
    else
    {
        if (1 == rtspServerGetCameraType(0))
        {
            /*rtsp://172.16.10.104/user=admin&password=tlJwpbo6&channel=1&stream=1.sdp?real_stream*/
            snprintf(url, size, "rtsp://%s:554/user=admin&password=tlJwpbo6&channel=1&stream=%d.sdp?real_stream", strIp, index-1);
        }
        else
        {
            if (1 == index || 2 == index)
            {
                /*rtsp://172.16.10.104/stream.live1*/
                snprintf(url, size, "rtsp://%s:554/h264/stream.live%d", strIp, index-1);

            }
            else if (3 == index || 4 == index)
            {
                snprintf(url, size, "rtsp://%s:554/h265/stream.live%d", strIp, index-3);
            }
            else
            {
                /*rtsp://172.16.10.104/stream.live1*/
                snprintf(url, size, "rtsp://%s:554/stream.live%d", strIp, index-1);
            }
                
        }
    }
    
    return OK;
}

/**
 * @brief rtsp server模块初始化处理
 * @param void
 * @return OK/ERROR
 */
status_t rtspServerModuleInit()
{
    pthread_mutex_init(&gRtspSessionListmutex, NULL);
    rtspServerStart();
    rtspAudioBackModuleInit();
    uEventCare(RTSP_LOCAL_RTP_INFO_INFORM, rtspStartAudioBackRtpThread, NULL);
    logInfo(rtspServerLogTag, "%s: init finished!\n", __FUNCTION__);
    
    return OK;
    
}
