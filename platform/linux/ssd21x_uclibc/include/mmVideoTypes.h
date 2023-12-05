/**
 * @file mmVideoTypes.h
 * @brief Video definitions. 
 */
#ifndef _VIDEO_TYPES_H_
#define _VIDEO_TYPES_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 视频编码比特率，单位为bps
 */
typedef enum mmVideoBitRate_e
{
    MM_VIDEO_BIT_RATE_10_KBPS   = 10000,
    MM_VIDEO_BIT_RATE_64_KBPS   = 64000,
    MM_VIDEO_BIT_RATE_192_KBPS  = 192000,
    MM_VIDEO_BIT_RATE_256_KBPS  = 256000,
    MM_VIDEO_BIT_RATE_384_KBPS  = 384000,
    MM_VIDEO_BIT_RATE_512_KBPS  = 512000,
    MM_VIDEO_BIT_RATE_768_KBPS  = 768000,
    MM_VIDEO_BIT_RATE_1_MBPS  = 1000000,
    MM_VIDEO_BIT_RATE_1_6_MBPS  = 1600000,
    MM_VIDEO_BIT_RATE_2_MBPS  = 2000000,
    MM_VIDEO_BIT_RATE_3_MBPS  = 3000000,
    MM_VIDEO_BIT_RATE_4_MBPS  = 4000000,
    MM_VIDEO_BIT_RATE_5_MBPS  = 5000000,
    MM_VIDEO_BIT_RATE_6_MBPS  = 6000000,
    MM_VIDEO_BIT_RATE_8_MBPS  = 8000000,
    MM_VIDEO_BIT_RATE_10_MBPS  = 10000000,
    MM_VIDEO_BIT_RATE_12_MBPS  = 12000000,
    MM_VIDEO_BIT_RATE_14_MBPS  = 14000000,
    MM_VIDEO_BIT_RATE_MAX  = 14000000,

} mmVideoBitRate_e;


/**
 * @brief 视频编码帧速率
 */
typedef enum mmVideoFrameRate_e
{
    MM_VIDEO_FRAME_RATE_5_FPS     = 5,
    MM_VIDEO_FRAME_RATE_10_FPS    = 10,
    MM_VIDEO_FRAME_RATE_15_FPS    = 15,
    MM_VIDEO_FRAME_RATE_20_FPS    = 20,
    MM_VIDEO_FRAME_RATE_24_FPS    = 24,
    MM_VIDEO_FRAME_RATE_25_FPS    = 25,
    MM_VIDEO_FRAME_RATE_30_FPS    = 30,
    MM_VIDEO_FRAME_RATE_MAX       = 30,

} mmVideoFrameRate_e;


/**
 * @brief 视频编码分辨率
 */
typedef enum mmVideoResolution_e
{
   MM_VIDEO_RESOLUTION_INVALID = -1,
   MM_VIDEO_RESOLUTION_SQCIF,          /*128*96*/
   MM_VIDEO_RESOLUTION_QCIF,           /*172*144*/
   MM_VIDEO_RESOLUTION_QVGA,           /*320*240*/
   MM_VIDEO_RESOLUTION_CIF,            /*352*288*/
   MM_VIDEO_RESOLUTION_VGA,            /*640*480*/
   MM_VIDEO_RESOLUTION_4CIF,           /*704*576*/
   MM_VIDEO_RESOLUTION_720P,           /*1280*720*/
   MM_VIDEO_RESOLUTION_1080P,          /*1920*1080*/

   /* This must be last. */
   MM_VIDEO_RESOLUTION_MAX
} mmVideoResolution_e;

/**
 * @brief 视频编码分辨率尺寸
 */
typedef enum mmVideoSize_e
{
    MM_VIDEO_SQCIF_WIDTH  = 128,
    MM_VIDEO_SQCIF_HEIGHT = 96,

    MM_VIDEO_QCIF_WIDTH   = 176,
    MM_VIDEO_QCIF_HEIGHT  = 144,

    MM_VIDEO_QVGA_WIDTH   = 320,
    MM_VIDEO_QVGA_HEIGHT  = 240,

    MM_VIDEO_CIF_WIDTH    = 352,
    MM_VIDEO_CIF_HEIGHT   = 288,

    MM_VIDEO_VGA_WIDTH    = 640,
    MM_VIDEO_VGA_HEIGHT   = 480,

    MM_VIDEO_4CIF_WIDTH   = 704,
    MM_VIDEO_4CIF_HEIGHT  = 576,

    MM_VIDEO_720P_WIDTH   = 1280,
    MM_VIDEO_720P_HEIGHT  = 720,

    MM_VIDEO_1080P_WIDTH  = 1920,
    MM_VIDEO_1080P_HEIGHT = 1080,
}mmVideoSize_e;

/**
 * @brief H.264视频编码的profile
 */
typedef enum mmVideoH264Profile_e
{
    MM_VIDEO_PROFILE_H264_BASELINE = 0,
    MM_VIDEO_PROFILE_H264_MAIN,
    MM_VIDEO_PROFILE_H264_EXTENDED,
    MM_VIDEO_PROFILE_H264_HIGH,

    MM_VIDEO_PROFILE_H264_MAX,
} mmVideoH264Profile_e;

/* Level of H.264 bitstream operation, specifying the upper limits for the
** picture size (in macroblocks), the decoderprocessing rate (in macroblocks
** per second), the size of the multi-picture buffers, the video bit-rate
** and the video buffer size complexity of the decoding process.
*/
/**
 * @brief H.264视频编码的level
 */
typedef enum mmH264Level_e
{
   MM_H264_LEVEL_1_0,
   MM_H264_LEVEL_1_1,
   MM_H264_LEVEL_1_2,
   MM_H264_LEVEL_1_3,
   MM_H264_LEVEL_2_0,
   MM_H264_LEVEL_2_1,
   MM_H264_LEVEL_2_2,
   MM_H264_LEVEL_3_0,
   MM_H264_LEVEL_3_1,
   MM_H264_LEVEL_3_2,
   MM_H264_LEVEL_4_0,
   MM_H264_LEVEL_4_1,
   MM_H264_LEVEL_4_2,
   MM_H264_LEVEL_5_0,
   MM_H264_LEVEL_5_1
} mmH264Level_e;

/**
 * @brief H.264视频编码的封包格式
 */
typedef enum mmH264PacketizationMode_e
{
    MM_H264_PACK_MODE_INVALID = -1,        /**< @brief 无效封包模式 不返回相关信息*/
    MM_H264_PACK_MODE_SINGLE_NAL_UNIT = 0, /**< @brief 必须使用单一 NALU 单元模式*/
    MM_H264_PACK_MODE_NON_INTERLEAVED, /**< @brief 必须使用非交错封包模式*/
    MM_H264_PACK_MODE_INTERLEAVED,     /**< @brief 必须使用交错封包模式*/

    MM_H264_PACK_MODE_MAX,
} mmH264PacketizationMode_e;

/**
 * @brief H.265视频编码的profile
 */
typedef enum mmVideoH265Profile_e
{
    MM_VIDEO_PROFILE_H265_MAIN = 1,
    MM_VIDEO_PROFILE_H265_MAIN10,
    MM_VIDEO_PROFILE_H265_MAIN_STILL,

} mmVideoH265Profile_e;

/**
 * @brief H.265视频编码的level
 */
typedef enum mmH265Level_e
{
   MM_H265_LEVEL_1_0,
   MM_H265_LEVEL_2_0,
   MM_H265_LEVEL_2_1,
   MM_H265_LEVEL_3_0,
   MM_H265_LEVEL_3_1,
   MM_H265_LEVEL_4_0,
   MM_H265_LEVEL_4_1,
   MM_H265_LEVEL_5_0,
   MM_H265_LEVEL_5_1,
   MM_H265_LEVEL_5_2,
   MM_H265_LEVEL_6_0,
   MM_H265_LEVEL_6_1,
   MM_H265_LEVEL_6_2,
} mmH265Level_e;
   
#ifdef __cplusplus
}
#endif

#endif
