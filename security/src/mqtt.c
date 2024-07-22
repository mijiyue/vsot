#include <stdio.h>
#include "coreBaseTypes.h"
#include "mqttApi.h"


status_t mqttClientAlarmReportSend(mqttAlarmReportInfo_t* info)
{

    return OK;
};

status_t mqttClientAlarmResetSend(mqttAlarmReportInfo_t* info)
{
    return OK;
}

status_t tamperHandleResetCbRegister(tamperHandleResetCb cb)
{
    return OK;
}

status_t alarmHandleResetCbRegister(alarmHandleResetCb cb)
{
    return OK;
}

