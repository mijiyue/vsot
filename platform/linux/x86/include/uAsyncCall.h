/**
 * @file  uAsyncCall.h
 * @brief 
 *
 * 创建异步事件处理任务，提供异步函数调用接口，方便异步调用各个应用的接口
 *
 * @author xinyu.song
 */

#ifndef  _U_AYSNC_CALL_H
#define  _U_AYSNC_CALL_H

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief 异步函数调用
 * 函数调用通过消息队列发给utils里的公共任务(tAsyncCall)，由该任务负责执行特定的func。
 * 注意!!!此任务不保证func执行的实时性，具体时效受限于排队执行func所占用的cpu时间。
 *
 * @param func 异步调用的api指针
 * @param param 异步调用所需的参数(必须是可以异步访问的地址, 例如:malloc/全局变量)
 * @return OK/ERROR
 */
status_t uAsyncCall(FUNCPTR func, void *param);

#ifdef __cplusplus
}
#endif

#endif

