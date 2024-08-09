#ifndef H_HOTSPOT_ADAPTOR
#define H_HOTSPOT_ADAPTOR

#include "coreBaseTypes.h"
#include "cfmApi.h"
#include "ulist.h"
#ifdef __cplusplus
extern "C"
{
#endif

typedef int32_t hsaMusicMcastId_t;

typedef enum
{
    HSA_MUSIC_PLAY_SUCCESS = 0,
    HSA_MUSIC_PLAY_FAILED,
}hsaMusicPlayResult_e;

/* @brief 音乐广播当前播放的文件结束时的播放结果 */
typedef struct
{
    hsaMusicMcastId_t id;   /* 播放结束的音乐广播ID */
    hsaMusicPlayResult_e result;    /* 音乐广播当前音乐播放的结果 */
}hsaMusicFileFinished_t;

/* @brief 应用注册到hsa模块关于音乐广播文件播放结束的回调函数 */
typedef void (*hsaMusicMcastFileFinishedFuncPtr)(hsaMusicFileFinished_t *result);

/**
 * @brief 初始化热点适配模块
 * @return 无
 */
void hotspotAdaptorInit();

/**
 * @brief 释放热点适配模块资源
 * @return 无
 */
void hotspotAdaptorUninit();

/**
 * @brief 对特定分机进行组播呼叫，话机会创建一个组播通话
 * @param extIdList 分机列表，成员为分机ID
 * @param priority 组播优先级
 * @param mediaType 语音视频通话类型
 * @param audioCodec 语音编码
 * @param videoCodec 视频编码
 * @param volume 音量
 * @return -1:失败; >=0:成功，表示创建的通话chan
 */
int32_t hsaCallMcastWithExtList(ulist_t *extIdList, int32_t priority, cfmCallMediaType_e mediaType, mmCodec_e audioCodec, mmCodec_e videoCodec, int32_t volume);

/**
 * @brief 对特定分机播放音频文件，可以指定是否本地也同步播放；需要调用者维护返回值，不需要播放时调用接口停止播放
 * @param extIdList 分机列表，成员为分机ID
 * @param musicFile 播放的音乐文件；完整路径
 * @param playToLocal 是否同步本地播放
 * @param playLocalDevice 本地播放时，播放所使用的设备
 * @param priority 组播优先级
 * @param volume 音量
 * @return -1:失败; >=0:成功，表示创建的播放资源唯一ID
 */
hsaMusicMcastId_t hsaMusicMcastWithExtList(ulist_t *extIdList, const char *musicFile, bool_t playToLocal, cfmAudioDev_e playLocalDevice, int32_t priority, mmCodec_e codec, int32_t volume);

/**
 * @brief 设置指定的音乐播放实例是否同步本地播放音乐
 * @param id 播放音乐文件返回的播放资源唯一ID
 * @param playToLocal 是否同步本地播放
 * @param playLocalDevice 本地播放时，播放所使用的设备
 * @return -1:失败; >=0:成功，表示创建的播放资源唯一ID
 */
status_t hsaMusicMcastSetPlayToLocal(hsaMusicMcastId_t id, bool_t playToLocal, cfmAudioDev_e playLocalDevice);

/**
 * @brief 更新指定的音乐播放实例播放的音乐
 * @param id 播放音乐文件返回的播放资源唯一ID
 * @param musicFile 更新后的音乐文件完整路径
 * @return ERROR/OK
 */
status_t hsaMusicMcastUpdateFile(hsaMusicMcastId_t id, const char *musicFile);

/**
 * @brief 停止指定的音乐文件播放
 * @param id 播放音乐文件返回的播放资源唯一ID
 * @return OK/ERROR
 */
status_t hsaStopMusicMcast(hsaMusicMcastId_t id);

/**
 * @brief 音乐广播播放的音乐文件播放结束后的应用回调通知函数注册接口；各应用根据需要注册回调函数到hsa模块
          !!!注意：回调函数内禁止阻塞情况
 * @param cb 应用提供的回调函数指针; 当文件播放结束时会通过回调通知应用
 * @return OK/ERROR
 */
status_t hsaMusicMcastFileFinishCbRegister(hsaMusicMcastFileFinishedFuncPtr cb);

/**
 * @brief 应用取消注册音乐广播播放结束通知的回调函数
 * @param cb 应用注册到hsa的回调函数指针
 * @return OK/ERROR
 */
status_t hsaMusicMcastFileFinishCbUnregister(hsaMusicMcastFileFinishedFuncPtr cb);

/**
 * @brief 结束指定分机上和特定号码的通话
 * @param extId 分机ID
 * @param line 通话所用线路（外线值）
 * @param remoteNum 和分机通话的远端号码
 * @return OK/ERROR
 */
void hsaCloseExtCall(int32_t extId, int32_t line, const char *remoteNum);

/**
 * @brief 设置通话组播音量
 * @param chan 通话chan
 * @param volume 音量
 * @return OK/ERROR
 */
status_t hsaCallMcastSetVolume(int32_t chan, int32_t volume);

/**
 * @brief 设置音乐组播音量
 * @param chan 通话chan
 * @param volume 音量
 * @return OK/ERROR
 */
status_t hsaMusicMcastSetVolume(hsaMusicMcastId_t id, int32_t volume);


/**
 * @brief 设置是否启用热点的分机通话记录保存功能
 * @param enable TRUE（开启）/FALSE（关闭）
 * @return OK/ERROR
 */
status_t hsaSetEnableCallLogRecord(bool_t enable);

#ifdef __cplusplus
}
#endif

#endif
