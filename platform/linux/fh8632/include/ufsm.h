/**
 *@file  ufsm.h
 *
 *@brief  Finite State Machine
 *
 * 提供简单的有限状态机模板
 *
 */
#ifndef _U_FSM_H_
#define _U_FSM_H_

#include "coreBaseTypes.h"
#include <ulist.h>  

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 事件处理回调函数指针
 */
typedef void (*ufsmMethodCb) (void *);

/**
 * @brief 状态机数据结构
 */
typedef struct uStatemachine
{
    /**
     * @brief 用于存放状态机转换数据结构的链表
     */
    ulist_t *transitions;
}uStatemachine_t;

/**
 * @brief 当有事件到来时，执行对应的时间处理函数
 * @param fsm 处理该事件的状态机
 * @param event 发生的事件
 * @param state 当前的状态
 * @param param 对应事件的处理的参数
 * @return 返回处理结果
 */
status_t uFsmExecute(uStatemachine_t *fsm, int32_t event, int32_t state, void *param);

/**
 * @brief 向已创建好的状态机中的添加状态和事件，以及对应事件的处理函数
 * @param fsm 需要添加事件处理的状态机
 * @param event 需要处理的事件
 * @param state 响应该事件所对应的状态
 * @param method 对应事件的处理函数
 * @return 返回添加结构
 */
status_t uFsmAdd(uStatemachine_t *fsm, int32_t event, int32_t state, ufsmMethodCb method);

/**
 * @brief 创建一个状态机对象并做初始化工作.
 * @param 无
 * @return 返回创建好的状态机指针.
 */
uStatemachine_t *uFsmCreate();

/**
 * @brief 销毁一个状态机对象
 * @param fsm 需要销毁的状态机对象
 * @return 返回销毁结果.
 */
status_t uFsmDestroy(uStatemachine_t *fsm);

#ifdef __cplusplus
}
#endif

#endif /* _U_FSM_H_ */
