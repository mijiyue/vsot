/**
 * @file egsMain.c
 * @brief EGS 主处理模块
 * @author Candy 2020-03-30
 */
 
#include "egsConfig.h"
#include "egsMain.h"
#include "egsDbApi.h"
#include "egsApi.h"

#include "logApi.h"
#include "uString.h"
#include "uEvent.h"
#include "uTimer.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "osaSem.h"
#include "coreKeyDefs.h"
#include "uMem.h"
#include "mtHttp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/**
 * @brief 注册到CFM模块的名字
 */
#define EGSCALL_REGISTER_CFM_NAME    "egs"


STATIC MSG_Q_ID gEgsMsgQ = NULL;
STATIC bool_t gEgsInitialized = FALSE;
STATIC egsContext_t gEgsContext;
STATIC egsRelayCtrCb gEgsRelayCtrCb = NULL;
STATIC egsRelayStatusGetCb gEgsRelayStatusGetCb = NULL;
STATIC egsRelayStatusGetCb gEgsDoorSensorStatusGetCb = NULL;


STATIC char *egsMainLogName = "egs.main";

STATIC char *egsEventToString(egsEventType_e event)
{    
    switch(event)
    {
        case EGS_EVENT_TIMER:        return "timer";
        case EGS_EVENT_DTMF_RECV:    return "dtmf";
        case EGS_EVENT_CALL_CHANGED: return "call";
        case EGS_EVENT_CARD_RECV:    return "card";
        case EGS_EVENT_URI_RECV:     return "uri recv";
        case EGS_EVENT_RELAY_OPEN:   return "relay open";
        case EGS_EVENT_RELAY_CLOSE:  return "relay close";
        default:  return "invalid event";
    }
}

/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
STATIC status_t egsMsgSend(egsMsgInfo_t *msg)
{
    if (!gEgsMsgQ)
    {
        logWarn(egsMainLogName, "msgQ is Null.\n");
        return ERROR;
    }
    
    return msgQSend(gEgsMsgQ, (char *)msg, sizeof(egsMsgInfo_t), NO_WAIT, MSG_PRI_NORMAL);;
}

STATIC bool_t egsIsDtmfCheck(vCoreKey_e key)
{
    switch(key)
    {
        case KEY_0:
        case KEY_1:
        case KEY_2:
        case KEY_3:
        case KEY_4:
        case KEY_5:
        case KEY_6:
        case KEY_7:
        case KEY_8:
        case KEY_9:
        case KEY_STAR:
        case KEY_POUND:
            return TRUE;
        default:
            return FALSE;
    }
}

STATIC bool_t egsTimeProfileCheck(egsProfileInfo_t *info)
{
    time_t curTime,startTime,endTime;
    struct tm *localTime = NULL;
    int32_t sHour,sMinute,eHour,eMinute;
    char dataList[31][2];
    int32_t num=0,i=0;
    bool_t ret = FALSE;
    int data;

    if (NULL == info)
    {
        return FALSE;
    }

    curTime = time(NULL);
    localTime = localtime(&curTime);
    if (NULL == localTime)
    {
        return FALSE;
    }

    if (info->type == EGS_PROFILE_REPAT_NONE)
    {
        /*暂没考虑*/
    }
    else if (info->type != EGS_PROFILE_REPAT_DAILY)
    {
        num = uStrListGet(info->date, dataList, 31, 2, ';');
        if (num == 0)
        {
            return FALSE;
        }
        
        if (info->type == EGS_PROFILE_REPAT_WEEKLY)
        {
            data = localTime->tm_wday;/*0~6*/
        }
        else if (info->type == EGS_PROFILE_REPAT_MONTHLY)
        {
            data = localTime->tm_mday;/*1~31*/
        }
        
        while(i < num)
        {
            if (atoi(dataList[i]) == data)
            {
                break;
            }
            i++;
        }
        
        if (i==num)
        {
            return FALSE;
        }
    }
    
    sscanf(info->sTime,"%2d:%2d", &sHour, &sMinute);
    sscanf(info->eTime,"%2d:%2d", &eHour, &eMinute);
    localTime->tm_hour = sHour;
    localTime->tm_min = sMinute;
    startTime = mktime(localTime);
    localTime->tm_hour = eHour;
    localTime->tm_min = eMinute;
    endTime = mktime(localTime);
    if (endTime < startTime) /* 配置时间允许跨天 比如 9:00~2:00 */
    {
        endTime += (24*3600);
    }
    
    if (curTime>=startTime && curTime<=endTime)
    {
        return TRUE;
    }

    return FALSE;
}


STATIC status_t egsDtmfInputClear()
{
    logDebug(egsMainLogName, "%s \n", __FUNCTION__);
    if (gEgsContext.dtmfTimerId > 0)
    {
        uTimerDel(gEgsContext.dtmfTimerId);
        gEgsContext.dtmfTimerId = 0;
    }
    gEgsContext.callChan = EGS_CHAN_LOCAL_INPUT;
    memset(gEgsContext.dtmfBuf, 0, sizeof(gEgsContext.dtmfBuf));
    memset(gEgsContext.number, 0, sizeof(gEgsContext.number));
    return OK;
}

STATIC status_t egsTimeOutInform(egsTimerType_e type)
{
    egsMsgInfo_t msg;

    logDebug(egsMainLogName, "%s type=%d !\n", __FUNCTION__, type);
    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_TIMER;
    msg.u.timerExpire.type = type;
    
    egsMsgSend(&msg);

    return OK;
}

STATIC status_t egsRelayCtrl(egsRelay_e index, int on)
{
    logDebug(egsMainLogName, "%s index=%d,on=%d\n", __FUNCTION__, index, on);
    
    if (index<EGS_RELAY_1 && index>=EGS_RELAY_MAX)
    {
        logError(egsMainLogName, "%s index error !\n", __FUNCTION__);
        return ERROR;
    }
    
    if (gEgsRelayCtrCb)
    {
        gEgsRelayCtrCb(index, on);
    }
}

int32_t egsRelayStatus(egsRelay_e index)
{
    if (index<EGS_RELAY_1 && index>=EGS_RELAY_MAX)
    {
        logError(egsMainLogName, "%s index error !\n", __FUNCTION__);
        return ERROR;
    }
    
    if (gEgsRelayStatusGetCb)
    {
        return gEgsRelayStatusGetCb(index);
    }
}

int32_t egsDoorSensorStatus(egsRelay_e index)
{
    if (index<EGS_RELAY_1 && index>=EGS_RELAY_MAX)
    {
        logError(egsMainLogName, "%s index error !\n", __FUNCTION__);
        return ERROR;
    }
    
    if (gEgsDoorSensorStatusGetCb)
    {
        return gEgsDoorSensorStatusGetCb(index);
    }
}


STATIC void egsDoorOpenSuccessTonePlay(doorOpenType_e type)
{
    
}

STATIC void egsDoorOpenFailedTonePlay(doorOpenType_e type)
{
    
}

STATIC void egsDoorCloseTonePlay()
{
    
}

STATIC void egsDoorOpenProcess(egsDoorOpenInfo_t *openInfo)
{
    egsLogsInfo_t logsInfo;
    int32_t saveLogs = 1;

    if (NULL == openInfo)
    {
        return ;
    }

    logDebug(egsMainLogName, "%s always=%d,result=%d,type=%d,index=%d,name=%s,extra=%s\n", 
        __FUNCTION__,openInfo->isAlways,openInfo->result,openInfo->type,openInfo->relayIndex,
        openInfo->userName,openInfo->extra);
    
    memset(&logsInfo, 0, sizeof(egsLogsInfo_t));
    logsInfo.openType = openInfo->type;
    logsInfo.openTime = time(NULL);
    uStrSafeCopy(logsInfo.userName, EGS_USERNAME_MAX_LEN, openInfo->userName);
    uStrSafeCopy(logsInfo.extra, EGS_EXTRA_DATA_LEN, openInfo->extra);
    if (openInfo->result == DOOR_OPEN_SUCCESS)
    {
        if ((openInfo->relayIndex==EGS_RELAY_1 || openInfo->relayIndex==EGS_RELAY_ALL))
        {
            if (openInfo->isAlways)
            {
                if (gEgsContext.alwaysOpen)
                {
                    if (gEgsContext.alwaysIndex == EGS_RELAY_2)
                    {
                        gEgsContext.alwaysIndex = EGS_RELAY_ALL;
                    }
                }
                else
                {
                    gEgsContext.alwaysOpen = 1;
                    gEgsContext.alwaysIndex = EGS_RELAY_1;
                }
                egsRelayCtrl(EGS_RELAY_1, 1);
                logDebug(egsMainLogName, "%s relay1 always open\n", __FUNCTION__);
                if (gEgsContext.relayTimerId[EGS_RELAY_1] > 0)
                {
                    uTimerDel(gEgsContext.relayTimerId[EGS_RELAY_1]);
                    gEgsContext.relayTimerId[EGS_RELAY_1] = 0;
                }
                logsInfo.relay = EGS_RELAY_1;
                logsInfo.openResult = DOOR_OPEN_SUCCESS;
                egsLogsInfoAdd(&logsInfo);
                egsDoorOpenSuccessTonePlay(openInfo->type);
            }
            else if (!gEgsContext.alwaysOpen || (gEgsContext.alwaysOpen && gEgsContext.alwaysIndex==EGS_RELAY_2))
            {
                if (egsConfigRelay1SwitchModeGet()==RELAY_SWITCH_MODE_BISTABLE && egsRelayStatus(EGS_RELAY_1)==EGS_LOCK_STAUS_OPEN)
                {
                    logDebug(egsMainLogName, "%s relay1 bisatble close\n", __FUNCTION__);
                    egsRelayCtrl(EGS_RELAY_1, 0);
                    egsDoorCloseTonePlay();
                }
                else
                {
                    logDebug(egsMainLogName, "%s relay1 open\n", __FUNCTION__);
                    egsRelayCtrl(EGS_RELAY_1, 1);
                    if (gEgsContext.relayTimerId[EGS_RELAY_1] > 0)
                    {
                        uTimerRefreshSec(gEgsContext.relayTimerId[EGS_RELAY_1], egsConfigRelay1DurationGet());
                    }
                    else
                    {
                        gEgsContext.relayTimerId[EGS_RELAY_1] = uTimerAddSec(egsTimeOutInform, EGS_TIMER_RELAY_OPEN1, egsConfigRelay1DurationGet());
                    }
                    logsInfo.relay = EGS_RELAY_1;
                    logsInfo.openResult = DOOR_OPEN_SUCCESS;
                    egsLogsInfoAdd(&logsInfo);
                    egsDoorOpenSuccessTonePlay(openInfo->type);
                }
            }
        }

        if ((openInfo->relayIndex==EGS_RELAY_2 || openInfo->relayIndex==EGS_RELAY_ALL))
        {
            if (openInfo->isAlways)
            {
                if (gEgsContext.alwaysOpen)
                {
                    if (gEgsContext.alwaysIndex == EGS_RELAY_1)
                    {
                        gEgsContext.alwaysIndex = EGS_RELAY_ALL;
                    }
                }
                else
                {
                    gEgsContext.alwaysOpen = 1;
                    gEgsContext.alwaysIndex = EGS_RELAY_2;
                }
                logDebug(egsMainLogName, "%s relay2 always open\n", __FUNCTION__);
                egsRelayCtrl(EGS_RELAY_2, 1);
                if (gEgsContext.relayTimerId[EGS_RELAY_2] > 0)
                {
                    uTimerDel(gEgsContext.relayTimerId[EGS_RELAY_2]);
                    gEgsContext.relayTimerId[EGS_RELAY_2] = 0;
                }
                logsInfo.relay = EGS_RELAY_2;
                logsInfo.openResult = DOOR_OPEN_SUCCESS;
                egsLogsInfoAdd(&logsInfo);
                egsDoorOpenSuccessTonePlay(openInfo->type);
            }
            else if (!gEgsContext.alwaysOpen || (gEgsContext.alwaysOpen && gEgsContext.alwaysIndex==EGS_RELAY_1))
            {
                if (egsConfigRelay2SwitchModeGet()==RELAY_SWITCH_MODE_BISTABLE && egsRelayStatus(EGS_RELAY_2)==EGS_LOCK_STAUS_OPEN)
                {
                    logDebug(egsMainLogName, "%s relay2 bisatble close\n", __FUNCTION__);
                    egsRelayCtrl(EGS_RELAY_2, 0);
                    egsDoorCloseTonePlay();
                }
                else
                {
                    logDebug(egsMainLogName, "%s relay2 open\n", __FUNCTION__);
                    egsRelayCtrl(EGS_RELAY_2, 1);
                    if (gEgsContext.relayTimerId[EGS_RELAY_2] > 0)
                    {
                        uTimerRefreshSec(gEgsContext.relayTimerId[EGS_RELAY_2], egsConfigRelay2DurationGet());
                    }
                    else
                    {
                        gEgsContext.relayTimerId[EGS_RELAY_2] = uTimerAddSec(egsTimeOutInform, EGS_TIMER_RELAY_OPEN2, egsConfigRelay2DurationGet());
                    }
                    logsInfo.relay = EGS_RELAY_2;
                    logsInfo.openResult = DOOR_OPEN_SUCCESS;
                    egsLogsInfoAdd(&logsInfo);
                    egsDoorOpenSuccessTonePlay(openInfo->type);
                }
            }
        }
    }
    else
    {
        if ((openInfo->relayIndex==EGS_RELAY_1 || openInfo->relayIndex==EGS_RELAY_ALL))
        {
            logsInfo.relay = EGS_RELAY_1;
            logsInfo.openResult = DOOR_OPEN_FAILED;
            egsLogsInfoAdd(&logsInfo);
            egsDoorOpenFailedTonePlay(openInfo->type);
        }

        if ((openInfo->relayIndex==EGS_RELAY_2 || openInfo->relayIndex==EGS_RELAY_ALL))
        {
            logsInfo.relay = EGS_RELAY_2;
            logsInfo.openResult = DOOR_OPEN_FAILED;
            egsLogsInfoAdd(&logsInfo);
            egsDoorOpenFailedTonePlay(openInfo->type);
        }
    }
}

STATIC void egsDoorCloseProcess(egsDoorOpenInfo_t *closeInfo)
{
    if (NULL == closeInfo)
    {
        return ;
    }
    
    logDebug(egsMainLogName, "%s type=%d,index=%d\n", __FUNCTION__,closeInfo->type,closeInfo->relayIndex);
    if ((closeInfo->relayIndex==EGS_RELAY_1 || closeInfo->relayIndex==EGS_RELAY_ALL))
    {
        if (gEgsContext.alwaysOpen && (gEgsContext.alwaysIndex==EGS_RELAY_1 || gEgsContext.alwaysIndex==EGS_RELAY_ALL))
        {
            if (closeInfo->type == DOOR_OPEN_TYPE_WEB) /*只有此方式可以关闭持续打开的门*/
            {
                logDebug(egsMainLogName, "%s %d relay1 close\n", __FUNCTION__, __LINE__);
                egsRelayCtrl(EGS_RELAY_1, 0);
                if (gEgsContext.relayTimerId[EGS_RELAY_1] > 0)
                {
                    uTimerDel(gEgsContext.relayTimerId[EGS_RELAY_1]);
                    gEgsContext.relayTimerId[EGS_RELAY_1] = 0;
                }
                egsDoorCloseTonePlay();
                if (gEgsContext.alwaysIndex == EGS_RELAY_1)
                {
                    gEgsContext.alwaysOpen = 0;
                    gEgsContext.alwaysIndex = EGS_RELAY_INVALID;
                }
                else
                {
                    gEgsContext.alwaysIndex = EGS_RELAY_2;
                }
            }
        }
        else if (!gEgsContext.alwaysOpen || (gEgsContext.alwaysOpen && gEgsContext.alwaysIndex==EGS_RELAY_2))
        {
            logDebug(egsMainLogName, "%s %d relay1 close\n", __FUNCTION__, __LINE__);
            egsRelayCtrl(EGS_RELAY_1, 0);
            if (gEgsContext.relayTimerId[EGS_RELAY_1] > 0)
            {
                uTimerDel(gEgsContext.relayTimerId[EGS_RELAY_1]);
                gEgsContext.relayTimerId[EGS_RELAY_1] = 0;
            }
            egsDoorCloseTonePlay();
        }
    }

    if ((closeInfo->relayIndex==EGS_RELAY_2 || closeInfo->relayIndex==EGS_RELAY_ALL))
    {
        if (gEgsContext.alwaysOpen && (gEgsContext.alwaysIndex==EGS_RELAY_2 || gEgsContext.alwaysIndex==EGS_RELAY_ALL))
        {
            if (closeInfo->type == DOOR_OPEN_TYPE_WEB) /*只有此方式可以关闭持续打开的门*/
            {
                logDebug(egsMainLogName, "%s %d relay2 close\n", __FUNCTION__, __LINE__);
                egsRelayCtrl(EGS_RELAY_2, 0);
                if (gEgsContext.relayTimerId[EGS_RELAY_2] > 0)
                {
                    uTimerDel(gEgsContext.relayTimerId[EGS_RELAY_2]);
                    gEgsContext.relayTimerId[EGS_RELAY_2] = 0;
                }
                egsDoorCloseTonePlay();
                if (gEgsContext.alwaysIndex == EGS_RELAY_2)
                {
                    gEgsContext.alwaysOpen = 0;
                    gEgsContext.alwaysIndex = EGS_RELAY_INVALID;
                }
                else
                {
                    gEgsContext.alwaysIndex = EGS_RELAY_1;
                }
            }
        }
        else if (!gEgsContext.alwaysOpen || (gEgsContext.alwaysOpen && gEgsContext.alwaysIndex==EGS_RELAY_1))
        {
            logDebug(egsMainLogName, "%s %d relay2 close\n", __FUNCTION__, __LINE__);
            egsRelayCtrl(EGS_RELAY_2, 0);
            if (gEgsContext.relayTimerId[EGS_RELAY_2] > 0)
            {
                uTimerDel(gEgsContext.relayTimerId[EGS_RELAY_2]);
                gEgsContext.relayTimerId[EGS_RELAY_2] = 0;
            }
            egsDoorCloseTonePlay();
        }
    }
}

STATIC status_t egsDtmfReceivedProcess(egsDtmfRecvInfo_t *dtmfInfo)
{
    egsAccessResult_e dbRes = EGS_ACCESS_EXEC_ERROR;
    int32_t inputLen = 0;
    egsPwdInfo_t pwdInfo;
    egsProfileInfo_t profileInfo;
    doorOpenResult_e openResult = DOOR_OPEN_FAILED;
    egsDoorOpenInfo_t openInfo;

    if (NULL == dtmfInfo)
    {
        logDebug(egsMainLogName, "%s empty info \n", __FUNCTION__);
        return ERROR;
    }

    logDebug(egsMainLogName, "%s dtmf=%c,chan=%d,number=%s\n", 
        __FUNCTION__, dtmfInfo->dtmf, dtmfInfo->chan, dtmfInfo->number);
    
    memset(&pwdInfo, 0, sizeof(egsPwdInfo_t));
    memset(&openInfo, 0, sizeof(egsDoorOpenInfo_t));
    if (gEgsContext.dtmfTimerId > 0)
    {
        uTimerDel(gEgsContext.dtmfTimerId);
        gEgsContext.dtmfTimerId = 0;
    }
     
    if (dtmfInfo->chan != gEgsContext.callChan)
    {
        logDebug(egsMainLogName, "%s refresh \n", __FUNCTION__);
        egsDtmfInputClear();
        gEgsContext.callChan = dtmfInfo->chan;
        uStrSafeCopy(gEgsContext.number, E164_LEN_MAX, dtmfInfo->number);
    }
     
    if ('#' == dtmfInfo->dtmf)
    {
        if (strlen(gEgsContext.dtmfBuf) == 0)
        {
            logDebug(egsMainLogName, "%s dtmfBuf is empty \n", __FUNCTION__);
            return ERROR;
        }
        else
        {
            logDebug(egsMainLogName, "%s Fixed character \n", __FUNCTION__);
            if (dtmfInfo->chan == EGS_CHAN_LOCAL_INPUT)
            {
                dbRes = egsLocalPwdInfoGet(gEgsContext.dtmfBuf, &pwdInfo);
            }
            else
            {
                dbRes = egsRemotePwdInfoGet(gEgsContext.dtmfBuf, dtmfInfo->number, &pwdInfo);
            }
        }
    }
    else
    {
        inputLen = strlen(gEgsContext.dtmfBuf);
        gEgsContext.dtmfBuf[inputLen] = dtmfInfo->dtmf;
        inputLen++;
        if (inputLen>=egsConfigFixedPwdLenGet() || inputLen>=EGS_DTMF_MAX_LEN-1)
        {
            logDebug(egsMainLogName, "%s fixed length \n", __FUNCTION__);
            if (dtmfInfo->chan == EGS_CHAN_LOCAL_INPUT)
            {
                dbRes = egsLocalPwdInfoGet(gEgsContext.dtmfBuf, &pwdInfo);
            }
            else
            {
                dbRes = egsRemotePwdInfoGet(gEgsContext.dtmfBuf, dtmfInfo->number, &pwdInfo);
            }
        }
        else
        {
            logDebug(egsMainLogName, "%s start timer \n", __FUNCTION__);
            if (dtmfInfo->chan == EGS_CHAN_LOCAL_INPUT)
            {
                gEgsContext.dtmfTimerId = uTimerAdd((void*)egsTimeOutInform, EGS_TIMER_DTMF_LOCAL, EGS_DTMF_INPUT_TIMEOUT);
            }
            else
            {
                gEgsContext.dtmfTimerId = uTimerAdd((void*)egsTimeOutInform, EGS_TIMER_DTMF_REMOTE, EGS_DTMF_INPUT_TIMEOUT);
            }
            return OK;
        }
    }
    
    logDebug(egsMainLogName, "%s dbRes=%d \n", __FUNCTION__, dbRes); 

    if (dbRes == EGS_ACCESS_EXEC_SUCCESS)
    {
        if (pwdInfo.status == EGS_TABLE_PERIOD)
        {
            int i=0,num=0;
            char dataList[EGS_PROFILE_ARRAY_NUM][EGS_USERNAME_MAX_LEN];

            num = uStrListGet(pwdInfo.profile, dataList, EGS_PROFILE_ARRAY_NUM, EGS_USERNAME_MAX_LEN, ';');
            while (i < num)
            {
                memset(&profileInfo, 0, sizeof(egsProfileInfo_t));
                if (egsProfileInfoGetByName(dataList[i], &profileInfo)==EGS_ACCESS_EXEC_SUCCESS)
                {
                    if (egsTimeProfileCheck(&profileInfo))
                    {
                        openResult = DOOR_OPEN_SUCCESS;
                        if (pwdInfo.times > 0)
                        {
                            pwdInfo.times--;
                            if (pwdInfo.times == 0)
                            {
                                pwdInfo.status = EGS_TABLE_DISABLE;
                            }
                            egsPwdInfoSetById(&pwdInfo, pwdInfo.id);
                        }
                        break;
                    }
                    else
                    {
                        logDebug(egsMainLogName, "%s [%s] Not valid time \n", __FUNCTION__, dataList[i]); 
                    }
                }
                i++;
            }
        }
        else if (pwdInfo.status == EGS_TABLE_ENABLE)
        {
            openResult = DOOR_OPEN_SUCCESS;
        }

        openInfo.result = openResult;
        openInfo.relayIndex = pwdInfo.relay;
        uStrSafeCopy(openInfo.userName, EGS_USERNAME_MAX_LEN, pwdInfo.name);
        uStrSafeCopy(openInfo.extra, EGS_EXTRA_DATA_LEN, pwdInfo.number);
    }
    else
    {
        openInfo.result = DOOR_OPEN_FAILED;
        openInfo.relayIndex = EGS_RELAY_1;
    }

    logDebug(egsMainLogName, "%s openResult %d \n", __FUNCTION__, openResult); 
    openInfo.type = (dtmfInfo->chan==EGS_CHAN_LOCAL_INPUT)?DOOR_OPEN_TYPE_LOCALPWD:DOOR_OPEN_TYPE_REMOTEPWD;     
    egsDoorOpenProcess(&openInfo);
    egsDtmfInputClear();
    return OK;
}

STATIC status_t egsCardReceivedProcess(int32_t cardReaderIndex, char *cardId)
{
    cardReaderMode_e mode = 0;
    egsAccessResult_e dbRes = 0;
    egsCardInfo_t cardInfo;
    int32_t doorIndex = 0;
    egsProfileInfo_t profileInfo;
    egsDoorOpenInfo_t openInfo;
    doorOpenResult_e openResult = DOOR_OPEN_FAILED;

    logDebug(egsMainLogName, "%s cardIndex=%d,cardId=%s.", __FUNCTION__, cardReaderIndex, cardId?cardId:"null");
    
    if (NULL == cardId)
    {
        return ERROR;
    }

    memset(&cardInfo, 0, sizeof(egsCardInfo_t));
    memset(&openInfo, 0, sizeof(egsDoorOpenInfo_t));
    dbRes = egsCardInfoGetByCardId(cardId, &cardInfo);
    mode = egsConfigCardReaderStatusGet();
    if (CARD_READER_MODE_DEL == mode)
    {
        if (dbRes != EGS_ACCESS_EXEC_SUCCESS)
        {
            logInfo(egsMainLogName, "%s card del fail.", __FUNCTION__);
            /*
            卡不存在 删卡失败处理
            播放提示音
            */
        }
        else if (cardInfo.type != EGS_CARD_NORMAL)
        {
            logInfo(egsMainLogName, "%s admin card del fail.", __FUNCTION__);
            /*
            管理卡，不能删处理
            播放提示音
            */
        }
        else
        {
            logInfo(egsMainLogName, "%s card del success.", __FUNCTION__);
            egsCardInfoDelById(cardInfo.id);
            /*
            删除成功处理
            */
        }
    }
    else if (CARD_READER_MODE_ADD == mode)
    {
        if (EGS_ACCESS_EXEC_SUCCESS == dbRes)
        {
            logInfo(egsMainLogName, "%s card add exist.", __FUNCTION__);
            /*
            已存在不能添加
            */
        }
        else
        {
            logInfo(egsMainLogName, "%s card add success.", __FUNCTION__);
            memset(&cardInfo, 0, sizeof(egsCardInfo_t));
            cardInfo.type = EGS_CARD_NORMAL;
            cardInfo.status = EGS_TABLE_ENABLE;
            time(&cardInfo.issuingTime);
            uStrSafeCopy(cardInfo.cardId, EGS_CARD_ID_MAX_LEN, cardId);
            egsCardInfoAdd(&cardInfo);
        }
    }
    else
    {
        if (EGS_ACCESS_EXEC_SUCCESS == dbRes)
        {
            if (cardInfo.type == EGS_CARD_ADD)
            {
                logInfo(egsMainLogName, "%s enter add card.", __FUNCTION__);
                egsConfigCardReaderStatusSet(CARD_READER_MODE_ADD);
                /*
                起定时器，定时退出
                */
                return OK;
            }
            else if (cardInfo.type == EGS_CARD_DEL)
            {
                logInfo(egsMainLogName, "%s enter del card.", __FUNCTION__);
                egsConfigCardReaderStatusSet(CARD_READER_MODE_DEL);
                /*
                起定时器，定时退出
                */
                return OK;
            }
            else
            {
                if (cardInfo.status == EGS_TABLE_PERIOD)
                {                    
                    int i=0,num=0;
                    char dataList[EGS_PROFILE_ARRAY_NUM][EGS_USERNAME_MAX_LEN];

                    num = uStrListGet(cardInfo.profile, dataList, EGS_PROFILE_ARRAY_NUM, EGS_USERNAME_MAX_LEN, ';');
                    while (i < num)
                    {
                        memset(&profileInfo, 0, sizeof(egsProfileInfo_t));
                        if (egsProfileInfoGetByName(dataList[i], &profileInfo)==EGS_ACCESS_EXEC_SUCCESS)
                        {
                            if (egsTimeProfileCheck(&profileInfo))
                            {
                                openResult = DOOR_OPEN_SUCCESS;
                                if (cardInfo.times > 0)
                                {
                                    cardInfo.times--;
                                    if (cardInfo.times == 0)
                                    {
                                        cardInfo.status = EGS_TABLE_DISABLE;
                                    }
                                    egsCardInfoSetById(&cardInfo, cardInfo.id);
                                }
                                break;
                            }
                            else
                            {
                                logDebug(egsMainLogName, "%s [%s] Not valid time \n", __FUNCTION__, dataList[i]); 
                            }
                        }
                        i++;
                    }
                }
                else if (cardInfo.status == EGS_TABLE_ENABLE)
                {
                    openResult = DOOR_OPEN_SUCCESS;
                }

                openInfo.relayIndex = cardInfo.relay;
                uStrSafeCopy(openInfo.userName, EGS_USERNAME_MAX_LEN, cardInfo.name);
            }
        }
        
        openInfo.result = openResult;
        openInfo.type = DOOR_OPEN_TYPE_CARD;  
        uStrSafeCopy(openInfo.extra, EGS_EXTRA_DATA_LEN, cardId);
        egsDoorOpenProcess(&openInfo);
    }
    
    return OK;
}

STATIC status_t egsTimerExpireProcess(egsTimerEvent_t *expire)
{
    egsTimerType_e timerType;
    
    if (NULL == expire)
    {
        return ERROR;
    }

    timerType = expire->type;
    logInfo(egsMainLogName, "%s timerType=[%d]\n", __FUNCTION__, timerType);

    switch (timerType)
    {
        case EGS_TIMER_DTMF_LOCAL:
        case EGS_TIMER_DTMF_REMOTE:
        {
            egsDtmfRecvInfo_t dtmfInfo;
            
            gEgsContext.dtmfTimerId = 0;
            if (strlen(gEgsContext.dtmfBuf) > 0)
            {
                memset(&dtmfInfo, 0, sizeof(egsDtmfRecvInfo_t));
                dtmfInfo.chan = gEgsContext.callChan;
                dtmfInfo.dtmf = '#';
                uStrSafeCopy(dtmfInfo.number, E164_LEN_MAX, gEgsContext.number);
                egsDtmfReceivedProcess(&dtmfInfo);
            }
            egsDtmfInputClear();
            
            break;
        }
        case EGS_TIMER_RELAY_OPEN1:
        case EGS_TIMER_RELAY_OPEN2:
        {
            egsDoorOpenInfo_t closeInfo;
            int32_t relayIndex = EGS_RELAY_1;

            if (timerType==EGS_TIMER_RELAY_OPEN2)
            {
                relayIndex = EGS_RELAY_2;
            }
            gEgsContext.relayTimerId[relayIndex] = 0;

            memset(&closeInfo, 0, sizeof(egsDoorOpenInfo_t));
            closeInfo.type = DOOR_OPEN_TYPE_TIMEOUT;
            closeInfo.relayIndex = relayIndex;
            egsDoorCloseProcess(&closeInfo);
            break;
        }
        default:
        {
            break;
        }
    }

    return OK;
}

STATIC status_t egsCallCurrentCallChangedProcess(egsCallEvent_t *callChanged)
{
    if (NULL == callChanged)
    {
        return ERROR;
    }

    logDebug(egsMainLogName, "%s curChan=%d,chan=%d,state=%s.", __FUNCTION__, gEgsContext.callChan, callChanged->chan, callChanged->state);

    if (callChanged->state == CALL_STATE_IDLE)
    {
        egsDtmfInputClear();
    }
    else if (callChanged->chan != gEgsContext.callChan)
    {
        egsDtmfInputClear();
        gEgsContext.callChan = callChanged->chan;
    }
    
    return OK;
}

STATIC void egsTaskCenter()
{
    egsMsgInfo_t msg;

    while (TRUE)
    {
        memset(&msg, 0, sizeof(egsMsgInfo_t));
        msgQReceive(gEgsMsgQ, (char *)&msg, sizeof(egsMsgInfo_t), WAIT_FOREVER);
        logDebug(egsMainLogName, "receive msg type=[%s]\n", egsEventToString(msg.event));

        if (EGS_EVENT_DTMF_RECV == msg.event)
        {
            egsDtmfReceivedProcess(&(msg.u.dtmfReceived));
        }
        else if (EGS_EVENT_CALL_CHANGED == msg.event)
        {
            egsCallCurrentCallChangedProcess(&(msg.u.callChanged));
        }
        else if (EGS_EVENT_CARD_RECV == msg.event)
        {
            egsCardReceivedProcess(msg.u.cardRecv.index, msg.u.cardRecv.cardId);
        }
        else if (EGS_EVENT_RELAY_OPEN == msg.event)
        {
            egsDoorOpenProcess(&msg.u.openInfo);
        }
        else if (EGS_EVENT_RELAY_CLOSE == msg.event)
        {
            egsDoorCloseProcess(&msg.u.openInfo);
        }
        else if (EGS_EVENT_TIMER == msg.event)
        {
            egsTimerExpireProcess(&(msg.u.timerExpire));
        }
        else
        {
            logInfo(egsMainLogName, "event error");
        }
        
    }
}

STATIC status_t egsCardReceivedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    egsCardRecvInfo_t *info = NULL;
    egsMsgInfo_t msg;

    info = (egsCardRecvInfo_t *)eventParam;
    if (NULL==info)
    {
        logWarn(egsMainLogName, "param invalid\n");
        return ERROR;
    }

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_CARD_RECV;
    msg.u.cardRecv.index = info->index;
    uStrSafeCopy(msg.u.cardRecv.cardId, sizeof(msg.u.cardRecv.cardId), info->cardId);

    egsMsgSend(&msg);

    logDebug(egsMainLogName, "cardNum=[%s]", info->cardId);

    return OK;
}

STATIC status_t egsCallCurrentCallChangedCb(int32_t chan)
{
    egsMsgInfo_t msg;

    logDebug(egsMainLogName, "%s chan=%d", __FUNCTION__, chan);
    
    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_CALL_CHANGED;
    msg.u.callChanged.chan = chan;
    msg.u.callChanged.state = cfmCallStateGet(chan);
    egsMsgSend(&msg);
    return OK;
}

STATIC status_t egsRemoteDtmfReceivedCb(int32_t chan, vCoreKey_e dtmf)
{
    egsMsgInfo_t msg;
    cfmCallInfo_t *callInfo = NULL;
        
    logDebug(egsMainLogName, "%s chan=%d,dtmf=[%d]", __FUNCTION__, chan, dtmf);

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_DTMF_RECV;
    msg.u.dtmfReceived.chan = chan;
    msg.u.dtmfReceived.dtmf = dmKeyToChar(dtmf);
    getCallInfo(chan, &callInfo);
    if (callInfo)
    {
        if (callInfo->callDirection == CALL_DIR_INCOMING)
        {
            uStrSafeCopy(msg.u.dtmfReceived.number, E164_LEN_MAX, callInfo->remoteNumber);
        }
        else
        {
            uStrSafeCopy(msg.u.dtmfReceived.number, E164_LEN_MAX, callInfo->dialedNumInfo.dialedNumber);
        }
    }
    egsMsgSend(&msg);
    
    return OK;
}

status_t egsLocalDtmfReceivedCb(vCoreKey_e key, vCoreKeyStatus_e status)
{
    egsMsgInfo_t msg;

    logDebug(egsMainLogName, "%s key=%d,status=%d", __FUNCTION__, key, status);    

    if (status != KEY_STATUS_RELEASED)
    {
        logInfo(egsMainLogName, "%s status %d no processing ", __FUNCTION__, status);
        return ERROR;
    }

    if (egsIsDtmfCheck(key) && cfmCallStateGet(currentCallGet()) == CALL_STATE_IDLE)
    {
        memset(&msg, 0, sizeof(egsMsgInfo_t));
        msg.event = EGS_EVENT_DTMF_RECV;
        msg.u.dtmfReceived.chan = EGS_CHAN_LOCAL_INPUT;
        msg.u.dtmfReceived.dtmf = dmKeyToChar(key);
        egsMsgSend(&msg);
        return OK;
    }

    logDebug(egsMainLogName, "%s no processing", __FUNCTION__, key, status);
    return ERROR;
}


status_t egsRelayCtrCbRegister(egsRelayCtrCb cb)
{
    gEgsRelayCtrCb = cb;
}

status_t egsRelayStatusGetCbRegister(egsRelayStatusGetCb cb)
{
    gEgsRelayStatusGetCb = cb;
}

status_t egsDoorSensorStatusGetCbRegister(egsRelayStatusGetCb cb)
{
    gEgsDoorSensorStatusGetCb = cb;
}

status_t egsRelayOpenRequest(egsDoorOpenInfo_t *info)
{
    egsMsgInfo_t msg;

    if (NULL == info)
    {
        return ERROR;
    }

    logDebug(egsMainLogName, "%s ", __FUNCTION__);    

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_RELAY_OPEN;
    memcpy(&msg.u.openInfo, info, sizeof(egsDoorOpenInfo_t));
    
    return egsMsgSend(&msg);;
}

status_t egsRelayCloseRequest(egsDoorOpenInfo_t *info)
{
    egsMsgInfo_t msg;

    if (NULL == info)
    {
        return ERROR;
    }

    logDebug(egsMainLogName, "%s ", __FUNCTION__);    

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_RELAY_CLOSE;
    memcpy(&msg.u.openInfo, info, sizeof(egsDoorOpenInfo_t));
    
    return egsMsgSend(&msg);;
}


STATIC status_t egsCallRegisterToCfm()
{
    cfmUiCbRegistry_t egsRegistry;

    memset(&egsRegistry, 0, sizeof(egsRegistry));
    strcpy(egsRegistry.moduleName, EGSCALL_REGISTER_CFM_NAME);
    egsRegistry.onCurrentCallChanged = egsCallCurrentCallChangedCb;
    egsRegistry.onDTMFReceived = egsRemoteDtmfReceivedCb;
    
    return cfmUiCbRegister(&egsRegistry);
}



/**
 * @brief egs模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t egsMoudleInit()
{
    if (TRUE == gEgsInitialized)
    {
        logInfo(egsMainLogName, "egs already init!\n");
        return OK;
    }

    egsConfigInit();

    memset(&gEgsContext, 0, sizeof(egsContext_t));
    gEgsContext.alwaysIndex = EGS_RELAY_INVALID;

    egsOpenDatabase();

    gEgsMsgQ = msgQCreate(EGS_MSG_NUM_MAX, sizeof(egsMsgInfo_t), MSG_Q_FIFO);

    taskSpawn(EGS_TASK_NAME, EGS_TASK_PRIORITY, 0, EGS_TASK_STACK_SIZE, (FUNCPTR)egsTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    egsCallRegisterToCfm();
    //imCoreKeyCbRegister(egsLocalDtmfReceivedCb);
    
    uEventCare("EGS_CARD_INFORM", (EVENTPROCESS)egsCardReceivedCb, NULL);

    egsUpdateRegister();
    
    mtAddHttpGetFunc(NULL,EGS_CARD_EXPORT,(FUNCPTR)egsCardHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    mtAddHttpGetFunc(NULL,EGS_PWD_EXPORT,(FUNCPTR)egsPwdHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    mtAddHttpGetFunc(NULL,ESG_TIME_PROFILE_EXPORT,(FUNCPTR)egsProfileHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    mtAddHttpGetFunc(NULL,ESG_LOG_EXPORT,(FUNCPTR)egsLogsHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);

    gEgsInitialized = TRUE;
    logInfo(egsMainLogName, "egs init finished.");

    return OK;
}

/**
 * @brief egs模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t egsMoudleUnInit()
{
    if (FALSE == gEgsInitialized)
    {
        logInfo(egsMainLogName, "egs already uninit!\n");
        return OK;
    }

    gEgsInitialized = FALSE;
    logInfo(egsMainLogName, "egs uninit finished!\n");
    
    return OK;
}

void egsTestEnter()
{
    egsCardInfo_t cardInfo;
    egsPwdInfo_t pwdInfo;
    egsProfileInfo_t profileInfo;
    egsLogsInfo_t logsInfo;

    egsCardRecvInfo_t cardRecvinfo;

    printf("-> %s Start !\n", __FUNCTION__);

    while (1)
    {
        #if 0
        memset(&cardInfo, 0, sizeof(egsCardInfo_t));
        cardInfo.type = EGS_CARD_NORMAL;
        cardInfo.status = EGS_TABLE_VALID;
        cardInfo.issuingTime = time(NULL);
        cardInfo.times = 0;
        cardInfo.relay = EGS_RELAY_1;
        cardInfo.profileId = 1;
        snprintf(cardInfo.cardId, EGS_CARD_ID_MAX_LEN, "%d", rand());
        //uStrSafeCopy(cardInfo.cardId, EGS_CARD_ID_MAX_LEN, "123456789%d");
        uStrSafeCopy(cardInfo.name, EGS_CARD_ID_MAX_LEN, "name");
        egsCardInfoAdd(&cardInfo);
        egsCurCardInfoPrint();

        memset(&pwdInfo, 0, sizeof(egsPwdInfo_t));
        pwdInfo.type = EGS_PWD_REMOTE;
        pwdInfo.status = EGS_TABLE_INVALID;
        pwdInfo.issuingTime = time(NULL);
        pwdInfo.times = 1;
        pwdInfo.relay = EGS_RELAY_2;
        pwdInfo.profileId = 2;
        uStrSafeCopy(pwdInfo.number, EGS_USERNAME_MAX_LEN, "4285");
        uStrSafeCopy(pwdInfo.name, EGS_NUMBER_MAX_LEN, "name");
        snprintf(pwdInfo.pwd, EGS_LOCAL_PWD_MAX_LEN, "%d",rand());
        //uStrSafeCopy(pwdInfo.pwd, EGS_LOCAL_PWD_MAX_LEN, "6789");
        egsPwdInfoAdd(&pwdInfo);
        egsCurPwdInfoPrint();

        memset(&profileInfo, 0, sizeof(egsProfileInfo_t));
        profileInfo.type = EGS_PROFILE_REPAT_MONTHLY;
        profileInfo.issuingTime = time(NULL);
        uStrSafeCopy(profileInfo.name, EGS_USERNAME_MAX_LEN, "name");
        uStrSafeCopy(profileInfo.date, EGS_EXTRA_DATA_LEN, "1,3,5,7");
        uStrSafeCopy(profileInfo.sTime, EGS_PROFILE_MAX_LEN, "00:00");
        uStrSafeCopy(profileInfo.eTime, EGS_PROFILE_MAX_LEN, "12:59");
        egsProfileInfoAdd(&profileInfo);
        egsCurProfileInfoPrint();


        memset(&logsInfo, 0, sizeof(egsLogsInfo_t));
        logsInfo.relay = EGS_RELAY_1;
        logsInfo.openType = DOOR_OPEN_TYPE_CARD;
        logsInfo.openResult = DOOR_OPEN_SUCCESS;
        logsInfo.openTime = time(NULL);
        uStrSafeCopy(logsInfo.userName, EGS_USERNAME_MAX_LEN, "name");
        uStrSafeCopy(logsInfo.extra, EGS_EXTRA_DATA_LEN, "1234567890");
        egsLogsInfoAdd(&logsInfo);
        egsCurLogsInfoPrint();
        #endif
        break;
    }

    memset(&pwdInfo, 0, sizeof(egsPwdInfo_t));
    pwdInfo.type = EGS_PWD_REMOTE;
    pwdInfo.status = EGS_TABLE_DISABLE;
    pwdInfo.issuingTime = time(NULL);
    pwdInfo.times = 1;
    pwdInfo.relay = EGS_RELAY_2;
    uStrSafeCopy(pwdInfo.profile, EGS_PROFILE_ARRAY_LEN, "profileTest;profileTest2;");
    uStrSafeCopy(pwdInfo.number, EGS_USERNAME_MAX_LEN, "42852");
    uStrSafeCopy(pwdInfo.name, EGS_NUMBER_MAX_LEN, "name2");
    snprintf(pwdInfo.pwd, EGS_LOCAL_PWD_MAX_LEN, "67892");
    egsPwdInfoAdd(&pwdInfo);
    egsCurPwdInfoPrint();

    memset(&profileInfo, 0, sizeof(egsProfileInfo_t));
    profileInfo.type = EGS_PROFILE_REPAT_MONTHLY;
    profileInfo.issuingTime = time(NULL);
    uStrSafeCopy(profileInfo.name, EGS_USERNAME_MAX_LEN, "profileTest2");
    uStrSafeCopy(profileInfo.date, EGS_EXTRA_DATA_LEN, "2;4;6;8;");
    uStrSafeCopy(profileInfo.sTime, EGS_TIME_MAX_LEN, "00:00");
    uStrSafeCopy(profileInfo.eTime, EGS_TIME_MAX_LEN, "12:59");
    egsProfileInfoAdd(&profileInfo);
    egsCurProfileInfoPrint();

    printf("-> %s End !\n", __FUNCTION__);
}

void egsTest()
{
    egsMsgInfo_t msg;
    
    printf("-> %s\n", __FUNCTION__);
    taskSpawn("egsTest", EGS_TASK_PRIORITY, 0, EGS_TASK_STACK_SIZE, (FUNCPTR)egsTestEnter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}

