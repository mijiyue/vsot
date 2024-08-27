#include "imDeviceApi.h"
#include "imDeviceMain.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC imDeviceKeywordEnable gKeywordEnableCb = NULL;
STATIC imDeviceKeywordParamSet gKeywordParamSetCb = NULL;

/*
 *@brief 通知产品的关键字识别开关的注册函数 
 *@func 回调函数
 *@return 无
 */
status_t imDeviceKeywordRegister(imKeywordDeviceInfo_t *param)
{
    if (NULL == param)
    {
        return ERROR;
    }

    if (param->enableCb)
    {
        gKeywordEnableCb = param->enableCb;
    }

    if (param->paramSetCb)
    {
        gKeywordParamSetCb = param->paramSetCb;
    }

    return OK;
}

/* 通知产品开始或者关闭关键字识别 */
status_t imSecurityKeywordEnableSet(bool_t enable)
{
    if (gKeywordEnableCb)
    {
        return gKeywordEnableCb(enable);
    }

    return ERROR;
}

/* 通知产品设置关键字识别参数 */
status_t imSecurityKeywordParamSet(int32_t timesThreshold, int32_t countsThreshold, float scoresThreshold)
{
    if (gKeywordParamSetCb)
    {
        return gKeywordParamSetCb(timesThreshold, countsThreshold, scoresThreshold);
    }

    return ERROR;
}

/**
 * @brief 产品对关键字识别成功的通知接口
 * @param keyword 识别到的关键字
 * @return OK/ERROR
 */
status_t imDeviceKeywordStatusNotify(imKeywordAlertType_e KeywordAlertType)
{
    dmKeywordRaiseInfo_t raiseInfo;

    memset(&raiseInfo, 0, sizeof(dmKeywordRaiseInfo_t));
    raiseInfo.keywordAlertType = KeywordAlertType;

    uEventRaise(IM_DEVICE_KEYWORD_STATE, (int32_t *)&raiseInfo, sizeof(dmKeywordRaiseInfo_t));
    return OK;
}
