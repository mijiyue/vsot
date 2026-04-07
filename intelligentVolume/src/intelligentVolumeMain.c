/**
 * @file intelligentVolumeMain.c
 * @brief 智能音量：待机环境噪声检测，经 mmDeviceVolumeSet 调节免提输出
 */

#include "intelligentVolumeApi.h"
#include "intelligentVolumeConfig.h"
#include "intelligentVolumeMain.h"

#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "imDeviceApi.h"
#include "imRingApi.h"
#include "cfmApi.h"
#include "mmApi.h"
#include "mmDefs.h"
#include "osaTask.h"
#include "ulist.h"
#include "uMem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define INTELLIGENT_VOLUME_REGISTER_CFM_NAME    "intelligentVolume"


#define IV_TASK_NAME       "ivolumeTask"
#define IV_TASK_PRIORITY   90
#define IV_TASK_STACK      (8 * 1024)

//环境声采样周期（微秒）
#define IV_SAMPLE_INTERVAL_US 20000
#define IV_SAMPLES_PER_SEC      (1000000 / IV_SAMPLE_INTERVAL_US)

STATIC char *gIvLogName = "vsot.intelligentVolume.main";
STATIC int32_t gIvTaskRunning = 0;
STATIC int32_t gIvBoosted = 0;


STATIC status_t ivFreeDbList(ulist_t *dbList)
{
    int32_t temp = 0;
    int32_t pos = 0;
    float *dbPtr = NULL;

    temp = uListSize(dbList);
    if (temp <= 0)
    {
        return OK;
    }
    while (!uListEol(dbList, pos))
    {
        dbPtr = (float *)uListGet(dbList, pos);
        if (dbPtr)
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
    return OK;
}

STATIC bool_t ivCheckWorkStatus(void)
{
    cfmPhoneState_e phone = getPhoneState();

    if (imRingStateGet() || phone != PHONE_STATE_IDLE)
    {
        return FALSE;
    }
    return TRUE;
}

STATIC mmVolumeLevel_e ivLevelFromInt(int32_t lvl)
{
    if (lvl < 0)
    {
        lvl = 0;
    }
    if (lvl > 9)
    {
        lvl = 9;
    }
    return (mmVolumeLevel_e)(MM_VOL_LEVEL_0 + lvl);
}

STATIC void ivApplyTargetHandsfree(void)
{
    int32_t t = intelligentVolumeTargetLevelGet();
    mmVolumeLevel_e lv = ivLevelFromInt(t);
    // mmDeviceVolumeSet(MM_DEV_AUDIO_HANDSFREE, MM_VOL_VOICE_INPUT, lv);
    mmDeviceVolumeSet(MM_DEV_AUDIO_HANDSFREE, MM_VOL_RING, lv);
    mmDeviceVolumeSet(MM_DEV_AUDIO_HANDSFREE, MM_VOL_VOICE, lv);
    mmDeviceVolumeSet(MM_DEV_AUDIO_HANDSFREE, MM_VOL_TONE_RING, lv);
    vSotDebug(gIvLogName, "apply target handsfree level %d", t);
}

STATIC void ivRestoreHandsfreeFromPfmConfig(void)
{
    char buf[24];
    int32_t ring = 0, talk = 0, tone = 0, micGain = 0;

    memset(buf, 0, sizeof(buf));
    if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_RING_VOL, buf))
    {
        ring = (int32_t)strtol(buf, NULL, 10);
    }
    memset(buf, 0, sizeof(buf));
    if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_VOL, buf))
    {
        talk = (int32_t)strtol(buf, NULL, 10);
    }
    memset(buf, 0, sizeof(buf));
    if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_TONE_VOL, buf))
    {
        tone = (int32_t)strtol(buf, NULL, 10);
    }
    // memset(buf, 0, sizeof(buf));
    // if (OK == configItemValueGet(CONFIG_PFM_MODULE, CONFIG_PFM_VOICE, CONFIG_PFM_HANDFREE_MIC_VOL, buf))
    // {
    //     micGain = (int32_t)strtol(buf, NULL, 10);
    // }
    // mmDeviceVolumeSet(MM_DEV_AUDIO_HANDSFREE, MM_VOL_VOICE_INPUT, ivLevelFromInt(micGain));
    mmDeviceVolumeSet(MM_DEV_AUDIO_HANDSFREE, MM_VOL_RING, ivLevelFromInt(ring));
    mmDeviceVolumeSet(MM_DEV_AUDIO_HANDSFREE, MM_VOL_VOICE, ivLevelFromInt(talk));
    mmDeviceVolumeSet(MM_DEV_AUDIO_HANDSFREE, MM_VOL_TONE_RING, ivLevelFromInt(tone));
    vSotDebug(gIvLogName, "restore handsfree from PFM ring=%d talk=%d tone=%d", ring, talk, tone);
}

/**
 * @brief 滑动窗口 + 指数平滑，判断是否持续满足阈值条件
 * @param wantAbove TRUE： dB >= 阈值 ；FALSE：db < 阈值 
 */
STATIC status_t ivCheckDbThresholdProcess(ulist_t *dbList, bool_t wantAbove)
{
    float *dbTemp = NULL;
    int32_t count = 0, i = 0, db = 0;
    double expma = 0;
    int32_t thresholdDb = intelligentVolumeThresholdDbGet();
    int32_t needCount = intelligentVolumeDetectDurationSecGet() * IV_SAMPLES_PER_SEC;

    dbTemp = (float *)uMalloc(sizeof(float));
    if (dbTemp)
    {
        *dbTemp = imDeviceNoiseEnvDbGet() + 106.0f;
        uListAppend(dbList, (addr_t)dbTemp);
    }

    count = uListSize(dbList);
    if (count < needCount)
    {
        return ERROR;
    }

    i = 0;
    while (i < count)
    {
        dbTemp = (float *)uListGet(dbList, i);
        if (dbTemp)
        {
            expma = ((2 * (*dbTemp) + i * expma) / (i + 2));
        }
        i++;
    }

    db = (int)(expma + 0.5);
    if (wantAbove)
    {
        if (db >= thresholdDb)
        {
            vSotDebug(gIvLogName, "%s: above expma=%d threshold=%d", __func__, db, thresholdDb);
            return OK;
        }
    }
    else
    {
        if (db < thresholdDb)
        {
            vSotDebug(gIvLogName, "%s: below expma=%d threshold=%d", __func__, db, thresholdDb);
            return OK;
        }
    }

    dbTemp = (float *)uListRemove(dbList, 0);
    if (dbTemp)
    {
        uFree(dbTemp);
    }
    return ERROR;
}

STATIC void intelligentVolumeTaskEntry(void)
{
    ulist_t *dbList = NULL;
    bool_t captureIsWorking = FALSE;

    vSotDebug(gIvLogName, "%s: task start", __func__);
    dbList = uListInit(0);
    if (NULL == dbList)
    {
        goto task_exit;
    }

    while (1)
    {
        usleep(IV_SAMPLE_INTERVAL_US);
        if (FALSE == intelligentVolumeEnableGet())
        {
            break;
        }
        if (FALSE == ivCheckWorkStatus()) /*处于通话中先拆链，后续非通话再重新enable，把链建上 */
        {
            if (TRUE == captureIsWorking) 
            {
                imDeviceNoiseCaptureEnable(FALSE);
                captureIsWorking = FALSE;
            }
            ivFreeDbList(dbList);
            continue;
        }

        if (FALSE == captureIsWorking)
        {
            imDeviceNoiseCaptureEnable(TRUE);
            captureIsWorking = TRUE;
        }

        if (gIvBoosted)
        {
            if (OK == ivCheckDbThresholdProcess(dbList, FALSE))
            {
                ivRestoreHandsfreeFromPfmConfig();
                gIvBoosted = 0;
                ivFreeDbList(dbList);
            }
        }
        else
        {
            if (OK == ivCheckDbThresholdProcess(dbList, TRUE))
            {
                ivApplyTargetHandsfree();
                gIvBoosted = 1;
                ivFreeDbList(dbList);
            }
        }
    }

    if (gIvBoosted)
    {
        ivRestoreHandsfreeFromPfmConfig();
        gIvBoosted = 0;
    }

task_exit:
    if (dbList)
    {
        ivFreeDbList(dbList);
        uListUninit(dbList);
        dbList = NULL;
    }
    if (TRUE == captureIsWorking)
    {
        imDeviceNoiseCaptureEnable(FALSE);
        captureIsWorking = FALSE;
    }
    gIvTaskRunning = 0;
    vSotDebug(gIvLogName, "%s: task exit", __func__);
}



STATIC void intelligentVolumeStartTask(void)
{
    if (gIvTaskRunning)
    {
        return;
    }
    gIvTaskRunning = 1;
    taskSpawn(IV_TASK_NAME, IV_TASK_PRIORITY, 0, IV_TASK_STACK, (FUNCPTR)intelligentVolumeTaskEntry,
                          0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}

void intelligentVolumeOnCfgEnableChanged(bool_t enabled)
{
    if (FALSE == enabled)
    {
        ivRestoreHandsfreeFromPfmConfig();
        gIvBoosted = 0;
        return;
    }
    intelligentVolumeStartTask();
}

STATIC status_t intelligentVolumeCallInfoChangedCb(int32_t chan, cfmCallInfo_t *callInfo)
{


    int32_t t = intelligentVolumeTargetLevelGet();
    mmVolumeLevel_e lv = ivLevelFromInt(t);

    if (NULL == callInfo)
    {
        return ERROR;
    }

    if (callInfo->callState == CALL_STATE_IDLE)
    {
        releaseCall(chan, INTELLIGENT_VOLUME_REGISTER_CFM_NAME);
    }
    else if (callInfo->callState == CALL_STATE_TALKING)
    {
        if (gIvBoosted)
        {
            mmDeviceVolumeSet(MM_DEV_AUDIO_HANDSFREE, MM_VOL_VOICE, lv); //平台进通话会按照配置重新setvolume，需要重新设置一下以覆盖平台设置的音量
        }
    }
    return OK;
}


STATIC status_t intelligentVolumeRegisterToCfm()
{
    cfmUiCbRegistry_t imRegistry;

    memset(&imRegistry, 0, sizeof(imRegistry));
    strcpy(imRegistry.moduleName, INTELLIGENT_VOLUME_REGISTER_CFM_NAME);
    imRegistry.onCallInfoChanged = intelligentVolumeCallInfoChangedCb;
    return cfmUiCbRegister(&imRegistry);
}

STATIC status_t intelligentVolumeConfigChangeCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    configChangeEvent_t *newEventParam = (configChangeEvent_t*)eventParam;
    if(newEventParam && 0 == strcmp(newEventParam->moduleName, CONFIG_PFM_MODULE) 
                    && 0 == strcmp(newEventParam->subModuleName, CONFIG_PFM_VOICE))
    {
        gIvBoosted = 0;
    }
}

void intelligentVolumeModuleInit(void)
{
    intelligentVolumeRegisterToCfm();
    uEventCare(CONFIG_EVENT_NAME, intelligentVolumeConfigChangeCb, NULL);
    if (OK != intelligentVolumeConfigModuleInit())
    {
        vSotError(gIvLogName, "config module init failed");
        return;
    }
    if (intelligentVolumeEnableGet())
    {
        intelligentVolumeStartTask();
    }
    vSotDebug(gIvLogName, "module init done");
}

void intelligentVolumeModuleUninit(void)
{
    intelligentVolumeConfigModuleUninit();
}
