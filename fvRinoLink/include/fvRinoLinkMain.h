#ifndef _FANVIL_RINO_LINK_MAIN_H_
#define _FANVIL_RINO_LINK_MAIN_H_

#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "RinoLink_API.h"
#include "mqttApi.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

typedef struct
{
    char channelName[64];
    char remoteNumber[16];
    int32_t uid;
    bool_t rejoin;
    int32_t connectId;
    mqttChannelNameType_e type;
}fvRinoLinkTokenGetInfo_t;

typedef struct
{
    fvRinoLinkTokenGetInfo_t tokenGetInfo;
    int32_t timeout;
    char tokenStr[MAX_TOKEN_LENGTH];
}fvRinoLinkTokenAckInfo_t;

typedef struct
{
    Agora_RTCToken tokenInfo;
    char remoteNum[16];
}fvRinoLinkJoinInfo_t;

typedef struct
{
    char channelName[MAX_CHANNEL_NAME_LENGTH];
}fvRinoLinkLeaveInfo_t;

/**
 * @brief fvRinoLink任务收到的事件类型
 */
typedef enum
{
    FV_RINO_LINK_EVENT_JOIN_CHANNEL = 0,
    FV_RINO_LINK_EVENT_LEAVE_CHANNEL,
}fvRinoLinkEventType_e;

/**
 * @brief fvRinoLink任务接收事件的参数定义 
 */
typedef struct
{
    fvRinoLinkEventType_e event;   /*fvRinoLink任务收到的事件类型*/

    union
    {
        fvRinoLinkJoinInfo_t *joinInfo;
        fvRinoLinkLeaveInfo_t *leaveInfo;
    }u;
    
}fvRinoLinkMsgInfo_t;

/**
* @brief 获取rino状态来通知sip是否注册成功
* @param 
* @return 注册状态
*/
mqttSipRegisterType_e fvRinoLinkSipRegGet();

/**
* @brief 获取号码对应的通道名称
* @param 远端号码
* @return 通道名称
*/
char * fvRinoLinkChannelNameGet(char *remoteNum);

/**
* @brief 获取声网ID
* @param 
* @return 声网ID
*/
int32_t fvRinoLinkAidGet();

/**
* @brief 声网ID设置
* @param 声网ID
* @return OK or ERROR
*/
status_t fvRinoLinkUidSet(int32_t uid);

/**
* @brief 声网token设置
* @param mqtt返回的声网信息
* @return OK or ERROR
*/
status_t fvRinoLinkTokenSet(fvRinoLinkTokenAckInfo_t *recvTokenInfo);

/**
* @brief 做主叫时通道名称和远端号码绑定
* @param 远端号码
* @return OK or ERROR
*/
status_t fvRinoLinkChannelUseUnbound(char *remoteNum);

/**
* @brief 做被叫时通道名称和远端号码绑定
* @param 1.远端号码 2.远端传过来的通道名称 3.是否是监控
* @return OK or ERROR
*/
status_t fvRinoLinkChannelBound(char *remoteNum,char *channelName,bool_t monitor);

/**
* @brief 当前号码是否已经绑定通道名称
* @param 远端号码
* @return TRUE or FALSE
*/
bool_t fvRinoLinkChannelHaveCheck(char *remoteNum);

/**
* @brief 当前号码是否已经绑定通道名称(在通话链表)
* @param 远端号码
* @return TRUE or FALSE
*/
bool_t fvRinoLinkCallChannelHaveCheck(char *remoteNum);

/**
* @brief 收到183
* @param 远端号码
* @return OK or ERROR
*/
status_t fvRinoLinkRecvSipPreview(char *remoteNum);

/**
* @brief 犀云SDK启动
* @param 1.三元组信息 2.犀云服务器地址 
* @return OK or ERROR
*/
status_t fvRinoLinkStart(Rinolink_SnParam_t *pstSNParamInfo,char *rinoMqrrUrl);

/**
* @brief fvRinoLink模块初始化
* @param  
* @return OK or ERROR
*/
status_t fvRinoLinkMoudleInit();

/**
* @brief fvRinoLink模块反初始化
* @param  
* @return OK or ERROR
*/
status_t fvRinoLinkMoudleUninit();

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif
