/**
 * @file mqttMain.c
 *
 * @brief mqtt 模块主处理接口
 *
 * @author ying.chen 2023-3-13
 */

#include "mqttConfig.h"
#include "mqttApi.h"
#include "mqttMain.h"
#include "mqttclient.h"
#include "mqttLogs.h"
#include "mqttApi.h"
#include "uEvent.h"
#include "nmApi.h"
#include "logApi.h"
#include "imApi.h"

STATIC char *mqttMainLogName = "mqtt.main";

STATIC mqttContext_t gMqttContext;

STATIC status_t mqttConnectRetry();

const char *mqttEventToString(mqttEventType_e event)
{    
    switch(event)
    {
        case MQTT_EVENT_CONNECT:        return "Connect";
        case MQTT_EVENT_TOPIC_SEND:     return "TopicSend";
        case MQTT_EVENT_TOPIC_ADD:      return "TopicAdd";
        case MQTT_EVENT_TOPIC_DEL:      return "TopicDel";
        case MQTT_EVENT_ALARM_STOP:     return "AlarmStop";
        case MQTT_EVENT_EXIT:           return "Exit";
        default:  return "invalid event";
    }
}

STATIC status_t mqttTopicCallbackFunc(void* client, message_data_t* msg)
{
    return OK;
}

STATIC status_t mqttDeviceTopicCallbackFunc(void* client, message_data_t* msg)
{
    char ringName[FILE_NAME_LEN_MAX];
    mqttLogsInfo_t info;
    int32_t index = -1;
    char message[VALUE_LEN_MAX];
    
    if (!msg)
    {
        return ERROR;
    }

    logDebug(mqttMainLogName, "%s topic=[%s] !\n", __FUNCTION__, msg->topic_name);

    memset(&info, 0, sizeof(mqttLogsInfo_t));
    uStrSafeCopy(info.name, sizeof(info.name), msg->topic_name);
    if (msg->message && msg->message->payload)
    {
        logDebug(mqttMainLogName, "%s payload=[%s]!\n", __FUNCTION__, msg->message->payload);
        uStrSafeCopy(info.data, sizeof(info.data), msg->message->payload);
    }
    info.time = time(NULL);
    
    if (mqttConfigLogsEnableGet())
    {
        mqttLogsInfoAdd(&info);
    }

    index = mqttTopicIndexGetByFilter(info.name);
    if (index >= 0)
    {
        mqttTopicConfigAlarmMsgGet(index, message, VALUE_LEN_MAX);
        if (strcmp(message, info.data) == 0)
        {
            memset(ringName, 0, FILE_NAME_LEN_MAX);
            mqttConfigAlarmRingGet(ringName, FILE_NAME_LEN_MAX);
            if (strlen(ringName)!=0 && strcasecmp(ringName, "None")!=0)
            {
                imRingTonePlayWithReason(IM_TONE_RING, ringName, NULL, 0, CFM_RING_REASON_DEFAULT);
                gMqttContext.alarmRingStart = TRUE;           
            }
            logInfo(mqttMainLogName, "%s MQTT_EVENT_ALARM_MESSAGE !\n", __FUNCTION__);
            uEventRaise(MQTT_EVENT_ALARM_MESSAGE, (int32_t *)&info, sizeof(message_data_t));
        }
        else
        {
            mqttTopicConfigResetMsgGet(index, message, VALUE_LEN_MAX);
            if (strcmp(message, info.data) == 0)
            {
                if (gMqttContext.alarmRingStart = TRUE)
                {
                    imRingToneStopWithReason(IM_TONE_RING, CFM_RING_REASON_DEFAULT);
                    gMqttContext.alarmRingStart = FALSE;
                }
                logInfo(mqttMainLogName, "%s MQTT_EVENT_RESET_MESSAGE !\n", __FUNCTION__);
                uEventRaise(MQTT_EVENT_RESET_MESSAGE, (int32_t *)&info, sizeof(message_data_t));
            }
            else
            {
                logInfo(mqttMainLogName, "%s MQTT_EVENT_NORMAL_MESSAGE !\n", __FUNCTION__);
                uEventRaise(MQTT_EVENT_NORMAL_MESSAGE, (int32_t *)&info, sizeof(message_data_t));
            }
        }
    }
    else
    {
        logWarn(mqttMainLogName, "%s topic=[%s] unmatched !\n", __FUNCTION__, info.name);
    }
    
    return OK;
}

STATIC mqtt_client_t *mqttClientCreat()
{
    mqtt_client_t *client = NULL;   
    uint16_t interval;

    if (!gMqttContext.connectInfo)
    {
        gMqttContext.connectInfo = uMalloc(sizeof(mqttConnectInfo_t));
    }

    nmGetMacAddress(gMqttContext.connectInfo->clientId, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    mqttConfigServerAddrGet(gMqttContext.connectInfo->server, URL_LEN_MAX);
    sprintf(gMqttContext.connectInfo->portStr, "%d", mqttConfigServerPortGet());
    mqttConfigServerUserGet(gMqttContext.connectInfo->user, USERNAME_LEN_MAX);
    mqttConfigServerPwdGet(gMqttContext.connectInfo->pwd, PASSWORD_LEN_MAX);
    interval = mqttConfigIntervalGet();

    client = mqtt_lease();
    if (!client)
    {
        logError(mqttMainLogName, "mqtt_lease error !\n");
        return NULL;
    }
      
    mqtt_set_port(client, gMqttContext.connectInfo->portStr);
    mqtt_set_host(client, gMqttContext.connectInfo->server);
    mqtt_set_client_id(client, gMqttContext.connectInfo->clientId);
    mqtt_set_user_name(client,gMqttContext.connectInfo->user);
    mqtt_set_password(client,gMqttContext.connectInfo->pwd);
    mqtt_set_read_buf_size(client,MQTT_BUFFER_SIZE);
    mqtt_set_write_buf_size(client,MQTT_BUFFER_SIZE);
    mqtt_set_clean_session(client, 1);
    if (interval <= 0)
    {
        interval = 60;
    }
    mqtt_set_keep_alive_interval(client, interval);

    return client;
}

STATIC void mqttClientDestroy(mqtt_client_t *client)
{
    mqtt_disconnect(client);
    mqtt_release(client);
}

STATIC mqtt_client_t *mqttConnect()
{
    mqtt_client_t *client = NULL;
    mqtt_error_t ret;

    client = mqttClientCreat();
    if (client)
    {
        ret = mqtt_connect(client);
        if (MQTT_SUCCESS_ERROR != ret)
        {
            mqttClientDestroy(client);
            return NULL;
        }
        return client;
    }
    return NULL;
}

STATIC status_t mqttSubscribeListFree()
{
    mqttTopicInfo_t *info = NULL;
    int32_t pos = 0;
    
    if (!gMqttContext.subscribeList)
    {
        logInfo(mqttMainLogName, "%s subscribeList NULL !\n", __FUNCTION__);
        return OK;
    }

    while (!uListEol(gMqttContext.subscribeList, pos))
    {
        info = uListRemove(gMqttContext.subscribeList, pos);
        uFree(info);
    }
    return OK;
}

STATIC bool_t mqttSubscribeListExist(char *filter)
{
    mqttTopicInfo_t *info = NULL;
    int32_t pos = 0;

    if (!gMqttContext.subscribeList)
    {
        logInfo(mqttMainLogName, "%s subscribeList NULL !\n", __FUNCTION__);
        return FALSE;
    }
    
    while (!uListEol(gMqttContext.subscribeList, pos))
    {
        info = uListGet(gMqttContext.subscribeList, pos);
        if (info && strcmp(filter, info->filter)==0)
        {
            return TRUE;
        }
        pos++;
    }
    return FALSE;
}

STATIC mqttTopicInfo_t *mqttSubscribeListAdd(char *filter, int32_t qos)
{
    mqttTopicInfo_t *info = NULL;
    int32_t pos = 0;
    
    if (!gMqttContext.subscribeList)
    {
        gMqttContext.subscribeList = uListInit(FALSE);
    }

    info = uMalloc(sizeof(mqttTopicInfo_t));
    if (!info)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return NULL;
    }

    info->qos = pos;
    uStrSafeCopy(info->filter, VALUE_LEN_MAX, filter);
    uListAppend(gMqttContext.subscribeList, (addr_t)info);
    
    return info;
}

STATIC status_t mqttSubscribeListDel(char *filter, int32_t qos)
{
    mqttTopicInfo_t *info = NULL;
    int32_t pos = 0;
    
    if (!gMqttContext.subscribeList)
    {
        logInfo(mqttMainLogName, "%s subscribeList NULL !\n", __FUNCTION__);
        return OK;
    }

    while (!uListEol(gMqttContext.subscribeList, pos))
    {
        info = uListGet(gMqttContext.subscribeList, pos);
        if (info && strcmp(filter, info->filter)==0)
        {
            uListRemove(gMqttContext.subscribeList, pos);
            uFree(info);
            return OK;
        }
        pos++;
    }

    logWarn(mqttMainLogName, "%s filter=[%s] not exist !\n", __FUNCTION__);
    return OK;
}


STATIC void mqttClientSubcribe(mqtt_client_t *client)
{
    mqttTopicInfo_t *newInfo = NULL;
    char topicFilter[URL_LEN_MAX];
    int32_t i;

    for (i=0; i<MQTT_TOPIC_NUMS_MAX; i++)
    {
        memset(topicFilter , 0, sizeof(topicFilter));
        mqttTopicConfigFilterGet(i, topicFilter, URL_LEN_MAX);
        if (strlen(topicFilter))
        {
            newInfo = mqttSubscribeListAdd(topicFilter, mqttTopicConfigQosGet(i));
            if (!newInfo)
            {
                logError(mqttMainLogName, "%s filter=[%s] list add failed !\n", __FUNCTION__, topicFilter);
                return ERROR;
            }
            mqtt_subscribe(client, newInfo->filter, newInfo->qos, mqttDeviceTopicCallbackFunc); 
        }
    }
}

STATIC status_t mqttTopicSendProcess(mqtt_client_t *client, mqttTopicInfo_t *info)
{
    mqtt_message_t msg;
    
    logDebug(mqttMainLogName, "%s filter=[%s]!\n", __FUNCTION__, info->filter);
    memset(&msg, 0, sizeof(mqtt_message_t));
    msg.qos = info->qos;
    msg.payload = info->payload;
    mqtt_publish(client, info->filter, &msg);    
    return OK;
}

STATIC status_t mqttTopicAddProcess(mqtt_client_t *client, mqttTopicInfo_t *info)
{
    mqttTopicInfo_t *newInfo = NULL;
    
    logDebug(mqttMainLogName, "%s filter=[%s]!\n", __FUNCTION__, info->filter);
    if (mqttSubscribeListExist(info->filter))
    {
        logWarn(mqttMainLogName, "%s filter=[%s] exist !\n", __FUNCTION__, info->filter);
        return OK;
    }
    newInfo = mqttSubscribeListAdd(info->filter, info->qos);
    if (!newInfo)
    {
        logError(mqttMainLogName, "%s filter=[%s] list add failed !\n", __FUNCTION__, info->filter);
        return ERROR;
    }
    mqtt_subscribe(client, newInfo->filter, newInfo->qos, mqttDeviceTopicCallbackFunc); 
    return OK;
}

STATIC status_t mqttTopicDelProcess(mqtt_client_t *client, mqttTopicInfo_t *info)
{
    logDebug(mqttMainLogName, "%s filter=[%s]!\n", __FUNCTION__, info->filter);

    if (!mqttSubscribeListExist(info->filter))
    {
        logWarn(mqttMainLogName, "%s filter=[%s] not exist !\n", __FUNCTION__, info->filter);
        return ERROR;
    }
    mqttSubscribeListDel(info->filter, info->qos);
    mqtt_unsubscribe(client, info->filter);
    return OK;
}


STATIC void mqttTaskCenter()
{
    mqttServerType_e serverType;
    mqttMsgInfo_t msg;
    mqtt_client_t *client = NULL;

    logInfo(mqttMainLogName, "%s !\n", __FUNCTION__);
    
    serverType = mqttConfigServerTypeGet();

    if (!gMqttContext.msgQ)
    {
        gMqttContext.msgQ = msgQCreate(MQTT_MSG_NUM_MAX, sizeof(mqttMsgInfo_t), MSG_Q_FIFO);
    }

    gMqttContext.client = mqttConnect();
    if (gMqttContext.client)
    {
        logInfo(mqttMainLogName, "%s %d connected !\n", __FUNCTION__, __LINE__);
        mqttClientSubcribe(gMqttContext.client);
    }
    else
    {
        logInfo(mqttMainLogName, "%s %d connect fail !\n", __FUNCTION__, __LINE__);
        gMqttContext.connectRetryTimerId = uTimerAdd(mqttConnectRetry, NULL, MQTT_CONNECT_RETYR_TIME);
    }

    gMqttContext.isRunning = 1;
    
    while (TRUE)
    {
        memset(&msg, 0, sizeof(mqttMsgInfo_t));
        msgQReceive(gMqttContext.msgQ, (char *)&msg, sizeof(mqttMsgInfo_t), WAIT_FOREVER);
        logDebug(mqttMainLogName, "mqtt receive msg event=[%s]\n", mqttEventToString(msg.event));

        if (msg.event == MQTT_EVENT_CONNECT)
        {
            gMqttContext.client = mqttConnect();
            if (gMqttContext.client)
            {
                logInfo(mqttMainLogName, "%s %d connected !\n", __FUNCTION__, __LINE__);
                mqttClientSubcribe(gMqttContext.client);
            }
            else
            {
                logInfo(mqttMainLogName, "%s %d connect fail !\n", __FUNCTION__, __LINE__);
                gMqttContext.connectRetryTimerId = uTimerAdd(mqttConnectRetry, NULL, MQTT_CONNECT_RETYR_TIME);
            }
        }
        else if (msg.event == MQTT_EVENT_TOPIC_SEND)
        {
            if (msg.u.topicInfo)
            {
                if (gMqttContext.client)
                {
                    mqttTopicSendProcess(gMqttContext.client, msg.u.topicInfo);
                }
                if (msg.u.topicInfo)
                {
                    uFree(msg.u.topicInfo->payload);
                    uFree(msg.u.topicInfo);
                }
            }
        }
        else if (msg.event == MQTT_EVENT_TOPIC_ADD)
        {
            if (msg.u.topicInfo)
            {
                if (gMqttContext.client)
                {
                    mqttTopicAddProcess(gMqttContext.client, msg.u.topicInfo);
                }
                uFree(msg.u.topicInfo);
            }
        }
        else if (msg.event == MQTT_EVENT_TOPIC_DEL)
        {
            if (msg.u.topicInfo)
            {
                if (gMqttContext.client)
                {
                    mqttTopicDelProcess(gMqttContext.client, msg.u.topicInfo);
                }
                uFree(msg.u.topicInfo);
            }
        }
        else if (msg.event == MQTT_EVENT_ALARM_STOP)
        {
            imRingToneStopWithReason(IM_TONE_RING, CFM_RING_REASON_DEFAULT);
            gMqttContext.alarmRingStart = FALSE;
        }
        else if (msg.event == MQTT_EVENT_EXIT)
        {
            logInfo(mqttMainLogName, "mqtt will exit\n");
            break;
        }
    }

    if (gMqttContext.connectRetryTimerId)
    {
        uTimerDel(gMqttContext.connectRetryTimerId);
        gMqttContext.connectRetryTimerId = 0;
    }

    if (gMqttContext.client)
    {
        mqttClientDestroy(gMqttContext.client);
        gMqttContext.client = NULL;
    }

    if (gMqttContext.connectInfo)
    {
        uFree(gMqttContext.connectInfo);
        gMqttContext.connectInfo = NULL;
    }

    if (gMqttContext.msgQ)
    {
        msgQDelete(gMqttContext.msgQ);
        gMqttContext.msgQ = NULL;
    }

    if (gMqttContext.subscribeList)
    {
        mqttSubscribeListFree();
        uListUninit(gMqttContext.subscribeList);
        gMqttContext.subscribeList = NULL;
    }

    gMqttContext.isRunning = 0;

    logInfo(mqttMainLogName, "%s exit !\n", __FUNCTION__);
}

STATIC status_t mqttMsgSend(mqttMsgInfo_t *msg)
{
    int32_t ret = ERROR;
    
    if (!gMqttContext.isRunning)
    {
        return ERROR;
    }
    
    if (gMqttContext.msgQ)
    {
        ret = msgQSend(gMqttContext.msgQ, (char *)msg, sizeof(mqttMsgInfo_t), NO_WAIT, MSG_PRI_NORMAL);
        if (ret != OK)
        {
            logError(mqttMainLogName, "mqtt msg send error \n");
        }
    }
    return ret;
}

STATIC status_t mqttConnectRetry()
{
    mqttMsgInfo_t msg;

    gMqttContext.connectRetryTimerId = 0;
    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_CONNECT;   
    
    return mqttMsgSend(&msg);
    
    
    return OK;
}

status_t mqttTopicDel(char *topicFilter, int32_t qos)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_TOPIC_DEL;  
    msg.u.topicInfo = (mqttTopicInfo_t *)uMalloc(sizeof(mqttTopicInfo_t));
    if (!msg.u.topicInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    msg.u.topicInfo->qos = qos;
    uStrSafeCopy(msg.u.topicInfo->filter, sizeof(msg.u.topicInfo->filter), topicFilter);
    
    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uMalloc(msg.u.topicInfo);
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t mqttTopicAdd(char *topicFilter, int32_t qos)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_TOPIC_ADD;  
    msg.u.topicInfo = (mqttTopicInfo_t *)uMalloc(sizeof(mqttTopicInfo_t));
    if (!msg.u.topicInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    msg.u.topicInfo->qos = qos;
    uStrSafeCopy(msg.u.topicInfo->filter, sizeof(msg.u.topicInfo->filter), topicFilter);
    
    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uMalloc(msg.u.topicInfo);
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

bool_t mqttAlarmRingStateGet()
{
    return gMqttContext.alarmRingStart;
}

status_t mqttAlarmRingStop()
{
    mqttMsgInfo_t msg;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_ALARM_STOP;   
    
    return mqttMsgSend(&msg);
}

status_t mqttTopicSend(int32_t qos, char *topicFilter, char *payload)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_TOPIC_SEND;  
    msg.u.topicInfo = (mqttTopicInfo_t *)uMalloc(sizeof(mqttTopicInfo_t));
    if (!msg.u.topicInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    
    uStrSafeCopy(msg.u.topicInfo->filter, sizeof(msg.u.topicInfo->filter), topicFilter);
    msg.u.topicInfo->payload = uStrGetCopy(payload);
    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uMalloc(msg.u.topicInfo->payload);
        uMalloc(msg.u.topicInfo);
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}


STATIC status_t mqttStart()
{
    if (!mqttConfigEnableGet())
    {
        return OK;
    }

    logInfo(mqttMainLogName, "%s !\n", __FUNCTION__);
    
    if (gMqttContext.isRunning)
    {
        logInfo(mqttMainLogName, "already start!\n");
        return OK;
    }

    taskSpawn(MQTT_TASK_NAME, MQTT_TASK_PRIORITY, 0, MQTT_TASK_STACK_SIZE, (FUNCPTR)mqttTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}

STATIC status_t mqttStop()
{
    int32_t count = 0;
    mqttMsgInfo_t msg;
    
    if (!gMqttContext.isRunning)
    {
        return ERROR;
    }

    logInfo(mqttMainLogName, "%s !\n", __FUNCTION__);
    
    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_EXIT;  
    mqttMsgSend(&msg);
    while (gMqttContext.isRunning)
    {
        count++;
        if (count >= 300)
        {
            logWarn(mqttMainLogName, "exit Abnormal !\n");
            break;
        }
        usleep(10*1000);
    }

    return OK;
}

void mqttReset()
{
    logWarn(mqttMainLogName, "%s !\n", __FUNCTION__);
    
    if (gMqttContext.isRunning)
    {
        mqttStop();
    }
    
    if (mqttConfigEnableGet())
    {
        mqttStart();
    }
    
    return ;
}

client_state_t mqttClientStateGet()
{
    if (gMqttContext.client)
    {
        return gMqttContext.client->mqtt_client_state;
    }
    return CLIENT_STATE_INVALID;
}

status_t mqttMoudleInit()
{
    mqttConfigInit();
    
    webModuleInitRegister(mqttWebModuleInit);
    
    mqttLogsOpenDatabase();
    
    mqttStart();

    logInfo(mqttMainLogName, "mqtt init finished.");

    return OK;
}

status_t mqttMoudleUninit()
{    
    mqttStop();
    logInfo(mqttMainLogName, "mqtt uninit finished.");
    return OK;
}

