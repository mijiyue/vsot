/**
 * @file  imCtiApi.h
 * @brief imCti提供的API
 * @author Shawn 2019-01-16
 */

#ifndef _IMCTI_API_H_
#define _IMCTI_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IM_EVENT_ACTIVE_URI_EVENT      "IM_EVENT_ACTIVE_URI_EVENT"
#define IM_EVENT_UART_ACTION_URI_EVENT "IM_EVENT_UART_ACTION_URI_EVENT"


status_t imCtiInit();
status_t imCtiUninit();

#ifdef __cplusplus
}
#endif

#endif

