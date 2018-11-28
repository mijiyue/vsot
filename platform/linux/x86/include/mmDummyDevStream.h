/**
 *@file  mmDummyDevStream.h
 *
 *@brief  DSP Stream 接口
 *
 */
#ifndef _MM_DUMMY_DEV_STREAM_H
#define _MM_DUMMY_DEV_STREAM_H

#include "coreBaseTypes.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
   RTP_PAYLOAD_PCMU    = 0,   /* G.711 mu-law 64 kbps */
   RTP_PAYLOAD_G726_32 = 2,   /* G.726-32 */
   RTP_PAYLOAD_GSM     = 3,   /* GSM AMR variable */
   RTP_PAYLOAD_G7231   = 4,   /* G.723.1 */
   RTP_PAYLOAD_PCMA    = 8,   /* G.711 A-law 64 kbps */
   RTP_PAYLOAD_CNA     = 13,  /* Comfort noise */
   RTP_PAYLOAD_G729    = 18,  /* G.729 */
   RTP_PAYLOAD_CN      = 19,  /* Comfort noise */
   RTP_PAYLOAD_H263    = 34,  /* H.263 video codec. */
   RTP_PAYLOAD_DYNAMIC = 96,  /* Dynamic payload type (96-127) */
   RTP_PAYLOAD_DYNAMIC_MIN = 96,
   RTP_PAYLOAD_DYNAMIC_MAX = 127,
   RTP_PAYLOAD_INVALID = 0xff /* Undefined */
} RTP_PAYLOAD_TYPE;

void mmDummyDevStreamInit();


#ifdef __cplusplus
}
#endif

#endif
