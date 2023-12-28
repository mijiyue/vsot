/**
 * @file mmAudioTypes.h
 * @brief Audio definitions. 
 */
#ifndef _AUDIO_TYPES_H_
#define _AUDIO_TYPES_H_



#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief opus采样率
 */
typedef enum
{
    MM_OPUS_NB = 0,
    MM_OPUS_MB,
    MM_OPUS_WB,
    MM_OPUS_SWB,
    MM_OPUS_FB,
}mmOpusSampleRate_e;

/**
 * @brief G.723编码比特率，两种速率是可兼容的。
 */
typedef enum
{
    MM_G723_R53 = 0,
    MM_G723_R63,
}mmG723BitRate_e;

/**
 * @brief G.729编码封包长度，每10ms10个字节，即20ms，20字节，60ms，60字节。
          此配置用于带宽特别受限的网络环境。
 */
typedef enum
{
    MM_G729_10msFR = 0,
    MM_G729_20msFR,
    MM_G729_30msFR,
    MM_G729_40msFR,
    MM_G729_50msFR,
    MM_G729_60msFR
}mmG729FrameLen_e;

/**
 * @brief iLBC编码速率，两种速率不能相互兼容。
 */
typedef enum
{
    MM_ILBC_FRAME_20MS = 20,
    MM_ILBC_FRAME_30MS = 30,
}mmIlbcFrameLen_e;

/**
 * @brief G.722编码比特率，默认我们支持的是64kbps的速率。
 */
typedef enum
{
    MM_G722_BIT_RATE_64K = 0,
    MM_G722_BIT_RATE_32K,
    MM_G722_BIT_RATE_24K,
}mmG722BitRate_e;

/**
 * @brief AMR编码比特率
 */
typedef enum
{
    MM_GSMAMR_475 = 0,          /* GSMAMR 4.75 kbps */
    MM_GSMAMR_515 = 1,          /* GSMAMR 5.15 kbps */
    MM_GSMAMR_590 = 2,          /* GSMAMR 5.90 kbps */
    MM_GSMAMR_670 = 3,          /* GSMAMR 6.70 kbps */
    MM_GSMAMR_740 = 4,          /* GSMAMR 7.40 kbps */
    MM_GSMAMR_795 = 5,          /* GSMAMR 7.95 kbps */
    MM_GSMAMR_102 = 6,          /* GSMAMR 10.2 kbps */
    MM_GSMAMR_122 = 7,
}mmAmrBitRate_e;

/**
 * @brief AMR宽带编码比特率
 */
typedef enum
{
    MM_AMRWB_660 = 0,            /* AMR-WB 6.60 kbps */
    MM_AMRWB_885 = 1,            /* AMR-WB 8.85 kbps */
    MM_AMRWB_1265 = 2,           /* AMR-WB 12.65 kbps */
    MM_AMRWB_1425 = 3,           /* AMR-WB 14.25 kbps */
    MM_AMRWB_1585 = 4,           /* AMR-WB 15.85 kbps */
    MM_AMRWB_1825 = 5,           /* AMR-WB 18.25 kbps */
    MM_AMRWB_1985 = 6,           /* AMR-WB 19.85 kbps */
    MM_AMRWB_2305 = 7,           /* AMR-WB 23.05 kbps */
    MM_AMRWB_2385 = 8,           /* AMR-WB 23.85 kbps */
}mmAmrwbBitRate_e;


#ifdef __cplusplus
}
#endif

#endif
