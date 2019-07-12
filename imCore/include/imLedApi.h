/**
 * @file imLedApi.h
 * @brief imCore点灯相关的API
 * @author Shawn 2019-06-13
 */
#ifndef _IM_LED_API_H_
#define _IM_LED_API_H_

#include "coreBaseTypes.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 收到call notify的处理
 * @param chan notify的chan信息
 * @param type cfm上报的notify类型
 */
status_t imLedKeyCallChangedProcess(int32_t keyIndex, dsskeyCallStatus_e status);

/**
 * @brief 收到call notify的处理
 * @param chan notify的chan信息
 * @param type cfm上报的notify类型
 */
status_t imLedKeyStateChangedProcess(int32_t keyIndex, dssAppChangedEvent_t *appChanged);

#ifdef __cplusplus
}
#endif

#endif

