/**
 * @file imDeviceMain.c
 * @brief vSot相关的设备主处理
 * @author Candy 2018-12-19
 */

#include "imDeviceApi.h"
#include "imDeviceMain.h"
#include "vSotBaseDefs.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC char *imDeviceLogName = "vsot.imDevice.main";

/**
 * @brief 产品设备信息注册到vSot的设备管理模块
 */
status_t imDeviceParamRegister(imDeviceParam_t *param)
{
    if (NULL == param)
    {
        vSotInfo(imDeviceLogName, "param error!\n");
        return ERROR;
    }
    
    switch(param->type)
    {
        case IM_DEVICE_INPUT:
        {
            return imDeviceInputRegister(&(param->u.inputDevice));
        }
        case IM_DEVICE_OUTPUT:
        {
            return imDeviceOutputRegister(&(param->u.outputDevice));
        }
        case IM_DEVICE_TAMPER:
        {
            return imDeviceTamperRegister(&(param->u.tamperDevice));
        }
        case IM_DEVICE_NOISE_ALARM:
        {
            return imDeviceNoiseRegister(&(param->u.noiseDevice));
        }
        case IM_DEVICE_KEYWORD:
        {
            return imDeviceKeywordRegister(&(param->u.keywordDevice));
        }
        default:
        {
            vSotInfo(imDeviceLogName, "type=[%d] not process\n", param->type);
            return ERROR;
        }
    }

    return OK;
    
}


