#include "fvRinoLinkList.h"

#include <stdio.h>
#include <string.h>

#define FV_RINO_LINK_NUMBER_LEN 16
#define FV_RINO_LINK_CALL_ID_LEN 128

#define CALL_ID_LIST_MAX        5
/**
 * @brief fvRinoLink任务收到的事件类型
 */
typedef enum
{
    FV_RINO_LINK_TYPE_CALL = 0,
    FV_RINO_LINK_TYPE_MONITOR,
}fvRinoLinkCallType_e;

/**
 * @brief fvRinoLink任务收到的事件类型
 */
typedef enum
{
    FV_RINO_LINK_TYPE_READY = 0,
    FV_RINO_LINK_TYPE_ACTIVITE,
}fvRinoLinkStatusType_e;

typedef struct
{
    Agora_RTCToken *tokenInfo;
    char remoteNumber[FV_RINO_LINK_NUMBER_LEN];
    char channelName[MAX_CHANNEL_NAME_LENGTH];
    fvRinoLinkStatusType_e status;
}fvRinoLinkCallChannelInfo_t;

typedef struct
{
    ulist_t *monitorList;
    Agora_RTCToken tokenInfo;
}fvRinoLinkMonitorChannelInfo_t;


typedef struct
{
    char remoteNumber[FV_RINO_LINK_NUMBER_LEN];
    char callId[FV_RINO_LINK_CALL_ID_LEN];
}fvRinoLinkCallIdRecordInfo_t;

STATIC char *fvRinoLinkListLogName = "fvRinoLink.list";

STATIC ulist_t *gCallChannelList = NULL;

STATIC fvRinoLinkMonitorChannelInfo_t *gMonitorInfo = NULL;

STATIC ulist_t *gCallIdList = NULL;

int32_t fvRinoLinkCallListSizeGet()
{
    if (NULL == gCallChannelList)
    {
        return -1;
    }
    return uListSize(gCallChannelList);
}

int32_t fvRinoLinkMonitorListSizeGet()
{
    if (NULL == gMonitorInfo || NULL == gMonitorInfo->monitorList)
    {
        return -1;
    }
    return uListSize(gMonitorInfo->monitorList);
}

status_t fvRinoLinkListCallAdd(char *remoteNum, char *channelName)
{
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;
    int32_t res = 0;

    if (NULL == gCallChannelList || NULL == remoteNum)
    {
        return ERROR;
    }

    channelItem = (fvRinoLinkCallChannelInfo_t *)uMalloc(sizeof(fvRinoLinkCallChannelInfo_t));
    if(channelItem)
    {
        uStrSafeCopy(channelItem->remoteNumber,sizeof(channelItem->remoteNumber),remoteNum);
        uStrSafeCopy(channelItem->channelName,sizeof(channelItem->channelName),channelName);
        channelItem->status = FV_RINO_LINK_TYPE_READY;
        res = uListAppend(gCallChannelList,(addr_t)channelItem);
        if(res <= 0)
        {
            logError(fvRinoLinkListLogName, "%s remote = [%s] append error!",__FUNCTION__,channelItem->remoteNumber);
            uFree(channelItem);
            channelItem = NULL;
            return ERROR;
        }
        return OK;
    }

    return ERROR;
}

status_t fvRinoLinkListMonitorAdd(char *remoteNum, char *channelName)
{
    char *monitorItem = NULL;
    int32_t res = 0;

    if(NULL == remoteNum || NULL == channelName || 0 == strlen(channelName))
    {
        logError(fvRinoLinkListLogName, "%s invalid params, remote=[%s]!",__FUNCTION__,
                 remoteNum ? remoteNum : "NULL");
        return ERROR;
    }

    if (NULL == gMonitorInfo)
    {
        gMonitorInfo = (fvRinoLinkMonitorChannelInfo_t *)uMalloc(sizeof(fvRinoLinkMonitorChannelInfo_t));
        if(gMonitorInfo)
        {
            gMonitorInfo->monitorList = uListInit(TRUE);
            if(!gMonitorInfo->monitorList)
            {
                uFree(gMonitorInfo);
                gMonitorInfo = NULL;
                return ERROR;
            }
        }
        else
        {
            return ERROR;
        }
    }

    monitorItem = (char *)uMalloc(sizeof(char)*FV_RINO_LINK_NUMBER_LEN);
    if(monitorItem)
    {
        if(0 != strcmp(gMonitorInfo->tokenInfo.channelName,channelName))
        {
            uStrSafeCopy(gMonitorInfo->tokenInfo.channelName,sizeof(gMonitorInfo->tokenInfo.channelName),channelName);
        }
        uStrSafeCopy(monitorItem,sizeof(char)*FV_RINO_LINK_NUMBER_LEN,remoteNum);
        res = uListAppend(gMonitorInfo->monitorList,monitorItem);
        if(res <= 0)
        {
            logError(fvRinoLinkListLogName, "%s remote = [%s] append error!",__FUNCTION__,remoteNum);
            uFree(monitorItem);
            monitorItem = NULL;
            return ERROR;
        }
        return OK;
    }

    return ERROR;
}

status_t fvRinoLinkListTokenInfoDelete(char *remoteNum)
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList || NULL == remoteNum 
        || 0 == fvRinoLinkCallListSizeGet() || 0 == strlen(remoteNum))
    {
        return FALSE;
    }

    while(!uListEol(gCallChannelList, pos))
    {
        channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
        if(channelItem)
        {
            if(0 == strcmp(channelItem->remoteNumber,remoteNum))
            {
                channelItem->status = FV_RINO_LINK_TYPE_READY;
                memset(channelItem->remoteNumber,0,sizeof(channelItem->remoteNumber));
                if(channelItem->tokenInfo)
                {
                    uFree(channelItem->tokenInfo);
                    channelItem->tokenInfo = NULL;
                }
            }
        }
        pos ++;
    }
    return OK;
}

status_t fvRinoLinkListMonitorInfoDelete(char *remoteNum)
{
    int pos = 0;
    char *monitorItem = NULL;

    if (NULL == gMonitorInfo || NULL == gMonitorInfo->monitorList || NULL == remoteNum)
    {
        return ERROR;
    }

    while(!uListEol(gMonitorInfo->monitorList, pos))
    {
        monitorItem = (char *)uListGet(gMonitorInfo->monitorList, pos);
        if(monitorItem)
        {
            if(0 == strcmp(monitorItem,remoteNum))
            {
                monitorItem = (char *)uListRemove(gMonitorInfo->monitorList, pos);
                uFree(monitorItem);
                monitorItem = NULL;
                return OK;
            }
        }
        pos ++;
    }
    return OK;
}

status_t fvRinoLinkListCallTokenInfoAdd(char *remoteNum, Agora_RTCToken *tokenInfo)
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList || NULL == tokenInfo || 0 == fvRinoLinkCallListSizeGet())
    {
        return ERROR;
    }

    while(!uListEol(gCallChannelList, pos))
    {
        channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
        if(channelItem)
        {
            if(0 == strcmp(channelItem->remoteNumber,remoteNum))
            {
                if(NULL == channelItem->tokenInfo)
                {
                    channelItem->tokenInfo = (Agora_RTCToken *)uMalloc(sizeof(Agora_RTCToken));
                    if(NULL == channelItem->tokenInfo)
                    {
                        logError(fvRinoLinkListLogName, "%s tokenInfo uMalloc error!",__FUNCTION__);
                        return ERROR;
                    }
                }
                memset(channelItem->tokenInfo,0,sizeof(Agora_RTCToken));
                memcpy(channelItem->tokenInfo,tokenInfo,sizeof(Agora_RTCToken));
            }
        }
        pos ++;
    }
    return ERROR;
}

status_t fvRinoLinkListMonitorTokenInfoUpdate(Agora_RTCToken *tokenInfo)
{
    if (NULL == gMonitorInfo || NULL == gMonitorInfo->monitorList || NULL == tokenInfo)
    {
        return ERROR;
    }

    memset(&gMonitorInfo->tokenInfo,0,sizeof(Agora_RTCToken));
    memcpy(&gMonitorInfo->tokenInfo,tokenInfo,sizeof(Agora_RTCToken));
    return ERROR;
}

status_t fvRinoLinkListCallTokenInfoUpdate(Agora_RTCToken *tokenInfo)
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList || NULL == tokenInfo)
    {
        return ERROR;
    }

    while(!uListEol(gCallChannelList, pos))
    {
        channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
        if(channelItem)
        {
            if(channelItem->tokenInfo)
            {
                if(0 == strcmp(channelItem->tokenInfo->channelName,tokenInfo->channelName))
                {
                    memset(channelItem->tokenInfo,0,sizeof(Agora_RTCToken));
                    memcpy(channelItem->tokenInfo,tokenInfo,sizeof(Agora_RTCToken));
                }
            }
        }
        pos ++;
    }
    return ERROR;
}

Agora_RTCToken *fvRinoLinkListCallTokenInfoGet(char *remoteNum)
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList || NULL == remoteNum || 0 == strlen(remoteNum))
    {
        return NULL;
    }

    while(!uListEol(gCallChannelList, pos))
    {
        channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
        if(channelItem)
        {
            if(0 == strcmp(channelItem->remoteNumber,remoteNum))
            {
                if(channelItem->tokenInfo)
                {
                    if(0 != strlen(channelItem->tokenInfo->channelName) && 0 != strlen(channelItem->tokenInfo->rtcToken))
                    {
                        return channelItem->tokenInfo;
                    }
                    else
                    {
                        logWarn(fvRinoLinkListLogName, "%s channel or token len is 0!",__FUNCTION__);
                        return NULL;
                    }
                }
                else
                {
                    logWarn(fvRinoLinkListLogName, "%s tokenInfo is NULL!",__FUNCTION__);
                    return NULL;
                }
                
            }
        }
        pos ++;
    }
    return NULL;
}

Agora_RTCToken *fvRinoLinkListMonitorTokenInfoGet()
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gMonitorInfo || NULL == gMonitorInfo->monitorList)
    {
        return NULL;
    }
    return &gMonitorInfo->tokenInfo;
}

char *fvRinoLinkListCallChannelGet(char *remoteNum)
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList || NULL == remoteNum || 0 == strlen(remoteNum))
    {
        return NULL;
    }

    while(!uListEol(gCallChannelList, pos))
    {
        channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
        if(channelItem)
        {
            if(0 == strcmp(channelItem->remoteNumber,remoteNum))
            {
                return channelItem->channelName;
            }
        }
        pos ++;
    }
    return NULL;
}

char *fvRinoLinkListCallChannelGetByIndex(int32_t pos)
{
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList)
    {
        return NULL;
    }

    channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
    if(channelItem)
    {
        return channelItem->channelName;
    }

    return NULL;
}

char *fvRinoLinkListActiviteCallChannelGet()
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList)
    {
        return NULL;
    }

    while(!uListEol(gCallChannelList, pos))
    {
        channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
        if(channelItem)
        {
            if(FV_RINO_LINK_TYPE_ACTIVITE == channelItem->status)
            {
                if(channelItem->tokenInfo)
                {
                    if(channelItem->tokenInfo->channelName)
                    {
                        return channelItem->tokenInfo->channelName;
                    }
                }
                
            }
        }
        pos ++;
    }
    return NULL;
}

char *fvRinoLinkListMonitorChannelGet()
{
    if (NULL == gMonitorInfo || NULL == gMonitorInfo->monitorList)
    {
        return NULL;
    }
    return (gMonitorInfo->tokenInfo.channelName);
}

status_t fvRinoLinkListMonitorChannelReset()
{
    if (NULL == gMonitorInfo || NULL == gMonitorInfo->monitorList)
    {
        return ERROR;
    }
    memset(&gMonitorInfo->tokenInfo,0,sizeof(Agora_RTCToken));
    return OK;
}

status_t fvRinoLinkListMonitorClean()
{
    int32_t pos = 0;
    char *monitorItem = NULL;

    if (NULL == gMonitorInfo || NULL == gMonitorInfo->monitorList)
    {
        return OK;
    }

    if (0 >= uListSize(gMonitorInfo->monitorList))
    {
        return OK;
    }

    while(!uListEol(gMonitorInfo->monitorList, pos))
    {
        monitorItem = (char *)uListRemove(gMonitorInfo->monitorList, pos);
        if(monitorItem)
        {
            uFree(monitorItem);
            monitorItem = NULL;
        }
    }
    return OK;
}

bool_t fvRinoLinkListLastMonitorCheck(char *remoteNum)
{
    int32_t pos = 0;
    char *monitorItem = NULL;

    if (NULL == gMonitorInfo || NULL == gMonitorInfo->monitorList)
    {
        return FALSE;
    }

    if(1 != fvRinoLinkMonitorListSizeGet())
    {
        return FALSE;
    }

    while(!uListEol(gMonitorInfo->monitorList, pos))
    {
        monitorItem = (char *)uListGet(gMonitorInfo->monitorList, pos);
        if(monitorItem)
        {
            if(0 == strcmp(monitorItem,remoteNum))
            {
                return TRUE;
            }
        }
        pos ++;
    }
    return FALSE;
}

status_t fvRinoLinkListActiviteCallSet(char *remoteNum)
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList || NULL == remoteNum || 0 == strlen(remoteNum))
    {
        return ERROR;
    }
    while(!uListEol(gCallChannelList, pos))
    {
        channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
        if(channelItem)
        {
            if(0 == strcmp(channelItem->remoteNumber,remoteNum))
            {
                channelItem->status = FV_RINO_LINK_TYPE_ACTIVITE;
            }
            else
            {
                channelItem->status = FV_RINO_LINK_TYPE_READY;
            }
        }
        pos ++;
    }
    return OK;
}

status_t fvRinoLinkListActiviteCallReset()
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList)
    {
        return ERROR;
    }

    while(!uListEol(gCallChannelList, pos))
    {
        channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
        if(channelItem)
        {
            channelItem->status = FV_RINO_LINK_TYPE_READY;
        }
        pos ++;
    }
    return OK;
}

bool_t fvRinoLinkListActiviteCallCheck()
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList)
    {
        return FALSE;
    }

    while(!uListEol(gCallChannelList, pos))
    {
        channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
        if(channelItem)
        {
            if(FV_RINO_LINK_TYPE_ACTIVITE == channelItem->status)
            {
                return TRUE;
            }
        }
        pos ++;
    }
    return FALSE;
}

bool_t fvRinoLinkListCallInfoHaveCheck(char *remoteNum)
{
    int pos = 0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL == gCallChannelList || NULL == remoteNum)
    {
        return FALSE;
    }

    while(!uListEol(gCallChannelList, pos))
    {
        channelItem = (fvRinoLinkCallChannelInfo_t *)uListGet(gCallChannelList, pos);
        if(channelItem)
        {
            if(0 == strcmp(channelItem->remoteNumber,remoteNum))
            {
                return TRUE;
            }
        }
        pos ++;
    }
    return FALSE;
}

bool_t fvRinoLinkListMonitorInfoHaveCheck(char *remoteNum)
{
    int pos = 0;
    char *monitorItem = NULL;

    if (NULL == gMonitorInfo || NULL == gMonitorInfo->monitorList || NULL == remoteNum)
    {
        return FALSE;
    }

    while(!uListEol(gMonitorInfo->monitorList, pos))
    {
        monitorItem = (char *)uListGet(gMonitorInfo->monitorList, pos);
        if(monitorItem)
        {
            if(0 == strcmp(monitorItem,remoteNum))
            {
                return TRUE;
            }
        }
        pos ++;
    }
    return FALSE;
}

status_t fvRinoLinkListMonitorGetProcess(ulist_t **appList,Agora_RTCToken *tokenInfo)
{
    int pos = 0;

    if (NULL == gMonitorInfo || NULL == gMonitorInfo->monitorList || NULL == tokenInfo)
    {
        return ERROR;
    }

    if(0 != strcmp(gMonitorInfo->tokenInfo.channelName,tokenInfo->channelName))
    {
        *appList = gMonitorInfo->monitorList;
        if (0 < fvRinoLinkMonitorListSizeGet())
        {
            memset(&gMonitorInfo->tokenInfo,0,sizeof(Agora_RTCToken));
            memcpy(&gMonitorInfo->tokenInfo,tokenInfo,sizeof(Agora_RTCToken));
        }
    }

    return OK;
}

status_t fvRinoLinkListCallClean()
{
    int pos=0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;

    if (NULL != gCallChannelList)
    {
        while(!uListEol(gCallChannelList, pos))
        {
            channelItem = (fvRinoLinkCallChannelInfo_t *)uListRemove(gCallChannelList, pos);
            if(channelItem)
            {
                if(channelItem->tokenInfo)
                {
                    uFree(channelItem->tokenInfo);
                    channelItem->tokenInfo = NULL;
                }
                uFree(channelItem);
                channelItem = NULL;
            }
        }
    }
    return OK;
}

bool_t fvRinoLinkCallIdCheckExist(char *number, char *callId)
{
    fvRinoLinkCallIdRecordInfo_t *callIdItem = NULL;
    int32_t pos = 0;
    status_t res = ERROR;

    if (NULL == number || NULL == callId)
    {
        logError(fvRinoLinkListLogName, "[%s] params error!",__FUNCTION__);
        return FALSE;
    }

    if (NULL != gCallIdList)
    {
        while(!uListEol(gCallIdList, pos))
        {
            callIdItem = (fvRinoLinkCallIdRecordInfo_t *)uListGet(gCallIdList, pos);
            if(callIdItem)
            {
                if((0 == strcmp(callIdItem->remoteNumber, number)) && (0 == strcmp(callIdItem->callId, callId)))
                {
                    logWarn(fvRinoLinkListLogName, "[%s] [%s] [%s] call id find!",__FUNCTION__,number,callId);
                    return TRUE;
                }
            }
            pos ++;
        }

        if (CALL_ID_LIST_MAX <= uListSize(gCallIdList))
        {
            callIdItem = (fvRinoLinkCallIdRecordInfo_t *)uListRemove(gCallIdList, 0);
            if(callIdItem)
            {
                uFree(callIdItem);
                callIdItem = NULL;
            }
        }

        callIdItem = (fvRinoLinkCallIdRecordInfo_t *)uMalloc(sizeof(fvRinoLinkCallIdRecordInfo_t));
        if(callIdItem)
        {
            uStrSafeCopy(callIdItem->remoteNumber,sizeof(callIdItem->remoteNumber),number);
            uStrSafeCopy(callIdItem->callId,sizeof(callIdItem->callId),callId);
            res = uListAppend(gCallIdList,(addr_t)callIdItem);
            if(res <= 0)
            {
                logError(fvRinoLinkListLogName, "%s remote = [%s] append error!",__FUNCTION__,number);
                uFree(callIdItem);
                callIdItem = NULL;
            }
        }
    }

    return FALSE;
}

status_t fvRinoLinkCallListInit()
{
    if(NULL == gCallChannelList)
    {
        gCallChannelList = uListInit(TRUE);
        if (NULL == gCallChannelList)
        {
            logError(fvRinoLinkListLogName, "%s channel list init error!",__FUNCTION__);
            return ERROR;
        }
    }
    else
    {
        logWarn(fvRinoLinkListLogName, "%s channel list ready!",__FUNCTION__);
        return ERROR;
    }

    if(NULL == gCallIdList)
    {
        gCallIdList = uListInit(TRUE);
        if (NULL == gCallIdList)
        {
            logError(fvRinoLinkListLogName, "%s call id list init error!",__FUNCTION__);
            return ERROR;
        }
    }
    else
    {
        logWarn(fvRinoLinkListLogName, "%s call id list ready!",__FUNCTION__);
        return ERROR;
    }

    logDebug(fvRinoLinkListLogName, "%s init OK!",__FUNCTION__);
    return OK;
}

status_t fvRinoLinkCallListUninit()
{
    int pos=0;
    fvRinoLinkCallChannelInfo_t *channelItem = NULL;
    fvRinoLinkCallIdRecordInfo_t *callIdItem = NULL;
    char *monitorItem = NULL;

    if (NULL != gCallChannelList)
    {
        while(!uListEol(gCallChannelList, pos))
        {
            channelItem = (fvRinoLinkCallChannelInfo_t *)uListRemove(gCallChannelList, pos);
            if(channelItem)
            {
                if(channelItem->tokenInfo)
                {
                    uFree(channelItem->tokenInfo);
                    channelItem->tokenInfo = NULL;
                }
                uFree(channelItem);
                channelItem = NULL;
            }
        }
        uListUninit(gCallChannelList);
        gCallChannelList = NULL;
    }

    if(gMonitorInfo)
    {
        if(gMonitorInfo->monitorList)
        {
            pos = 0;
            while(!uListEol(gMonitorInfo->monitorList, pos))
            {
                monitorItem = (char *)uListRemove(gMonitorInfo->monitorList, pos);
                if(monitorItem)
                {
                    uFree(monitorItem);
                    monitorItem = NULL;
                }
            }
        }
        uFree(gMonitorInfo);
        gMonitorInfo = NULL;
    }

    if (NULL != gCallIdList)
    {
        while(!uListEol(gCallIdList, pos))
        {
            callIdItem = (fvRinoLinkCallIdRecordInfo_t *)uListRemove(gCallIdList, pos);
            if(callIdItem)
            {
                uFree(callIdItem);
                callIdItem = NULL;
            }
        }
        uListUninit(gCallIdList);
        gCallIdList = NULL;
    }
    
    logDebug(fvRinoLinkListLogName, "%s uninit OK!",__FUNCTION__);
    return OK;
}