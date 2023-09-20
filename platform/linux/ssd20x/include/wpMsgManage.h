/**
 * @file wpMsgManage.h
 * @author hutieshun
 * @brief 用于维护任务处理列表
 * @version 0.1
 * @date 2023-01-05
 * 
 * @copyright Copyright (c) 2023
 * 
 */

#ifndef _WP_MSG_MANAGE_H_
#define _WP_MSG_MANAGE_H_


#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "coreKeyDefs.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    WP_EVENT_KEY = 0,               /* 配对/功能执行 */
    WP_EVENT_CALL_FINISHED,         /* 通话完成 */
    WP_EVENT_AUDIO_PLAY_STOPPED,    /* 音频播放完成 */
    WP_EVENT_EXIT,                  /* 退出消息处理 */
    WP_EVENT_MATCH_CLOSED,                 /* 10s自动关闭配对模式推送此消息，若index对于的配置项的配对状态为配对中,将配index对应的配置项的配对状态由配对中改为未配对 */
}wpEventType_e;

typedef struct 
{
    wpEventType_e type;                 /* 按键/任务消息类型  */
    union 
    {
        char *addrId; 
        int32_t chan; 
        int32_t playerId;
        int32_t index;                  /* WP_EVENT_MATCHMODE_TIMER_CLOSE触发时,当时所对应的配置项index */
    }data;
}wpMsg_t;

/**
 * @brief wpMsglsit的相关初始化
 * 
 * @return status_t 
 */
status_t wpMsgManageInit();

/**
 * @brief wpMsglsit相关的反初始化
 * 
 * @return status_t 
 */
status_t wpMsgManageUninit();

/**
 * @brief 发送通话结束消息到msg处理中
 */
void wpCallMsgSend(int32_t callChan);

/**
 * @brief 发送音频播放结束的消息到msg处理中
 */
void wpAudioMsgSend(int32_t playerId);

/**
 * @brief 当触发自动关闭配对状态定时器回调时推送此消息
 * 
 */
void wpMatchClosedMsgSend();

/**
 * @brief 发送Msg到wp
 * 
 * @param addrId   对应无线按键的addrId
 * @param event    推送的事件 
 * @return status_t OK/ERROR
 */
status_t wpMsgSend(char *addrId, vCoreKeyStatus_e event);

#ifdef __cplusplus
}
#endif



#endif