#include "webEgs.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "egsDbApi.h"
#include "egsApi.h"

#include "nmApi.h"
#include "cfmApi.h"
#include "rcw_post.h"
#include "webUnit.h"
#include "rc_database.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


STATIC char *vsotWebEgsName = "vsot.web.egs";

RLSTATUS egsDefaultLoadWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char returnPage[40];
    if(OK == CgiLookup(pEnv, "ReturnPage", returnPage, 40))
    {
        RESPONSE_SendResource(pEnv->sock, pEnv, returnPage);
    }
    return OK;
}

/************************************************ EGS Log ************************************/

#define EGS_LOG_PER_PAGE_NUM    10
STATIC int32_t gEgsLogCurPageIndex = 1;
STATIC egsLogsInfo_t gWebEgsLogInfo;
STATIC int32_t gWebEgsLogInfoIndex = -1;

void egsLogTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%u",egsLogsListTotalGet());
}

STATIC int32_t egsLogPageNumGet()
{
    int32_t totalNum = egsLogsListTotalGet();
    int32_t pageNum = 1;

    if (totalNum > 0)
    {
        if (totalNum%EGS_LOG_PER_PAGE_NUM == 0)
        {
            pageNum = totalNum/EGS_LOG_PER_PAGE_NUM;
        }
        else
        {
            pageNum = (totalNum/EGS_LOG_PER_PAGE_NUM)+1;
        }
    }
    return pageNum;
}


void egsLogPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",egsLogPageNumGet());
}

void egsLogPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t totalNum = egsLogsListTotalGet();
    int32_t pageNum = 1;

    if (gEgsLogCurPageIndex > egsLogPageNumGet())
    {
        gEgsLogCurPageIndex = 1;
    }
    sprintf(pOutputBuf,"%d",gEgsLogCurPageIndex);
}

RLSTATUS egsLogPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (atoi(pInputBuf) > egsLogPageNumGet())
    {
        return ERROR;
    }
    gEgsLogCurPageIndex = atoi(pInputBuf);
    return OK;
}

extern void egsLogTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int logNumber = egsLogsListTotalGet();

    if (logNumber > EGS_LOG_PER_PAGE_NUM)
    {
        if ((logNumber-(gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM) < EGS_LOG_PER_PAGE_NUM)
        {
            logNumber = (logNumber-(gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM);
        }
        else
        {
            logNumber = EGS_LOG_PER_PAGE_NUM;
        }

    }
    sprintf(pOutputBuf,"%d",logNumber);
}

extern void egsLogRelayRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsLogCurPageIndex < 1 || egsLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex != index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(egsLogsInfo_t));
        egsLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsLogInfo.relay+1);
}

extern void egsLogResultRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsLogCurPageIndex < 1 || egsLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex != index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(egsLogsInfo_t));
        egsLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsLogInfo.openResult);
}


extern void egsLogTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char timeStr[80];
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsLogCurPageIndex < 1 || egsLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex != index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(egsLogsInfo_t));
        egsLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    egsTimetoStr(timeStr, gWebEgsLogInfo.openTime, 80);
    sprintf(pOutputBuf, "%s", timeStr);
}

extern void egsLogNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;

    if(gEgsLogCurPageIndex < 1 || egsLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex != index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(egsLogsInfo_t));
        egsLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsLogInfo.userName);
}

extern void egsLogExtraRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char timeStr[80];
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;
    int32_t ret,offset=0;

    if(gEgsLogCurPageIndex < 1 || egsLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex != index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(egsLogsInfo_t));
        egsLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    sprintf(pOutputBuf, "%s", gWebEgsLogInfo.extra);
}

extern void egsLogTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char timeStr[80];
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs)-1;
    int32_t ret,offset=0;

    if(gEgsLogCurPageIndex < 1 || egsLogsListTotalGet() <= 0)
    {
        return;
    }

    index += (gEgsLogCurPageIndex-1)*EGS_LOG_PER_PAGE_NUM;
    if (gWebEgsLogInfoIndex == index)
    {
        memset(&gWebEgsLogInfo, 0, sizeof(egsLogsInfo_t));
        egsLogsInfoGetByIndex(index, &gWebEgsLogInfo);
        gWebEgsLogInfoIndex = index;
    }
    sprintf(pOutputBuf, "%d", gWebEgsLogInfo.openType);
}


