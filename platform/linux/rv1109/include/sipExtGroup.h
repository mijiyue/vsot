#ifndef H_SIP_EXT_GROUP
#define H_SIP_EXT_GROUP

#include "coreBaseTypes.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
    int32_t id;         /* 分组的唯一id */
    char *name;         /* 自定义分组名称 */
    char *number;       /* 自定义分组号码 */
    char *mcastIp;      /* 分组监听组播地址 */
    uint16_t port;      /* 分组组播监听端口 */
    int32_t priority;   /* 分组优先级 */
    int32_t shareAudio;
    int32_t shareVideo;
}extGroupInfo_t;

void sipExtGroupInit(int32_t groupNum);

void sipExtGroupUninit();

extGroupInfo_t *sipExtGroupInfoMalloc();

void sipExtGroupInfoFree(extGroupInfo_t *extGroup);

status_t sipExtGroupDel(int32_t id);

status_t sipExtGroupModify(int32_t id, extGroupInfo_t *groupInfo);

int32_t sipExtGroupAdd(extGroupInfo_t *groupInfo);

extGroupInfo_t *sipExtGroupGetInfoById(int32_t id);

extGroupInfo_t *sipExtGroupGetInfoByNumber(const char *number);

extGroupInfo_t *sipExtGroupGetInfoByMcast(char *addr, unsigned short port);

extGroupInfo_t *sipExtGroupGetInfoByPriority(int32_t priority);

status_t sipExtGroupGetNameById(int32_t id, char *buf, int32_t size);

/**
 * @brief 根据分组名字查找分组在数据库中存储的检索id
 * @param groupName 分组名字
 * @return -1:出错; >=0:分组在数据库中存储的检索ID
 */
int32_t sipExtGroupGetIdByName(char *groupName);

int32_t sipExtGroupGetIdList(ulist_t *idList);

int32_t sipExtGroupGetMaxNum();

int32_t sipExtGroupGetPriorityNum();

int32_t sipExtGroupGetTotal();

bool_t sipExtGroupCheckIdValidation(int32_t id);

int32_t sipExtGroupGetAvailablePriorityList(ulist_t *priorityList);

#ifdef __cplusplus
}
#endif

#endif
