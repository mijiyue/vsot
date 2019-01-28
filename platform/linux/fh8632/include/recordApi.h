#ifndef HEADER_RECORD_API
#define HEADER_RECORD_API

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" 
{
#endif

typedef enum
{
    REC_MEDIA_AUDIO = 0,
    REC_MEDIA_VIDEO,
}recMedia_e;

/**
 * @brief 录音的状态定义
 */
typedef enum
{
    REC_STATE_IDLE = 0, /* 没有录音 */
    REC_STATE_RUNNING,  /* 正在录音 */
    REC_STATE_PAUSED,   /* 录音暂停 */
}recState_e;

typedef enum
{
    REC_PLAY_STATE_IDLE = 0, /* 没有播放录音 */
    REC_PLAY_STATE_RUNNING,  /* 正在播放 */
    REC_PLAY_STATE_PAUSED,   /* 播放暂停 */
}recPlayState_e;

/**
 * @brief 录音模块初始化接口
 * @param 无
 * @return OK/ERROR
 */
status_t recordModuleInit();

/**
 * @brief 录音模块卸载接口
 * @param 无
 * @return 无
 */
void recordModuleUninit();

/**
 * @brief 开始通话录音
 * @param chan 要录音的通话ID
 * @return OK/ERROR
 */
status_t recordStart(int32_t chan);

/**
 * @brief 暂停通话录音
 * @param chan 正在录音的通话ID
 * @return OK/ERROR
 */
status_t recordPause(int32_t chan);

/**
 * @brief 恢复通话录音
 * @param chan 暂停录音的通话ID
 * @return OK/ERROR
 */
status_t recordResume(int32_t chan);

/**
 * @brief 停止通话录音
 * @param chan 已经开始录音的通话ID
 * @return OK/ERROR
 */
status_t recordStop(int32_t chan);

/**
 * @brief 获取指定通话的录音状态
 * @param chan 已经开始录音的通话ID
 * @return REC_IDLE/REC_RUNNING/REC_PAUSE
 */
recState_e recordStateGet(int32_t chan);

/**
 * @brief 检查是否可以录语音/录视频
 * @param mediaType REC_AUDIO/REC_VIDEO
 * @return TRUE/FALSE
 */
bool_t recordAvailable(recMedia_e mediaType);

/**
 * @brief 开始播放录音
 * @param fileName 要播放的文件名，包含文件所在目录
 * @return 录音可播放时间(秒)
 */
int32_t recordPlayStart(const char *fileName);

/**
 * @brief 停止播放录音
 * @param 无
 * @return OK/ERROR
 */
status_t recordPlayStop();

/**
 * @brief 暂停播放录音
 * @param 无
 * @return OK/ERROR
 */
status_t recordPlayPause();

/**
 * @brief 恢复播放录音
 * @param 无
 * @return OK/ERROR
 */
status_t recordPlayResume();

/**
 * @brief 获取当前的播放状态
 * @param 无
 * @return IDLE/RUNNING/PAUSE
 */
recPlayState_e recordPlayStateGet();

/**
 * @brief 获取正在录音的文件名，带路径
 * @return 无
 */
void recordingFileNameGet(int32_t chan, char *pBuf, size_t bufLen);

#ifdef __cplusplus
}
#endif

#endif

