#ifndef _BROADCAST_CFG_H_
#define _BROADCAST_CFG_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C"
{
#endif
#define BCAST_DEST_NUMS_MAX         20
#define BACST_NAME_MAX_LEN          64
#define BACST_ADDR_MAX_LEN          64
#define BACST_RINGTYPE_MAX_LEN      512
#define BCAST_PATTERN_NUMS_MAX      20
#define BCAST_SIP_NUMS_MAX          20
#define BCAST_COMMAND_NUMS_MAX      20
#define BCAST_TIMEPLAN_NUMS_MAX     100
#define TIMEPLAN_REPEATDATE_STR_LEN 96
#define TIMEPLAN_TIEMSTR_LEN        16
#define TIMEPLAN_STATUS_LEN         64
#define TIMEPLAN_PAUSEDATE_STR_LEN  128
#define TIMEPLAN_COLOR_LEN          64
#define BCAST_RING_LIST_MAX         10
#define BCAST_KEY_NUMS_MAX          100

/**
 * @brief 广播来源
 */
typedef enum
{
    BCAST_DIR_REMOTE,
    BCAST_DIR_LOCAL,
    BCAST_DIR_BOTH,
}bcastDirection_e;


/**
  * @brief 广播的播放方式定义
*/
typedef enum
{
    BC_PLAY_MODE_TIMES = 0,    /* 播放次数方式 */
    BC_PLAY_MODE_DURATION = 1,   /* 铃声持续时间方式 */
    BC_PLAY_MODE_LEVEL = 2,   /* 持续播放方式 */
    BC_PLAY_MODE_MAX
}bcastPlayMode_e;

/*
 * @ brief 循环类型
 */
typedef enum
{
    BCAST_TIMEPLAN_REPAT_NONE,       /* 不循环 */
    BCAST_TIMEPLAN_REPAT_DAILY,      /* 每天 */
    BCAST_TIMEPLAN_REPAT_WEEKLY,     /* 每周 */
    BCAST_TIMEPLAN_REPAT_MONTHLY,    /* 每月 */

    BCAST_TIMEPLAN_REPAT_TYPE_MAX
}bcastTimePlanRepeatType_e;

/*
 * @ brief 优先级
 */
typedef enum {
    BC_PRI_SIP,
    BC_PRI_LINEIN,
    BC_PRI_TIMEPLAN,
    BC_PRI_COMMAND,
    BC_PRI_MAX,
}bcastPriority_e;

/*
 * @ brief linein 模式
 */
typedef enum {
    BC_LINEIN_DISABLE,
    BC_LINEIN_AUTO,
    BC_LINEIN_MANUAL,
}bcastLineinMode_e;


/*
 * @ brief 动作
 */
typedef enum {
    BC_ACTION_PLAY,
    BC_ACTION_STOP,
    BC_ACTION_LINEIN_ON,
    BC_ACTION_LINEIN_OFF,
    BC_ACTION_MCSAT,
    BC_ACTION_RECORD,
}bcastActionType_e;


/*
 * @ brief 按键触发方式
 */
typedef enum {
    BC_KEY_TRIGGER_LEVEL,   /* 按下触发 */
    BC_KEY_TRIGGER_EDGE,    /* 按下抬起触发 */
}bcastKeyTriggerMode_e;


typedef struct
{
    int32_t sipEnable;                    /* 是否启用sip转组播 */
    int32_t lineInMode;                   /* 是否启用line in 0:disable 1:auto     2:manual*/
    int32_t commandEnable;                /* 是否启用Command */
    int32_t timePlanEnable;               /* 是否启用时间调度 */
    int32_t timePlanPauseEnable;          /* 是否启用暂停时间管理 */
    int32_t lineinDirection;              /* Line-in的方向 0:remote 1:local    */
    int32_t lineinDestIndex;              /* 方向是remote 时分区选择         */
    char lineinPlayType[FILE_NAME_LEN_MAX];     /* 提示音 */
}bcastConf_t;

typedef struct
{
    char destName[BACST_NAME_MAX_LEN];    /* 组播名字 */
    char macstAddr[BACST_ADDR_MAX_LEN];   /* 组播地址 */
    int32_t port;                         /* 组播监听端口 */
    int32_t codec;                        /* 编码 */
}bcastDestConf_t;

typedef struct
{
    char PatternName[BACST_NAME_MAX_LEN];   /* 播放规则名字 */
    char ringType[BACST_RINGTYPE_MAX_LEN];       /* 铃声名字 */
}bcastPatternConf_t;

typedef struct
{
    int32_t Enable;                   /* 是否开启 */
    char number[E164_LEN_MAX];        /* 对端号码 */
    char DTMF[VALUE_LEN_MAX];         /* DTMF */
    int32_t destIndex;                /* 组播地址 */
    int32_t patternIndex;             /* 播放规则 */
    bcastActionType_e action;         /* 执行动作 */
    int32_t direction;                /* 方向 0:remote 1:local   2:remote&local */
    char ringType[FILE_NAME_LEN_MAX]; /* 铃声名字 */
    bcastPlayMode_e ringMode;         /*铃声播放方式 */
    int32_t ringModeValue;            /* 铃声播放次数或持续时间的值 */
}bcastSipConf_t;

typedef struct
{
    int32_t Enable;                   /* 是否开启 */
    char name[BACST_NAME_MAX_LEN];    /* 远端命令名字 */
    char url[VALUE_LEN_MAX];          /* URL命令 */
    int32_t destIndex;                /* 组播地址 */
    int32_t patternIndex;             /* 播放规则 */
    bcastActionType_e action;         /* 执行动作 */
    int32_t direction;                /* 方向 0:remote 1:local   2:remote&local */
    char ringType[FILE_NAME_LEN_MAX]; /* 铃声名字 */
    bcastPlayMode_e ringMode;         /*铃声播放方式 */
    int32_t ringModeValue;            /* 铃声播放次数或持续时间的值 */
}bcastCommandConf_t;

typedef struct
{
    int32_t enable;                                 /* 是否开启 */
    char *timaPlanName;                             /* 时间管理名字 */
    char *color;                                    /* 颜色显示 */
    bcastTimePlanRepeatType_e repeatType;           /* 周期类型 */
    char *repeatDate;                               /* 具体的几号/星期几,支持多选 */
    char *startTime;                                /* 开始的时分 */
    char *endTime;                                  /* 结束的时分 */
    int32_t uniqueId;                               /* 标记这个配置的唯一id */
    int32_t destIndex;                              /* 组播地址 */
    int32_t patternIndex;                           /* 播放规则 */
    int32_t direction;                              /* 方向 0:remote 1:local   2:remote&local */
    char *ringType;                                 /* 铃声名字 */
    char *pauseDate;                                /* 记录当前日期 */
    bcastPlayMode_e ringMode;                       /*铃声播放方式 */
    int32_t ringModeValue;                          /* 铃声播放次数或持续时间的值 */
}bcastTimePlanConf_t;

/**
 * @brief 时间管理暂停配置
 */
typedef struct
{
    char *name;         /* 暂停时间管理名字 */
    char *startTime;    /* 暂停开始时间 */
    char *stopTime;     /* 暂停结束时间 */
    uint32_t pauseId;   /* 唯一ID */
}bcastTimePlanPauseConfig_t;


typedef struct
{
    int32_t key;                                /* 选择按键 */
    bcastKeyTriggerMode_e triggerMode;          /* 触发方式 */
    bcastPlayMode_e ringMode;                   /*铃声播放模式 */
    int32_t ringModeValue;                      /* 铃声播放次数或持续时间的值 */
    int32_t direction;                          /* 方向 0:remote 1:local   2:remote&local */
    int32_t destIndex;                          /* 组播地址 */
    int32_t patternIndex;                       /* 播放规则 */
    char *ringType;                             /* 提示音 */
}bcastKeyConfig_t;

/**
    * @brief bacst config模块初始化接口
    * @return OK/ERROR
*/
status_t bcastConfigInit();

/**
    * @brief bcast config模块退出接口
    * @return OK/ERROR
*/
status_t bcastConfigUnInit();

int32_t bcastTimePlanConfigTotalNumberGetCb();
int32_t bcastTimePlanPauseTotalNumberGet();

#ifdef __cplusplus
}
#endif

#endif

