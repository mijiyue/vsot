#include "securityApi.h"
#include "keywordApi.h"
#include "keywordConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"
#include "imUtils.h"
#include "imDeviceApi.h"
#include "imApi.h"
#include "cfmApi.h"
#include "imApi.h"
#include "uTimer.h"
#include "configApi.h"
#include "securityConfig.h"
#include "uString.h"
#include "pfmSoftkey.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

typedef struct
{
    int32_t ringTimerId;
    int32_t intervalTimerId; 
    imKeywordStatus_e keywordStatus;
}keywordInfo_t;

STATIC keywordInfo_t gKeywordInfo;
STATIC char *gKeywordLogName = "vsot.keyword.main";
#define KEYWORD_KEY_MAX_NUMBER 10

STATIC status_t imSecurityKeywordTriggerSendSms()
{
    char number[E164_LEN_MAX];
    int32_t line = 0;

    memset(number, 0, sizeof(number));
    
    securityConfigGetServerAddr(number, sizeof(number));
    if(0 == strlen(number))
    {
        vSotDebug(gKeywordLogName, "addr not enable\n");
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

STATIC status_t imSecurityKeywordDsskeyTriggerProcess()
{
    int keyIndex = 0;
    int32_t programKey = 0;
    vCoreKey_e key = KEY_DSSKEY;
    int32_t num = 0;
    char keyName[128];
    char keyList[10][E164_LEN_MAX];
    int i=0;

    memset(keyName, 0, sizeof(keyName));
    memset(&keyList, 0, KEYWORD_KEY_MAX_NUMBER*E164_LEN_MAX);

    keyIndex = keywordConfigDsskeyIndexGet();
    if (keyIndex > 0)
    {
        memset(keyName, 0, sizeof(keyName));
        memset(&keyList, 0, KEYWORD_KEY_MAX_NUMBER*E164_LEN_MAX);

        configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_PROGRAMMABLE_KEY, keyName);
        num = uStrListGet(keyName, keyList[0], KEYWORD_KEY_MAX_NUMBER, E164_LEN_MAX, ';');

        for(i = 0; i < num; i++)
        {
            if(0 == pfmGetSoftkeyValueBySoftkeyName(keyList[i]))
            {
                keyIndex++;
            }
        }

        if(num > 0)
        {
            programKey = pfmGetSoftkeyValueBySoftkeyName(keyList[keyIndex-1]);
            dmKeyGenerateJob(programKey);
        }
        else
        {
            dmKeyGenerateJob(key+keyIndex);
        }
    }

    return OK;
}

STATIC status_t imSecurityKeywordAlarmRingPlayProcess()
{
    char ringName[FILE_NAME_LEN_MAX] = {0};

    memset(ringName,0,sizeof(ringName));
    keywordConfigAlarmRingGet(ringName, sizeof(ringName));

    if (TRUE == imSecurityCheckRingNameIsValid(ringName))
    {
        imRingTonePlay(IM_TONE_KEYWORD_ALARM, ringName, NULL);
    }
    else
    {
        return FALSE;
    }

    return TRUE;
}

status_t imSecurityKeywordAlarmIntervalTimeOutProcess()
{
    bool_t keywordTrigger = FALSE;

    if(gKeywordInfo.intervalTimerId == 0)
    {
        logWarn(gKeywordLogName, "%s: now is call or ring.", __FUNCTION__);
        return ERROR;
    }
    logWarn(gKeywordLogName, "%s: end of interval time,start keyword detection", __FUNCTION__);

    gKeywordInfo.intervalTimerId = 0;
    imSecurityOutputTriggerByKeywordProcess(keywordTrigger);
    return OK;
}

status_t imSecurityKeywordAlarmTimeOutProcess()
{
    imRingToneStop(IM_TONE_KEYWORD_ALARM);
    gKeywordInfo.ringTimerId = 0;

    if(gKeywordInfo.keywordStatus == NOISE_STATE_STOP)
    {
        return ERROR;
    }
    
    logInfo(gKeywordLogName, "%s: keyword alarm work end,opening interval timer.", __FUNCTION__);

    if(gKeywordInfo.intervalTimerId > 0)
    {
        /*do nothing*/
    }
    else
    {
        gKeywordInfo.intervalTimerId = uTimerAddSec((void*)imSecurityKeywordAlarmIntervalTimeOutInform, NULL, keywordConfigAlarmIntervalGet());
    }

    return OK;
}

STATIC status_t imSecurityKeywordAlarmTriggerProcess()
{
    logInfo(gKeywordLogName, "%s: keyword alarm work start", __FUNCTION__);
    int32_t status = 0;

    if(keywordConfigMsgEnableGet())
    {
        imSecurityKeywordTriggerSendSms();
    }

    imSecurityKeywordDsskeyTriggerProcess();

    status = imSecurityKeywordAlarmRingPlayProcess();
    
    if(gKeywordInfo.ringTimerId > 0)
    {
        /*do nothig*/
    }
    else
    {
        gKeywordInfo.ringTimerId = uTimerAddSec((void*)imSecurityKeywordRingToneTimeOutInform, status, keywordConfigAlarmDurationGet());
    }

    return OK;
}

status_t imSecurityKeywordStateChangedProcess(imKeywordAlertType_e keywordAlertType)
{
    bool_t keywordTrigger = TRUE;

    printf("%s: keywordAlertType = %d\n", __FUNCTION__, keywordAlertType);
    if(gKeywordInfo.keywordStatus == IM_KEYWORD_STATE_START)
    {
        imSecurityKeywordAlarmTriggerProcess();
        imSecurityOutputTriggerByKeywordProcess(keywordTrigger);
    }
    else
    {
        logWarn(gKeywordLogName, "%s: keyword recognition stop", __FUNCTION__);
    }
    return OK;
}

STATIC status_t imSecurityKeywordStartProcess()
{
    gKeywordInfo.keywordStatus = IM_KEYWORD_STATE_START;
    imSecurityKeywordEnableSet(TRUE);
    return OK;
}

STATIC status_t imSecurityKeywordCloseProcess()
{
    imSecurityKeywordEnableSet(FALSE);

    gKeywordInfo.keywordStatus = IM_KEYWORD_STATE_STOP;
    if(gKeywordInfo.ringTimerId > 0)
    {
        imRingToneStop(IM_TONE_KEYWORD_ALARM);
        uTimerDel(gKeywordInfo.ringTimerId);
        gKeywordInfo.ringTimerId = 0;
    }

    if(gKeywordInfo.intervalTimerId > 0)
    {
        uTimerDel(gKeywordInfo.intervalTimerId);
        gKeywordInfo.intervalTimerId = 0;
    }
    return OK;
}

STATIC status_t imSecurityKeywordCheckWorkStatus()
{
    imCoreAppState_e curAppState = imAppGetCurrentState();

    if(noiseConfigAlarmEnableGet() || IMCORE_APP_STATE_IDLE != curAppState)
    {
        return FALSE;
    }
    
    return TRUE;
}

void imSecurityKeywordStartWork()
{
    if(FALSE == keywordConfigEnableGet())
    {
        return;
    }

    if(TRUE == imSecurityKeywordCheckWorkStatus() && gKeywordInfo.keywordStatus == IM_KEYWORD_STATE_STOP)
    {
        if(gKeywordInfo.ringTimerId > 0)
        {
            imRingToneStop(IM_TONE_KEYWORD_ALARM);
            uTimerDel(gKeywordInfo.ringTimerId);
            gKeywordInfo.ringTimerId = 0;
        }

        imSecurityKeywordStartProcess();
    }
    else
    {
        /*do nothing*/
    }
}

void imSecurityKeywordStopWork()
{
    if(FALSE == keywordConfigEnableGet())
    {
        return;
    }

    if(gKeywordInfo.keywordStatus == IM_KEYWORD_STATE_START)
    {
        imSecurityKeywordCloseProcess();
    }

    if(gKeywordInfo.intervalTimerId > 0)
    {
        uTimerDel(gKeywordInfo.intervalTimerId);
        gKeywordInfo.intervalTimerId = 0;
    }
    return;
}

void imSecurityKeywordEnableByCfg(bool_t enable)
{
    if(enable)
    {
        if (gKeywordInfo.keywordStatus == IM_KEYWORD_STATE_STOP)
        {
            imSecurityKeywordStartProcess();
        }
    }
    else
    {
        imSecurityKeywordCloseProcess();
    }
}

STATIC int32_t imSecurityKeywordInitProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    if (keywordConfigEnableGet())
    {
        imSecurityKeywordStartProcess();
    }
    else
    {
        gKeywordInfo.keywordStatus = IM_KEYWORD_STATE_STOP;
    }

    return 0;
}

/**
 * @brief keyword模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t keywordModuleInit()
{
    memset(&gKeywordInfo, 0, sizeof(keywordInfo_t));
    keywordConfigModuleInit();

    uEventCare("VCORE_START_EVENT", (EVENTPROCESS)imSecurityKeywordInitProcess, NULL);
    return OK;
}

/**
 * @brief keyword模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t keywordModuleUninit()
{
    keywordConfigModuleUninit();
    vSotDebug(gKeywordLogName, "keyword uninit finished!\n");

    return OK;
}
