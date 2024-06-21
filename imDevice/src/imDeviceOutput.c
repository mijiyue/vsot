/**
 * @file imDeviceOutput.c
 * @brief 输出口的相关处理
 * @author Candy 2018-12-19
 */

#include "imDeviceApi.h"
#include "imDeviceMain.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>


STATIC char *imDevOutputLogName = "vsot.imDevice.output";

STATIC imDeviceOutputStatusGetCb gOutputStateGetCb = NULL;
STATIC imDeviceOutputStatusSetCb gOutputStateSetCb = NULL;
STATIC imDeviceOutputPowerModeSetCb gOutputPowerModeSetCb = NULL;

/**
 * @brief 输出口状态获取和设置的回调函数注册接口
 */
status_t imDeviceOutputRegister(imOutputDeviceInfo_t *param)
{
    imOutputDeviceInfo_t *deviceInfo = NULL;
    
    if (NULL == param)
    {
        vSotInfo(imDevOutputLogName, "param error!\n");
        return ERROR;
    }

    if (param->stateGetCb)
    {
        gOutputStateGetCb = param->stateGetCb;
    }

    if (param->stateSetCb)
    {
        gOutputStateSetCb = param->stateSetCb;
    }

    if (param->powerModeSetCb)
    {
        gOutputPowerModeSetCb = param->powerModeSetCb;
    }

    return OK;
    
}

/**
 * @brief 设置输出口供电的模式
 * @param index 输出口的编号，从1开始
 * @param mode 要设置的输出口的供电模式
 * @return OK/ERROR
 */
status_t imDeviceOutputPowerModeSet(int32_t index, imOutputPowerMode_e mode)
{
    if (gOutputPowerModeSetCb)
    {
        return gOutputPowerModeSetCb(index, mode);
    }

    return ERROR;
}

/**
 * @brief 应用层获取输出口的状态
 * @param index 输出口编号，从1开始
 * @return 返回获取到的输出口的状态，获取失败返回-1
 */
imOutputStatus_e imDeviceOutputStatusGet(int32_t index)
{
    if (gOutputStateGetCb)
    {
        return gOutputStateGetCb(index);
    }

    return IM_OUTPUT_STATE_UNAVAILABLE;
}

/**
 * @brief 设置输出口的状态
 * @param index 输出口的编号，从1开始
 * @param status 要设置的输出口的状态
 * @return OK/ERROR
 */
status_t imDeviceOutputStatusSet(int32_t index, imOutputStatus_e status)
{
    if (gOutputStateSetCb)
    {
        return gOutputStateSetCb(index, status);
    }

    return ERROR;
}

/**
 * @brief 产品对输出口状态变化的通知接口
 * @param index 输出口的编号，从1开始
 * @param state 输出口的状态
 * @return OK/ERROR
 */
status_t imDeviceOutputStatusNotify(int32_t index, imOutputStatus_e state)
{
    dmOutputRaiseInfo_t raiseInfo;
    
    memset(&raiseInfo, 0, sizeof(dmOutputRaiseInfo_t));
    raiseInfo.index = index;
    raiseInfo.outputStatus = state;
    
    uEventRaise(IM_DEVICE_OUTPUT_STATE, (int32_t *)&raiseInfo, sizeof(dmOutputRaiseInfo_t));

    return OK;
}


