#include "avRecordApi.h"
#include "avRecordMain.h"
#include "avRecordConfig.h"
#include "avRecordSend.h"
#include "avRecordEventListener.h"
#include "vSotBaseDefs.h"
#include "uMem.h"
#include "uString.h"
#include "logApi.h"
#include "osaTask.h"
#include "uTimer.h"
#include "cfmApi.h"
#include "avRecordUtils.h"
#include "relayLogs.h"
#include "uEvent.h"
#include "uAsyncCall.h"
#include "avRecordSave.h"
#include "vSotConfigItem.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define AV_RECORD_TASK_NAME             "avRecordTask"
#define AV_RECORD_TASK_PRIORITY         104
#define AV_RECORD_TASK_STACK_SIZE       4*1024
#define AV_RECORD_MSG_NUM_MAX           32
#define AV_RECORD_TRIGGER_INPUT         "input"
#define AV_RECORD_TRIGGER_OUTPUT        "output"
#define AV_RECORD_TRIGGER_PERSON_DETECT "aiDetect"
#define AV_RECORD_TRIGGER_KEYWORD       "keyword"
#define AV_RECORD_TRIGGER_CALL          "call"
#define AV_RECODE_TIMEOUT_SPLIT          60

STATIC char* avRecordLogName = "vsot.avRecord.Main";

STATIC MSG_Q_ID gAvRecordMsgQ = NULL;
STATIC bool_t gAvRecordInitialized = FALSE;
STATIC int32_t gSystemIsStarted = 0;
STATIC avRecordContext_t gAvRecordContext;

status_t avRecordMsgSend(avRecordMsg_t *msg)
{
    if (!gAvRecordMsgQ)
    {
        vSotWarn(avRecordLogName, "msgQ is Null.\n");
        return ERROR;
    }

    return msgQSend(gAvRecordMsgQ, (char *)msg, sizeof(avRecordMsg_t), NO_WAIT, MSG_PRI_NORMAL);
}

STATIC char *avRecordEventToString(avRecordEventType_e event)
{    
    switch(event)
    {
        case AV_RECORD_EVENT_TIMEOUT:  return "timer";
        case AV_RECORD_EVENT_INPUT:  return "input";
        case AV_RECORD_EVENT_OUTPUT: return "output";
        case AV_RECORD_EVENT_CALL:   return "call";
        case AV_RECORD_EVENT_PERSON_DETECT: return "person detect";
        case AV_RECORD_EVENT_KEYWORD: return "keyword";
        case AV_RECORD_EVENT_CONFIG_CHANGED: return "config changed";
        default:  return "invalid event";
    }
}

status_t avRecordFileInfoClear()
{
    if (gAvRecordContext.info.fileName)
    {
        uFree(gAvRecordContext.info.fileName);
        gAvRecordContext.info.fileName = NULL;
    }

    if (gAvRecordContext.info.localPath)
    {
        uFree(gAvRecordContext.info.localPath);
        gAvRecordContext.info.localPath = NULL;
    }

    return OK;
}

status_t avRecordContextClear()
{
    avRecordFileInfoClear();

    if (gAvRecordContext.info.extra)
    {
        uFree(gAvRecordContext.info.extra);
        gAvRecordContext.info.extra = NULL;
    }

    memset(&gAvRecordContext, 0, sizeof(avRecordContext_t));
    return OK;
}

char* avRecordGetFileName()
{
    return gAvRecordContext.info.fileName;
}

status_t avRecordTimerOutInform()
{
    avRecordMsg_t msg;

    memset(&msg, 0, sizeof(avRecordMsg_t));
    msg.event = AV_RECORD_EVENT_TIMEOUT;

    avRecordMsgSend(&msg);
    return OK;
}

#ifdef __PLATFORM_MASTER_V4__

status_t avRecordSplitTimeOutInform()
{
    avRecordSendContext_t info;
    int32_t time = AV_RECODE_TIMEOUT_SPLIT;
    cfmLocalRecordInfo_t localRecordInfo;

    vSotDebug(avRecordLogName, "avRecordSplitTimeOutInform start");
    memset(&localRecordInfo, 0, sizeof(cfmLocalRecordInfo_t));
    localRecordInfo.fileName = gAvRecordContext.info.localPath;
    localRecordInfo.audioDev = AUDIO_DEV_HANDFREE; // 写死，有需求再修改
    localRecordInfo.videoDev = VIDEO_DEV_FRONT_CAMERA; // 写死，有需求再修改
    localRecordInfo.recordType = gAvRecordContext.info.format;
    localRecordInfo.recordFileType = gAvRecordContext.info.recordFileType;
    cfmLocalRecordStop(&localRecordInfo);
    
    memset(&info, 0, sizeof(avRecordSendContext_t));
    info.saveType = avRecordConfigSaveTypeGet();
    uStrSafeCopy(info.localPath, sizeof(info.localPath), gAvRecordContext.info.localPath);
    uStrSafeCopy(info.fileName, sizeof(info.fileName), gAvRecordContext.info.fileName);

    if (info.saveType == AV_RECORD_SAVE_TYPE_SERVER || info.saveType == AV_RECORD_SAVE_TYPE_BOTH)
    {
        uAsyncCall(avRecordServerFdOpen, &info);
    }

    gAvRecordContext.info.nums--;
    if (gAvRecordContext.info.nums > 0)
    {   
        avRecordFileInfoClear();
        avRecordLocalPathGet(&gAvRecordContext.info);
        cfmLocalRecordStart(&localRecordInfo);
        avRecordDeleteFile(gAvRecordContext.info.localPath);
        if (1 == gAvRecordContext.info.nums)
        {
            time = gAvRecordContext.info.time % AV_RECODE_TIMEOUT_SPLIT;
        }
        gAvRecordContext.timerId = uTimerAddSec(avRecordTimerOutInform, NULL, time);
    }
}

status_t avRecordConfigChange(avRecordConfigChangeInfo_t *changeInfo)
{
    avRecordMsg_t msg;

    if (NULL == changeInfo)
    {
        vSotWarn(avRecordLogName, "changeInfo is NULL");
        return ERROR;
    }

    memset(&msg, 0, sizeof(avRecordMsg_t));
    msg.event = AV_RECORD_EVENT_CONFIG_CHANGED;
    msg.u.configChanged.avRecordEnableChanged = changeInfo->avRecordEnableChanged;
    msg.u.configChanged.avRecordServerChanged = changeInfo->avRecordServerChanged;

    avRecordMsgSend(&msg);
    return OK;
}

status_t avRecordStartProcess(avRecordInfo_t * recordinfo)
{
    int32_t times = 0;
    avRecordLogsInfo_t info;
    cfmLocalRecordInfo_t localRecordInfo;

    if (NULL == recordinfo)
    {
        vSotWarn(avRecordLogName, "recordinfo is NULL");
        return ERROR;
    }

    gAvRecordContext.info.time = avRecordConfigTriggerTimeGet();
    if (gAvRecordContext.info.time <= 0)
    {
        vSotWarn(avRecordLogName, "avRecord time is invalid");
        return ERROR;
    }

    gAvRecordContext.info.nums = (gAvRecordContext.info.time + AV_RECODE_TIMEOUT_SPLIT - 1) / AV_RECODE_TIMEOUT_SPLIT;
    if (gAvRecordContext.info.nums <= 0)
    {
        vSotWarn(avRecordLogName, "avRecord nums is invalid");
        return ERROR;
    }

    times = (gAvRecordContext.info.time > AV_RECODE_TIMEOUT_SPLIT) ? AV_RECODE_TIMEOUT_SPLIT : gAvRecordContext.info.time;

    avRecordDeleteFile(recordinfo->localPath);

    vSotDebug(avRecordLogName, "avRecord nums is %d, time is %d, localPath is %s, extra is %s", gAvRecordContext.info.nums, times, recordinfo->localPath, recordinfo->extra);
    memset(&localRecordInfo, 0, sizeof(cfmLocalRecordInfo_t));
    localRecordInfo.fileName = recordinfo->localPath;
    localRecordInfo.audioDev = AUDIO_DEV_HANDFREE; // 写死，有需求再修改
    localRecordInfo.videoDev = VIDEO_DEV_FRONT_CAMERA; // 写死，有需求再修改
    localRecordInfo.recordType = recordinfo->format;
    localRecordInfo.recordFileType = recordinfo->recordFileType;
    cfmLocalRecordStart(&localRecordInfo);

    gAvRecordContext.isRunning = TRUE;
    gAvRecordContext.timerId = uTimerAddSec(avRecordTimerOutInform, NULL, times);
    gAvRecordContext.info.source = recordinfo->source;
    gAvRecordContext.info.extra = recordinfo->extra;
    gAvRecordContext.info.fileName = recordinfo->fileName;
    gAvRecordContext.info.localPath = recordinfo->localPath;
    gAvRecordContext.info.format = recordinfo->format;
    gAvRecordContext.info.recordFileType = recordinfo->recordFileType;

    vSotDebug(avRecordLogName, "avRecordStartProcess extra = [%s]", gAvRecordContext.info.extra);
    
    memset(&info, 0, sizeof(info));
    info.time = time(NULL);
    info.source = gAvRecordContext.info.source;
    uStrSafeCopy(info.extra, sizeof(info.extra), gAvRecordContext.info.extra);
    uStrSafeCopy(info.fileName, sizeof(info.fileName), gAvRecordContext.info.fileName);
    uStrSafeCopy(info.localPath, sizeof(info.localPath), gAvRecordContext.info.localPath);
    uStrSafeCopy(info.serverPath, sizeof(info.serverPath), avRecordConfigServerUrlGet());

    uEventRaise(AV_RECORD_TRIGGER_EVENT_NAME, (int32_t *)&info, sizeof(avRecordLogsInfo_t));

    return OK;
}

#endif

status_t  avRecordStartByInfoProcess(char* extra, avRecordSource_e source)
{
    avRecordInfo_t info;
    status_t ret = OK;

    if (NULL == extra)
    {
        vSotWarn(avRecordLogName, "extra is NULL");
        return ERROR;
    }

    if (avRecordConfigEnableGet() != TRUE)
    {
        vSotWarn(avRecordLogName, "avRecord is not enable");
        return ERROR;
    }

    if (TRUE == gAvRecordContext.isRunning || gAvRecordContext.timerId > 0)
    {
        vSotWarn(avRecordLogName, "avRecord is already running, stop it first");
        return ERROR;
    }

    avRecordContextClear();

    memset(&info, 0, sizeof(avRecordInfo_t));
    info.extra = uStrGetCopy(extra);
    info.source = source;
    info.format = avRecordConfigFormatGet();
    info.recordFileType = avRecordConfigFileTypeGet();
    
    ret = avRecordLocalPathGet(&info);

    avRecordStartProcess(&info);

    return OK;
}

status_t avRecordStartBySourceProcess(char* extra)
{
    avRecordStartByInfoProcess(extra, AV_RECORD_SOURCE_EVENT);
}

status_t avRecordTriggerByInputProcess(int32_t inputIndex)
{
    char inputNoStr[16];
    snprintf(inputNoStr, sizeof(inputNoStr), "%s%d", AV_RECORD_TRIGGER_INPUT, inputIndex);

    if (TRUE == avRecordConfigCheckByInput(inputNoStr))
    {
        avRecordStartBySourceProcess(inputNoStr);
    }
    return OK;
}

status_t avRecordTriggerByOutputProcess(int32_t outputIndex, avRecordOutputMode_e mode)
{
    char outputNoStr[32];
    int32_t offset = 0;
    offset += snprintf(outputNoStr, sizeof(outputNoStr), "%s%d", AV_RECORD_TRIGGER_OUTPUT, outputIndex);

    if (TRUE == avRecordConfigCheckByOutput(outputNoStr))
    {
        snprintf(outputNoStr + offset, sizeof(outputNoStr) - offset, "_%s", avRecordOutputInfoToString(mode));
        avRecordStartBySourceProcess(outputNoStr);
    }
    return OK;
}

status_t avRecordPersonDetectProcess()
{
    if (TRUE == avRecordConfigRecordByPersonDetectEnable())
    {
        avRecordStartBySourceProcess(AV_RECORD_TRIGGER_PERSON_DETECT);
    }

    return OK;
}

status_t avRecordKeywordStateChangedProcess(int32_t keywordAlertType)
{
    char keywordStr[32];
    char *keywordAlertTypeStr = avRecordKeywordAlertTypeToString(keywordAlertType);
    
    if (TRUE == avRecordConfigCheckByKeyword(keywordAlertTypeStr))
    {
        snprintf(keywordStr, sizeof(keywordStr), "%s_%s", AV_RECORD_TRIGGER_KEYWORD, avRecordKeywordAlertTypeToString(keywordAlertType));
        avRecordStartBySourceProcess(keywordStr);   
    }

    return OK;
}

status_t avRecordCallStateChangedProcess(int32_t chan, cfmCallState_e state)
{
    char callStateStr[32];
    char *callStateStrPtr = avRecordCallInfoToString(state);

    vSotDebug(avRecordLogName, "state=%s", callStateStrPtr);

    snprintf(callStateStr, sizeof(callStateStr), "%s_%s", AV_RECORD_TRIGGER_CALL, callStateStrPtr);
    avRecordStartBySourceProcess(callStateStr);

    return OK;
}

status_t avRecordConfigChangedProcess(avRecordConfigChangeInfo_t configChanged)
{
    if (avRecordConfigEnableGet()==TRUE)
    {
        /*打开录制，不做任何处理，等待触发*/
        /*do nothing*/
    }
    else
    {
        avRecordContextClear();
    }

    return OK;
}

status_t avRecordTimerExpireProcess()
{   
    avRecordSplitTimeOutInform();
    if (gAvRecordContext.info.nums <= 0)
    {
        avRecordContextClear();
    }
    return OK;
}

status_t avRecordSystemStartedProcess()
{
    gSystemIsStarted = TRUE;
    return OK;
}

STATIC void avRecordTaskCenter()
{
    cfmCallState_e state = CALL_STATE_IDLE;
    int32_t curChan = 0;
    avRecordMsg_t msg;
    
    /*等系统启动之后再执行*/
    while(0==gSystemIsStarted)
    {
        taskDelay(100);
    }

    /*等系统启动完全*/
    taskDelay(300);
    
    while (TRUE)
    {
        memset(&msg, 0, sizeof(avRecordMsg_t));
        
        msgQReceive(gAvRecordMsgQ, (char *)&msg, sizeof(avRecordMsg_t), WAIT_FOREVER);

        vSotDebug(avRecordLogName, "receive msg type=[%s]\n", avRecordEventToString(msg.event));
        
        if (AV_RECORD_EVENT_INPUT == msg.event)
        {
            avRecordTriggerByInputProcess(msg.u.inputChanged.index);
        }
        else if (AV_RECORD_EVENT_OUTPUT == msg.event)
        {
            avRecordTriggerByOutputProcess(msg.u.outputChanged.index, msg.u.outputChanged.mode);
        }
        else if (AV_RECORD_EVENT_PERSON_DETECT == msg.event)
        {
            avRecordPersonDetectProcess();
        }
        else if (AV_RECORD_EVENT_TIMEOUT == msg.event)
        {
            avRecordTimerExpireProcess();
        }
        else if (AV_RECORD_EVENT_KEYWORD == msg.event)
        {
            avRecordKeywordStateChangedProcess(msg.u.keywordReceived.keywordAlertType);
        }
        else if (AV_RECORD_EVENT_CALL == msg.event)
        {
            avRecordCallStateChangedProcess(msg.u.callChanged.chan, msg.u.callChanged.state);   
        }
        else if (AV_RECORD_EVENT_CONFIG_CHANGED == msg.event)
        {
            avRecordConfigChangedProcess(msg.u.configChanged);
        }
        else
        {
            vSotInfo(avRecordLogName, "event error");
        }
        
    }
}


/**
 * @brief avRecord模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t avRecordModuleInit()
{
    int32_t avRecordNums = 0;
    int32_t enableAvRecord = 0;

    enableAvRecord = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, NULL, CONFIG_VSOT_SYSINFO_AVRECORD);
    if (enableAvRecord != 1)
    {
        vSotError(avRecordLogName, "device not support avRecord ! \n");
        return ;
    }

    if (TRUE == gAvRecordInitialized)
    {
        vSotInfo(avRecordLogName, "avRecord already init!\n");
        return OK;
    }

    gAvRecordMsgQ = msgQCreate(AV_RECORD_MSG_NUM_MAX, sizeof(avRecordMsg_t), MSG_Q_FIFO);

    taskSpawn(AV_RECORD_TASK_NAME, AV_RECORD_TASK_PRIORITY, 0, AV_RECORD_TASK_STACK_SIZE, (FUNCPTR)avRecordTaskCenter, 
              0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    avRecordConfigModuleInit();
    avRecordEventListenerInit();

    memset(&gAvRecordContext, 0, sizeof(avRecordContext_t));

    gAvRecordInitialized = TRUE;
    vSotInfo(avRecordLogName, "avRecord init finished.");

    return OK;  
}


/**
 * @brief avRecord模块的反初始化
 * @param void
 * @return OK/ERROR
 */
status_t avRecordModuleUninit()
{
    if (FALSE == gAvRecordInitialized)
    {
        vSotInfo(avRecordLogName, "avRecord not init!\n");
        return OK;
    }

    avRecordEventListenerUninit();
    avRecordConfigModuleUninit();

    if (gAvRecordMsgQ)
    {
        msgQDelete(gAvRecordMsgQ);
        gAvRecordMsgQ = NULL;
    }

    gSystemIsStarted = FALSE;
    gAvRecordInitialized = FALSE;
    vSotInfo(avRecordLogName, "avRecord uninit finished.");

    return OK;
}