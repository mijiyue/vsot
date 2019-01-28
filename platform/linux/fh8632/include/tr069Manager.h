#ifndef _TR069_MANAGER_H
#define _TR069_MANAGER_H

#include <time.h>
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "tr069Api.h"

#define TR069_AUTH_INPUT_TIMER      60*1000 /*ms*/

#define TR069_MSG_EVENT    "TR069_MSG_EVENT"
#define TR069_AUTH_INPUT_EVENT  "TR069_AUTH_INPUT_EVENT"

typedef struct 
{
    char user[USERNAME_LEN_MAX];
    char password[PASSWORD_LEN_MAX];
}tr069AuthInputInfo_t;

typedef struct
{
    tr069MsgType_e type;    /* tr069的消息类型 */
    int code;               /* 特定消息携带的acs返回的特定码，例如8801、8805，电信可能会用到 */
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
 * @brief 获取TR069记录的消息总数量
 * @return 总的消息个数
 */
int tr069GetMsgTotal();


/**
 * @brief 获取TR069记录的最后一个消息
 * @return TR069消息结构体，里面记录了消息的具体信息
 */
tr069Msg_t *tr069GetTheLastMsg();


/**
 * @brief 获取TR069记录中指定的消息信息
 * @param index 指定消息在记录中的顺序，0~N
 * @return TR069消息结构体，里面记录了消息的具体信息
 */
tr069Msg_t *tr069GetMsgByIndex(int index);


/**
 * @brief TR069启动接口，负责TR069配置和任务的初始化和启动工作
 * @return 无
 */
void tr069ManagerInit();


#endif

