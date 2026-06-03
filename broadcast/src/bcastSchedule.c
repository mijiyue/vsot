#include "bcastSchedule.h"
#include "bcastMain.h"
#include "uTimePlan.h"
#include "logApi.h"
#include "vSotConfigItem.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{ 
    int32_t uniqueId;           /* 标记这个info的唯一id */
    ulist_t *timePlanIdList;    /* timePlan id */
    timePlanState_e state;      /* timePlan的执行情况 */
}bcastTimeplanInfo_t;

STATIC ulist_t *bcastTimePlanInfoList = NULL;
STATIC char *bcastTimeplanName = "bcastTimePlan";
STATIC char *bcastScheduleLogName = "bcast.schedule";
bcastTimePlanPauseConfig_t *timePlanPauseConfig;

STATIC void bcastScheduleStart(int32_t uniqueId)
{
    int32_t i=1,j=0;
    int32_t num = bcastConfTimeplanNumGet();
    bcastTimePlanConf_t *confInfo = NULL;
    bcastTimeplanInfo_t *timePlanInfo = NULL;
    time_t cTime = 0;
    struct tm *localTime = NULL;
    char localTimeTemp[64] = {0};
    char itemName[40];
    char temp[FILE_NAME_LEN_MAX];
    logInfo(bcastScheduleLogName, "%s uniqueId %d \n", __FUNCTION__, uniqueId);

    cTime = time(NULL);
    localTime = localtime(&cTime);
    if (NULL == localTime)
    {
        logWarn(bcastScheduleLogName, "%s localtime get fail \n", __FUNCTION__);
        return ;
    }
    snprintf(localTimeTemp,sizeof(localTimeTemp),"%d.%d.%d",localTime->tm_year + 1900,localTime->tm_mon +1,localTime->tm_mday);
    while (i <= num)
    {
        confInfo = bcastConfTimeplanInfoGetByIndex(i, NULL);
        if (confInfo && confInfo->uniqueId==uniqueId)
        {
            memset(temp, 0, sizeof(temp));
            memset(itemName, 0, sizeof(itemName));
            sprintf(itemName, "%s%d %s", CONFIG_BCAST_TIMEPLAN_PREFIX, i, CONFIG_BCAST_TIMEPLAN_PAUSEDATE);
            configItemValueGet(CONFIG_BCAST_MODULE, CONFIG_BCAST_TIMEPLAN_LIST, itemName,temp);
            if(0 != strlen(temp))
            {
                if(NULL == strstr(temp,localTimeTemp))
                {
                    j=0;
                    while (!uListEol(bcastTimePlanInfoList, j))
                    {
                        timePlanInfo = uListGet(bcastTimePlanInfoList, j);
                        if (timePlanInfo && timePlanInfo->uniqueId == uniqueId)
                        {
                            if (timePlanInfo->state == TIME_PLAN_ENDED)
                            {
                                logInfo(bcastScheduleLogName, "%s start index=%d \n", __FUNCTION__, i);
                                bcastMediaAction(BCAST_SOURCE_SHEDULE, BCAST_SOURCE_SHEDULE, 1, i, NULL);
                                timePlanInfo->state = TIME_PLAN_STARTED;
                                if (confInfo->endTime == NULL || confInfo->startTime == NULL
                                    || 0 == strcmp(confInfo->endTime, confInfo->startTime))
                                {
                                    timePlanInfo->state = TIME_PLAN_ENDED;
                                }
                            }
                            else
                            {
                                logInfo(bcastScheduleLogName, "%s already start index=%d \n", __FUNCTION__, i);
                            }
                            return ;
                        }
                        j++;
                    }
                }
            }
            else
            {
                j=0;
                while (!uListEol(bcastTimePlanInfoList, j))
                {
                    timePlanInfo = uListGet(bcastTimePlanInfoList, j);
                    if (timePlanInfo && timePlanInfo->uniqueId == uniqueId)
                    {
                        if (timePlanInfo->state == TIME_PLAN_ENDED)
                        {
                            logInfo(bcastScheduleLogName, "%s start index=%d \n", __FUNCTION__, i);
                            bcastMediaAction(BCAST_SOURCE_SHEDULE, BCAST_SOURCE_SHEDULE, 1, i, NULL);
                            timePlanInfo->state = TIME_PLAN_STARTED;
                            if (confInfo->endTime == NULL || confInfo->startTime == NULL
                                || 0 == strcmp(confInfo->endTime, confInfo->startTime))
                            {
                                timePlanInfo->state = TIME_PLAN_ENDED;
                            }
                        }
                        else
                        {
                            logInfo(bcastScheduleLogName, "%s already start index=%d \n", __FUNCTION__, i);
                        }
                        return ;
                    }
                    j++;
                }
            }
        }
        i++;
    }
    
    logWarn(bcastScheduleLogName, "%s start uniqueId %d fail \n", __FUNCTION__, uniqueId);

    return ;
}

STATIC void bcastScheduleStop(int32_t uniqueId)
{
    int32_t i=1,j=0;
    int32_t num = bcastConfTimeplanNumGet();
    bcastTimePlanConf_t *confInfo = NULL;
    bcastTimeplanInfo_t *timePlanInfo = NULL;

    logInfo(bcastScheduleLogName, "%s uniqueId %d \n", __FUNCTION__, uniqueId);

    while (i <= num)
    {
        confInfo = bcastConfTimeplanInfoGetByIndex(i, NULL);
        if (confInfo && confInfo->uniqueId==uniqueId)
        {
            j=0;
            while (!uListEol(bcastTimePlanInfoList, j))
            {
                timePlanInfo = uListGet(bcastTimePlanInfoList, j);
                if (timePlanInfo && timePlanInfo->uniqueId == uniqueId)
                {
                    if (timePlanInfo->state == TIME_PLAN_STARTED)
                    {
                        logInfo(bcastScheduleLogName, "%s stop index=%d \n", __FUNCTION__, i);
                        bcastMediaAction(BCAST_SOURCE_SHEDULE, BCAST_SOURCE_SHEDULE, 0, i, NULL);
                        timePlanInfo->state = TIME_PLAN_ENDED;
                    }
                    else
                    {
                        logInfo(bcastScheduleLogName, "%s already stop index=%d \n", __FUNCTION__, i);
                    }
                    return ;
                }
                j++;
            }
        }
        i++;
    }
    logWarn(bcastScheduleLogName, "%s stop uniqueId %d fail \n", __FUNCTION__, uniqueId);

    return ;
}


status_t bcastScheduleAdd(int32_t index)
{
    bcastTimePlanConf_t *confInfo;
    bcastTimeplanInfo_t *timePlanInfo = NULL;
    char dateList[32][4]; 
    timePlanInfo_t timePlan;
    int32_t timePlanId = 0;
    int32_t i = 0;
    int32_t dateNum = 0;
    time_t cTime = 0;
    struct tm *localTime = NULL;

    confInfo = bcastConfTimeplanInfoGetByIndex(index, NULL);
    if (!confInfo)
    {
        logWarn(bcastScheduleLogName, "%s index %d confInfo get error \n", __FUNCTION__, index);
        return ERROR;
    }
    if (FALSE == bcastConfigTimePlanEnableGet())
    {
        logInfo(bcastScheduleLogName, "%s: time schedule not enable", __FUNCTION__);
        return OK;
    }
    if (!confInfo->enable)
    {
        logInfo(bcastScheduleLogName, "%s index %d disable \n", __FUNCTION__, index);
        return OK;
    }

    confInfo->uniqueId = uIdGetModuleAvailableUniqueId(BCAST_TIMEPLAN_UNIQUE_ID);
    
    timePlanInfo = (bcastTimeplanInfo_t *)uMalloc(sizeof(bcastTimeplanInfo_t));
    if (!timePlanInfo)
    {
        logWarn(bcastScheduleLogName, "%s timePlanInfo malloc fail \n", __FUNCTION__);
        goto parseError;
    }
    
    timePlanInfo->uniqueId = confInfo->uniqueId;
    timePlanInfo->state = TIME_PLAN_ENDED;

    memset(&timePlan, 0, sizeof(timePlanInfo_t));
    timePlan.moduleName = bcastTimeplanName;
    if(confInfo->startTime)
    {
        uStrSafeCopy(timePlan.startTime, TIMEPLAN_TIEMSTR_LEN, confInfo->startTime);
    }
    if(confInfo->endTime)
    {
        uStrSafeCopy(timePlan.endTime, TIMEPLAN_TIEMSTR_LEN, confInfo->endTime);
    }
    timePlan.startCb = bcastScheduleStart;
    timePlan.endCb = bcastScheduleStop;
    timePlan.startParam = timePlanInfo->uniqueId;
    timePlan.endParam = timePlanInfo->uniqueId;
    timePlan.repeatType = confInfo->repeatType; 
    timePlan.startNowInTime = 1;
    timePlan.needRandom = FALSE;
                
    memset(dateList, 0, sizeof(dateList));
    if(confInfo->repeatDate)
    {
        dateNum = uStrListGet(confInfo->repeatDate, dateList, 32, 4, ';');
    }
    if (TIME_PLAN_REPAT_MONTHLY==timePlan.repeatType
        || TIME_PLAN_REPAT_NONE==timePlan.repeatType)
    {
        if (dateNum > 31 || dateNum<=0)
        {
            logWarn(bcastScheduleLogName, "%s month num %d fail \n", __FUNCTION__, dateNum);
            goto parseError;
        }
    }
    else if (TIME_PLAN_REPAT_WEEKLY==timePlan.repeatType)
    {
        if (dateNum > 7 || dateNum<=0)
        {
            logWarn(bcastScheduleLogName, "%s week num %d fail \n", __FUNCTION__, dateNum);
            goto parseError;
        }
    }
    else if (TIME_PLAN_REPAT_DAILY==timePlan.repeatType)
    {
        if (0 != dateNum)
        {
            logWarn(bcastScheduleLogName, "%s date num %d fail \n", __FUNCTION__, dateNum);
            goto parseError;
        }
    }

    cTime = time(NULL);
    localTime = localtime(&cTime);
    if (NULL == localTime)
    {
        logWarn(bcastScheduleLogName, "%s localtime get fail \n", __FUNCTION__);
        goto parseError;
    }

    uListAppend(bcastTimePlanInfoList, (addr_t)timePlanInfo);
    
    timePlanInfo->timePlanIdList = uListInit(FALSE);
    
    do
    {
        if (TIME_PLAN_REPAT_NONE == timePlan.repeatType)
        {
            memset(timePlan.startTime, 0, sizeof(timePlan.startTime));
            memset(timePlan.endTime, 0, sizeof(timePlan.endTime));
            snprintf(timePlan.startTime, TIMEPLAN_TIEMSTR_LEN, "%d-%s-%s", 
                localTime->tm_mon+1, dateList[i], confInfo->startTime);
            snprintf(timePlan.endTime, TIMEPLAN_TIEMSTR_LEN, "%d-%s-%s", 
                localTime->tm_mon+1, dateList[i], confInfo->endTime);
        }
        else
        {
            timePlan.repeatDate = atoi(dateList[i]);
        }
        timePlanId = uTimePlanAdd(&timePlan);
        uListAppend(timePlanInfo->timePlanIdList, timePlanId);
        i++;
    }while (i < dateNum && 0 < atoi(dateList[i]));  

    logInfo(bcastScheduleLogName, "%s add success index=%d uniqueId=%d \n", __FUNCTION__, index, confInfo->uniqueId);
    return OK;
    
parseError:
    logWarn(bcastScheduleLogName, "%s add error index=%d \n", __FUNCTION__, index);
    uIdReleaseModuleUniqueId(BCAST_TIMEPLAN_UNIQUE_ID, confInfo->uniqueId);
    confInfo->uniqueId = 0;
    uFree(timePlanInfo);
    return ERROR;
}

status_t bcastScheduleRemove(int32_t index)
{
    int32_t i=0;
    int32_t num = bcastConfTimeplanNumGet();
    bcastTimePlanConf_t *confInfo = NULL;
    bcastTimeplanInfo_t *timePlanInfo = NULL;
    int32_t timePlanId;

    logInfo(bcastScheduleLogName, "%s index %d \n", __FUNCTION__, index);
    confInfo = bcastConfTimeplanInfoGetByIndex(index, NULL);
    if (confInfo && confInfo->uniqueId>0)
    {
        i=0;
        while (!uListEol(bcastTimePlanInfoList, i))
        {
            timePlanInfo = uListGet(bcastTimePlanInfoList, i);
            if (timePlanInfo && timePlanInfo->uniqueId == confInfo->uniqueId)
            {
                if (timePlanInfo->timePlanIdList)
                {
                    while (!uListEol(timePlanInfo->timePlanIdList, 0))
                    {
                        timePlanId = (int32_t)uListRemove(timePlanInfo->timePlanIdList, 0);
                        uTimePlanDel(timePlanId);      
                    }
                }
                uIdReleaseModuleUniqueId(BCAST_TIMEPLAN_UNIQUE_ID, timePlanInfo->uniqueId);
                uListUninit(timePlanInfo->timePlanIdList);
                uListRemove(bcastTimePlanInfoList, i);
                uFree(timePlanInfo); 
                timePlanInfo = NULL;
                logInfo(bcastScheduleLogName, "%s index %d remove \n", __FUNCTION__, index);
                break;
            }
            i++;
        }
        confInfo->uniqueId = 0;
    }
    else
    {
        logInfo(bcastScheduleLogName, "%s index %d not need remove \n", __FUNCTION__, index);
    }
    
    return OK;
}

status_t bcastScheduleConfChange(int32_t index)
{
    logInfo(bcastScheduleLogName, "%s index %d \n", __FUNCTION__, index);
    
    bcastScheduleRemove(index);
    bcastScheduleAdd(index);
}

status_t bcastSchedulePauseAdd(bcastTimePlanPauseConfig_t *timePlanPauseConfig)
{
    timePlanPauseAdd_t pauseAddInfo;

    if (NULL == timePlanPauseConfig)
    {
        return ERROR;
    }
    if (FALSE == bcastConfigTimePlanPauseEnableGet())
    {
        logInfo(bcastScheduleLogName, "%s: timePlanPause pause not enable", __func__);
        return OK;
    }
    memset(&pauseAddInfo, 0, sizeof(timePlanPauseAdd_t));
    pauseAddInfo.pauseType = TIMEPLAN_PAUSE_TYPE_MODULE;
    pauseAddInfo.u.module.name = bcastTimeplanName;
    if(timePlanPauseConfig->startTime)
    {
        uStrSafeCopy(pauseAddInfo.startTime, sizeof(pauseAddInfo.startTime), timePlanPauseConfig->startTime);
    }
    if(timePlanPauseConfig->stopTime)
    {
        uStrSafeCopy(pauseAddInfo.endTime, sizeof(pauseAddInfo.endTime), timePlanPauseConfig->stopTime);
    }
    timePlanPauseConfig->pauseId = uTimePlanPauseAdd(&pauseAddInfo);
    printf(" add success  pauseId=%d \n", timePlanPauseConfig->pauseId);
    return ERROR;
}

status_t bcastSchedulePauseDel(bcastTimePlanPauseConfig_t *timePlanPauseConfig)
{
    timePlanPauseDel_t pauseDelInfo;
    if (NULL == timePlanPauseConfig)
    {
         return ERROR;
    }
    memset(&pauseDelInfo, 0, sizeof(pauseDelInfo));
    pauseDelInfo.pauseType = TIMEPLAN_PAUSE_TYPE_MODULE;
    pauseDelInfo.u.module.name = bcastTimeplanName;
    pauseDelInfo.pauseId = timePlanPauseConfig->pauseId;
    uTimePlanPauseDel(&pauseDelInfo);
    timePlanPauseConfig->pauseId = 0;
    printf(" del success pauseId = %d \n", timePlanPauseConfig->pauseId);
    return OK;
}

status_t bcastScheduleInit()
{
    int32_t i = 1;
    
    int32_t j = 1;
    int32_t num = bcastConfTimeplanNumGet();
    int32_t pauseTpNum = bcastConfTimeplanPauseNumGet();
    bcastTimePlanPauseConfig_t *timePlanPauseTable;

    logInfo(bcastScheduleLogName, "%s num %d pauseTpNum %d \n", __FUNCTION__, num,pauseTpNum);
    bcastTimePlanInfoList = uListInit(TRUE);
    uIdRegisterUniqueIdModule(BCAST_TIMEPLAN_UNIQUE_ID, 1, BCAST_TIMEPLAN_MAX_ID);

    while (j <= pauseTpNum)
    {
        timePlanPauseTable = bcastConfTimeplanPauseInfoGetByIndex(j,NULL);
        if(timePlanPauseTable)
        {
            bcastSchedulePauseAdd(timePlanPauseTable);
        }
        j++;
    }
    while (i <= num)
    {
        bcastScheduleAdd(i);
        i++;
    }

    return OK;
}

