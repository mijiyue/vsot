/**
 * @file imPushXmlMain.c
 * @brief vSot的imPushXml模块，适配平台pushXml模块提供初始化函数
 * @author Shawn 2020-01-12
 */

#include "imPushXmlApi.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "egsApi.h"

#include "uString.h"
#include "tmApi.h"
#include "pushXmlApi.h"
#include "configApi.h"
#include "uEvent.h"
#include "configItemDefine.h"
#include "cameraApi.h"
#include "imApi.h"
#include "uMem.h"
#include "securityApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define IM_PUSH_XML_CMD         "cmd:"
#define IM_PUSH_XML_TIMESET     "timeSet"
#define IM_PUSH_XML_UPDATE      "update"
#define IM_PUSH_XML_SNAPSHOT    "snapshot"
#define IM_PUSH_XML_AUDIOPLAY   "audio_play"
#define IM_PUSH_XML_DOOROPEN    "dooropen"

#define IM_PUSH_XML_TIME_LEN      16
#define IM_CALENDAR_TIME_LEN_MAX  32
#define IM_TIME_SPLIT_NUM         3
#define IM_TIME_PART_LEN_MAX      8
#define IM_CALENDRA_SPLIT_FLAG    '-'
#define IM_TIME_SPLIT_FLAG        ':'
#define IM_PUSH_XML_VALUE_LEN_MAX 64

#define IM_AUDIO_PLAY_CMD_NUM  3
#define IM_AUDIO_PLAY_CMD_LEN  64

#define IM_DOOR_OPEN_CMD_NUM  3
#define IM_DOOR_OPEN_CMD_LEN  64


typedef void (*imPushXmlExecuteFuncPtr) (char *value, char **retBuf, pushXmlCbInfo_t *info);

/**
 * @brief push xml执行命令的相关信息
 */
typedef struct imPushXmlExecuteCmd
{
    char *cmd;
    imPushXmlExecuteFuncPtr executeFunc;
    
}imPushXmlExecuteCmd_t;

STATIC char *imPushXmlLogName = "vsot.imPushXml.main";
STATIC pushXmlUpdateCb gPushXmlUpdateCb = NULL;
STATIC mjpegGetFuncPtr mjpegGetCb = NULL;

STATIC void imPushXmlExecuteTimeSet(char *timeStr, char **retBuf, pushXmlCbInfo_t *info);
STATIC void imPushXmlExecuteUpdate(char *url, char **retBuf, pushXmlCbInfo_t *info);
STATIC void imPushXmlExecuteSnapShot(char *snapshotStr, char **retBuf, pushXmlCbInfo_t *info);

/*"1.wav" action="start" times="1"*/
STATIC status_t imPushXmlExecuteAudioPlay(char *value, char **retBuf, pushXmlCbInfo_t *info)
{
    char valueStr[IM_AUDIO_PLAY_CMD_NUM][IM_AUDIO_PLAY_CMD_LEN];
    char remainStr[IM_AUDIO_PLAY_CMD_LEN];
    char timeStr[8] = {0};
    char *resPtr = NULL;
    char *nameStr = NULL;
    char *actionStr = NULL;
    char *tempPtr = NULL;
    int32_t times = 0;
    int32_t nums = 0;
    char *pValueStr = NULL;

    resPtr = uMalloc(IM_AUDIO_PLAY_CMD_LEN);
    *retBuf = resPtr;

    if (NULL == resPtr)
    {
        vSotDebug(imPushXmlLogName, "resPtr uMalloc error.");
        return ERROR;
    }

    if (NULL==value || 0==strlen(value))
    {
        uStrSafeCopy(resPtr, IM_AUDIO_PLAY_CMD_LEN, "ERROR");
        logInfo(imPushXmlLogName, "%s: vaule  error!\n", __FUNCTION__);
        return OK;
    }

    pValueStr = strchr(value, '=');
    if (NULL==pValueStr || NULL==pValueStr+1)
    {
        vSotWarn(imPushXmlLogName, "value error!\n");
        return ERROR;
    }
    pValueStr += 1;
    
    memset(&valueStr, 0, IM_AUDIO_PLAY_CMD_NUM*IM_AUDIO_PLAY_CMD_LEN);
    nums = uStrListGet(pValueStr, valueStr, IM_AUDIO_PLAY_CMD_NUM, IM_AUDIO_PLAY_CMD_LEN, ' ');
    if ((IM_AUDIO_PLAY_CMD_NUM!=nums))
    {
        uStrSafeCopy(resPtr, IM_AUDIO_PLAY_CMD_LEN, "ERROR");
        logInfo(imPushXmlLogName, "%s: vaule=[%s] pares error!\n", __FUNCTION__, value);
        return OK;
    }

    tempPtr = strstr(valueStr[1], "=");
    if (tempPtr)
    {
        if (TRUE == info->isBeep)
        {
            pushXmlPlayBeepTone();
            info->isBeep = FALSE;
            usleep(1000 * 900);
        }

        actionStr = uStrStripDoubleQoute(tempPtr+1);
        if (0==strcmp(actionStr, "start"))
        {
            nameStr = uStrStripDoubleQoute(valueStr[0]);

            tempPtr = strstr(valueStr[2], "=");
            if (tempPtr)
            {
                uStrSafeCopy(remainStr, sizeof(remainStr), tempPtr);
                sscanf(remainStr, "%*[^\"]\"%[^\"]", timeStr);//截取""内的字符
                times = atoi(timeStr);
            }
            else
            {
                times = 0;
            }

            imRingTonePlayWithReason(IM_TONE_RING, nameStr, NULL, times, CFM_RING_REASON_HTTP_API);
            
        }
        else
        {
            imRingToneStopWithReason(IM_TONE_RING, CFM_RING_REASON_HTTP_API);
        }

        uStrSafeCopy(resPtr, IM_AUDIO_PLAY_CMD_LEN, "OK");
        logInfo(imPushXmlLogName, "%s: vaule=[%s] ok\n", __FUNCTION__, value);
        return OK;
        
    }
    else
    {
        uStrSafeCopy(resPtr, IM_AUDIO_PLAY_CMD_LEN, "ERROR");
        logInfo(imPushXmlLogName, "%s: vaule=[%s] action error!\n", __FUNCTION__, value);
        return OK;
    }

    return OK;
}

STATIC status_t imPushXmlExecuteDooropen(char *value, char **retBuf, pushXmlCbInfo_t *xmlInfo)
{
    char itemName[IM_DOOR_OPEN_CMD_LEN];
    char itemValue[IM_DOOR_OPEN_CMD_LEN];
    char *resPtr,*tempPtr,*startPtr,*endPtr;
    int index=RELAY_INVALID,on=0,always=0;
    egsRelayOpenInfo_t info;

    resPtr = uMalloc(IM_DOOR_OPEN_CMD_LEN);
    *retBuf = resPtr;

    if (NULL == resPtr)
    {
        vSotDebug(imPushXmlLogName, "resPtr uMalloc error.");
        return ERROR;
    }
    
    if (NULL==value || 0==strlen(value))
    {
        uStrSafeCopy(resPtr, IM_DOOR_OPEN_CMD_LEN, "fail");
        logError(imPushXmlLogName, "%s: vaule  error!\n", __FUNCTION__);
        return OK;
    }
    
    startPtr = value;
    endPtr = strchr(startPtr, '=');
    while (endPtr != NULL)
    {
        uStrnSafeCopy(itemName, IM_DOOR_OPEN_CMD_LEN, startPtr, endPtr-startPtr);
        uStrStripCrlf(itemName);
        endPtr += 1;
        startPtr = strchr(endPtr, '"');
        if (startPtr)
        {
            startPtr += 1;
            endPtr = strchr(startPtr, '"');
            if (endPtr)
            {
                uStrnSafeCopy(itemValue, IM_DOOR_OPEN_CMD_LEN, startPtr, endPtr-startPtr);
                if (0==strcmp(itemName, "index"))
                {
                    index = atoi(itemValue);
                }
                else if (0==strcmp(itemName, "action"))
                {
                    if (strcmp(itemValue, "on")==0)
                    {
                        on = 1;
                    }
                    else if (strcmp(itemValue, "off")==0)
                    {
                        on = 2;
                    }
                }
                else if (0==strcmp(itemName, "mode"))
                {
                    if (strcmp(itemValue, "long")==0)
                    {
                        always = 1;
                    }
                }
            }
        }
        
        startPtr = (endPtr+1);
        if (startPtr)
        {
            endPtr = strchr(startPtr, '=');
        }
        else
        {
            break;
        }
    }
    memset(&info, 0, sizeof(egsRelayOpenInfo_t));
    info.isAlways = always;
    info.result = RELAY_OPEN_SUCCESS;
    info.type = RELAY_OPEN_TYPE_HTTP_API;
    info.relayIndex = index-1;
    
    if (1 == on)
    {
        uEventRaise(EGS_EVENT_RELAY_OPEN_REPORT, &info, sizeof(egsRelayOpenInfo_t));
    }
    else if (2 == on)
    {
        uEventRaise(EGS_EVENT_RELAY_CLOSE_REPORT, &info, sizeof(egsRelayOpenInfo_t));
    }
    else
    {
        logError(imPushXmlLogName, "%s:action  vaule  error!\n", __FUNCTION__);
        uStrSafeCopy(resPtr, IM_DOOR_OPEN_CMD_LEN, "failed");
        
        return ERROR;
    }
    
    uStrSafeCopy(resPtr, IM_DOOR_OPEN_CMD_LEN, "success");
    
    return OK;
}

STATIC imPushXmlExecuteCmd_t imPushXmlExecuteCmds[] = 
{
    {IM_PUSH_XML_TIMESET,  imPushXmlExecuteTimeSet},
    {IM_PUSH_XML_UPDATE,   imPushXmlExecuteUpdate},
    {IM_PUSH_XML_SNAPSHOT, imPushXmlExecuteSnapShot},
    {IM_PUSH_XML_AUDIOPLAY, imPushXmlExecuteAudioPlay},
    {IM_PUSH_XML_DOOROPEN, imPushXmlExecuteDooropen},    
};

status_t imPushXmlUpdateRegister(pushXmlUpdateCb func)
{
    gPushXmlUpdateCb = func;
    return OK;
}

/**
 * @brief 版本升级
 * @param url 传入的url字符串(格式举例: "http://172.16.10.31:45678/ipcImage.z")
 */
STATIC void imPushXmlExecuteUpdate(char *url, char **retBuf, pushXmlCbInfo_t *info)
{
    char tempUrl[URL_LEN_MAX] = {0};
    char *pValueStr = NULL;
    
    if (NULL==url || 0==strlen(url))
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return;
    }

    pValueStr = strchr(url, '=');
    if (NULL==pValueStr || NULL==pValueStr+1)
    {
        vSotWarn(imPushXmlLogName, "value error!\n");
        return ERROR;
    }
    pValueStr += 1;

    pValueStr = uStrStripCrlf(pValueStr);
    if (NULL == pValueStr)
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return; 
    }

    pValueStr = uStrStripDoubleQoute(pValueStr);
    if (NULL == pValueStr)
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return; 
    }

    uStrSafeCopy(tempUrl, sizeof(tempUrl), pValueStr);

    if (gPushXmlUpdateCb)
    {
        gPushXmlUpdateCb(tempUrl);
    }
           
}
/**
 * @brief 设置系统时间
 * @param timeValue 传入的时间字符串(格式举例: "2019-10-29 16:39:00")
 */
STATIC void imPushXmlExecuteTimeSet(char *timeValue, char **retBuf, pushXmlCbInfo_t *info)
{
    bool_t sntpEnabled = FALSE;
    char calendarStr[IM_PUSH_XML_TIME_LEN] = {'\0'};
    char timeStr[IM_PUSH_XML_TIME_LEN] = {'\0'};
    char calendar[IM_TIME_SPLIT_NUM][IM_TIME_PART_LEN_MAX];
    char time[IM_TIME_SPLIT_NUM][IM_TIME_PART_LEN_MAX];
    char valueBuf[IM_CALENDAR_TIME_LEN_MAX] = {'\0'};
    char *space = NULL;
    char *pValueStr = NULL;

    if (NULL==timeValue || 0==strlen(timeValue))
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return;
    }

    pValueStr = strchr(timeValue, '=');
    if (NULL==pValueStr || NULL==pValueStr+1)
    {
        vSotWarn(imPushXmlLogName, "value error!\n");
        return ERROR;
    }
    pValueStr += 1;

    pValueStr = uStrStripCrlf(pValueStr);
    if (NULL == pValueStr)
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return; 
    }

    pValueStr = uStrStripDoubleQoute(pValueStr);
    if (NULL == pValueStr)
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return; 
    }
    
    uStrSafeCopy(valueBuf, sizeof(valueBuf), pValueStr);

    if (NULL != (space=strchr(valueBuf, ' ')))
    {
        uStrnSafeCopy(calendarStr, sizeof(calendarStr), valueBuf, space-valueBuf);
    }
    else
    {
        vSotWarn(imPushXmlLogName, "value content error!\n");
        return;
    }

    memset(calendar, 0, sizeof(calendar));
    memset(time, 0, sizeof(time));

    uStrListGet(calendarStr, calendar, IM_TIME_SPLIT_NUM, IM_TIME_PART_LEN_MAX, IM_CALENDRA_SPLIT_FLAG);
    pValueStr = space+1;
    while (pValueStr && (' ' == *(pValueStr)))
    {
        pValueStr++;
    }
    
    uStrSafeCopy(timeStr, sizeof(timeStr), pValueStr);
    uStrListGet(timeStr, time, IM_TIME_SPLIT_NUM, IM_TIME_PART_LEN_MAX, IM_TIME_SPLIT_FLAG);

    if (atoi(calendar[0])<1970 || (atoi(calendar[1])<=0||atoi(calendar[1])>12) || (atoi(calendar[2])<=0||atoi(calendar[2])>31))
    {
        vSotWarn(imPushXmlLogName, "calendar error! year = [%s], month = [%s], day = [%s]\n", calendar[0], calendar[1], calendar[2]);
        return;
    }

    if ((atoi(time[0])<0||atoi(time[0])>23) || (atoi(time[1])<0||atoi(time[1])>59) || (atoi(time[2])<0||atoi(time[2])>59))
    {
        vSotWarn(imPushXmlLogName, "time error! hour = [%s], minute = [%s], second = [%s]\n", time[0], time[1], time[2]);
        return;
    }
    
    vSotDebug(imPushXmlLogName, "time info: year = [%s], month = [%s], day = [%s], hour = [%s], minute = [%s], second = [%s]\n", calendar[0], calendar[1], calendar[2], time[0], time[1], time[2]);
    
    /* 手动设置时间取消钩选sntp */
    sntpEnabled = configItemValueGetInteger(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_ENABLE);
    if (TRUE == sntpEnabled)
    {
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_ENABLE, "0");
        configApplySave();
    }

    /* 通过push xml设置时间，不需要通过配置的接口，直接设置就行，并且不需要计算时区，DST */    
    tmSettingTimeManual(atoi(calendar[0]), atoi(calendar[1])-1, atoi(calendar[2]), atoi(time[0]), atoi(time[1]), atoi(time[2]), 0);
    uEventRaise(VCORE_TMSET_EVENT, NULL, 0); 
}

STATIC void imPushXmlExecuteSnapShot(char *snapshotStr, char **retBuf, pushXmlCbInfo_t *info)
{
    char *pValueStr = NULL;
    char valueBuf[32] = {'\0'};
    char *tempPtr = NULL;

    if (NULL == snapshotStr || 0 == strlen(snapshotStr))
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return;
    }

    pValueStr = strchr(snapshotStr, '=');
    if (NULL==pValueStr || NULL==pValueStr+1)
    {
        vSotWarn(imPushXmlLogName, "value error!\n");
        return ERROR;
    }
    pValueStr += 1;

    pValueStr = uStrStripCrlf(pValueStr);
    if (NULL == pValueStr)
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return;
    }

    pValueStr = uStrStripDoubleQoute(pValueStr);
    if (NULL == pValueStr)
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return;
    }

    if (mjpegGetCb)
    {
        mjpegGetCb(CAPTURE_TRIGGER_BY_HTTPAPI, atoi(pValueStr), retBuf);
    }

    vSotInfo(imPushXmlLogName, "imPushXmlExecuteSnapShot end snapshotStr=[%s]!\n", snapshotStr);
}

STATIC status_t imPushXmlExecuteCmd(char *cmd, char *value, char **retBuf, pushXmlCbInfo_t *info)
{
    int32_t size = 0;
    int32_t i = 0;
    
    if (NULL == cmd)
    {
        return ERROR;
    }
    
    size = sizeof(imPushXmlExecuteCmds)/sizeof(imPushXmlExecuteCmd_t);
    for (i=0; i<size; i++)
    {
        if (0 == strcasecmp(imPushXmlExecuteCmds[i].cmd, cmd))
        {
            imPushXmlExecuteCmds[i].executeFunc(value, retBuf, info);
            return OK;
        }
    }

    return ERROR;
}

/**
 * @brief push xml的执行函数
 * @param item 传入的执行内容字符串(格式举例: URI="cmd:timeSet" time="2019-10-29 16:39:00")
 */
STATIC status_t imPushXmlExecuteProcess(char *item, char **retBuf, pushXmlCbInfo_t *info)
{
    char cmd[16] = {'\0'};
    char value[IM_PUSH_XML_VALUE_LEN_MAX] = {'\0'};
    char *pDQouteEnd = NULL;
    char *pCmdStr = NULL;
    status_t ret = ERROR;
    if (NULL==item || 0==strlen(item))
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return ERROR;
    }

    if (NULL != (pCmdStr=strcasestr(item, IM_PUSH_XML_CMD)))
    {
        pDQouteEnd = strchr(pCmdStr, '"');
        if (NULL == pDQouteEnd)
        {
            vSotWarn(imPushXmlLogName, "xml content error!\n");
            return ERROR;
        }

        uStrnSafeCopy(cmd, sizeof(cmd), pCmdStr+strlen(IM_PUSH_XML_CMD), pDQouteEnd-pCmdStr-strlen(IM_PUSH_XML_CMD));
        uStrStripCrlf(cmd);
        uStrSafeCopy(value, sizeof(value), pDQouteEnd+1);

        vSotWarn(imPushXmlLogName, "cmd=[%s], value=[%s]\n", cmd, value);

        ret = imPushXmlExecuteCmd(cmd, value, retBuf, info);
          
    }
    else
    {
        /* do nothing */
    }
    return ret;
    
}

status_t imPushXmlMjpegGetRegister(mjpegGetFuncPtr func)
{
    mjpegGetCb = func;
}

/**
 * @brief imPushXml模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imPushXmlModuleInit()
{
    securityStateInit();
    pushXmlExecuteProcessCbRegister(imPushXmlExecuteProcess);
    
    vSotDebug(imPushXmlLogName, "imPushXml init finished!\n");
    return OK;
}

/**
 * @brief imPushXml模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imPushXmlModuleUnInit()
{   
    vSotDebug(imPushXmlLogName, "imPushXml Uninit finished!\n");
    
    return OK;
}

