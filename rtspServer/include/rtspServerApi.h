/**
 * @file rtspServerApi.h
 * @brief rtsp Server提供给外界的接口以及结构定义
 * @author ying.chen 2016-11-12
 */

#ifndef _RTSP_SERVER_API_H_
#define _RTSP_SERVER_API_H_

#include "coreBaseTypes.h"
#include "osaSem.h"
#include "ulist.h"
#include "mmRtpRelay.h"
#include "rtspServerTcp.h"
#ifdef __cplusplus
extern "C" {
#endif

#define SERVER_NAME_LEN 64
#define SERVER_IP_LEN   16
#define SERVER_NONCE_LEN 32
#define RTSP_BUFFERSIZE 4096
#define RTSP_PORT_DEFAULT 554
#define VIDEO_STREAM_NUM_MAX          2
#define SERVER_USER_MAX_NUM 20
#define SERVER_PASSWD_MAX_NUM 20
/**
 * @brief session状态
 */
typedef enum 
{
    RTSP_STATE_INIT,
    RTSP_STATE_READY,
    RTSP_STATE_PLAYING,
    RTSP_STATE_TEARDOWN,
}rtspSessionState_e;

typedef enum 
{
    RTSP_SDP_FORMAT=0,
}rtspDesFormat_e;

/**
 * @brief rtsp 会话更新类型
 */
typedef enum 
{
    RTSP_UPDATE_NONE,
    RTSP_UPDATE_SESSION_NEW,
    RTSP_UPDATE_SESSION_STATE_UPDATE,
    RTSP_UPDATE_SESSION_STREAM_CHECK,
    RTSP_UPDATE_SESSION_DESTROY,
}rtspServerUpdateType_e;

#define RTSP_VER "RTSP/1.0"

#define RTSP_EL "\r\n"
#define RTSP_RTP_AVP "RTP/AVP"

#define RTSP_H264_URL_FORMAT "h264/stream.live"
#define RTSP_REALM_DEFAULT "Camera Steaming Media"
#define RTSP_H264_VIDEO1_STREAM "h264/stream.live0"
#define RTSP_H264_VIDEO2_STREAM "h264/stream.live1"

#define HDR_CONTENTLENGTH "Content-Length"
#define HDR_ACCEPT "Accept"
#define HDR_ALLOW "Allow"
#define HDR_BLOCKSIZE "Blocksize"
#define HDR_CONTENTTYPE "Content-Type"
#define HDR_DATE "Date"
#define HDR_REQUIRE "Require"
#define HDR_TRANSPORTREQUIRE "Transport-Require"
#define HDR_SEQUENCENO "SequenceNo"
#define HDR_CSEQ "CSeq"
#define HDR_STREAM "Stream"
#define HDR_SESSION "Session"
#define HDR_TRANSPORT "Transport"
#define HDR_RANGE "Range"	
#define HDR_USER_AGENT "User-Agent"
#define HDR_AUTH "Authorization"
#define HDR_REPONSE "response"


#define RTSP_METHOD_STR_DESCRIBE "DESCRIBE"
#define RTSP_METHOD_STR_ANNOUNCE "ANNOUNCE"
#define RTSP_METHOD_STR_GET_PARAMETERS "GET_PARAMETER"
#define RTSP_METHOD_STR_OPTIONS "OPTIONS"
#define RTSP_METHOD_STR_PAUSE "PAUSE"
#define RTSP_METHOD_STR_PLAY "PLAY"
#define RTSP_METHOD_STR_RECORD "RECORD"
#define RTSP_METHOD_STR_REDIRECT "REDIRECT"
#define RTSP_METHOD_STR_SETUP "SETUP"
#define RTSP_METHOD_STR_SET_PARAMETER "SET_PARAMETER"
#define RTSP_METHOD_STR_TEARDOWN "TEARDOWN"

#define RTSP_REPLY_STR_200 "200"

/**
 * @brief rtsp客户端调用的方法
 */
typedef enum 
{
    RTSP_ERROR,
    RTSP_METHOD_DESCRIBE,
    RTSP_METHOD_ANNOUNCE,
    RTSP_METHOD_GET_PARAMETERS,
    RTSP_METHOD_OPTIONS,
    RTSP_METHOD_PAUSE,
    
    RTSP_METHOD_PLAY,
    RTSP_METHOD_RECORD,
    RTSP_METHOD_REDIRECT,
    RTSP_METHOD_SETUP,
    RTSP_METHOD_SET_PARAMETER,
    
    RTSP_METHOD_TEARDOWN,
    RTSP_REPLY_200,
    /*
    后续可以扩展
    */
    RTSP_REPLY_OTHER,
    RTCP_OR_RTP_PACKET,

    RTSP_CODE_MAX,
}rtspCode_e;

/**
 * @brief rtsp服务器状态
 */
typedef enum 
{
    RTSP_SERVER_STATE_IDLE,
    RTSP_SERVER_STATE_RUNNING,
}rtspServerState_e;

/**
 * @brief rtsp服务器状态
 */
typedef enum 
{
    RTSP_SERVER_NOERROR,
    RTSP_SERVER_INTERNAL_ERROR,
    RTSP_SERVER_AUTH_ERROR,
    RTSP_SERVER_REQUEST_ERROR,
    RTSP_SERVER_NOFIND_ERROR,
    RTSP_SERVER_DIABLE_ERROR,
    RTSP_SERVER_MEDIA_NOT_SUPPORT,
    RTSP_SERVER_NOT_ACCEPTABLE,
    RTSP_SERVER_BAD_REQUEST,
    RTSP_SERVER_NOT_ENABLE,
    RTSP_SERVER_REQUIRE_INVALIDE,
}rtspServerError_e;
/**
 * @brief 传输方式
 */
typedef enum{
    RTP_NO_TRANSPORT_TYPE=0,
    RTP_AVP_TYPE,
    RTP_AVP_TCP_TYPE
}rtpType_e;

/**
 * @brief RTSP require标签类型
 */
typedef enum{
    RTSP_NO_REQUIRE=0,
    RTSP_REQUIRE_ONVIF_AUDIO_BACKCHANNEL,
    RTSP_REQUIRE_INVALIDE,
}rtspRequireType_e;
/**
 * @brief 一个rtsp server相关参数描述
 */
typedef struct
{
    int32_t valid;              /**< @brief 服务器标记是否可用*/
    char name[SERVER_NAME_LEN]; /**< @brief 用于标识该服务器的名称，不能为空 */
    rtspServerState_e state;    /**< @brief 服务器状态*/
    SEM_ID synSem;              /**< @brief 服务器操作锁*/    
    int32_t maxSessionNum;      /**< @brief 能同时支持的会话数量，不能为0 */  
    char serverIp[SERVER_IP_LEN];       /**< @brief 服务器 ip地址 点分格式*/
    uint16_t serverPort;                /**< @brief 服务器端口 */      
    char serverUser[USERNAME_LEN_MAX];  /**< @brief 服务器 用户名*/
    char serverPwd[PASSWORD_LEN_MAX];   /**< @brief 服务器 密码*/
    int32_t listenSocket;               /**< @brief 监听套接字 */
    int16_t audioStreamNum;
    int16_t videoStreamNum[VIDEO_STREAM_NUM_MAX];

    ulist_t *sessionList;               /**< @brief 接受的所有会话列表*/
}rtspServerContext_t;
/**
 * @brief RTSP会话相关信息
 */
typedef struct 
{
    char nonce[SERVER_NONCE_LEN];       /**< @brief 进行摘要认证时，需要的nonce*/
    char realm[SERVER_NAME_LEN];       /**< @brief 进行摘要认证时，需要的realm*/
    char method[SERVER_IP_LEN];

}rtspInfo_t;

/**
 * @brief RTP相关信息
 */
typedef struct
{
    uint16_t startSeq;                  /**< @brief RTP 包起始序号*/
    uint32_t startRtpTime;              /**< @brief RTP 包起始时间戳*/
    uint32_t ssrc;                      /**< @brief ssrc*/
    char url[255];                      /**< @brief url*/
    struct rtpInfo_t *next;             /**< @brief RTP 链表*/
}rtpInfo_t;

/**
 * @brief RTSP会话链表
 */
typedef struct
{
    int curState;
    int sessionId;
    rtpInfo_t *rtpSession;
    struct rtspSession_t *next;
}rtspSession_t;

/**
 * @brief 流媒体端口
 */
typedef struct
{
    uint16_t rtpPort;
    uint16_t rtcpPort;
}portPair_t;

/**
 * @brief
 */
typedef struct
{
    struct sockaddr_in rtpOutPeer;
    struct sockaddr_in rtcpOutPeer;
    int16_t rtpFd;
    int16_t rtcpFd;
    portPair_t cli_ports;
    portPair_t ser_ports;
}udpInfo_t;

/**
 * @brief 传输会话的详细参数
 */
typedef struct
{
    rtpType_e type;
    bool_t is_multicast;
    struct sockaddr_in rtpSerPeer;
    struct sockaddr_in rtcpSerPeer;
    udpInfo_t audioUdpInfo;
    udpInfo_t videoUdpInfo;
    portPair_t interleaved;
}rtpTransportInfo_t;

/**
 * @brief
 */
typedef struct
{
    rtpType_e type;
    int32_t timeout;
    time_t rtpRecvTimestamp;
}rtspMcastInfo_t;
/**
 * @brief 一个rtsp server创建的会话参数定义
 */
typedef struct
{
    int32_t valid;
    uint32_t sessionId;                  /**< @brief 会话标记*/
    rtspSessionState_e curState;        /**< @brief 当前状态*/
    rtspSessionState_e lastState;       /**< @brief 上次状态*/
    char uri[URL_LEN_MAX];              /**< @brief uri*/
    int32_t clientSocket;               /**< @brief 客户端的连接套接字*/
    char clientIp[SERVER_IP_LEN];       /**< @brief 客户端ip 点分格式*/
    rtpTransportInfo_t rtpTransportInfo;
    char serverUser[USERNAME_LEN_MAX];  /**< @brief 服务器 用户名*/
    char serverPwd[PASSWORD_LEN_MAX];   /**< @brief 服务器 密码*/  
    char recvBuffer[RTSP_BUFFERSIZE+1];    /** 收到的客户端的数据*/ 
    int32_t recvSize;                      /** 收到的客户端的数据大小*/
    int32_t offset;                      /**< @brief 收到的客户端的数据偏移量*/
    char outBuffer[RTSP_BUFFERSIZE+1];    /**< @brief 发给客户端的数据*/
    int32_t outSize;                    /**< @brief 发给客户端的数据大小*/
    rtspInfo_t rtspInfo;
    uint32_t rtspCseq;                  /**< @brief 序列号*/
    uint8_t videoStreamSeq;             /*主码流、子码流*/
    bool_t playVideo;
    bool_t videoWaitIdr;               /**< @PLAY 后丢弃视频 RTP，直到发出首个 IDR 起始包 */
    bool_t playAudio;
    bool_t recvAudio;
    uint16_t audioCseq;
    uint16_t videoCseq;
    uint32_t audioLastRtpTimeStamp;
    uint32_t videoLastRtpTimeStamp;
    uint32_t audioRtpTimeStamp;
    uint32_t videoRtpTimeStamp;
    uint32_t audioSSRC;
    uint32_t videoSSRC;
    rtspSession_t *sessionList;
    rtspRequireType_e rtspRequireType;
    rtspMcastInfo_t rtspMcastInfo;
    time_t lastActiveTime;    /* 新增：最近一次收到客户端RTSP消息的时间戳 */
}rtspSessionInfo_t;

/**
* @brief 创建一个rtsp server
* @param name 服务器名，不能为空
* @param serverIP 服务器ip地址 点分格式
* @param serverPort 服务器端口
* @param user 服务器的用户名 用于认证
* @param password 服务器的密码 用于认证
* @return  rtsp server指针 or NULL
*/
rtspServerContext_t *rtspServerContextNew(char *name, char *serverIp, uint32_t serverPort, char *user, char *password);

/**
* @brief 开始执行一个rtsp server
* @param serverContext 服务器索引
* @return  OK or ERROR
*/
status_t rtspServerExecute(rtspServerContext_t *serverContext);

/**
* @brief 销毁一个rtsp server
* @param serverContext 服务器索引
* @return  OK or ERROR
*/
status_t rtspServerDestroy(rtspServerContext_t *serverContext);

void rtspServerSessionStateUpdate(rtspSessionInfo_t *sessionInfo, rtspCode_e code);

/*
****************************************************************
*OPTIONS方法的处理
****************************************************************
*/
int RtspOptions(rtspSessionInfo_t *sessionInfo);
/*
****************************************************************
*处理DESCRIBE方法
****************************************************************
*/
int RtspDescribe(rtspSessionInfo_t *sessionInfo);
/*
****************************************************************
*处理SETUP方法
****************************************************************
*/
int RtspSetup(rtspSessionInfo_t *sessionInfo);
/*
 ****************************************************************
 *RTSP PLAY请求处理
 ****************************************************************
*/
int RtspPlay(rtspSessionInfo_t *sessionInfo);

/**************************************************************************************************
**
***RTSP Teardown请求处理
**
**************************************************************************************************/
int RtspTeardown(rtspSessionInfo_t *sessionInfo);

int RtspGetParameter(rtspSessionInfo_t *sessionInfo);
int sendReply(int err, char *addon, rtspSessionInfo_t *sessionInfo);
/**
* @brief rtsp option方法的响应
* @param rtsp会话信息
* @return 
*/
int sendOptionsReply(rtspSessionInfo_t *sessionInfo, long cseq);
/**
* @brief rtsp Describe方法的响应
* @param rtsp会话信息
* @return 
*/
int sendDescribeReply(rtspSessionInfo_t *sessionInfo, char *object, rtspDesFormat_e format, char *descr);
/**
* @brief rtsp setup方法的响应
* @param rtsp会话信息
* @return 
*/
int sendSetupReply(rtspSessionInfo_t *sessionInfo);
/**
* @brief play方法的响应
* @param rtsp会话信息
* @return 
*/
int sendPlayReply(rtspSessionInfo_t *sessionInfo);
/**
* @brief teardown方法的响应
* @param rtsp会话信息
* @return 
*/
int sendTeardownReply(rtspSessionInfo_t *sessionInfo);

char *get_stat(int err);
int32_t getRtspSec(char* buf);
int bwrite(char *buffer, unsigned short len, rtspSessionInfo_t *sessionInfo);
void add_time_stamp(char *b);
int32_t cameraSdpInfoGet(int32_t chan, char *buffer);
bool_t rtspServerExistBySessionID(rtspSessionInfo_t *session);
status_t rtspAudioBackDataRelayFdCreat(int *rtpFd, int *rtcpFd, uint16_t port);
#ifdef __cplusplus
}
#endif

#endif