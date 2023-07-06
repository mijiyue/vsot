#ifndef _TR069_MANAGER_H
#define _TR069_MANAGER_H

#include <time.h>
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "tr069Api.h"

#define TR069_AUTH_INPUT_TIMER 60

#define TR069_MSG_EVENT    "TR069_MSG_EVENT"

typedef struct
{
    tr069MsgType_e type;    /* tr069的消息类型 */
    int code;               /* 特定消息携带的acs返回的特定码，例如8801、8805，电信可能会用到 */
    uint32_t msgId;
}tr069Msg_t;


typedef struct 
{
    char *fileType;
    char *url;
    char *user;
    char *password;
    char *fileName;
}tr069DownloadInfo_t;

/**
 * @brief 获取eSight下载重启flag
 * @return TRUE/FALSE
 */
bool_t tr069EsightDownloadRebootFlagGet(void);

/**
 * @brief 设置eSight下载重启flag
 * @param flag 下载是否重启
 */
void tr069EsightDownloadRebootFlagSet(bool_t flag);

/**
 * @brief 获取TR069最新消息的ID
 * @return 消息ID，0表示无效
 */
uint32_t tr069GetFirstMsgId(void);

/**
 * @brief 通过ID获取TR069消息
 * @param msgId 消息ID
 * @param offset 消息ID偏移量
 * @return tr069消息，NULL表示信息不存在，获取后需自行释放
 */
tr069Msg_t *tr069MsgGetById(uint32_t msgId, int32_t offset);

/**
 * @brief TR069启动接口，负责TR069配置和任务的初始化和启动工作
 * @return 无
 */
void tr069ManagerInit();

int32_t tr069VcoreIsInit(void);
void tr069ReconnectStop(void);

#endif

