#ifndef  _PFM_TIMERPLAN_H_
#define  _PFM_TIMERPLAN_H_

#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "uTimePlan.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief timeplan指定处理函数回调,瞬时性操作返回ERROR,延迟性返回OK；
 *        注意:1、这个回调是在线程锁里面执行的，回调函数需要注意加锁顺序，避免死锁
 *        2、当处理结果不能立刻返回时，需要调用pfmTimePlanProcessFinish函数
 *        比如:当执行开始操作时失败，一段时间以后重新开始，执行成功，此时需要调用pfmTimePlanProcessFinish
 * @param uniqueId 唯一id，pfmTimePlanProcessFinish的参数
 * @param extra timePlanParam timePlan内部传出的参数
 * @param param 注册函数时的定制参数
 * @return OK/ERROR
 */
typedef status_t (*pfmTimePlanCbPtr) (int32_t uniqueId, char *timePlanParam, void *param);

/* timePlan执行的操作类型 */
typedef enum
{
    PFM_TIMEPLAN_AUTO_REBOOT  =1,   /* 自动重启 */
    PFM_TIMEPLAN_AUTO_UPGRADE,      /* 自动升级 */
    PFM_TIMEPLAN_AUTO_AFWD,         /* 自动前转 */
    PFM_TIMEPLAN_AUTO_ECHO_TEST,
    PFM_TIMEPLAN_AUTO_AUDIO = 6,
    PFM_TIMEPLAN_TYPE_MAX,
}pfmTimePlanType_e;

typedef struct
{
    pfmTimePlanType_e planType; /* timePlan的操作类型 */
    pfmTimePlanCbPtr startCb;   /* timePlan开始调用的回调 */
    void *sParam;               /* timePlan开始时传入的自定义参数 */
    pfmTimePlanCbPtr endCb;     /* timePlan结束调用的回调 */
    void *eParam;               /* timePlan结束时传入的自定义参数 */
    pfmTimePlanCbPtr addCb;     /* timePlan娣诲姞鏃堕渶瑕佹墽琛岀殑鍥炶皟 */
}pfmTimePlanProc_t;

typedef struct pfmTimePlanConfig pfmTimePlanConfig_t;
    
/**
 * @ brief timePlan模块初始化
 */
void pfmTimePlanMoudleInit();

/**
 * @ brief timePlan模块取消初始化
 */
void pfmTimePlanMoudleUnInit();

/**
 * @ brief timePlan增加一个配置
 * @ param timePlanConfig 配置保存的信息
 * @ return timePlanId
 */
status_t pfmTimePlanAddProcess(pfmTimePlanConfig_t *timePlanConfig);

/**
 * @ brief timePlan删除某个配置
 * @ param uniqueId
 * @ return 无
 */
void pfmTimePlanConfigDelProcess(int32_t uniqueId);

/**
 * @ brief 注册处理函数的回调
 * @ param proc 回调函数
 * @ return 无
 */
void pfmTimePlanFuncRegister(pfmTimePlanProc_t *proc);

/**
 * @ brief 注销处理函数的回调
 * @ param planType 类型，如果传入PFM_TIMEPLAN_TYPE_MAX，则注销所有回调
 * @ return 无
 */
void pfmTimePlanFuncUnregister(pfmTimePlanType_e planType);

/**
 * @brief timePlan处理完成以后，需要调用的函数
 */
void pfmTimePlanProcessFinish(uint32_t uniqueId);

#ifdef __cplusplus
}
#endif

#endif 

