/**
 * @file imDeviceTamper.c
 * @brief 防拆检测的相关处理
 * @author Candy 2018-12-19
 */

#include "imDeviceApi.h"
#include "imDeviceMain.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC char *imDevTamperLogName = "vsot.imDevice.tamper";

STATIC imDeviceTamperStatusGetCb gTamperStateGetCb = NULL;

/**
 * @brief 防拆状态获取的回调函数注册接口
 */
status_t imDeviceTamperRegister(imTamperDeviceInfo_t *param)
{
    imTamperDeviceInfo_t *deviceInfo = NULL;
    
    if (NULL == param)
    {
        vSotInfo(imDevTamperLogName, "param error!\n");
        return ERROR;
    }

    if (param->stateGetCb)
    {
        gTamperStateGetCb = param->stateGetCb;
    }

    return OK;
    
}

/**
 * @brief 获取防拆口的状态
 * @param void
 * @return 返回获取到的防拆口的状态，获取失败返回-1
 */
imTamperStatus_e imDeviceTamperStatusGet()
{
    if (gTamperStateGetCb)
    {
        return gTamperStateGetCb();
    }

    return IM_TAMPER_STATE_UNAVAILABLE;
}

/**
 * @brief 产品对防拆状态变化的通知接口
 * @param state 防拆的状态
 * @return OK/ERROR
 */
status_t imDeviceTamperStatusNotify(imTamperStatus_e state)
{
    dmTamperRaiseInfo_t raiseInfo;
    
    memset(&raiseInfo, 0, sizeof(dmTamperRaiseInfo_t));
    raiseInfo.tamperStatus = state;
    
    uEventRaise(IM_DEVICE_TAMPER_STATE, (int32_t *)&raiseInfo, sizeof(dmTamperRaiseInfo_t));

    return OK;
}


