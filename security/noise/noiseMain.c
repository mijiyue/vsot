/**
 * @file nosieMain.c
 * @brief nosie模块主处理函数
 * @author JI.Li 
 */

#include "noiseApi.h"
#include "securityApi.h"
#include "noiseConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"
#include "imUtils.h"
#include "cfmApi.h"
#include "imDeviceApi.h"
#include "imApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    int32_t ringTimerId;          //喧哗报警时间
    int32_t intervalTimerId;      //喧哗报警间隔周期
    noiseStatusType_e gNoiseAlarmStatus;   //noise的阶段状态
}noiseInfo_t;

STATIC noiseInfo_t gNoiseInfo;
STATIC char *gNoiseLogName = "vsot.noise.main";

STATIC status_t imSecurityNoiseAlarmFree(ulist_t * dbList)
{
    int32_t temp = 0;
    int32_t pos = 0;
    float *dbPtr = NULL;

    temp = uListSize(dbList);
    if (temp > 0)
    {
        while (!uListEol(dbList, pos))
        {
            dbPtr = (float *)uListGet(dbList, pos);
            if(dbPtr)
            {
                uFree(dbPtr);
                dbPtr = NULL;
                uListRemove(dbList, pos);
            }
            else
            {
                pos++;
            }
        }
    }
    else
    {
        return ERROR;
    }

    return OK;
}

STATIC status_t imSecurityNoiseAlarmCloseProcess()
{
    gNoiseInfo.gNoiseAlarmStatus = NOISE_STATE_STOP;
    
    if(gNoiseInfo.ringTimerId > 0)
    {
        imRingToneStop(IM_TONE_NOISE_ALARM);
        uTimerDel(gNoiseInfo.ringTimerId);
        gNoiseInfo.ringTimerId = 0;
    }

    if(gNoiseInfo.intervalTimerId > 0)
    {
        uTimerDel(gNoiseInfo.intervalTimerId);
        gNoiseInfo.intervalTimerId = 0;
    }

    return OK;
}

STATIC status_t imSecurityNoiseAlarmCheckWorkStatus()
{
    cfmPhoneState_e phone = PHONE_STATE_IDLE;

    phone = getPhoneState();

    if(imRingStateGet() || phone != PHONE_STATE_IDLE)
    {
        return FALSE;
    }
    
    return TRUE;
}

void imSecurityNoiseAlarmStopWork()
{
    if(FALSE == noiseConfigAlarmEnableGet())
    {
        return;
    }
    
    logWarn(gNoiseLogName, "%s: noise alarm stop work,status now is [%d].", __func__,gNoiseInfo.gNoiseAlarmStatus);
    gNoiseInfo.gNoiseAlarmStatus = NOISE_STATE_STOP;

    if(gNoiseInfo.intervalTimerId > 0)
    {
        uTimerDel(gNoiseInfo.intervalTimerId);
        gNoiseInfo.intervalTimerId = 0;
        return;
    }
}

void imSecurityNoiseAlarmStartWork()
{
    if(FALSE == noiseConfigAlarmEnableGet())
    {
        return;
    }

    if(TRUE == imSecurityNoiseAlarmCheckWorkStatus())
    {
        logWarn(gNoiseLogName, "%s: noise alarm start work.", __func__);
        if(gNoiseInfo.ringTimerId > 0)
        {
            imRingToneStop(IM_TONE_NOISE_ALARM);
            uTimerDel(gNoiseInfo.intervalTimerId);
            gNoiseInfo.ringTimerId = 0;
        }

        if(gNoiseInfo.intervalTimerId > 0)
        {
            /*do nothing*/
        }
        else
        {
            gNoiseInfo.intervalTimerId = uTimerAddSec((void*)imSecurityNoiseAlarmeIntervalTimeOutInform, NULL, noiseConfigAlarmIntervalGet()*60);
        }
    }
    else
    {
        /*do nothing*/
    }
}

void imSecurityNoiseAlarmEnableByCfg(bool_t enable)
{
    if(enable)
    {
        if(gNoiseInfo.gNoiseAlarmStatus == NOISE_STATE_STOP)
        {
            gNoiseInfo.gNoiseAlarmStatus = NOISE_STATE_START;
            imSecurityNoiseAlarmStartProcess();
        }
    }
    else
    {
        imSecurityNoiseAlarmCloseProcess();
    }
}

status_t imSecurityNoiseAlarmIntervalTimeOutProcess()
{
    if(gNoiseInfo.intervalTimerId == 0)
    {
        logWarn(gNoiseLogName, "%s: now is call or ring.", __func__);
        return ERROR;
    }
    
    logWarn(gNoiseLogName, "%s: end of interval time,start receive the db.", __func__);

    gNoiseInfo.intervalTimerId = 0;
    gNoiseInfo.gNoiseAlarmStatus = NOISE_STATE_START;
    imSecurityNoiseAlarmStartProcess();
    return OK;
}

status_t imSecurityNoiseAlarmTimeOutProcess(int32_t status)
{
    int intervalTime = 0;

    imRingToneStop(IM_TONE_NOISE_ALARM);
    gNoiseInfo.ringTimerId = 0;

    if(gNoiseInfo.gNoiseAlarmStatus == NOISE_STATE_STOP && status)
    {
        return ERROR;
    }
    
    logWarn(gNoiseLogName, "%s: noice alarm work end,opening interval timer.", __func__);

    intervalTime = noiseConfigAlarmIntervalGet()*60;
    if(gNoiseInfo.intervalTimerId > 0)
    {
        /*do nothing*/
    }
    else
    {
        gNoiseInfo.intervalTimerId = uTimerAddSec((void*)imSecurityNoiseAlarmeIntervalTimeOutInform, NULL, intervalTime);
    }

    return OK;
}


STATIC status_t imSecurityNoiseAlarmSendSmsProcess()
{
    char number[E164_LEN_MAX];
    int32_t line = 0;

    memset(number, 0, sizeof(number));
    
    securityConfigGetServerAddr(number, sizeof(number));
    if(0 == strlen(number))
    {
        vSotDebug(gNoiseLogName, "addr not enable\n");
        return OK;
    }

    if(-1 == imNumberIsIp(number))
    {
        line = cfmFirstVaildLineGet();
    }
    else
    {
        line = 0;
    }

    return imSecuritySmsSendRequest(NULL, line, number, NULL);
}

status_t imSecurityAlarmDsskeyTriggerProcess()
{
    int dsskey = 0;
    vCoreKey_e key = KEY_DSSKEY;

    dsskey = noiseConfigAlarmDsskeyIndexGet();
    if(dsskey > 0)
    {
        dmKeyGenerateJob(key + dsskey);
    }

    return OK;
}

STATIC status_t imSecurityNoiseAlarmRingPlayProcess()
{
    char ringName[FILE_NAME_LEN_MAX] = {0};

    memset(ringName,0,sizeof(ringName));
    noiseConfigAlarmRingGet(ringName, sizeof(ringName));

    if (TRUE == imSecurityCheckRingNameIsValid(ringName))
    {
        imRingTonePlay(IM_TONE_NOISE_ALARM, ringName, NULL);
    }
    else
    {
        return FALSE;
    }

    return TRUE;
}

STATIC status_t imSecurityNoiseAlarmTriggerProcess()
{
    logWarn(gNoiseLogName, "%s: noice alarm work start", __func__);
    int32_t status = 0;
    
    if(noiseConfigAlarmMsgEnableGet())
    {
        imSecurityNoiseAlarmSendSmsProcess();
    }

    imSecurityAlarmDsskeyTriggerProcess();

    status = imSecurityNoiseAlarmRingPlayProcess();
    
    if(gNoiseInfo.ringTimerId > 0)
    {
        /*do nothig*/
    }
    else
    {
        gNoiseInfo.ringTimerId = uTimerAddSec((void*)imSecurityNoiseAlarmRingToneTimeOutInform, status, securityConfigGetRingToneDuration());
    }

    return OK;
}

STATIC status_t imSecurityNoiseAlarmCheckDbProcess(ulist_t * dbList)
{
    float *dbTemp = NULL;
    int32_t count = 0,i = 0,db = 0;
    double expma = 0;

    int32_t defaultDb = noiseConfigAlarmDecibelGet();

    dbTemp = (float *)uMalloc(sizeof(float));

    if(dbTemp)
    {
        *dbTemp = imSecurityNoiseAlarmDbGet() + 106;
        uListAppend(dbList, (addr_t)dbTemp);
    }

    dbTemp = NULL;

    count = uListSize(dbList);
    if(count < noiseConfigAlarmDurationGet()*100)
    {
        return ERROR;
    }
    else
    {
        i = 0;
        while(i < count)
        {
           dbTemp = (float *)uListGet(dbList, i);
           if(dbTemp)
           {
               expma = ((2*(*dbTemp) + i*expma)/(i + 2));/* [2*X+(N+1)*Y]/(N+1) */
           }
           i++;
        }

        db = (int)(expma+0.5);

        if(db >= defaultDb)
        {
            logDebug(gNoiseLogName, "%s: expma db is [%d].", __func__, db);
            return OK;
        }

        dbTemp = uListRemove(dbList, 0);
        if(dbTemp)
        {
            uFree(dbTemp);
            dbTemp = NULL;
        }
    }

    return ERROR;
}

status_t imSecurityNoiseAlarmStateChangedProcess(noiseStatusType_e status)
{
    if(gNoiseInfo.gNoiseAlarmStatus == NOISE_STATE_START)
    {
        gNoiseInfo.gNoiseAlarmStatus = NOISE_STATE_STOP;
        imSecurityNoiseAlarmTriggerProcess();
    }
    else
    {
        logWarn(gNoiseLogName, "%s: noice alarm stop", __func__);
    }
}

void noiseAlarmTaskEntry()
{
    int32_t ret = 0;
    ulist_t *dbList = NULL;

    imSecurityNoiseAlarmEnableSet(TRUE);
    
    logWarn(gNoiseLogName, "%s: noice alarm start recv db.", __func__);
    dbList = uListInit(0);

    while(1)
    {
        usleep(10000);
        if (FALSE == noiseConfigAlarmEnableGet() || FALSE == imSecurityNoiseAlarmCheckWorkStatus())
        {
            logWarn(gNoiseLogName, "%s: noice alarm not enable,or call ring.", __func__);
            imSecurityNoiseAlarmEnableSet(FALSE);
            imSecurityNoiseAlarmFree(dbList);
            uListUninit(dbList);
            break;
        }

        if(gNoiseInfo.gNoiseAlarmStatus == NOISE_STATE_START)
        {
            ret = imSecurityNoiseAlarmCheckDbProcess(dbList);
            if(OK == ret)
            {
                uEventRaise("IM_EVENT_NOISE_CHANGED", &ret, sizeof(int32_t));
                imSecurityNoiseAlarmFree(dbList);
            }
        }
        else
        {
            imSecurityNoiseAlarmEnableSet(FALSE);
            imSecurityNoiseAlarmFree(dbList);
            uListUninit(dbList);
            logWarn(gNoiseLogName, "%s exit: noice alarm status is [%d]", __func__, gNoiseInfo.gNoiseAlarmStatus);
            break;
        }
    }
}

status_t imSecurityNoiseAlarmStartProcess()
{
    if (FALSE == noiseConfigAlarmEnableGet() || FALSE == imSecurityNoiseAlarmCheckWorkStatus())
    {
        logWarn(gNoiseLogName, "%s: noice alarm not enable", __func__);
        imSecurityNoiseAlarmEnableSet(FALSE);
        return ERROR;
    }

    if(gNoiseInfo.gNoiseAlarmStatus == NOISE_STATE_START)
    {
        taskSpawn("noiseAlarmTask", 90, 0, 8*1024, (FUNCPTR)noiseAlarmTaskEntry, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    }

    return OK;
}

void noiseMoudleInit()
{
    memset(&gNoiseInfo, 0, sizeof(noiseInfo_t));

    noiseConfigModuleInit();

    if (noiseConfigAlarmEnableGet())
    {
        gNoiseInfo.gNoiseAlarmStatus = NOISE_STATE_START;

        if(gNoiseInfo.intervalTimerId > 0)
        {
            /*do nothing*/
        }
        else
        {
            gNoiseInfo.intervalTimerId = uTimerAddSec((void*)imSecurityNoiseAlarmeIntervalTimeOutInform, NULL, noiseConfigAlarmIntervalGet());
        }
    }
    else
    {
        gNoiseInfo.gNoiseAlarmStatus = NOISE_STATE_STOP;
    }

    vSotDebug(gNoiseLogName, "noiseMoudle init finished.");
}

void noiseMoudleUninit()
{
    noiseConfigModuleUninit();
}


