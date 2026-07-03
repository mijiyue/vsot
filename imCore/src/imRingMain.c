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

#define IMRING_RESTORE_LIST_SIZE   2


typedef enum
{
    PLAY_TYPE_RING,
    PLAY_TYPE_TONE,
}imRingPlayType_e;

typedef struct // RING信息
{
    char name[IMRING_FILE_SIZE];
    cfmRingReason_e reason;
    int playTimes;
}imPlayRingInfo_t;

typedef struct // tone 信息
{
    cfmToneType_e toneType;
}imPlayToneInfo_t;

typedef struct
{              
    imRingPlayType_e playType;
    imPlayRingInfo_t ringInfo;
    imPlayToneInfo_t toneInfo;
    // union {
    //     imPlayRingInfo_t ringInfo;
    //     imPlayToneInfo_t toneInfo;
    // } info;
}imPlayInfo_t;

typedef struct
{
    imRingPlayType_e type;
    int32_t id;          // RingReason或ToneType值
    int32_t priority;  
}imRingTonePriorityInfo_t;

typedef struct
{
    imPlayInfo_t curPlayInfo;
    uint32_t curPriority;
    // imPlayInfo_t restore_Info;
    ulist_t *restoreInfoList; //可能要存储多个信息，比如通话打断前一个timeplan铃声，通话中又播了开门提示音，提示音播完通话铃声要恢复,通话结束后要恢复timeplan铃声
    int is_start;
    int need_restore;
    SEM_ID restoreListLock;
}imRingInfo_t;

STATIC char *imRingLogName = "vsot.imCore.ringMain";
STATIC imRingInfo_t gImRingInfo = {0};

STATIC imRingTonePriorityInfo_t g_priorityTable[]={
                                        {PLAY_TYPE_RING,CFM_RING_REASON_DEFAULT,     2},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_INCOMING,    12},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_TIMEPLAN,    8},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_AUDITION,    5},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_ACTIVE_URI,  7},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_HTTP_API,    6},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_ATE,         3},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_DSSKEY,      9},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_IO,          7},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_TAMPER,      11},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_433,         10},
                                        {PLAY_TYPE_RING,CFM_RING_REASON_FORCE_ENTRY, 11}, 
                                        {PLAY_TYPE_RING,CFM_RING_REASON_CALL_FAIL,   11}, 
                                        {PLAY_TYPE_RING,CFM_RING_REASON_MAX,         1}, //各种提示音的reason，比如开门等
                                        /*tone*/
                                        {PLAY_TYPE_TONE,TONE_NONE,                   12},//特殊指代停止tone时候的类型(0)，方便参数统一处理 
                                        {PLAY_TYPE_TONE,TONE_ALERTING,               12},    
                                        {PLAY_TYPE_TONE,TONE_CALLWAITING,            12},  
                                        {PLAY_TYPE_TONE,TONE_BUSY,                   12},    
                                       };

STATIC status_t imRingTransferProcess(imRingInfo_t *imRingInfo);

STATIC status_t isToneTypeForRestore(cfmToneType_e toneType)
{
    switch (toneType)
    {
        case TONE_ALERTING:
        case TONE_CALLWAITING:
        {
            return TRUE;
        }
        default:
        {
            return FALSE;
        }
    }


}
STATIC void restoreListUnLock()
{
    if (gImRingInfo.restoreListLock)
    {
        semGive(gImRingInfo.restoreListLock);
    }
}

STATIC void restoreListLock()
{
    if (gImRingInfo.restoreListLock)
    {
        semTake(gImRingInfo.restoreListLock, WAIT_FOREVER);
    }
}


STATIC int imRingGetEventPriority(imPlayInfo_t *playInfo)
{
    int32_t i = 0;
    int32_t tableSize = sizeof(g_priorityTable)/sizeof(imRingTonePriorityInfo_t);
    
    if (playInfo == NULL)
    {
        vSotError(imRingLogName, "playInfo is null.\n");
        return 0;
    }
    switch (playInfo->playType)
    {
        case PLAY_TYPE_RING:
        {
            for(i = 0; i < tableSize; i++)
            {
                if(g_priorityTable[i].type == playInfo->playType && g_priorityTable[i].id == playInfo->ringInfo.reason)
                {
                    return g_priorityTable[i].priority;
                }
            }
            break;
        }
        case PLAY_TYPE_TONE:
        {
            for(i = 0; i < tableSize; i++)
            {
                if(g_priorityTable[i].type == playInfo->playType && g_priorityTable[i].id == playInfo->toneInfo.toneType)
                {
                    return g_priorityTable[i].priority;
                }
            }
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}



STATIC status_t imRingRestore(imRingInfo_t *imRingInfo)
{
    int32_t curCallChan = imCallCallInfoGetCurrentChan();
    cfmCallState_e curCallState = imCallCallInfoGetCallState(curCallChan);
    int32_t lastPos = 0;
    imPlayInfo_t *tempPlayInfo = NULL;
    imPlayInfo_t backupPlayInfo = {0};
    int32_t shouldRestore = FALSE;
    if (imRingInfo == NULL)
    {
        vSotError(imRingLogName, "playInfo is null.\n");
        return ERROR;
    }

    if (imRingInfo->need_restore == TRUE && imRingInfo->is_start == FALSE)
    {
        restoreListLock();
        lastPos = uListSize(imRingInfo->restoreInfoList);
        if (lastPos > 0)
        {
            tempPlayInfo = uListGet(imRingInfo->restoreInfoList, lastPos-1);
            if (tempPlayInfo)
            {
                switch (curCallState)  /*判断哪些要恢复，哪些不恢复*/
                {
                    case CALL_STATE_IDLE:
                    {
                        shouldRestore = TRUE;
                        break;
                    }
                    case CALL_STATE_INCOMING:
                    case CALL_STATE_DIALING:
                    case CALL_STATE_TRYING:
                    case CALL_STATE_ALERTING:
                    case CALL_STATE_RING:
                    {
                        if((PLAY_TYPE_RING == tempPlayInfo->playType && CFM_RING_REASON_INCOMING == tempPlayInfo->ringInfo.reason) || PLAY_TYPE_TONE == tempPlayInfo->playType)
                        {
                            shouldRestore = TRUE;
                        }
                        break;

                    }
                    default:
                    {
                        break;
                    }
                }
            }

            if (shouldRestore)
            {
                memcpy(&backupPlayInfo, tempPlayInfo, sizeof(imPlayInfo_t));

                uListRemoveAndFree(imRingInfo->restoreInfoList, lastPos-1, NULL);
                if (uListSize(imRingInfo->restoreInfoList) == 0)
                {
                    imRingInfo->need_restore = FALSE;
                }
                restoreListUnLock();

                if(PLAY_TYPE_RING == backupPlayInfo.playType && 0 != strlen(backupPlayInfo.ringInfo.name))
                {
                    vSotInfo(imRingLogName, "restore_name = [%s] : restore_times = [%d] : restore_reason = [%d],restore_size=[%d].\n",
                        backupPlayInfo.ringInfo.name, backupPlayInfo.ringInfo.playTimes, backupPlayInfo.ringInfo.reason, lastPos);
                    cfmPlayRingWithReason(backupPlayInfo.ringInfo.name, backupPlayInfo.ringInfo.playTimes, backupPlayInfo.ringInfo.reason);
                }
                else if (PLAY_TYPE_TONE == backupPlayInfo.playType && TONE_NONE != backupPlayInfo.toneInfo.toneType)
                {
                    cfmPlayTone(backupPlayInfo.toneInfo.toneType);
                }

            }
            else
            {
                restoreListUnLock();
                vSotInfo(imRingLogName, "curCallState [%d] do not restore.\n",curCallState);

            }


        }
        else
        {   
            restoreListUnLock();
            imLineoutControlProcess(curCallChan, curCallState);
        }

    }
    return OK;
}

STATIC status_t imRingStartProcess(imRingInfo_t *imRingInfo, imPlayInfo_t *playInfo, uint32_t newPriority) //用来更新全局变量
{
    int32_t status = TRUE;
    int32_t curCallChan = imCallCallInfoGetCurrentChan();
    cfmCallState_e curCallState = imCallCallInfoGetCallState(curCallChan);
    imPlayInfo_t *restoreInfo = NULL;
    if (imRingInfo == NULL || playInfo == NULL)
    {
        return ERROR;
    }

    memset(&imRingInfo->curPlayInfo, 0 ,sizeof(imPlayInfo_t));
    memcpy(&imRingInfo->curPlayInfo, playInfo, sizeof(imPlayInfo_t));
    imRingInfo->curPriority = newPriority;
    imRingInfo->is_start = TRUE;

    imLineoutControlProcess(curCallChan, curCallState);

    uEventRaise("IM_EVENT_RING_CHANGED", &status, sizeof(int32_t));

    vSotInfo(imRingLogName, "cur_type = [%d] : cur_id = [%d]. is_start=%d\n",
        imRingInfo->curPlayInfo.playType, (imRingInfo->curPlayInfo.playType == PLAY_TYPE_RING) ? imRingInfo->curPlayInfo.ringInfo.reason : imRingInfo->curPlayInfo.toneInfo.toneType, imRingInfo->is_start);
    return OK;
}


STATIC status_t imRingTransferProcess(imRingInfo_t *imRingInfo)
{
    imPlayInfo_t *restoreInfo = NULL;
 
    if (imRingInfo == NULL || imRingInfo->is_start == FALSE)
    {
        return ERROR;
    }
    if(imRingInfo->curPlayInfo.playType == PLAY_TYPE_RING && imRingInfo->curPlayInfo.ringInfo.reason == CFM_RING_REASON_MAX)//提示音不恢复
    {
        return ERROR;
    }
    else if (imRingInfo->curPlayInfo.playType == PLAY_TYPE_TONE && !isToneTypeForRestore(imRingInfo->curPlayInfo.toneInfo.toneType))
    {
        return ERROR;
    }
    imRingInfo->need_restore = TRUE;            /*把当前铃声转移成需要恢复的*/
    imRingInfo->is_start = FALSE;               /*所以状态变成需要恢复且没有正在播放*/

    restoreListLock();
    if (uListSize(imRingInfo->restoreInfoList) > IMRING_RESTORE_LIST_SIZE)
    {
        vSotError(imRingLogName, "restoreInfoList is full .\n");
        restoreListUnLock();
        return ERROR;
    }

    restoreInfo = uMalloc(sizeof(imPlayInfo_t));
    if (!restoreInfo)
    {
        vSotError(imRingLogName, "playInfo malloc error .\n");
        restoreListUnLock();
        return ERROR;
    }
    memcpy(restoreInfo, &imRingInfo->curPlayInfo, sizeof(imPlayInfo_t));
    uListAppend(imRingInfo->restoreInfoList, restoreInfo);
    restoreListUnLock();
    memset(&imRingInfo->curPlayInfo, 0, sizeof(imPlayInfo_t));
    //mmDeviceRingStop(MM_DEV_AUDIO_HANDSFREE);   /*确保当前真的没有正在播放*/

    vSotInfo(imRingLogName, "restore_type = [%d] : restore_name = [%s] : restore_id = [%d].\n",
        restoreInfo->playType, restoreInfo->ringInfo.name, (restoreInfo->playType == PLAY_TYPE_RING) ? restoreInfo->ringInfo.reason : restoreInfo->toneInfo.toneType);
    return OK;
}

STATIC status_t imRingStopProcess(imRingInfo_t *imRingInfo, imPlayInfo_t *playInfo)
{
    int32_t status = FALSE;
    int32_t pos = 0;
    imPlayInfo_t *tempPlayInfo = NULL;
    int32_t curCallChan = imCallCallInfoGetCurrentChan();
    cfmCallState_e curCallState = imCallCallInfoGetCallState(curCallChan);
    if (imRingInfo == NULL || playInfo == NULL)
    {
        vSotInfo(imRingLogName, "imRingInfo is null.\n");
        return ERROR;
    }

    if (imRingInfo->need_restore)
    {

        if (PLAY_TYPE_RING == playInfo->playType)
        {   
            restoreListLock();
            while (!uListEol(imRingInfo->restoreInfoList, pos))
            {
                tempPlayInfo = uListGet(imRingInfo->restoreInfoList, pos);
                if (tempPlayInfo && tempPlayInfo->playType==playInfo->playType &&tempPlayInfo->ringInfo.reason == playInfo->ringInfo.reason)
                {
                    uListRemoveAndFree(imRingInfo->restoreInfoList, pos, NULL);
                    continue;
                }
                pos++;
            }
            restoreListUnLock();
        }
        else
        {
            restoreListLock();
            while (!uListEol(imRingInfo->restoreInfoList, pos))
            {
                tempPlayInfo = uListGet(imRingInfo->restoreInfoList, pos);
                if (tempPlayInfo && tempPlayInfo->playType==playInfo->playType)  //tone stop没有类型，暂时全部删除
                {
                    uListRemoveAndFree(imRingInfo->restoreInfoList, pos, NULL);
                    continue;
                }
                pos++;
            }
            restoreListUnLock();
        }
    }

    if (playInfo->playType == imRingInfo->curPlayInfo.playType)
    {
        if (playInfo->playType == PLAY_TYPE_RING)
        {
            if (playInfo->ringInfo.reason == imRingInfo->curPlayInfo.ringInfo.reason || strcmp(playInfo->ringInfo.name, imRingInfo->curPlayInfo.ringInfo.name) == 0)
            {
                vSotInfo(imRingLogName, "stop current ring.\n");
                imRingInfo->is_start = FALSE;
                memset(&imRingInfo->curPlayInfo, 0, sizeof(imPlayInfo_t));
                imRingInfo->curPriority = 0;
            }
        }
        else
        {   
            vSotInfo(imRingLogName, "stop current tone.\n");
            imRingInfo->is_start = FALSE;
            memset(&imRingInfo->curPlayInfo, 0, sizeof(imPlayInfo_t));
            imRingInfo->curPriority = 0;
        }
    }

    if(imRingInfo->need_restore == FALSE && imRingInfo->is_start == FALSE)
    {
        uEventRaise("IM_EVENT_RING_CHANGED", &status, sizeof(int32_t));
    }
    imLineoutControlProcess(curCallChan, curCallState);
    imRingRestore(imRingInfo);
    return OK;
}


status_t imRingStopWithEvent(char *name)
{
    if(name == NULL)
    {
        vSotError(imRingLogName, "playInfo is null.\n");
        return ERROR;
    }
    vSotInfo(imRingLogName, "stop_ring_name = [%s]\n", name);
    imPlayInfo_t playInfo = {0};
    playInfo.playType = PLAY_TYPE_RING;
    uStrSafeCopy(playInfo.ringInfo.name, sizeof(playInfo.ringInfo.name), name);
    playInfo.ringInfo.reason = 0;
    playInfo.ringInfo.playTimes = -1;
    imRingStopProcess(&gImRingInfo, &playInfo);
    return OK;
}


//是否打断当前播放：数值更高优先级，或特定低优先级的reason 也要能播放
STATIC bool_t imRingShouldInterrupt(uint32_t newPriority, imPlayInfo_t *playInfo)
{
    if (newPriority > gImRingInfo.curPriority)
    {
        return TRUE;
    }

    if (playInfo->playType == PLAY_TYPE_RING)
    {
        switch (playInfo->ringInfo.reason)
        {
            case CFM_RING_REASON_MAX:         /* 提示音，低优先级但需立即播放 */
            case CFM_RING_REASON_TAMPER:
            case CFM_RING_REASON_FORCE_ENTRY:
            case CFM_RING_REASON_CALL_FAIL:   /*某些重要的reason也要能播放*/
                return TRUE;
            default:
                break;
        }
    }

    return FALSE;
}

STATIC bool_t imRingTonePriorityCheckProcess(imPlayInfo_t * playInfo)
{
    int32_t newPriority;
    if (playInfo == NULL)
    {
        vSotError(imRingLogName, "playInfo is null.\n");
        return FALSE;
    }
    vSotInfo(imRingLogName, "play_type = [%d],ring_name = [%s] : play_times = [%d] : id = [%d] .\n", playInfo->playType, playInfo->ringInfo.name, playInfo->ringInfo.playTimes, (playInfo->playType == PLAY_TYPE_RING) ? playInfo->ringInfo.reason : playInfo->toneInfo.toneType);

    newPriority = imRingGetEventPriority(playInfo);
    if (gImRingInfo.is_start)                       /*当前正在播铃声*/
    {
        if (imRingShouldInterrupt(newPriority, playInfo)) /* 高优先级或强制抢占，保存当前到待恢复链表 */
        {
            vSotInfo(imRingLogName, "Interrupt.\n");

            imRingTransferProcess(&gImRingInfo);
            mmDeviceRingStop(MM_DEV_AUDIO_HANDSFREE);
            imRingStartProcess(&gImRingInfo, playInfo, newPriority);
        }
        else if (newPriority == gImRingInfo.curPriority) //相同优先级覆盖
        {
            mmDeviceRingStop(MM_DEV_AUDIO_HANDSFREE);
            imRingStartProcess(&gImRingInfo, playInfo, newPriority);
        }
        else
        {
            vSotWarn(imRingLogName, "High priority ring is playing.\n");
            return FALSE;
        }
    }
    else                                            /*当前没有播铃声*/
    {
        imRingStartProcess(&gImRingInfo, playInfo, newPriority); //更新新的信息到全局变量
    }

    return TRUE;
}

STATIC bool_t imRingPriorityCheckProcess(const char *ringName, int32_t playTimes, cfmRingReason_e reason)
{
    imPlayInfo_t playInfo = {0};
    playInfo.playType = PLAY_TYPE_RING;
    uStrSafeCopy(playInfo.ringInfo.name, sizeof(playInfo.ringInfo.name), ringName);
    playInfo.ringInfo.reason = reason;
    playInfo.ringInfo.playTimes = playTimes;

    return imRingTonePriorityCheckProcess(&playInfo);
}

STATIC bool_t imTonePriorityCheckProcess(cfmToneType_e toneType, cfmAudioDev_e audioDev)
{
    imPlayInfo_t playInfo = {0};
    playInfo.playType = PLAY_TYPE_TONE;
    playInfo.toneInfo.toneType = toneType;
    return imRingTonePriorityCheckProcess(&playInfo);
}



bool_t imRingStateGet()
{
    return gImRingInfo.is_start;
}

STATIC bool_t imRingToneStopCheckProcess(imPlayInfo_t * playInfo)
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
    int32_t newPriority = 0;
    int32_t ret = TRUE;
    if (playInfo == NULL)
    {
        vSotError(imRingLogName, "playInfo is null.\n");
        return FALSE;
    }
    vSotInfo(imRingLogName, "stopType = [%d],stopId=[%d]\n", playInfo->playType,(playInfo->playType == PLAY_TYPE_RING) ? playInfo->ringInfo.reason : playInfo->toneInfo.toneType);
    


    if (gImRingInfo.is_start)
    {
        newPriority = imRingGetEventPriority(playInfo);
        if (newPriority < gImRingInfo.curPriority)
        {
            vSotWarn(imRingLogName, "High priority ring is playing,can not stop.\n");
            ret = FALSE;
        }
        else if (newPriority > gImRingInfo.curPriority)
        {
            imRingTransferProcess(&gImRingInfo);  //高优先级停止正在播的低优先级，低优先级后面要恢复
        }
        else
        {

        }
    }
    else
    {
        
    }

    imRingStopProcess(&gImRingInfo, playInfo);

    return ret;
}

STATIC bool_t imRingStopCheckProcess(cfmRingReason_e reason)
{

    imPlayInfo_t playInfo = {0};
    playInfo.playType = PLAY_TYPE_RING;
    playInfo.ringInfo.reason = reason;
    return imRingToneStopCheckProcess(&playInfo);
}



STATIC bool_t imToneStopCheckProcess(cfmAudioDev_e audioDev)
{
    imPlayInfo_t playInfo = {0};
    playInfo.playType = PLAY_TYPE_TONE;
    playInfo.toneInfo.toneType = TONE_NONE;
    return imRingToneStopCheckProcess(&playInfo);
}


status_t imRingModuleInit()
{
    memset(&gImRingInfo, 0, sizeof(imRingInfo_t));
    if (NULL == gImRingInfo.restoreInfoList)
    {
        gImRingInfo.restoreInfoList = uListInit(0);
    }
    gImRingInfo.restoreListLock = semMCreate(SEM_Q_FIFO);

    //uEventCare(PFM_EVENT_REPORT_NAME, imRingStopWithEvent, NULL);
    cfmRingPriorityCheckCbRegister(imRingPriorityCheckProcess);
    cfmRingStopCheckCbRegister(imRingStopCheckProcess);
    cfmTonePriorityCheckCbRegister(imTonePriorityCheckProcess);
    cfmToneStopCheckCbRegister(imToneStopCheckProcess);

    return OK;
}

status_t imRingModuleUninit()
{
    //uEventClear(PFM_EVENT_REPORT_NAME, imRingStopWithEvent, NULL);
    return OK;
}


