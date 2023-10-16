/**
 * @file imLedApi.h
 * @brief imCore点灯相关的API
 * @author Shawn 2019-06-13
 */
#ifndef _IM_LED_API_H_
#define _IM_LED_API_H_

#include "coreBaseTypes.h"
#include "cfmApi.h"
#include "imCoreMain.h"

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
status_t imLedKeyStateChangedProcess(int32_t keyIndex, imLedDsskeyAppChangedEvent_t *appChanged);

status_t imLedDsskeyStateUpdate(imLedType_e type);
status_t imLedStateUpdateNotify(imLedType_e index, dmLedCtl_e action, dmLedColor_e color);
status_t imLedDsskeyBlinkCtrlTimeOutProcess();
status_t imLedStateUpdateProcess(imLedType_e index, dmLedCtl_e action, dmLedColor_e color);
status_t imLedSavePowerProcess(bool_t mode);
status_t imLedSavePowerRegister();
status_t imLedSavePowerUnRegister();
status_t imLedDsskeyUiCallBackUnRegister();
void imLedCustomerUpadteNotify();
status_t imLedCardLedModePorcess(int mode);
status_t imLedSavePowerModePorcess(int mode);


#ifdef __cplusplus
}
#endif

#endif

