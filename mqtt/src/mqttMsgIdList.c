/**
 * @file mqttMsgIdList.c
 *
 * @brief mqtt Msg Id 去重
 *
 * @author Lyx 2023-5-30
 */

#include "mqttMsgIdList.h"
#include "ulist.h"
#include "logApi.h"
#include "uMem.h"

#include <stdio.h>
#include <string.h>

#define MQTT_MSG_ID_MAX_NUMBER  50

STATIC char *mqttMsgIdLogName = "mqtt.msgIdList";

static ulist_t *gMqttMsgIdList = NULL;

STATIC void mqttMsgIdShow();
STATIC status_t mqttMsgIdDelete(int pos);

STATIC void mqttMsgIdShow()
{
    int pos = 0;
    mqttMsgIdList_t *msgIdItem = NULL;

    while(!uListEol(gMqttMsgIdList, pos))
    {
        msgIdItem = (mqttMsgIdList_t *)uListGet(gMqttMsgIdList, pos);
        if (msgIdItem)
        {
            // printf("[%s][%d]msgIdItem->msgId[%d] = %s\n",__FUNCTION__,__LINE__,pos,msgIdItem->msgId);
        }
        else
        {
            //do nothing
        }
        pos ++;
    }
    return;
}

STATIC status_t mqttMsgIdDelete(int pos)
{
    mqttMsgIdList_t *msgIdItem = NULL;

    msgIdItem = (mqttMsgIdList_t *)uListRemove(gMqttMsgIdList, pos);
    if(msgIdItem)
    {
        uFree(msgIdItem);
        msgIdItem = NULL;
    }

    return OK;
}

int32_t mqttMsgIdListTotalGet()
{
    if (NULL == gMqttMsgIdList)
    {
        return -1;
    }
    return uListSize(gMqttMsgIdList);;
}

status_t mqttMsgIdAdd(char *msgId)
{
    mqttMsgIdList_t *msgIdItem = NULL;
    int32_t res = 0;

    if (NULL == gMqttMsgIdList || NULL == msgId || 0 == strlen(msgId))
    {
        return ERROR;
    }

    msgIdItem = (mqttMsgIdList_t *)uMalloc(sizeof(mqttMsgIdList_t));
    if(msgIdItem)
    {
        snprintf(msgIdItem->msgId,sizeof(msgIdItem->msgId),"%s",msgId);
        res = uListAppend(gMqttMsgIdList, (addr_t)msgIdItem);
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

bool_t mqttMsgIdHaveSearch(char *msgId)
{
    int pos = 0;
    mqttMsgIdList_t *msgIdItem = NULL;

    if (NULL == gMqttMsgIdList || NULL == msgId || 0 == mqttMsgIdListTotalGet())
    {
        return FALSE;
    }

    while(!uListEol(gMqttMsgIdList, pos))
    {
        msgIdItem = (mqttMsgIdList_t *)uListGet(gMqttMsgIdList, pos);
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

bool_t mqttMsgIdHaveCheck(char *msgId)
{
    int32_t ret;
    bool_t searchRes;

    if(NULL == msgId || NULL == gMqttMsgIdList)
    {
        return TRUE;
    }
    // mqttMsgIdShow();
    searchRes = mqttMsgIdHaveSearch(msgId);
    if(TRUE == searchRes)
    {
        return TRUE;
    }
    else
    {
        if(MQTT_MSG_ID_MAX_NUMBER <= mqttMsgIdListTotalGet())
        {
            mqttMsgIdDelete(0);
        }
        else
        {
            //do nothing
        }
        ret = mqttMsgIdAdd(msgId);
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

status_t mqttMsgIdListInit()
{
    gMqttMsgIdList = uListInit(TRUE);
    if (NULL == gMqttMsgIdList)
    {
        return ERROR;
    }
    logDebug(mqttMsgIdLogName, "%s init OK!",__FUNCTION__);
    return OK;
}

status_t mqttMsgIdListUninit()
{
    int pos=0;
    mqttMsgIdList_t *msgIdItem = NULL;

    if (NULL != gMqttMsgIdList)
    {
        while(!uListEol(gMqttMsgIdList, pos))
        {
            msgIdItem = (mqttMsgIdList_t *)uListRemove(gMqttMsgIdList, pos);
            if(msgIdItem)
            {
                uFree(msgIdItem);
                msgIdItem = NULL;
            }
        }
        uListUninit(gMqttMsgIdList);
        gMqttMsgIdList = NULL;
    }
    logDebug(mqttMsgIdLogName, "%s uninit OK!",__FUNCTION__);
    return OK;
}