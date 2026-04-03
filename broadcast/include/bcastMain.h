#ifndef _BROADCAST_MAIN_H_
#define _BROADCAST_MAIN_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "coreKeyDefs.h"
#include "cfmApi.h"
#include "pfmTimePlan.h"
#include "mtHttp.h"
#include "bcastConfig.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define BCAST_HTTP_API           "/cgi-bin/broadcast"

#define BCAST_RECORD_PATH  "/tmp"

/**
 * @brief 广播来源
 */
typedef enum
{
    BCAST_SOURCE_SIP,
    BCAST_SOURCE_SHEDULE,
    BCAST_SOURCE_COMMOND,
    BCAST_SOURCE_LINEIN,
    BCAST_SOURCE_KEY,
    BCAST_SOURCE_MAX,
}bcastSourceType_e;

/**
 * @brief 播放类型
 */
typedef enum
{
    BCAST_PLAY_FILE_LOCAL = 0,
    BCAST_PLAY_FILE_REMOTE,
    BCAST_PLAY_FILE_BOTH,
}bcastPlayType_e;


/**
 * @brief 广播来源
 */
typedef enum
{
    BCAST_MEDIA_START = 0,
    BCAST_MEDIA_PAUSE,
    BCAST_MEDIA_STOP,
}bcastMediaCtrl_e;

/**
 * @brief 收到的事件类型
 */
typedef enum
{
    BCAST_EVENT_DTMF = 0,
    BCAST_EVENT_CALL,
    BCAST_EVENT_ACTIVE_URI,
    BCAST_EVENT_MEDIA,
    BCAST_EVENT_NOTIFY,
    BCAST_EVENT_TIMEOUT,
    BCAST_EVENT_KEY,
}bcastEventType_e;

/**
 * @brief 收到媒体事件
 */
typedef struct
{
    bcastSourceType_e source;  /**< 源 */
    bcastSourceType_e ctrlSource; /**< 控制源，linein控制模式时使用 */
    bool_t start;              /**< 开始还是结束 */
    int32_t listIndex;         /**< 相对应列表索引 1开始*/
    char recordPath[FILE_PATH_LEN_MAX]; /**< 保存录音文件路径*/
}bcastMediaEvent_t;

/**
 * @brief 收到DTMF事件
 */
typedef struct
{
    char dtmf;            /**< 收到的DTMF 1-9,#,* */
    int32_t chan;         /**< 与DTMF对应的通话chan*/
    char number[E164_LEN_MAX];     /**< 与DTMF对应的通话号码*/
}bcastDtmfEvent_t;

/**
 * @brief callChanged事件信息
 */
typedef struct
{
    int32_t chan;
    cfmCallState_e state;
}bcastCallEvent_t;

/**
 * @brief pfm 通知事件
 */
typedef struct
{
    int32_t streamId;
    char ringPath[FILE_PATH_LEN_MAX];
}bcastNotifyEvent_t;


/**
 * @brief active uri 通知事件
 */
typedef struct
{
    char queryString[URL_LEN_MAX];
}bcastActiveUriEvent_t;

/**
 * @brief 收到按键事件
 */
typedef struct
{
    vCoreKey_e keyType;
    vCoreKeyStatus_e status;
}bcastKeyEvent_t;


typedef struct
{
    bcastEventType_e event;   /*收到的事件类型*/
    void *param;              /*根据event 类型传入不同的结构*/
}bcastMsgInfo_t;

/**
 * @brief 广播状态
 */
typedef enum
{
    BCAST_STATUS_NORMAL,
    BCAST_STATUS_CALL_PAUSE,
}bcastStatus_e;

/**
 * @brief 播放状态
 */
typedef enum
{
    BCAST_PLAYING = 0,
    BCAST_PLAY_PAUSE,
    BCAST_PLAY_LOCAL_PAUSE,
    BCAST_PLAY_STOP,
}bcastPlayStatus_e;

/**
 * @brief 提示音播放状态
 */
typedef enum
{
    PROMPT_PLAY_NONE = 0,
    PROMPT_PLAYING,
    PROMPT_PLAY_COMPLETE,
}promptPlayStatus_e;


/**
 * @brief 广播模块运行信息
 */
typedef struct
{
    bcastPlayStatus_e status;           /**< 当前播放状态 */
    bcastSourceType_e source;           /**< 当前播放的来源 */
    int32_t listIndex;                  /**< 当前播放的列表索引 1开始*/
    promptPlayStatus_e playPrompt;      /**< 播放提示音状态*/
    int32_t streamId;                   /**< 当前播放的媒体索引 */  
    int32_t localPort;                  /**< 播放本地使用的端口 */ 
    int32_t remotePort;                 /**< 播放远端远端端口 */ 
    char promptTone[FILE_NAME_LEN_MAX]; /**< 提示音 */
    char recordPath[FILE_PATH_LEN_MAX]; /**< 录音文件 */
    bcastPlayType_e playType;           /**< 播放类型 */
    bcastDestConf_t destInfo;           /**< 分区数据 */
    ulist_t *fileList;                  /**< 播放文件列表 */
    int32_t curPlayIndex;               /**< 当前播放的索引 0开始*/
    bcastPlayMode_e playMode;           /**< 播放模式 */
    int32_t timeValue;                  /**< 播放次数或时长的值 */
    int32_t playTimes;                  /**< 已播放次数 */
    int32_t timerId;                    /**< 定时器索引 */
}bcastPlayInfo_t;

/**
 * @brief 广播模块运行信息
 */
typedef struct
{
    bcastStatus_e status;         /**< 状态 */
    int32_t chan;
    cfmCallState_e callState; 
    ulist_t *playList;
}bcastContextInfo_t;

/**
 * 广播请求接口
 *@param source 请求源
 *@param ctrlSource 控制源
 *@param start 开始还是结束
 *@param listIndex 源对应的参数列表索引
 *@param 录音文件路径
 *@return OK/ERROR
 */
status_t bcastMediaAction(bcastSourceType_e source, bcastSourceType_e ctrlSource, bool_t start, int32_t listIndex, char *recordPath);

bool_t bcastPlayRingStateGet(bcastSourceType_e source,int32_t listIndex);

status_t bcastRemoteDtmfReceivedCb(int32_t chan, vCoreKey_e dtmf);


#ifdef __cplusplus
}
#endif

#endif

