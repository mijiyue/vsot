/**
 *@file  mmDefs.h
 *
 *@brief  Media Manager defines
 *
 * 提供媒体管理的数据结构定义
 *
 */
#ifndef _MM_DEFS_H_
#define _MM_DEFS_H_

#include "coreBaseTypes.h"

#include "ulist.h"

#include "mmVideoTypes.h"
#include "mmAudioTypes.h"

#ifdef __cplusplus
extern "C" {
#endif


#define MM_SRTP_KEY_LEN_MAX    64    /**< @brief  Maxiumum length of SRTP key in bytes */
#define MM_SRTP_SALT_LEN_MAX   64    /**< @brief  Maxiumum length of SRTP salt in bytes */


#define MM_SDES_ITEM_LEN (40) /**< @brief  40 is enough for IPv6. */
#define MM_SDES_CNAME_LEN (MM_SDES_ITEM_LEN * 2 + 1) /**< @brief  concatenate host and user, to form user@host. */

#define MM_MAXIPV6_ADDR_LEN 16     /**< @brief ipv6地址的长度，字节为单位 */

#define MM_CODEC_NAME_LEN_MAX     20   /**< @brief 编码名称的最大长度 */
#define MM_CODEC_DESC_LEN_MAX     256  /**< @brief 编码FMTP的最大长度 */
#define MM_CODEC_MIME_LEN_MAX     32   /**< @brief 编码的MIME的最大长度 */
#define MM_RESOLUTION_NAME_LEN_MAX 32  /**< @brief 分辨率名称的最大长度 */

#define MM_H264_SPS_PPS_SIZE_MAX 256  /**< @brief SPS/PPS信息的长度 */
#define MM_H264_SPS_PPS_SIZE_SCAN_LIMIT_MAX "255"  /**< @brief SPS/PPS解析时的读取长度 */

#define MM_VPS_SIZE_MAX     (MM_H264_SPS_PPS_SIZE_MAX)
#define MM_SPS_SIZE_MAX     (MM_H264_SPS_PPS_SIZE_MAX)
#define MM_PPS_SIZE_MAX     (MM_H264_SPS_PPS_SIZE_MAX)

#define MM_SUPPORT_USB_CAMERA_NUM_MAX 10
#define MM_SUPPORT_FXS_NUM_MAX        100
#define MM_SUPPORT_IP_CAMERA_NUM_MAX  100
#define MM_SUPPORT_IVR_DEVICE_NUM_MAX 100

#define MM_IS_DEVICE_PHONE_AUDIO( devId )   \
         (( (devId) >= MM_DEV_AUDIO_HANDSET ) && ( (devId) <= MM_DEV_AUDIO_HANDSFREE ))
         
#define MM_IS_DEVICE_PHONE_VIDEO( devId )   \
         (( (devId) >= MM_DEV_VIDEO_FRONT_CAMERA ) && ( (devId) <= MM_DEV_VIDEO_BACK_CAMERA ))
         
#define MM_IS_DEVICE_PHONE( devId )   \
         (( (devId) >= MM_DEV_AUDIO_HANDSET ) && ( (devId) <= MM_DEV_VIDEO_BACK_CAMERA ))

#define MM_IS_DEVICE_USB_CAMERA(devId) \
         (( (devId) >= MM_DEV_VIDEO_USB_CAMERA_START ) && ( (devId) <= MM_DEV_VIDEO_USB_CAMERA_END ))

#define MM_IS_DEVICE_FXS( devId )   \
         (( (devId) >= MM_DEV_AUDIO_FXS_START ) && ( (devId) < MM_DEV_AUDIO_FXS_END ))

#define MM_IS_DEVICE_IPCAMERA_AUDIO( devId )   \
         (( (devId) >= MM_DEV_AUDIO_IPCAMERA_START ) && ( (devId) < MM_DEV_AUDIO_IPCAMERA_END ))
         
#define MM_IS_DEVICE_IPCAMERA_VIDEO( devId )   \
         (( (devId) >= MM_DEV_VIDEO_IPCAMERA_START ) && ( (devId) < MM_DEV_VIDEO_IPCAMERA_END ))
         
#define MM_IS_DEVICE_IPCAMERA( devId )   \
         ((( (devId) >= MM_DEV_AUDIO_IPCAMERA_START ) && ( (devId) < MM_DEV_AUDIO_IPCAMERA_END )) \
         || (( (devId) >= MM_DEV_VIDEO_IPCAMERA_START ) && ( (devId) < MM_DEV_VIDEO_IPCAMERA_END )))

#define MM_IS_DEVICE_IVR_AUDIO( devId )   \
         (( (devId) >= MM_DEV_AUDIO_IVR_START ) && ( (devId) < MM_DEV_AUDIO_IVR_END ))
         
#define MM_IS_DEVICE_IVR_VIDEO( devId )   \
         (( (devId) >= MM_DEV_VIDEO_IVR_START ) && ( (devId) < MM_DEV_VIDEO_IVR_END ))
         
#define MM_IS_DEVICE_IVR( devId )   \
         ((( (devId) >= MM_DEV_AUDIO_IVR_START ) && ( (devId) < MM_DEV_AUDIO_IVR_END )) \
         || (( (devId) >= MM_DEV_VIDEO_IVR_START ) && ( (devId) < MM_DEV_VIDEO_IVR_END )))

/* MM Device handles */
//typedef int32_t mmDevId_t;
typedef enum mmDevId_t{
    MM_DEV_INVALID          = -1,
    MM_DEV_AUDIO_HANDSET    = 0,
    MM_DEV_AUDIO_HEADSET    = 1,
    MM_DEV_AUDIO_HANDSFREE  = 2,
    
    MM_DEV_VIDEO_FRONT_CAMERA = 3,  /* 内置摄像头，前置 */
    MM_DEV_VIDEO_BACK_CAMERA  = 4,  /* 内置摄像头，后置 */
    
    MM_DEV_VIDEO_USB_CAMERA_START,  /* USB摄像头 */
    MM_DEV_VIDEO_USB_CAMERA1 = MM_DEV_VIDEO_USB_CAMERA_START, 
    MM_DEV_VIDEO_USB_CAMERA2,
    MM_DEV_VIDEO_USB_CAMERA_END = MM_DEV_VIDEO_USB_CAMERA_START+MM_SUPPORT_USB_CAMERA_NUM_MAX,

    MM_DEV_AUDIO_HANDSET_SPK,
    MM_DEV_AUDIO_HEADSET_SPK,

    MM_DEV_AUDIO_FXS_START,
    MM_DEV_AUDIO_FXS1 = MM_DEV_AUDIO_FXS_START,
    MM_DEV_AUDIO_FXS2,
    MM_DEV_AUDIO_FXS3,
    MM_DEV_AUDIO_FXS4,
    MM_DEV_AUDIO_FXS_END = MM_DEV_AUDIO_FXS_START + MM_SUPPORT_FXS_NUM_MAX,
    
    MM_DEV_AUDIO_IPCAMERA_START,
    MM_DEV_AUDIO_IPCAMERA1 = MM_DEV_AUDIO_IPCAMERA_START,
    MM_DEV_AUDIO_IPCAMERA2,
    MM_DEV_AUDIO_IPCAMERA3,
    MM_DEV_AUDIO_IPCAMERA4,
    MM_DEV_AUDIO_IPCAMERA_END = MM_DEV_AUDIO_IPCAMERA_START + MM_SUPPORT_IP_CAMERA_NUM_MAX,
    
    MM_DEV_VIDEO_IPCAMERA_START,
    MM_DEV_VIDEO_IPCAMERA1 = MM_DEV_VIDEO_IPCAMERA_START,
    MM_DEV_VIDEO_IPCAMERA2,
    MM_DEV_VIDEO_IPCAMERA3,
    MM_DEV_VIDEO_IPCAMERA4,
    MM_DEV_VIDEO_IPCAMERA_END = MM_DEV_VIDEO_IPCAMERA_START + MM_SUPPORT_IP_CAMERA_NUM_MAX,

    MM_DEV_AUDIO_IVR_START,
    MM_DEV_AUDIO_IVR1 = MM_DEV_AUDIO_IVR_START,
    MM_DEV_AUDIO_IVR2,
    MM_DEV_AUDIO_IVR3,
    MM_DEV_AUDIO_IVR4,
    MM_DEV_AUDIO_IVR_END = MM_DEV_AUDIO_IVR_START + MM_SUPPORT_IVR_DEVICE_NUM_MAX,
    
    MM_DEV_VIDEO_IVR_START,
    MM_DEV_VIDEO_IVR1 = MM_DEV_VIDEO_IVR_START,
    MM_DEV_VIDEO_IVR2,
    MM_DEV_VIDEO_IVR3,
    MM_DEV_VIDEO_IVR4,
    MM_DEV_VIDEO_IVR_END = MM_DEV_VIDEO_IVR_START + MM_SUPPORT_IVR_DEVICE_NUM_MAX,

    MM_DEV_MAX,
}mmDevId_t;

#define MM_DEV_AUDIO_FXS(x) MM_DEV_AUDIO_FXS_START+x
#define MM_DEV_AUDIO_IPCAMERA(x) MM_DEV_AUDIO_IPCAMERA_START+x
#define MM_DEV_VIDEO_IPCAMERA(x) MM_DEV_VIDEO_IPCAMERA_START+x
#define MM_DEV_AUDIO_IVR(x) MM_DEV_AUDIO_IVR_START+x
#define MM_DEV_VIDEO_IVR(x) MM_DEV_VIDEO_IVR_START+x


/* MM Stream Handles */
typedef int32_t mmStreamId_t;   /* 合法值>=0 */


/**
 * @brief IP 地址的版本
 */
typedef enum {
    MM_IPV4,         /**< @brief ipv4 */
    MM_IPV6,         /**< @brief ipv6 */
} mmIpVer_e;

/**
 * @brief 媒体流的方向
 */
typedef enum
{
    MM_DIR_SENDRECV = 0,  /**< @brief 同时接收和发送 */
    MM_DIR_SENDONLY,      /**< @brief 只发送，不接收 */
    MM_DIR_RECVONLY,      /**< @brief 只接收，不发送 */
    MM_DIR_INACTIVE       /**< @brief 不接收，也不发送 */
}mmDirType_e;

/**
 * @brief 媒体流的类型
 */
typedef enum
{
    MM_STREAM_AUDIO = 0,   /**< @brief 音频流 */
    MM_STREAM_VIDEO,       /**< @brief 视频流 */
    MM_STREAM_TYPE_MAX,
}mmStreamType_e;


/**
 * @brief 媒体流的编解码
 */
typedef enum
{
    /* --------------------------------------------------------------------------
    ** Voice codecs.
    */
    MM_CODEC_INVALID = -1,
    MM_AUDIO_CODEC_SATRT = 0,
    MM_CODEC_G711_ULAW = MM_AUDIO_CODEC_SATRT,   /**< @brief  G.711 ulaw */
    MM_CODEC_G711_ALAW,           /**< @brief  G.711 alaw */
    MM_CODEC_G726_16,             /**< @brief  G.726 16kbps */
    MM_CODEC_G726_24,             /**< @brief  G.726 24kbps */
    MM_CODEC_G726_32,             /**< @brief  G.726 32kbps */
    MM_CODEC_G726_40,             /**< @brief  G.726 40kbps */
    MM_CODEC_G729,                /**< @brief  G.729 */
    MM_CODEC_G7231,               /**< @brief  G.723.1 */
    MM_CODEC_iLBC,                /**< @brief  ILBC */
    MM_CODEC_AMR,                 /**< @brief  AMR */
    MM_CODEC_OPUS,
    MM_CODEC_MPA,
    MM_CODEC_MPA_ROBUST,
    MM_CODEC_PCM,
    MM_CODEC_MP3,
   /* --------------------------------------------------------------------------
    ** Wideband voice codecs.
    */
    MM_CODEC_G722,          /* G.722 - 64 kbps (wideband), mode1 => 64 kbps audio */
    MM_CODEC_AMRWB,         /**< @brief  Wideband AMR */
    MM_AUDIO_CODEC_END = MM_CODEC_AMRWB,
    MM_CODEC_NTE,                 /* Named telephony event (RFC2833) */
    /* --------------------------------------------------------------------------
    ** Video codecs.
    */
    MM_VIDEO_CODEC_SATRT,
    MM_CODEC_H263 = MM_VIDEO_CODEC_SATRT,  /**< @brief  H.263 */
    MM_CODEC_H264,                         /**< @brief  H.264 */      
    //MM_CODEC_MPEG4,
    MM_CODEC_H265,
    MM_CODEC_PS,
    MM_VIDEO_CODEC_END = MM_CODEC_PS,
    
    /* This must be last. */
    MM_MAX_CODECS

} mmCodec_e;

/**
 * @brief 发送或者接收DTMF的方式
 */
typedef enum
{
    MM_DTMF_INBAND, /**< @brief 采用语音中携带DTMF的方式，不适合压缩率比较大的编码*/
    MM_DTMF_2833,   /**< @brief 采用RFC2833协议的方法发送DTMF,不受语音编码的限制 */
    MM_DTMF_INBAND_AND_2833,
    MM_DTMF_NONE,
   
} mmDtmfMode_e;

/**
 * @brief SRTP加密的算法
 */
typedef enum
{
    MM_SRTP_ENCRYPT_NULL,              /**< @brief  Null encryption */
    MM_SRTP_ENCRYPT_AES_CM_128         /**< @brief  AES Counter Mode 128bit session key */

} mmSrtpEncrypt_e;

/**
* @brief SRTP 认证的算法Authentication Algorithm
*/
typedef enum
{
    MM_SRTP_AUTH_NULL,                 /**< @brief  Null authentication - not valid for RTCP as per RFC  */
    MM_SRTP_AUTH_HMAC_SHA1_80,         /**< @brief  HMAC-SHA1 80bit hash. */
    MM_SRTP_AUTH_HMAC_SHA1_32          /**< @brief  HMAC-SHA1 32bit hash. */

} mmSrtpAuth_e;

/**
 * @brief 语音媒体流，静音压缩的模式
 */
typedef enum
{
    MM_SILSUPP_NONE = 0,  /**< @brief  OFF implied when silsupp is not present */
    MM_SILSUPP_OFF,       /**< @brief  Silence off */
    MM_SILSUPP_ON,        /**< @brief  Silence on */
    MM_SILSUPP_MAX        /**< @brief  Number of silsupp (internal use) */
} mmSilenceSuppresion_e;

typedef enum
{
    LISTEN_DIR_INGRESS = 0,
    LISTEN_DIR_ENGRESS,
}mmListenDirType_e;

typedef enum
{
    PACKET_RTP = 0,
    PACKET_RTCP,
    PACKET_RAW_PCM,
}mmPacketType_e;

/* 媒体流的数据源类型定义 */
typedef enum
{
    MM_MEDIA_SRC_DEVICE = 0,    /* 媒体源为设备采集 */
    MM_MEDIA_SRC_FILE,          /* 媒体源为特定文件 */
}mmMediaSource_e;


/* 媒体流数据收发模式; dsp在接收和发送媒体数据时可以采用不同的机制, 默认通过rtp收发方式 */
typedef enum
{
    MM_STREAM_TXRX_RTP = 0,         /* dsp通过rtp收发媒体数据 */
    MM_STREAM_TXRX_CUSTOM_FILTER,   /* dsp通话外挂filter方式收发媒体数据 */

    MM_STREAM_TXRX_MODE_MAX,    /* 总是保持最后一个, 用于表示枚举的上边界 */
}mmStreamTxRxMode_e;

typedef struct
{
    char *packetSrc;    /**< @brief 数据包起始地址*/
    int32_t packetSize; /**< @brief 数据包有效长度*/
    int32_t totalSize;  /**< @brief 数据缓冲区的大小*/
}mmListenPacketInfo_t;

typedef struct
{
    int32_t dspStreamId;
    mmDevId_t  devId;
    mmListenPacketInfo_t packetInfo;
}mmListenInfo_t;

/**
 * @brief 描述视频图像分辨率的尺寸
 */
typedef struct {
    int32_t width;  /**< @brief 视频图像的宽度*/ 
    int32_t height;  /**< @brief  视频图像的高度*/ 
} mmVideoSize_t;

/**
 * @brief AMR编码的参数
 */
typedef struct {
    bool_t octetAlign;  /**< @brief 是否需要位对齐*/ 
    mmAmrBitRate_e bitRate;  /**< @brief 编码的速率*/ 
} mmCodecAmr_t;

/**
 * @brief 宽带AMR编码的参数
 */
typedef struct {
    bool_t octetAlign;  /**< @brief 是否需要位对齐*/ 
    mmAmrwbBitRate_e bitRate;  /**< @brief 编码的速率*/ 
} mmCodecAmrwb_t;

/**
 * @brief ILBC编码的相关参数
 */
typedef struct {
    mmIlbcFrameLen_e frameLen;  /**< @brief ILBC帧的长度，用来标识ILBC编码的速率*/ 
} mmCodecIlbc_t;

/**
 * @brief G.723编码的相关参数
 */
typedef struct {
    mmG723BitRate_e bitRate;  /**< @brief G.723编码的速率*/ 
} mmCodecG723_t;

/**
 * @brief opus编码的参数
 */
typedef struct {
    mmOpusSampleRate_e sampleRate;
} mmCodecOpus_t;

/**
 * @brief H.264编码的参数
 */
typedef struct {
    mmVideoH264Profile_e profile;   /**< @brief H.264编码的profile*/ 
    mmH264Level_e level;   /**< @brief  H.264编码的level*/ 
    mmH264Level_e maxRecvLevel; /* 解码的level大于默认level时才设置 */
    mmVideoBitRate_e br;  /**< @brief  H.264编码的目标速率*/ 
    mmH264PacketizationMode_e packetizationMode;  /**< @brief H.264的封包模式*/ 
    
    /* 以下两个参数具有两个用法; 表示能力时，表示设备支持的h264编码采用interleaved模式时的参数；
       表示stream参数时，表示远端发送的H264编码采用interleaved模式时的参数 */
    int16_t spropInterleavingDepth;    
    int32_t spropDeintBufReq;      
    
    int32_t spsLen;  /**< @brief SPS信息的长度*/ 
    int32_t ppsLen;  /**< @brief PPS信息的长度*/ 
    unsigned char sps[MM_H264_SPS_PPS_SIZE_MAX];  /**< @brief SPS信息*/ 
    unsigned char pps[MM_H264_SPS_PPS_SIZE_MAX];  /**< @brief PPS信息*/ 
} mmCodecH264_t;

/**
 * @brief H.265编码的参数
 */
typedef struct {
    int32_t space;      /**< @brief H.265编码的profile space，值为0~3，当前只能是0，其他值为以后扩展使用 */ 
    mmVideoH265Profile_e profile;    /**< @brief H.265编码的profile id，值为0~31，默认为1 */
    bool_t tierFlag;    /**< @brief H.265编码的tier flag */ 
    mmH265Level_e level;/**< @brief H.265编码的level id，默认为3.1 */ 
    int32_t br;     /* 远端支持的最大比特率，dsp编码的目标速率 */
    
    mmH265Level_e maxRecvLevel; /* 解码的level大于默认level时才设置 */
    
    int32_t vpsLen;     /**< @brief VPS信息的长度*/ 
    int32_t spsLen;     /**< @brief SPS信息的长度*/ 
    int32_t ppsLen;     /**< @brief PPS信息的长度*/ 
    int32_t seiLen;     /**< @brief SEI信息的长度*/
    unsigned char *vps; /**< @brief VPS信息，可以有多个vps数据，用0x00 0x00 0x00 0x01分隔*/ 
    unsigned char *sps; /**< @brief SPS信息，可以有多个sps数据，用0x00 0x00 0x00 0x01分隔*/ 
    unsigned char *pps; /**< @brief PPS信息，可以有多个pps数据，用0x00 0x00 0x00 0x01分隔*/ 
    unsigned char *sei; /**< @brief SEI信息，可以有多个SEI数据，用0x00 0x00 0x00 0x01分隔*/
} mmCodecH265_t;

/**
 * @brief 媒体流中发送和接收DTMF的相关参数
 */
typedef struct {
    mmDtmfMode_e mode;  /**< @brief 音频码流中用的DTMF模式*/ 
    uint16_t ingressPt; /**< @brief 发送方向的2833所使用的payload type*/ 
    uint16_t egressPt;  /**< @brief 接收方向的2833所使用的payload type*/ 
} mmDtmf_t;

/**
 * @brief 音频媒体流的相关参数
 */
typedef struct
{
    int32_t ptime; /**< @brief 音频码流包的时间长度，单位为ms*/ 
    mmSilenceSuppresion_e silsupp; /**< @brief 音频码流的静音压缩的参数*/ 
    mmDtmf_t dtmf; /**< @brief 音频码流中用到DTMF的参数*/ 
    int32_t audioDelay; /**< @brief 音频延迟参数，单位ms */
    bool_t localMute;   /**< @brief 音频流静音，不从mic采集语音 */
    int32_t rtpDetectionTimeout;    /**< @brief 指定时间内没收到rtp将会挂断通话，单位s,为0时表示不检测 */
    bool_t neteq;
    struct{
        mmCodecIlbc_t iLBC;   /**< @brief ILBC编码的相关参数 */ 
        mmCodecG723_t g723;   /**< @brief G.723编码的相关参数 */ 
        mmCodecAmr_t amr;     /**< @brief AMR编码的相关参数 */  
        mmCodecAmrwb_t amrwb; /**< @brief 宽带AMR编码的相关参数 */
        mmCodecOpus_t opus;        
    }codec; /**< @brief 音频流的编码参数 */ 
} mmAudioStream_t;

typedef enum
{
    VIDEO_WINDOW_MODE_SHARED = 0,
    VIDEO_WINDOW_MODE_UNSHARED,
}mmVideoWindowMode_e;
    
/**
 * @brief 视频媒体流显示所要用到的显示窗口的handle
 */
typedef struct 
{
    mmVideoWindowMode_e shareMode;
    void *localWindowId; /**< @brief  capture window to preview local pictures */
    void *remoteWindowId; /**< @brief  display window to show remote pictures */
} mmVideoWindow_t;

/**
 * @brief 视频媒体流的相关参数
 */
typedef struct
{
    mmVideoSize_t encVsize;  /**< @brief  编码的图像尺寸*/  
    mmVideoBitRate_e encTargetBitrate; /**< @brief 编码的目标码流速率 */  
    mmVideoFrameRate_e encTargetFramerate; /**< @brief 编码目标帧速率 */  
    bool_t mosaicFrameDrop; /**< @brief 是否丢弃接收到的不完整的视频包 */  
    union
    {
        mmCodecH264_t h264; /**< @brief H.264编码的相关参数 */  
        mmCodecH265_t h265;
    }codec; /**< @brief 视频流的编码参数 */  
    
    mmVideoWindow_t window; /**< @brief 视频流显示窗口的参数 */  
} mmVideoStream_t;

/**
 * @brief RTCP流的参数
 */
typedef struct {
    char cnameUser[MM_SDES_ITEM_LEN]; /**< @brief 会话的标识符，必须唯一 */  
    char cnameHost[MM_SDES_ITEM_LEN]; /**< @brief 发送端的主机地址或者域名， local IP if unset */
    char name[MM_SDES_ITEM_LEN];    /**< @brief 描述RTP流的用户名称 */ 
    char email[MM_SDES_ITEM_LEN];   /**< @brief 描述RTP流的电邮地址 */ 
    char phone[MM_SDES_ITEM_LEN];   /**< @brief 描述RTP流的电话号码，应由+开始*/ 
    char loc[MM_SDES_ITEM_LEN];     /**< @brief 描述RTP流的用户地理位置*/ 
    char tool[MM_SDES_ITEM_LEN];    /**< @brief 描述RTP流的应用程序或工具的名称，版本号等*/ 
    char note[MM_SDES_ITEM_LEN];    /**< @brief 描述RTP流的其它信息*/ 
    // char priv[MM_SDES_ITEM_LEN];
} mmRtcpSdes_t;

/**
 * @brief SRTP流的参数
 */
typedef struct
{
    bool_t isSrtpActive;          /**< @brief  0 disables SRTP */
    mmSrtpEncrypt_e rtpEncrypt;   /**< @brief  encryption algorithm */
    mmSrtpAuth_e rtpAuth;         /**< @brief  authentication algorithm */
    char key[MM_SRTP_KEY_LEN_MAX];  /**< @brief  SRTP key & salt*/                          
} mmSrtp_t;

/**
 * @brief 媒体流的ZRTP参数，目前未实现
 */
typedef struct
{
    bool_t isZrtpActive;          /**< @brief  0 disables SRTP */

} mmZrtp_t;

/**
 * @brief 媒体流的RTP参数
 */
typedef struct
{
    mmIpVer_e ver; /**< @brief 发送RTP的目的地址的版本，ipv4/ipv6 */
    union{
        uint32_t v4;                     /**< @brief ipv4, 主机字节序*/
        uint8_t v6[MM_MAXIPV6_ADDR_LEN]; /**< @brief ipv6, 主机字节序*/
    }remoteAddr;              /**< @brief 发送RTP/RTCP的目的地址，主机字节序*/
    union{
        uint32_t v4;                     /**< @brief ipv4, 主机字节序*/
        uint8_t v6[MM_MAXIPV6_ADDR_LEN]; /**< @brief ipv6, 主机字节序*/
    }localAddr;              /**< @brief 发送RTP/RTCP的目的地址，主机字节序*/
    uint16_t localRtpPort;    /**< @brief 接收RTP的端口，主机字节序*/
    uint16_t localRtcpPort;   /**< @brief 接收RTCP的端口，主机字节序*/
    uint16_t remoteRtpPort;   /**< @brief 发送RTP的目的端口，主机字节序*/
    uint16_t remoteRtcpPort;  /**< @brief 发送RTCP的目的端口，主机字节序*/
    bool_t   rtpRelay;
}mmRtpParam_t;

/**
 * @brief 媒体流的RTCP参数
 */
typedef struct
{
    mmRtcpSdes_t ingress;   /**< @brief 发送方向的RTCP的参数 */ 
    mmRtcpSdes_t egress;    /**< @brief 接收方向的RTCP的参数 */
}mmRtcpParam_t;

/**
 * @brief 媒体流的SRTP参数
 */
typedef struct
{
    mmSrtp_t ingress;   /**< @brief 发送方向的SRTP的参数 */ 
    mmSrtp_t egress;    /**< @brief 接收方向的SRTP的参数 */
}mmSrtpParam_t;

/**
 * @brief 媒体流的ZRTP参数
 */
typedef struct
{
    mmZrtp_t ingress; /**< @brief 发送方向的ZRTP的参数 */ 
    mmZrtp_t egress;  /**< @brief 接收方向的ZRTP的参数 */ 
}mmZrtpParam_t;

/**
 * @brief 媒体流的DSCP参数
 */
typedef struct
{
    bool_t isDscpActive; /**< @brief 是否使能DSCP */   
    int32_t value;       /**< @brief DSCP的值(0~63) */   
}mmDscpParam_t;

typedef struct
{
    uint16_t ingressPt; /**< @brief 发送的RTP要使用的payloadtype (0~127)*/ 
    uint16_t egressPt; /**< @brief 接收RTP要使用的payloadtype (0~127) */ 
    mmCodec_e codec;
}mmCodecParam_t;

typedef struct
{
    uint32_t codecNum;
    mmCodecParam_t codecParam[MM_MAX_CODECS];
}mmCodecInfo_t;

/**
 * @brief 媒体流参数结构,即创建或者初始化一个媒体流需要的所有的参数
 */
typedef struct
{
    mmMediaSource_e source; /* 媒体流的媒体来源类型；目前支持设备采集和指定媒体文件 */
    char *playFile;    /* 当source为文件时，此参数表示源文件目录/完整路径 */
    int32_t playLimit;  /* 当source为文件时，播放指定媒体文件的次数限制；0:不限制播放的次数；>0:循环播放指定次数；<0:无效 */
    bool_t playToLocal; /* 当source为文件时，本端喇叭是否也外放媒体文件中的媒体数据 */
    
    mmCodec_e codec;  /**< @brief 媒体流所用的codec */
    mmCodecInfo_t codecInfo; /**< @brief 媒体流编码所用的codec,其中codecInfo.codecParam[0].codec为默认最高优先级codec */
    mmDirType_e direction; /**< @brief 媒体流的方向 */ 
    int32_t bandWidth; /**< @brief 媒体流占用的最大带宽*/ 

    uint32_t ssrc;  /**< 当前媒体流所用ssrc；0:随机产生；非0:用指定的值 */
    
    mmStreamType_e type; /**< @brief 媒体流的类型，语音或者视频 */ 
    mmPacketType_e packetType; /**< @brief 媒体打包的类型，rtp或者raw pcm*/
    union{
        mmAudioStream_t audio; /**< @brief 语音媒体流的相关参数 */ 
        mmVideoStream_t video; /**< @brief 视频媒体流的相关参数 */ 
    }media; /**< @brief 媒体流和媒体类型相关的参数 */
    uint16_t ingressPt; /**< @brief 发送的RTP要使用的payloadtype (0~127)*/ 
    uint16_t egressPt; /**< @brief 接收RTP要使用的payloadtype (0~127) */ 
    mmRtpParam_t rtp; /**< @brief RTP相关参数 */ 
    mmRtcpParam_t rtcp; /**< @brief RTCP相关参数 */ 
    mmSrtpParam_t srtp; /**< @brief SRTP相关参数 */ 
    mmZrtpParam_t zrtp; /**< @brief ZRTP相关参数 */ 
    mmDscpParam_t dscp; /**< @brief DSCP相关参数 */ 


    bool_t rtpDetect;   /**< @brief 此次请求是否需要启动rtp检测; 一次性参数, dsp不需要保存; TRUE:则启动检测, FALSE:不处理即可 */
    mmStreamTxRxMode_e txrxMode;    /** @brief 媒体流数据接收和发送的模式; dsp需要根据此参数正确设置stream的属性并实现对应模式的媒体数据接收和发送处理 */

}mmStreamParam_t;


typedef struct
{
    int32_t clock_rate;           /**< rtp clock rate*/
    char  bits_per_sample;      /* in case of continuous audio data */
    int32_t normal_bitrate;       /*in bit/s */
    char *mime_type;            /**<actually the submime, ex: pcm, pcma, gsm*/
    int32_t channels;             /**< number of channels of audio */
    char *send_fmtp;            /* various format parameters for the outgoing stream */
    void *user_data;
    int32_t payloadNum;           /*rfc payload number or user set payload number*/
}mmPayloadType_t;

/* @brief 本地摄像头选择的设备类型 */
typedef enum
{
    MM_NATIVE_CAMERA_NONE = -1,
    MM_NATIVE_CAMERA_MIPI = 0,  /* 内置摄像头 */
    MM_NATIVE_CAMERA_USB,       /* USB摄像头 */
    MM_NATIVE_CAMERA_IP,        /* IP camera */

    MM_NATIVE_CAMERA_MAX,       /* 总是最后一个 */
}mmNativeCameraType_e;

#ifdef __cplusplus
}
#endif

#endif
