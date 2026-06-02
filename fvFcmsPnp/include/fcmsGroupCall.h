#ifndef _FCMS_GROUP_CALL_H
#define _FCMS_GROUP_CALL_H

#include "fcmsPnpApi.h"
#include "coreBaseDefs.h"
#include "ulist.h"
#include <pthread.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    int32_t id;
    char name[FCMS_GROUP_CALL_NAME_LEN];
    char rule[FCMS_GROUP_CALL_RULE_LEN];
    char parentRule[FCMS_GROUP_CALL_PARENT_RULE_LEN];
    fcmsGroupCallEntryType_e type;
    int32_t source;
    int32_t sipLine;
    /* 房间项为空；成员项保存独立拨号信息，rule 仍保存成员键值（当前为 mac）。 */
    char ip[FCMS_GROUP_CALL_IP_LEN];
    char sipNumber[FCMS_GROUP_CALL_SIP_NUMBER_LEN];
    char alias[FCMS_GROUP_CALL_ALIAS_LEN];
    int32_t contectId;
    char custom[FCMS_GROUP_CALL_CUSTOM_LEN];
} fcmsGroupCallEntry_t;

/**
 * @brief 云端 MQTT 群呼规则落库（action 取值与 pnpMqttListAction_e 一致：SET=0，DEL=1）
 */
status_t fcmsGroupCallRuleMqttApply(int32_t mqttListAction, ulist_t *ruleList);

/**
 * @brief 群呼模块初始化：创建数据互斥锁并执行首次本地联系人同步
 * @return OK/ERROR
 */
status_t fcmsGroupCallInit(void);

/**
 * @brief 群呼模块反初始化：销毁数据互斥锁
 * @return OK
 */
status_t fcmsGroupCallUninit(void);

/**
 * @brief 将系统通讯录中的本地联系人与分组关系同步到 fcmsGroupCall 表
 * @return OK/ERROR
 */
status_t fcmsGroupCallDbSync(void);

/**
 * @brief 按呼叫模式将云端群呼成员同步到系统通讯录（更新号码与 sipLine）
 * @param callMode 呼叫模式，取值见 pnpMqttCallMode_e
 * @return OK/ERROR
 */
status_t fcmsGroupCallMemberContactSyncByCallMode(int32_t callMode);
/**
 * @brief 局域网设备 IP 变更时，按 mac 更新群呼表中已有成员行的 ip
 */
status_t fcmsGroupCallLanDeviceIpSync(const char *mac, const char *ip);

extern char *gFcmsGroupCallLog;
extern pthread_mutex_t gFcmsGroupCallDataMutex;
extern bool_t gFcmsGroupCallMutexReady;

/**
 * @brief 获取当前时间毫秒值（基于 gettimeofday）
 * @return 自纪元起的毫秒数
 */
long long fcmsGroupCallTimeMsGet(void);

/**
 * @brief 名称含中文时生成拼音首字母 alias，与联系人表规则一致
 */
void fcmsGroupCallAliasBuildByName(const char *name, char *alias, int32_t aliasLen);

/**
 * @brief 判断群呼条目是否为房间下的成员子类型
 * @param info 群呼表条目
 * @return 室内机/门禁/联系人/手机 App 返回 TRUE，否则 FALSE
 */
bool_t fcmsGroupCallDbInfoIsChildType(fcmsGroupCallEntry_t *info);

#ifdef __cplusplus
}
#endif

#endif
