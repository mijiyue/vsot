#ifndef H_HOTSPOT_ADAPTOR
#define H_HOTSPOT_ADAPTOR

#include "coreBaseTypes.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef int32_t hsaMusicMcastId_t;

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
 * @return -1:失败; >=0:成功，表示创建的通话chan
 */
int32_t hsaCallMcastWithExtList(ulist_t *extIdList);

/**
 * @brief 对特定分机播放音频文件，可以指定是否本地也同步播放；需要调用者维护返回值，不需要播放时调用接口停止播放
 * @param extIdList 分机列表，成员为分机ID
 * @param musicFile 播放的音乐文件；完整路径
 * @param playToLocal 是否同步本地播放
 * @param playLocalDevice 本地播放时，播放所使用的设备
 * @return -1:失败; >=0:成功，表示创建的播放资源唯一ID
 */
hsaMusicMcastId_t hsaMusicMcastWithExtList(ulist_t *extIdList, const char *musicFile, bool_t playToLocal, cfmAudioDev_e playLocalDevice);

/**
 * @brief 设置指定的音乐播放实例是否同步本地播放音乐
 * @param id 播放音乐文件返回的播放资源唯一ID
 * @param playToLocal 是否同步本地播放
 * @param playLocalDevice 本地播放时，播放所使用的设备
 * @return -1:失败; >=0:成功，表示创建的播放资源唯一ID
 */
status_t hsaMusicMcastSetPlayToLocal(hsaMusicMcastId_t id, bool_t playToLocal, cfmAudioDev_e playLocalDevice);

/**
 * @brief 停止指定的音乐文件播放
 * @param id 播放音乐文件返回的播放资源唯一ID
 * @return OK/ERROR
 */
status_t hsaStopMusicMcast(hsaMusicMcastId_t id);

/**
 * @brief 结束指定分机上和特定号码的通话
 * @param extId 分机ID
 * @param line 通话所用线路（外线值）
 * @param remoteNum 和分机通话的远端号码
 * @return OK/ERROR
 */
void hsaCloseExtCall(int32_t extId, int32_t line, const char *remoteNum);

#ifdef __cplusplus
}
#endif

#endif
