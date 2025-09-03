/**
 * @file imCtiActionUrl.c
 * @brief action url处理模块，根据action url配置，生成对应的url发出去
 * @author Shawn 2019-01-17
 */

#include "imCtiConfig.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"
#include "uMem.h"
#include "ctiApi.h"
#include "cfmActionUrlVar.h"
#include "vSotConfigItem.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "outputApi.h"
#include "relayLogs.h"
#include "ulist.h"
#include "cJSON.h"
#include "nmApi.h"
#include "osaSem.h"
#include "imCtiApi.h"
#include "uString.h"
#include "sysInfoApi.h"
#include "inputConfig.h"
#include "curl_client.h"
#include "imUtils.h"
#include "e_os.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC char *imCtiActionUrlLogName = "vsot.imCti.actionUrl";
STATIC ulist_t *gImCtiAlarmPendingEventList = NULL;     /**< 待发送告警事件 */
STATIC SEM_ID gImCtiAlarmSem = NULL;

status_t imUrlVarReplaceProcess(char *url, imCtiActionUrlType_e type ,char *nameBuf)
{
    char temp[FILE_NAME_LEN_MAX];
    char itemName[FILE_NAME_LEN_MAX];
    int index = 0;
    memset(itemName, 0, sizeof(itemName));
    memset(temp, 0, sizeof(temp));

    if(NULL == url || NULL == nameBuf)
    {
        vSotDebug(imCtiActionUrlLogName, "url or nameBuf is NULL\n");
        return ERROR;
    }

    if(0 != strcmp(nameBuf, "alerm") && strlen(nameBuf) > 0)
    {
        snprintf(temp, sizeof(temp), "%s", nameBuf);
    }
    else
    {
        if(VSOT_ACTION_URL_RST_INPUT1 == type || VSOT_ACTION_URL_INPUT1 == type)
        {
            index = 1;
        }
        else if(VSOT_ACTION_URL_RST_INPUT2 == type ||  VSOT_ACTION_URL_INPUT2 == type)
        {
            index = 2;
        }
        else if (VSOT_ACTION_URL_RST_INPUT3 == type || VSOT_ACTION_URL_INPUT3 == type)
        {
            index = 3;
        }
        else
        {
            vSotDebug(imCtiActionUrlLogName, "Input type is not exist\n");
        }
        snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ACTION);
        configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, temp);  

        if(0 != strncmp(temp,"switch",6) &&  0 != strncmp(temp,"sensor",6))
        {
            memset(temp, 0, sizeof(temp));
            sprintf(temp, "%s%d", CONFIG_VSOT_INPUT_PREFIX, index);
        }
    }

    uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$trigger", temp);

    if(0 != strcmp(nameBuf, "alerm"))
    {
        if(VSOT_ACTION_URL_OUTPUT1 == type || VSOT_ACTION_URL_OUTPUT2 == type || \
                VSOT_ACTION_URL_INPUT1 == type || VSOT_ACTION_URL_INPUT2 == type || VSOT_ACTION_URL_INPUT3 == type)
        {
            if(0 == strncmp(temp, "Input", 5))
            {
                uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$status", "trigger");
            }
            else
            {
                uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$status", "open");
            }
        }
        else if(VSOT_ACTION_URL_RST_OUTPUT1 == type || VSOT_ACTION_URL_RST_OUTPUT2 == type ||\
                    VSOT_ACTION_URL_RST_INPUT1 == type || VSOT_ACTION_URL_RST_INPUT2 == type || VSOT_ACTION_URL_RST_INPUT3 == type)
        {
            if(0 == strncmp(temp, "Input", 5))
            {                
                uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$status", "reset");
            }
            else
            {                
                uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$status", "close");
            }
        }
        else
        {
            vSotDebug(imCtiActionUrlLogName, "Failed to get trigger\n");
        }
    }
    else if(0 == strcmp(nameBuf, "alerm"))
    {
        uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$status", nameBuf);
    }
    else
    {
        vSotDebug(imCtiActionUrlLogName, "Failed to get nameBuf\n");
        return ERROR;
    }

    return OK;
}

char *imOutputModeEventToString(outputTriggerMode_e outputMode)
{
    switch(outputMode)
    {
        case OUTPUT_TRIGGER_BY_SMS:
        {
            return "SMS";
        }
        case OUTPUT_TRIGGER_BY_DTMF:
        {            
            return "DTMF";
        }
        case OUTPUT_TRIGGER_BY_URI:
        {
            return "URL";
        }
        case OUTPUT_TRIGGER_BY_INPUT:
        {
            return "INPUT";
        }
        case OUTPUT_TRIGGER_BY_CALL:
        {
            return "CALL";
        }
        case OUTPUT_TRIGGER_BY_ATE:
        {
            return "ATE";
        }
        case OUTPUT_TRIGGER_BY_DSSKEY:
        {
            return "DSSKEY";
        }
        case OUTPUT_TRIGGER_BY_EGS:
        {
            return "EGS";
        }

        default:
            vSotDebug(imCtiActionUrlLogName, "no such output type = [%d]\n", outputMode);
            return "";
    }
}

imCtiAlarmReportMsg_t *imCtiActionUrlFindItemMaxNumInList(ctiActionUrlCommonEvent_e eventType, int32_t maxNum)
{
    int32_t i = 0;
    int32_t pos = 0;
    int32_t nums = 0;
    imCtiAlarmReportMsg_t *alarmMsg = NULL;

    vSotDebug(imCtiActionUrlLogName, "eventType:[%d] maxNum:[%d].\n", eventType, maxNum);

    semTake(gImCtiAlarmSem, WAIT_FOREVER);
    for (i=0; i<uListSize(gImCtiAlarmPendingEventList); i++)
    {
        alarmMsg = (imCtiAlarmReportMsg_t *)uListGet(gImCtiAlarmPendingEventList, i);
        if(NULL == alarmMsg)
        {
            vSotDebug(imCtiActionUrlLogName, "tmpMsg null.i:[%d].\n", i);
            continue;
        }
        
        if (eventType == alarmMsg->eventType)
        {
            if(0 == nums)
            {
                pos = i;
            }
            nums++;
        }
        else
        {
            continue;
        }
    }
    
    if(nums >= maxNum)
    {
        alarmMsg = (imCtiAlarmReportMsg_t *)uListRemove(gImCtiAlarmPendingEventList, pos);
    }
    else
    {
        alarmMsg = NULL;
    }

    semGive(gImCtiAlarmSem);

    return alarmMsg;
}

imCtiAlarmReportMsg_t *imCtiActionUrlMatchMsgInList(ctiActionUrlCommonEvent_e eventType, int32_t index)
{
    int32_t i = 0;
    int32_t nums = 0;
    bool_t result = FALSE;
    imCtiAlarmReportMsg_t *alarmMsg = NULL;

    vSotDebug(imCtiActionUrlLogName, "eventType:[%d] index:[%d].\n", eventType, index);

    semTake(gImCtiAlarmSem, WAIT_FOREVER);
    for (i=0; i<uListSize(gImCtiAlarmPendingEventList); i++)
    {
        alarmMsg = (imCtiAlarmReportMsg_t *)uListGet(gImCtiAlarmPendingEventList, i);
        if(NULL == alarmMsg)
        {
            vSotDebug(imCtiActionUrlLogName, "tmpMsg null.i:[%d].\n", i);
            continue;
        }
        
        if (eventType == alarmMsg->eventType && index == alarmMsg->index)
        {
            result = TRUE;
            break;
        }
        else
        {
            continue;
        }
    }
    
    if(TRUE == result)
    {
        alarmMsg = (imCtiAlarmReportMsg_t *)uListRemove(gImCtiAlarmPendingEventList, i);
    }
    else
    {
        alarmMsg = NULL;
    }
    semGive(gImCtiAlarmSem);

    return alarmMsg;
}

status_t imCtiActionUrlAlarmEventListAdd(imCtiAlarmReportMsg_t *alarmReportMsg)
{
    imCtiAlarmReportMsg_t *tmpMsg = NULL;

    if (NULL == alarmReportMsg)
    {
        vSotDebug(imCtiActionUrlLogName, "alarmReportMsgis is null.\n");
        return ERROR;
    }

    vSotDebug(imCtiActionUrlLogName, "eventType:[%d].\n", alarmReportMsg->eventType);

    if(CTI_EGS_LOCK_STATE == alarmReportMsg->eventType || CTI_EGS_RUNNING_STATE == alarmReportMsg->eventType)
    {
        tmpMsg = imCtiActionUrlMatchMsgInList(alarmReportMsg->eventType, alarmReportMsg->index);
    }
    else if(CTI_EGS_OPENING_LOG == alarmReportMsg->eventType)
    {
        tmpMsg = imCtiActionUrlFindItemMaxNumInList(alarmReportMsg->eventType, IMCTI_ACTION_URL_RELAY_LOG_NUMS);
    }
    else
    {
        vSotDebug(imCtiActionUrlLogName, "eventType not support.\n");
    }

    if(NULL != tmpMsg)
    {
        vSotDebug(imCtiActionUrlLogName, "NULL != tmpMsg.\n");
        imCtiActionUrlAlarmMsgFree(tmpMsg);
        tmpMsg = NULL;
    }

    vSotDebug(imCtiActionUrlLogName, "uListAppend.\n");
    if (uListAppend(gImCtiAlarmPendingEventList, (addr_t)alarmReportMsg) > 0)
    {
        vSotDebug(imCtiActionUrlLogName, "uListAppend success.\n");
    }
    else
    {
        vSotDebug(imCtiActionUrlLogName, "uListAppend failed.\n");
        return ERROR;
    }

    return OK;
}

STATIC void imCtiActionUrlAlarmResultNotify(void *handle, long rspCode, curlClient_t *curlClient)
{
    imCtiAlarmReportMsg_t *alarmReportMsg = NULL;

    if (NULL == curlClient || NULL == handle)
    {
        vSotDebug(imCtiActionUrlLogName, "curlClient is null!\n");
        return;
    }

    alarmReportMsg = (imCtiAlarmReportMsg_t *)handle;

    if(NULL == alarmReportMsg)
    {
        vSotDebug(imCtiActionUrlLogName, "actionUrlMsg is null!\n");
        return;
    }

    vSotDebug(imCtiActionUrlLogName, "rspCode:[%ld] eventType:[%d] url:[%s] data:[%s] contentType:[%s]\n", rspCode, alarmReportMsg->eventType, alarmReportMsg->url, alarmReportMsg->data, alarmReportMsg->contentType);

    if (200 == rspCode)
    {
        imCtiActionUrlAlarmMsgFree(alarmReportMsg);
        alarmReportMsg = NULL;
    }
    else
    {
        if (NULL != gImCtiAlarmPendingEventList)
        {
            if (OK != imCtiActionUrlAlarmEventListAdd(alarmReportMsg))
            {
                vSotDebug(imCtiActionUrlLogName, "uListAppend error!\n");
                imCtiActionUrlAlarmMsgFree(alarmReportMsg);
                alarmReportMsg = NULL;
                
            }
        }
        else
        {
            vSotDebug(imCtiActionUrlLogName, "gImCtiAlarmPendingEventList is NULL!\n");
            imCtiActionUrlAlarmMsgFree(alarmReportMsg);
            alarmReportMsg = NULL;
            
        }
    }

    return;
}

void imCtiActionUrlAlarmReport(imCtiActionUrlType_e type, ctiActionUrlCommonEvent_e event, void * data)
{
    imCtiAlarmReportMsg_t *alarmReportMsg = NULL;
    status_t status = ERROR;
    int ret = -1;
    char *question = NULL;
    status_t addStatus = ERROR;

    vSotDebug(imCtiActionUrlLogName, "type:[%d] event:[%d].\n", type, event);

    alarmReportMsg = (imCtiAlarmReportMsg_t *)uMalloc(sizeof(imCtiAlarmReportMsg_t));
    if (NULL == alarmReportMsg)
    {
        vSotDebug(imCtiActionUrlLogName, "actionUrlMsg uMalloc error.\n");
        return;
    }

    alarmReportMsg->eventType = event;
    alarmReportMsg->resultNotify = imCtiActionUrlAlarmResultNotify;
    alarmReportMsg->contentType = uStrGetCopy("application/json");

    if(OK != configItemValueGetWithLen(CONFIG_MODULE_CTI, NULL, CONFIG_CTI_COMMON_EVENTS_URL, alarmReportMsg->url, (sizeof(alarmReportMsg->url)-1)))
    {
        vSotDebug(imCtiActionUrlLogName, "url config get error.\n");
        uFree(alarmReportMsg->contentType);
        uFree(alarmReportMsg);
        alarmReportMsg = NULL;
        return;
    }

    if ('\0' != alarmReportMsg->url[0])
    {
        question = strchr(alarmReportMsg->url, '?');
        if (NULL != question)
        {
            *question = '\0';
        }
        uStrUrlEncode(alarmReportMsg->url, strlen(alarmReportMsg->url) + 1, FALSE);
    }
    else
    {
        uFree(alarmReportMsg->contentType);
        uFree(alarmReportMsg);
        alarmReportMsg = NULL;
        vSotDebug(imCtiActionUrlLogName, "url is null.\n");
        return;
    }

    switch(event)
    {
        case CTI_EGS_LOCK_STATE:
        {
            if (TRUE == ctiActionUrlCommonEventConcerned(event) \
                && ((VSOT_ACTION_URL_OUTPUT1 <= type && type <= VSOT_ACTION_URL_RST_OUTPUT2) \
                || (VSOT_ACTION_URL_SENSOR1 <= type && type <= VSOT_ACTION_URL_RST_SENSOR2))
                )
            {
                imCtiRelayStatusReportMsg_t relayStatus;

                do
                {
                    if (VSOT_ACTION_URL_OUTPUT1 == type || VSOT_ACTION_URL_RST_OUTPUT1 == type || VSOT_ACTION_URL_SENSOR1 == type || VSOT_ACTION_URL_RST_SENSOR1 == type)
                    {
                        relayStatus.index = ACTION_URL_OUTPUT_1;
                    }
                    else if (VSOT_ACTION_URL_OUTPUT2 == type || VSOT_ACTION_URL_RST_OUTPUT2 == type || VSOT_ACTION_URL_SENSOR2 == type || VSOT_ACTION_URL_RST_SENSOR2 == type)
                    {
                        relayStatus.index = ACTION_URL_OUTPUT_2;
                    }
                    else
                    {
                        vSotDebug(imCtiActionUrlLogName, "index is error.\n");
                        break;
                    }

                    if (VSOT_ACTION_URL_OUTPUT1 == type || VSOT_ACTION_URL_OUTPUT2 == type)
                    {
                        relayStatus.relayStatus = RELAY_STATUS_OPEN;
                    }
                    else if (VSOT_ACTION_URL_RST_OUTPUT1 == type || VSOT_ACTION_URL_RST_OUTPUT2 == type || VSOT_ACTION_URL_RST_SENSOR1 == type || VSOT_ACTION_URL_RST_SENSOR2 == type)
                    {
                        relayStatus.relayStatus = RELAY_STATUS_CLOSE;
                    }
                    else if (VSOT_ACTION_URL_SENSOR1 == type || VSOT_ACTION_URL_SENSOR2 == type)
                    {
                        relayStatus.relayStatus = RELAY_STATUS_NOT_CLOSE;
                    }
                    else
                    {
                        vSotDebug(imCtiActionUrlLogName, "relayStatus is error.\n");
                        break;
                    }

                    vSotDebug(imCtiActionUrlLogName, "index:[%d] relayStatus:[%d]\n", relayStatus.index, relayStatus.relayStatus);

                    alarmReportMsg->index = relayStatus.index;
                    alarmReportMsg->data = imCtiActionUrlAlarmMsgJsonGet(event, (void *)&relayStatus);
                    if (NULL == alarmReportMsg->data)
                    {
                        vSotDebug(imCtiActionUrlLogName, "data is null.\n");
                        break;
                    }
                    status = OK;
                }while (FALSE);
            }
            break;
        }
        case CTI_EGS_RUNNING_STATE:
        {
            if (TRUE == ctiActionUrlCommonEventConcerned(event) && (VSOT_ACTION_URL_TAMPER == type || VSOT_ACTION_URL_RST_TAMPER == type))
            {
                imCtiEgsRunningStatus_e egsRunningStatus = EGS_SELF_CHECK_INVALID;

                do
                {
                    if (VSOT_ACTION_URL_TAMPER == type)
                    {
                        egsRunningStatus = EGS_SELF_CHECK_FORCE_DISMANTLE;
                    }
                    else if (VSOT_ACTION_URL_RST_TAMPER == type)
                    {
                        egsRunningStatus = EGS_SELF_CHECK_NORMAL;
                    }
                    else
                    {
                        break;
                    }

                    alarmReportMsg->data = imCtiActionUrlAlarmMsgJsonGet(event, (void *)&egsRunningStatus);
                    if (NULL == alarmReportMsg->data)
                    {
                        vSotDebug(imCtiActionUrlLogName, "data is null.\n");
                        break;
                    }
                    status = OK;
                }while (FALSE);
            }
            break;
        }
        case CTI_EGS_OPENING_LOG:
        {
            if ((TRUE == ctiActionUrlCommonEventConcerned(event)) && VSOT_ACTION_URL_NONE == type)
            {
                if (NULL == data)
                {
                    vSotDebug(imCtiActionUrlLogName, "data is null!\n");
                    break;
                }

                do
                {
                    alarmReportMsg->data = imCtiActionUrlAlarmMsgJsonGet(event, data);
                    if (NULL == alarmReportMsg->data)
                    {
                        vSotDebug(imCtiActionUrlLogName, "data is null.\n");
                        break;
                    }
                    status = OK;
                }while (FALSE);
            }
            break;
        }
        default:
        {
            vSotDebug(imCtiActionUrlLogName, "no such event\n");
        }
    }

    vSotDebug(imCtiActionUrlLogName, "status:[%d]\n", status);

    if (OK == status && NULL != gImCtiAlarmPendingEventList)
    {
        semTake(gImCtiAlarmSem, WAIT_FOREVER);
        addStatus = imCtiActionUrlAlarmEventListAdd(alarmReportMsg);
        semGive(gImCtiAlarmSem);
        if (OK != addStatus)
        {
            imCtiActionUrlAlarmMsgFree(alarmReportMsg);
            alarmReportMsg = NULL;
            vSotDebug(imCtiActionUrlLogName, "uListAppend error!\n");
        }
    }

    return;
}

status_t imCtiActionUrlUartUrlParse(imCtiSerialSendInfo_t* info)
{
    status_t ret = OK;
    char* startStr = NULL;
    char* ipStart = NULL;
    char* ipEnd = NULL;
    char* portStart = NULL;
    char* portEnd = NULL;
    char port[10] = {0};
    char url[URL_LEN_MAX] = {0};

    if((OK != configItemValueGetWithLen(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_UART_URL, url, sizeof(url)-1)) || 0 >= strlen(url))
    {
        return ERROR;
    }

    if (0 == strncmp(IM_CTI_SERIAL_MODE_HTTP, url, strlen(IM_CTI_SERIAL_MODE_HTTP)))
    {
        info->type = IM_CTI_SERIAL_HTTP;
    }
    else if (0 == strncmp(IM_CTI_SERIAL_MODE_TCP, url, strlen(IM_CTI_SERIAL_MODE_TCP)))
    {   
        info->type = IM_CTI_SERIAL_TCP;
        startStr = IM_CTI_SERIAL_MODE_TCP;
    }
    else if (0 == strncmp(IM_CTI_SERIAL_MODE_UDP, url, strlen(IM_CTI_SERIAL_MODE_UDP)))
    {
        info->type = IM_CTI_SERIAL_UDP;
        startStr = IM_CTI_SERIAL_MODE_UDP;
    }
    else
    {
        ret = ERROR;
    }

    if (startStr)
    {
        /*解析ip地址*/
        ipStart = url + strlen(startStr);
        ipEnd = strchr(ipStart, ':');
        uStrSafeCopy(info->ipStr, ipEnd-ipStart+1, ipStart);

        /*解析端口*/
        portStart = ipEnd + 1;
        portEnd = strchr(ipEnd,'/');
        if (portEnd)
        {
            uStrSafeCopy(port, portEnd-portStart+1, portStart);
            info->port = atoi(port);
        }   
        else
        {
            info->port = atoi(portStart);
        }
    }
    else
    {
        uStrSafeCopy(info->url, sizeof(info->url), url);
    }

    return ret;
}

void imCtiActionUrlUartAlarmSendByHttp(imCtiSerialSendInfo_t *info, ctiActionUrlCommonEvent_e event)
{
    imCtiAlarmReportMsg_t *alarmReportMsg = NULL;
    status_t addStatus = ERROR;

    alarmReportMsg = (imCtiAlarmReportMsg_t *)uMalloc(sizeof(imCtiAlarmReportMsg_t));
    if (NULL == alarmReportMsg)
    {
        uFree(info->data);
        info->data = NULL;
        vSotError(imCtiActionUrlLogName, "actionUrlMsg uMalloc error.\n");
        return;
    }

    memset(alarmReportMsg, 0, sizeof(alarmReportMsg));
    alarmReportMsg->eventType = event;
    alarmReportMsg->resultNotify = imCtiActionUrlAlarmResultNotify;
    alarmReportMsg->contentType = uStrGetCopy("text/plain");

    cfmActionUrlVarParseUrl(info->url, alarmReportMsg->url, MAX_IMCTI_URL_LEN-1, -1, 0, "", TRUE, NULL);

    alarmReportMsg->data = info->data;
    alarmReportMsg->dataLen = info->dataLen;

    vSotDebug(imCtiActionUrlLogName, "url:[%s] data:[%s] contentType:[%s]\n", alarmReportMsg->url, alarmReportMsg->data, alarmReportMsg->contentType);

    if (NULL != gImCtiAlarmPendingEventList)
    {
        semTake(gImCtiAlarmSem, WAIT_FOREVER);
        addStatus = imCtiActionUrlAlarmEventListAdd(alarmReportMsg);
        semGive(gImCtiAlarmSem);
        if (OK != addStatus)
        {
            imCtiActionUrlAlarmMsgFree(alarmReportMsg);
            alarmReportMsg = NULL;
            vSotDebug(imCtiActionUrlLogName, "uListAppend error!\n");
        }
    }
}

void imCtiActionUrlUartAlarmReport(imCtiActionUrlType_e type, ctiActionUrlCommonEvent_e event, void * data, int32_t dataLen)
{
    imCtiSerialSendInfo_t info;
    status_t addStatus = ERROR;

    if (NULL == data)
    {
        vSotError(imCtiActionUrlLogName, "data is null.\n");
        return;
    }
    memset(&info, 0, sizeof(imCtiSerialSendInfo_t));

    info.data = (char *)data;
    info.dataLen = dataLen;

    addStatus = imCtiActionUrlUartUrlParse(&info);
    if (ERROR == addStatus)
    {
        uFree(info.data);
        info.data = NULL;
        vSotDebug(imCtiActionUrlLogName, "url config get error.\n");
        return;
    }   

    vSotDebug(imCtiActionUrlLogName, "type is [ %d ]", info.type);

    if (IM_CTI_SERIAL_TCP==info.type || IM_CTI_SERIAL_UDP==info.type)
    {
        addStatus = imCtiSerialSendByMode(&info);
        if (ERROR == addStatus)
        {
            uFree(info.data);
            info.data = NULL;
            return;
        }
    }
    else if (IM_CTI_SERIAL_HTTP == info.type)
    {
        if (FALSE == imCtiSerialIsRegister())
        {
            imCtiActionUrlUartAlarmSendByHttp(&info, event);
        }
        else
        {
            uEventRaise(IM_EVENT_SERIAL_UART_HTTP_EVENT, (int32_t *)&info, sizeof(imCtiSerialSendInfo_t));
        }
    }
    
    return;
}

/*
* @brief 负责将action 事件发送给cti线程
* @param type action url的类型
* @return 无
*/
void imCtiActionUrlMsgSendByType(imCtiActionUrlType_e type, int32_t outputMode)
{
    char url[MAX_IMCTI_URL_LEN] = {'\0'};
    char newUrl[MAX_IMCTI_URL_LEN] = {'\0'};
    char temp[NAME_LEN_MAX];
    int32_t line = 0;
    imCtiActionUrlType_e tempType = type;
    int inputNum = 0;
    int inputIndex = 0;
    int sensorIndex = 0;
    ctiActionReportType_e reportType = CTI_ACTION_REPORT_URL;
    
    ctiActionUrlCommonEvent_e commonEvent = 0;

    if ((VSOT_ACTION_URL_OUTPUT1 <= type && type <= VSOT_ACTION_URL_RST_OUTPUT2) || (VSOT_ACTION_URL_SENSOR1 <= type && type <= VSOT_ACTION_URL_RST_SENSOR2))
    {
        commonEvent = CTI_EGS_LOCK_STATE;
    }
    else if (VSOT_ACTION_URL_TAMPER <= type && type <= VSOT_ACTION_URL_RST_TAMPER)
    {
        commonEvent = CTI_EGS_RUNNING_STATE;
    }
    else
    {
        vSotDebug(imCtiActionUrlLogName, "commonEvent is 0.\n");
    }

    if(0 != commonEvent)
    {
        imCtiActionUrlAlarmReport(type, commonEvent, NULL);
    }
    
    memset(temp, 0 ,sizeof(temp));
    vSotDebug(imCtiActionUrlLogName, "imCtiActionUrlMsgSendByType start.\n");
    if( VSOT_ACTION_URL_SENSOR1 == tempType || VSOT_ACTION_URL_SENSOR2 == tempType)
    {
        inputNum = sysInfoGetInputNums();
        for(inputIndex = 0; inputIndex < inputNum; inputIndex++)
        {
            sensorIndex = inputConfigCheckInputActionWithDoorSensorkey(inputIndex);
            if(1 == sensorIndex && VSOT_ACTION_URL_SENSOR1 == tempType)
            {
                sprintf(temp, "%s", "alerm");
                break;
            }
            else if(2 == sensorIndex && VSOT_ACTION_URL_SENSOR2 == tempType)
            {
                sprintf(temp, "%s", "alerm");
                break;
            }
        }

        if(0 == inputIndex)
        {
            tempType = VSOT_ACTION_URL_INPUT1;
        }
        else if(1 == inputIndex)
        {
            tempType = VSOT_ACTION_URL_INPUT2;
        }
        else if(2 == inputIndex)
        {
            tempType = VSOT_ACTION_URL_INPUT3;
        }
        else
        {
            /*do nothing*/
        }
    }

    imCtiConfigActionUrlGet(tempType, url, MAX_IMCTI_URL_LEN-1);

    if(!strlen(temp))
    {
        uStrSafeCopy(temp, NAME_LEN_MAX-1, imOutputModeEventToString(outputMode));
    }

    if(type != VSOT_ACTION_URL_TAMPER && type != VSOT_ACTION_URL_RST_TAMPER)
    {
        imUrlVarReplaceProcess(url, tempType, temp);
    }

    if (strlen(url) <= 0)
    {
        vSotWarn(imCtiActionUrlLogName, "get action url error!\n");
        return;
    }

        reportType = configItemValueGetInteger(CONFIG_MODULE_CTI, "", CONFIG_CTI_ACTION_URL_REPORT_TYPE);

    if (CTI_ACTION_REPORT_SIP_NOTIFY==reportType || CTI_ACTION_REPORT_SIP_INFO==reportType)
    {
        line = cfmFirstVaildLineGet();
        uStrReplaceKey(url, sizeof(url), "\\r\\n", "\r\n");
        cfmActionUrlVarReplace(url, ' ', newUrl, sizeof(newUrl), -1, line, NULL, FALSE, NULL);
    }
    else if (CTI_ACTION_REPORT_URL == reportType)
    {
        cfmActionUrlVarParseUrl(url, newUrl, MAX_IMCTI_URL_LEN-1, -1, 0, "", TRUE, NULL);
    }

    ctiActionUrlWithoutParseMsgSend(newUrl);

    vSotDebug(imCtiActionUrlLogName, "action url message send.\n");
}

void imCtiActionUrlAlarmMsgReport(void)
{
    egsLockStatus_e lockStatus = EGS_LOCK_STAUS_INVALID;
    imCtiActionUrlType_e type = VSOT_ACTION_URL_NONE;
    int i = 0;

    for (i = 0; i < RELAY_MAX; i++)
    {
        lockStatus = imCtiRelayStatus(i);
        if (EGS_LOCK_STAUS_CLOSED == lockStatus)
        {
            type = VSOT_ACTION_URL_RST_OUTPUT1;
            if (imCtiEnableDoorSensorGet(i))
            {
                if (EGS_LOCK_STAUS_OPEN == imCtiDoorSensorStatus(i))
                {
                    type = VSOT_ACTION_URL_SENSOR1;
                }
            }
        }
        else if (EGS_LOCK_STAUS_OPEN == lockStatus)
        {
            type = VSOT_ACTION_URL_OUTPUT1;
        }
        else
        {
            vSotDebug(imCtiActionUrlLogName, "egsRelayStatus get invalid.\n");
        }

        vSotDebug(imCtiActionUrlLogName, "type:[%d].\n", type);
        imCtiActionUrlAlarmReport(type, CTI_EGS_LOCK_STATE, NULL);
    }

    vSotDebug(imCtiActionUrlLogName, "imSecurityTamperStateGet:[%d].\n", imSecurityTamperStateGet());

    if(IM_TAMPER_STATE_ON == imSecurityTamperStateGet())
    {
        ctiAlarmSendPreventTamperAlarmEvent(TRUE);
        imCtiActionUrlAlarmReport(VSOT_ACTION_URL_TAMPER, CTI_EGS_RUNNING_STATE, NULL);
    }
    else if(IM_TAMPER_STATE_OFF == imSecurityTamperStateGet())
    {
        imCtiActionUrlAlarmReport(VSOT_ACTION_URL_RST_TAMPER, CTI_EGS_RUNNING_STATE, NULL);
    }
    else
    {
        vSotDebug(imCtiActionUrlLogName, "imSecurityTamperStateGet get failed.\n");
    }

    return;
}

STATIC void imCtiActionUrlTaskCenter()
{
    imCtiAlarmReportMsg_t *tmpEvent = NULL;
    char eventUrl[URL_LEN_MAX];
    char eventUrlTemp[URL_LEN_MAX];
    curlClientParam_t param = {0};  

    memset(eventUrl, 0, sizeof(eventUrl));
    if(OK != configItemValueGetWithLen(CONFIG_MODULE_CTI, NULL, CONFIG_CTI_COMMON_EVENTS_URL, eventUrl, sizeof(eventUrl) - 1))
    {
        vSotDebug(imCtiActionUrlLogName, "url config get error.\n");
    }
    else
    {
        if(0 < strlen(eventUrl))
        {
            imCtiActionUrlAlarmMsgReport();
        }
    }

    vSotDebug(imCtiActionUrlLogName, "imCtiTaskCenter.");
    while (TRUE)
    {
        memset(eventUrlTemp, 0, sizeof(eventUrlTemp));
        if(OK != configItemValueGetWithLen(CONFIG_MODULE_CTI, NULL, CONFIG_CTI_COMMON_EVENTS_URL, eventUrlTemp, sizeof(eventUrlTemp) - 1))
        {
            vSotDebug(imCtiActionUrlLogName, "url config get error.\n");
        }
        else
        {
            if(0 != strncmp(eventUrl, eventUrlTemp, sizeof(eventUrl)))
            {
                memset(eventUrl, 0, sizeof(eventUrl));
                memcpy(eventUrl, eventUrlTemp, sizeof(eventUrlTemp) - 1);

                semTake(gImCtiAlarmSem, WAIT_FOREVER);
                if (NULL != gImCtiAlarmPendingEventList)
                {
                    int i = 0;
                    imCtiAlarmReportMsg_t *tmpMsg = NULL;

                    for(i = 0; i < uListSize(gImCtiAlarmPendingEventList); i++)
                    {
                        tmpMsg = (imCtiAlarmReportMsg_t *)uListGet(gImCtiAlarmPendingEventList, i);
                        if(NULL != tmpMsg)
                        {
                            memset(tmpMsg->url, 0, sizeof(tmpMsg->url));
                            memcpy(tmpMsg->url, eventUrl, sizeof(eventUrl) - 1);
                        }
                    }
                }
                semGive(gImCtiAlarmSem);

                imCtiActionUrlAlarmMsgReport();
            }
        }

        if(0 != uListSize(gImCtiAlarmPendingEventList))
        {
            semTake(gImCtiAlarmSem, WAIT_FOREVER);
            tmpEvent = (imCtiAlarmReportMsg_t *)uListRemove(gImCtiAlarmPendingEventList, 0);
            semGive(gImCtiAlarmSem);
            if (NULL != tmpEvent)
            {
                if (tmpEvent->dataLen <= 0)
                {
                    curlActionPostWithCb(tmpEvent->url, 10, 10, NULL, NULL, NULL, tmpEvent->data, NULL, (void *)tmpEvent, tmpEvent->contentType);
                }
                else
                {
                    param.url = tmpEvent->url;
                    param.connectTimeout = 10;
                    param.lifeTime = 10;
                    param.method = CURL_METHOD_POST;
                    param.postData = tmpEvent->data;
                    param.postDataLen = tmpEvent->dataLen;
                    param.operation = CURL_DATA_OPERATION_BY_BUFFER;
                    param.contentType = tmpEvent->contentType;
                    curlClientProcess(&param);
                }
                imCtiActionUrlAlarmMsgFree(tmpEvent);
                tmpEvent = NULL;
            }
        }

        sleep(1);
    }
}

void imCtiActionUrlAlarmMsgFree(imCtiAlarmReportMsg_t *alarmMsg)
{
    if (NULL != alarmMsg)
    {
        uFree(alarmMsg->data);
        uFree(alarmMsg->contentType);
        uFree(alarmMsg);
    }
}

char *imCtiActionUrlAlarmMsgJsonGet(ctiActionUrlCommonEvent_e type, void * data)
{
    char  mac[MAC_LEN_MAX] = "";
    char  *msg             = NULL;
    cJSON *rootObj         = NULL;

    if (NULL == data)
    {
        vSotDebug(imCtiActionUrlLogName, "data is null.\n");
        return NULL;
    }

    vSotDebug(imCtiActionUrlLogName, "type:[%d]\n", type);

    rootObj = cJSON_CreateObject();
    if (NULL == rootObj)
    {
        vSotDebug(imCtiActionUrlLogName, "create rootObj error.\n");
        return NULL;
    }

    cJSON_AddNumberToObject(rootObj, "eventType", type);

    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITH_COLON);
    cJSON_AddStringToObject(rootObj, "mac", mac);

    switch(type)
    {
        case CTI_EGS_LOCK_STATE:
        {
            cJSON *dataArray   = NULL;
            cJSON *dataItem    = NULL;
            imCtiRelayStatusReportMsg_t * reportMsg    = NULL;

            dataItem = cJSON_CreateObject();
            if (NULL == dataItem)
            {
                cJSON_Delete(rootObj);
                return NULL;
            }

            reportMsg = (imCtiRelayStatusReportMsg_t *)data;

            vSotDebug(imCtiActionUrlLogName, "index:[%d] relayStatus:[%d]\n", reportMsg->index, reportMsg->relayStatus);

            cJSON_AddNumberToObject(dataItem, "num", reportMsg->index);
            cJSON_AddNumberToObject(dataItem, "status", reportMsg->relayStatus);

            dataArray = cJSON_CreateArray();
            cJSON_AddItemToArray(dataArray, dataItem);
            cJSON_AddItemToObject(rootObj, "data", dataArray);
            break;
        }
        case CTI_EGS_RUNNING_STATE:
        {
            vSotDebug(imCtiActionUrlLogName, "runningStatus data:[%d]\n", *(imCtiEgsRunningStatus_e *)data);

            cJSON_AddNumberToObject(rootObj, "data", *(imCtiEgsRunningStatus_e *)data);
            break;
        }
        case CTI_EGS_OPENING_LOG:
        {
            cJSON *dataObj             = NULL;
            relayLogsInfo_t *relayLogs = NULL;
            char  reason[64] = "";
            char  time[64] = "";

            dataObj = cJSON_CreateObject();
            if (NULL == dataObj)
            {
                vSotDebug(imCtiActionUrlLogName, "create dataObj error!\n");
                cJSON_Delete(rootObj);
                return NULL;
            }

            relayLogs = (relayLogsInfo_t *)data;

            cJSON_AddNumberToObject(dataObj, "index", (relayLogs->relay + 1));

            cJSON_AddStringToObject(dataObj, "result", egsOpenResultStrGet(relayLogs->openResult));

            imTimetoStr(time, relayLogs->openTime, sizeof(time));
            cJSON_AddStringToObject(dataObj, "time", time);

            cJSON_AddStringToObject(dataObj, "name", relayLogs->userName);

            cJSON_AddStringToObject(dataObj, "extra", relayLogs->extra);

            cJSON_AddStringToObject(dataObj, "type", egsOpenTypeStrGet(relayLogs->openType));

            cJSON_AddStringToObject(dataObj, "reason", egsOpenReasonStrGet(relayLogs->reason));
            
            cJSON_AddStringToObject(dataObj, "mac", mac);
            
            cJSON_AddStringToObject(dataObj, "recordPic", relayLogs->recordPic);
            
            cJSON_AddStringToObject(dataObj, "currentPic", relayLogs->currentPic);
            
            cJSON_AddItemToObject(rootObj, "data", dataObj);
            break;
        }
        default:
        {
            vSotDebug(imCtiActionUrlLogName, "no such type = [%d]\n", type);
            return NULL;
        }
    }

    msg = cJSON_Print(rootObj);
    cJSON_Delete(rootObj);

    vSotDebug(imCtiActionUrlLogName, "msg:[%s]\n", msg);
    return msg;
}

status_t imCtiActionUrlInit()
{
    vSotDebug(imCtiActionUrlLogName, "imCtiActionUrlInit.\n");

    if (NULL == gImCtiAlarmSem)
    {
        gImCtiAlarmSem = semMCreate(SEM_Q_FIFO);
    }

    if (NULL == gImCtiAlarmPendingEventList)
    {
        gImCtiAlarmPendingEventList = uListInit(FALSE);
    }

    taskSpawn(IMCTI_ACTION_URL_TASK_NAME, IMCTI_ACTION_URL_TASK_PRIORITY, 0, IMCTI_ACTION_URL_TASK_STACK_SIZE, (FUNCPTR)imCtiActionUrlTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    return OK;
}

status_t imCtiActionUrlUninit()
{
    vSotDebug(imCtiActionUrlLogName, "imCtiActionUrlUninit.\n");

    semTake(gImCtiAlarmSem, WAIT_FOREVER);

    if (NULL != gImCtiAlarmPendingEventList)
    {
        int i = 0;
        imCtiAlarmReportMsg_t *tmpMsg = NULL;
        
        for(i = 0; i < uListSize(gImCtiAlarmPendingEventList); i++)
        {
            tmpMsg = (imCtiAlarmReportMsg_t *)uListRemove(gImCtiAlarmPendingEventList, i);
            if(NULL != tmpMsg)
            {
                imCtiActionUrlAlarmMsgFree(tmpMsg);
                tmpMsg = NULL;
            }
        }
        
        uListUninit(gImCtiAlarmPendingEventList);
        gImCtiAlarmPendingEventList = NULL;
    }
    
    semGive(gImCtiAlarmSem);
    semDelete(gImCtiAlarmSem);
    gImCtiAlarmSem = NULL;

    return OK;
}

