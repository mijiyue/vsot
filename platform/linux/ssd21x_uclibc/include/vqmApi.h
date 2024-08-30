#ifndef __VQM_API_H__
#define __VQM_API_H__

//#include "vxWorks.h"
#include "coreBaseTypes.h"
#include "mmApi.h"

#define RTP_VERSION    2
#define RTP_SEQ_MOD (1<<16)
#define RTP_MAX_SDES 255      /* maximum text length for SDES */
#define VQM_QOS_REPORT_EVENT_NAME        "VQM_QOS_REPORT_EVENT_NAME"


typedef enum
{
    VQM_FORMAT_SIP = 0,
    VQM_FORMAT_JSON
}vqmReportFormat_e;  /* vqm数据上报格式 */

typedef enum 
{
    QOS_CONNECTION_LOST = 0,
    QOS_POOR,
    QOS_NORMAL,
    QOS_GOOD,
    QOS_BEST,
    QOS_MAX_NUM,
}QOS_SCORE_e;

typedef enum {
    RTCP_SR = 200,
    RTCP_RR = 201,
    RTCP_SDES = 202,
    RTCP_BYE = 203,
    RTCP_APP = 204,
    RTCP_RSV1 = 205,
    RTCP_RSV2 = 206,
    RTCP_XR = 207
} rtcp_type_e;

typedef enum {
    RTCP_SDES_END   = 0,
    RTCP_SDES_CNAME = 1,
    RTCP_SDES_NAME  = 2,
    RTCP_SDES_EMAIL = 3,
    RTCP_SDES_PHONE = 4,
    RTCP_SDES_LOC   = 5,
    RTCP_SDES_TOOL  = 6,
    RTCP_SDES_NOTE  = 7,
    RTCP_SDES_PRIV  = 8
} rtcp_sdes_type_e;

/*
 * RTP data header
 */
typedef struct {
    uint32_t version:2;   /* protocol version */
    uint32_t p:1;         /* padding flag */
    uint32_t x:1;         /* header extension flag */
    uint32_t cc:4;        /* CSRC count */
    uint32_t m:1;         /* marker bit */
    uint32_t pt:7;        /* payload type */
    uint32_t seq:16;      /* sequence number */
    uint32_t ts;               /* timestamp */
    uint32_t ssrc;             /* synchronization source */
    uint32_t csrc[1];          /* optional CSRC list */
} rtp_hdr_t;

/*
 * RTCP common header word
 */
typedef struct {
    #ifdef __LINUX_OS__
    uint16_t count:5;       /* varies by packet type */
    uint16_t p:1;           /* padding flag */
    uint16_t version:2;     /* protocol version */
    uint16_t pt:8;          /* RTCP packet type */
    #else
    uint16_t version:2;     /* protocol version */
    uint16_t p:1;           /* padding flag */
    uint16_t count:5;       /* varies by packet type */
    uint16_t pt:8;          /* RTCP packet type */
    #endif
    uint16_t length;        /* pkt len in words, w/o this word */
} rtcp_common_t;

typedef struct rtcpXrPt_t
{
    uint8_t bt;         /*block type*/
    union	 
    {
        uint8_t reserved1;
        struct
        {
            #ifdef __LINUX_OS__            
            uint8_t rsvd:3;	 /*reserved for future definition*/
            uint8_t ttlBit:2;	 /*TTL or Hop Limit flag (ToH)*/
            uint8_t jitterBit:1;/*jitter flag*/
            uint8_t dupBit:1;	 /*duplicate report flag*/
            uint8_t lossBit:1;  /*loss report flag*/
            #else
            uint8_t lossBit:1;  /*loss report flag*/
            uint8_t dupBit:1;	 /*duplicate report flag*/
            uint8_t jitterBit:1;/*jitter flag*/
            uint8_t ttlBit:2;	 /*TTL or Hop Limit flag (ToH)*/
            uint8_t rsvd:3;	 /*reserved for future definition*/
            #endif
        }stat;
    }resv;
    uint16_t blkLen;
    uint8_t data[1];    /*packet data*/
}rtcpXrPt_t;

/*
 * Reception report block
 */
typedef struct {
    uint32_t ssrc;             /* data source being reported */	
    #ifdef __LINUX_OS__
    int32_t lost:24;              /* cumul. no. pkts lost (signed!) */
    uint32_t fraction:8;  /* fraction lost since last SR/RR */
    #else
    uint32_t fraction:8;  /* fraction lost since last SR/RR */
    int32_t lost:24;              /* cumul. no. pkts lost (signed!) */
    #endif
    uint32_t last_seq;         /* extended last seq. no. received */
    uint32_t jitter;           /* interarrival jitter */
    uint32_t lsr;              /* last SR packet from this source */
    uint32_t dlsr;             /* delay since last SR packet */
} rtcp_rr_t;


/*
 * SDES item
 */
typedef struct {
    uint8_t type;              /* type of item (rtcp_sdes_type_t) */
    uint8_t length;            /* length of item (in octets) */
    int8_t data[1];             /* text, not null-terminated */
} rtcp_sdes_item_t;

/*
 * One RTCP packet
 */
typedef struct {
    rtcp_common_t common;     /* common header */
    union {
        /* sender report (SR) */
        struct {
            uint32_t ssrc;     /* sender generating this report */
            uint32_t ntp_sec;  /* NTP timestamp */
            uint32_t ntp_frac;
            uint32_t rtp_ts;   /* RTP timestamp */
            uint32_t psent;    /* packets sent */
            uint32_t osent;    /* octets sent */
            rtcp_rr_t rr[1];  /* variable-length list */
        } sr;
        /* reception report (RR) */
        struct {
            uint32_t ssrc;     /* receiver generating this report */
            rtcp_rr_t rr[1];  /* variable-length list */
        } rr;
        /* source description (SDES) */
        struct rtcp_sdes {
            uint32_t src;      /* first SSRC/CSRC */
            rtcp_sdes_item_t item[1]; /* list of SDES items */
        } sdes;
        /* BYE */
        struct {
            uint32_t src[1];   /* list of sources */
            /* can't express trailing text for reason */
        } bye;
        /*RTCP-XR*/
        struct {
            uint32_t ssrc;      /* sender generating this report */
            rtcpXrPt_t pt[1];   /* variable-packet list */
        } xr;
    } r;
} rtcp_t;


/*
 * Big-endian mask for version, padding bit and packet type pair
 */
#define RTCP_VALID_MASK (0xc000 | 0x2000 | 0xff)
#define RTCP_VALID_SR_VALUE ((RTP_VERSION << 14) | RTCP_SR)
#define RTCP_VALID_XR_VALUE ((RTP_VERSION << 14) | RTCP_XR)
#define RTCP_RR_COUNT_MASK  (0x1f << 8)
#define RTCP_RR_COUNT_MAX   (1 << 8) /*only support one RR in this versioin*/


typedef struct rtcpPkgSet_t
{
    rtcp_t *sr;
    rtcp_t *rr;
    rtcp_t *sdes;
    rtcp_t *bye;
    rtcp_t *xr;
}rtcpPkgSet_t;


typedef enum vqmRequester_e
{
    VQM_REQ_DEFAULT=0,  /*不做限制，直接发送*/
    VQM_REQ_WEB,        /*只有启用了webDislpay才向WEB发送vqm*/
    VQM_REQ_PHONE,      /*只有启用了lcdDislpay才向lcd发送vqm*/
    VQM_REQ_MAX
}vqmRequester_e;

typedef enum rtcpXrPt_e
{
    LOSS_RLE_REPORT = 1,
    DUP_RLE_REPORT = 2,
    PKT_RECV_TIME_REPORT = 3,
    RECV_REF_TIME_REPORT = 4,
    DLRR_REPORT = 5,
    STAT_SUMMARY_REPORT = 6,
    VOIP_METRICS_REPORT = 7,
}rtcpXrPt_e;

typedef enum
{
    RTCP_LOCAL=0,
    RTCP_REMOTE,
    RTCP_MAX_DIR
}rtcpSrc_e;

typedef struct statsSummary_t
{
    uint32_t identifier;
    uint16_t beginSeq;
    uint16_t endSeq;
    uint32_t lost;
    uint32_t duplicate;
    uint32_t minJitter;
    uint32_t maxJitter;
    uint32_t meanJitter;
    uint32_t devJitter; /* Standard Deviation of Jitter */
    uint8_t minTtl;
    uint8_t maxTtl;
    uint8_t meanTtl;
    uint8_t sdevTtl;    /* Standard Deviation of Jitter */
}statsSummary_t;

/*
block head
 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1 2 3 4 5 6 7 8 9 0 1
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
| Block Type    | Type specific |        block length           |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+

+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
| SSRC of source                                                |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
| loss rate     | discard rate  | burst density | gap density   |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
| burst duration                | gap duration                  |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
| round trip delay              | end system delay              |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
| signal level  | noise level   | RERL          | Gmin          |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
| R factor      | ext. R factor | MOS-LQ        | MOS-CQ        |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
| RX config     | reserved      | JB nominal                    |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
| JB maximum                    | JB abs max                    |
+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
*/
typedef struct voipMetrics_t
{
    uint32_t ssrcOfSrc;

    /*Packet Loss and Discard Metrics*/
    uint8_t lossRate;
    uint8_t discardRate;

    /*Burst Metrics*/
    uint8_t burstDensity;
    uint8_t gapDensity;
    uint16_t busrtDuration;
    uint16_t gapDuration;

    /*Delay Metrics*/
    uint16_t roundTripDelay;
    uint16_t endSysDelay;

    /*Signal Related Metrics*/
    int8_t signalLvl;
    int8_t noiseLvl;
    int8_t rerl;    /*residual echo return loss*/
    uint8_t gmin;    /*Gmin*/

    /*Call Quality or Transmission Quality Metrics*/
    uint8_t rFactor;    /*R factor*/
    uint8_t extRFactor; /*external R factor*/
    uint8_t mosLq;      /*mean opinion score for listening quality*/
    uint8_t mosCq;      /*mean opinion score for conversational quality*/

    /*
        Configuration Parameters
         0 1 2 3 4 5 6 7
        +-+-+-+-+-+-+-+-+
        |PLC|JBA|JB rate|
        +-+-+-+-+-+-+-+-+
    */
    #ifdef __LINUX_OS__
    uint8_t jbRate:4;   /*jitter buffer rate*/
    uint8_t jba:2;      /*jitter buffer adaptive*/
    uint8_t plc:2;      /*packet loss concealment*/
	#else
    uint8_t plc:2;      /*packet loss concealment*/
    uint8_t jba:2;      /*jitter buffer adaptive*/
    uint8_t jbRate:4;   /*jitter buffer rate*/
	#endif

    uint8_t reserved2;
    
    /*Jitter Buffer Parameters*/
    uint16_t jbNominal; /*jitter buffer nominal delay*/
    uint16_t jbMax;     /*jitter buffer maximum delay*/
    uint16_t jbAbsMax;  /*jitter buffer absolute maximum delay*/
}voipMetrics_t;

typedef struct
{
    char *callID;       /*MUST*/
    char *localID;      /*MUST*/
    char *remoteID;     /*MUST*/
    /*char *origID;       identifies the endpoint which originated the session*/
    char *localAddr;    /*MUST*/
    char *remoteAddr;   /*MUST*/
    char *localGroupID;
    char *remoteGroupID;
    char *toTag;        /*MUST*/
    char *fromTag;      /*MUST*/
    uint8_t calling;    /*same as origID. 1 - originated; 0 - answered*/
    uint16_t localPort; /*MUST*/
    uint16_t remotePort;    /*MUST*/
    uint32_t txSsrc;    /*Set by RTCP-XR*/
    uint32_t rxSsrc;    /*Set by RTCP-XR*/
}vqmSessionInfo_t;

typedef struct
{
    uint8_t pt;         /*the PT parameter used in the RTP packets*/
    uint8_t ssup;       /*NOT USED CURRENTLY whether silence suppression(VAD) is enabled. 0-"on" | 1-"off"*/
    uint8_t fpp;        /*NOT USED CURRENTLY FramesPerPacket the number of frames in each RTP packet*/
    uint16_t pps;       /*NOT USED CURRENTLY PacketsPerSecond. the average number of packets that are transmitted per second*/
    uint16_t frameDur;  /*NOT USED CURRENTLY FrameDuration(milliseconds). Combined with the FramesPerPacket to determine the packetization rate*/
    uint16_t frameOct;  /*NOT USED CURRENTLY the number of octets in each frame*/
    uint32_t sr;        /*NOT USED CURRENTLY the rate at which a voice was sampled*/
    char *pd;           /*a text description of the codec. This value could be NULL*/
    char *fmtp;         /*FMTP options from SDP. This value could be NULL*/
}vqmSessionDesc_t;

/* 上报ui语音质量信息的event*/
typedef struct
{
    int32_t streamId;
    int32_t chan;
    QOS_SCORE_e score;
}vqmQosReportEvent_t;

/* 解析rtcp返回的block*/
typedef struct
{
    rtcpXrPt_t *block6;
    rtcpXrPt_t *block7;
    uint32_t ssrc;
}vqmRtcpBlkInfo_t;

#define VQM_PT_LEN(pt) (sizeof(uint32_t)*((pt)->blkLen+1))

/*
    通过SIP PUBLISH发送VQM
    return OK-成功; ERROR-失败
*/
typedef int32_t (*vqmPublishCb_t)(int32_t sipLine, char *vqmReport);

/*
    主动上报 语音质量分数
    return OK-成功; ERROR-失败
*/
typedef int32_t (*vqmQosReportCb_t)(int32_t streamId, QOS_SCORE_e score);

/**
*   @brief 安装SIP PUBLISH发送函数
*/
void vqmPublishCbInstall(vqmPublishCb_t cb);

/**
*   @brief 安装语音质量得分上报函数
*/
void vqmQosReportCbInstall(vqmQosReportCb_t cb);

/**
*   @brief 解析RTCP
*   @param buff RTCP数据包 
*   @param size buff长度
*   @param rtcpPkg 解析结果
*   @return OK-解析成功; ERROR-解析失败
*/
int32_t vqmRtcpParse(uint8_t *buff, size_t size, rtcpPkgSet_t *rtcpPkg);

/**
*   @brief  解析RTCP; 支持完整rtcp包 及block6+block7+ssrc格式数据
*   @param buff RTCP数据包 
*   @param size buff长度
*   @return OK-解析成功; ERROR-解析失败
*/
int32_t vqmGetBlockByRtcpBuf(uint8_t *buff, size_t size, vqmRtcpBlkInfo_t *vqmRtcpBlkInfo);

/**
*   @brief VQM接收DSP模块产生的本地RTCP报告或远端发来的RTCP报告
*   @param streamId 
*   @param src RTCP_LOCAL-本端产生的RTCP; RTCP_REMOTE-远端产生的RTCP
*   @return N/A
*/
void vqmRtcpRecv(int32_t streamId, rtcpXrPt_t *block6, rtcpXrPt_t *block7, uint32_t ssrc, rtcpSrc_e src);

/**
*   @brief 主动获取语音质量信息
*   @param streamId要获取的stream Id, -1表示获取最新的一次记录
*   @param requester, 报告发送方。0-default, 1-WEB, 2-UI
*   @return 语音质量信息 需外界释放
*/
char *vqmMetricsGet(int32_t streamId, vqmRequester_e requester);

void vqmStop(int32_t streamId);
int32_t vqmStart(vqmSessionInfo_t *sessionInfo, vqmSessionDesc_t *sessionDesc, int32_t streamId, int32_t line);

/**
*   @brief 预分配RTCP-XR空间
*   @param maxStreamNum DSP支持的最大steam数量 (或者叫做DSP通道)
*/
void vqmInit(int32_t maxStreamNum);

/*释放分配的资源，不会释放sessionInfo本身，如果sessionInfo是动态分配的，要自己释放*/
void vqmSessionInfoClean(vqmSessionInfo_t *sessionInfo);
/*释放分配的资源，不会释放sessionDesc本身，如果sessionDesc是动态分配的，要自己释放*/
void vqmSessionDescClean(vqmSessionDesc_t *sessionDesc);

/* 获取vqms数据上报的格式 */
int vqmReportFormatGet();

/* 设置vqms数据上报的格式 */
void vqmReportFormatSet(int value);

int32_t vqmDisplayOrderMapIndexGet(char *displayHead);
char *vqmDisplayOrderMapDisplayIinfoGet(int32_t index);
int32_t vqmDisplayOrderMapSizeGet();

void vqmModuleInit();
void vqmModuleUninit();

#endif

