#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "configApi.h"
#include "vSotConfigItem.h"
#include "coreBaseDefs.h"
#include "vSotBaseDefs.h"
#include "securityConfig.h"
#include "securityApi.h"
#include "aiDetectConfig.h"
#include "aiDetectApi.h"
#include "configItemDefine.h"
#include "imApi.h"
#include "coreKeyDefs.h"
#include "cfmApi.h"
#include "uEvent.h"
#include "outputApi.h"
#include "relayLogs.h"



static uint32_t gAiDetectRingTimerId = 0;
STATIC char *imAiDetectLogName = "vsot.aiDetect.main";
#define AI_DETECT_KEY_MAX_NUMBER 10


STATIC status_t imSecurityAiDetectTriggerSendSms()
{
    char aiDetectStr[E164_LEN_MAX];
    char number[E164_LEN_MAX];
    int32_t line = 0;

    memset(number, 0, sizeof(number));
    securityConfigGetServerAddr(number, sizeof(number));
    if (0==strlen(number))
    {
        vSotDebug(imAiDetectLogName, "addr not enable\n");
        return OK;
    }

    if (-1 == imNumberIsIp(number))
    {
        line = cfmFirstVaildLineGet();
    }
    else
    {
        line = 0;
    }

    memset(aiDetectStr, 0, sizeof(aiDetectStr));
    snprintf(aiDetectStr, sizeof(aiDetectStr), "detect person");
    
    return imSecuritySmsSendRequest(NULL, line, number, aiDetectStr);
    
}

STATIC status_t imGetProgramKeyValue(int32_t keyIndex)
{
    int ret = 0;
    int32_t num = 0;
    char keyName[128];
    char keyList[10][E164_LEN_MAX];
    int i=0;
    memset(keyName, 0, sizeof(keyName));
    memset(&keyList, 0, AI_DETECT_KEY_MAX_NUMBER*E164_LEN_MAX);

    configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_SOFTKEY, CONFIG_PFM_PROGRAMMABLE_KEY, keyName);
    num = uStrListGet(keyName, keyList[0], AI_DETECT_KEY_MAX_NUMBER, E164_LEN_MAX, ';');

    for(i = 0; i < num; i++)
    {
        if(0 == pfmGetSoftkeyValueBySoftkeyName(keyList[i]))
        {
            keyIndex++;
        }
    }

    if(num > 0)
    {
        ret = pfmGetSoftkeyValueBySoftkeyName(keyList[keyIndex-1]);
    }
    else
    {
        ret = ERROR;
    }

    return ret;
}

status_t imSecurityAiDetectRingToneTimeOutProcess()
{
    imRingToneStopWithReason(IM_TONE_AI_DETECT_TRIGGER, CFM_RING_REASON_IO);
    gAiDetectRingTimerId = 0;
    return OK;
}

STATIC status_t imSecurityAiDetectTriggerProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    vCoreKey_e key = KEY_DSSKEY;
    char ringName[40];
    int32_t keyIndex = 0;
    int32_t timeOut = 0;
    int32_t programKey = 0;
    int32_t outputNums = 0;
    int32_t i = 0;
    int32_t enableSaveSnap = 0;
    aiDetectLogsInfo_t saveInfo = {0};

    aiDetectValueInfo_t *info = NULL;

    info = (aiDetectValueInfo_t *)eventParam;
    if (NULL == info)
    {
        vSotWarn(imAiDetectLogName, "param invalid\n");
        return -1;
    }
    
    vSotDebug(imAiDetectLogName, "recv ai detect value, id=[%d] picturePath=[%s]\n", info->id, info->picturePath);
    
    if (TRUE==aiDetectConfigGetTriggerBySms())
    {
        imSecurityAiDetectTriggerSendSms();
    }

    keyIndex = aiDetectConfigCheckWithDsskey();
    if (keyIndex > 0)
    {
        programKey = imGetProgramKeyValue(keyIndex);
        if(programKey > 0)
        {
            dmKeyGenerateJob(programKey);
        }
        else
        {
            dmKeyGenerateJob(key+keyIndex);
        }
    }
    
    imSecurityOutputTriggerByHumanoidProcess();

    memset(ringName, 0, sizeof(ringName));
    aiDetectConfigGetRingName(ringName, sizeof(ringName));
    if (TRUE == imSecurityCheckRingNameIsValid(ringName))
    {
        timeOut = aiDetectConfigGetRingDuration();
        if (gAiDetectRingTimerId <= 0)
        {
            gAiDetectRingTimerId = uTimerAddSec((void*)imSecurityAiDetectRingToneTimeOutProcess, NULL, timeOut);
            imRingTonePlayWithReason(IM_TONE_AI_DETECT_TRIGGER, ringName, NULL, 0, CFM_RING_REASON_IO);
        }
        else
        {
            /*已经在播了，先停掉，播自己的*/
            imRingToneStop(IM_TONE_AI_DETECT_TRIGGER);
            imRingTonePlay(IM_TONE_AI_DETECT_TRIGGER, ringName, NULL);
            uTimerRefreshSec(gAiDetectRingTimerId, timeOut);
        }
    }

    enableSaveSnap = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_HUMANOID_ENABLE);
    if (TRUE == enableSaveSnap)
    {
        saveInfo.issuingTime = info->timestamp;
        saveInfo.type = 7;//对应captureTriggerMode_e中的CAPTURE_TRIGGER_BY_HUMANOID
        uStrSafeCopy(saveInfo.picturePath, FILE_PATH_LEN_MAX, info->picturePath);
        aiDetectLogsInfoAdd(&saveInfo);
    }
    return OK;
}

/**
 * @brief aiDetect模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t aiDetectModuleInit()
{
    aiDetectConfigModuleInit();
    uEventCare(IM_SECURITY_PERSON_DETECT_TRIGGER, (EVENTPROCESS)imSecurityAiDetectTriggerProcess, NULL);
}
/**
 * @brief aiDetect模块的取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t aiDetectModuleUnInit()
{

    aiDetectConfigModuleUnInit();
}



