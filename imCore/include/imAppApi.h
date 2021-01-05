/**
 * @file imAppApi.h
 * @brief imCore模块非通话相关的API
 * @author Candy 2018-12-04
 */
#ifndef _IM_APP_API_H_
#define _IM_APP_API_H_

#include "coreBaseTypes.h"
#include "coreKeyDefs.h"
#include "dmApi.h"
#include "ufsm.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define IM_LED_BLINK_FAST_ON_DURATION 1000      //ms
#define IM_LED_BLINK_FAST_OFF_DURATION 1000     //ms

#define IM_LED_BLINK_SLOW_ON_DURATION 3000     //ms
#define IM_LED_BLINK_SLOW_OFF_DURATION 3000    //ms

/**
 * @brief 非通话的状态值
 */
typedef enum
{
    IMCORE_APP_STATE_IDLE = 0,
    IMCORE_APP_STATE_CMD,
    IMCORE_APP_STATE_ATE,
    IMCORE_APP_STATE_AGINGTEST,
    IMCORE_APP_STATE_LINEIN_ECHO,
    
}imCoreAppState_e;

imCoreAppState_e imAppGetCurrentState();


/*----------------  led相关 ---------------*/

/**
 * @brief 定义灯的名字编号
 */
typedef enum
{
    IM_LED_NONE = 0,
    IM_LED_INDEX1,
    IM_LED_INDEX2,
    IM_LED_INDEX3,
    IM_LED_INDEX4,
    IM_LED_DSSKEY1,
    IM_LED_DSSKEY2,
    IM_LED_DSSKEY3,
    
    IM_LED_MAX,
    
}imLedType_e;

/**
 * @brief 更新灯的状态
 * @param index 灯的编号，从1开始
 * @retrun OK/ERROR
 */
status_t imLedStateUpdate(imLedType_e index);

/**
 * @brief 用指定的动作设置灯的状态
 * @param index 灯的编号，从1开始
 * @param action 要设置的动作，快闪，慢闪，常亮，灭
 * @retrun OK/ERROR
 */
status_t imLedStateSet(imLedType_e index, dmLedCtl_e action, dmLedColor_e color);

/**
 * @brief 系统启动完成需要处理的事情
 */
status_t imAppSystemStartedProcess();

/**
 * @brief 系统成功获取IP后需要处理的事情
 */
status_t imAppIpObtainSuccessProcess();

/**
 * @brief ate start process
 */
status_t imAppAteStartedProcess();

/**
 * @brief ate exit process
 */
status_t imAppAteExitProcess();

/**
 * @brief exit cmd status process
 */
status_t imCmdInterruptedProcess();

void imAppSetCmdState(bool_t value);
void imAppSetAgingTestState(bool_t value);
void imAppSetLineInEchoState(bool_t value);
void imAppAgingTestEventCbRegister(uStatemachine_t *imAppStateMachine);
void imAppLineInEchoStopUnconditional(void *arg);

#ifdef __cplusplus
}
#endif

#endif

