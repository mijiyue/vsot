#ifndef _PFM_CONFIG_TIMEPLAN_H_
#define _PFM_CONFIG_TIMEPLAN_H_

#include "coreBaseDefs.h"
#include "uTimePlan.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TIMEPLAN_EXTRA_MAX_LEN      URL_LEN_MAX
#define TIMEPLAN_NAME_MAX_LEN      64
#define TIMEPLAN_PREFIX_LINE       "line"
#define TIMEPLAN_PREFIX_NUMBER     "number"
#define TIMEPLAN_PREFIX_CFG        "cfg"
#define TIMEPLAN_PREFIX_RING_PATH  "path"
#define TIMEPLAN_PREFIX_RING_NAME  "name"
#define TIMEPLAN_PREFIX_RING_TIMES "times"
#define TIMEPLAN_PREFIX_RELAY      "relay"


/* timePlan执行的操作类型 */
typedef enum
{
    PFM_TIMEPLAN_AUTO_REBOOT  =1,   /* 自动重启 */
    PFM_TIMEPLAN_AUTO_UPGRADE,      /* 自动升级 */
    PFM_TIMEPLAN_AUTO_AFWD,         /* 自动前转 */
    PFM_TIMEPLAN_AUTO_ECHO_TEST,
    PFM_TIMEPLAN_AUTO_AUDIO = 6,
    PFM_TIMEPLAN_AUTO_CONFIG,
    PFM_TIMEPLAN_AUTO_OPEN_DOOR = 9,
    PFM_TIMEPLAN_TYPE_MAX,
}pfmTimePlanType_e;

typedef enum
{
    PFM_TIMEPLAN_PLAY_LOCAL,
    PFM_TIMEPLAN_PLAY_MCAST,
    PFM_TIMEPLAN_PLAY_LOCAL_AND_MCAST,
}pfmTimePlanPlayType_e;

typedef struct
{
    pfmTimePlanType_e planType;         /* 操作类型 */       
    timePlanRepeatType_e repeatType;    /* 周期类型 */
    char *repeatDate;                   /* 具体的几号/星期几,支持多选 */
    char *effectiveLife;                /**< @brief 有效日期 */
    char *startTime;                    /* 开始的时分 */
    char *endTime;                      /* 结束的时分 */
    char *oldExtra;                     /* 其他的配置: 旧格式：采用分隔符的方式 */
    char *extra;                        /* 与extra等价，采用新格式：name=value；name=value */
    bool_t startNowInTime;              /* 如果当前时间正好在时间段内，是否立即执行开始函数 */
    char *status;                       /* 记录在某次时间段内，执行情况 */
    int32_t uniqueId;                   /* 标记这个配置的唯一id */
    char *name;                         /* 给本条timePlan命名 */
    char *backup;                       /* 保存需要备份的信息 */
    pfmTimePlanPlayType_e playType;     /**< @brief 组播播放模式*/
    char *codec;                        /**< @brief 组播编码*/
    char *mcastAddr;                    /**< @brief 组播地址 ip:port*/
}pfmTimePlanConfig_t;

/**
 * @brief 时间管理暂停配置
 */
typedef struct
{
    char *name;         /* 给本条timePlanPause命名 */
    char *startTime;    /* 暂停开始时间 */
    char *stopTime;     /* 暂停结束时间 */
    uint32_t pauseId;   /* 唯一ID */
}pfmTimePlanPauseConfig_t;


/**
 * @ brief 根据索引值获取配置信息
 * @ index 索引(从0开始)
 * @ return 获取到的配置
 */
pfmTimePlanConfig_t *pfmTimePlanConfigInfoGetByIndex(int32_t index);

/**
 * @ brief 根据索引值获取配置信息
 * @ index 索引(从0开始)
 * @ return 获取到的配置
 */
pfmTimePlanConfig_t *pfmTimePlanPauseConfigInfoGetByIndex(int32_t index);

/**
 * @ brief 设置timeplan的状态
 * @ uniqueId id
 * @ status 状态值
 * @ return 获取到的配置
 */
void pfmTimePlanConfigStateSet(int32_t uniqueId, char *status);

int32_t pfmTimePlanConfigTotalNumberGetCb();

/**
 * @ brief timePlan配置模块初始化
 */
void pfmTimePlanConfigModuleInit();

/**
 * @ brief timePlan配置模块取消初始化
 */
void pfmTimePlanConfigModuleUnInit();

void pfmTimePlanModuleLockCb();
void pfmTimePlanModuleUnlockCb();

#ifdef __cplusplus
}
#endif

#endif
