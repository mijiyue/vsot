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
#include "mqttFanvil.h"
#include "mqttLogs.h"
#include "uEvent.h"
#include "nmApi.h"
#include "logApi.h"
#include "uMem.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "fvRinoLinkMain.h"
#include "pmProtocol.h"
#include "dsskeyApi.h"

#ifdef HAVE_VDROID_MQTT
#else
#include "imApi.h"
#endif

#define MQTT_CLIENT_CONNECT_RETYR_TIME         5000 /*ms*/

#define MQTT_INFORM_RETYR_TIME              5000 /*ms*/

#define MQTT_FV_FLS_RETYP_TIMES   3
#define MQTT_FV_DEV_RECONNECT_DURATION	 (rand() % 5400 + 5400)   /*1.5~3h中的随机数，单位:秒(s)*/

typedef enum
{
    MQTT_INFORM_RESET = 0,
    MQTT_INFORM_REBOOT,
    MQTT_INFORM_RECONNECT,
}mqttInformType_e;

STATIC char *mqttMainLogName = "mqtt.main";
STATIC int32_t gMqttMsgBufLen = MQTT_NOT_SUPPORT_FACE_BUFFER_SIZE;
STATIC mqttContext_t gMqttContext = {0};
STATIC fcmsReconnectCb gFcmsReconnectCb = NULL;
STATIC mqttCbRegistry_t gMqttSetEgsCb;
STATIC bool_t gEnableMqttTls = FALSE;

STATIC status_t mqttMsgSend(mqttMsgInfo_t *msg);
STATIC status_t mqttConnectRetry();
STATIC void mqttClientDestroy(mqtt_client_t *client);
STATIC status_t mqttStop();
STATIC void mqttClientExTopicSubcribeUninit();

const char *mqttEventToString(mqttEventType_e event)
{    
    switch(event)
    {
        case MQTT_EVENT_CONNECT:        return "Connect";
        case MQTT_EVENT_RECONNECTED:    return "Reconnected";
        case MQTT_EVENT_TOPIC_SEND:     return "TopicSend";
        case MQTT_EVENT_TOPIC_ADD:      return "TopicAdd";
        case MQTT_EVENT_TOPIC_DEL:      return "TopicDel";
        case MQTT_EVENT_ALARM_STOP:     return "AlarmStop";
        case MQTT_EVENT_ALARM_REPORT:   return "AlarmReport";
        case MQTT_EVENT_ALARM_RESET:    return "AlarmReset";
        case MQTT_EVENT_RECONNECT_FAIL: return "reconnectFailed";
        case MQTT_EVENT_TOKEN_GET:      return "tokenGet";
        case MQTT_EVENT_RINO_INFO_GET:  return "rinoInfoGet";
        case MQTT_EVENT_CALL_LOG:       return "callLog";
        case MQTT_EVENT_CHANNEL_CHANGR: return "channelChange";
        case MQTT_EVENT_BASE_INFO_CHANGE: return "baseInfoChange";
        case MQTT_EVENT_ZONE_MODE_CHANGE: return "zoneModeChange";
        case MQTT_EVENT_EXIT:           return "Exit";
        default:                        return "invalid event";
    }
}

status_t fcmsMqttReconnectCbRegister(fcmsReconnectCb cb)
{
    gFcmsReconnectCb = cb;
    return OK;
}

void mqttMsgSizeSet(uint32_t size)
{
    gMqttMsgBufLen = size;
    return;
}

status_t mqttEnableTlsSet(bool_t status)
{
    gEnableMqttTls = status;
    return OK;
}

mqttSipRegisterType_e mqttSipRegGet()
{
    client_state_t mqttState = mqttClientStateGet();
    mqttSipRegisterType_e mqttSipStatus = MQTT_SIP_NO_REGISTER;
    if(CLIENT_STATE_CONNECTED == mqttState)
    {
        mqttSipStatus = MQTT_SIP_REGISTER;
    }
    else
    {
        mqttSipStatus = MQTT_SIP_NO_REGISTER;
    }
	return mqttSipStatus;
}

/**
 * @brief 设置媒体流模式配置
 * @param 
 * @return ERROR or OK
**/
STATIC status_t mqttSipAdapterConfigSet(int32_t state)
{
    char itemName[NAME_LEN_MAX] = {0};

    if(REGISTER_SUCESS == state)
    {
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_STRICT_PROXY);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "1");
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_DIRECT_CONTACT);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);//0正常rtp传输 43共享一路外挂filter
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "43");
    }
    else
    {
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_STRICT_PROXY);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_DIRECT_CONTACT);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "1");
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);//0正常rtp传输 43共享一路外挂filter
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
    }
    configApply();
    return OK;
}

STATIC status_t mqttSipRegChangeProcess(mqttSipRegisterType_e type)
{
    mqttSipRegisterType_e fvRinoStatus = fvRinoLinkSipRegGet();
	int32_t getState = REGISTER_FAILED;
	int32_t getReason = REGISTER_403;
	int32_t setState = REGISTER_FAILED;
	int32_t setReason = REGISTER_403;
    char itemValue[MQTT_BUFFER_SIZE_16] = {0};
    char itemName[NAME_LEN_MAX] = {0};

	if(MQTT_SIP_REGISTER == type)
	{
		if(MQTT_SIP_REGISTER == fvRinoStatus)
		{
			setState = REGISTER_SUCESS;
			setReason = REGISTER_SUCESS;
		}
		else
		{
            setState = REGISTER_FAILED;
			setReason = REGISTER_TIMEOUT;
		}
	}
	else
	{
        if(MQTT_SIP_REGISTER == fvRinoStatus)
        {
            setState = REGISTER_FAILED;
            setReason = REGISTER_403;
        }
        else
        {
            setState = REGISTER_FAILED;
			setReason = REGISTER_SYSTEM_ERROR;
        }
		
	}
    snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_ENABLE_REG);
    configItemValueGet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, itemValue);
    if(0 == strcmp(itemValue,"1"))
    {
        pmGetRegisterStatebyProtocol(SIP_PROTOCOL,1,&getState,&getReason);
        if(getState != setState)
        {
            pmRecvLineRegisterStateProcess(SIP_PROTOCOL,1,setState,setReason);
            if(REGISTER_SUCESS == setState)
            {
                mqttSipAdapterConfigSet(setState);
            }
            else
            {
                mqttSipAdapterConfigSet(setState);
            }
        }
    }
    else
    {
        //do nothing
    }
    return OK;
}

STATIC void mqttReconnectedCb(void* client, void* reconnected_date, int reconnectRes)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    logInfo(mqttMainLogName, "%s reconnectRes = %d!\n", __FUNCTION__,reconnectRes);
    if (!gMqttContext.isRunning)
    {
        return ;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    if(MQTT_BAD_USERNAME_OR_PASSWORD == reconnectRes || MQTT_NOT_AUTHORIZED == reconnectRes)
    {
        msg.u.reconnectFailInfo = reconnectRes;
        msg.event = MQTT_EVENT_RECONNECT_FAIL;
        mqttSipRegChangeProcess(MQTT_SIP_NO_REGISTER);
    }
    else if(MQTT_CONNECTION_ACCEPTED == reconnectRes)
    {
        msg.event = MQTT_EVENT_RECONNECTED;
        mqttSipRegChangeProcess(MQTT_SIP_REGISTER);
    }
    else
    {
        mqttSipRegChangeProcess(MQTT_SIP_NO_REGISTER);
        return ;
        //别的状态暂时不处理
    }

    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
    }
    return ;
}

#ifdef MQTT_WEB_TOPIC_ENABLE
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
            uEventRaise(MQTT_EVENT_ALARM_MESSAGE, (int32_t *)&info, sizeof(mqttLogsInfo_t));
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
                uEventRaise(MQTT_EVENT_RESET_MESSAGE, (int32_t *)&info, sizeof(mqttLogsInfo_t));
            }
            else
            {
                logInfo(mqttMainLogName, "%s MQTT_EVENT_NORMAL_MESSAGE !\n", __FUNCTION__);
                uEventRaise(MQTT_EVENT_NORMAL_MESSAGE, (int32_t *)&info, sizeof(mqttLogsInfo_t));
            }
        }
    }
    else
    {
        logWarn(mqttMainLogName, "%s topic=[%s] unmatched !\n", __FUNCTION__, info.name);
    }
    
    return OK;
}
#endif
STATIC mqtt_client_t *mqttClientCreate()
{
    mqtt_client_t *client = NULL;   
    uint16_t interval;

    if (!gMqttContext.connectInfo)
    {
        gMqttContext.connectInfo = uMalloc(sizeof(mqttConnectInfo_t));
    }

    if (NULL == gMqttContext.connectInfo)
    {
        logDebug(mqttMainLogName, "gMqttContext.connectInfo uMalloc error.");
        return NULL;
    }

    nmGetMacAddress(gMqttContext.connectInfo->clientId, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    mqttConfigServerAddrGet(gMqttContext.connectInfo->server, sizeof(gMqttContext.connectInfo->server));
    sprintf(gMqttContext.connectInfo->portStr, "%d", mqttConfigServerPortGet());
    mqttConfigServerUserGet(gMqttContext.connectInfo->user, sizeof(gMqttContext.connectInfo->user));
    mqttConfigServerPwdGet(gMqttContext.connectInfo->pwd, sizeof(gMqttContext.connectInfo->pwd));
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
    mqtt_set_read_buf_size(client,gMqttMsgBufLen);
    mqtt_set_write_buf_size(client,gMqttMsgBufLen);
    mqtt_set_clean_session(client, 1);
    if (interval <= 0)
    {
        interval = 60;
    }
    mqtt_set_reconnect_try_duration(client,MQTT_CLIENT_CONNECT_RETYR_TIME);
    mqtt_set_keep_alive_interval(client, interval);
    mqtt_set_reconnected_handler(client, mqttReconnectedCb);
    mqtt_set_tls(client,gEnableMqttTls);

    return client;
}

STATIC void mqttClientDestroy(mqtt_client_t *client)
{
    int32_t ret;
    
    ret = mqtt_disconnect(client);
    if (MQTT_SUCCESS_ERROR != ret)
    {
        logWarn(mqttMainLogName, "%s ret=%d disconnect fail !\n", __FUNCTION__, ret);
    }
    ret = mqtt_release(client);
    if (MQTT_SUCCESS_ERROR != ret)
    {
        logWarn(mqttMainLogName, "%s ret=%d release fail !\n", __FUNCTION__, ret);
    }
}

STATIC mqtt_client_t *mqttConnect(int32_t *returnCode)
{
    mqtt_client_t *client = NULL;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    client = mqttClientCreate();
    if (client)
    {
        ret = mqtt_connect(client);
        if (returnCode)
        {
            *returnCode = ret;
        }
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
        info = NULL;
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
            info = NULL;
            return OK;
        }
        pos++;
    }

    logWarn(mqttMainLogName, "%s filter=[%s] not exist !\n", __FUNCTION__);
    return OK;
}

#ifdef MQTT_WEB_TOPIC_ENABLE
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
#endif
STATIC void mqttClientInfoClean()
{
    if(gMqttContext.client)
    {
        mqttClientFanvilSipTopicUnsubcribe(gMqttContext.client);
        mqttClientFanvilUnsubcribe(gMqttContext.client);
        mqttClientExTopicSubcribeUninit();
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

    if (gMqttContext.informRetryTimerId)
    {
        uTimerDel(gMqttContext.informRetryTimerId);
        gMqttContext.informRetryTimerId = 0;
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

    gMqttContext.connectHostRetryTerm = 0;
    gMqttContext.ReconnectTimes = 0;

    mqttFanvilTopicFree();

    mqttMsgIdListUninit();

    gMqttContext.isRunning = 0;

}

STATIC status_t mqttTopicSendProcess(mqtt_client_t *client, mqttTopicInfo_t *info)
{
    mqtt_message_t msg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;
    
    logDebug(mqttMainLogName, "%s filter=[%s]!\n", __FUNCTION__, info->filter);
    memset(&msg, 0, sizeof(mqtt_message_t));
    msg.qos = info->qos;
    msg.payload = info->payload;
    ret = mqtt_publish(client, info->filter, &msg);    
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttMainLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }
    return OK;
}
#ifdef MQTT_WEB_TOPIC_ENABLE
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
#endif

STATIC status_t mqttClientAlarmReportProcess(mqtt_client_t *client, mqttAlarmReportInfo_t *alarmReportInfo)
{
    return mqttFanvilAlarmReportSend(client, alarmReportInfo);
}

STATIC status_t mqttClientAlarmResetProcess(mqtt_client_t *client, mqttAlarmReportInfo_t *alarmReportInfo)
{
    return mqttFanvilAlarmResetSend(client, alarmReportInfo);
}

STATIC status_t mqttClientTokenGetProcess(mqtt_client_t *client, mqttTokenGetInfo_t *tokenGetInfo)
{
    return mqttFanvilTokenGetSend(client, tokenGetInfo);
}

STATIC status_t mqttClientRinoInfoGetProcess(mqtt_client_t *client)
{
    return mqttFanvilRinoInfoGetSend(client);
}

STATIC status_t mqttClientCallLogProcess(mqtt_client_t *client, pfmCallLogInfo_t *callLogInfo)
{
    return mqttFanvilCallLogSend(client,callLogInfo);
}

STATIC status_t mqttClientChannelChangeProcess(mqtt_client_t *client, mqttChannelChangeInfo_t *info)
{
    return mqttFanvilChannelChangeSend(client,info);
}

STATIC status_t mqttClientBaseInfoChangeProcess(mqtt_client_t *client, mqttBaseInfoChangeInfo_t *info)
{
    return mqttFanvilBaseInfoChangeSend(client,info);
}

STATIC status_t mqttClientAlarmZoneChangeProcess(mqtt_client_t *client, mqttAlarmZoneModeInfo_t *info)
{
    return mqttFanvilAlarmZoneChangeSend(client,info);
}

STATIC status_t mqttClientFrpStatusChangeProcess(mqtt_client_t *client, mqttFrpInfo_t *frpInfo)
{
    return mqttFanvilFrpStatusChangeSend(client, frpInfo);
}

STATIC void mqttTaskCenter()
{
    mqttServerType_e serverType = mqttConfigServerTypeGet();
    mqttMsgInfo_t msg;
    mqtt_client_t *client = NULL;
    int32_t returnCode;

    logInfo(mqttMainLogName, "%s !\n", __FUNCTION__);
    
    if (!gMqttContext.msgQ)
    {
        gMqttContext.msgQ = msgQCreate(MQTT_MSG_NUM_MAX, sizeof(mqttMsgInfo_t), MSG_Q_FIFO);
    }
    mqttFanvilTopicInit();
    gMqttContext.isRunning = 1;

    mqttConnectRetry();

    while (TRUE)
    {
        memset(&msg, 0, sizeof(mqttMsgInfo_t));
        msgQReceive(gMqttContext.msgQ, (char *)&msg, sizeof(mqttMsgInfo_t), WAIT_FOREVER);
        logDebug(mqttMainLogName, "mqtt receive msg event=[%s]\n", mqttEventToString(msg.event));

        switch(msg.event)
        {
            case MQTT_EVENT_CONNECT:
                returnCode = -1;
                gMqttContext.client = mqttConnect(&returnCode);
                if (gMqttContext.client)
                {
                    logInfo(mqttMainLogName, "%s %d connected !\n", __FUNCTION__, __LINE__);
                    gMqttContext.connectEx = TRUE;
                    mqttSipRegChangeProcess(MQTT_SIP_REGISTER);
                    mqttFanvilConnect(FALSE);
                }
                else
                {
                    logInfo(mqttMainLogName, "%s %d connect fail returnCode=%d !\n", __FUNCTION__, __LINE__, returnCode);
                    if (MQTT_SERVER_FSDS == serverType  && (MQTT_BAD_USERNAME_OR_PASSWORD==returnCode
                            || MQTT_NOT_AUTHORIZED==returnCode))
                    {
                        if(gFcmsReconnectCb)
                        {
                            gFcmsReconnectCb();
                        }
                        continue;
                    }
                    gMqttContext.ReconnectTimes++;
                    if(MQTT_FV_FLS_RETYP_TIMES <= gMqttContext.ReconnectTimes)
                    {
                        gMqttContext.ReconnectTimes = 0;
                        gMqttContext.connectHostRetryTerm++;
                        gMqttContext.connectRetryTimerId = uTimerAddSec(mqttConnectRetry, NULL, MQTT_FV_DEV_RECONNECT_DURATION);
                    }
                    else
                    {
                        gMqttContext.connectRetryTimerId = uTimerAdd(mqttConnectRetry, NULL, MQTT_CONNECT_RETYR_TIME);
                    }
                }
                continue;
            case MQTT_EVENT_RECONNECTED:
                mqttFanvilConnect(TRUE);
                continue;
            case MQTT_EVENT_TOPIC_SEND:
                if (msg.u.topicInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttTopicSendProcess(gMqttContext.client, msg.u.topicInfo);
                    }
                    if (msg.u.topicInfo)
                    {
                        uFree(msg.u.topicInfo->payload);
                        msg.u.topicInfo->payload = NULL;
                    }
                    uFree(msg.u.topicInfo);
                    msg.u.topicInfo = NULL;
                }
                continue;
#ifdef MQTT_WEB_TOPIC_ENABLE
            case MQTT_EVENT_TOPIC_ADD:
                if (msg.u.topicInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttTopicAddProcess(gMqttContext.client, msg.u.topicInfo);
                    }
                    uFree(msg.u.topicInfo);
                    msg.u.topicInfo = NULL;
                }
                continue;
            case MQTT_EVENT_TOPIC_DEL:
                if (msg.u.topicInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttTopicDelProcess(gMqttContext.client, msg.u.topicInfo);
                    }
                    uFree(msg.u.topicInfo);
                    msg.u.topicInfo = NULL;
                }
                continue;
#endif
            case MQTT_EVENT_ALARM_STOP:
                imRingToneStopWithReason(IM_TONE_RING, CFM_RING_REASON_DEFAULT);
                gMqttContext.alarmRingStart = FALSE;
                continue;
            case MQTT_EVENT_ALARM_REPORT:
                if (msg.u.alarmReportInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttClientAlarmReportProcess(gMqttContext.client, msg.u.alarmReportInfo);
                    }
                    uFree(msg.u.alarmReportInfo);
                    msg.u.alarmReportInfo = NULL;
                }
                continue;
            case MQTT_EVENT_ALARM_RESET:
                if (msg.u.alarmReportInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttClientAlarmResetProcess(gMqttContext.client, msg.u.alarmReportInfo);
                    }
                    uFree(msg.u.alarmReportInfo);
                    msg.u.alarmReportInfo = NULL;
                }
                continue;
            case MQTT_EVENT_EXIT:
                mqttClientInfoClean();
                gMqttContext.connectEx = FALSE;
                logInfo(mqttMainLogName, "mqtt will exit\n");
                return;
            case MQTT_EVENT_RECONNECT_FAIL:
                if(MQTT_BAD_USERNAME_OR_PASSWORD == msg.u.reconnectFailInfo
                    || MQTT_NOT_AUTHORIZED == msg.u.reconnectFailInfo)
                {
                    if(gFcmsReconnectCb)
                    {
                        gFcmsReconnectCb();
                    }
                    logInfo(mqttMainLogName, "mqtt reconnet fail\n");
                }
                continue;
            case MQTT_EVENT_TOKEN_GET:
                if (msg.u.tokenGetInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttClientTokenGetProcess(gMqttContext.client, msg.u.tokenGetInfo);
                    }
                    uFree(msg.u.tokenGetInfo);
                    msg.u.tokenGetInfo = NULL;
                }
                continue;
            case MQTT_EVENT_RINO_INFO_GET:
                if (gMqttContext.client)
                {
                    mqttClientRinoInfoGetProcess(gMqttContext.client);
                }
                continue;
            case MQTT_EVENT_CALL_LOG:
                if (msg.u.callLogInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttClientCallLogProcess(gMqttContext.client,msg.u.callLogInfo);
                    }
                    uFree(msg.u.callLogInfo);
                    msg.u.callLogInfo = NULL;
                }
                continue;
            case MQTT_EVENT_CHANNEL_CHANGR:
                if (msg.u.changeInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttClientChannelChangeProcess(gMqttContext.client,msg.u.changeInfo);
                    }
                    uFree(msg.u.changeInfo);
                    msg.u.changeInfo = NULL;
                }
                continue;
            case MQTT_EVENT_BASE_INFO_CHANGE:
                if (msg.u.baseInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttClientBaseInfoChangeProcess(gMqttContext.client,msg.u.baseInfo);
                    }
                    uFree(msg.u.baseInfo);
                    msg.u.baseInfo = NULL;
                }
                continue;
            case MQTT_EVENT_ZONE_MODE_CHANGE:
                if (msg.u.modeInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttClientAlarmZoneChangeProcess(gMqttContext.client,msg.u.modeInfo);
                    }
                    uFree(msg.u.modeInfo);
                    msg.u.modeInfo = NULL;
                }
                continue;
            case MQTT_EVENT_FRP_STATUS_CHANGE:
                if (msg.u.frpInfo)
                {
                    if (gMqttContext.client)
                    {
                        mqttClientFrpStatusChangeProcess(gMqttContext.client, msg.u.frpInfo);
                    }
                    
                    uFree(msg.u.frpInfo);
                    msg.u.frpInfo = NULL;
                }
                continue;
            default:
                logError(mqttMainLogName, "event error \n");
                continue;
        }
    }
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

    if(MQTT_FV_FLS_RETYP_TIMES <= gMqttContext.connectHostRetryTerm)
    {
        if(gFcmsReconnectCb)
        {
            gFcmsReconnectCb();
        }
        return OK;
    }

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_CONNECT;   

    return mqttMsgSend(&msg);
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
        uFree(msg.u.topicInfo);
        msg.u.topicInfo = NULL;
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
        uFree(msg.u.topicInfo);
        msg.u.topicInfo = NULL;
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
        return ERROR;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_TOPIC_SEND;  
    msg.u.topicInfo = (mqttTopicInfo_t *)uMalloc(sizeof(mqttTopicInfo_t));
    if (!msg.u.topicInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }

    msg.u.topicInfo->qos = qos;
    uStrSafeCopy(msg.u.topicInfo->filter, sizeof(msg.u.topicInfo->filter), topicFilter);
    msg.u.topicInfo->payload = uStrGetCopy(payload);
    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.topicInfo->payload);
        msg.u.topicInfo->payload = NULL;
        uFree(msg.u.topicInfo);
        msg.u.topicInfo = NULL;
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

STATIC status_t mqttSubMsgExtractPayloadInfo(void* msg_handler, char **topic, size_t *size, void **data) {
    status_t ret = ERROR;
    message_data_t* msg = (message_data_t*)msg_handler;
    
    // 检查输入参数合法性：msg_handler、内部message、payload必须有效；
    // 输出参数size和data本身不能为NULL（否则无法传递结果）
    if (msg && msg->message && msg->message->payload && msg->message->payloadlen > 0 
        && size && data && topic) {
        
        // 给外部的size指针赋值（传递payload长度）
        *size = msg->message->payloadlen;
        // 给外部的data指针赋值（传递payload地址，通过*data修改外部一级指针）
        *data = msg->message->payload;

        *topic = msg->topic_name;
        
        ret = OK;
    }
    return ret;
}

STATIC mqttTopicInfoEx_t *mqttSubscribeListGetEle(char *filter)
{
    mqttTopicInfoEx_t *info = NULL;
    int32_t pos = 0;

    if (!gMqttContext.subscribeListEx)
    {
        logInfo(mqttMainLogName, "%s subscribeList NULL !\n", __FUNCTION__);
        return NULL;
    }
    
    while (!uListEol(gMqttContext.subscribeListEx, pos))
    {
        info = uListGet(gMqttContext.subscribeListEx, pos);
        if (info && strcmp(filter, info->topic)==0)
        {
            return info;
        }
        pos++;
    }

    return info;
}

STATIC status_t mqttTopicMsgDispatch(void* client, message_data_t* msg)
{
    char *topic = NULL;
    size_t size = 0;
    char *data = NULL;
    mqttTopicInfoEx_t *info = NULL;
    mqttSubMsgExtractPayloadInfo(msg, &topic, &size, &data);
    info = mqttSubscribeListGetEle(topic);
    if (info){ 
        info->cb(topic, size, data);
    }
    return OK;
}

status_t mqttClientTopicSubscribe(const char * topic, int32_t qos, mqttClientTopicMessageCb cb){
    mqttTopicInfoEx_t *info = NULL;
    if (!topic)  return ERROR;
    if (!gMqttContext.subscribeListEx)
    {
        gMqttContext.subscribeListEx = uListInit(FALSE);
    }
    if (!mqttSubscribeListGetEle(topic)){

        info = uMalloc(sizeof(mqttTopicInfoEx_t));
        if (!info)
        {
            logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
            return ERROR;
        }

        info->qos = qos;
        uStrSafeCopy(info->topic, MQTT_TOPIC_SIZE, topic);
        info->cb = cb;
        uListAppend(gMqttContext.subscribeListEx, (addr_t)info);
    }
    //加入到list中
    if (gMqttContext.client!=NULL && gMqttContext.connectEx){
        //直接添加
        mqtt_subscribe(gMqttContext.client, topic, qos, mqttTopicMsgDispatch);
    }
    return OK;
}

status_t mqttTopicUnSubscribe(const char * filter){

    int32_t pos = 0;
    mqttTopicInfoEx_t *info = NULL;
    
    if (!gMqttContext.subscribeListEx)
    {
        logInfo(mqttMainLogName, "%s subscribeList NULL !\n", __FUNCTION__);
        return OK;
    }

    while (!uListEol(gMqttContext.subscribeListEx, pos))
    {
        info = uListGet(gMqttContext.subscribeListEx, pos);
        if (info && strcmp(filter, info->topic)==0)
        {
            uListRemove(gMqttContext.subscribeListEx, pos);
            uFree(info);
            info = NULL;
            break;
        }
        pos++;
    }

    logWarn(mqttMainLogName, "%s filter=[%s] not exist !\n", __FUNCTION__);
    if (gMqttContext.client!=NULL && gMqttContext.connectEx){
        //直接添加
        mqtt_unsubscribe(gMqttContext.client, filter);
    }
    return OK;

}

STATIC void mqttClientExTopicSubcribeInit(){
    int32_t pos = 0;
    mqttTopicInfoEx_t *info = NULL;

    if (!gMqttContext.subscribeListEx)
    {
        logInfo(mqttMainLogName, "%s subscribeList NULL !\n", __FUNCTION__);
        return ;
    }
    while (!uListEol(gMqttContext.subscribeListEx, pos))
    {
        info = uListGet(gMqttContext.subscribeListEx, pos);
        if (info){
            mqtt_subscribe(gMqttContext.client, info->topic, info->qos, mqttTopicMsgDispatch); 
        }
        pos++;
    }       
}

STATIC void mqttClientExTopicSubcribeUninit(){
    int32_t pos = 0;
    mqttTopicInfoEx_t *info = NULL;

    if (!gMqttContext.subscribeListEx)
    {
        logInfo(mqttMainLogName, "%s subscribeList NULL !\n", __FUNCTION__);
        return OK;
    }
    
    while (!uListEol(gMqttContext.subscribeListEx, pos))
    {
        info = uListGet(gMqttContext.subscribeListEx, pos);
        if (info){
            mqtt_unsubscribe(gMqttContext.client, info->topic); 
            info = uListRemove(gMqttContext.subscribeListEx, pos);
            uFree(info);
            info = NULL;
        }
    }       
}

/*
status_t mqttTopicSubscribe(const char * topic, int32_t qos, mqttClientTopicMessageCb cb){
    int32_t ret = 0; 
    if (!topic || !cb || !gMqttContext.client) {printf("%s:%d gMqttContext.client:%p\n",__FUNCTION__, __LINE__,gMqttContext.client); return ERROR;}
    if (qos > QOS2 || qos < QOS0)
        qos = QOS1;
    // 虽然上面进行了判读，但异步调用，存在风险。假设mqtt生命周期一直存在，则不会出现问题
    ret = mqtt_subscribe(gMqttContext.client, topic, qos, cb); 
    if (ret){
        return ERROR;
    }
    return OK;
}*/

status_t mqttClientAlarmReportSend(mqttAlarmReportInfo_t *alarmReportInfo)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_ALARM_REPORT;
    msg.u.alarmReportInfo = (mqttAlarmReportInfo_t *)uMalloc(sizeof(mqttAlarmReportInfo_t));
    if (!msg.u.alarmReportInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    memcpy(msg.u.alarmReportInfo, alarmReportInfo, sizeof(mqttAlarmReportInfo_t));

    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.alarmReportInfo);
        msg.u.alarmReportInfo = NULL;
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t mqttClientAlarmResetSend(mqttAlarmReportInfo_t *alarmReportInfo)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_ALARM_RESET;
    msg.u.alarmReportInfo = (mqttAlarmReportInfo_t *)uMalloc(sizeof(mqttAlarmReportInfo_t));
    if (!msg.u.alarmReportInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    memcpy(msg.u.alarmReportInfo, alarmReportInfo, sizeof(mqttAlarmReportInfo_t));

    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.alarmReportInfo);
        msg.u.alarmReportInfo = NULL;
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t mqttClientTokenGetSend(mqttTokenGetInfo_t *tokenGetInfo)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_TOKEN_GET;
    msg.u.tokenGetInfo = (mqttTokenGetInfo_t *)uMalloc(sizeof(mqttTokenGetInfo_t));
    if (!msg.u.tokenGetInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    memcpy(msg.u.tokenGetInfo, tokenGetInfo, sizeof(mqttTokenGetInfo_t));

    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.tokenGetInfo);
        msg.u.tokenGetInfo = NULL;
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t mqttClientRinoInfoGetSend()
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_RINO_INFO_GET;
    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t mqttCalllogSend(pfmCallLogInfo_t *callLog)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_CALL_LOG;
    msg.u.callLogInfo = (pfmCallLogInfo_t *)uMalloc(sizeof(pfmCallLogInfo_t));
    if (!msg.u.callLogInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    memcpy(msg.u.callLogInfo, callLog, sizeof(pfmCallLogInfo_t));

    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.callLogInfo);
        msg.u.callLogInfo = NULL;
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t mqttClientChannelChangeSend(char *app, char *channelName)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_CHANNEL_CHANGR;
    msg.u.changeInfo = (mqttChannelChangeInfo_t *)uMalloc(sizeof(mqttChannelChangeInfo_t));
    if (!msg.u.changeInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    uStrSafeCopy(msg.u.changeInfo->appId,sizeof(msg.u.changeInfo->appId),app);
    uStrSafeCopy(msg.u.changeInfo->channelName,sizeof(msg.u.changeInfo->channelName),channelName);
    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.changeInfo);
        msg.u.changeInfo = NULL;
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t mqttClientBaseInfoChangeSend(mqttBaseInfoChangeInfo_t *baseInfo)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    if(NULL == baseInfo)
    {
        logError(mqttMainLogName, "%s baseInfo is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_BASE_INFO_CHANGE;
    msg.u.baseInfo = (mqttBaseInfoChangeInfo_t *)uMalloc(sizeof(mqttBaseInfoChangeInfo_t));
    if (!msg.u.baseInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    memcpy(msg.u.baseInfo,baseInfo,sizeof(mqttBaseInfoChangeInfo_t));
    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.baseInfo);
        msg.u.baseInfo = NULL;
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t mqttClientAlarmZoneChangeSend(int32_t mode)
{
    mqttMsgInfo_t msg;
    int32_t ret;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    if(IM_ALARM_MODE_NONE == mode)
    {
        logError(mqttMainLogName, "%s mode is error[%d]!\n", __FUNCTION__,mode);
        return ERROR;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_ZONE_MODE_CHANGE;
    msg.u.modeInfo= (mqttAlarmZoneModeInfo_t *)uMalloc(sizeof(mqttAlarmZoneModeInfo_t));
    if (!msg.u.modeInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    msg.u.modeInfo->mode = mode;
    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.modeInfo);
        msg.u.modeInfo = NULL;
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

STATIC int32_t mqttClientFrpEvnetInfoSend(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    mqttMsgInfo_t msg;
    int32_t ret;
    int mode = -1;
    mqttFrpInfo_t *info = NULL;
    

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    if(NULL == eventParam)
    {
        logError(mqttMainLogName, "%s eventParam is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    info = (mqttFrpInfo_t *)eventParam;
    if (NULL == info)
    {
        return ERROR;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_FRP_STATUS_CHANGE;
    msg.u.frpInfo = (mqttFrpInfo_t *)uMalloc(sizeof(mqttFrpInfo_t));
    if (!msg.u.frpInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    
    msg.u.frpInfo->mode = info->mode;
    uStrSafeCopy(msg.u.frpInfo->subdomain, sizeof(msg.u.frpInfo->subdomain), info->subdomain);
    
    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.frpInfo);
        msg.u.frpInfo = NULL;
        logError(mqttMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    
    return OK;
}

STATIC int32_t mqttClientBaseInfoEventProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    mqttMsgInfo_t msg;
    int32_t ret;
    mqttBaseInfoChangeInfo_t *baseInfo = NULL;

    if (!gMqttContext.isRunning)
    {
        return OK;
    }

    if(NULL == eventParam)
    {
        logError(mqttMainLogName, "%s eventParam is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    baseInfo = (mqttBaseInfoChangeInfo_t *)eventParam;
    if(NULL == baseInfo)
    {
        logError(mqttMainLogName, "%s baseInfo is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(mqttMsgInfo_t));
    msg.event = MQTT_EVENT_BASE_INFO_CHANGE;
    msg.u.baseInfo = (mqttBaseInfoChangeInfo_t *)uMalloc(sizeof(mqttBaseInfoChangeInfo_t));
    if (!msg.u.baseInfo)
    {
        logError(mqttMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    memcpy(msg.u.baseInfo,baseInfo,sizeof(mqttBaseInfoChangeInfo_t));
    ret = mqttMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.baseInfo);
        msg.u.baseInfo = NULL;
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

    mqttMsgIdListInit();
    if(sysInfoGetFaceSupport())
    {
        mqttMsgSizeSet(MQTT_SUPPORT_FACE_BUFFER_SIZE);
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
        if (count >= 1000)
        {
            logWarn(mqttMainLogName, "mqtt exit Abnormal !\n");
            break;
        }
        usleep(10*1000);
    }

    return OK;
}

void mqttClientReset()
{
    logInfo(mqttMainLogName, "%s !\n", __FUNCTION__);

    // if (gMqttContext.isRunning)
    // {
    //     mqttStop();
    // }

    // if (mqttConfigEnableGet())
    // {
        mqttStart();
    // }

    return ;
}

status_t mqttClientPwdSet(char *password)
{
    if (!gMqttContext.isRunning)
    {
        logInfo(mqttMainLogName, "%s mqtt not run\n", __FUNCTION__);
        return OK;
    }

    if(NULL == gMqttContext.connectInfo || NULL == gMqttContext.client || NULL == password)
    {
        logWarn(mqttMainLogName, "%s params error\n", __FUNCTION__);
        return ERROR;
    }
    uStrSafeCopy(gMqttContext.connectInfo->pwd,sizeof(gMqttContext.connectInfo->pwd),password);
    mqtt_set_password(gMqttContext.client,gMqttContext.connectInfo->pwd);
    return OK;
}

void mqttInformStart(int32_t eventCode)
{
    if(!gMqttContext.client)
    {
        logWarn(mqttMainLogName, "%s mqttClient error! inform type [%d]\n", __FUNCTION__, eventCode);
        mqttInformStop();
        return;
    }
    mqttClientFanvilInform(gMqttContext.client, eventCode);
    mqttInformStop();
    gMqttContext.informRetryTimerId = uTimerAdd(mqttInformStart,eventCode,MQTT_INFORM_RETYR_TIME);
    return;
}

void mqttInformStop()
{
    if (gMqttContext.informRetryTimerId)
    {
        uTimerDel(gMqttContext.informRetryTimerId);
        gMqttContext.informRetryTimerId = 0;
    }
    return;
}

status_t mqttFanvilConnect(bool_t isReconnect)
{
    bool_t isBootStrap = TRUE;

    logInfo(mqttMainLogName, "%s reconnect %d !\n", __FUNCTION__, isReconnect);

    mqttInformStop();

    if (isReconnect)
    {
        gMqttContext.informRetryTimerId = uTimerAdd(mqttInformStart,MQTT_INFORM_RECONNECT,MQTT_INFORM_RETYR_TIME);
        mqttClientFanvilInform(gMqttContext.client, MQTT_INFORM_RECONNECT);
    }
    else
    {
        mqttClientFanvilSubcribe(gMqttContext.client);
        mqttClientExTopicSubcribeInit();
        isBootStrap = mqttConfigIsBootStrapGet();
        if (isBootStrap)
        {
            gMqttContext.informRetryTimerId = uTimerAdd(mqttInformStart,MQTT_INFORM_RESET,MQTT_INFORM_RETYR_TIME);
            mqttClientFanvilInform(gMqttContext.client, MQTT_INFORM_RESET);
            mqttConfigIsBootStrapSet(0);
            ncExecute("rpc.config.save()");
        }
        else
        {
            gMqttContext.informRetryTimerId = uTimerAdd(mqttInformStart,MQTT_INFORM_REBOOT,MQTT_INFORM_RETYR_TIME);
            mqttClientFanvilInform(gMqttContext.client, MQTT_INFORM_REBOOT);
        }
    }
}

client_state_t mqttClientStateGet()
{
    if (gMqttContext.client)
    {
        return gMqttContext.client->mqtt_client_state;
    }
    return CLIENT_STATE_INVALID;
}

mqttSipRegisterType_e mqttSipLinkCheck()
{
    mqttSipRegisterType_e ret = MQTT_SIP_NO_REGISTER;
    if(MQTT_SIP_REGISTER == mqttSipRegGet() && MQTT_SIP_REGISTER == fvRinoLinkSipRegGet())
    {
        ret = SIP_REGISTER_SUCCESS;
    }
    else if(MQTT_SIP_NO_REGISTER == mqttSipRegGet() && MQTT_SIP_NO_REGISTER == fvRinoLinkSipRegGet())
    {
        ret = SIP_REGISTER_ERROR_404;
    }
    else
    {
        if(MQTT_SIP_NO_REGISTER == mqttSipRegGet())
        {
            ret = SIP_REGISTER_ERROR_403;
        }
        else if(MQTT_SIP_NO_REGISTER == fvRinoLinkSipRegGet())
        {
            ret = SIP_REGISTER_ERROR_408;
        }
    }
    return ret;
}

status_t mqttSipMessageSend(char *data, lbSipHeader_t *sipHeader)
{
    if(NULL == data || NULL == sipHeader)
    {
        logError(mqttMainLogName, "[%s]params error.",__FUNCTION__);
        return ERROR;
    }

    if(0 == strlen(data))
    {
        return OK;
    }

    if (gMqttContext.client)
    {
        if(0 == strncmp(data,"INVITE",strlen("INVITE")))
        {
            if(FALSE == fvRinoLinkCallChannelHaveCheck(sipHeader->to))
            {
                fvRinoLinkChannelUseUnbound(sipHeader->to);
            }
        }
        else if(0 == strncmp(data,"SIP/2.0 1",strlen("SIP/2.0 1")))
        {
            if(FALSE == fvRinoLinkChannelHaveCheck(sipHeader->to))
            {
                fvRinoLinkChannelUseUnbound(sipHeader->to);
            }
        }
        mqttFanvilSipUpSend(gMqttContext.client, data,sipHeader,fvRinoLinkChannelNameGet(sipHeader->to));
    }
    return OK;
}

STATIC int32_t mqttClientCallLogAddCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    pfmCallLogInfo_t *callLogInfo = (pfmCallLogInfo_t *)eventParam;
    if(0 >= callLogInfo->id)
    {
        logError(mqttMainLogName, "[%s] id error = [%d]!\n",__FUNCTION__,callLogInfo->id);
        return ERROR;
    }
    if(CALLLOG_OUT != callLogInfo->type)
    {
        return OK;
    }
	logDebug(mqttMainLogName, "[%s] id = [%d]!\n",__FUNCTION__,callLogInfo->id);
    mqttCalllogSend(callLogInfo);
    return OK;
}

int32_t mqttSetEgsCbRegister(mqttCbRegistry_t *mqttCbRegistry)
{
    if (NULL == mqttCbRegistry)
    {
        logWarn(mqttMainLogName, "%s: param error \n", __FUNCTION__);
        return ERROR;
    }

    memcpy(&gMqttSetEgsCb, mqttCbRegistry, sizeof(mqttCbRegistry_t));
    return OK;
}

status_t mqttGetEgsProfileIdByRefId(char* refId)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsProfileGetIDByRefId)
    {
        ret = gMqttSetEgsCb.onEgsProfileGetIDByRefId(refId);
    }
    return ret;
}

status_t mqttDelEgsProfileById(int32_t id)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsProfileInfoDelById)
    {
        ret = gMqttSetEgsCb.onEgsProfileInfoDelById(id);
    }
    return ret;
}

status_t mqttSetEgsProfileById(egsProfileInfo_t *info, int32_t id)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsProfileInfoSetById)
    {
        ret = gMqttSetEgsCb.onEgsProfileInfoSetById(info, id);
    }
    return ret;
}

status_t mqttAddEgsProfile(egsProfileInfo_t *info)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsProfileInfoAdd)
    {
        ret = gMqttSetEgsCb.onEgsProfileInfoAdd(info);
    }
    return ret;
}

status_t mqttGetEgsSummaryIdByRefId(char* refId)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsSummaryGetIDByRefId)
    {
        ret = gMqttSetEgsCb.onEgsSummaryGetIDByRefId(refId);
    }
    return ret;
}

status_t mqttSetEgsSummaryById(egsSummaryInfo_t *info, int32_t id)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsSummaryInfoSetById)
    {
        ret = gMqttSetEgsCb.onEgsSummaryInfoSetById(info, id);
    }
    return ret;
}

status_t mqttDelEgsSummaryById(int32_t id)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsSummaryInfoDelById)
    {
        ret = gMqttSetEgsCb.onEgsSummaryInfoDelById(id);
    }
    return ret;
}

status_t mqttAddEgsSummary(egsSummaryInfo_t *info)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsSummaryInfoAdd)
    {
        ret = gMqttSetEgsCb.onEgsSummaryInfoAdd(info);
    }
    return ret;
}

status_t mqttDelEgsSummaryWithConditions(deleteCondition_t info)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsSummaryInfoDelWithConditions)
    {
        ret = gMqttSetEgsCb.onEgsSummaryInfoDelWithConditions(info);
    }
    return ret;
}

status_t mqttGetEgsBluetoothById(char *bluetoothUsrId, egsSummaryInfo_t *cardInfo, int32_t exceptId)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsBluetoothInfoGetById)
    {
        ret = gMqttSetEgsCb.onEgsBluetoothInfoGetById(bluetoothUsrId, cardInfo, exceptId);
    }
    return ret;
}

status_t mqttRemoveEgsFacePic(int32_t id)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsFacePicRemove)
    {
        ret = gMqttSetEgsCb.onEgsFacePicRemove(id);
    }
    return ret;
}

status_t mqttSaveEgsFacePic(char *faceData,int32_t faceDataLen,char *picturePath)
{
    status_t ret = ERROR;

    if (gMqttSetEgsCb.onEgsFacePictureSave)
    {
        ret = gMqttSetEgsCb.onEgsFacePictureSave(faceData,faceDataLen,picturePath);
    }
    return ret;
}

status_t mqttClientMoudleInit()
{
    lbMqttCB_t cbs = {0};

    mqttConfigInit();
    cbs.mqttLinkCheck = mqttSipLinkCheck;
    cbs.mqttSend = mqttSipMessageSend;
    lbMqttCallBackRegister(&cbs);
    uEventCare(PFM_EVENT_NEW_CALL_LOG, (EVENTPROCESS)mqttClientCallLogAddCb, NULL);
    logInfo(mqttMainLogName, "mqtt init finished.");
    uEventCare("MQTT_CLINET_BASE_INFO_EVENT", (EVENTPROCESS)mqttClientBaseInfoEventProcess, NULL);
    uEventCare("FRP_CLINET_BASE_INFO_EVENT", (EVENTPROCESS)mqttClientFrpEvnetInfoSend, NULL);

    return OK;
}

status_t mqttClientMoudleUninit()
{
    mqttStop();
    mqttConfigUnInit();
    uEventClear(PFM_EVENT_NEW_CALL_LOG, (EVENTPROCESS)mqttClientCallLogAddCb, NULL);
    logInfo(mqttMainLogName, "mqtt uninit finished.");
    return OK;
}

