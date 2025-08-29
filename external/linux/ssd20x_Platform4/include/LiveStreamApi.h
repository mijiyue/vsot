#ifndef _LIVE_STREAM_H264_API_H
#define _LIVE_STREAM_H264_API_H

#ifdef __cplusplus
extern "C"
{
#endif
/**
 * @brief 开始捕获
 */
typedef int32_t (*liveStreamCaptureStartCb)(int streamId, int *fps);

/**
 * @brief 停止捕获
 */
typedef int32_t (*liveStreamCaptureStopCb)(int streamId);

/**
 * @brief 获取一帧数据
 */
typedef int32_t (*liveStreamGetNextFrameCb)(unsigned char *addr, int max, int fNeedIFrame, unsigned int *len, int streamId);

/**
 * @brief 获取偏移量
 */
typedef int32_t (*liveStreamGetOffsetCb)(int streamId);

/**
 * @brief 获取用户名密码
 */
typedef int32_t (*liveStreamGetUsrAndPwdCb)(int index, char *usr, int usrLen, char *pwd, int pwdLen);

/**
 * @brief 获取管理员账户的数量
 */
typedef int32_t (*liveStreamGetAccountNumCb)();

/**
 * @brief 获取 Rtsp Client Work Mode
 */
typedef int32_t (*liveStreamGetRtspClientWorkModeCb)();

typedef struct
{
    liveStreamCaptureStartCb startStream;
    liveStreamCaptureStopCb stopStream;
    liveStreamGetNextFrameCb getNextFrame;
    liveStreamGetOffsetCb getOffset;
    liveStreamGetUsrAndPwdCb getUsrAndPwd;
    liveStreamGetAccountNumCb getAccountNum;
}liveStreamParam_t;

typedef struct
{
    liveStreamGetRtspClientWorkModeCb getRtspClientWorkMode;
}liveStreamClientParam_t;

void liveStreamCallBackRegister(liveStreamParam_t *param);
void liveStreamClientCallBackRegister(liveStreamClientParam_t *param);

#ifdef __cplusplus
}
#endif

#endif


