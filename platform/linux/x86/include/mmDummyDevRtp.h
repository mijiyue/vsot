/**
 *@file  dspRtp.h
 *
 *@brief  DSP RTP 接口
 *
 * 提供RTP socket的
 *
 */
#ifndef _DSP_RTP_H
#define _DSP_RTP_H

#include "coreBaseTypes.h"
#include "mmApi.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct dspRtp_t
{
    int32_t rtpsock;				// RTP media path socket
    int32_t rtcpsock;				// RTCP socket
    uint16_t localPort;			// Local RTP port
    uint16_t localRtcpPort;			// Local RTP port
    
    uint16_t remotePort;			// Remote RTP port
    uint16_t remoteRtcpPort;			// Remote RTP port
    uint32_t remoteAddr;			// Remote IP address
    uint8_t remoteAddr6[16];     // Remote IPv6 address
    bool_t isvalid;
    bool_t ipv6Enable;
    bool_t isDscpActive; 
    int32_t dscp;  
} dspRtp_t;

extern bool_t dspRtpOpen(dspRtp_t *rtpParm);
extern bool_t dspRtpClose(dspRtp_t *rtpParm);
extern bool_t dspRtpConnect(dspRtp_t *rtpParm, mmStreamType_e mediaType);
extern bool_t dspRtpRelease(dspRtp_t *rtpParm);

#ifdef __cplusplus
}
#endif

#endif
