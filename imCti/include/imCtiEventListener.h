/**
 * @file  imCtiEventListener.h
 * @brief imCti 事件的action上报处理
 * @author Shawn 2019-01-16
 */

#ifndef _IMCTI_EVENT_LISTENER_H_
#define _IMCTI_EVENT_LISTENER_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

status_t imCtiEventListenerInit();
status_t imCtiEventListenerUninit();

#ifdef __cplusplus
}
#endif

#endif

