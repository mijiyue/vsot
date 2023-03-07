/**
 * @file  audioPlayer.h
 * @brief 
 *
 * 实现播放音频文件的功能
 *
 */
#ifndef __AUDIOPLAYER_H__
#define __AUDIOPLAYER_H__

#include "coreBaseTypes.h"
#include "ulist.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define AUDIO_PLAYER_EVENT_NAME "AUDIO_PLAYER_EVENT_NAME"

/* 播放器状态 */
typedef enum
{
    AUDIOPLAYER_STATE_STOPPED = 0,
    AUDIOPLAYER_STATE_PLAYING,
}audioPlayerState_e;

/* 播放模式 */
typedef enum
{
    AUDIOPLAYER_MODE_INVALID = -1,
    AUDIOPLAYER_MODE_CYCLE = 0,             /*播放链表循环播放*/
    AUDIOPLAYER_MODE_MAX,
}audioPlayerMode_e;

/* 播放操作类型 */
typedef enum
{
    AUDIOPLAYER_ACTION_PLAY_LAST = 0,
    AUDIOPLAYER_ACTION_PLAY_CURRENT,
    AUDIOPLAYER_ACTION_PLAY_NEXT,
}audioPlayerAction_e;

typedef struct
{
    audioPlayerState_e state;
    int32_t audioPlayerId;
}audioPlayerEventInfo_t;

/**
 * @brief  设置播放列表和播放模式
 * @param  playList  播放列表（文件的完整路径）
 * @param  mode      播放模式
 * @param  reason    播放原因
 * @param  times     播放循环次数,0:无限循环,大于0:循环指定次数,小于0非法
 * @return audioPlayerId 
 */
int32_t audioPlayerCreate(ulist_t *playList, audioPlayerMode_e mode, cfmRingReason_e reason, int32_t times);

/**
 * @brief  释放音频播放器
 */
void audioPlayerRelease();

/**
 * @brief  播放音频
 * @param  action  播放操作类型
 * @return OK/ERROR
 */
status_t audioPlayerPlay(audioPlayerAction_e action);

/**
 * @brief  停止播放音频
 * @return OK/ERROR
 */
status_t audioPlayerStop();

/**
 * @brief  音频播放器状态获取
 * @return 播放器状态
 */
audioPlayerState_e audioPlayerStateGet();

/**
 * @brief  播放模式设置
 * @param  mode  播放模式
 * @return OK/ERROR
 */
status_t audioPlayerModeSet(audioPlayerMode_e mode);

void audioPlayerInit();
void audioPlayerUninit();


#ifdef __cplusplus
}
#endif
#endif

