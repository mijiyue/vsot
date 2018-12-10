/**
 * @file imCall.h
 * @brief imCore通话相关的API
 * @author  Candy 2018-12-03
 */
#ifndef _IM_CALL_API_H_
#define _IM_CALL_API_H_

#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define IM_EVENT_CALL_CHANGED       "IM_EVENT_CALL_CHANGED"
#define IM_EVENT_DTMF_RECEIVED      "IM_EVENT_DTMF_RECEIVED"

/**
 * @brief imCall维护的当前通话的相关信息
 */
typedef struct
{
    int32_t changedChan;          /**< 变化的通话chan*/
    cfmCallState_e changedState;  /**< 变化的通话状态*/
    int32_t currentChan;          /**< 当前通话chan */
    cfmCallState_e currentState;  /**< 当前通话的状态 */
}imCallInfo_t;

/**
 * @brief 收到DTMF事件
 */
typedef struct
{
    char dtmf; /**< 收到的DTMF 1-9，#,*,a,b,c,d */
    int32_t chan; /**< 与DTMF对应的通话chan*/
    int32_t curChan;  /**< 当前通话的chan*/
    cfmCallDirection_e direction;  /**< 通话方向*/
    cfmCallState_e state;          /**< 与DTMF对应的通话状态*/
    char number[E164_LEN_MAX];     /**< 与DTMF对应的通话号码*/
    
}imDtmfInfo_t;

/**
 * @brief 获得当前路通话对应的chan
 * @param 无
 * @return 当前通话的chan信息
 */
int32_t imCallCallInfoGetCurrentChan();

/**
 * @brief 获得指定通话chan当前状态
 * @param chan 通话的chan信息
 * @return 对应chan通话的当前状态
 */
cfmCallState_e imCallCallInfoGetCallState(int32_t chan);

/**
 * @brief 通话中按键的处理
 * @param keyType 按键类型
 * @param status 按键状态
 * @return OK/ERROR
 */
status_t imCoreCallKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status);

/**
 * @brief 监听cfm按键事件变化
 * @param keyType 按键值
 * @param isDown 按键按下或者抬起
 * @return OK/ERROR
 */
status_t imCoreKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status);

/**
 * @brief imCall模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleInit();

/**
 * @brief imCall模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

