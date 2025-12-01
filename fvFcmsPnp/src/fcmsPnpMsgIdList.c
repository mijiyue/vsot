/**
 * @file fcmsPnpMsgIdList.c
 * @brief FCMS PnP 消息ID去重实现
 * 
 * @author 王世昕 2025-12-1
 */

#include "fcmsPnpMsgIdList.h"
#include "ulist.h"
#include "logApi.h"
#include "uMem.h"

#include <stdio.h>
#include <string.h>

#define FCMS_PNP_MSG_ID_MAX_NUMBER  50

STATIC char *fcmsPnpMsgIdLogName = "fcmsPnp.msgIdList";

static ulist_t *gFcmsPnpMsgIdList = NULL;

STATIC void fcmsPnpMsgIdShow();
STATIC status_t fcmsPnpMsgIdDelete(int pos);

STATIC void fcmsPnpMsgIdShow()
{
    int pos = 0;
    fcmsPnpMsgIdList_t *msgIdItem = NULL;

    while(!uListEol(gFcmsPnpMsgIdList, pos))
    {
        msgIdItem = (fcmsPnpMsgIdList_t *)uListGet(gFcmsPnpMsgIdList, pos);
        pos ++;
    }
    return;
}

STATIC status_t fcmsPnpMsgIdDelete(int pos)
{
    fcmsPnpMsgIdList_t *msgIdItem = NULL;

    msgIdItem = (fcmsPnpMsgIdList_t *)uListRemove(gFcmsPnpMsgIdList, pos);
    if(msgIdItem)
    {
        uFree(msgIdItem);
        msgIdItem = NULL;
    }

    return OK;
}

int32_t fcmsPnpMsgIdListTotalGet()
{
    if (NULL == gFcmsPnpMsgIdList)
    {
        return -1;
    }
    return uListSize(gFcmsPnpMsgIdList);;
}

status_t fcmsPnpMsgIdAdd(char *msgId)
{
    fcmsPnpMsgIdList_t *msgIdItem = NULL;
    int32_t res = 0;

    if (NULL == gFcmsPnpMsgIdList || NULL == msgId || 0 == strlen(msgId))
    {
        return ERROR;
    }

    msgIdItem = (fcmsPnpMsgIdList_t *)uMalloc(sizeof(fcmsPnpMsgIdList_t));
    if(msgIdItem)
    {
        snprintf(msgIdItem->msgId,sizeof(msgIdItem->msgId),"%s",msgId);
        res = uListAppend(gFcmsPnpMsgIdList, (addr_t)msgIdItem);
        if(res <= 0)
        {
            uFree(msgIdItem);
            msgIdItem = NULL;
            return ERROR;
        }
        return OK;
    }

    return ERROR;
}

bool_t fcmsPnpMsgIdHaveSearch(char *msgId)
{
    int pos = 0;
    fcmsPnpMsgIdList_t *msgIdItem = NULL;

    if (NULL == gFcmsPnpMsgIdList || NULL == msgId || 0 == fcmsPnpMsgIdListTotalGet())
    {
        return FALSE;
    }

    while(!uListEol(gFcmsPnpMsgIdList, pos))
    {
        msgIdItem = (fcmsPnpMsgIdList_t *)uListGet(gFcmsPnpMsgIdList, pos);
        if (msgIdItem && 0 == strcmp(msgIdItem->msgId, msgId))
        {
            return TRUE;
        }
        else
        {
            //do nothing
        }
        pos ++;
    }
    return FALSE;
}

bool_t fcmsPnpMsgIdHaveCheck(char *msgId)
{
    int32_t ret;
    bool_t searchRes;

    if(NULL == msgId || NULL == gFcmsPnpMsgIdList)
    {
        return TRUE;
    }
    searchRes = fcmsPnpMsgIdHaveSearch(msgId);
    if(TRUE == searchRes)
    {
        return TRUE;
    }
    else
    {
        if(FCMS_PNP_MSG_ID_MAX_NUMBER <= fcmsPnpMsgIdListTotalGet())
        {
            fcmsPnpMsgIdDelete(0);
        }
        else
        {
            //do nothing
        }
        ret = fcmsPnpMsgIdAdd(msgId);
        if(OK != ret)
        {
            return TRUE;
        }
        else
        {
            //do nothing
        }
    }
    return FALSE;
}

status_t fcmsPnpMsgIdListInit()
{
    gFcmsPnpMsgIdList = uListInit(TRUE);
    if (NULL == gFcmsPnpMsgIdList)
    {
        return ERROR;
    }
    logDebug(fcmsPnpMsgIdLogName, "%s init OK!",__FUNCTION__);
    return OK;
}

status_t fcmsPnpMsgIdListUninit()
{
    int pos=0;
    fcmsPnpMsgIdList_t *msgIdItem = NULL;

    if (NULL != gFcmsPnpMsgIdList)
    {
        while(!uListEol(gFcmsPnpMsgIdList, pos))
        {
            msgIdItem = (fcmsPnpMsgIdList_t *)uListRemove(gFcmsPnpMsgIdList, pos);
            if(msgIdItem)
            {
                uFree(msgIdItem);
                msgIdItem = NULL;
            }
        }
        uListUninit(gFcmsPnpMsgIdList);
        gFcmsPnpMsgIdList = NULL;
    }
    logDebug(fcmsPnpMsgIdLogName, "%s uninit OK!",__FUNCTION__);
    return OK;
}