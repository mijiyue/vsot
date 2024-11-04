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
#include "dsskeyApi.h"
#include "uMem.h"
#include "lb.h"
#include "nc.h"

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

status_t tamperHandleResetCbRegister(tamperHandleResetCb cb)
{
    gTamperHandleResetCb = cb;
    return OK;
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
    while (i < total)
    {
        if (doorCtrlInfo->ctrlInfo.index[i] > 0)
        {
            openInfo.relayIndex = doorCtrlInfo->ctrlInfo.index[i]-1;
            if (MQTT_DOOR_OPEN == doorCtrlInfo->ctrlInfo.action[i])
            {
                uEventRaise("EGS_EVENT_RELAY_OPEN_REPORT", &openInfo, sizeof(egsRelayOpenInfo_t));
            }
            else
            {
                uEventRaise("EGS_EVENT_RELAY_CLOSE_REPORT", &openInfo, sizeof(egsRelayOpenInfo_t));
            }
            doorCtrlInfo->resultInfo.result[i] = MQTT_RESULT_SUCCESS;
        }
        i++;
    }
    return OK;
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
    else
    {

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

STATIC int32_t mqttFanvilAddContact(mqttDeviceManagerInfo_t *info)
{
    contactInfo_t contactInfo;

    memset(&contactInfo, 0, sizeof(contactInfo_t));
    uStrSafeCopy(contactInfo.name, MAX_CONTACTS_ITEM_LEN, info->name);
    if(0 != strlen(info->sipNumber))
    {
        uStrSafeCopy(contactInfo.tel1, MAX_CONTACTS_ITEM_LEN, info->sipNumber);
    }
    else
    {
        logWarn(mqttFanvilLogName, "%s sipNumber len = 0.\n", __FUNCTION__);
    }

    contactInfo.line = 1;

    addContact(&contactInfo, NULL, NULL);
    return OK;
}

STATIC int32_t mqttFanvilModifyContact(mqttDeviceManagerInfo_t *info)
{
    contactInfo_t contactInfo;
    
    logDebug(mqttFanvilLogName, "[%s] sip number = [%s] name = [%s].\n", __FUNCTION__,info->sipNumber,info->name);
    memset(&contactInfo, 0, sizeof(contactInfo_t));
    if (getContactInfoByTelNumber(info->sipNumber, &contactInfo, NULL, NULL) == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s getContactInfoByTelNumber error.\n", __FUNCTION__);
        return -1;
    }
    if(contactInfo.groupIdList.id)
    {
        free(contactInfo.groupIdList.id);
        contactInfo.groupIdList.id = NULL;
    }
    uStrSafeCopy(contactInfo.name, MAX_CONTACTS_ITEM_LEN, info->name);
    setContactInfo(&contactInfo, NULL, NULL);
    return OK;
}

STATIC int32_t mqttFanvilDeleteContact(mqttDeviceManagerInfo_t *info)
{
    contactInfo_t contactInfo;

    logDebug(mqttFanvilLogName, "[%s]sip number = [%s].\n", __FUNCTION__,info->sipNumber);
    memset(&contactInfo, 0, sizeof(contactInfo_t));
    if (getContactInfoByTelNumber(info->sipNumber, &contactInfo, NULL, NULL) == ERROR)
    {
        logWarn(mqttFanvilLogName, "%s getContactInfoByTelNumber error.\n", __FUNCTION__);
        return -1;
    }
    if(contactInfo.groupIdList.id)
    {
        free(contactInfo.groupIdList.id);
        contactInfo.groupIdList.id = NULL;
    }
    delContact(contactInfo.id, NULL, NULL);
    return OK;
}
STATIC int32_t mqttFanvilIpcameraListAdd(mqttDeviceManagerInfo_t *info)
{
    ulist_t *ipCameraListInfo = NULL;
    dsskeyUrlKeyParam_t *itemInfo = NULL;
    int32_t i = 0;
    int32_t ret = -1;
    int32_t index = 0;
    int32_t arraySize = 0;
    char value[NAME_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};

    arraySize = configGroupTotalNumberGet(IPCAMERA_LIST_CONF_TABLE_HEAD,IPCAMERA_CONF_LIST_HEAD);
    logDebug(mqttFanvilLogName, "[%s] rtsp = [%s] arraySize = [%d].\n", __FUNCTION__,info->rtspStreamUrl,arraySize);

    if(0 == arraySize)
    {
        index = configGroupAdd(IPCAMERA_LIST_CONF_TABLE_HEAD,IPCAMERA_CONF_LIST_HEAD);
        if(1 != index)
        {
            logWarn(mqttFanvilLogName, "%s index error [%d] !", __FUNCTION__,index);
            return ERROR;
        }

        snprintf(itemName,sizeof(itemName),"%s%d %s",IPCAMERA_CONF_PREFIX,index,IPCAMERA_CONF_NAME);
        ret = configItemValueSet(IPCAMERA_LIST_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, MQTT_IPCAMERA_LIST_NAME);
        if(ret)
        {
            logWarn(mqttFanvilLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
            return ERROR;
        }

        snprintf(itemName,sizeof(itemName),"%s%d %s",IPCAMERA_CONF_PREFIX,index,IPCAMERA_CONF_URL1);
        ret = configItemValueSet(IPCAMERA_LIST_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, info->rtspStreamUrl);
        if(ret)
        {
            logWarn(mqttFanvilLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
            return ERROR;
        }
        ret = configApplySave();
        if(ret)
        {
            logWarn(mqttFanvilLogName, "%s configApplySave error!", __FUNCTION__);
            return ERROR;
        }

        ipCameraListInfo = uListInit(FALSE);
        if(NULL != ipCameraListInfo)
        {
            itemInfo = (dsskeyUrlKeyParam_t *)uMalloc(sizeof(dsskeyUrlKeyParam_t));
            if(itemInfo)
            {
                itemInfo->urlType = DSSKEY_URL_TYPE_IP_CAMERA_LIST;
                itemInfo->newName = uStrGetCopy(MQTT_IPCAMERA_LIST_NAME);
                itemInfo->newValue = uStrGetCopy(MQTT_IPCAMERA_LIST_NAME);
                itemInfo->oldName = uStrGetCopy(NULL);
                itemInfo->oldValue = uStrGetCopy(NULL);

                uListAppend(ipCameraListInfo,itemInfo);
                dsskeyUpdateUrlKey(ipCameraListInfo);
                itemInfo = uListRemove(ipCameraListInfo,0);
                if(itemInfo->newName)
                {
                    uFree(itemInfo->newName);
                    itemInfo->newName = NULL;
                }
                if(itemInfo->newValue)
                {
                    uFree(itemInfo->newValue);
                    itemInfo->newValue = NULL;
                }
                if(itemInfo->oldName)
                {
                    uFree(itemInfo->oldName);
                    itemInfo->oldName = NULL;
                }
                if(itemInfo->oldValue)
                {
                    uFree(itemInfo->oldValue);
                    itemInfo->oldValue = NULL;
                }
                uFree(itemInfo);
                itemInfo = NULL;
            }
            uListUninit(ipCameraListInfo);
            ipCameraListInfo = NULL;
        }
    }
    else
    {
        for(i = 1; i <= arraySize;i++)
        {
            memset(value,0,sizeof(value));
            snprintf(itemName,sizeof(itemName),"%s%d %s",IPCAMERA_CONF_PREFIX,i,IPCAMERA_CONF_NAME);
            configItemValueGetWithLen(IPCAMERA_LIST_CONF_TABLE_HEAD,IPCAMERA_CONF_LIST_HEAD, itemName, value, sizeof(value));
            if(0 == strncmp(value,MQTT_IPCAMERA_LIST_NAME,strlen(MQTT_IPCAMERA_LIST_NAME)))
            {
                for(index = 1; index <= 4; index++)
                {
                    memset(value,0,sizeof(value));
                    snprintf(itemName,sizeof(itemName),"%s%d %s%d:",IPCAMERA_CONF_PREFIX,i,IPCAMERA_CONF_URL,index);
                    configItemValueGetWithLen(IPCAMERA_LIST_CONF_TABLE_HEAD,IPCAMERA_CONF_LIST_HEAD, itemName, value, sizeof(value));
                    if(0 == strlen(value))
                    {
                        ret = configItemValueSet(IPCAMERA_LIST_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, info->rtspStreamUrl);
                        if(ret)
                        {
                            logWarn(mqttFanvilLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
                        }
                        ret = configApplySave();
                        if(ret)
                        {
                            logWarn(mqttFanvilLogName, "%s configApplySave error!", __FUNCTION__);
                        }
                        break;
                    }
                    else
                    {
                        if(0 == strncmp(value,info->rtspStreamUrl,strlen(info->rtspStreamUrl)))
                        {
                            logInfo(mqttFanvilLogName, "%s have same rtsp!", __FUNCTION__);
                            break;
                        }
                        else
                        {
                            //do nothing
                        }
                    }
                }
                break;
            }
        }
    }
    return OK;
}

STATIC int32_t mqttFanvilIpcameraListDelete(mqttDeviceManagerInfo_t *info)
{
    int32_t i = 0;
    int32_t ret = -1;
    int32_t index = 0;
    int32_t arraySize = 0;
    char value[NAME_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};

    arraySize = configGroupTotalNumberGet(IPCAMERA_LIST_CONF_TABLE_HEAD,IPCAMERA_CONF_LIST_HEAD);
    logDebug(mqttFanvilLogName, "[%s] rtsp = [%s] arraySize = [%d].\n", __FUNCTION__,info->rtspStreamUrl,arraySize);

    if(0 == arraySize)
    {
        logError(mqttFanvilLogName, "%s arraySize = 0!", __FUNCTION__);
        return ERROR;
    }
    else
    {
        for(i = 1; i <= arraySize;i++)
        {
            memset(value,0,sizeof(value));
            snprintf(itemName,sizeof(itemName),"%s%d %s",IPCAMERA_CONF_PREFIX,i,IPCAMERA_CONF_NAME);
            configItemValueGetWithLen(IPCAMERA_LIST_CONF_TABLE_HEAD,IPCAMERA_CONF_LIST_HEAD, itemName, value, sizeof(value));
            if(0 == strncmp(value,MQTT_IPCAMERA_LIST_NAME,strlen(MQTT_IPCAMERA_LIST_NAME)))
            {
                for(index = 1; index <= 4; index++)
                {
                    memset(value,0,sizeof(value));
                    snprintf(itemName,sizeof(itemName),"%s%d %s%d:",IPCAMERA_CONF_PREFIX,i,IPCAMERA_CONF_URL,index);
                    configItemValueGetWithLen(IPCAMERA_LIST_CONF_TABLE_HEAD,IPCAMERA_CONF_LIST_HEAD, itemName, value, sizeof(value));
                    if(0 == strncmp(value,info->rtspStreamUrl,strlen(info->rtspStreamUrl)))
                    {
                        ret = configItemValueSet(IPCAMERA_LIST_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, "");
                        if(ret)
                        {
                            logWarn(mqttFanvilLogName, "%s itemName[%s] value set error!", __FUNCTION__,itemName);
                        }
                        ret = configApplySave();
                        if(ret)
                        {
                            logWarn(mqttFanvilLogName, "%s configApplySave error!", __FUNCTION__);
                        }
                        break;
                    }
                }
                break;
            }
        }
    }
    return OK;
}

STATIC int32_t mqttFanvilRtspStreamHandler(mqttDeviceManagerInfo_t *info,mqttDeviceMangeType_e type)
{
    ulist_t *dsskeyIpCameraInfoList = NULL;
    dsskeyIpCameraInfo_t *itemInfo = NULL;

    logDebug(mqttFanvilLogName, "[%s] type = [%d].\n", __FUNCTION__,type);
    dsskeyIpCameraInfoList = uListInit(FALSE);
    if(NULL != dsskeyIpCameraInfoList)
    {
        itemInfo = (dsskeyIpCameraInfo_t *)uMalloc(sizeof(dsskeyIpCameraInfo_t));
        if(itemInfo)
        {
            if(MQTT_DEVICE_MANAGE_TYPE_ADD == type)
            {
                itemInfo->name = uStrGetCopy(info->name);
                itemInfo->streamUrl = uStrGetCopy(info->rtspStreamUrl);
            }
            else if(MQTT_DEVICE_MANAGE_TYPE_MODIFY == type)
            {
                itemInfo->originalName = uStrGetCopy(info->nameOld);
                itemInfo->originalStreamUrl = uStrGetCopy(info->rtspStreamUrl);
                itemInfo->name = uStrGetCopy(info->name);
                itemInfo->streamUrl = uStrGetCopy(info->rtspStreamUrl);
            }
            else if(MQTT_DEVICE_MANAGE_TYPE_DELETE == type)
            {
                itemInfo->originalName = uStrGetCopy(info->name);
                itemInfo->originalStreamUrl = uStrGetCopy(info->rtspStreamUrl);
                itemInfo->name = uStrGetCopy(NULL);
                itemInfo->streamUrl = uStrGetCopy(NULL);
            }
            else
            {
                //do nothing
            }
            uListAppend(dsskeyIpCameraInfoList,itemInfo);
            dsskeyUpdateUrlIpCamera(dsskeyIpCameraInfoList);
            itemInfo = uListRemove(dsskeyIpCameraInfoList,0);
            if(itemInfo->originalName)
            {
                uFree(itemInfo->originalName);
                itemInfo->originalName = NULL;
            }
            if(itemInfo->originalStreamUrl)
            {
                uFree(itemInfo->originalStreamUrl);
                itemInfo->originalStreamUrl = NULL;
            }
            if(itemInfo->name)
            {
                uFree(itemInfo->name);
                itemInfo->name = NULL;
            }
            if(itemInfo->streamUrl)
            {
                uFree(itemInfo->streamUrl);
                itemInfo->streamUrl = NULL;
            }
            uFree(itemInfo);
            itemInfo = NULL;
        }
        uListUninit(dsskeyIpCameraInfoList);
        dsskeyIpCameraInfoList = NULL;
    }
    return OK;
}

STATIC int32_t mqttFanvilDssKeyHandler(mqttDeviceManagerInfo_t *info,mqttDeviceMangeType_e type)
{
    ulist_t *dsskeySpeedDialInfoList = NULL;
    dsskeySpeedDialInfo_t *itemInfo = NULL;

    logDebug(mqttFanvilLogName, "[%s] type = [%d].\n", __FUNCTION__,type);
    dsskeySpeedDialInfoList = uListInit(FALSE);
    if(NULL != dsskeySpeedDialInfoList)
    {
        itemInfo = (dsskeySpeedDialInfo_t *)uMalloc(sizeof(dsskeySpeedDialInfo_t));
        if(itemInfo)
        {
            if(MQTT_DEVICE_MANAGE_TYPE_ADD == type)
            {
                itemInfo->name = uStrGetCopy(info->name);
                itemInfo->number = uStrGetCopy(info->sipNumber);
            }
            else if(MQTT_DEVICE_MANAGE_TYPE_MODIFY == type)
            {
                itemInfo->name = uStrGetCopy(info->name);
                itemInfo->originalNum = uStrGetCopy(info->sipNumber);
                itemInfo->number = uStrGetCopy(info->sipNumber);
            }
            else if(MQTT_DEVICE_MANAGE_TYPE_DELETE == type)
            {
                itemInfo->name = uStrGetCopy(info->name);
                itemInfo->originalNum = uStrGetCopy(info->sipNumber);
            }
            else
            {
                //do nothing
            }
            uListAppend(dsskeySpeedDialInfoList,itemInfo);
            dsskeyUpdateMemorySpeedDial(dsskeySpeedDialInfoList);
            itemInfo = uListRemove(dsskeySpeedDialInfoList,0);
            if(itemInfo->name)
            {   
                uFree(itemInfo->name);
                itemInfo->name = NULL;
            }
            if(itemInfo->originalNum)
            {   
                uFree(itemInfo->originalNum);
                itemInfo->originalNum = NULL;
            }
            if(itemInfo->number)
            {   
                uFree(itemInfo->number);
                itemInfo->number = NULL;
            }
            uFree(itemInfo);
            itemInfo = NULL;
        }
        uListUninit(dsskeySpeedDialInfoList);
        dsskeySpeedDialInfoList = NULL;
    }
    return OK;
}

status_t mqttFanvilManagerHandler(mqttDeviceManagerInfo_t *info)
{
    int32_t doorNum = 0;
    doorNum = sysInfoGetDoorNums();
    logDebug(mqttFanvilLogName, "[%s] doorNum = [%d] info->type = [%d] info->sipNumber = [%s] info->name = [%s] info->nameOld = [%s]\n", 
                        __FUNCTION__,doorNum,info->type,info->sipNumber,info->name,info->nameOld);
    if(0 == doorNum)
    {
        if(DEVICE_CLIENT_DOOR_PHONE == info->type)
        {
            mqttFanvilAddContact(info);
            if(TRUE == gIpcamreaListEnable)
            {
                mqttFanvilIpcameraListAdd(info);
            }
            else
            {
                mqttFanvilRtspStreamHandler(info,MQTT_DEVICE_MANAGE_TYPE_ADD);
            }
        }
        else if(DEVICE_CLIENT_APP == info->type)
        {
            mqttFanvilAddContact(info);
        }
        else
        {
            //do nothing
        }
    }
    else
    {
        if(DEVICE_CLIENT_INDOORS == info->type || DEVICE_CLIENT_APP == info->type)
        {
            mqttFanvilDssKeyHandler(info,MQTT_DEVICE_MANAGE_TYPE_ADD);
        }
        else
        {
            //do nothing
        }
    }

    return OK;
}

status_t mqttFanvilManagerHandlerModify(mqttDeviceManagerInfo_t *info)
{
    int32_t doorNum = 0;
    doorNum = sysInfoGetDoorNums();
    logDebug(mqttFanvilLogName, "[%s] doorNum = [%d] info->type = [%d] info->sipNumber = [%s] info->name = [%s] info->nameOld = [%s]\n", 
                        __FUNCTION__,doorNum,info->type,info->sipNumber,info->name,info->nameOld);
    if(0 == doorNum)
    {
        if(DEVICE_CLIENT_DOOR_PHONE == info->type)
        {
            mqttFanvilModifyContact(info);
            if(TRUE == gIpcamreaListEnable)
            {
                logWarn(mqttFanvilLogName, "[%s]ipcamera list modify not handle.\n", __FUNCTION__);
            }
            else
            {
                mqttFanvilRtspStreamHandler(info,MQTT_DEVICE_MANAGE_TYPE_MODIFY);
            }
        }
        else if(DEVICE_CLIENT_APP == info->type)
        {
            mqttFanvilModifyContact(info);
        }
        else
        {
            //do nothing
        }
    }
    else
    {
        if(DEVICE_CLIENT_INDOORS == info->type || DEVICE_CLIENT_APP == info->type)
        {
            mqttFanvilDssKeyHandler(info,MQTT_DEVICE_MANAGE_TYPE_MODIFY);
        }
        else
        {
            //do nothing
        }
    }
    return OK;
}

status_t mqttFanvilManagerHandlerDelete(mqttDeviceManagerInfo_t *info)
{
    int32_t doorNum = 0;
    doorNum = sysInfoGetDoorNums();

    if(NULL == info)
    {
        logError(mqttFanvilLogName, "%s info is NULL!", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFanvilLogName, "[%s] doorNum = [%d] info->type = [%d] info->sipNumber = [%s] info->name = [%s] info->nameOld = [%s]\n", 
                        __FUNCTION__,doorNum,info->type,info->sipNumber,info->name,info->nameOld);
    if(0 == doorNum)
    {
        if(DEVICE_CLIENT_DOOR_PHONE == info->type)
        {
            mqttFanvilDeleteContact(info);
            if(TRUE == gIpcamreaListEnable)
            {
                mqttFanvilIpcameraListDelete(info);
            }
            else
            {
                mqttFanvilRtspStreamHandler(info,MQTT_DEVICE_MANAGE_TYPE_DELETE);
            }
            
        }
        else if(DEVICE_CLIENT_APP == info->type)
        {
            mqttFanvilDeleteContact(info);
        }
        else
        {
            //do nothing
        }
    }
    else
    {
        if(DEVICE_CLIENT_INDOORS == info->type || DEVICE_CLIENT_APP == info->type)
        {
            mqttFanvilDssKeyHandler(info,MQTT_DEVICE_MANAGE_TYPE_DELETE);
        }
        else
        {
            //do nothing
        }
    }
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
    if(MQTT_FV_MSG_TYPE_EGS_CSV_SET == msgInfo.type)
    {
        ackMsg = fvCommonAckCreate(&msgInfo);
    }
    else
    {
        ackMsg = fvCommonAckCreate(&msgInfo);
    }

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
        snprintf(sms.contactName, MAX_SMS_ITEM_LEN, "%s", "");
        snprintf(sms.number, MAX_SMS_ITEM_LEN, "%s", msgInfo.u.notifyInfo.title);
        sms.time = nowTime;
        snprintf(sms.msg, MAX_SMS_ITEM_MSG_LEN, "%s", msgInfo.u.notifyInfo.content);
        sms.type = SMS_RECEIVED;
        sms.flag = SEND_FAILED_OR_UNREAD;
        sms.line = 1;

        addSms(&sms);
        pfmSmsMissedInform();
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

status_t mqttFanvilOpenlogSend(mqtt_client_t *client, mqttOpenlogInfo_t *openInfo)
{
    char *msg = NULL;
    mqtt_message_t mqttMsg;
    mqtt_error_t ret = MQTT_FAILED_ERROR;

    logDebug(mqttFanvilLogName, "%s !\n", __FUNCTION__);
    
    msg = fvOpenlogMsgCreate(openInfo);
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