#ifndef _KEYWORD_CONFIG_H_
#define _KEYWORD_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define KEYWORD_TRIGGER_TYPE_MAX_LEN       16
#define KEYWORD_TRIGGER_ACTION_MAX_LEN     64

typedef struct
{
    int32_t smsEnable;           /* 是否启用短消息触发 */
    char *dsskeyName;            /* 触发 Dsskey */
    char *ringName;              /* 触发之后的报警铃声 */
    int32_t keywordDuration;     /* 报警铃声持续时长 */
}vSotKeywordTriggerAction_t;

/**
 * @brief 关键字触发列表配置
 */
typedef struct
{
    char *triggerTypes;    /* 触发类型 */
    char *triggerActions;  /* 触发行为 */
}vSotKeywordTriggerListConfig_t;

/**
 * @brief keyword config 初始化
 * @param void
 * @param OK/ERROR
 */
status_t keywordConfigModuleInit();

/**
 * @brief keyword config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t keywordConfigModuleUninit();

int32_t keywordTriggerListTotalNumberGet();

/*keyword配置的获取函数*/
bool_t keywordConfigEnableGet();
int32_t keywordConfigAlarmIntervalGet();
int32_t keywordConfigLevelGet();
char *keywordConfigTriggerTypeGet(int32_t index);
char *keywordConfigTriggerActionGet(int32_t index);

/**
 * @ brief 根据索引值获取配置信息
 * @ index 索引(从0开始)
 * @ return 获取到的配置
 */
vSotKeywordTriggerListConfig_t *keywordConfigInfoGetByIndex(int32_t index);

/**
 * @brief 删除关键字触发配置
 * @param Index 索引(从1开始)
 */
int32_t keywordConfigDeleteByIndex(int32_t Index);

#ifdef __cplusplus
}
#endif

#endif
