/**
 * @file mqttFanvil.c
 *
 * @brief mqtt 方位消息处理
 *
 * @author ying.chen 2023-3-13
 */

#include "mqttConfig.h"
#include "mqttApi.h"
#include "mqttMain.h"
#include "mqttclient.h"
#include "mqttApi.h"
#include "mqttFanvil.h"
#include "uEvent.h"
#include "logApi.h"
#include "nmApi.h"
#include "vcoreReboot.h"
#include "storageReset.h"
#include "uDigest.h"
#include "otaApi.h"
#include "diagnosticsApi.h"
#include "pfmSms.h"
#include "uString.h"
#include "configItemDefine.h"
#include "vSotConfigItem.h"
#include "pfmContact.h"
#include "uMem.h"
#include "lb.h"
#include "nc.h"
#include "securityApi.h"
#include "sysInfoApi.h"

#define MQTT_IPCAMERA_LIST_NAME     "Monitor"

typedef enum 
{
    MQTT_DEVICE_MANAGE_TYPE_ADD = 0,
    MQTT_DEVICE_MANAGE_TYPE_MODIFY,
    MQTT_DEVICE_MANAGE_TYPE_DELETE,
}mqttDeviceMangeType_e;

STATIC int32_t gMqttFanvilHaveSub = 0;
#define FV_FILE_TYPE_NC "nc"

STATIC char *mqttFanvilLogName = "mqtt.fv";
STATIC mqttFanvilTopicInfo_t *gFvTopicInfo = NULL;
STATIC char mqttOutputDeviceValue[64] = {0};

STATIC bool_t gIpcamreaListEnable = FALSE;

STATIC alarmHandleResetCb gAlarmHandleResetCb = NULL;
STATIC tamperHandleResetCb gTamperHandleResetCb = NULL;
STATIC inputalarmHandleResetCb gInputAlarmHandleResetCb = NULL;
STATIC frpStatusHandleCb gfrpHandleStatusCb = NULL;
STATIC mqttOutputStatusGetCb gMqttOutputStatusGetCb = NULL;

status_t mqttFanvilIpcameraListEnableSet(bool_t flag)
{
    gIpcamreaListEnable = flag;
    return OK;
}

status_t alarmHandleResetCbRegister(alarmHandleResetCb cb)
{
    gAlarmHandleResetCb = cb;
    return OK;
}


status_t inputAlarmHandleResetCbRegister(inputalarmHandleResetCb cb)
{
    gInputAlarmHandleResetCb = cb;
    return OK;
}
status_t tamperHandleResetCbRegister(tamperHandleResetCb cb)
{
    gTamperHandleResetCb = cb;
    return OK;
}

status_t frpStatusCbRegister(frpStatusHandleCb cb)
{
    gfrpHandleStatusCb = cb;
    return OK;
}

status_t mqttOutputStatusGetCbRegister(mqttOutputStatusGetCb cb)
{
    gMqttOutputStatusGetCb = cb;
    return OK;
}

int32_t mqttOutputStatusGet(int32_t relayNo)
{
    if (gMqttOutputStatusGetCb)
    {
        return gMqttOutputStatusGetCb(relayNo);
    }
    return 0;
}

STATIC status_t mqttFanvilSetLogLevel(char *logLevel)
{
    if(0 == strcasecmp(logLevel, "Debug"))
    {
        ncSetValue("cfg.devlog.Level", "DEBUG");
    }
    else if(0 == strcasecmp(logLevel, "Warning"))
    {
        ncSetValue("cfg.devlog.Level", "WARN");
    }
    else if(0 == strcasecmp(logLevel, "Error"))
    {
        ncSetValue("cfg.devlog.Level", "ERROR");
    }
    else if(0 == strcasecmp(logLevel, "Info"))
    {
        ncSetValue("cfg.devlog.Level", "INFO");
    }
    else
    {
        logError(mqttFanvilLogName, "log level=%s error", logLevel);
        return ERROR;
    }

    return OK;
}

STATIC status_t mqttFanvilClientMsgSend(char *topic, char *msgInfo,mqtt_qos_t qos,mqttFvMsgType_e msgType)
{
    int32_t res = 0;
    if (msgInfo)
    {
        res = mqttTopicSend(qos, topic, msgInfo);
        uFree(msgInfo);
        msgInfo = NULL;
        return OK;
    }
    else
    {
        logError(mqttFanvilLogName, "%s msgType = %d ack creat error !\n", __FUNCTION__, msgType);
        return ERROR;
    }
}

STATIC status_t egsMqttEventDoorCtrlProcess(mqttEventDoorCtrlInfo_t *doorCtrlInfo)
{
    egsRelayOpenInfo_t openInfo;
    int32_t i = 0;
    int32_t total = 0;
    int32_t doorNum = 0;

    if (!doorCtrlInfo)
    {
        logWarn(mqttFanvilLogName, "%s param error !", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFanvilLogName, "%s !", __FUNCTION__);

    total = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    total = MIN(total, doorCtrlInfo->ctrlInfo.num);

    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
    openInfo.type = RELAY_OPEN_TYPE_MQTT;
    uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, doorCtrlInfo->ctrlInfo.user);
    uStrSafeCopy(openInfo.ownerId, EGS_NUMBER_MAX_LEN, doorCtrlInfo->ctrlInfo.user);
    while (i < total)
    {
        doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    
        if (doorCtrlInfo->ctrlInfo.index[i] > 0 && doorCtrlInfo->ctrlInfo.index[i] <= doorNum)
        {
            openInfo.relayIndex = doorCtrlInfo->ctrlInfo.index[i]-1;
            if (MQTT_DOOR_OPEN == doorCtrlInfo->ctrlInfo.action[i])
            {
                uEventRaise("EGS_EVENT_RELAY_OPEN_REPORT", &openInfo, sizeof(egsRelayOpenInfo_t));
            }
            else if(MQTT_DOOR_OPEN_ALWAYS == doorCtrlInfo->ctrlInfo.action[i])
            {
                openInfo.isAlways = TRUE;
                uEventRaise("EGS_EVENT_RELAY_OPEN_REPORT", &openInfo, sizeof(egsRelayOpenInfo_t));
            }
            else if(MQTT_DOOR_CLOSE == doorCtrlInfo->ctrlInfo.action[i])
            {
                uEventRaise("EGS_EVENT_RELAY_CLOSE_REPORT", &openInfo, sizeof(egsRelayOpenInfo_t));
            }
            else
            {
                logInfo(mqttFanvilLogName, "%s door action error, action = [%d]!\n", __FUNCTION__, doorCtrlInfo->ctrlInfo.action[i]);
            }
            doorCtrlInfo->resultInfo.result[i] = MQTT_RESULT_SUCCESS;
        }
        else
        {
            doorCtrlInfo->resultInfo.result[i] = MQTT_RESULT_FAIL;
        }
        i++;
    }
    return OK;
}

STATIC status_t mqttFanvilRelayFilter(mqttFvMsgInfo_t *msgInfo)
{
    int32_t i = 0;
    int32_t j = 0;
    int32_t outputNums = sysInfoGetOutputNums();
    status_t ret = ERROR;
    int32_t relayNo = 0;

    if (NULL == msgInfo)
    {
        return ERROR;
    }

    for (i = 0; i < msgInfo->u.relayInfo.num; i++)
    {
        relayNo = msgInfo->u.relayInfo.index[i];

        if (relayNo <= 0 || relayNo > outputNums)
        {
            continue;
        }

        if (j != i)
        {
            msgInfo->u.relayInfo.index[j] = msgInfo->u.relayInfo.index[i];
            msgInfo->u.relayInfo.action[j] = msgInfo->u.relayInfo.action[i];
        }
        j++;
        ret = OK;
    }

    msgInfo->u.relayInfo.num = j;
    msgInfo->ret = ret;
    return ret;
}

STATIC void mqttFanvilRelaySetExecute(mqttFvMsgInfo_t *msgInfo)
{
    int32_t i = 0;
    imSmartHomeRelayInfo_t relayInfo;

    for (i = 0; i < msgInfo->u.relayInfo.num; i++)
    {
        memset(&relayInfo, 0, sizeof(relayInfo));
        relayInfo.relayNo = msgInfo->u.relayInfo.index[i];
        relayInfo.action = msgInfo->u.relayInfo.action[i];
        uEventRaise(IM_EVENT_SMART_HOME_RELAY_TRIGGER, (int32_t *)&relayInfo, sizeof(relayInfo));
    }
}

STATIC status_t mqttFanvilCmdReqProcess(void* client, message_data_t* msg)
{
    mqttFvMsgInfo_t msgInfo;
    char *ackMsg = NULL;
    char *msgUp = NULL;
    int32_t ret;

    if (!msg || !msg->message || !msg->message->payload)
    {
        logError(mqttFanvilLogName, "%s msg error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msgInfo, 0, sizeof(mqttFvMsgInfo_t));
    msgInfo.ret = OK;
    ret = fvCmdMsgParse(msg->message->payload, msg->message->payloadlen, &msgInfo);
    if (ret == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s msg parse fail !\n", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFanvilLogName, "[%s] cmdType=[%s] msgId=[%s] \n",__FUNCTION__,fvMsgTypeStrGet(msgInfo.type),msgInfo.msgId);

    if (MQTT_FV_MSG_TYPE_DOOR_ACTION == msgInfo.type)
    {
        mqttEventDoorCtrlInfo_t eventInfo;

        memset(&eventInfo, 0, sizeof(mqttEventDoorCtrlInfo_t));
        memcpy(&eventInfo.ctrlInfo, &msgInfo.u.doorCtrlInfo, sizeof(mqttDoorCtrlInfo_t));
        egsMqttEventDoorCtrlProcess(&eventInfo);
        ackMsg = fvDoorActionAckMsgCreate(&msgInfo, &eventInfo.resultInfo);

        return mqttFanvilClientMsgSend(gFvTopicInfo->cmdAck, ackMsg,QOS1,msgInfo.type);
    }
    else if (MQTT_FV_MSG_TYPE_REBOOT == msgInfo.type)
    {
        logInfo(mqttFanvilLogName, "%s reboot !\n", __FUNCTION__);
        ackMsg = fvCommonAckCreate(&msgInfo);
        if(ERROR == mqttFanvilClientMsgSend(gFvTopicInfo->cmdAck, ackMsg,QOS1,msgInfo.type))
        {
            return ERROR;
        }

        ret = vcoreReboot(VCORE_REBOOT_SYS);
        if (VCORE_REBOOT_ERR_NONE != ret)
        {
            logError(mqttFanvilLogName, "%s reboot faile ! ret=%d\n", __FUNCTION__, ret);
            return ERROR;
        }
    }
    else if (MQTT_FV_MSG_TYPE_RESET == msgInfo.type)
    {
        logInfo(mqttFanvilLogName, "%s reset !\n", __FUNCTION__);
        ackMsg = fvCommonAckCreate(&msgInfo);
        if(ERROR == mqttFanvilClientMsgSend(gFvTopicInfo->cmdAck, ackMsg,QOS1,msgInfo.type))
        {
            return ERROR;
        }

        storageReset(STORAGE_RESET_ALL);
        ret = vcoreReboot(VCORE_REBOOT_SYS);
        if (VCORE_REBOOT_ERR_NONE != ret)
        {
            logError(mqttFanvilLogName, "%s reset reboot faile ! ret=%d\n", __FUNCTION__, ret);
            return ERROR;
        }
    }
    else if (MQTT_FV_MSG_TYPE_OTA == msgInfo.type)
    {
        logInfo(mqttFanvilLogName, "%s ota !\n", __FUNCTION__);
        ackMsg = fvCommonAckCreate(&msgInfo);
        if(ERROR == mqttFanvilClientMsgSend(gFvTopicInfo->cmdAck, ackMsg,QOS1,msgInfo.type))
        {
            return ERROR;
        }

        otaRequest(msgInfo.u.otaInfo.url, NULL, NULL, NULL);
    }
    else if(MQTT_FV_MSG_TYPE_ALARM_HANDLE == msgInfo.type)
    {

        if(MQTT_AlARM_REPORT_TYPE_CUSTOM == msgInfo.u.alarmInfo.type)
        {
            if(gAlarmHandleResetCb)
            {
                gAlarmHandleResetCb(msgInfo.u.alarmInfo.index);
            }

            if(gInputAlarmHandleResetCb)
            {
                gInputAlarmHandleResetCb(msgInfo.u.alarmInfo.index);
            }

            uEventRaise(MQTT_RESET_INPUT, NULL,0);
        }
        else if(MQTT_AlARM_REPORT_TYPE_TAMPER == msgInfo.u.alarmInfo.type)
        {
            if(gTamperHandleResetCb)
            {
                gTamperHandleResetCb();
            }
        }
        return OK;
    }
    else if (MQTT_FV_MSG_TYPE_RELAY_SET == msgInfo.type)
    {
        char *setAckMsg = NULL;
        mqttFanvilRelayFilter(&msgInfo);
        setAckMsg = fvCommonAckCreate(&msgInfo);
        if (ERROR == mqttFanvilClientMsgSend(gFvTopicInfo->cmdAck, setAckMsg, QOS1, msgInfo.type))
        {
            return ERROR;
        }

        if (OK == msgInfo.ret)
        {
            mqttFanvilRelaySetExecute(&msgInfo);
        }
        return OK;
    }
    else if (MQTT_FV_MSG_TYPE_RELAY_GET == msgInfo.type)
    {
        char *getAckMsg = NULL;
        mqttFanvilRelayFilter(&msgInfo);
        getAckMsg = fvRelayGetAckMsgCreate(&msgInfo);
        return mqttFanvilClientMsgSend(gFvTopicInfo->cmdAck, getAckMsg, QOS1, msgInfo.type);
    }
    else
    {
        logError(mqttFanvilLogName, "%s unsupported cmdType=[%s] msgId=[%s] !\n", __FUNCTION__, fvMsgTypeStrGet(msgInfo.type), msgInfo.msgId);
    }
    return OK;
}

STATIC status_t mqttFanvilInformAckProcess(void* client, message_data_t* msg)
{
    mqttFvMsgInfo_t msgInfo;
    char *ackMsg = NULL;
    int32_t ret;

    if (!msg || !msg->message || !msg->message->payload)
    {
        logError(mqttFanvilLogName, "%s msg error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msgInfo, 0, sizeof(mqttFvMsgInfo_t));
    msgInfo.ret = OK;
    ret = fvInformAckMsgParse(msg->message->payload, msg->message->payloadlen, &msgInfo);
    if (ret == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s msg parse fail !\n", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFanvilLogName, "[%s] cmdType=[%s] msgId=[%s] \n",__FUNCTION__,fvMsgTypeStrGet(msgInfo.type),msgInfo.msgId);

    if (MQTT_FV_MSG_TYPE_INFORM_ACK == msgInfo.type)
    {
        mqttInformStop();
        mqttClientRinoInfoGetSend();
    }
    else
    {
        //do nothing
    }
    return OK;
}

STATIC status_t mqttFanvilRinoInfoAckProcess(void* client, message_data_t* msg)
{
    mqttFvMsgInfo_t msgInfo;
    char *ackMsg = NULL;
    int32_t ret;

    if (!msg || !msg->message || !msg->message->payload)
    {
        logError(mqttFanvilLogName, "%s msg error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msgInfo, 0, sizeof(mqttFvMsgInfo_t));
    msgInfo.ret = OK;
    ret = fvRinoInfoAckMsgParse((mqtt_client_t *)client, msg->message->payload, msg->message->payloadlen, &msgInfo);
    if (ret == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s msg parse fail !\n", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFanvilLogName, "[%s] cmdType=[%s] msgId=[%s] \n",__FUNCTION__,fvMsgTypeStrGet(msgInfo.type),msgInfo.msgId);

    return OK;
}

STATIC status_t mqttFanvilTokenAckProcess(void* client, message_data_t* msg)
{
    mqttFvMsgInfo_t msgInfo;
    char *ackMsg = NULL;
    int32_t ret;

    if (!msg || !msg->message || !msg->message->payload)
    {
        logError(mqttFanvilLogName, "%s msg error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msgInfo, 0, sizeof(mqttFvMsgInfo_t));
    msgInfo.ret = OK;
    ret = fvTokenAckMsgParse(msg->message->payload, msg->message->payloadlen, &msgInfo);
    if (ret == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s msg parse fail !\n", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFanvilLogName, "[%s] cmdType=[%s] msgId=[%s] \n",__FUNCTION__,fvMsgTypeStrGet(msgInfo.type),msgInfo.msgId);

    return OK;
}

STATIC status_t mqttFanvilSipDownProcess(void* client, message_data_t* msg)
{
    mqttFvMsgInfo_t msgInfo;
    char *ackMsg = NULL;
    int32_t ret;

    if (!msg || !msg->message || !msg->message->payload)
    {
        logError(mqttFanvilLogName, "%s msg error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msgInfo, 0, sizeof(mqttFvMsgInfo_t));
    msgInfo.ret = OK;
    ret = fvSipDownMsgParse(msg->message->payload, msg->message->payloadlen, &msgInfo);
    if (ret == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s msg parse fail !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

STATIC status_t mqttFanvilChannelDownProcess(void* client, message_data_t* msg)
{
    mqttFvMsgInfo_t msgInfo;
    char *ackMsg = NULL;
    int32_t ret;

    if (!msg || !msg->message || !msg->message->payload)
    {
        logError(mqttFanvilLogName, "%s msg error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msgInfo, 0, sizeof(mqttFvMsgInfo_t));
    msgInfo.ret = OK;
    ret = fvChannelDownMsgParse(msg->message->payload, msg->message->payloadlen, &msgInfo);
    if (ret == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s msg parse fail !\n", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFanvilLogName, "[%s] cmdType=[%s] msgId=[%s] \n",__FUNCTION__,fvMsgTypeStrGet(msgInfo.type),msgInfo.msgId);
    return OK;
}

STATIC status_t mqttFanvilCfgReqProcess(void* client, message_data_t* msg)
{
    mqttFvMsgInfo_t msgInfo;
    char *ackMsg = NULL;
    int32_t ret;

    if (!msg || !msg->message || !msg->message->payload)
    {
        logError(mqttFanvilLogName, "%s msg error !\n", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFanvilLogName, "%s !\n", __FUNCTION__);

    memset(&msgInfo, 0, sizeof(mqttFvMsgInfo_t));
    msgInfo.ret = OK;
    ret = fvCfgMsgParse(msg->message->payload, msg->message->payloadlen, &msgInfo);

    logDebug(mqttFanvilLogName, "[%s] cmdType=[%s] msgId=[%s] \n",__FUNCTION__,fvMsgTypeStrGet(msgInfo.type),msgInfo.msgId);

    if (ERROR == ret)
    {
        logWarn(mqttFanvilLogName, "%s msg parse fail !\n", __FUNCTION__);
        return ERROR;
    }
    ackMsg = fvCommonAckCreate(&msgInfo);

    return mqttFanvilClientMsgSend(gFvTopicInfo->cfgAck, ackMsg,QOS1,msgInfo.type);
}

STATIC status_t mqttFanvilDiagReqProcess(void* client, message_data_t* msg)
{
    mqttFvMsgInfo_t msgInfo;
    char *ackMsg = NULL;
    int32_t ret;

    if (!msg || !msg->message || !msg->message->payload)
    {
        logError(mqttFanvilLogName, "%s msg error !\n", __FUNCTION__);
        return ERROR;
    }
    memset(&msgInfo, 0, sizeof(mqttFvMsgInfo_t));
    msgInfo.ret = OK;
    ret = fvDiagMsgParse(msg->message->payload, msg->message->payloadlen, &msgInfo);
    if (ret == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s msg parse fail !\n", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFanvilLogName, "[%s] cmdType=[%s] msgId=[%s] \n",__FUNCTION__,fvMsgTypeStrGet(msgInfo.type),msgInfo.msgId);

    switch(msgInfo.type)
    {
        case MQTT_FV_MSG_TYPE_SCREENSHOT:
            logInfo(mqttFanvilLogName, "%s screenshot !\n", __FUNCTION__);
            msgInfo.ret = diagnosticsUploadScreenshot(msgInfo.u.diagInfo.url, msgInfo.u.diagInfo.username, msgInfo.u.diagInfo.password);
            ackMsg = fvCommonAckCreate(&msgInfo);
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);

        case MQTT_FV_MSG_TYPE_UPLOAD_CFG:
            logInfo(mqttFanvilLogName, "%s upload cfg !\n", __FUNCTION__);
            if(0 == strcasecmp(msgInfo.u.diagInfo.dataStr, FV_FILE_TYPE_NC))
            {
               ncExecute("rpc.sys.uploadNcConfig(%s, %s, %s)", msgInfo.u.diagInfo.url, msgInfo.u.diagInfo.password, msgInfo.u.diagInfo.username);
            }
            ackMsg = fvCommonAckCreate(&msgInfo);
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);

        case MQTT_FV_MSG_TYPE_GET_INFO:
            logInfo(mqttFanvilLogName, "%s get basic info !\n", __FUNCTION__);
            ackMsg = fvDevBasicInfoCreate(&msgInfo);
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);

        case MQTT_FV_MSG_TYPE_PING_START:
            logInfo(mqttFanvilLogName, "%s ping start !\n", __FUNCTION__);
            msgInfo.ret = diagnosticsUploadPingStart(msgInfo.u.diagInfo.url, msgInfo.u.diagInfo.username, msgInfo.u.diagInfo.password, msgInfo.u.diagInfo.dataStr, msgInfo.u.diagInfo.times);
            ackMsg = fvCommonAckCreate(&msgInfo);
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);

        case MQTT_FV_MSG_TYPE_PING_STOP:
            logInfo(mqttFanvilLogName, "%s ping stop cfg !\n", __FUNCTION__);
            msgInfo.ret = diagnosticsUploadPingStop();
            ackMsg = fvCommonAckCreate(&msgInfo);
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);

        case MQTT_FV_MSG_TYPE_TRACEROUTE_START:
            logInfo(mqttFanvilLogName, "%s traceroute start !\n", __FUNCTION__);
            msgInfo.ret = diagnosticsUploadTracerouteStart(msgInfo.u.diagInfo.url, msgInfo.u.diagInfo.username, msgInfo.u.diagInfo.password, msgInfo.u.diagInfo.dataStr, msgInfo.u.diagInfo.times);
            ackMsg = fvCommonAckCreate(&msgInfo);
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);

        case MQTT_FV_MSG_TYPE_TRACEROUTE_STOP:
            logInfo(mqttFanvilLogName, "%s traceroute stop cfg !\n", __FUNCTION__);
            msgInfo.ret = diagnosticsUploadTracerouteStop();
            ackMsg = fvCommonAckCreate(&msgInfo);
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);

        case MQTT_FV_MSG_TYPE_PCAP_START:
            logInfo(mqttFanvilLogName, "%s pcap start !\n", __FUNCTION__);
            msgInfo.ret = diagnosticsUploadPcapStart(msgInfo.u.diagInfo.url, msgInfo.u.diagInfo.username, msgInfo.u.diagInfo.password, msgInfo.u.diagInfo.times);
            ackMsg = fvCommonAckCreate(&msgInfo);
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);

        case MQTT_FV_MSG_TYPE_PCAP_STOP:
            logInfo(mqttFanvilLogName, "%s pcap stop !\n", __FUNCTION__);
            msgInfo.ret = diagnosticsUploadPcapStop();
            ackMsg = fvCommonAckCreate(&msgInfo);
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);

        case MQTT_FV_MSG_TYPE_LOG_START:
            logInfo(mqttFanvilLogName, "%s log start !\n", __FUNCTION__);
            msgInfo.ret = mqttFanvilSetLogLevel(msgInfo.u.diagInfo.dataStr);       //修改log等级
            memset(mqttOutputDeviceValue, 0, sizeof(mqttOutputDeviceValue));
            configItemValueGetWithLen(LOG_CONF_TABLE_HEAD, NULL, LOG_CONF_OUTPUT_DEVICE, mqttOutputDeviceValue, sizeof(mqttOutputDeviceValue));
            ncSetValue("cfg.devlog.OutputDevice", "stdout,file");
            ncExecute("rpc.config.save()");
            ackMsg = fvCommonAckCreate(&msgInfo);
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);

        case MQTT_FV_MSG_TYPE_LOG_STOP:
            logInfo(mqttFanvilLogName, "%s log stop !\n", __FUNCTION__);
            msgInfo.ret = diagnosticsUploadLog(msgInfo.u.diagInfo.url, msgInfo.u.diagInfo.username, msgInfo.u.diagInfo.password);
            msgInfo.ret = mqttFanvilSetLogLevel(msgInfo.u.diagInfo.dataStr);       //修改log等级
            ncSetValue("cfg.devlog.OutputDevice", mqttOutputDeviceValue);
            ncExecute("rpc.config.save()");
            return mqttFanvilClientMsgSend(gFvTopicInfo->diagAck, ackMsg,QOS1,msgInfo.type);
    }
    return OK;
}

STATIC status_t mqttFanvilNotifyReqProcess(void* client, message_data_t* msg)
{
    mqttFvMsgInfo_t msgInfo;
    int32_t ret;
    char *ackMsg = NULL;

    if (!msg || !msg->message || !msg->message->payload)
    {
        logError(mqttFanvilLogName, "%s msg error !\n", __FUNCTION__);
        return ERROR;
    }
    memset(&msgInfo, 0, sizeof(mqttFvMsgInfo_t));

    ret = fvNotifyMsgParse(msg->message->payload, msg->message->payloadlen, &msgInfo);
    if (ret == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s msg parse fail !\n", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFanvilLogName, "[%s] cmdType=[%s] msgId=[%s] \n",__FUNCTION__,fvMsgTypeStrGet(msgInfo.type),msgInfo.msgId);

    if(msgInfo.type == MQTT_FV_MSG_TYPE_MSG_PUSH)
    {
        smsInfo_t sms;
        time_t nowTime;

        time(&nowTime);
        memset(&sms, 0, sizeof(smsInfo_t));
        snprintf(sms.contactName, MAX_SMS_ITEM_LEN, "%s", "FCMS_NOTIFY");
        snprintf(sms.number, MAX_SMS_ITEM_LEN, "%s", msgInfo.u.notifyInfo.title);
        sms.time = nowTime;
        snprintf(sms.msg, MAX_SMS_ITEM_MSG_LEN, "%s", msgInfo.u.notifyInfo.content);
        sms.type = SMS_RECEIVED;
        sms.flag = SEND_FAILED_OR_UNREAD;
        sms.line = 1;

        addSms(&sms);
        pfmSmsMissedInform();
    }
    ackMsg = fvCommonAckCreate(&msgInfo);
    return mqttFanvilClientMsgSend(gFvTopicInfo->notifyAck, ackMsg, QOS1, msgInfo.type);

    return OK;
}

STATIC status_t mqttFanvilFrpReqProcess(void* client, message_data_t* msg)
{
    mqttFvMsgInfo_t msgInfo;
    char *ackMsg = NULL;
    int32_t ret;

    if (!msg || !msg->message || !msg->message->payload)
    {
        logError(mqttFanvilLogName, "%s msg error !\n", __FUNCTION__);
        return ERROR;
    }
    
    ret = fvFrpReqMsgParse(msg->message->payload, msg->message->payloadlen, &msgInfo);
    if (ret == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s msg parse fail !\n", __FUNCTION__);
        return ERROR;
    }
    
    if(msgInfo.type == MQTT_FV_MSG_TYPE_FRP_START)
    {
        if(gfrpHandleStatusCb)
        {
            gfrpHandleStatusCb(msgInfo.u.config);
        }
    }
    
    return OK;
}


void mqttClientFanvilSubcribe(mqtt_client_t *client)
{
    if (!gFvTopicInfo || gMqttFanvilHaveSub)
    {
        logError(mqttFanvilLogName, "%s topicInfo Null or have subscribed !\n", __FUNCTION__);
        return ;
    }
    
    mqtt_subscribe(client, gFvTopicInfo->cmdReq, QOS1, mqttFanvilCmdReqProcess); 
    mqtt_subscribe(client, gFvTopicInfo->cfgReq, QOS1, mqttFanvilCfgReqProcess); 
    mqtt_subscribe(client, gFvTopicInfo->diagReq, QOS1, mqttFanvilDiagReqProcess);
    mqtt_subscribe(client, gFvTopicInfo->notify, QOS1, mqttFanvilNotifyReqProcess);
    mqtt_subscribe(client, gFvTopicInfo->informAck, QOS1, mqttFanvilInformAckProcess);
    mqtt_subscribe(client, gFvTopicInfo->tokenAck, QOS1, mqttFanvilTokenAckProcess);
    mqtt_subscribe(client, gFvTopicInfo->rinoAck, QOS1, mqttFanvilRinoInfoAckProcess);
    mqtt_subscribe(client, gFvTopicInfo->frpReq, QOS1, mqttFanvilFrpReqProcess);

    gMqttFanvilHaveSub = 1;
}

void mqttClientFanvilUnsubcribe(mqtt_client_t *client)
{
    if (!gFvTopicInfo || !gMqttFanvilHaveSub)
    {
        logError(mqttFanvilLogName, "%s topicInfo Null or not subscribe!\n", __FUNCTION__);
        return ;
    }
    
    mqtt_unsubscribe(client, gFvTopicInfo->cmdReq); 
    mqtt_unsubscribe(client, gFvTopicInfo->cfgReq); 
    mqtt_unsubscribe(client, gFvTopicInfo->diagReq);
    mqtt_unsubscribe(client, gFvTopicInfo->notify);
    mqtt_unsubscribe(client, gFvTopicInfo->informAck);
    mqtt_unsubscribe(client, gFvTopicInfo->tokenAck);
    mqtt_unsubscribe(client, gFvTopicInfo->rinoAck);
    mqtt_unsubscribe(client, gFvTopicInfo->frpReq);

    gMqttFanvilHaveSub = 0;
}

void mqttClientFanvilInform(mqtt_client_t *client, int32_t eventCode)
{
    char *msg = NULL;

    if(NULL == client)
    {
        logError(mqttFanvilLogName, "%s client is NULL!\n", __FUNCTION__);
    }

    msg = fvInformMsgCreate(eventCode);
    if(msg)
    {
        mqttFanvilClientMsgSend(gFvTopicInfo->inform, msg,QOS0,0);
    }
    else
    {
        logWarn(mqttFanvilLogName, "%s msg error!\n", __FUNCTION__);
    }

    return;
}

void mqttFanvilTopicInit()
{
    char mac[16];
    char temp[MQTT_TOPIC_SIZE];

    if (gFvTopicInfo)
    {
        logInfo(mqttFanvilLogName, "%s already init !\n", __FUNCTION__);
        return ;
    }

    gFvTopicInfo = (mqttFanvilTopicInfo_t *)uMalloc(sizeof(mqttFanvilTopicInfo_t));
    if (!gFvTopicInfo)
    {
        logError(mqttFanvilLogName, "%s topicInfo Malloc error !\n", __FUNCTION__);
        return ;
    }
    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    
    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/cmd/request", mac);
    gFvTopicInfo->cmdReq = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/cfg/request", mac);
    gFvTopicInfo->cfgReq = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/diag/request", mac);
    gFvTopicInfo->diagReq = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/notify", mac);
    gFvTopicInfo->notify = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/inform", mac);
    gFvTopicInfo->inform = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/msg/up", mac);
    gFvTopicInfo->msgUp = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/cmd/ack", mac);
    gFvTopicInfo->cmdAck = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/cfg/ack", mac);
    gFvTopicInfo->cfgAck = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/diag/ack", mac);
    gFvTopicInfo->diagAck = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/inform/ack", mac);
    gFvTopicInfo->informAck = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/fvIot/%s/token/request", mac);
    gFvTopicInfo->token = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/fvIot/%s/token/ack", mac);
    gFvTopicInfo->tokenAck = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/fvIot/%s/rinoIot", mac);
    gFvTopicInfo->rino = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/fvIot/%s/rinoIot/ack", mac);
    gFvTopicInfo->rinoAck = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/frp/request", mac);
    gFvTopicInfo->frpReq = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/frp/ack", mac);
    gFvTopicInfo->frpAck = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/device/%s/notify/ack", mac);
    gFvTopicInfo->notifyAck = uStrGetCopy(temp);

    return ;
}

void mqttFanvilTopicFree()
{
    if (!gFvTopicInfo)
    {
        logError(mqttFanvilLogName, "%s topicInfo Null !\n", __FUNCTION__);
        return ;
    }
    uFree(gFvTopicInfo->cmdReq);
    gFvTopicInfo->cmdReq = NULL;
    uFree(gFvTopicInfo->cfgReq);
    gFvTopicInfo->cfgReq = NULL;
    uFree(gFvTopicInfo->diagReq);
    gFvTopicInfo->diagReq = NULL;
    uFree(gFvTopicInfo->notify);
    gFvTopicInfo->notify = NULL;
    uFree(gFvTopicInfo->inform);
    gFvTopicInfo->inform = NULL;
    uFree(gFvTopicInfo->msgUp);
    gFvTopicInfo->msgUp = NULL;
    uFree(gFvTopicInfo->cmdAck);
    gFvTopicInfo->cmdAck = NULL;
    uFree(gFvTopicInfo->cfgAck);
    gFvTopicInfo->cfgAck = NULL;
    uFree(gFvTopicInfo->diagAck);
    gFvTopicInfo->diagAck = NULL;
    uFree(gFvTopicInfo->informAck);
    gFvTopicInfo->informAck = NULL;
    uFree(gFvTopicInfo->token);
    gFvTopicInfo->token = NULL;
    uFree(gFvTopicInfo->tokenAck);
    gFvTopicInfo->tokenAck = NULL;
    uFree(gFvTopicInfo->rino);
    gFvTopicInfo->rino = NULL;
    uFree(gFvTopicInfo->rinoAck);
    gFvTopicInfo->rinoAck = NULL;
    uFree(gFvTopicInfo->frpReq);
    gFvTopicInfo->frpReq = NULL;
    uFree(gFvTopicInfo->frpAck);
    gFvTopicInfo->frpAck = NULL;
    uFree(gFvTopicInfo->notifyAck);
    gFvTopicInfo->notifyAck = NULL;

    uFree(gFvTopicInfo);
    gFvTopicInfo = NULL;
}

status_t mqttClientFanvilSipTopicSubcribe(mqtt_client_t *client,int32_t uid)
{
    mqtt_error_t ret = MQTT_FAILED_ERROR;
    char temp[MQTT_TOPIC_SIZE];

    if (NULL == gFvTopicInfo)
    {
        logError(mqttFanvilLogName, "%s topicInfo Null!\n", __FUNCTION__);
        return ERROR;
    }

    if (NULL != gFvTopicInfo->sipDown || NULL != gFvTopicInfo->sipUp)
    {
        logWarn(mqttFanvilLogName, "%s sipDown or sipUp have value!\n", __FUNCTION__);
        return OK;
    }

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/call/proxy/sip/up/%d", uid);
    gFvTopicInfo->sipUp = uStrGetCopy(temp);

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/call/proxy/sip/down/%d", uid);
    gFvTopicInfo->sipDown = uStrGetCopy(temp);

    ret = mqtt_subscribe(client, gFvTopicInfo->sipDown, QOS0, mqttFanvilSipDownProcess);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s mqtt subscribe sipDown error ret = [%d]!\n", __FUNCTION__,ret);
    }

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/call/proxy/msg/down/%d", uid);
    gFvTopicInfo->channelDown = uStrGetCopy(temp);

    ret = mqtt_subscribe(client, gFvTopicInfo->channelDown, QOS1, mqttFanvilChannelDownProcess);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s mqtt subscribe channelDown error ret = [%d]!\n", __FUNCTION__,ret);
    }

    memset(temp, 0, sizeof(temp));
    sprintf(temp, "vendor/call/proxy/msg/up/%d", uid);
    gFvTopicInfo->channelUp = uStrGetCopy(temp);

    logDebug(mqttFanvilLogName, "%s uid = [%d]\n", __FUNCTION__,uid);
    return OK;
}

status_t mqttClientFanvilSipTopicUnsubcribe(mqtt_client_t *client)
{
    mqtt_error_t ret = MQTT_FAILED_ERROR;
    if (NULL == gFvTopicInfo)
    {
        logError(mqttFanvilLogName, "%s gFvTopicInfo Null!\n", __FUNCTION__);
        return ERROR;
    }

    if(gFvTopicInfo->sipUp)
    {
        uFree(gFvTopicInfo->sipUp);
        gFvTopicInfo->sipUp = NULL;
    }

    if(gFvTopicInfo->sipDown)
    {
        ret = mqtt_unsubscribe(client, gFvTopicInfo->sipDown);
        if(MQTT_SUCCESS_ERROR != ret)
        {
            logError(mqttFanvilLogName, "%s mqtt unsubscribe sipDown error ret = [%d]!\n", __FUNCTION__,ret);
        }
        uFree(gFvTopicInfo->sipDown);
        gFvTopicInfo->sipDown = NULL;
    }

    if(gFvTopicInfo->channelDown)
    {
        ret = mqtt_unsubscribe(client, gFvTopicInfo->channelDown);
        if(MQTT_SUCCESS_ERROR != ret)
        {
            logError(mqttFanvilLogName, "%s mqtt unsubscribe channelDown error ret = [%d]!\n", __FUNCTION__,ret);
        }
        uFree(gFvTopicInfo->channelDown);
        gFvTopicInfo->channelDown = NULL;
    }

    if(gFvTopicInfo->channelUp)
    {
        uFree(gFvTopicInfo->channelUp);
        gFvTopicInfo->channelUp = NULL;
    }
    logDebug(mqttFanvilLogName, "%s !\n", __FUNCTION__);
    return OK;
}

status_t mqttFanvilAlarmReportSend(mqtt_client_t *client, mqttAlarmReportInfo_t *alarmReportInfo)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    logDebug(mqttFanvilLogName, "%s !\n", __FUNCTION__);

    msg = fvAlarmReportMsgCreate(alarmReportInfo);
    if (!msg)
    {
        logError(mqttFanvilLogName, "%s msg create error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&mqttMsg, 0, sizeof(mqtt_message_t));
    mqttMsg.qos = QOS1;
    mqttMsg.payload = msg;
    ret = mqtt_publish(client, gFvTopicInfo->msgUp, &mqttMsg);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }
    uFree(msg);
    msg = NULL;

    return OK;
}

status_t mqttFanvilAlarmResetSend(mqtt_client_t *client, mqttAlarmReportInfo_t *alarmReportInfo)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    logDebug(mqttFanvilLogName, "%s !\n", __FUNCTION__);

    msg = fvAlarmResetMsgCreate(alarmReportInfo);
    if (!msg)
    {
        logError(mqttFanvilLogName, "%s msg create error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&mqttMsg, 0, sizeof(mqtt_message_t));
    mqttMsg.qos = QOS1;
    mqttMsg.payload = msg;
    ret = mqtt_publish(client, gFvTopicInfo->msgUp, &mqttMsg);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }

    uFree(msg);
    msg = NULL;

    return OK;
}

status_t mqttFanvilTokenGetSend(mqtt_client_t *client, mqttTokenGetInfo_t *tokenGetInfo)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    logDebug(mqttFanvilLogName, "%s !\n", __FUNCTION__);

    msg = fvTokenGetMsgCreate(tokenGetInfo);
    if (!msg)
    {
        logError(mqttFanvilLogName, "%s msg create error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&mqttMsg, 0, sizeof(mqtt_message_t));
    mqttMsg.qos = QOS1;
    mqttMsg.payload = msg;
    ret = mqtt_publish(client, gFvTopicInfo->token, &mqttMsg);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }
    uFree(msg);
    msg = NULL;

    return OK;
}

status_t mqttFanvilRinoInfoGetSend(mqtt_client_t *client)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    logDebug(mqttFanvilLogName, "%s !\n", __FUNCTION__);

    msg = fvRinoInfoGetMsgCreate();
    if (!msg)
    {
        logError(mqttFanvilLogName, "%s msg create error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&mqttMsg, 0, sizeof(mqtt_message_t));
    mqttMsg.qos = QOS1;
    mqttMsg.payload = msg;
    ret = mqtt_publish(client, gFvTopicInfo->rino, &mqttMsg);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }
    uFree(msg);
    msg = NULL;

    return OK;
}

status_t mqttFanvilCallLogSend(mqtt_client_t *client, pfmCallLogInfo_t *callLogInfo)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    logDebug(mqttFanvilLogName, "%s !\n", __FUNCTION__);

    msg = fvCallLogMsgCreate(callLogInfo);
    if (!msg)
    {
        logError(mqttFanvilLogName, "%s msg create error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&mqttMsg, 0, sizeof(mqtt_message_t));
    mqttMsg.qos = QOS1;
    mqttMsg.payload = msg;
    ret = mqtt_publish(client, gFvTopicInfo->msgUp, &mqttMsg);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }
    uFree(msg);
    msg = NULL;

    return OK;
}

status_t mqttFanvilChannelChangeSend(mqtt_client_t *client, mqttChannelChangeInfo_t *info)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    logDebug(mqttFanvilLogName, "%s appId = [%s] channel = [%s]!\n", __FUNCTION__,info->appId,info->channelName);

    msg = fvChannelChangeMsgCreate(info);
    if (!msg)
    {
        logError(mqttFanvilLogName, "%s msg create error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&mqttMsg, 0, sizeof(mqtt_message_t));
    mqttMsg.qos = QOS1;
    mqttMsg.payload = msg;
    ret = mqtt_publish(client, gFvTopicInfo->channelUp, &mqttMsg);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }
    uFree(msg);
    msg = NULL;

    return OK;
}

status_t mqttFanvilBaseInfoChangeSend(mqtt_client_t *client, mqttBaseInfoChangeInfo_t *info)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    logDebug(mqttFanvilLogName, "%s ip = [%s] username = [%s]!\n", __FUNCTION__,info->ip,info->username);

    msg = fvBaseInfoChangeMsgCreate(info);
    if (!msg)
    {
        logError(mqttFanvilLogName, "%s msg create error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&mqttMsg, 0, sizeof(mqtt_message_t));
    mqttMsg.qos = QOS1;
    mqttMsg.payload = msg;
    ret = mqtt_publish(client, gFvTopicInfo->msgUp, &mqttMsg);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }
    uFree(msg);
    msg = NULL;

    return OK;
}

status_t mqttFanvilAlarmZoneChangeSend(mqtt_client_t *client, mqttAlarmZoneModeInfo_t *info)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    logDebug(mqttFanvilLogName, "%s mode = [%d]!\n", __FUNCTION__,info->mode);

    msg = fvAlarmZoneChangeMsgCreate(info);
    if (!msg)
    {
        logError(mqttFanvilLogName, "%s msg create error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&mqttMsg, 0, sizeof(mqtt_message_t));
    mqttMsg.qos = QOS1;
    mqttMsg.payload = msg;
    ret = mqtt_publish(client, gFvTopicInfo->msgUp, &mqttMsg);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }
    uFree(msg);
    msg = NULL;

    return OK;
}

status_t mqttFanvilSipUpSend(mqtt_client_t *client, char *data, lbSipHeader_t *sipHeader, char *channel)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    if(NULL == gFvTopicInfo->sipUp)
    {
        logError(mqttFanvilLogName, "%s sipUp topic is NULL!\n", __FUNCTION__);
        return ERROR;
    }
    logDebug(mqttFanvilLogName, "%s !\n", __FUNCTION__);


    msg = fvSipUpMsgCreate(data,sipHeader,channel);
    
    if (!msg)
    {
        logError(mqttFanvilLogName, "%s msg create error !\n", __FUNCTION__);
        return ERROR;
    }


    memset(&mqttMsg, 0, sizeof(mqtt_message_t));
    mqttMsg.qos = QOS0;
    mqttMsg.payload = msg;
    ret = mqtt_publish(client, gFvTopicInfo->sipUp, &mqttMsg);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }

    uFree(msg);
    msg = NULL;

    return OK;
}


status_t mqttFanvilFrpStatusChangeSend(mqtt_client_t *client, mqttFrpInfo_t *info)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    if(NULL == gFvTopicInfo->frpAck || NULL == info)
    {
        logError(mqttFanvilLogName, "%s frpAck topic or info is NULL!\n", __FUNCTION__);
        return ERROR;
    }
    logDebug(mqttFanvilLogName, "%s !\n", __FUNCTION__);

    msg = fvFrpChangeMsgCreate(info);
    if (!msg)
    {
        logError(mqttFanvilLogName, "%s msg create error !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&mqttMsg, 0, sizeof(mqtt_message_t));
    mqttMsg.qos = QOS1;
    mqttMsg.payload = msg;
    
    ret = mqtt_publish(client, gFvTopicInfo->frpAck, &mqttMsg);
    if(MQTT_SUCCESS_ERROR != ret)
    {
        logError(mqttFanvilLogName, "%s msg send error [%d] !\n", __FUNCTION__,ret);
    }

    if(NULL != msg)
    {
        uFree(msg);
        msg = NULL;
    }

    return OK;
}
