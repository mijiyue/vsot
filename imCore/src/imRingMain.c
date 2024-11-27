#include "imCoreMain.h"
#include "imCallApi.h"
#include "vSotBaseDefs.h"
#include "cfmApi.h"
#include "mmApi.h"
#include "pfmEvent.h"
#include "uEvent.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "osaSem.h"
#include "uString.h"

#define IMRING_TASK_NAME            "imRingTask"
#define IMRING_TASK_PRIORITY        104
#define IMRING_TASK_STACK_SIZE      10*1024
#define IMRING_MSG_NUM_MAX          128
#define IMRING_FILE_SIZE            128


typedef struct imRingInfo
{
    char data1[IMRING_FILE_SIZE];
    char data2[IMRING_FILE_SIZE];
    char *cur_name;
    int cur_times;
    cfmRingReason_e cur_reason;
    char *restore_name;
    int restore_times;
    cfmRingReason_e restore_reason;
    int is_start;
    int need_restore;
}imRingInfo_t;

STATIC char *imRingLogName = "vsot.imCore.ringMain";
STATIC imRingInfo_t gImRingInfo;
const char reason_priority_tab[][2] = {{CFM_RING_REASON_DEFAULT,     2},
                                        {CFM_RING_REASON_INCOMING,    12},
                                        {CFM_RING_REASON_TIMEPLAN,    8},
                                        {CFM_RING_REASON_AUDITION,    5},
                                        {CFM_RING_REASON_ACTIVE_URI,  7},
                                        {CFM_RING_REASON_HTTP_API,    6},
                                        {CFM_RING_REASON_ATE,         3},
                                        {CFM_RING_REASON_DSSKEY,      9},
                                        {CFM_RING_REASON_IO,          4},
                                        {CFM_RING_REASON_TAMPER,      11},
                                        {CFM_RING_REASON_433,         10},
                                        {CFM_RING_REASON_MAX,         1},};

STATIC int imRingCheckPriority(cfmRingReason_e src, cfmRingReason_e dst)
{
    int i = 0;
    char src_priority = 0;
    char dst_priority = 0;

    for (i = 0; i < sizeof(reason_priority_tab) / sizeof(reason_priority_tab[0]); i++)
    {
        if (reason_priority_tab[i][0] == src)
        {
            src_priority = reason_priority_tab[i][1];
        }
        if (reason_priority_tab[i][0] == dst)
        {
            dst_priority = reason_priority_tab[i][1];
        }

        if (src_priority != 0 && dst_priority != 0)
        {
            break;
        }
    }

    return dst_priority - src_priority;
}

STATIC status_t imRingRestore(imRingInfo_t *imRingInfo)
{
    int32_t curCallChan = imCallCallInfoGetCurrentChan();
    cfmCallState_e curCallState = imCallCallInfoGetCallState(curCallChan);

    if (curCallState != CALL_STATE_IDLE)    /*这里应该检查声卡是不是空闲状态*/
    {
        vSotInfo(imRingLogName, "curCallState is not idle.\n");
        return ERROR;
    }

    if (imRingInfo->need_restore == TRUE && imRingInfo->is_start == FALSE)
    {
        imRingInfo->need_restore = FALSE;
        if (imRingInfo->restore_name != NULL && strlen(imRingInfo->restore_name) != 0)
        {
            vSotInfo(imRingLogName, "restore_name = [%s] : restore_times = [%d] : restore_reason = [%d].\n",
                imRingInfo->restore_name, imRingInfo->restore_times, imRingInfo->restore_reason);
            //cfmPlayRingWithReason(imRingInfo->restore_name, imRingInfo->restore_times, imRingInfo->restore_reason);
            if(CFM_RING_REASON_TAMPER == imRingInfo->restore_reason)
            {
                // imRingTonePlayWithReason(IM_TONE_TAMPER_TRIGGER, NULL, imRingInfo->restore_name, imRingInfo->restore_times, imRingInfo->restore_reason);
                cfmPlayRingWithReason(imRingInfo->restore_name,0,CFM_RING_REASON_TAMPER);
            }
            else
            {
                if(CFM_RING_REASON_IO == imRingInfo->restore_reason)    /*T76212 输入口触发拨号，警报声被打断后恢复铃声不能停止*/
                {
                    imRingTonePlayWithReason(IM_TONE_INPUT_TRIGGER, NULL, imRingInfo->restore_name, imRingInfo->restore_times, imRingInfo->restore_reason);
                }else
                {
                    imRingTonePlayWithReason(IM_TONE_RING, NULL, imRingInfo->restore_name, imRingInfo->restore_times, imRingInfo->restore_reason);
                }
            }
        }
        else
        {
            imLineoutControlProcess(curCallChan, curCallState);
        }
    }
    return OK;
}

STATIC status_t imRingStartProcess(imRingInfo_t *imRingInfo, const char *ring_path, int times, cfmRingReason_e reason)
{
    int32_t status = TRUE;
    int32_t curCallChan = imCallCallInfoGetCurrentChan();
    cfmCallState_e curCallState = imCallCallInfoGetCallState(curCallChan);
    
    if (imRingInfo == NULL)
    {
        return ERROR;
    }

    imRingInfo->is_start = TRUE;
    uStrSafeCopy(imRingInfo->cur_name, IMRING_FILE_SIZE, ring_path);
    imRingInfo->cur_times = times;
    imRingInfo->cur_reason = reason;

    imLineoutControlProcess(curCallChan, curCallState);

    uEventRaise("IM_EVENT_RING_CHANGED", &status, sizeof(int32_t));

    vSotInfo(imRingLogName, "cur_name = [%s] : cur_times = [%d] : cur_reason = [%d].\n",
        imRingInfo->cur_name, imRingInfo->cur_times, imRingInfo->cur_reason);
    return OK;
}

status_t imRingRestoreRingDelByReason(cfmRingReason_e reason)
{
    if(gImRingInfo.restore_reason == reason)
    {
        gImRingInfo.need_restore = FALSE;
        gImRingInfo.restore_reason = -1;
        memset(gImRingInfo.restore_name, 0, IMRING_FILE_SIZE);
    }
    
    return OK;
}

STATIC status_t imRingTransferProcess(imRingInfo_t *imRingInfo)
{
    char *temp = NULL;

    if (imRingInfo == NULL || imRingInfo->is_start == FALSE)
    {
        return ERROR;
    }

    imRingInfo->need_restore = TRUE;            /*把当前铃声转移成需要恢复的*/
    imRingInfo->is_start = FALSE;               /*所以状态变成需要恢复且没有正在播放*/

    temp = imRingInfo->restore_name;
    imRingInfo->restore_name = imRingInfo->cur_name;
    imRingInfo->restore_times = imRingInfo->cur_times;
    imRingInfo->restore_reason = imRingInfo->cur_reason;

    imRingInfo->cur_name = temp;
    imRingInfo->cur_reason = -1;
    memset(imRingInfo->cur_name, 0, IMRING_FILE_SIZE);

    //mmDeviceRingStop(MM_DEV_AUDIO_HANDSFREE);   /*确保当前真的没有正在播放*/

    vSotInfo(imRingLogName, "restore_name = [%s] : restore_times = [%d] : restore_reason = [%d].\n",
        imRingInfo->restore_name, imRingInfo->restore_times, imRingInfo->restore_reason);
    return OK;
}

STATIC status_t imRingStopProcess(imRingInfo_t *imRingInfo, const char *ring_path, int times, cfmRingReason_e reason)
{
    int32_t status = FALSE;

    if (imRingInfo == NULL)
    {
        vSotInfo(imRingLogName, "imRingInfo is null.\n");
        return ERROR;
    }

    if (imRingInfo->need_restore)
    {
        if (reason == imRingInfo->restore_reason)
        {
            vSotInfo(imRingLogName, "clean need restore ring.\n");
            imRingInfo->need_restore = FALSE;
            imRingInfo->restore_reason = -1;    /*这样用是不规范的,但是cfmRingReason_e枚举没有空闲项,暂时这么处理*/
        }
    }

    if (reason == imRingInfo->cur_reason || strcmp(ring_path, imRingInfo->cur_name) == 0)
    {
        vSotInfo(imRingLogName, "stop current ring.\n");
        imRingInfo->is_start = FALSE;
        imRingInfo->cur_reason = -1;
        memset(imRingInfo->cur_name, 0, IMRING_FILE_SIZE);
    }

    if(imRingInfo->need_restore == FALSE && imRingInfo->is_start == FALSE)
    {
        uEventRaise("IM_EVENT_RING_CHANGED", &status, sizeof(int32_t));
    }

    imRingRestore(imRingInfo);
    return OK;
}

STATIC status_t imRingInterruptProcess(imRingInfo_t *imRingInfo, const char *ring_path, int times, cfmRingReason_e reason)
{
    if (imRingInfo == NULL)
    {
        return ERROR;
    }
    vSotInfo(imRingLogName, "Interrupt.\n");

    imRingTransferProcess(&imRingInfo);
    mmDeviceRingStop(MM_DEV_AUDIO_HANDSFREE);
    imRingStartProcess(imRingInfo, ring_path, times, reason);
    return OK;
}

status_t imRingStopWithEvent(char *name)
{
    imRingStopProcess(&gImRingInfo, name, 0, -1);
    return OK;
}

status_t imRingCheckPriorityByReason(cfmRingReason_e reason)
{
    return imRingCheckPriority(gImRingInfo.cur_reason, reason);
}

STATIC bool_t imRingPriorityCheckProcess(const char *ringName, int32_t playTimes, cfmRingReason_e reason)
{
    if (ringName == NULL)
    {
        return FALSE;
    }
    vSotInfo(imRingLogName, "ring_name = [%s] : play_times = [%d] : reason = [%d].\n", ringName, playTimes, reason);

    if (gImRingInfo.is_start)                       /*当前正在播铃声*/
    {
        if (imRingCheckPriority(gImRingInfo.cur_reason, reason) > 0)
        {
            imRingInterruptProcess(&gImRingInfo, ringName, playTimes, reason);
        }
        else
        {
            vSotWarn(imRingLogName, "High priority ring is playing.\n");
            return FALSE;
        }
    }
    else                                            /*当前没有播铃声*/
    {
        imRingStartProcess(&gImRingInfo, ringName, playTimes, reason);
    }

    return TRUE;
}

status_t imRingNeedStopCheckByAlertingCallAndTryingCall()
{
    if (gImRingInfo.is_start && gImRingInfo.cur_reason == CFM_RING_REASON_TAMPER)
    {
        imRingTransferProcess(&gImRingInfo);
    }
    return OK;
}

bool_t imRingNeedStopCheckByImcomingCall(int32_t chan)
{
    if (gImRingInfo.is_start && gImRingInfo.cur_reason != CFM_RING_REASON_INCOMING)
    {
        if (TRUE == cfmCallGetLocalPlay(chan, MM_STREAM_AUDIO))
        {
            imRingTransferProcess(&gImRingInfo);
            return FALSE;
        }
        else
        {
            /* T56745 解决 按键组播播音乐(remote only) 打断 按键 audioPlay 播音乐, 组播播音乐结束, audioPlay 未恢复播放音乐的问题. */
            if (gImRingInfo.cur_reason == CFM_RING_REASON_DSSKEY || gImRingInfo.cur_reason == CFM_RING_REASON_433)
            {
                return FALSE;
            }
            else
            {
                return TRUE;
            }
        }
    }
    else if (FALSE == gImRingInfo.is_start && TRUE == gImRingInfo.need_restore)
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

bool_t imRingStateGet()
{
    return gImRingInfo.is_start;
}

STATIC bool_t imRingStopCheckProcess(cfmRingReason_e reason)
{
    // int32_t curCallChan = imCallCallInfoGetCurrentChan();
    // cfmCallState_e curCallState = imCallCallInfoGetCallState(curCallChan);
    //if (curCallState != CALL_STATE_IDLE && gImRingInfo.cur_reason == CFM_RING_REASON_INCOMING)
    //{
        /*
         *通话响铃有三种情况
         *手动接听:直接开始响铃,经过imRing打断当前铃声播放,cur_reason=INCOMING
         *自动接听:不响铃,但是立刻接听会停止当前播放,并且不经过imRing
         *静音模式:不响铃,并且不立刻接听,但是仍然需要停止当前播放
         *所以,当手动接听cur_reason == INCOMING时不能停,否则会把来电铃声停了;
         *但只有这一个条件,挂断电话的时候也停不了,得再加上curCallState != CALL_STATE_IDLE
         *其他情况,cur_reason != INCOMING,会往下执行transfer,在挂断时恢复
         */
        //vSotInfo(imRingLogName, "the call is ringing,can not stop.\n");
        //return FALSE;
    //}

    vSotInfo(imRingLogName, "stop reason = [%d].\n", reason);
    
    if (gImRingInfo.is_start)
    {
        if (imRingCheckPriority(gImRingInfo.cur_reason, reason) < 0)
        {
            imRingStopProcess(&gImRingInfo, "", 0, reason);
            vSotWarn(imRingLogName, "High priority ring is playing,can not stop.\n");
            return FALSE;
        }
        else
        {
            imRingStopProcess(&gImRingInfo, "", 0, reason);

            if (gImRingInfo.cur_reason != CFM_RING_REASON_MAX)
            {
                imRingTransferProcess(&gImRingInfo);
            }
        }
    }
    else
    {
        imRingStopProcess(&gImRingInfo, "", 0, reason);
    }

    return TRUE;
}

status_t imRingModuleInit()
{
    memset(&gImRingInfo, 0, sizeof(imRingInfo_t));
    gImRingInfo.cur_name = gImRingInfo.data1;
    gImRingInfo.restore_name = gImRingInfo.data2;

    //uEventCare(PFM_EVENT_REPORT_NAME, imRingStopWithEvent, NULL);
    cfmRingPriorityCheckCbRegister(imRingPriorityCheckProcess);
    cfmRingStopCheckCbRegister(imRingStopCheckProcess);
    return OK;
}

status_t imRingModuleUninit()
{
    //uEventClear(PFM_EVENT_REPORT_NAME, imRingStopWithEvent, NULL);
    return OK;
}


