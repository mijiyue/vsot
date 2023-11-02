#ifndef  _U_TIMEPLAN_H_
#define  _U_TIMEPLAN_H_

#include "coreBaseTypes.h"
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif


typedef void (*timePlanCbPtr) (void *);

#define TIMEPLAN_TIEMSTR_LEN   16
#define TIMEPLAN_DATESTR_LEN   32

/*
 * @ brief 循环类型
 */
typedef enum
{
    TIME_PLAN_REPAT_NONE,       /* 不循环 */
    TIME_PLAN_REPAT_DAILY,      /* 每天 */
    TIME_PLAN_REPAT_WEEKLY,     /* 每周 */
    TIME_PLAN_REPAT_MONTHLY,    /* 每月 */

    TIME_PLAN_REPAT_TYPE_MAX
}timePlanRepeatType_e;

/*
 * @ brief 某个timePlan的状态
 */
typedef enum
{
    TIME_PLAN_NOT_EXIT,   /* 不存在 */
    TIME_PLAN_ENDED,      /* 已经结束 */
    TIME_PLAN_STARTED,    /* 已经开始 */
}timePlanState_e;

/* 
 * @ brief 添加一个tinePlan用到的参数
 * @ 当endtime是0时，表示在设置的开始时间的时间点做某个操作
 * @ 当开始时间等于结束时间时，表示一整天都在做某个操作
 */
typedef struct
{   
    char startDate[TIMEPLAN_DATESTR_LEN];/* 开始日期，格式固定为:年-月-日，比如2023-03-31 */
    char endDate[TIMEPLAN_DATESTR_LEN];  /* 结束日期 */
   char *moduleName;                    /* 所属模块名称 */
   char startTime[TIMEPLAN_TIEMSTR_LEN];/* 开始时间, 格式固定为: 时:分:秒，比如15:30:30 */
   timePlanCbPtr startCb;               /* 开始时执行的函数 */
   void *startParam;                    /* 开始函数的参数 */
   char endTime[TIMEPLAN_TIEMSTR_LEN];  /* 结束时间 */
   timePlanCbPtr endCb;                 /* 结束时执行的函数 */
   void *endParam;                      /* 结束函数的参数 */
   timePlanRepeatType_e repeatType;     /* 循环类型 */
   int32_t repeatDate;                  /* 具体周几/几号 */
   bool_t needRandom;                   /* 是否需要随机开始 */
   bool_t startNowInTime;               /* 如果当前时间正好在时间段内，是否立即执行开始函数 */
}timePlanInfo_t;

/**
 * @brief 时间管理暂停类型
 */
typedef enum
{
    TIMEPLAN_PAUSE_TYPE_MODULE,     /**< 暂停指定模块的所有timePlan */
        
}timePlanPauseType_e;


/**
 * @brief 添加时间管理暂停
 */
typedef struct
{
    timePlanPauseType_e pauseType;          /**< 时间管理暂停类型 */
    union
    {
        struct
        {   
            char *name;             /**< 暂停时间管理的模块名称 */              
        }module;
    }u;             /**< 时间管理暂停参数 */
    char startTime[TIMEPLAN_TIEMSTR_LEN];   /**< 暂停时间管理的开始时间 */ 
    char endTime[TIMEPLAN_TIEMSTR_LEN];     /**< 暂停时间管理的结束时间 */  
}timePlanPauseAdd_t;

/**
 * @ brief 删除时间管理暂停
 */
typedef struct
{
    timePlanPauseType_e pauseType;   /**< 时间管理暂停类型 */
    union
    {
        struct
        {   
            char *name;             /**< 暂停时间管理的模块名称 */              
        }module;
    }u;   
    uint32_t pauseId;                /**< 恢复时间管理的唯一ID */             
}timePlanPauseDel_t;


/* @ brief 添加一个timePlan
 * @ param timePlanInfo 
 * @ return timePlanTimeId 
 */
uint32_t uTimePlanAdd(timePlanInfo_t *timePlan);

/* @ brief 删除一个timePlan
 * @ param timePlanTimeId
 * @ return 没有返回值
 */
void uTimePlanDel(uint32_t timePlanId);

/* @ brief 将字符串中的时间，解析成time_t值
 * @ brief 支持两种格式的时间字符串解析
 * @ brief 当repeat为真，表示循环，解析出时分，比如12:30
 * @ brief 当repeat为假，表示不循环，解析出月日时分，比如09-17-11:32
 * @ param timeStr 需要解析的字符串
 * @ param repeatType 循环类型
 * @ param repeatDate 循环日期
 * @ return 从1970开始，到现在的秒数，失败返回-1
 */
time_t uTimePlanTimeCompose(const char * timeStr, timePlanRepeatType_e repeatType, int32_t repeatDate);

/* @ brief 查看timePlan的信息
 * @ param timePlanId
 * @ state 值结果参数，timePlan的状态
 * @ startTime 值结果参数，本次循环的开始时间
 * @ endTime 值结果参数，本次循环的结束时间
 * @ return 无
 */
void uTimePlanStatusQuery(int32_t timePlanId, timePlanState_e *state, time_t *startTime, time_t *endTime);

/**
* @brief 添加暂停时间管理
*
* @param pauseInfo 添加暂停时间管理信息
*
* @return pauseId
*/
uint32_t uTimePlanPauseAdd(timePlanPauseAdd_t *pauseAddInfo);

/**
* @brief 删除暂停时间管理
*
* @param resumeInfo 删除暂停时间管理信息
*
* @return 无
*/
void uTimePlanPauseDel(timePlanPauseDel_t *pauseDelInfo);

/* @ brief timePlan初始化
 * @ return 无
 */
void uTimePlanInit();

/* @ brief timePlan取消初始化
 * @ return 无
 */
void uTimePlanUninit();

#ifdef __cplusplus
}
#endif

#endif 
