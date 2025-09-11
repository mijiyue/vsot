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
#include "keywordLogsDbApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define KEYWORD_FILED_NUM_MAX 64
#define KEYWORD_FILED_LEN_MAX 8

typedef struct 
{
    char **keywordList;
    char *keywordField;
    int32_t keywordNums;

}keyWordContext_t;


typedef struct
{
    int32_t ringTimerId;
    int32_t intervalTimerId; 
    imKeywordStatus_e keywordStatus;
    keyWordContext_t keywordContext;
}keywordInfo_t;

STATIC keywordInfo_t gKeywordInfo;
STATIC char *gKeywordLogName = "vsot.keyword.main";
#define KEYWORD_KEY_MAX_NUMBER 10
#define KEYWORD_ACTION_NUMBER_MAX 5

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

STATIC int32_t keywordConfigDsskeyIndexGet(char *dsskeyName)
{
    char *ptr = NULL;

    if(NULL == dsskeyName)
    {
        return -1;
    }

    ptr = strstr(dsskeyName, "dsskey");
    if (ptr)
    {
        ptr += strlen("dsskey");
        if (NULL != ptr)
        {
            return atoi(ptr);
        }
        else
        {
            return -1;
        }
    }
    else
    {
        return -1;
    }
}

STATIC status_t imSecurityKeywordDsskeyTriggerProcess(char *dsskeyName)
{
    int keyIndex = 0;
    int32_t programKey = 0;
    vCoreKey_e key = KEY_DSSKEY;
    int32_t num = 0;
    char keyName[128];
    char keyList[10][E164_LEN_MAX];
    int i=0;

    if (NULL == dsskeyName)
    {
        return ERROR;
    }

    memset(keyName, 0, sizeof(keyName));
    memset(&keyList, 0, KEYWORD_KEY_MAX_NUMBER*E164_LEN_MAX);

    keyIndex = keywordConfigDsskeyIndexGet(dsskeyName);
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

STATIC status_t imSecurityKeywordAlarmRingPlayProcess(char *ringName, int32_t duration)
{
    if (NULL == ringName)
    {
        logWarn(gKeywordLogName, "%s: ringName is NULL", __FUNCTION__);
        return ERROR;
    }

    if (TRUE == imSecurityCheckRingNameIsValid(ringName))
    {
        if(gKeywordInfo.ringTimerId == 0)
        {
            imRingTonePlay(IM_TONE_KEYWORD_ALARM, ringName, NULL);
            gKeywordInfo.ringTimerId = uTimerAddSec((void*)imSecurityKeywordRingToneTimeOutInform, NULL, duration);
        }
        else
        {
            uTimerRefreshSec(gKeywordInfo.ringTimerId, duration);
        }
    }
    else
    {
        logWarn(gKeywordLogName, "%s: ringName is invalid", __FUNCTION__);
        return ERROR;
    }

    return OK;
}

status_t imSecurityKeywordAlarmIntervalTimeOutProcess()
{
    if(gKeywordInfo.intervalTimerId == 0)
    {
        logWarn(gKeywordLogName, "%s: now is call or ring.", __FUNCTION__);
        return ERROR;
    }
    logWarn(gKeywordLogName, "%s: end of interval time,start keyword detection", __FUNCTION__);

    gKeywordInfo.intervalTimerId = 0;
    return OK;
}

status_t imSecurityKeywordAlarmTimeOutProcess()
{
    gKeywordInfo.ringTimerId = 0;
    imRingToneStop(IM_TONE_KEYWORD_ALARM);
    return OK;
}

STATIC status_t imSecurityKeywordAlarmTriggerProcess(vSotKeywordTriggerAction_t *action)
{
    logInfo(gKeywordLogName, "%s: keyword alarm work start", __FUNCTION__);

    if(1 == action->smsEnable)
    {
        imSecurityKeywordTriggerSendSms();
    }

    imSecurityKeywordDsskeyTriggerProcess(action->dsskeyName);
    imSecurityKeywordAlarmRingPlayProcess(action->ringName, action->keywordDuration);
    return OK;
}

STATIC status_t imSecurityKeywordTriggerOutputProcess(char *triggerActionConfig)
{
    if (NULL == triggerActionConfig)
    {
        return ERROR;
    }

    const char* current = triggerActionConfig;
    const char* end = triggerActionConfig + strlen(triggerActionConfig);
    const char* outputPos = NULL;
    const char* numStart = NULL;
    char* numEnd = NULL;
    int outputIndex = 0;

    while (current < end)
    {
        outputPos = strstr(current, "output");
        if (!outputPos)
        {
            break;
        }

        numStart = outputPos + 6;
        if (numStart >= end || !isdigit((unsigned char)*numStart))
        {
            current = numStart;
            continue;
        }

        outputIndex = strtol(numStart, &numEnd, 10);
        imSecurityOutputTriggerByKeywordProcess((int)(outputIndex - 1));
        current = numEnd;
    }
    return OK;
}

STATIC bool_t imSecurityKeywordTriggerTypeCheck(const char *keywordTriggerType, int32_t type)
{
    int32_t i = 0;
    int32_t triggerType = 0;
    int32_t keywordTriggerTypeNum = 0;
    char keywordTriggerTypeList[IM_KEYWORD_ALERT_MAX][16];

    if (keywordTriggerType == NULL || *keywordTriggerType == '\0')
    {
        return FALSE;
    }

    keywordTriggerTypeNum = uStrListGet(keywordTriggerType, keywordTriggerTypeList, IM_KEYWORD_ALERT_MAX, 16, ';');

    for (i = 0; i < keywordTriggerTypeNum; i++)
    {
        triggerType = atoi(keywordTriggerTypeList[i]);
        if (triggerType == type)
        {
            return TRUE;
        }
    }

    return FALSE;
}

STATIC void imSecurityKeywordKeywordTriggerActionParse(const char *keywordTriggerAction, vSotKeywordTriggerAction_t *action)
{
    int32_t duration = 0;
    int32_t keywordTriggerActionNum = 0;
    char keywordTriggerActionList[KEYWORD_ACTION_NUMBER_MAX][16];

    if (keywordTriggerAction == NULL || action == NULL)
    {
        return;
    }

    keywordTriggerActionNum = uStrListGet(keywordTriggerAction, keywordTriggerActionList, KEYWORD_ACTION_NUMBER_MAX, 16, ';');

    if (strcmp(keywordTriggerActionList[0], "sms") == 0)
    {
        action->smsEnable = 1;
    }

    action->dsskeyName = uStrGetCopy(keywordTriggerActionList[1]);
    action->ringName = uStrGetCopy(keywordTriggerActionList[2]);

    duration = atoi(keywordTriggerActionList[3]);
    if (duration > 0)
    {
        action->keywordDuration = duration;
    }
}

/**
 * @brief 将报警类型枚举转换为对应的中文关键词
 * 
 * @param alert_type 报警类型枚举值
 * @return const char* 对应的中文关键词字符串
 *         如果输入无效枚举值，返回""
 */
const char* imSecurityEnumToTriggerKeyword(int32_t keywordAlertType)
{
    if (keywordAlertType < gKeywordInfo.keywordContext.keywordNums && 0 <= keywordAlertType)
    {
        return gKeywordInfo.keywordContext.keywordList[keywordAlertType];
    }

    return "";
}

char* imSecurityConfigToTriggerAction(const char *keywordTriggerAction)
{
    if (NULL == keywordTriggerAction || strlen(keywordTriggerAction) == 0)
    {
        return uStrGetCopy("");
    }

    int firstAction = 1;
    char triggerAction[256] = {0};
    char keywordTriggerActionList[IM_KEYWORD_ALERT_MAX][16];

    uStrListGet(keywordTriggerAction, keywordTriggerActionList, IM_KEYWORD_ALERT_MAX, 16, ';');
    if (keywordTriggerActionList[0] && 0 != strcmp(keywordTriggerActionList[0], "None") && 0 == strcmp(keywordTriggerActionList[0], "sms"))
    {
        if (!firstAction) uStrSafeCat(triggerAction, sizeof(triggerAction), ";");
        uStrSafeCat(triggerAction, sizeof(triggerAction), "短消息");
        firstAction = 0;
    }

    if (keywordTriggerActionList[1] && 0 != strcmp(keywordTriggerActionList[1], "None")&& NULL != strstr(keywordTriggerActionList[1], "dsskey"))
    {
        if (!firstAction) uStrSafeCat(triggerAction, sizeof(triggerAction), ";");
        uStrSafeCat(triggerAction, sizeof(triggerAction), "呼叫键");
        firstAction = 0;
    }

    if (keywordTriggerActionList[2] && 0 != strcmp(keywordTriggerActionList[2], "None"))
    {
        if (!firstAction) uStrSafeCat(triggerAction, sizeof(triggerAction), ";");
        uStrSafeCat(triggerAction, sizeof(triggerAction), "报警铃声");
        firstAction = 0;
    }

    if (keywordTriggerActionList[4] && 0 != strcmp(keywordTriggerActionList[4], "None") && NULL != strstr(keywordTriggerActionList[4], "output"))
    {
        if (!firstAction) uStrSafeCat(triggerAction, sizeof(triggerAction), ";");
        uStrSafeCat(triggerAction, sizeof(triggerAction), "输出口");
        firstAction = 0;
    }

    return uStrGetCopy(triggerAction);
}

status_t imSecurityKeywordStateChangedProcess(int32_t keywordAlertType)
{
    int32_t i = 0;
    char language[64] = {0};
    char *triggerAction = NULL;
    keywordLogInfo_t logsInfo = {0};
    char *triggerActionConfig = NULL;
    vSotKeywordTriggerAction_t action = {0};

    for (i = 0; i < keywordTriggerListTotalNumberGet(); i++)
    {
        if (imSecurityKeywordTriggerTypeCheck(keywordConfigTriggerTypeGet(i), keywordAlertType))
        {
            memset(&action, 0, sizeof(vSotKeywordTriggerAction_t));
            triggerActionConfig = keywordConfigTriggerActionGet(i);
            imSecurityKeywordKeywordTriggerActionParse(triggerActionConfig, &action);

            configItemValueGetWithLen(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_DEFAULTLLANGUAGE, language, sizeof(language));
            if(gKeywordInfo.keywordStatus == IM_KEYWORD_STATE_START && NULL != strstr(language, "cn") && 0 == gKeywordInfo.intervalTimerId)
            {
                gKeywordInfo.intervalTimerId = uTimerAddSec((void*)imSecurityKeywordAlarmIntervalTimeOutInform, NULL, keywordConfigAlarmIntervalGet());

                imSecurityKeywordAlarmTriggerProcess(&action);
                imSecurityKeywordTriggerOutputProcess(triggerActionConfig);

                memset(&logsInfo, 0, sizeof(keywordLogInfo_t));
                snprintf(logsInfo.triggerType, sizeof(logsInfo.triggerType), "%s", imSecurityEnumToTriggerKeyword(keywordAlertType));
                triggerAction = imSecurityConfigToTriggerAction(triggerActionConfig);
                if (triggerAction)
                {
                    snprintf(logsInfo.triggerAction, sizeof(logsInfo.triggerAction), "%s", triggerAction);
                    uFree(triggerAction);
                    triggerAction = NULL;
                }
                logsInfo.issuingTime = time(NULL);
                keywordLogsInfoAdd(&logsInfo);
            }
            else
            {
                logWarn(gKeywordLogName, "%s: keyword recognition stop", __FUNCTION__);
            }

            break;
        }
    }

    if (action.dsskeyName)
    {
        uFree(action.dsskeyName);
        action.dsskeyName = NULL;
    }
    if (action.ringName)
    {
        uFree(action.ringName);
        action.ringName = NULL;
    }

    return OK;
}

STATIC status_t imSecurityKeywordStartProcess()
{
    gKeywordInfo.keywordStatus = IM_KEYWORD_STATE_START;
    imSecurityKeywordEnableSet(TRUE, gKeywordInfo.keywordContext.keywordList, gKeywordInfo.keywordContext.keywordNums);
    return OK;
}

STATIC status_t imSecurityKeywordCloseProcess()
{
    imSecurityKeywordEnableSet(FALSE, NULL, 0);

    gKeywordInfo.keywordStatus = IM_KEYWORD_STATE_STOP;
    if(gKeywordInfo.ringTimerId > 0)
    {
        imRingToneStop(IM_TONE_KEYWORD_ALARM);
        uTimerDel(gKeywordInfo.ringTimerId);
        gKeywordInfo.ringTimerId = 0;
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

    if (gKeywordInfo.keywordContext.keywordNums <= 0)
    {
        vSotError(gKeywordLogName, "keyword context num error!\n");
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
    return;
}

void imSecurityKeywordEnableByCfg(bool_t enable)
{
    if(enable)
    {
        if (gKeywordInfo.keywordContext.keywordNums <= 0)
        {
            vSotError(gKeywordLogName, "keyword context init error!\n");
            return ;
        }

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

/**
 * 将字符串按逗号分割成字符串数组
 * @param str 输入字符串
 * @param count 返回分割后的字符串数量
 * @return 字符串数组指针，使用后需要手动释放
 */
char** keywordSplitString(const char* str, int* count) 
{
    char *copy = NULL;
    char *ptr = NULL;
    char **result = NULL;
    int i = 0;

    // 1. 检查输入参数
    if (str == NULL || 0 == strlen(str) || count == NULL) 
    {
        return NULL;
    }

    // 2. 复制原始字符串（因为strtok会修改输入字符串）
    copy = uStrGetCopy(str);
    if (copy == NULL) 
    {
        return NULL;
    }

    // 3. 第一次遍历：计算分割后的字符串数量
    *count = 1;  // 至少有一个字段
    ptr = copy;
    while (*ptr) 
    {
        if (*ptr == ',') 
        {
            (*count)++;
        }
        ptr++;
    }

    // 4. 分配字符串数组内存
    result = (char**)uMalloc((*count) * sizeof(char*));
    if (result == NULL) 
    {
        uFree(copy);
        return NULL;
    }

    // 5. 第二次遍历：分割字符串并存储
    int index = 0;
    char* token = strtok(copy, ",");
    while (token != NULL) 
    {
        result[index] = uStrGetCopy(token);  // 复制每个子字符串
        if (result[index] == NULL) 
        {
            // 内存分配失败，清理已分配的内存
            for (i = 0; i < index; i++) 
            {
                uFree(result[i]);
            }
            uFree(result);
            uFree(copy);
            return NULL;
        }
        index++;
        token = strtok(NULL, ",");
    }

    // 6. 释放复制的字符串
    uFree(copy);
    return result;
}


STATIC int32_t imSecurityKeywordInitProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    char value[512] = {'\0'};

    configItemValueGet(CONFIG_VSOT_MODULE_SYSINFO, NULL, CONFIG_VSOT_SYSINFO_KEYWORD_FIELD, value);
    gKeywordInfo.keywordContext.keywordField = uStrGetCopy(value);
    gKeywordInfo.keywordContext.keywordList = keywordSplitString(value, &gKeywordInfo.keywordContext.keywordNums);

    if (gKeywordInfo.keywordContext.keywordNums <= 0)
    {
        vSotError(gKeywordLogName, "keyword context init error!\n");
        return ERROR;
    }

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

    keywordLogsOpenDatabase();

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
