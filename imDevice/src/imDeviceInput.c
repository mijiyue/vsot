/**
 * @file imDeviceInput.c
 * @brief 输入口管理的接口
 * @author Candy 2018-12-19
 */

#include "imDeviceApi.h"
#include "imDeviceMain.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC char *imDevInputLogName = "vsot.imDevice.input";

STATIC imDeviceInputStatusGetCb gInputStateGetCb = NULL;

/**
 * @brief 输入口状态获取的回调函数注册接口
 */
status_t imDeviceInputRegister(imInputDeviceInfo_t *param)
{
    imInputDeviceInfo_t *deviceInfo = NULL;
    
    if (NULL == param)
    {
        vSotInfo(imDevInputLogName, "param error!\n");
        return ERROR;
    }

    if (param->stateGetCb)
    {
        gInputStateGetCb = param->stateGetCb;
    }

    return OK;
    
}

/**
 * @brief 应用层获取输入口的状态
 * @param index 输入口编号，从1开始
 * @return 返回获取到的输入口的状态，获取失败返回-1
 */
imInputStatus_e imDeviceInputStatusGet(int32_t index)
{
    if (gInputStateGetCb)
    {
        return gInputStateGetCb(index);
    }

    return IM_INPUT_STATE_UNAVAILABLE;
}

/**
 * @brief 产品对输入口状态变化的通知接口
 * @param index 输入口的编号，从1开始
 * @param state 输入口的状态
 * @return OK/ERROR
 */
status_t imDeviceInputStatusNotify(int32_t index, imInputStatus_e state)
{
    dmInputRaiseInfo_t raiseInfo;
    
    memset(&raiseInfo, 0, sizeof(dmInputRaiseInfo_t));
    raiseInfo.index = index;
    raiseInfo.inputStatus = state;
    
    uEventRaise(IM_DEVICE_INPUT_STATE, (int32_t *)&raiseInfo, sizeof(dmInputRaiseInfo_t));

    return OK;
}


