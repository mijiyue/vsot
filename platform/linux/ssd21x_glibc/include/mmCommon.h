#ifndef _MM_COMMON_H_
#define _MM_COMMON_H_

#include "coreBaseTypes.h"
#include "mmDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

status_t mmFmtpParseKeyValue(const char *fmtp, const char *key, char *buf, int32_t size);
status_t mmFmtpParseSpropParameterSets(const char *value, unsigned char **buf, int32_t *len);
status_t mmG723FmtpBitRateGet(char *fmtp, mmG723BitRate_e *bitRate);
status_t mmIlbcFmtpPayloadLenGet(char *fmtp, mmIlbcFrameLen_e *mode);
status_t mmG723FmtpAnnexaGet(char *fmtp, bool_t *annexaNeg);
status_t mmG729FmtpAnnexbGet(char *fmtp, bool_t *annexbNeg);
status_t mmAmrFmtpOctetAlignGet(char *fmtp, bool_t *octetAlign);
status_t mmAmrFmtpBitRateGet(char *fmtp, mmAmrBitRate_e *amrBitRate);
status_t mmAmrwbFmtpBitRateGet(char *fmtp, mmAmrwbBitRate_e *amrBitRate);
status_t mmH264FmtpBitRateGet(char *fmtp, mmVideoBitRate_e *bitRate);
status_t mmH263FmtpBitRateGet(char *fmtp, mmVideoBitRate_e *bitRate);

mmH264Level_e mmH264LevelValueToMmLevel(int32_t value);
int32_t mmH264MmLevelToLevelValue(mmH264Level_e level);

mmH264Level_e mmGetH264LevelByVideoResolution(mmVideoResolution_e resolution);
mmVideoResolution_e mmGetVideoResolutionByH264Level(mmH264Level_e h264Level);
status_t mmH264ParamParseFromFmtp(mmCodecH264_t *h264, const char *fmtp);
void mmH264ParamCopy(mmCodecH264_t *dst, mmCodecH264_t *src);
void mmH264ParamResourceRls(mmCodecH264_t *h264);

mmH265Level_e mmH265LevelValueToMmLevel(int32_t value);
int32_t mmH265MmLevelToLevelValue(mmH264Level_e level);
int32_t mmH265LevelMaxBitRateGet(mmH265Level_e level);
mmH265Level_e mmGetH265LevelByVideoResolution(mmVideoResolution_e resolution);
mmVideoResolution_e mmGetVideoResolutionByH265Level(mmH265Level_e h265Level);

void mmConvertResolutionToVsize(mmVideoResolution_e resolution, mmVideoSize_t* vsize);
char *mmConvertRosolutionToString(mmVideoResolution_e resolution);

/**
 * @brief 获取编码的时钟频率
 * @param codec mm定义的codec
 * @return 编码时钟频率
 */
int32_t mmGetCodecClockRate(mmCodec_e codec);

/**
 * @brief 根据codec的名字查找对应的mm codec
 * @param codecName 字符形式的codec名字，例如:PCMU
 * @return mm定义codec
 */
mmCodec_e mmConvertString2Codec(char *codecName);

/**
 * @brief 通过Codec枚举值，获取该codec的mime描述
 * @param codec 本模块定义的codec的枚举值ID
 * @return 成功返回对应的名称，失败返回NULL
 */
char *mmCodecToString(mmCodec_e codec);

/**
 * @brief 将视频大小转换成分辨率
 * @param vsize mm定义的视频大小参数
 * @return 返回对应mm定义的分辨率
 */
mmVideoResolution_e mmConvertVsizeToResolution(mmVideoSize_t *vsize);

/**
 * @brief 通过video的size，获取分辨率的名称
 * @param width 视频图像的宽
 * @param height 视频图像的高
 * @return 成功返回对应的名称，失败返回NULL
 */
char *mmVideoSizeToResolutionString(int32_t width, int32_t height);


mmPayloadType_t *mmPayloadTypeGetByCodec(mmCodec_e codec);

/**
 * @brief 用于生成srtp的明文的秘钥
 * @param octKey 用于存放秘钥的buffer，要大于等于MM_SRTP_KEY_LEN_MAX
 * @param octKeyLen 用于存放生成的秘钥的长度
 * @return 成功返回OK,失败返回ERROR
 */
status_t mmSrtpKeyGenerate(uint8_t *octKey, int32_t *octKeyLen);

void mmCodecH265ParamResouceRls(mmCodecH265_t *h265Param);
void mmCodecH265ParamCopy(mmCodecH265_t *dst, mmCodecH265_t *src);
mmCodec_e mmMimeToCodec(char *mime);
status_t mmH265ParamParseFromFmtp(mmCodecH265_t *h265, const char *fmtp);

#ifdef __cplusplus
}
#endif

#endif

