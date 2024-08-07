#ifndef WEATHER_API_H
#define WEATHER_API_H

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "ulist.h"
#ifdef __cplusplus
extern "C"
{
#endif

#define WEATHER_INFO_RENEW_EVENT_NAME "WEATHER_INFO_RENEW_EVENT_NAME"

typedef struct
{
    char *textDay;      //白天天气现象
    char *textNight;    //晚上天气现象
    int32_t high;       //最高温度
    int32_t low;        //最低温度
    char *wcDay;        //白天风力
    char *wcNight;      //晚上风力
    char *wdDay;        //白天风向
    char *wdNight;      //晚上风向
    char *date;         //日期
    char *week;         //星期
}weatherResult_t;

typedef struct
{
    int32_t status;    //0成功，1失败
    char *reason;      //status=1时有错误信息
    ulist_t *resultList;
}weatherInfo_t;

extern weatherInfo_t *weatherInfoGet(void);
extern void weatherInfoFree(weatherInfo_t *info);
extern status_t weatherInit(void);
extern void weatherUninit(void);

#ifdef __cplusplus
}
#endif

#endif

