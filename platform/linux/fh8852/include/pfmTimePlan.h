#ifndef  _PFM_TIMERPLAN_H_
#define  _PFM_TIMERPLAN_H_

#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "pfmTimePlanConfig.h"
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

typedef struct
{
    pfmTimePlanType_e planType; /* timePlan的操作类型 */
    pfmTimePlanCbPtr startCb;   /* timePlan开始调用的回调 */
    void *sParam;               /* timePlan开始时传入的自定义参数 */
    pfmTimePlanCbPtr endCb;     /* timePlan结束调用的回调 */
    void *eParam;               /* timePlan结束时传入的自定义参数 */
    pfmTimePlanCbPtr addCb;     /* timePlan添加时需要执行的回调 */
}pfmTimePlanProc_t;


/**
 * @ brief timePlan组播信息结构体
 */
typedef struct
{
    pfmTimePlanPlayType_e playType;     /**< @brief 组播播放模式*/
    char codec[CODEC_NAME_LEN_MAX];     /**< @brief 组播编码*/
    char mcastAddr[IP_ADDRESS_LEN_MAX]; /**< @brief 组播地址 ip:port*/
}pfmTimePlanMcastInfo_t;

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

/**
* @brief 添加一个 暂停时间管理
*
* @param timePlanConfig 暂停时间管理配置信息
*
* @return 无
*/
void pfmTimePlanPauseAdd(pfmTimePlanPauseConfig_t *timePlanConfig);

/**
* @brief 删除一个 暂停时间管理
*
* @param timePlanConfig 暂停时间管理配置信息
*
* @return 无
*/
void pfmTimePlanPauseDel(pfmTimePlanPauseConfig_t *timePlanConfig);


/**
* @brief 获取指定uniqueId对应的组播信息
* @param uniqueId TimePlanConfig的唯一标识
* @param mcastInfo 存放组播信息的结构体指针
* @return OK/ERROR
*/
status_t pfmTimePlanConfigMcastInfoGetByUniqueId(int32_t uniqueId, pfmTimePlanMcastInfo_t *mcastInfo);


#ifdef __cplusplus
}
#endif

#endif 

