/**
 * @file imDeviceNoiseAlarm.c
 * @brief 喧哗报警的相关处理
 * @author JI.Li
 */

#include "imDeviceApi.h"
#include "imDeviceMain.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC char *imDevNoiseAlarmLogName = "vsot.imDevice.noise";

STATIC imDeviceNoiseDecibelEnable gNoiseDecibelEnableCb = NULL;
STATIC imDeviceNoiseDecibelGet gNoiseDecibellGet = NULL;

/*
 *@brief 通知产品的喧哗报警开关的注册函数 
 *@func 回调函数
 *@return 无
 */
status_t imDeviceNoiseRegister(imNoiseDeviceInfo_t *param)
{
    if (NULL == param)
    {
        return ERROR;
    }

    if (param->enableCb)
    {
        gNoiseDecibelEnableCb = param->enableCb;
    }

    if (param->decibelGetCb)
    {
        gNoiseDecibellGet = param->decibelGetCb;
    }

    return OK;
}

/* 通知产品进行或者关闭环境音检测 */
status_t imDeviceNoiseCaptureEnable(bool_t enable)
{
    if (gNoiseDecibelEnableCb)
    {
        return gNoiseDecibelEnableCb(enable);
    }

    return ERROR;
}


/* 获取产品上报的db值 */
float imDeviceNoiseEnvDbGet(void)
{
    if (gNoiseDecibellGet)
    {
        return gNoiseDecibellGet();
    }

    return ERROR;
}


