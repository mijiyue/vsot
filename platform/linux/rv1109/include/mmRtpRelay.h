/**
 * @file mmRtpRelay.h
 * @brief MM模块的RTP中转的服务，需要用到uSocketRelay。 
 */
#ifndef _MM_RTP_RELAY_H_
#define _MM_RTP_RELAY_H_

#include "mmDefs.h"
#include "mmRtpRecvPolicy.h"
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "osaSocket.h"
#ifdef __LINUX_OS__

#include <sys/prctl.h>
#include <netinet/in.h>

#include <sys/select.h>
#include <sys/socket.h>
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    MM_RTP_RELAY_STATE_IDLE = 0,
    MM_RTP_RELAY_STATE_WORKING,
    MM_RTP_RELAY_STATE_PAUSING,
}mmRtpRelayState_e;

/**
 * @brief 创建RTP中转服务时，是提供的端口，还是直接提供的已经创建好的socket ID.
 */
typedef enum 
{
    MM_RTP_RELAY_SEND2REMOTE_NONE,
    MM_RTP_RELAY_SEND2REMOTE_BY_SOCK,
    MM_RTP_RELAY_SEND2REMOTE_BY_PORT,

}mmRtpRelaySend2RemoteType_e;


/**
 * @brief 用于动态分配端口的回调函数指针
 */
typedef uint16_t (*mmRtpRelayPortGetCb)(void *handle);
typedef void (*mmRtpRelayPacketListen)(mmListenDirType_e streamDir, mmPacketType_e packetType, mmListenPacketInfo_t *packetInfo, void *userdata);

/**
 * @brief 创建RTP中转服务所需要的各种参数
 */
typedef struct mmRtpRelayParam_t
{
    mmRtpRelayPortGetCb portGetCb; /**< @brief 用于动态分配端口的回调函数 */
    mmRtpRelayPacketListen relayPacketListenCb;  /**< @brief 处理relay收到的数据包 */
    void *portGetHandle;
    uint16_t listenPort;
    mmCodec_e codec;    /**< 转发的rtp编码类型 */

    bool_t  isDscpActive; /**< @brief 是否使能DSCP */ 
    int32_t dscpValue; /**< @brief DSCP的value */ 

    /* local一定是用rtprelay监听端口和socket发送给local port */
    bool_t sendtoLocal; /**< @brief 该中转的媒体流是否需要发给本地DSP */ 
    uint8_t sendtoLocalPt; /**< @brief payload type ,0 表示不用转换 */
    char sendtoLocalAddr[SOCK_IP_MAX_LEN];  /**< @brief 转发给local的地址(可以是本地地址, 也可以是非本机地址; 以实现数据的复制发送); 为空表示本地回环地址(默认情况) */
    uint16_t sendtoDisplayLocalPort; /**< @brief 用于接收该中转的媒体流的本地DSP端口 */ 
    
    uint8_t sendtoRemotePt; /**< @brief payload type ,0 表示不用转换 */ 
    mmRtpRelaySend2RemoteType_e sendtoRemoteType; /**< @brief 发送给远端的方式，可以提供端口，也可以提供已经创建好的socket的ID */ 
    uint16_t sendtoRemoteUsingPort; /**< @brief 发给远端所使用的端口，根据这个端口创建socket */ 
    int32_t sendRtp2RemoteUsingSock;  /**< @brief 发给远端RTP所使用的socket的ID */  
    int32_t sendRtcp2RemoteUsingSock; /**< @brief 发给远端RTCP所使用的socket的ID */   
    
    mmIpVer_e sendtoRemoteAddrVer;  /**< @brief 远端的地址版本 ipv4/ipv6 */ 
    union{
        uint32_t v4;                     /**< @brief 远端地址, 主机字节序*/
        uint8_t v6[MM_MAXIPV6_ADDR_LEN]; /**< @brief 远端地址, 主机字节序*/
    }sendtoRemoteAddr;
    uint16_t sendtoRemotePort; /**< @brief 远端的端口 */ 

    mmDirType_e sendtoRemoteDir;
    
    mmIpVer_e sourceAddrVer; /**< @brief 源的地址版本 ipv4/ipv6 */ 
    union{
        uint32_t v4;                     /**< @brief 源地址, 主机字节序*/
        uint8_t v6[MM_MAXIPV6_ADDR_LEN]; /**< @brief 源地址, 主机字节序*/
    }sourceAddr;
    uint16_t sourcePort; /**< @brief 源的端口 */ 
    
    union{
        uint32_t v4;                     /**< @brief 接收源地址rtp包要绑定的本地IPv4地址, 主机字节序*/
        uint8_t v6[MM_MAXIPV6_ADDR_LEN]; /**< @brief 接收源地址rtp包要绑定的本地IPv6地址, 主机字节序*/
    }recvSourceBindLocalAddr;
    
    union{
        uint32_t v4;                     /**< @brief 发送给远端地址rtp包要绑定的本地IPv4地址, 主机字节序*/
        uint8_t v6[MM_MAXIPV6_ADDR_LEN]; /**< @brief 发送给远端地址rtp包要绑定的本地IPv6地址, 主机字节序*/
    }sendtoRemoteBindLocalAddr;

    void *userdata;                      /**< @brief 用户自定义的数据*/
    bool_t isRelayBufferLimited;           /**< @brief 是否限制中转缓冲区的长度,若不限制取最大长度5120，否则取1024*/
}mmRtpRelayParam_t;

/**
 * @brief 创建RTP中转服务的context
 */
typedef struct mmRtpRelay_t
{
    mmRtpRelayParam_t param; /**< @brief 用于实现中转的各种所需参数 */ 
    rtpRecvPolicy_t *policy;
    uint8_t originalPt; /**< @brief 数据包原本的payload type */
    uint16_t relayPort;  /**< @brief 该中转socket用于接收媒体流的port */ 
    int32_t relayRtpSock; /**< @brief 中转rtp所使用的socket的ID */ 
    int32_t relayRtcpSock; /**< @brief 中转rtcp所使用的socket的ID */ 

    bool_t sendtoLocalUseCustom;    /**< @brief 发送给local的地址是自定义的, 而非默认回环地址, 需要使用sendtoLocalAddr去发送 */ 
    mmIpVer_e sendtoLocalAddrVer;
    union
    {
        uint32_t v4;                     /**< @brief 发送给local rtp包的IPv4地址, 主机字节序*/
        uint8_t v6[MM_MAXIPV6_ADDR_LEN]; /**< @brief 发送给local rtp包的IPv6地址, 主机字节序*/
    }sendtoLocalAddr;
    
    int32_t sendtoLocalSock;    /**< @brief 转发媒体数据给local的socket;在local地址非本机地址时使用 */ 

    mmRtpRelayState_e state;    /* rtp转发的状态 */
    SEM_ID mutexSem;    /* rtp relay的互斥锁 */
    uint32_t ssrc;      /* 视频rtp中的ssrc值 */
}mmRtpRelay_t;

/**
 * @brief 创建一个RTP的中转服务
 * @param param 创建改中转服务所需要的参数
 * @return 成功返回rtp relay的handle,失败返回NULL
 */
mmRtpRelay_t *mmRtpRelayNew(mmRtpRelayParam_t *param);

/*
* @brief 修改rtpRelay 延迟参数
* @param rtpRelay 要修改的rtpRelay的标识
* @param type 延迟类型
* @param delayTime 延迟时间,单位tick值
* @return OK/ERROR
*/
status_t mmRtpRelayDelayParamSet(mmRtpRelay_t *rtpRelay, rtpRecvDelayType_e type, uint32_t delayTime);

/**
 * @brief 销毁一个RTP的中转服务
 * @param camera 要销毁的rtp relay的handle
 * @return 成功返回OK,失败返回ERROR
 */
status_t mmRtpRelayDelete(mmRtpRelay_t *rtpRelay);

/**
 *@brief 创建一个线程，用于select所有加入的socket，当select成功时，调用用户注册
         回调函数，以便于用户程序不需要自己创建线程，去做select。
*/
void mmRtpRelaySocketInit();

status_t mmRtpRelayUpdate(mmRtpRelay_t *relay, mmRtpRelayParam_t *param);

#ifdef __cplusplus
}
#endif

#endif
