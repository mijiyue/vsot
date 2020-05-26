/**
 * @file imPushXmlMain.c
 * @brief vSot的imPushXml模块，适配平台pushXml模块提供初始化函数
 * @author Shawn 2020-01-12
 */

#include "imPushXmlApi.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include "uString.h"
#include "tmApi.h"
#include "pushXmlApi.h"
#include "configApi.h"
#include "uEvent.h"
#include "configItemDefine.h"
#include "cameraApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define IM_PUSH_XML_CMD         "cmd:"
#define IM_PUSH_XML_TIMESET     "timeSet"
#define IM_PUSH_XML_UPDATE      "update"
#define IM_PUSH_XML_SNAPSHOT    "snapshot"
#define IM_PUSH_XML_TIME_LEN      16
#define IM_CALENDAR_TIME_LEN_MAX  32
#define IM_TIME_SPLIT_NUM         3
#define IM_TIME_PART_LEN_MAX      8
#define IM_CALENDRA_SPLIT_FLAG    '-'
#define IM_TIME_SPLIT_FLAG        ':'
#define IM_PUSH_XML_VALUE_LEN_MAX 64

typedef void (*imPushXmlExecuteFuncPtr) (char *value, char **retBuf);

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

STATIC void imPushXmlExecuteTimeSet(char *timeStr, char **retBuf);
STATIC void imPushXmlExecuteUpdate(char *url, char **retBuf);
STATIC void imPushXmlExecuteSnapShot(char *snapshotStr, char **retBuf);

STATIC imPushXmlExecuteCmd_t imPushXmlExecuteCmds[] = 
{
    {IM_PUSH_XML_TIMESET,  imPushXmlExecuteTimeSet},
    {IM_PUSH_XML_UPDATE,   imPushXmlExecuteUpdate},
    {IM_PUSH_XML_SNAPSHOT, imPushXmlExecuteSnapShot},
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
STATIC void imPushXmlExecuteUpdate(char *url, char **retBuf)
{
    char tempUrl[URL_LEN_MAX] = {0};
    char *pValueStr = NULL;
    
    if (NULL==url || 0==strlen(url))
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return;
    }

    pValueStr = uStrStripCrlf(url);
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
STATIC void imPushXmlExecuteTimeSet(char *timeValue, char **retBuf)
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

    pValueStr = uStrStripCrlf(timeValue);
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

STATIC void imPushXmlExecuteSnapShot(char *snapshotStr, char **retBuf)
{
    char *pValueStr = NULL;
    char valueBuf[32] = {'\0'};
    char *tempPtr = NULL;

    if (NULL == snapshotStr || 0 == strlen(snapshotStr))
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return;
    }

    pValueStr = uStrStripCrlf(snapshotStr);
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

    cameraCaptureTriggerWithData(CAPTURE_TRIGGER_BY_HTTPAPI, atoi(pValueStr), retBuf);

    vSotInfo(imPushXmlLogName, "imPushXmlExecuteSnapShot end snapshotStr=[%s]!\n", snapshotStr);
}

STATIC status_t imPushXmlExecuteCmd(char *cmd, char *value, char **retBuf)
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
            imPushXmlExecuteCmds[i].executeFunc(value, retBuf);
            return OK;
        }
    }

    return ERROR;
}

/**
 * @brief push xml的执行函数
 * @param item 传入的执行内容字符串(格式举例: URI="cmd:timeSet" time="2019-10-29 16:39:00")
 */
STATIC status_t imPushXmlExecuteProcess(char *item, char **retBuf)
{
    char cmd[16] = {'\0'};
    char value[IM_PUSH_XML_VALUE_LEN_MAX] = {'\0'};
    char *pDQouteEnd = NULL;
    char *pCmdStr = NULL;
    
    if (NULL==item || 0==strlen(item))
    {
        vSotWarn(imPushXmlLogName, "param error!\n");
        return ERROR;
    }

    if (NULL != (pCmdStr=strcasestr(item, IM_PUSH_XML_CMD)))
    {
        char *pValueStr = NULL;

        pDQouteEnd = strchr(pCmdStr, '"');
        if (NULL == pDQouteEnd)
        {
            vSotWarn(imPushXmlLogName, "xml content error!\n");
            return ERROR;
        }

        uStrnSafeCopy(cmd, sizeof(cmd), pCmdStr+strlen(IM_PUSH_XML_CMD), pDQouteEnd-pCmdStr-strlen(IM_PUSH_XML_CMD));

        pValueStr = strchr(pDQouteEnd, '=');
        if (NULL==pValueStr || NULL==pValueStr+1)
        {
            vSotWarn(imPushXmlLogName, "xml content error!\n");
            return ERROR;
        }

        uStrSafeCopy(value, sizeof(value), pValueStr+1);

        vSotWarn(imPushXmlLogName, "cmd=[%s], value=[%s]\n", cmd, value);

        imPushXmlExecuteCmd(cmd, value, retBuf);

    }
    else
    {
        /* do nothing */
    }

    return OK;
}

/**
 * @brief imPushXml模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imPushXmlModuleInit()
{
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

