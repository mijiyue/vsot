#include "mqttConfig.h"
#include "mqttApi.h"
#include "mqttMain.h"
#include "mqttclient.h"
#include "mqttApi.h"
#include "mqttFanvil.h"
#include "cJSON.h"
#include "logApi.h"
#include "nmApi.h"
#include "nc.h"
#include "configItemDefine.h"
#include "mqttMsgIdList.h"
#include "pmProtocol.h"
#include "pfmLine.h"
#include "uString.h"
#include "uMem.h"
#include "vSotConfigItem.h"
#include "propApi.h"
#include "mtApi.h"
#include "lb.h"
#include "sysInfoApi.h"
#include "sipApi.h"
#include "uBase64.h"
#include "uEvent.h"
#include "uAsyncCall.h"
#include "curl_client.h"
#include "uSocket.h"
#include "osaSystem.h"
#include "egsApi.h"
#include "securityApi.h"
#include "uTimer.h"

#include <unistd.h>
#include <openssl/aes.h>
#include <openssl/evp.h>
#include <openssl/bio.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <sys/stat.h>

#define FV_SERVER_VERSION         "1.0.0"
#define FV_MANUFACTURER           "fanvil"

#define FV_JSON_KEY_VERSION       "version"
#define FV_JSON_KEY_MSG_TYPE      "msgType"
#define FV_JSON_KEY_MSG_ID        "msgId"
#define FV_JSON_KEY_CURRENT_TIME  "currentTime"
#define FV_JSON_KEY_DATA          "data"
#define FV_JSON_KEY_MAC           "mac"
#define FV_JSON_KEY_MANUFACTURER  "manufacturer"
#define FV_JSON_KEY_SERIAL_NUM    "serialNumber"
#define FV_JSON_KEY_MODEL         "model"
#define FV_JSON_KEY_HW_VERSION    "hardwareVersion"
#define FV_JSON_KEY_SOFT_VERSION  "softVersion"
#define FV_JSON_KEY_PRIVATE_IP    "privateIp"
#define FV_JSON_KEY_PROTOCOL_TYPE "protocolType"
#define FV_JSON_KEY_NETMASK       "subnetMask"
#define FV_JSON_KEY_GATEWAY       "gateway"
#define FV_JSON_KEY_DNS           "dns"
#define FV_JSON_KEY_USER          "user"
#define FV_JSON_KEY_DOORS         "doors"
#define FV_JSON_KEY_OUTPUTS       "outputs"
#define FV_JSON_KEY_INDEXES       "indexes"
#define FV_JSON_KEY_STATE         "state"
#define FV_JSON_KEY_INDEX         "index"
#define FV_JSON_KEY_ACTION        "action"
#define FV_JSON_KEY_RESULT        "result"
#define FV_JSON_KEY_REASON        "reason"
#define FV_JSON_KEY_URL           "url"
#define FV_JSON_KEY_USER_ID       "userId"
#define FV_JSON_KEY_USER_IDS      "userIds"
#define FV_JSON_KEY_TYPE          "type"
#define FV_JSON_KEY_DATA_TYPE     "dataType" //1.增量 2.全量
#define FV_JSON_KEY_NAME          "name"
#define FV_JSON_KEY_INFO          "info"
#define FV_JSON_KEY_NUMBER        "number"
#define FV_JSON_KEY_PWD           "password"
#define FV_JSON_KEY_PWD_TYPE      "pwdType"
#define FV_JSON_KEY_FLOORS        "floors"
#define FV_JSON_KEY_REFID         "refid"
#define FV_JSON_KEY_STATUS        "status"
#define FV_JSON_KEY_RELAY         "relay"
#define FV_JSON_KEY_TIME          "time"
#define FV_JSON_KEY_TIMES         "times"
#define FV_JSON_KEY_LOCATION      "location"
#define FV_JSON_KEY_PERIOD        "period"
#define FV_JSON_KEY_CODE          "code"
#define FV_JSON_KEY_FORMAT_TYPE   "formatType"
#define FV_JSON_KEY_START_TIME    "startTime"
#define FV_JSON_KEY_END_TIME      "endTime"
#define FV_JSON_KEY_KEY           "key"
#define FV_JSON_KEY_VALUE         "value"
#define FV_JSON_KEY_EXTRA         "extra"
#define FV_JSON_KEY_EVENT_CODE    "eventCode"
#define FV_JSON_KEY_USERNAME      "username"
#define FV_JSON_KEY_DESC          "desc"
#define FV_JSON_KEY_ALARM_TIME    "alarmTime"
#define FV_JSON_KEY_DEVICE_NAME   "deviceName"
#define FV_JSON_KEY_DEVICE_STATUS "deviceStatus"
#define FV_JSON_KEY_DEVICE_LAST_TIME    "deviceLastTime"
#define FV_JSON_KEY_SIP_NUMBER    "sipNumber"
#define FV_JSON_KEY_DEVICE_TYPE   "deviceType"
#define FV_JSON_KEY_RELAY_TOTAL   "relayTotal"
#define FV_JSON_KEY_RTSP_STREAM   "rtspStream"
#define FV_JSON_KEY_ALLOW_MONITOR_DEVICE "allowMonitorDevice"
#define FV_JSON_KEY_APP_TYPE      "appType"

#define FV_JSON_KEY_LIFT_LIST     "liftList"
#define FV_JSON_KEY_SERVER_IP     "serverIp"
#define FV_JSON_KEY_SERVER_PORT   "serverPort"
#define FV_JSON_KEY_LIFT_ENABLE   "liftEnable"
#define FV_JSON_KEY_USER_NAME     "userName"
#define FV_JSON_KEY_PASSWD        "passwd"
#define FV_JSON_KEY_FLOOR_NO_PARAMETER            "floorNoParameter"
#define FV_JSON_KEY_URL_TO_TRIGER_SPECIFIC_FLOOR  "urlToTrigerSpecificFloor"
#define FV_JSON_KEY_URL_TO_TRIGER_ALL_FLOORS      "urlToTrigerAllFloors"
#define FV_JSON_KEY_URL_TO_CLOSE_ALL_FLOORS       "urlToCloseAllFloors"
#define FV_JSON_KEY_BEGIN_FLOOR                   "beginFloor"
#define FV_JSON_KEY_DEVICE_LOCATION               "deviceLocation"
#define FV_JSON_KEY_OPEN_TIME                     "openTime"
#define FV_JSON_KEY_LABEL                         "label"


#define FV_JSON_KEY_UPLOAD_URL     "uploadUrl"
#define FV_JSON_KEY_LOG_LEVEL      "level"
#define FV_JSON_KEY_FILE_TYPE      "fileType"
#define FV_JSON_KEY_DST_HOST       "dstHost"

#define FV_JSON_KEY_SYS_INFO           "sysInfo"
#define FV_JSON_KEY_ACCOUNT_INFO       "accountInfo"
#define FV_JSON_KEY_NETWORK_MODE       "networkMode"
#define FV_JSON_KEY_SIP_LINE           "sipLine"
#define FV_JSON_KEY_SIP_STATUS         "status"
#define FV_JSON_KEY_SIP_USER           "sipUser"
#define FV_JSON_KEY_SIP_USERNAME       "userName"
#define FV_JSON_KEY_SIP_DISPLAY_NAME   "displayName"
#define FV_JSON_KEY_SIP_SERVER_ADDR    "serverAddr"

#define FV_JSON_KEY_ID             "id"
#define FV_JSON_KEY_CONTENT        "content"
#define FV_JSON_KEY_CREATE_TIME    "createTime"
#define FV_JSON_KEY_TITLE          "title"

#define FV_JSON_KEY_SKILLS                      "skills"
#define FV_JSON_KEY_SKILLS_FACE                 "face"
#define FV_JSON_KEY_SKILLS_BLUETOOTH            "bluetooth"
#define FV_JSON_KEY_SKILLS_ARMING               "arming"
#define FV_JSON_KEY_SKILLS_DTMF                 "dtmf"
#define FV_JSON_KEY_SKILLS_RELAYNO              "relayNO"
#define FV_JSON_KEY_ARMING_MODE                 "armingMode"
#define FV_JSON_KEY_UID                         "uid"
#define FV_JSON_KEY_CHANNEL_NAME                "channelName"
#define FV_JSON_KEY_REJOIN                      "rejoin"
#define FV_JSON_KEY_CONNECT_ID                  "connectId"
#define FV_JSON_KEY_REMOTE_NUMBER               "remoteNumber"
#define FV_JSON_KEY_SIP_BODY                    "sipBody"
#define FV_JSON_KEY_SIP_FROM                    "from"
#define FV_JSON_KEY_SIP_TO                      "to"
#define FV_JSON_KEY_CALL_ID                     "callId"              //call id
#define FV_JSON_KEY_SIP_TYPE                    "sipType"              //sip 消息类型

#define FV_JSON_KEY_PID                         "pid"
#define FV_JSON_KEY_UUID                        "uuid"
#define FV_JSON_KEY_AID                         "aid"
#define FV_JSON_KEY_RAW_DATA                    "rawData"
#define FV_JSON_KEY_RTC_TOKEN                   "rtcToken"
#define FV_JSON_KEY_EXPIRE_SECOND               "expireSecond"
#define FV_JSON_KEY_GROUP_MEMBERS               "groupMembers"
#define FV_JSON_KEY_CALL_NUMBER                 "callNumber"
#define FV_JSON_KEY_GROUP_CALL_NUMBER           "groupCallNumber"
#define FV_JSON_KEY_GROUP_MACS                  "groupMacs"
#define FV_JSON_KEY_GROUP_IPS                   "groupIps"
#define FV_JSON_KEY_GROUP_TYPES                 "groupTypes"
#define FV_JSON_KEY_GROUP_MODIFY_MACS           "modifyMacs"
#define FV_JSON_KEY_GROUP_CALL_MODIFY           "modify"
#define FV_JSON_KEY_GROUP_NAMES                 "groupNames"
#define FV_JSON_KEY_GROUP_DEV_TYPES             "groupDevTypes"
#define FV_JSON_KEY_GROUP_CONTACTS              "groupContacts"
#define FV_JSON_KEY_UNIT_NAME                   "unitName"
#define FV_JSON_KEY_UNIT_NUMBER                 "unitNumber"
#define FV_JSON_KEY_IP                          "ip"
#define FV_JSON_KEY_EGS_DOORS                   "egsDoors"

#define FV_JSON_KEY_CALLER_NUMBER             "callerNumber"          //通话主叫号码
#define FV_JSON_KEY_ANSWER_NUMBER           "answerNumber"          //通话被叫号码
#define FV_JSON_KEY_START_STAMP             "startStamp"            //通话开始时间
#define FV_JSON_KEY_DURATION                "duration"              //通话时长
#define FV_JSON_KEY_HANGUP_CAUSE            "hangupCause"           //挂断原因
#define FV_JSON_KEY_CALL_TYPE               "callType"              //通话类型
#define FV_JSON_KEY_PRODUCT_ID               "productId"              //设备pid
#define FV_JSON_KEY_SUPPORT_KIT              "supportKit"              //是否支持套装
#define FV_JSON_KEY_CALL_MODE               "callMode"              //呼叫模式
#define FV_JSON_KEY_CALL_SEQUENCE           "callSequence"          //呼叫顺序
#define FV_JSON_KEY_ENABLE                  "enable"                //
#define FV_JSON_KEY_MODE                    "mode"                  //布防模式

#define FV_JSON_KEY_FRP_STATE              "frpState"
#define FV_JSON_KEY_SUBDOMAIN              "subdomain"
#define FV_JSON_KEY_CONFIG                 "config"

#define FV_JSON_KEY_DOOR_USERNAME      "doorUsername"
#define FV_JSON_KEY_DOOR_PASSWORD      "doorPassword"

#define FCMS_PNP_FDDP_KEY_HTTP_PORT    "httpPort"
#define FV_JSON_KEY_EGS_DOORS          "egsDoors"

#define FV_JSON_KEY_DOOR_NO           "doorNo"
#define FV_JSON_KEY_DOOR_NAME         "doorName"
#define FV_JSON_KEY_DTMF              "dtmf"

#define FV_JSON_KEY_DOOR_OPEN_TYPE      "openType"

#define FV_JSON_KEY_BLUETOOTH_MAC      "bluetoothMac"

#define FV_JSON_MSG_TYPE_REGISTER      "register"

#define FV_JSON_MSG_TYPE_INFORM        "inform"
#define FV_JSON_MSG_TYPE_INFORM_ACK    "inform_ack"
#define FV_JSON_MSG_TYPE_ALARM_REPORT  "alarmReport"
#define FV_JSON_MSG_TYPE_ALARM_RESET   "alarm_device_reset"
#define FV_JSON_MSG_TYPE_CALL_LOGS_UP  "call_logs_up"

#define FV_JSON_MSG_TYPE_DOOR_ACT      "door_act"
#define FV_JSON_MSG_TYPE_DOOR_ACK      "door_ack"

#define FV_JSON_MSG_TYPE_ALARM_HANDLE_ACT     "alarm_handle_act"
#define FV_JSON_MSG_TYPE_ALARM_HANDLE_ACK     "alarm_handle_ack"

#define FV_JSON_MSG_TYPE_REBOOT_ACT    "reboot_act"
#define FV_JSON_MSG_TYPE_REBOOT_ACK    "reboot_ack"

#define FV_JSON_MSG_TYPE_RESET_ACT     "reset_act"
#define FV_JSON_MSG_TYPE_RESET_ACK     "reset_ack"

#define FV_JSON_MSG_TYPE_OTA_ACT       "ota_act"
#define FV_JSON_MSG_TYPE_OTA_ACK       "ota_ack"

#define FV_JSON_MSG_TYPE_TIMES_ACT     "times_set_act"
#define FV_JSON_MSG_TYPE_TIMES_ACK     "times_set_ack"

#define FV_JSON_MSG_TYPE_EGS_ACT       "egs_set_act"
#define FV_JSON_MSG_TYPE_EGS_ACK       "egs_set_ack"

#define FV_JSON_MSG_TYPE_EGS_CSV_ACT       "egs_set_csv_act"
#define FV_JSON_MSG_TYPE_EGS_CSV_ACK       "egs_set_csv_ack"

#define FV_JSON_MSG_TYPE_DEVICE_MANAGE_ADD_ACT "device_manage_add_act"
#define FV_JSON_MSG_TYPE_DEVICE_MANAGE_ADD_ACK "device_manage_add_ack"

#define FV_JSON_MSG_TYPE_PUBLIC_EGS_ADD_ACT     "public_egs_add_act"
#define FV_JSON_MSG_TYPE_PUBLIC_EGS_ADD_ACK     "public_egs_add_ack"

#define FV_JSON_MSG_TYPE_PUBLIC_EGS_DELETE_ACT  "public_egs_delete_act"
#define FV_JSON_MSG_TYPE_PUBLIC_EGS_DELETE_ACK  "public_egs_delete_ack"

#define FV_JSON_MSG_TYPE_DEVICE_MANAGE_DELETE_ACT "device_manage_delete_act"
#define FV_JSON_MSG_TYPE_DEVICE_MANAGE_DELETE_ACK "device_manage_delete_ack"

#define FV_JSON_MSG_TYPE_DEVICE_MANAGE_MODIFY_ACT "device_manage_modify_act"
#define FV_JSON_MSG_TYPE_DEVICE_MANAGE_MODIFY_ACK "device_manage_modify_ack"

#define FV_JSON_MSG_TYPE_DEVICE_BLUETOOTH_SET_ACT "bluetooth_set_act"
#define FV_JSON_MSG_TYPE_DEVICE_BLUETOOTH_SET_ACK "bluetooth_set_ack"

#define FV_JSON_MSG_TYPE_GROUP_CALL_RULE_ACT        "group_call_rule_act"
#define FV_JSON_MSG_TYPE_GROUP_CALL_RULE_ACK        "group_call_rule_ack"
#define FV_JSON_MSG_TYPE_GROUP_CONTACTS_ACT         "group_contacts_act"
#define FV_JSON_MSG_TYPE_GROUP_CONTACTS_ACK         "group_contacts_ack"

#define FV_JSON_MSG_TYPE_CFG_ACT     "cfg_act"
#define FV_JSON_MSG_TYPE_CFG_ACK     "cfg_ack"

#define FV_JSON_MSG_TYPE_SCREENSHOT_ACT "screenshot_act"
#define FV_JSON_MSG_TYPE_SCREENSHOT_ACK "screenshot_ack"

#define FV_JSON_MSG_TYPE_UPLOAD_CFG_ACT "upload_cfg_act"
#define FV_JSON_MSG_TYPE_UPLOAD_CFG_ACK "upload_cfg_ack"

#define FV_JSON_MSG_TYPE_GET_INFO_ACT   "get_info_act"
#define FV_JSON_MSG_TYPE_GET_INFO_ACK   "get_info_ack"

#define FV_JSON_MSG_TYPE_PING_START_ACT "ping_start_act"
#define FV_JSON_MSG_TYPE_PING_START_ACK "ping_start_ack"
#define FV_JSON_MSG_TYPE_PING_STOP_ACT  "ping_stop_act"
#define FV_JSON_MSG_TYPE_PING_STOP_ACK  "ping_stop_ack"

#define FV_JSON_MSG_TYPE_TRACEROUTE_START_ACT "traceroute_start_act"
#define FV_JSON_MSG_TYPE_TRACEROUTE_START_ACK "traceroute_start_ack"
#define FV_JSON_MSG_TYPE_TRACEROUTE_STOP_ACT  "traceroute_stop_act"
#define FV_JSON_MSG_TYPE_TRACEROUTE_STOP_ACK  "traceroute_stop_ack"

#define FV_JSON_MSG_TYPE_PCAP_START_ACT "pcap_start_act"
#define FV_JSON_MSG_TYPE_PCAP_START_ACK "pcap_start_ack"
#define FV_JSON_MSG_TYPE_PCAP_STOP_ACT  "pcap_stop_act"
#define FV_JSON_MSG_TYPE_PCAP_STOP_ACK  "pcap_stop_ack"

#define FV_JSON_MSG_TYPE_LOG_START_ACT "log_start_act"
#define FV_JSON_MSG_TYPE_LOG_START_ACK "log_start_ack"
#define FV_JSON_MSG_TYPE_LOG_STOP_ACT  "log_stop_act"
#define FV_JSON_MSG_TYPE_LOG_STOP_ACK  "log_stop_ack"

#define FV_JSON_MSG_TYPE_MSG_PUSH "msg_push"

#define FV_JSON_MSG_TYPE_TOKEN_ACT          "token_act"
#define FV_JSON_MSG_TYPE_TOKEN_ACK          "token_ack"

#define FV_JSON_MSG_TYPE_RINO_INFO_ACT          "rinoInfoAct"
#define FV_JSON_MSG_TYPE_RINO_INFO_ACK          "rinoInfoAcK"

#define FV_JSON_MSG_TYPE_CHANNEL_CHANGE          "channelChange"
#define FV_JSON_MSG_TYPE_APP_ONLINE              "appOnline"
#define FV_JSON_MSG_TYPE_INFO_CHANGE             "info_change"
#define FV_JSON_MSG_TYPE_DEVICE_INFO_CHANGE_NOTIFY      "device_info_change_notify"
#define FV_JSON_MSG_TYPE_CALL_MODE_NOTIFY        "call_mode_notify"
#define FV_JSON_MSG_TYPE_CALL_MODE_NOTIFY_ACK        "call_mode_notify_ack"
#define FV_JSON_MSG_TYPE_CALL_SEQUENCE_NOTIFY    "call_sequence_notify"
#define FV_JSON_MSG_TYPE_CALL_SEQUENCE_NOTIFY_ACK    "call_sequence_notify_ack"
#define FV_JSON_MSG_TYPE_ARMING_INFO_UP           "arming_info_up"

#define FV_JSON_MSG_TYPE_DEVICE_ARMING_ACT          "device_arming_act"
#define FV_JSON_MSG_TYPE_DEVICE_ARMING_ACK          "device_arming_ack"

#define FV_JSON_MSG_TYPE_FRP_ENABLE_ACK          "device_frp_enable_ack"

#define FV_JSON_MSG_TYPE_LIFT_CONTROL_CONFIG_ACT          "ec_config_act"
#define FV_JSON_MSG_TYPE_LIFT_CONTROL_CONFIG_ACK          "ec_config_ack"

#define FV_JSON_MSG_TYPE_DOOR_OPEN_TYPE_ACT          "door_open_type_act"
#define FV_JSON_MSG_TYPE_DOOR_OPEN_TYPE_ACK          "door_open_type_ack"

#define FV_JSON_MSG_TYPE_IPC_CAMERA_SET_ACT          "ipc_camera_set_act"
#define FV_JSON_MSG_TYPE_IPC_CAMERA_SET_ACK          "ipc_camera_set_ack"

#define FV_JSON_MSG_TYPE_RELAY_SET_ACT          "relay_set_act"
#define FV_JSON_MSG_TYPE_RELAY_SET_ACK          "relay_set_ack"
#define FV_JSON_MSG_TYPE_RELAY_GET_ACT          "relay_get_act"
#define FV_JSON_MSG_TYPE_RELAY_GET_ACK          "relay_get_ack"

#define MQTT_RTSP_PREFIX	                     "rtsp://"

#define MQTT_EGS_RELAY_MAX  4
#define MQTT_EGS_RELAY_LEN  4

#define MQTT_BLE_MAC_RETRY_MAX 3

#define MQTT_MT_REUPDATE_TIME 60

/**
 * @brief 获取时间戳转为字符串
 * 
 */
#define GET_TIME_TO_STR(time, mac, bufTime) do {\
        memset(bufTime,0,sizeof(bufTime));\
		gettimeofday(&time,NULL);\
        snprintf(bufTime,sizeof(bufTime),"dev_%s_%ld%ld",mac,time.tv_sec,time.tv_usec);\
	} while (0)

#define VSOT_MQTT_PID_LENGTH                  4

/**
 * @brief egs profile 时间类型
*/
typedef enum
{
    MQTT_EGS_PROFILE_FORMAT_TYPE_UNKNOW = 0,
    MQTT_EGS_PROFILE_FORMAT_TYPE_V1,
    MQTT_EGS_PROFILE_FORMAT_TYPE_V2,
}mqttEgsProfileFormatType_e;

typedef struct {
    mtRequestInfo_t requestInfo;
    int32_t downloadCount;
    int32_t timerId;
    volatile bool_t cancelled;
} mqttEgsUpdateRetryCtx_t;

STATIC SEM_ID gLockSem = NULL;
STATIC mqttEgsUpdateRetryCtx_t *gMqttEgsUpdateRetryCtx = NULL;
/* gLockSem 保护 gMqttEgsUpdateRetryCtx 指针及 ctx->cancelled / ctx->timerId 的
 * 跨线程访问。约束：mtUpdateRequest 为 BLOCKING 长调用，不得在持锁期间执行，
 * 否则会阻塞其它线程的清理路径。锁在 mqttFanvilJsonInit 中创建。 */

STATIC void mqttEgsUpdateTimeOut(void *data);

STATIC char *mqttFvJsonLogName = "mqtt.json";
STATIC mqttInfoHandleCbRegistry_t gMqttInfoHandle = {.onMqttDeviceManageHandleCb = NULL,
                                                    .onMqttGroupCalleHandleCb = NULL,
                                                    .onMqttFcmsGroupCallRuleHandleCb = NULL,
                                                    .onMqttCallModeSetCb = NULL,
                                                    .onMqttBaseInfoChangeHandleCb = NULL,
                                                    .onMqttIpcCameraHandleCb = NULL};

STATIC void mqttUpdateLock()
{
    if (gLockSem)
    {
        semTake(gLockSem, WAIT_FOREVER);
    }
}

STATIC void mqttUpdateUnlock()
{
    if (gLockSem)
    {
        semGive(gLockSem);
    }
}

STATIC status_t fvProductIdGet(char *productId, int32_t len)
{
    if (productId == NULL || len <= 0) {
        return ERROR;
    }

    FILE *tmp_file = NULL;
    char tmp_pid[VSOT_MQTT_PID_LENGTH + 1] = {0}; 
    status_t res = OK;

    res = configItemValueGetWithLen(
        CONFIG_VSOT_MODULE_SYSINFO,
        "",
        CONFIG_VSOT_SYSINFO_PRODUCT_ID,
        tmp_pid,
        sizeof(tmp_pid)
    );

    // 如果配置获取失败或为空，则回退到读取 /etc/product
    if (res == ERROR || strlen(tmp_pid) == 0) {
        tmp_file = fopen("/etc/product", "r");
        if (tmp_file == NULL) {
            return ERROR;
        }
        if (fgets(tmp_pid, sizeof(tmp_pid), tmp_file) == NULL) {
            fclose(tmp_file);
            return ERROR;
        }
        fclose(tmp_file);

        // 移除可能的换行符 \n 或 \r
        char *p = tmp_pid;
        while (*p != '\0') {
            if (*p == '\n' || *p == '\r') {
                *p = '\0';
                break;
            }
            p++;
        }
    }
    if (strlen(tmp_pid) == 0) {
        return ERROR;
    }
    logInfo(mqttFvJsonLogName, "get file update pid is %s, tmp_pid: %s\n", __FUNCTION__, tmp_pid);
    uStrSafeCopy(productId, len, tmp_pid);
    return OK;
}

STATIC void fvCurTimeGet(char *buf, int32_t size)
{
    time_t now;
    struct tm *tm;

    now = time(NULL);
    tm = localtime(&now);
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", tm);
}

STATIC void fvTransformTimeGet(char *buf, int32_t size, time_t now)
{
    struct tm *tm;

    tm = localtime(&now);
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", tm);
}


const char *fvMsgTypeStrGet(mqttFvMsgType_e type)
{
    switch(type)
    {
        case MQTT_FV_MSG_TYPE_DOOR_ACTION:       return FV_JSON_MSG_TYPE_DOOR_ACT;
        case MQTT_FV_MSG_TYPE_REBOOT:            return FV_JSON_MSG_TYPE_REBOOT_ACT;
        case MQTT_FV_MSG_TYPE_RESET:             return FV_JSON_MSG_TYPE_RESET_ACT;
        case MQTT_FV_MSG_TYPE_OTA:               return FV_JSON_MSG_TYPE_OTA_ACT;
        case MQTT_FV_MSG_TYPE_TIMES_SET:         return FV_JSON_MSG_TYPE_TIMES_ACT;
        case MQTT_FV_MSG_TYPE_EGS_SET:           return FV_JSON_MSG_TYPE_EGS_ACT;
        case MQTT_FV_MSG_TYPE_EGS_CSV_SET:       return FV_JSON_MSG_TYPE_EGS_CSV_ACT;
        case MQTT_FV_MSG_TYPE_CFG:               return FV_JSON_MSG_TYPE_CFG_ACT;
        case MQTT_FV_MSG_TYPE_BLUETOOTH_SET:     return FV_JSON_MSG_TYPE_DEVICE_BLUETOOTH_SET_ACT;

        case MQTT_FV_MSG_TYPE_SCREENSHOT:        return FV_JSON_MSG_TYPE_SCREENSHOT_ACT;
        case MQTT_FV_MSG_TYPE_UPLOAD_CFG:        return FV_JSON_MSG_TYPE_UPLOAD_CFG_ACT;
        case MQTT_FV_MSG_TYPE_GET_INFO:          return FV_JSON_MSG_TYPE_GET_INFO_ACT;
        case MQTT_FV_MSG_TYPE_PING_START:        return FV_JSON_MSG_TYPE_PING_START_ACT;
        case MQTT_FV_MSG_TYPE_PING_STOP:         return FV_JSON_MSG_TYPE_PING_STOP_ACT;
        case MQTT_FV_MSG_TYPE_TRACEROUTE_START:  return FV_JSON_MSG_TYPE_TRACEROUTE_START_ACT;
        case MQTT_FV_MSG_TYPE_TRACEROUTE_STOP:   return FV_JSON_MSG_TYPE_TRACEROUTE_STOP_ACT;
        case MQTT_FV_MSG_TYPE_PCAP_START:        return FV_JSON_MSG_TYPE_PCAP_START_ACT;
        case MQTT_FV_MSG_TYPE_PCAP_STOP:         return FV_JSON_MSG_TYPE_PCAP_STOP_ACT;
        case MQTT_FV_MSG_TYPE_LOG_START:         return FV_JSON_MSG_TYPE_LOG_START_ACT;
        case MQTT_FV_MSG_TYPE_LOG_STOP:          return FV_JSON_MSG_TYPE_LOG_STOP_ACT;

        case MQTT_FV_MSG_TYPE_MSG_PUSH:          return FV_JSON_MSG_TYPE_MSG_PUSH;
        case MQTT_FV_MSG_TYPE_DEVICE_MANAGE_ADD:     return FV_JSON_MSG_TYPE_DEVICE_MANAGE_ADD_ACT;
        case MQTT_FV_MSG_TYPE_DEVICE_MANAGE_DELETE:     return FV_JSON_MSG_TYPE_DEVICE_MANAGE_DELETE_ACT;
        case MQTT_FV_MSG_TYPE_DEVICE_MANAGE_MODIFY:     return FV_JSON_MSG_TYPE_DEVICE_MANAGE_MODIFY_ACT;
        case MQTT_FV_MSG_TYPE_ALARM_HANDLE:      return FV_JSON_MSG_TYPE_ALARM_HANDLE_ACT;
        case MQTT_FV_MSG_TYPE_INFORM_ACK:        return FV_JSON_MSG_TYPE_INFORM_ACK;
        case MQTT_FV_MSG_TYPE_TOKEN_ACK:         return FV_JSON_MSG_TYPE_TOKEN_ACK;
        case MQTT_FV_MSG_TYPE_GROUP_CALL_RULE:         return FV_JSON_MSG_TYPE_GROUP_CALL_RULE_ACT;
        case MQTT_FV_MSG_TYPE_GROUP_CONTACTS:          return FV_JSON_MSG_TYPE_GROUP_CONTACTS_ACT;
        case MQTT_FV_MSG_TYPE_RINO_INFO_ACK:         return FV_JSON_MSG_TYPE_RINO_INFO_ACK;
        case MQTT_FV_MSG_TYPE_APP_ONLINE:         return FV_JSON_MSG_TYPE_APP_ONLINE;
        case MQTT_FV_MSG_TYPE_INFO_CHANGE_NOTIFY:   return FV_JSON_MSG_TYPE_DEVICE_INFO_CHANGE_NOTIFY;
        case MQTT_FV_MSG_TYPE_CALL_MODE_NOTIFY:      return FV_JSON_MSG_TYPE_CALL_MODE_NOTIFY;
        case MQTT_FV_MSG_TYPE_CALL_SEQUENCE_NOTIFY:  return FV_JSON_MSG_TYPE_CALL_SEQUENCE_NOTIFY;
        case MQTT_FV_MSG_TYPE_ALARM_ZONE_SET:     return FV_JSON_MSG_TYPE_DEVICE_ARMING_ACT;
        case MQTT_FV_MSG_TYPE_PUBLIC_EGS_ADD:            return FV_JSON_MSG_TYPE_PUBLIC_EGS_ADD_ACT;
        case MQTT_FV_MSG_TYPE_PUBLIC_EGS_DELETE:         return FV_JSON_MSG_TYPE_PUBLIC_EGS_DELETE_ACT;
        case MQTT_FV_MSG_TYPE_DOOR_OPEN_TYPE:         return FV_JSON_MSG_TYPE_DOOR_OPEN_TYPE_ACT;
        case MQTT_FV_MSG_TYPE_IPC_CAMERA_SET:         return FV_JSON_MSG_TYPE_IPC_CAMERA_SET_ACT;
        case MQTT_FV_MSG_TYPE_RELAY_SET:              return FV_JSON_MSG_TYPE_RELAY_SET_ACT;
        case MQTT_FV_MSG_TYPE_RELAY_GET:              return FV_JSON_MSG_TYPE_RELAY_GET_ACT;

        default:                                 return "";
    }    
}

const char *fvMsgTypeAckGet(mqttFvMsgType_e type)
{
    switch(type)
    {
        case MQTT_FV_MSG_TYPE_DOOR_ACTION:       return FV_JSON_MSG_TYPE_DOOR_ACK;
        case MQTT_FV_MSG_TYPE_REBOOT:            return FV_JSON_MSG_TYPE_REBOOT_ACK;
        case MQTT_FV_MSG_TYPE_RESET:             return FV_JSON_MSG_TYPE_RESET_ACK;
        case MQTT_FV_MSG_TYPE_OTA:               return FV_JSON_MSG_TYPE_OTA_ACK;
        case MQTT_FV_MSG_TYPE_TIMES_SET:         return FV_JSON_MSG_TYPE_TIMES_ACK;
        case MQTT_FV_MSG_TYPE_EGS_SET:           return FV_JSON_MSG_TYPE_EGS_ACK;
        case MQTT_FV_MSG_TYPE_EGS_CSV_SET:       return FV_JSON_MSG_TYPE_EGS_CSV_ACK;
        case MQTT_FV_MSG_TYPE_CFG:               return FV_JSON_MSG_TYPE_CFG_ACK;
        case MQTT_FV_MSG_TYPE_BLUETOOTH_SET:     return FV_JSON_MSG_TYPE_DEVICE_BLUETOOTH_SET_ACK;

        case MQTT_FV_MSG_TYPE_SCREENSHOT:        return FV_JSON_MSG_TYPE_SCREENSHOT_ACK;
        case MQTT_FV_MSG_TYPE_UPLOAD_CFG:        return FV_JSON_MSG_TYPE_UPLOAD_CFG_ACK;
        case MQTT_FV_MSG_TYPE_GET_INFO:          return FV_JSON_MSG_TYPE_GET_INFO_ACK;
        case MQTT_FV_MSG_TYPE_PING_START:        return FV_JSON_MSG_TYPE_PING_START_ACK;
        case MQTT_FV_MSG_TYPE_PING_STOP:         return FV_JSON_MSG_TYPE_PING_STOP_ACK;
        case MQTT_FV_MSG_TYPE_TRACEROUTE_START:  return FV_JSON_MSG_TYPE_TRACEROUTE_START_ACK;
        case MQTT_FV_MSG_TYPE_TRACEROUTE_STOP:   return FV_JSON_MSG_TYPE_TRACEROUTE_STOP_ACK;
        case MQTT_FV_MSG_TYPE_PCAP_START:        return FV_JSON_MSG_TYPE_PCAP_START_ACK;
        case MQTT_FV_MSG_TYPE_PCAP_STOP:         return FV_JSON_MSG_TYPE_PCAP_STOP_ACK;
        case MQTT_FV_MSG_TYPE_LOG_START:         return FV_JSON_MSG_TYPE_LOG_START_ACK;
        case MQTT_FV_MSG_TYPE_LOG_STOP:          return FV_JSON_MSG_TYPE_LOG_STOP_ACK;

        case MQTT_FV_MSG_TYPE_DEVICE_MANAGE_ADD:     return FV_JSON_MSG_TYPE_DEVICE_MANAGE_ADD_ACK;
        case MQTT_FV_MSG_TYPE_DEVICE_MANAGE_DELETE:     return FV_JSON_MSG_TYPE_DEVICE_MANAGE_DELETE_ACK;
        case MQTT_FV_MSG_TYPE_DEVICE_MANAGE_MODIFY:     return FV_JSON_MSG_TYPE_DEVICE_MANAGE_MODIFY_ACK;
        case MQTT_FV_MSG_TYPE_ALARM_HANDLE:      return FV_JSON_MSG_TYPE_ALARM_HANDLE_ACK;
        case MQTT_FV_MSG_TYPE_ALARM_ZONE_SET:     return FV_JSON_MSG_TYPE_DEVICE_ARMING_ACK;
        case MQTT_FV_MSG_TYPE_GROUP_CALL_RULE:         return FV_JSON_MSG_TYPE_GROUP_CALL_RULE_ACK;
        case MQTT_FV_MSG_TYPE_GROUP_CONTACTS:          return FV_JSON_MSG_TYPE_GROUP_CONTACTS_ACK;
        case MQTT_FV_MSG_TYPE_LIFT_CONTROL_CONFIG:         return FV_JSON_MSG_TYPE_LIFT_CONTROL_CONFIG_ACK;
        case MQTT_FV_MSG_TYPE_DOOR_OPEN_TYPE:         return FV_JSON_MSG_TYPE_DOOR_OPEN_TYPE_ACK;
        case MQTT_FV_MSG_TYPE_CALL_MODE_NOTIFY:             return FV_JSON_MSG_TYPE_CALL_MODE_NOTIFY_ACK;
        case MQTT_FV_MSG_TYPE_CALL_SEQUENCE_NOTIFY:         return FV_JSON_MSG_TYPE_CALL_SEQUENCE_NOTIFY_ACK;
        case MQTT_FV_MSG_TYPE_PUBLIC_EGS_ADD:                   return FV_JSON_MSG_TYPE_PUBLIC_EGS_ADD_ACK;
        case MQTT_FV_MSG_TYPE_PUBLIC_EGS_DELETE:                   return FV_JSON_MSG_TYPE_PUBLIC_EGS_DELETE_ACK;
        case MQTT_FV_MSG_TYPE_IPC_CAMERA_SET:         return FV_JSON_MSG_TYPE_IPC_CAMERA_SET_ACK;
        case MQTT_FV_MSG_TYPE_RELAY_SET:              return FV_JSON_MSG_TYPE_RELAY_SET_ACK;
        case MQTT_FV_MSG_TYPE_RELAY_GET:              return FV_JSON_MSG_TYPE_RELAY_GET_ACK;

        default:                                 return "";
    }    
}

STATIC const char *fvCallReasonStrGet(pfmCallEndReason_e type)
{
    switch(type)
    {
        case CALL_END_NORMAL:               return "NORMAL_CLEARING";
        case CALL_END_USER_REJECT:          return "CALL_REJECTED";

        default:                                 return "";
    }    
}

status_t mqttInfoHandleCbRegistry(mqttInfoHandleCbRegistry_t *infoHandle)
{
    if(NULL == infoHandle)
    {
        return ERROR;
    }
    memcpy(&gMqttInfoHandle,infoHandle,sizeof(mqttInfoHandleCbRegistry_t));
    return OK;
}

char *fvRegisterMsgCreate()
{
    cJSON *root = NULL;
    cJSON *data = NULL;
    char mac[16];
    char baseMac[64];
    char mode[MODEL_LEN_MAX] = {0};
    char pid[VSOT_MQTT_PID_LENGTH+1] = {0};
    char *msg = NULL;
    
    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    memset(baseMac, 0, sizeof(baseMac));
    uB64_ntop(mac, 12, baseMac, 64);

    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_REGISTER);
    data = cJSON_CreateObject();
    cJSON_AddStringToObject(data, FV_JSON_KEY_CODE, baseMac);
    cJSON_AddStringToObject(data, FV_JSON_KEY_VERSION, propGetSoftwareVersion());
    configItemValueGet(CONFIG_MODULE_PROP, "", CONFIG_PROP_DISPLAY_MODEL_INFO, mode);
    if (0 >= strlen(mode))
    {
        configItemValueGet(CONFIG_MODULE_PROP, "", CONFIG_PROP_MODEL_INFO, mode);
        if(0 >= strlen(mode))
        {
            snprintf(mode, MODEL_LEN_MAX, "unknown");
        }
    }
    cJSON_AddStringToObject(data, FV_JSON_KEY_MODEL, mode);
    fvProductIdGet(pid,sizeof(pid));
    cJSON_AddStringToObject(data, FV_JSON_KEY_PRODUCT_ID, pid);

    cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    
    return msg;
}

char *fvInformMsgCreate(int32_t eventCode)
{
    char *deviceName = NULL;
    struct timeval time;
    cJSON *root = NULL;
    cJSON *data = NULL;
    cJSON *skills = NULL;
    char mac[16];
    char bleMac[MAC_LEN_MAX];
    char *msg = NULL;
    char timeStr[64];
    char dnsStr[32];
    char mode[MODEL_LEN_MAX] = {0};
    int32_t netmask=0,gateway=0,activeIp=0;
    struct in_addr inetAddr;
    char itemName[64], itemValue[64];
    int32_t devType;
    int32_t doorNum = 0;
    int32_t relayNum = 0;
    int32_t faceSupport = 0;
    int32_t bluetoothSupport = 0;
    mqttFcmsAlarmMode_e alarmMode = MQTT_ALARM_MODE_NONE;
    char url[URL_LEN_MAX];
    char username[USERNAME_LEN_MAX], password[PASSWORD_LEN_MAX];
    int32_t retryCount = 0;

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_INFORM);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    GET_TIME_TO_STR(time,mac,timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, timeStr);
    data = cJSON_CreateObject();
    cJSON_AddStringToObject(data, FV_JSON_KEY_MAC, mac);
    cJSON_AddStringToObject(data, FV_JSON_KEY_MANUFACTURER, FV_MANUFACTURER);    

#ifdef HAVE_VDROID_MQTT
    configItemValueGet(CONFIG_MODULE_PROP, "", CONFIG_PROP_MODEL_INFO, mode);
#else
    configItemValueGet(CONFIG_MODULE_PROP, "", CONFIG_PROP_DISPLAY_MODEL_INFO, mode);
    if (0 >= strlen(mode))
    {
        configItemValueGet(CONFIG_MODULE_PROP, "", CONFIG_PROP_MODEL_INFO, mode);
    }
#endif

    cJSON_AddStringToObject(data, FV_JSON_KEY_MODEL, mode);
    cJSON_AddStringToObject(data, FV_JSON_KEY_SERIAL_NUM, propGetSerialNumber());
    cJSON_AddStringToObject(data, FV_JSON_KEY_HW_VERSION, propGetHardwareVersion());
    cJSON_AddStringToObject(data, FV_JSON_KEY_SOFT_VERSION, propGetSoftwareVersion());
    activeIp = nmGetActiveNonVirtualIp(&netmask);
    gateway = nmGetCurrentDefaultGateway();
    inetAddr.s_addr = activeIp;
    cJSON_AddStringToObject(data, FV_JSON_KEY_PRIVATE_IP, inet_ntoa(inetAddr));
    cJSON_AddNumberToObject(data, FV_JSON_KEY_PROTOCOL_TYPE, 1);
    inetAddr.s_addr = netmask;
    cJSON_AddStringToObject(data, FV_JSON_KEY_NETMASK, inet_ntoa(inetAddr));
    inetAddr.s_addr = gateway;
    cJSON_AddStringToObject(data, FV_JSON_KEY_GATEWAY, inet_ntoa(inetAddr));
    nmGetGetPrimerDns(NM_NET_TYPE_NONE,dnsStr, sizeof(dnsStr));
    cJSON_AddStringToObject(data, FV_JSON_KEY_DNS, dnsStr);

    cJSON_AddNumberToObject(data, FV_JSON_KEY_EVENT_CODE, eventCode);

    //新增上报:设备位置信息、热点sip号码、设备类型、rtsp、门锁数量

    //从配置项获取设备位置信息，此处先为固定的
    memset(itemValue, 0, sizeof(itemValue));
    configItemValueGetWithLen(FDDP_CONFIG_MODULE,NULL,FDDP_DEVICE_NAME, itemValue, sizeof(itemValue));
    cJSON_AddStringToObject(data, FV_JSON_KEY_DEVICE_NAME, itemValue);
    cJSON_AddNumberToObject(data, FV_JSON_KEY_DEVICE_STATUS, MQTT_CLIENT_CONNECT);
    memset(timeStr,0,sizeof(timeStr));
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(data, FV_JSON_KEY_DEVICE_LAST_TIME, timeStr);

    //从配置项获取当前的设备类型，此处先固定写为室内机
    doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    relayNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_OUTPUT_NUMS);
    if(0 == doorNum)
    {
        devType = DEVICE_CLIENT_INDOORS;
        cJSON_AddNumberToObject(data, FV_JSON_KEY_RELAY_TOTAL,relayNum);
    }
    else
    {
        devType = DEVICE_CLIENT_DOOR_PHONE;
        cJSON_AddNumberToObject(data, FV_JSON_KEY_RELAY_TOTAL,doorNum);
    }

    cJSON_AddNumberToObject(data, FV_JSON_KEY_DEVICE_TYPE, devType);

    if(DEVICE_CLIENT_DOOR_PHONE == devType)
    {
        inetAddr.s_addr = activeIp;

        configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, NULL, CONFIG_VSOT_RTSP_SERVER_USER, username, sizeof(username));

        configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, NULL, CONFIG_VSOT_RTSP_SERVER_PASSWD, password, sizeof(password));    

        memset(url, 0, sizeof(url));
        snprintf(url, sizeof(url),"rtsp://%s:%s@%s/h264/stream.live0", username, password, inet_ntoa(inetAddr));
        cJSON_AddStringToObject(data, FV_JSON_KEY_RTSP_STREAM, url);
        cJSON_AddStringToObject(data, FV_JSON_KEY_USERNAME, username);
        cJSON_AddStringToObject(data, FV_JSON_KEY_PWD, password);

        memset(itemName, 0, sizeof(itemName));
        memset(username, 0, sizeof(username));
        snprintf(itemName, sizeof(itemName), "%s%d %s", MMI_ACCOUNT_PREFIX, 1, MMI_ACCOUNT_NAME);
        configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, username, sizeof(username));

        memset(itemName, 0, sizeof(itemName));
        memset(password, 0, sizeof(password));
        snprintf(itemName, sizeof(itemName), "%s%d %s", MMI_ACCOUNT_PREFIX, 1, MMI_ACCOUNT_PASSWORD);
        configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, password, sizeof(password));

        cJSON_AddStringToObject(data, FV_JSON_KEY_DOOR_USERNAME, username);
        cJSON_AddStringToObject(data, FV_JSON_KEY_DOOR_PASSWORD, password);
    }
    if(skills = cJSON_CreateArray())
    {

        faceSupport = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_FACE);
        if(faceSupport)
        {
            cJSON_AddStringToObject(skills,"",FV_JSON_KEY_SKILLS_FACE);
        }

        bluetoothSupport = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_BLUETOOTH);
        if(bluetoothSupport)
        {
            cJSON_AddStringToObject(skills,"",FV_JSON_KEY_SKILLS_BLUETOOTH);
        }

        cJSON_AddStringToObject(skills,"",FV_JSON_KEY_SKILLS_DTMF);

        if (NULL != getModuleAlias(CONFIG_VSOT_SECURITY_MODULE))
        {
            alarmMode = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_INPUT_ALARM_MODE);
            if(MQTT_ALARM_MODE_NONE != alarmMode)
            {
                cJSON_AddStringToObject(skills, "", FV_JSON_KEY_SKILLS_ARMING);
                cJSON_AddNumberToObject(data, FV_JSON_KEY_ARMING_MODE, alarmMode);
            }
        }

        if(doorNum > 0)
        {
            cJSON_AddStringToObject(skills,"",FV_JSON_KEY_SKILLS_RELAYNO);
        }

        cJSON_AddItemToObject(data,FV_JSON_KEY_SKILLS,skills);
    }
    memset(itemValue, 0, sizeof(itemValue));
    fvProductIdGet(itemValue,sizeof(itemValue));
    cJSON_AddStringToObject(data, FV_JSON_KEY_PRODUCT_ID, itemValue);
    memset(itemValue, 0, sizeof(itemValue));
    configItemValueGetWithLen(CONFIG_UI_MODULE,NULL,CONFIG_UI_KIT_MODE, itemValue, sizeof(itemValue));
    cJSON_AddNumberToObject(data, FV_JSON_KEY_SUPPORT_KIT, atoi(itemValue));

    if(bluetoothSupport)
    {        
        memset(bleMac, 0, sizeof(bleMac));
        mqttGetEgsDeviceBluetoothMac(bleMac, sizeof(bleMac));
        while(retryCount < MQTT_BLE_MAC_RETRY_MAX && 0 == strlen(bleMac))
        {
            logInfo(mqttFvJsonLogName, "retryCount: %d\n", retryCount);
            usleep(200 * 1000);
            retryCount++;
            mqttGetEgsDeviceBluetoothMac(bleMac, sizeof(bleMac));
        }
        logInfo(mqttFvJsonLogName, "bleMac: %s\n", bleMac);
        cJSON_AddStringToObject(data, FV_JSON_KEY_BLUETOOTH_MAC, bleMac);
    }

    cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    
    return msg;
}

char *fvAlarmReportMsgCreate(mqttAlarmReportInfo_t *alarmReportInfo)
{
    struct timeval time;
    cJSON *root = NULL;
    cJSON *data = NULL;
    char mac[16];
    char *msg = NULL;
    char timeStr[64];

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_ALARM_REPORT);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    GET_TIME_TO_STR(time,mac,timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, timeStr);
    data = cJSON_CreateObject();
    cJSON_AddStringToObject(data, FV_JSON_KEY_MAC, mac);
    cJSON_AddNumberToObject(data, FV_JSON_KEY_TYPE, alarmReportInfo->type);
    cJSON_AddNumberToObject(data, FV_JSON_KEY_INDEX, alarmReportInfo->index);
    cJSON_AddStringToObject(data, FV_JSON_KEY_DESC, alarmReportInfo->desc);
    memset(timeStr, 0, sizeof(timeStr));
    fvTransformTimeGet(timeStr, 64, alarmReportInfo->alarmTime);
    cJSON_AddStringToObject(data, FV_JSON_KEY_ALARM_TIME, timeStr);

    cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    msg = cJSON_PrintUnformatted(root);

    cJSON_Delete(root);

    return msg;
}

char *fvAlarmResetMsgCreate(mqttAlarmReportInfo_t *alarmReportInfo)
{
    struct timeval time;
    cJSON *root = NULL;
    cJSON *data = NULL;
    char mac[16];
    char *msg = NULL;
    char timeStr[64];

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_ALARM_RESET);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    GET_TIME_TO_STR(time,mac,timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, timeStr);
    data = cJSON_CreateObject();
    if(data)
    {
        cJSON_AddStringToObject(data, FV_JSON_KEY_MAC, mac);
        cJSON_AddNumberToObject(data, FV_JSON_KEY_TYPE, alarmReportInfo->type);
        cJSON_AddNumberToObject(data, FV_JSON_KEY_INDEX, alarmReportInfo->index);

        cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    }
    
    msg = cJSON_PrintUnformatted(root);

    cJSON_Delete(root);

    return msg;
}

STATIC char *fvMqttAckCodeGet(mqttFvMsgInfo_t *reqMsg)
{
    if (NULL == reqMsg)
    {
        return "200";
    }

    if (ERROR == reqMsg->ret)
    {
        return "404";
    }

    return "200";
}

char *fvRelayGetAckMsgCreate(mqttFvMsgInfo_t *cmdMsg)
{
    cJSON *root = NULL;
    cJSON *data = NULL;
    cJSON *outputArray = NULL;
    cJSON *outputItem = NULL;
    char *msg = NULL;
    char timeStr[64];
    int32_t i = 0;

    if (!cmdMsg)
    {
        return NULL;
    }

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_RELAY_GET_ACK);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, cmdMsg->msgId);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CODE, fvMqttAckCodeGet(cmdMsg));

    data = cJSON_CreateObject();
    if (cmdMsg->u.relayInfo.mac[0] != '\0')
    {
        cJSON_AddStringToObject(data, FV_JSON_KEY_MAC, cmdMsg->u.relayInfo.mac);
    }

    outputArray = cJSON_CreateArray();
    for (i = 0; i < cmdMsg->u.relayInfo.num && i < MQTT_RELAY_OUTPUT_MAX; i++)
    {
        if (cmdMsg->u.relayInfo.index[i] <= 0)
        {
            continue;
        }

        outputItem = cJSON_CreateObject();
        cJSON_AddNumberToObject(outputItem, FV_JSON_KEY_INDEX, cmdMsg->u.relayInfo.index[i]);
        cJSON_AddNumberToObject(outputItem, FV_JSON_KEY_STATE, imSecurityOutputIsActive(cmdMsg->u.relayInfo.index[i]));
        cJSON_AddItemToArray(outputArray, outputItem);
    }
    cJSON_AddItemToObject(data, FV_JSON_KEY_OUTPUTS, outputArray);
    cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);

    msg = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);

    return msg;
}

char *fvCommonAckCreate(mqttFvMsgInfo_t *reqMsg)
{
    cJSON *root = NULL;
    char *msg = NULL;
    char timeStr[64];

    if(!reqMsg) 
    {
        logWarn(mqttFvJsonLogName, "%s reqMsg error",__FUNCTION__);
        return NULL;
    }
    
    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, fvMsgTypeAckGet(reqMsg->type));
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, reqMsg->msgId);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CODE, fvMqttAckCodeGet(reqMsg));
    
    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    
    return msg;
}

char *fvDoorActionAckMsgCreate(mqttFvMsgInfo_t *cmdMsg, mqttDoorCtrlResultInfo_t *resultInfo)
{
    cJSON *root = NULL;
    cJSON *data = NULL;
    cJSON *doorArray=NULL, *doorItem=NULL;
    char *msg = NULL;
    char timeStr[64];
    int32_t i = 0;
    
    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_DOOR_ACK);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, cmdMsg->msgId);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CODE, "200");
    data = cJSON_CreateObject();

    doorArray = cJSON_CreateArray();
    while (i < MQTT_FV_DOOR_MAX)
    {
        if (cmdMsg->u.doorCtrlInfo.index[i] > 0)
        {
            doorItem = cJSON_CreateObject();
            cJSON_AddNumberToObject(doorItem, FV_JSON_KEY_INDEX, cmdMsg->u.doorCtrlInfo.index[i]);
            cJSON_AddNumberToObject(doorItem, FV_JSON_KEY_RESULT, resultInfo->result[i]);
            cJSON_AddNumberToObject(doorItem, FV_JSON_KEY_REASON, resultInfo->reason[i]);
            cJSON_AddItemToArray(doorArray, doorItem);
        }
        i++;
    }
    cJSON_AddItemToObject(data, FV_JSON_KEY_DOORS, doorArray);
    cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    
    return msg;
}

char *fvDevBasicInfoCreate(mqttFvMsgInfo_t *cmdMsg)
{
    cJSON *root = NULL, *data = NULL, *sysInfo = NULL;
    cJSON *lineInfoArray = NULL, *lineInfoItem = NULL;
    char timeStr[64];
    struct in_addr inetAddr;
    int32_t netmask = 0, gateway = 0, activeIp = 0;
    char dnsStr[32];
    int32_t lineNum, line = 0, state;
    char itemName[64], itemValue[64];
    char *msg = NULL;

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_GET_INFO_ACK);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, cmdMsg->msgId);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CODE, "200");

    data = cJSON_CreateObject();
    sysInfo = cJSON_CreateObject();
    cJSON_AddStringToObject(sysInfo, FV_JSON_KEY_HW_VERSION, propGetHardwareVersion());
    cJSON_AddStringToObject(sysInfo, FV_JSON_KEY_SOFT_VERSION, propGetSoftwareVersion());
    if(TRUE == configItemValueGetInteger(NET_MODULE_HEAD, NULL, NET_DHCP_ENABLED))
    {
        cJSON_AddStringToObject(sysInfo, FV_JSON_KEY_NETWORK_MODE, "DHCP");
    }
    else
    {
        cJSON_AddStringToObject(sysInfo, FV_JSON_KEY_NETWORK_MODE, "Static");
    }
    activeIp = nmGetActiveNonVirtualIp(&netmask);
    gateway = nmGetCurrentDefaultGateway();
    inetAddr.s_addr = activeIp;
    cJSON_AddStringToObject(sysInfo, FV_JSON_KEY_PRIVATE_IP, inet_ntoa(inetAddr));
    inetAddr.s_addr = netmask;
    cJSON_AddStringToObject(sysInfo, FV_JSON_KEY_NETMASK, inet_ntoa(inetAddr));
    inetAddr.s_addr = gateway;
    cJSON_AddStringToObject(sysInfo, FV_JSON_KEY_GATEWAY, inet_ntoa(inetAddr));
    nmGetGetPrimerDns(NM_NET_TYPE_NONE,dnsStr, sizeof(dnsStr));
    cJSON_AddStringToObject(sysInfo, FV_JSON_KEY_DNS, dnsStr);
    cJSON_AddItemToObject(data, FV_JSON_KEY_SYS_INFO, sysInfo);

    lineInfoArray = cJSON_CreateArray();
    lineNum = pfmGetProtocolInstanceNum(pfmGetSipProtocolVal(), PFM_PROTO_LINE);
    for(line = 1; line <= lineNum; line++)
    {
        lineInfoItem = cJSON_CreateObject();
        cJSON_AddNumberToObject(lineInfoItem, FV_JSON_KEY_SIP_LINE, line);
        pmGetRegisterStatebyProtocol(SIP_PROTOCOL, line, &state, NULL);
        cJSON_AddNumberToObject(lineInfoItem, FV_JSON_KEY_SIP_STATUS, state);
        // sip user : "SIPx Phone Number       :"
        memset(itemName, 0, sizeof(itemName));
        memset(itemValue, 0, sizeof(itemValue));
        snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, line, SIP_PHONE_NUMBER);
        configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, itemValue, sizeof(itemValue));
        cJSON_AddStringToObject(lineInfoItem, FV_JSON_KEY_SIP_USER, itemValue);

        // user name : "SIPx Register User      :"
        memset(itemName, 0, sizeof(itemName));
        memset(itemValue, 0, sizeof(itemValue));
        snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, line, SIP_REGISTER_USER);
        configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, itemValue, sizeof(itemValue));
        cJSON_AddStringToObject(lineInfoItem, FV_JSON_KEY_SIP_USERNAME, itemValue);

        // display name : "SIPx Display Name       :"
        memset(itemName, 0, sizeof(itemName));
        memset(itemValue, 0, sizeof(itemValue));
        snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, line, SIP_DISPLAY_NAME);
        configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, itemValue, sizeof(itemValue));
        cJSON_AddStringToObject(lineInfoItem, FV_JSON_KEY_SIP_DISPLAY_NAME, itemValue);

        /* server Addr:"SIPx Register Addr      :"*/
        memset(itemName, 0, sizeof(itemName));
        memset(itemValue, 0, sizeof(itemValue));
        snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, line, SIP_REGISTER_ADDR);
        configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, itemValue, sizeof(itemValue));
        cJSON_AddStringToObject(lineInfoItem, FV_JSON_KEY_SIP_SERVER_ADDR, itemValue);

        cJSON_AddItemToArray(lineInfoArray, lineInfoItem);
    }

    cJSON_AddItemToObject(data, FV_JSON_KEY_ACCOUNT_INFO, lineInfoArray);
    cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    msg = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);

    return msg;
}

char *fvTokenGetMsgCreate(mqttTokenGetInfo_t *tokenGetInfo)
{
    struct timeval time;
    cJSON *root = NULL;
    cJSON *rawData = NULL;
    char *msg = NULL;
    char timeStr[64];
    char mac[16];

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    GET_TIME_TO_STR(time,mac,timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CHANNEL_NAME, tokenGetInfo->channelName);
    cJSON_AddNumberToObject(root, FV_JSON_KEY_AID, tokenGetInfo->aid);
    rawData = cJSON_CreateObject();
    if(rawData)
    {
        cJSON_AddStringToObject(rawData, FV_JSON_KEY_REMOTE_NUMBER,tokenGetInfo->remoteNumber);
        cJSON_AddNumberToObject(rawData, FV_JSON_KEY_REJOIN, tokenGetInfo->rejoin);
        cJSON_AddNumberToObject(rawData, FV_JSON_KEY_CONNECT_ID, tokenGetInfo->connectId);
        cJSON_AddNumberToObject(rawData, FV_JSON_KEY_TYPE, tokenGetInfo->type);
        cJSON_AddItemToObject(root, FV_JSON_KEY_RAW_DATA, rawData);
    }

    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    
    return msg;
}

char *fvRinoInfoGetMsgCreate()
{
    struct timeval time;
    cJSON *root = NULL;
    char *msg = NULL;
    char timeStr[64];
    char mac[16];

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    GET_TIME_TO_STR(time,mac,timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, timeStr);

    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    
    return msg;
}

char *fvCallLogMsgCreate(pfmCallLogInfo_t *callLogInfo)
{
    struct timeval time;
    cJSON *root = NULL;
    cJSON *data = NULL;
    char *msg = NULL;
    char timeStr[64] = {0};
    char mac[MAC_LEN_MAX] = {0};
    char startStamp[32] = {0};
    uint32_t aid = 0;

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_CALL_LOGS_UP);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    GET_TIME_TO_STR(time,mac,timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, timeStr);

    if(data = cJSON_CreateObject())
    {
        memset(mac, 0, sizeof(mac));
        if(gFvRinoLinkCallbacks.onFvRinoLinkAidGetCb != NULL)
        {
            aid = gFvRinoLinkCallbacks.onFvRinoLinkAidGetCb();
        }

        snprintf(mac,sizeof(mac),"%d",aid);

        cJSON_AddStringToObject(data, FV_JSON_KEY_ANSWER_NUMBER, callLogInfo->number);
        cJSON_AddStringToObject(data, FV_JSON_KEY_CALLER_NUMBER, mac);

        memset(startStamp,0,sizeof(startStamp));
        fvTransformTimeGet(startStamp,sizeof(startStamp),callLogInfo->time);
        cJSON_AddStringToObject(data, FV_JSON_KEY_START_STAMP, startStamp);
        cJSON_AddNumberToObject(data, FV_JSON_KEY_DURATION, callLogInfo->dur);
        cJSON_AddNumberToObject(data, FV_JSON_KEY_HANGUP_CAUSE,callLogInfo->reason);
        cJSON_AddNumberToObject(data, FV_JSON_KEY_CALL_TYPE,callLogInfo->mediaType);

        cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    }
    
    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    return msg;
}

char *fvChannelChangeMsgCreate(mqttChannelChangeInfo_t *info)
{
    struct timeval time;
    cJSON *root = NULL;
    cJSON *data = NULL;
    char *msg = NULL;
    char timeStr[64] = {0};
    char from[MAC_LEN_MAX] = {0};
    uint32_t aid = 0;
    char mac[16];

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_CHANNEL_CHANGE);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    GET_TIME_TO_STR(time,mac,timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, timeStr);

    if(data = cJSON_CreateObject())
    {
        if(gFvRinoLinkCallbacks.onFvRinoLinkAidGetCb != NULL)
        {
            snprintf(from,sizeof(from),"%d",gFvRinoLinkCallbacks.onFvRinoLinkAidGetCb());
        }
        cJSON_AddStringToObject(data, FV_JSON_KEY_SIP_FROM, from);
        cJSON_AddStringToObject(data, FV_JSON_KEY_SIP_TO, info->appId);
        cJSON_AddStringToObject(data, FV_JSON_KEY_CHANNEL_NAME, info->channelName);
        cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    }
    
    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    return msg;
}

char *fvBaseInfoChangeMsgCreate(mqttBaseInfoChangeInfo_t *info)
{
    struct timeval time;
    cJSON *root = NULL;
    cJSON *data = NULL;
    char *msg = NULL;
    char timeStr[64] = {0};
    char mac[16];

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_INFO_CHANGE);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    GET_TIME_TO_STR(time,mac,timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, timeStr);

    if(data = cJSON_CreateObject())
    {
        cJSON_AddStringToObject(data,FV_JSON_KEY_MAC,info->mac);
        cJSON_AddStringToObject(data,FV_JSON_KEY_IP,info->ip);
        cJSON_AddStringToObject(data,FV_JSON_KEY_USERNAME,info->username);
        cJSON_AddStringToObject(data,FV_JSON_KEY_PWD,info->password);
        cJSON_AddStringToObject(data,FV_JSON_KEY_NAME,info->name);
        cJSON_AddStringToObject(data,FV_JSON_KEY_DOOR_USERNAME,info->doorUsername);
        cJSON_AddStringToObject(data,FV_JSON_KEY_DOOR_PASSWORD,info->doorPassword);
        cJSON_AddStringToObject(data,FV_JSON_KEY_BLUETOOTH_MAC,info->bluetoothMac);
        cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    }
    
    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    return msg;
}

char *fvAlarmZoneChangeMsgCreate(mqttAlarmZoneModeInfo_t *info)
{
    struct timeval time;
    cJSON *root = NULL;
    cJSON *data = NULL;
    char *msg = NULL;
    char timeStr[64] = {0};
    char mac[16];

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_ARMING_INFO_UP);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    GET_TIME_TO_STR(time,mac,timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, timeStr);

    if(data = cJSON_CreateObject())
    {
        cJSON_AddNumberToObject(data,FV_JSON_KEY_ENABLE,1);
        cJSON_AddNumberToObject(data,FV_JSON_KEY_MODE,info->mode);
        cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    }
    
    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    return msg;
}

char *fvSipUpMsgCreate(char *sipData,lbSipHeader_t *sipHeader, char *channel)
{
    cJSON *root = NULL;
    char *msg = NULL;
    int32_t count = 0;

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }
    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    if(gFvRinoLinkCallbacks.onFvRinoLinkAidGetCb != NULL)
    {
        cJSON_AddNumberToObject(root, FV_JSON_KEY_AID, gFvRinoLinkCallbacks.onFvRinoLinkAidGetCb());
    }
    cJSON_AddStringToObject(root, FV_JSON_KEY_SIP_FROM, sipHeader->from);
    cJSON_AddStringToObject(root, FV_JSON_KEY_SIP_TO, sipHeader->to);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CALL_ID, sipHeader->callID);
    cJSON_AddNumberToObject(root, FV_JSON_KEY_SIP_TYPE, sipHeader->method);
    cJSON_AddStringToObject(root, FV_JSON_KEY_SIP_BODY, sipData);
    if(NULL == channel)
    {
        cJSON_AddStringToObject(root, FV_JSON_KEY_CHANNEL_NAME, "");
    }
    else
    {
        cJSON_AddStringToObject(root, FV_JSON_KEY_CHANNEL_NAME, channel);
    }

    msg = cJSON_PrintUnformatted(root);
    
    cJSON_Delete(root);
    return msg;
}

char *fvFrpChangeMsgCreate(mqttFrpInfo_t *info)
{
    struct timeval time;
    cJSON *root = NULL;
    cJSON *data = NULL;
    char *msg = NULL;
    char timeStr[64];
    char mac[16];

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);

    cJSON_AddStringToObject(root, FV_JSON_KEY_VERSION, FV_SERVER_VERSION);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_TYPE, FV_JSON_MSG_TYPE_FRP_ENABLE_ACK);
    fvCurTimeGet(timeStr, 64);
    cJSON_AddStringToObject(root, FV_JSON_KEY_CURRENT_TIME, timeStr);
    GET_TIME_TO_STR(time,mac,timeStr);
    cJSON_AddStringToObject(root, FV_JSON_KEY_MSG_ID, timeStr);

    data = cJSON_CreateObject();
    if(data)
    {
        cJSON_AddStringToObject(data, FV_JSON_KEY_MAC, mac);
        cJSON_AddNumberToObject(data, FV_JSON_KEY_FRP_STATE, info->mode);
        cJSON_AddStringToObject(data, FV_JSON_KEY_SUBDOMAIN, info->subdomain);
        cJSON_AddItemToObject(root, FV_JSON_KEY_DATA, data);
    }
    msg = cJSON_PrintUnformatted(root);

    cJSON_Delete(root);

    return msg;
}

STATIC status_t profileDataStrToArray(char *profileDataStr,cJSON *effectTimeArray)
{
    ulist_t *dataList = NULL;
    char *dataNodeItem = NULL;

    dataList = uStrSep(profileDataStr, ";");
    if(dataList)
    {
        while(FALSE == uListEol(dataList, 0))
        {
            dataNodeItem = (char *)uListRemove(dataList, 0);
            if(dataNodeItem)
            {
                cJSON_AddNumberToObject(effectTimeArray,"",atoi(dataNodeItem));
                uFree(dataNodeItem);
                dataNodeItem = NULL;
            }
        }
        uListUninit(dataList);
        dataList = NULL;
    }
    return OK;
}

STATIC status_t profilePeriodTimeMake(char *startTimeStr,char *endTimeStr,char *periodTimeStr,int32_t bufLen)
{
    int startTimeList[5] = {0};
    int endTimeList[5] = {0};
    sscanf(startTimeStr,"%d %d %d %d:%d",&startTimeList[0],&startTimeList[1],&startTimeList[2],&startTimeList[3],&startTimeList[4]);
    sscanf(endTimeStr,"%d %d %d %d:%d",&endTimeList[0],&endTimeList[1],&endTimeList[2],&endTimeList[3],&endTimeList[4]);
    snprintf(periodTimeStr,bufLen,"%d-%02d-%02d %02d:%02d:00 - %d-%02d-%02d %02d:%02d:00",
            startTimeList[0],startTimeList[1],startTimeList[2],startTimeList[3],startTimeList[4],
            endTimeList[0],endTimeList[1],endTimeList[2],endTimeList[3],endTimeList[4]);
    return OK;
}

STATIC status_t fvCmdRelayDataParse(cJSON *root, mqttFvMsgInfo_t *dst)
{
    cJSON *data = NULL;
    cJSON *item = NULL;
    cJSON *outputArray = NULL;
    cJSON *outputItem = NULL;
    int32_t total = 0;
    int32_t i = 0;

    if (NULL == root || NULL == dst)
    {
        return ERROR;
    }

    if (data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA))
    {
        if (item = cJSON_GetObjectItem(data, FV_JSON_KEY_MAC))
        {
            if (item->valuestring)
            {
                uStrSafeCopy(dst->u.relayInfo.mac, sizeof(dst->u.relayInfo.mac), item->valuestring);
            }
        }

        if (MQTT_FV_MSG_TYPE_RELAY_SET == dst->type)
        {
            if (outputArray = cJSON_GetObjectItem(data, FV_JSON_KEY_OUTPUTS))
            {
                if (!cJSON_IsArray(outputArray))
                {
                    return ERROR;
                }

                total = cJSON_GetArraySize(outputArray);
                if (total > MQTT_RELAY_OUTPUT_MAX)
                {
                    total = MQTT_RELAY_OUTPUT_MAX;
                }
                dst->u.relayInfo.num = total;
                for (i = 0; i < total; i++)
                {
                    if (outputItem = cJSON_GetArrayItem(outputArray, i))
                    {
                        if (item = cJSON_GetObjectItem(outputItem, FV_JSON_KEY_INDEX))
                        {
                            if (!cJSON_IsNumber(item))
                            {
                                return ERROR;
                            }
                            dst->u.relayInfo.index[i] = item->valueint;
                        }
                        else
                        {
                            return ERROR;
                        }

                        if (item = cJSON_GetObjectItem(outputItem, FV_JSON_KEY_ACTION))
                        {
                            if (!cJSON_IsNumber(item))
                            {
                                return ERROR;
                            }
                            dst->u.relayInfo.action[i] = item->valueint;
                        }
                        else
                        {
                            return ERROR;
                        }
                    }
                }
            }
            else
            {
                return ERROR;
            }
        }
        else
        {
            if (outputArray = cJSON_GetObjectItem(data, FV_JSON_KEY_INDEXES))
            {
                if (!cJSON_IsArray(outputArray))
                {
                    logWarn(mqttFvJsonLogName, "%s get indexes array fail ", __FUNCTION__);
                    return ERROR;
                }

                total = cJSON_GetArraySize(outputArray);
                if (total > MQTT_RELAY_OUTPUT_MAX)
                {
                    total = MQTT_RELAY_OUTPUT_MAX;
                }
                dst->u.relayInfo.num = total;
                for (i = 0; i < total; i++)
                {
                    if (outputItem = cJSON_GetArrayItem(outputArray, i))
                    {
                        if (!cJSON_IsNumber(outputItem))
                        {
                            return ERROR;
                        }
                        dst->u.relayInfo.index[i] = outputItem->valueint;
                    }
                }
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get indexes array fail ", __FUNCTION__);
                return ERROR;
            }
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get data fail ", __FUNCTION__);
        return ERROR;
    }

    return OK;
}

status_t fvCmdMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst)
{
    cJSON *root, *item, *data, *doorArray, *doorItem;
    int32_t ret = OK;
    int32_t total,i;
    bool_t checkRes;

    root = cJSON_Parse(src);
    if(!root) 
    {
        logWarn(mqttFvJsonLogName, "%s parse error",__FUNCTION__);
        return ERROR;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_TYPE)) 
    {
        if (!item->valuestring)
        {
            logWarn(mqttFvJsonLogName, "%s msgType value empty ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_DOOR_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_DOOR_ACTION;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_REBOOT_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_REBOOT;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_RESET_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_RESET;
        }
        else if (0==strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_OTA_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_OTA;
        }
        else if (0==strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_ALARM_HANDLE_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_ALARM_HANDLE;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_RELAY_SET_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_RELAY_SET;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_RELAY_GET_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_RELAY_GET;
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s msgType fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgType fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_ID)) 
    {
        uStrSafeCopy(dst->msgId, sizeof(dst->msgId), item->valuestring);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgId fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    checkRes = mqttMsgIdHaveCheck(dst->msgId);
    if(TRUE == checkRes)
    {
        logWarn(mqttFvJsonLogName, "%s mqtt msg id repeat",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
    else
    {
        //do nothing
    }

    if (MQTT_FV_MSG_TYPE_DOOR_ACTION == dst->type)
    {
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
        {
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_USER)) 
            {
                uStrSafeCopy(dst->u.doorCtrlInfo.user, sizeof(dst->u.doorCtrlInfo.user), item->valuestring);
            }
            
            if(doorArray = cJSON_GetObjectItem(data, FV_JSON_KEY_DOORS)) 
            {
                total = cJSON_GetArraySize(doorArray);                
                if (total > MQTT_FV_DOOR_MAX)
                {
                    total = MQTT_FV_DOOR_MAX;
                }
                dst->u.doorCtrlInfo.num = total;
                for(i = 0; i < total; i++)
                {
                    if (doorItem = cJSON_GetArrayItem(doorArray, i))
                    {
                        if(item = cJSON_GetObjectItem(doorItem, FV_JSON_KEY_INDEX)) 
                        {
                            dst->u.doorCtrlInfo.index[i] = item->valueint;
                        }
                        else
                        {
                            logWarn(mqttFvJsonLogName, "%s get door index fail ",__FUNCTION__);
                            ret = ERROR;
                            goto funcExit;
                        }
                        
                        if(item = cJSON_GetObjectItem(doorItem, FV_JSON_KEY_ACTION)) 
                        {
                            dst->u.doorCtrlInfo.action[i] = item->valueint;
                        }
                        else
                        {
                            logWarn(mqttFvJsonLogName, "%s get door action fail ",__FUNCTION__);
                            ret = ERROR;
                            goto funcExit;
                        }
                    }
                }
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get doorArray fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else if (MQTT_FV_MSG_TYPE_OTA == dst->type)
    {
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
        {
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_URL)) 
            {
                uStrSafeCopy(dst->u.otaInfo.url, sizeof(dst->u.otaInfo.url), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get url fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }
        }
    }
    else if(MQTT_FV_MSG_TYPE_ALARM_HANDLE == dst->type)
    {
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
        {
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_TYPE)) 
            {
                dst->u.alarmInfo.type = item->valueint;
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_INDEX)) 
            {
                dst->u.alarmInfo.index = item->valueint;
            }
        }
    }
    else if (MQTT_FV_MSG_TYPE_RELAY_SET == dst->type || MQTT_FV_MSG_TYPE_RELAY_GET == dst->type)
    {
        ret = fvCmdRelayDataParse(root, dst);
        if (ERROR == ret)
        {
            goto funcExit;
        }
    }
funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

status_t fvInformAckMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst)
{
    cJSON *root, *item, *data;
    int32_t ret = OK;
    bool_t checkRes;

    root = cJSON_Parse(src);
    if(!root) 
    {
        logWarn(mqttFvJsonLogName, "%s parse error",__FUNCTION__);
        return ERROR;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_TYPE)) 
    {
        if (!item->valuestring)
        {
            logWarn(mqttFvJsonLogName, "%s msgType value empty ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_INFORM_ACK))
        {
            dst->type = MQTT_FV_MSG_TYPE_INFORM_ACK;
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s msgType fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgType fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_ID)) 
    {
        uStrSafeCopy(dst->msgId, sizeof(dst->msgId), item->valuestring);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgId fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    checkRes = mqttMsgIdHaveCheck(dst->msgId);
    if(TRUE == checkRes)
    {
        logWarn(mqttFvJsonLogName, "%s mqtt msg id repeat",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
    else
    {
        //do nothing
    }
funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

status_t fvRinoInfoAckMsgParse(mqtt_client_t *client, char *src, int32_t size, mqttFvMsgInfo_t *dst)
{
    mqttRinolink_SnParam_t  pstSNParam = {0};
    cJSON *root, *item, *data;
    int32_t ret = OK;
    bool_t checkRes;

    root = cJSON_Parse(src);
    if(!root) 
    {
        logWarn(mqttFvJsonLogName, "%s parse error",__FUNCTION__);
        return ERROR;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_ID)) 
    {
        uStrSafeCopy(dst->msgId, sizeof(dst->msgId), item->valuestring);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgId fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    checkRes = mqttMsgIdHaveCheck(dst->msgId);
    if(TRUE == checkRes)
    {
        logWarn(mqttFvJsonLogName, "%s mqtt msg id repeat",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
    else
    {
        //do nothing
    }
    dst->type = MQTT_FV_MSG_TYPE_RINO_INFO_ACK;
    if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
    {
        if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_AID)) 
        {
            mqttClientFanvilSipTopicSubcribe(client,item->valueint);
            if(gFvRinoLinkCallbacks.onFvRinoLinkUidSetCb)
            {
                gFvRinoLinkCallbacks.onFvRinoLinkUidSetCb(item->valueint);
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get aid fail ",__FUNCTION__);
        }

        if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_PID)) 
        {
            uStrSafeCopy(pstSNParam.pid, sizeof(pstSNParam.pid), item->valuestring);
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get pid fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }

        if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_UUID)) 
        {
            uStrSafeCopy(pstSNParam.uuid, sizeof(pstSNParam.uuid), item->valuestring);
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get uuid fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }

        if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_KEY)) 
        {
            uStrSafeCopy(pstSNParam.secret, sizeof(pstSNParam.secret), item->valuestring);
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get key fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }

        if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_URL)) 
        {
            //do nothing
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get rino url fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }

        if(gFvRinoLinkCallbacks.onFvRinoLinkStartCb != NULL)
        {
            gFvRinoLinkCallbacks.onFvRinoLinkStartCb((void *)&pstSNParam, item->valuestring);
        }

    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
funcExit:
    if(root)
    {
        cJSON_Delete(root);
    }
    return ret;
}

int mqttHexStringToByteArray(const char* in, unsigned int inLen, unsigned char* out)
{
    unsigned char nibble[2] = {0};
    unsigned int destlen = inLen / 2;
    unsigned int i, j;

    if (!in || !in[0] || inLen % 2 || !out)
    {
        return 0;
    }

    for (i = 0; i < destlen; i++)
    {
        nibble[0] = *in++;
        nibble[1] = *in++;
        for (j = 0; j < 2; j++)
        {
            if (nibble[j] >= 'A' && nibble[j] <= 'F')
            {
                nibble[j] = nibble[j] - 'A' + 10;
            }
            else if (nibble[j] >= 'a' && nibble[j] <= 'f')
            {
                nibble[j] = nibble[j] - 'a' + 10;
            }
            else if (nibble[j] >= '0' && nibble[j] <= '9')
            {
                nibble[j] = nibble[j] - '0';
            }
            else
            {
                return -1;
            }
        }
        out[i] = nibble[0] << 4;     // Set the high nibble
        out[i] |= nibble[1];         // Set the low nibble
    }
    return destlen;
}

char *mqttBase64Decode(char *input, int length)
{
    BIO *b64 = NULL;
    BIO *bmem = NULL;
    char *buffer = NULL;
    buffer = (char *)uMalloc(length);
    if (buffer)
    {
        b64 = BIO_new(BIO_f_base64());
        BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
        bmem = BIO_new_mem_buf(input, length);
        bmem = BIO_push(b64, bmem);
        BIO_read(bmem, buffer, length);
        BIO_free_all(bmem);
    }

    return buffer;
}

int mqttUnpadPkcs5(unsigned char *pData, int *puiLen) 
{
    unsigned long Left;
    long ultLen = 0;//计算补位后的最终长度

    if (!pData || !puiLen)
    {
        return ERROR;
    }

    Left= pData[*puiLen - 1];
    ultLen = *puiLen - Left;

    if(ultLen <= 0 || Left <= 0 || *puiLen<= 0)
    {
        logError(mqttFvJsonLogName, "%s ultLen (%ld) Left (%ld) puiLen(%d)!", __FUNCTION__,ultLen,Left,*puiLen);
        return ERROR;
    }
    
    memset(pData + ultLen, 0, Left);
    *puiLen = ultLen;
    logDebug(mqttFvJsonLogName, "%s puiLen = %d\n", __FUNCTION__,*puiLen);
    return OK;
}

int mqttAES128Decrypt(char *in, char *key, char *out)
{
    AES_KEY aes;
    int32_t len, en_len=0;

    if(!in || !key || !out)
    {
        return -1;
    }

    len = strlen(in);

    if(AES_set_decrypt_key((unsigned char*)key, 128, &aes) < 0)
    {
        return -1;
    }

    while(en_len<len)
    {
        AES_decrypt((unsigned char*)in, (unsigned char*)out, &aes);
        in+=AES_BLOCK_SIZE;
        out+=AES_BLOCK_SIZE;
        en_len+=AES_BLOCK_SIZE;
    }
    return 1;
}
char *mqttQrcodeDecrypt(char *qrString)
{
    int len = -1;
    int ret = -1;
    char *strBase64Decrypt = NULL;
    char *unCompressed = NULL;
    char *strKey = "4CADB82095639211A1403639D91E9150";
    char *strAESDecrypt  = NULL;
    char hexKey[64] = {0};

    mqttHexStringToByteArray(strKey, strlen(strKey), hexKey);

    unCompressed = mqttBase64Decode(qrString, strlen(qrString));

    strAESDecrypt = (char *)uMalloc(strlen(qrString) * sizeof(char *));

    if (NULL == strAESDecrypt || NULL == unCompressed)
    {
        return NULL;
    }
    
    if (mqttAES128Decrypt(unCompressed, hexKey, strAESDecrypt) == 1)
    {
        len = strlen(strAESDecrypt);
        ret = mqttUnpadPkcs5(strAESDecrypt,&len);
        if(ret == OK)
        {
            uFree(unCompressed);
            unCompressed = NULL;
            return strAESDecrypt;
        }
    }
    uFree(strAESDecrypt);
    strAESDecrypt = NULL;
    uFree(unCompressed);
    unCompressed = NULL;
    return NULL;
}

STATIC status_t mqttEgsProfileGetByFormatType(mqttEgsProfileFormatType_e formatType,cJSON *arrayItem,
                                                char *startTime,char *endTime)
{
    char *temp = NULL;
    cJSON *item;
    if(MQTT_EGS_PROFILE_FORMAT_TYPE_V1 == formatType)
    {
        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_START_TIME)) 
        {
            uStrSafeCopy(startTime, MQTT_TIME_LEN, item->valuestring);
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get startTime error!",__FUNCTION__);
            //do nothing 
        }

        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_END_TIME)) 
        {
            uStrSafeCopy(endTime, MQTT_TIME_LEN, item->valuestring);
        }
        {
            logWarn(mqttFvJsonLogName, "%s get endTime error!",__FUNCTION__);
            //do nothing 
        }
    }
    else if(MQTT_EGS_PROFILE_FORMAT_TYPE_V2 == formatType)
    {
        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_START_TIME)) 
        {
            temp = strrchr(item->valuestring,':');
            if(temp)
            {
                memcpy(startTime,item->valuestring,strlen(item->valuestring)-strlen(temp));
                uStrCaseReplaceKey(startTime,MQTT_TIME_LEN,"-"," ");
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get str[:] error!",__FUNCTION__);
                //do nothing
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get startTime error!",__FUNCTION__);
            //do nothing 
        }

        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_END_TIME)) 
        {
            temp = strrchr(item->valuestring,':');
            if(temp)
            {
                memcpy(endTime,item->valuestring,strlen(item->valuestring)-strlen(temp));
                uStrCaseReplaceKey(endTime,MQTT_TIME_LEN,"-"," ");
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get str[:] error!",__FUNCTION__);
                //do nothing
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get endTime error!",__FUNCTION__);
            //do nothing 
        }
        
    }
    else
    {
        //do nothing
    }
    return OK;
}

STATIC status_t mqttEgsRelayInfoParse(char *relayInfo,relayIndex_e *relay)
{
    int32_t num,i;
    char itemArray[MQTT_EGS_RELAY_MAX][MQTT_EGS_RELAY_LEN] = {0};

    num = uStrListGet(relayInfo, itemArray, MQTT_EGS_RELAY_MAX, MQTT_EGS_RELAY_LEN, ',');
    if (num <= 0)
    {
        *relay = RELAY_1;
    }
    else
    {
        for (i=0; i<num; i++)
        {
            if (atoi(itemArray[i]) == 1)
            {
                if (*relay == RELAY_2)
                {
                    *relay = RELAY_ALL;
                }
                else if (*relay == RELAY_INVALID)
                {
                    *relay = RELAY_1;
                }
            }
            else if (atoi(itemArray[i]) == 2)
            {
                if (*relay == RELAY_1)
                {
                    *relay = RELAY_ALL;
                }
                else if (*relay == RELAY_INVALID)
                {
                    *relay = RELAY_2;
                }
            }
        }
    }
    return OK;
}

STATIC status_t mqttBlueToothPeriodParse(cJSON *periodItem, int32_t index, egsSummaryInfo_t *info)
{
    cJSON *arrayItem = NULL;

    if (NULL == periodItem || NULL == info)
    {
        return ERROR;
    }

    if (!cJSON_IsArray(periodItem) || index < 0 || index >= cJSON_GetArraySize(periodItem))
    {
        return OK;
    }

    arrayItem = cJSON_GetArrayItem(periodItem, index);
    if (NULL == arrayItem || NULL == arrayItem->valuestring || strlen(arrayItem->valuestring) == 0)
    {
        return OK;
    }

    uStrSafeCopy(info->profile, sizeof(info->profile), arrayItem->valuestring);
    return OK;
}

STATIC status_t mqttBlueToothInfoParse(cJSON *data)
{
    egsSummaryInfo_t info;
    cJSON *item, *array, *arrayItem, *bluetoothPeriodItem = NULL;
    int32_t action = 0, dataType = 0, total = 0, i = 0, ret = 0;
    egsSummaryInfo_t blueToothResult;
    relayIndex_e relay = RELAY_INVALID;

    // if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_TYPE)) 
    // {
    //     dataType = item->valueint;
    // }

    if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_ACTION)) 
    {
        action = item->valueint;
    }

    if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_DATA_TYPE))
    {
        dataType = item->valueint;
        if(MQTT_DATA_TYPE_ALL == dataType)
        {
            // 先清除蓝牙存在的数据
            deleteCondition_t deleteCondition;
            memset(&deleteCondition, 0, sizeof(deleteCondition_t));
            deleteCondition.type = TYPE_NOT_EQUAL;
            uStrSafeCopy(deleteCondition.column, MAX_DB_ITEM_LEN, "bluetoothUsrId");
            snprintf(deleteCondition.columnValue, URL_LEN_MAX, "%s", "\0");

            mqttDelEgsSummaryWithConditions(deleteCondition);
        }
    }

    if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_DOORS)) 
    {
        total = cJSON_GetArraySize(item);                
        for(i = 0; i < total; i++)
        {
            if (arrayItem = cJSON_GetArrayItem(item, i))      
            {
                relay = RELAY_1;
            }
        }
    }

    if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_USER_IDS)) 
    {
        total = cJSON_GetArraySize(item);

        for(i = 0; i < total; i++)
        {
            memset(&info, 0, sizeof(egsSummaryInfo_t));
            memset(&blueToothResult, 0, sizeof(egsSummaryInfo_t));
            info.relay = relay;
            if (arrayItem = cJSON_GetArrayItem(item, i))      
            {
                if (bluetoothPeriodItem = cJSON_GetObjectItem(data, FV_JSON_KEY_PERIOD))
                {
                    mqttBlueToothPeriodParse(bluetoothPeriodItem, i, &info);
                }

                logInfo(mqttFvJsonLogName, "mqtt bluetooth action[%d] dataType[%d] userId[%s] ",action, dataType, arrayItem->valuestring);
                if(MQTT_DATA_TYPE_ALL == dataType)
                {
                    if(action == MQTT_LIST_SET)
                    {
                        uStrSafeCopy(info.bluetoothUsrId, sizeof(info.bluetoothUsrId), arrayItem->valuestring);
                        uStrSafeCopy(info.name, sizeof(info.name), arrayItem->valuestring);
                        if (strlen(info.profile) > 0)
                        {
                            info.status = EGS_TABLE_PERIOD;
                        }
                        else
                        {
                            info.status = EGS_TABLE_ENABLE;
                        }
                        info.source = EGS_SOURCE_MANUAL_FCMS;
                        mqttAddEgsSummary(&info);
                    }
                    else if(action == MQTT_LIST_DEL)
                    {
                    }
                    else
                    {
                    }
                }
                else if(MQTT_DATA_TYPE_PART == dataType)
                {
                    if (IM_TABLE_SUCCESS == mqttGetEgsBluetoothById(arrayItem->valuestring, &blueToothResult, -1))
                    {
                        if(action == MQTT_LIST_SET)
                        {
                            if (bluetoothPeriodItem)
                            {
                                uStrSafeCopy(blueToothResult.profile, sizeof(blueToothResult.profile), info.profile);
                                if (strlen(blueToothResult.profile) > 0)
                                {
                                    blueToothResult.status = EGS_TABLE_PERIOD;
                                }
                                else
                                {
                                    blueToothResult.status = EGS_TABLE_ENABLE;
                                }
                            }
                            if(cJSON_GetObjectItem(data, FV_JSON_KEY_DOORS)) 
                            {
                                blueToothResult.relay = relay;
                            }
                            mqttSetEgsSummaryById(&blueToothResult, blueToothResult.id);
                        }
                        else if(action == MQTT_LIST_DEL)
                        {
                            mqttDelEgsSummaryById(blueToothResult.id);
                        }
                        else
                        {
                        }
                    }
                    else
                    {
                        if(action == MQTT_LIST_SET)
                        {
                            uStrSafeCopy(info.bluetoothUsrId, sizeof(info.bluetoothUsrId), arrayItem->valuestring);
                            uStrSafeCopy(info.name, sizeof(info.name), arrayItem->valuestring);
                            if (strlen(info.profile) > 0)
                            {
                                info.status = EGS_TABLE_PERIOD;
                            }
                            else
                            {
                                info.status = EGS_TABLE_ENABLE;
                            }
                            info.source = EGS_SOURCE_MANUAL_FCMS;
                            mqttAddEgsSummary(&info);
                        }
                        else if(MQTT_LIST_DEL == action)
                        {
                        }
                        else
                        {
                        }
                    }
                }
            }
        }
    }
    else
    {
        ret = ERROR;
    }

    return ret;
}

STATIC status_t mqttEgsFaceGetProcess(char *url,egsSummaryInfo_t *egsInfo)
{
    struct timeval second;
    int32_t urlFd = 0;
    int32_t fileFd = 0;
    int32_t ret = 0;
    int32_t total = 0;
    int32_t faceSize = 10*1024;
    char *faceBuf = NULL;
    char fileName[FILE_PATH_LEN_MAX] = {0};

    logInfo(mqttFvJsonLogName, "%s url = %s", __FUNCTION__, url);

#ifdef __PLATFORM_MASTER_V4__
    urlFd = curlClientReadOpen(url, 5, NULL, NULL, NULL, NULL, NULL, NULL);
#else
    urlFd = curlClientReadOpen(url, 5, NULL, NULL, NULL, NULL, NULL);
#endif
    if (0 > urlFd)
    {
        logWarn(mqttFvJsonLogName, "%s urlFd open fail !\n", __FUNCTION__);
    }
    else
    {
        faceBuf = uMalloc(faceSize);
        if (faceBuf)
        {
            gettimeofday(&second,NULL);
            snprintf(fileName, sizeof(fileName), "%d%d.jpg", second.tv_sec, second.tv_usec);
            snprintf(egsInfo->picturePath, sizeof(egsInfo->picturePath), "%s/%s", EGS_PICTURE_FACE_PATH, fileName);
            fileFd = open(egsInfo->picturePath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
            if(0 > fileFd)
            {
                logWarn(mqttFvJsonLogName, "%s fileFd open fail!\n", __FUNCTION__);
            }
            else
            {
                while (TRUE)
                {
                    memset(faceBuf,0,faceSize);
                    ret = uSocketReadNormalData(urlFd, faceBuf, faceSize);
                    if (0 < ret)
                    {
                        write(fileFd, faceBuf, ret);
                        total += ret;
                    }
                    else
                    {
                        break;
                    }
                }
                logInfo(mqttFvJsonLogName, "%s face size [%d] !\n", __FUNCTION__,total);
                close(fileFd);
                osaSystem("sync");
            }
            uFree(faceBuf);
            faceBuf = NULL;
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s buf malloc fail !\n", __FUNCTION__);
        }
        close(urlFd);
    }

    return OK;
}

STATIC status_t mqttEgsHandlerProcess(cJSON *arrayItem,egsSummaryInfo_t *egsInfo)
{
    cJSON *item = NULL;
    mqttListAction_e action = MQTT_LIST_INVALID;
    char *qrCodeNum = NULL;

    if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_REFID)) 
    {
        uStrSafeCopy(egsInfo->refId, sizeof(egsInfo->refId), item->valuestring);
    }
    else
    {
        logError(mqttFvJsonLogName, "%s get refid fail ",__FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFvJsonLogName, "%s egsInfo->refId = %s",__FUNCTION__,egsInfo->refId);

    if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_ACTION)) 
    {
        action = item->valueint;
    }
    else
    {
        logError(mqttFvJsonLogName, "%s get action fail ",__FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFvJsonLogName, "%s action = %d",__FUNCTION__,action);

    if(MQTT_LIST_SET == action)
    {
        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_USER_ID))
        {
            uStrSafeCopy(egsInfo->ownerId, sizeof(egsInfo->ownerId), item->valuestring);
        }

        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_NAME))
        {
            uStrSafeCopy(egsInfo->name, sizeof(egsInfo->name), item->valuestring);
        }

        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_STATUS))
        {
            egsInfo->status = item->valueint;
        }

        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_RELAY))
        {
            egsInfo->relay = RELAY_INVALID;
            mqttEgsRelayInfoParse(item->valuestring,&egsInfo->relay);
        }

        if(item = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_TIMES))
        {
            egsInfo->times = item->valueint;
        }

        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_PERIOD))
        {
            uStrSafeCopy(egsInfo->profile, sizeof(egsInfo->profile), item->valuestring);
        }

        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_NUMBER))
        {
            uStrSafeCopy(egsInfo->number, sizeof(egsInfo->number), item->valuestring);
        }

        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_LOCATION))
        {
            uStrSafeCopy(egsInfo->location, sizeof(egsInfo->location), item->valuestring);
        }

        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_PWD_TYPE))
        {
            egsInfo->pwdType = item->valueint;
        }

        if ((item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_FLOORS)) && item->valuestring) 
        {
            uStrSafeCopy(egsInfo->floorAccess, sizeof(egsInfo->floorAccess), item->valuestring);
            
            if(uStrStr(egsInfo->floorAccess, FLOOR_ACCESS_ALL) != NULL)
            {
                uStrSafeCopy(egsInfo->floorAccess, sizeof(egsInfo->floorAccess), FLOOR_ACCESS_ALL_STR);
            }
        }

        if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_TYPE))
        {
            if(MQTT_LIST_INFO_CARD == item->valueint)
            {
                if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_INFO))
                {
                    uStrSafeCopy(egsInfo->cardId, sizeof(egsInfo->cardId), item->valuestring);
                }
            }
            else if(MQTT_LIST_INFO_PWD == item->valueint)
            {
                if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_INFO))
                {
                    uStrSafeCopy(egsInfo->pwd, sizeof(egsInfo->pwd), item->valuestring);
                }
            }
            else if(MQTT_LIST_INFO_FACE == item->valueint)
            {
                if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_INFO))
                {
                    mqttEgsFaceGetProcess(item->valuestring,egsInfo);
                }
                else
                {
                    logError(mqttFvJsonLogName, "%s info get error ",__FUNCTION__);
                    return ERROR;
                }
            }
            else if(MQTT_LIST_INFO_QR_CODE == item->valueint)
            {
                if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_INFO))
                {
                    qrCodeNum = mqttQrcodeDecrypt(item->valuestring);
                    if(qrCodeNum)
                    {
                        uStrSafeCopy(egsInfo->pwd, sizeof(egsInfo->pwd), qrCodeNum);
                        uStrSafeCopy(egsInfo->qrNumber, sizeof(egsInfo->qrNumber), qrCodeNum);
                        uFree(qrCodeNum);
                        qrCodeNum = NULL;
                    }

                }
            }
            else
            {
                logError(mqttFvJsonLogName, "%s info type unknow[%d] ",__FUNCTION__,item->valueint);
                return ERROR;
            }
            egsInfo->source = EGS_SOURCE_MANUAL_FCMS;
            egsInfo->id = mqttGetEgsSummaryIdByRefId(egsInfo->refId);
            if(egsInfo->id)
            {
                mqttDelEgsSummaryById(egsInfo->id);
            }
            if(IM_TABLE_SUCCESS != mqttAddEgsSummary(egsInfo))
            {
                logError(mqttFvJsonLogName, "%s refid:[%s] add error!",__FUNCTION__,egsInfo->refId);
            }
        }
        else
        {
            logError(mqttFvJsonLogName, "%s get info type fail",__FUNCTION__);
            return ERROR;
        }

    }
    else if(MQTT_LIST_DEL == action)
    {
        egsInfo->id = mqttGetEgsSummaryIdByRefId(egsInfo->refId);
        if(egsInfo->id)
        {
            mqttDelEgsSummaryById(egsInfo->id);
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s refid:[%s] info is not exist",__FUNCTION__,egsInfo->refId);
            return OK;
        }
    }
    else
    {
        logError(mqttFvJsonLogName, "%s action unknow[%d] ",__FUNCTION__,action);
        return ERROR;
    }
    return OK;
}

STATIC status_t mqttParseRtspStream(char *url,mqttDeviceManagerInfo_t *listItem)
{
    char *start = NULL;
    char *p = NULL;
    char *colonPasswordStart = NULL;
    char *colonPasswordEnd = NULL;
    char *passwordStart = NULL;
    char *usernameStart = NULL;
    char *ip = NULL;

    if(0 != strncmp(url,MQTT_RTSP_PREFIX,strlen(MQTT_RTSP_PREFIX)))
    {
        return ERROR;
    }
    logDebug(mqttFvJsonLogName, "[%s][%d]start!",__FUNCTION__);
    start = (url + strlen(MQTT_RTSP_PREFIX));
    p = start;

    while (*p != '\0' && *p != '/')
    {
        if (*p == ':' && NULL == colonPasswordStart)
        {
            colonPasswordStart = p;
            break;
        }
        ++p;
    }

    while (*p != '\0' && *p != '/')
    {
        if (*p == '@' && NULL == colonPasswordEnd)
        {
            colonPasswordEnd = p;
            break;
        }
        ++p;
    }

    if (colonPasswordStart && colonPasswordEnd)
    {
        usernameStart = start;
        uStrnSafeCopy(listItem->username,sizeof(listItem->username),usernameStart,(colonPasswordStart - usernameStart));

        passwordStart = colonPasswordStart;

        if (passwordStart < colonPasswordEnd)
        {
            ++passwordStart;    // skip over the ':'
        }
        uStrnSafeCopy(listItem->password,sizeof(listItem->password),passwordStart,(colonPasswordEnd - passwordStart));

        start = colonPasswordEnd + 1; // skip over the '@'
        ip = strstr(url,"/h264/");
        if(NULL !=  ip)
        {
            uStrnSafeCopy(listItem->ip,sizeof(listItem->ip),start,(ip - start));
        }
    }
    return OK;
}

STATIC status_t mqttDeviceManageParse(cJSON *arrayItem ,ulist_t *list, bool_t isPublicEgs)
{
    cJSON *jsonItem = NULL;
    cJSON *membersArray = NULL;
    cJSON *egsDoorsArray = NULL;
    cJSON *macsArray = NULL;
    cJSON *ipArray = NULL;
    cJSON *typeArray = NULL;
    mqttGroupMemberInfo_t *memberInfo = NULL;
    mqttDeviceManagerInfo_t *listItem = NULL;
    int32_t membersTotal = 0;
    int32_t membersCount = 0;
    int32_t egsDoorsTotal = 0;
    int32_t egsDoorsCount = 0;

    listItem = (mqttDeviceManagerInfo_t *)uMalloc(sizeof(mqttDeviceManagerInfo_t));
    if(listItem)
    {
        memset(listItem, 0, sizeof(mqttDeviceManagerInfo_t));

        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_NAME))
        {
            uStrSafeCopy(listItem->name,sizeof(listItem->name),jsonItem->valuestring);
        }

        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_SIP_NUMBER))
        {
            uStrSafeCopy(listItem->sipNumber,sizeof(listItem->sipNumber),jsonItem->valuestring);
        }

        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_RTSP_STREAM))
        {
            mqttParseRtspStream(jsonItem->valuestring,listItem);
        }

        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_USERNAME))
        {
            uStrSafeCopy(listItem->username,sizeof(listItem->username),jsonItem->valuestring);
        }

        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_PWD))
        {
            uStrSafeCopy(listItem->password,sizeof(listItem->password),jsonItem->valuestring);
        }

        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_IP))
        {
            uStrSafeCopy(listItem->ip,sizeof(listItem->ip),jsonItem->valuestring);
        }

        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_MAC))
        {
            uStrSafeCopy(listItem->mac,sizeof(listItem->mac),jsonItem->valuestring);
        }

        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_DEVICE_TYPE))
        {
            listItem->type = jsonItem->valueint;
        }

        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_DOOR_USERNAME))
        {
            uStrSafeCopy(listItem->doorUsername,sizeof(listItem->doorUsername),jsonItem->valuestring);
        }

        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_DOOR_PASSWORD))
        {
            uStrSafeCopy(listItem->doorPassword,sizeof(listItem->doorPassword),jsonItem->valuestring);
        }
        
        if(egsDoorsArray = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_EGS_DOORS))
        {
            egsDoorsTotal = cJSON_GetArraySize(egsDoorsArray);
            if(0 < egsDoorsTotal)
            {
                if(egsDoorsTotal > MQTT_EGS_DOORS_MAX_NUM)
                {
                    egsDoorsTotal = MQTT_EGS_DOORS_MAX_NUM;
                }

                for(egsDoorsCount = 0; egsDoorsCount < egsDoorsTotal; egsDoorsCount++)
                {
                    cJSON *egsDoorObject = NULL;
                    egsDoorObject = cJSON_GetArrayItem(egsDoorsArray, egsDoorsCount);
                    if(NULL == egsDoorObject)
                    {
                        return ERROR;
                    }
                    cJSON *no   = cJSON_GetObjectItem(egsDoorObject, FV_JSON_KEY_DOOR_NO);
                    cJSON *name = cJSON_GetObjectItem(egsDoorObject, FV_JSON_KEY_DOOR_NAME);
                    cJSON *dtmf = cJSON_GetObjectItem(egsDoorObject, FV_JSON_KEY_DTMF);

                    if (cJSON_IsNumber(no))
                    {
                        listItem->egsDoors[egsDoorsCount].egsDoorNo = no->valueint;
                    }

                    if (cJSON_IsString(name))
                    {
                        uStrSafeCopy(listItem->egsDoors[egsDoorsCount].egsDoorName,
                                    sizeof(listItem->egsDoors[egsDoorsCount].egsDoorName), 
                                    name->valuestring);
                    }
                    if (cJSON_IsString(dtmf))
                    {
                        uStrSafeCopy(listItem->egsDoors[egsDoorsCount].egsDoorDtmf,
                                    sizeof(listItem->egsDoors[egsDoorsCount].egsDoorDtmf), 
                                    dtmf->valuestring);
                    }
                }
            }
        }

        if(isPublicEgs)
        {
            listItem->isPublicEgs = TRUE;
        }
        else
        {
            listItem->isPublicEgs = FALSE;
        }

        if(jsonItem = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_ALLOW_MONITOR_DEVICE))
        {
            if(cJSON_IsNumber(jsonItem))
            {
                listItem->allowMonitorDevice = jsonItem->valueint;
            }
        }
        
        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_APP_TYPE))
        {
            listItem->appType = jsonItem->valueint;
        }

        if(membersArray = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_GROUP_MEMBERS))
        {
            membersTotal = cJSON_GetArraySize(membersArray);
            if(0 < membersTotal)
            {
                if(macsArray = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_GROUP_MACS))
                {
                    if(membersTotal != cJSON_GetArraySize(macsArray))
                    {
                        logError(mqttFvJsonLogName, "[%s][%d] mac total not equal member total!",__FUNCTION__,__LINE__);
                        goto error;
                    }
                }
                else
                {
                    logError(mqttFvJsonLogName, "[%s][%d] get groupMacs fail!",__FUNCTION__,__LINE__);
                    goto error;
                }

                if(ipArray = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_GROUP_IPS))
                {
                    if(membersTotal != cJSON_GetArraySize(ipArray))
                    {
                        logError(mqttFvJsonLogName, "[%s][%d] ip total not equal member total!",__FUNCTION__,__LINE__);
                        goto error;
                    }
                }
                else
                {
                    logError(mqttFvJsonLogName, "[%s][%d] get groupIps fail!",__FUNCTION__,__LINE__);
                    goto error;
                }

                if(typeArray = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_GROUP_TYPES))
                {
                    if(membersTotal != cJSON_GetArraySize(ipArray))
                    {
                        logError(mqttFvJsonLogName, "[%s][%d] dev type total not equal member total!",__FUNCTION__,__LINE__);
                        goto error;
                    }
                }
                else
                {
                    logError(mqttFvJsonLogName, "[%s][%d] get groupTypes fail!",__FUNCTION__,__LINE__);
                    goto error;
                }

                listItem->groupMemberList = uListInit(FALSE);
                if(listItem->groupMemberList)
                {
                    for(membersCount = 0; membersCount < membersTotal; membersCount++)
                    {
                        memberInfo = (mqttGroupMemberInfo_t *)uMalloc(sizeof(mqttGroupMemberInfo_t));
                        if(memberInfo)
                        {
                            uStrSafeCopy(memberInfo->sipNumber,sizeof(memberInfo->sipNumber),cJSON_GetArrayItem(membersArray,membersCount)->valuestring);
                            uStrSafeCopy(memberInfo->mac,sizeof(memberInfo->mac),cJSON_GetArrayItem(macsArray,membersCount)->valuestring);
                            uStrSafeCopy(memberInfo->ip,sizeof(memberInfo->ip),cJSON_GetArrayItem(ipArray,membersCount)->valuestring);
                            memberInfo->type = cJSON_GetArrayItem(typeArray,membersCount)->valueint;
                            uListAppend(listItem->groupMemberList,(addr_t)memberInfo);
                        }
                    }
                }
                else
                {
                    logError(mqttFvJsonLogName, "[%s][%d]member list init error!",__FUNCTION__,__LINE__);
                }
            }
        }
        uListAppend(list,(addr_t)listItem);
    }
    else
    {
        logError(mqttFvJsonLogName, "[%s][%d] listItem is NULL!",__FUNCTION__,__LINE__);
        return ERROR;
    }
    return OK;
error:
    uListAppend(list,(addr_t)listItem);
    return ERROR;
}


STATIC status_t mqttLiftControlDoorphoneConfigInfoParse(cJSON *arrayItem ,mqttLiftControlConfigInfo_t *list)
{
    cJSON *jsonItem = NULL;
    cJSON *jsonItemData = NULL;
    int i;

    if(jsonItemData = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_ACTION))
    {
        list->action = jsonItemData->valueint;
    }

    if(jsonItemData = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_LIFT_LIST))
    {
        int total = cJSON_GetArraySize(jsonItemData);
        for (i = 0; i < total; i++) 
        {
            cJSON *item = cJSON_GetArrayItem(jsonItemData, i);
            if (!item) 
            {
                logDebug(mqttFvJsonLogName, "[%s][%d] item is NULL!",__FUNCTION__,__LINE__);
                continue;
            }
            mqttDoorphoneLiftItem_t *lift = (mqttDoorphoneLiftItem_t *)uMalloc(sizeof(mqttDoorphoneLiftItem_t));
            if (!lift)
            {
                logDebug(mqttFvJsonLogName, "[%s][%d] lift is NULL!",__FUNCTION__,__LINE__);
                continue;
            }                

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_MAC))
            {
                uStrSafeCopy(lift->mac,sizeof(lift->mac),jsonItem->valuestring);
            }

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_SERVER_IP))
            {
                uStrSafeCopy(lift->serverIp,sizeof(lift->serverIp),jsonItem->valuestring);
            }

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_SERVER_PORT))
            {
                lift->serverPort = jsonItem->valueint;
            }

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_LIFT_ENABLE))
            {
                lift->liftEnable = jsonItem->valueint;
            }
            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_USER_NAME))
            {
                uStrSafeCopy(lift->userName,sizeof(lift->userName),jsonItem->valuestring);                    
            }

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_PASSWD))
            {
                uStrSafeCopy(lift->passwd,sizeof(lift->passwd),jsonItem->valuestring);
            }
            // 插入链表
            uListAppend(list->liftList, (addr_t)lift);
        }
    }

    
    if(jsonItem = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_DEVICE_LOCATION))
    {
        list->deviceLocation = jsonItem->valueint;
    }

    return OK;
}


STATIC status_t mqttLiftControlIndoorConfigInfoParse(cJSON *arrayItem ,mqttLiftControlConfigInfo_t *list)
{
    cJSON *jsonItem = NULL;
    cJSON *jsonItemData = NULL;
    int i;

    if(jsonItemData = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_ACTION))
    {
        list->action = jsonItemData->valueint;
    }

    if(jsonItemData = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_LIFT_LIST))
    {
        int total = cJSON_GetArraySize(jsonItemData);
        for (i = 0; i < total; i++) 
        {
            cJSON *item = cJSON_GetArrayItem(jsonItemData, i);
            if (!item) 
            {
                logDebug(mqttFvJsonLogName, "[%s][%d] item is NULL!",__FUNCTION__,__LINE__);
                continue;
            }
            mqttIndoorLiftItem_t *lift = (mqttIndoorLiftItem_t *)uMalloc(sizeof(mqttIndoorLiftItem_t));
            if (!lift)
            {
                logDebug(mqttFvJsonLogName, "[%s][%d] lift is NULL!",__FUNCTION__,__LINE__);
                continue;
            }
            
            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_MAC))
            {
                uStrSafeCopy(lift->mac,sizeof(lift->mac),jsonItem->valuestring);
            }

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_SERVER_IP))
            {
                uStrSafeCopy(lift->serverIp,sizeof(lift->serverIp),jsonItem->valuestring);
            }

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_SERVER_PORT))
            {
                lift->serverPort = jsonItem->valueint;
            }

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_LIFT_ENABLE))
            {
                lift->liftEnable = jsonItem->valueint;
            }
            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_USER_NAME))
            {
                uStrSafeCopy(lift->userName,sizeof(lift->userName),jsonItem->valuestring);
            }

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_PASSWD))
            {
                uStrSafeCopy(lift->passwd,sizeof(lift->passwd),jsonItem->valuestring);
            }

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_LABEL))
            {
                uStrSafeCopy(lift->lable,sizeof(lift->lable),jsonItem->valuestring);
            }

            if(jsonItem = cJSON_GetObjectItem(item, FV_JSON_KEY_URL))
            {
                uStrSafeCopy(lift->url,sizeof(lift->url),jsonItem->valuestring);
            }
            // 插入链表
            uListAppend(list->liftList, (addr_t)lift);
        }
    }

    if(jsonItem = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_DEVICE_LOCATION))
    {
        list->deviceLocation = jsonItem->valueint;
    }

    return OK;
}

/**
 * @brief 释放
 */
STATIC status_t mqttLiftControlIndoorConfigInfoFree(mqttLiftControlConfigInfo_t *list)
{
    if (!list)
    {
        return ERROR;        
    }
    mqttDoorphoneLiftItem_t *DoorphoneLiftNode;
    mqttIndoorLiftItem_t *IndoorLiftNode;
    int32_t doorNum = 0;

    if(list->liftList)
    {
        doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    
        if(0 == doorNum) //indoor
        {
            while ((IndoorLiftNode = (mqttIndoorLiftItem_t *)uListRemove(list->liftList, 0)) != NULL)
            {
                uFree(IndoorLiftNode);
            }
        }
        else
        {
            while ((DoorphoneLiftNode = (mqttDoorphoneLiftItem_t *)uListRemove(list->liftList, 0)) != NULL)
            {
                uFree(DoorphoneLiftNode);
            }
        }
    }
    return OK;
}


STATIC status_t mqttIpcCameraListFree(ulist_t *list)
{
    mqttIpcCameraInfo_t *node = NULL;

    if (NULL == list)
    {
        return ERROR;
    }
    while (NULL != (node = (mqttIpcCameraInfo_t *)uListRemove(list, 0)))
    {
        uFree(node);
        node = NULL;
    }
    uListUninit(list);
    return OK;
}

/**
 * @brief 解析 ipc_camera_set 的 data 数组并交给 onMqttIpcCameraHandleCb 处理
 */
STATIC status_t mqttFvCfgIpcCameraSetProcess(cJSON *root)
{
    cJSON *array = NULL;
    cJSON *arrayItem = NULL;
    cJSON *urlItem = NULL;
    cJSON *refidItem = NULL;
    cJSON *actionItem = NULL;
    cJSON *nameItem = NULL;
    cJSON *firstRow = NULL;
    mqttIpcCameraInfo_t *camItem = NULL;
    ulist_t *cameraList = NULL;
    mqttListAction_e listAction = MQTT_LIST_SET;
    status_t ret = ERROR;
    int32_t total = 0;
    int32_t i = 0;

    if (NULL == root)
    {
        return ERROR;
    }
    if (!gMqttInfoHandle.onMqttIpcCameraHandleCb)
    {
        logWarn(mqttFvJsonLogName, "[%s][%d] onMqttIpcCameraHandleCb is NULL!", __FUNCTION__, __LINE__);
        return ERROR;
    }

    if (!(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)))
    {
        logWarn(mqttFvJsonLogName, "%s get data fail ", __FUNCTION__);
        return ERROR;
    }
    if (!cJSON_IsArray(array))
    {
        logWarn(mqttFvJsonLogName, "%s ipc_camera data is not array ", __FUNCTION__);
        return ERROR;
    }

    firstRow = cJSON_GetArrayItem(array, 0);
    if (firstRow && (actionItem = cJSON_GetObjectItem(firstRow, FV_JSON_KEY_ACTION)) && cJSON_IsNumber(actionItem))
    {
        if (MQTT_LIST_DEL == actionItem->valueint)
        {
            listAction = MQTT_LIST_DEL;
        }
        else
        {
            listAction = MQTT_LIST_SET;
        }
    }

    cameraList = uListInit(FALSE);
    if (!cameraList)
    {
        logWarn(mqttFvJsonLogName, "%s uListInit fail", __FUNCTION__);
        return ERROR;
    }

    total = cJSON_GetArraySize(array);
    for (i = 0; i < total; i++)
    {
        if (!(arrayItem = cJSON_GetArrayItem(array, i)))
        {
            continue;
        }
        urlItem = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_URL);
        refidItem = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_REFID);
        nameItem = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_NAME);
        if (!urlItem || !refidItem || !nameItem)
        {
            continue;
        }
        if (!cJSON_IsString(urlItem) || !urlItem->valuestring || 0 == strlen(urlItem->valuestring))
        {
            logWarn(mqttFvJsonLogName, "%s row %d url invalid", __FUNCTION__, i);
            continue;
        }
        if (!cJSON_IsString(refidItem) || !refidItem->valuestring || 0 == strlen(refidItem->valuestring))
        {
            logWarn(mqttFvJsonLogName, "%s row %d refid invalid (string required)", __FUNCTION__, i);
            continue;
        }
        if (!cJSON_IsString(nameItem) || !nameItem->valuestring || 0 == strlen(nameItem->valuestring))
        {
            logWarn(mqttFvJsonLogName, "%s row %d name invalid (string required)", __FUNCTION__, i);
            continue;
        }

        camItem = (mqttIpcCameraInfo_t *)uMalloc(sizeof(mqttIpcCameraInfo_t));
        if (!camItem)
        {
            mqttIpcCameraListFree(cameraList);
            return ERROR;
        }
        memset(camItem, 0, sizeof(*camItem));
        uStrSafeCopy(camItem->url, sizeof(camItem->url), urlItem->valuestring);
        uStrSafeCopy(camItem->refid, sizeof(camItem->refid), refidItem->valuestring);
        uStrSafeCopy(camItem->name, sizeof(camItem->name), nameItem->valuestring);
        uListAppend(cameraList, (addr_t)camItem);
        camItem = NULL;
    }

    if (NULL == uListGet(cameraList, 0))
    {
        logWarn(mqttFvJsonLogName, "%s no valid ipc camera entries", __FUNCTION__);
        mqttIpcCameraListFree(cameraList);
        return ERROR;
    }

    ret = gMqttInfoHandle.onMqttIpcCameraHandleCb(cameraList, listAction);
    mqttIpcCameraListFree(cameraList);
    if (OK != ret)
    {
        return ERROR;
    }

    return OK;
}

STATIC status_t mqttGroupCallParse(cJSON *arrayItem ,ulist_t *list,bool_t *modifyFlag)
{
    cJSON *jsonItem = NULL;
    cJSON *membersArray = NULL;
    cJSON *macsArray = NULL;
    cJSON *ipArray = NULL;
    cJSON *modifyArray = NULL;
    mqttGroupMemberInfo_t *memberInfo = NULL;
    mqttGroupModifyInfo_t *modifyInfo = NULL;
    mqttGroupCallInfo_t *listItem = NULL;
    int32_t membersTotal = 0;
    int32_t membersCount = 0;

    listItem = (mqttGroupCallInfo_t *)uMalloc(sizeof(mqttGroupCallInfo_t));
    if(listItem)
    {
        if(jsonItem = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_CALL_NUMBER))
        {
            uStrSafeCopy(listItem->groupCallNumber,sizeof(listItem->groupCallNumber),jsonItem->valuestring);
        }

        if(membersArray = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_GROUP_MEMBERS))
        {
            membersTotal = cJSON_GetArraySize(membersArray);
            if(0 < membersTotal)
            {
                if(macsArray = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_GROUP_MACS))
                {
                    if(membersTotal != cJSON_GetArraySize(macsArray))
                    {
                        logError(mqttFvJsonLogName, "[%s][%d] mac total not equal member total!",__FUNCTION__,__LINE__);
                        goto error;
                    }
                }

                if(ipArray = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_GROUP_IPS))
                {
                    if(membersTotal != cJSON_GetArraySize(ipArray))
                    {
                        logError(mqttFvJsonLogName, "[%s][%d] ip total not equal member total!",__FUNCTION__,__LINE__);
                        goto error;
                    }
                }

                listItem->groupMemberList = uListInit(FALSE);
                if(listItem->groupMemberList)
                {
                    for(membersCount = 0; membersCount < membersTotal; membersCount++)
                    {
                        memberInfo = (mqttGroupMemberInfo_t *)uMalloc(sizeof(mqttGroupMemberInfo_t));
                        if(memberInfo)
                        {
                            uStrSafeCopy(memberInfo->sipNumber,sizeof(memberInfo->sipNumber),cJSON_GetArrayItem(membersArray,membersCount)->valuestring);
                            uStrSafeCopy(memberInfo->mac,sizeof(memberInfo->mac),cJSON_GetArrayItem(macsArray,membersCount)->valuestring);
                            uStrSafeCopy(memberInfo->ip,sizeof(memberInfo->ip),cJSON_GetArrayItem(ipArray,membersCount)->valuestring);
                            uListAppend(listItem->groupMemberList,(addr_t)memberInfo);
                        }
                    }
                }
                else
                {
                    logError(mqttFvJsonLogName, "[%s][%d]member list init error!",__FUNCTION__,__LINE__);
                }
            }
            if(modifyArray = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_GROUP_MODIFY_MACS))
            {
                membersTotal = cJSON_GetArraySize(modifyArray);
                if(0 < membersTotal)
                {
                    listItem->groupModifyList = uListInit(FALSE);
                    if(listItem->groupModifyList)
                    {
                        for(membersCount = 0; membersCount < membersTotal; membersCount++)
                        {
                            modifyInfo = (mqttGroupModifyInfo_t *)uMalloc(sizeof(mqttGroupModifyInfo_t));
                            if(modifyInfo)
                            {
                                uStrSafeCopy(modifyInfo->mac,sizeof(modifyInfo->mac),cJSON_GetArrayItem(modifyArray,membersCount)->valuestring);
                                uListAppend(listItem->groupModifyList,(addr_t)modifyInfo);
                                *modifyFlag = TRUE;
                            }
                        }
                    }
                    else
                    {
                        logError(mqttFvJsonLogName, "[%s][%d]member list init error!",__FUNCTION__,__LINE__);
                    }
                }
            }

        }
        uListAppend(list,listItem);
    }
    else
    {
        logError(mqttFvJsonLogName, "[%s][%d] listItem is NULL!",__FUNCTION__,__LINE__);
        return ERROR;
    }
    return OK;
error:
    uFree(listItem);
    listItem = NULL;
    return ERROR;
}

/* 创建一条 FCMS 群呼规则联系人/房间行；number 保存房间 rule 或成员 mac，ip/sipNumber 另存。 */
STATIC mqttGroupCallRuleContact_t *mqttGroupCallRuleContactNew(const char *name, const char *number,
    const char *belongGroup, int32_t deviceType, int32_t sipLine, const char *ip, const char *sipNumber)
{
    mqttGroupCallRuleContact_t *row = (mqttGroupCallRuleContact_t *)uMalloc(sizeof(mqttGroupCallRuleContact_t));

    if(!row)
    {
        return NULL;
    }
    memset(row, 0, sizeof(*row));
    if(name)
    {
        uStrSafeCopy(row->name, sizeof(row->name), name);
    }
    if(number)
    {
        uStrSafeCopy(row->number, sizeof(row->number), number);
    }
    if(belongGroup)
    {
        uStrSafeCopy(row->belongGroup, sizeof(row->belongGroup), belongGroup);
    }
    row->deviceType = deviceType;
    row->sipLine = sipLine;
    if(ip)
    {
        uStrSafeCopy(row->ip, sizeof(row->ip), ip);
    }
    if(sipNumber)
    {
        uStrSafeCopy(row->sipNumber, sizeof(row->sipNumber), sipNumber);
    }
    return row;
}

STATIC void mqttGroupCallRuleBlockDestroy(mqttGroupCallRuleBlock_t *block)
{
    mqttGroupCallRuleContact_t *row = NULL;

    if(!block)
    {
        return;
    }
    if(block->contactList)
    {
        while(NULL != (row = (mqttGroupCallRuleContact_t *)uListRemove(block->contactList, 0)))
        {
            logInfo(mqttFvJsonLogName,
                "%s mqttGroupCallRuleContact: name=[%s] number=[%s] belongGroup=[%s] deviceType=%d sipLine=%d ip=[%s] sipNumber=[%s]",
                __FUNCTION__, row->name, row->number, row->belongGroup, (int)row->deviceType, (int)row->sipLine,
                row->ip, row->sipNumber);
            uFree(row);
            row = NULL;
        }
        uListUninit(block->contactList);
        block->contactList = NULL;
    }
    uFree(block);
}

void mqttGroupCallRuleListFree(ulist_t *blockList)
{
    mqttGroupCallRuleBlock_t *block = NULL;

    if(!blockList)
    {
        return;
    }
    while(NULL != (block = (mqttGroupCallRuleBlock_t *)uListRemove(blockList, 0)))
    {
        mqttGroupCallRuleBlockDestroy(block);
        block = NULL;
    }
    uListUninit(blockList);
}

STATIC status_t mqttGroupCallRuleUnitNameToBuf(cJSON *node, char *buf, size_t bufSz)
{
    cJSON *first = NULL;

    if(!buf || 0 == bufSz)
    {
        return ERROR;
    }
    buf[0] = '\0';
    if(!node)
    {
        return OK;
    }
    if(cJSON_IsString(node) && node->valuestring)
    {
        uStrSafeCopy(buf, bufSz, node->valuestring);
        return OK;
    }
    if(cJSON_IsArray(node) && cJSON_GetArraySize(node) > 0)
    {
        first = cJSON_GetArrayItem(node, 0);
        if(first && cJSON_IsString(first) && first->valuestring)
        {
            uStrSafeCopy(buf, bufSz, first->valuestring);
        }
        return OK;
    }
    return OK;
}

STATIC int32_t mqttGroupCallRuleClientValueToEntryType(int32_t clientVal)
{
    switch(clientVal)
    {
    case DEVICE_CLIENT_INDOORS:
        return (int32_t)MQTT_GROUP_CALL_ENTRY_TYPE_INDOOR;
    case DEVICE_CLIENT_DOOR_PHONE:
        return (int32_t)MQTT_GROUP_CALL_ENTRY_TYPE_ACCESS;
    case DEVICE_CLIENT_APP:
        return (int32_t)MQTT_GROUP_CALL_ENTRY_TYPE_PHONE_APP;
    default:
        return (int32_t)MQTT_GROUP_CALL_ENTRY_TYPE_CONTACT;
    }
}

/* 解析房间规则号：优先 groupCallNumber，无则回退 callNumber；displayNumber 用于展示名。 */
STATIC const char *mqttGroupCallRuleRoomNumberGet(cJSON *arrayItem, const char **displayNumber)
{
    cJSON *groupCallNumber = NULL;
    cJSON *callNumber = NULL;
    const char *roomRule = NULL;
    const char *roomDisplay = NULL;

    if(displayNumber)
    {
        *displayNumber = NULL;
    }
    if(!arrayItem)
    {
        return NULL;
    }

    groupCallNumber = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_GROUP_CALL_NUMBER);
    if(groupCallNumber && cJSON_IsString(groupCallNumber) && groupCallNumber->valuestring
        && groupCallNumber->valuestring[0])
    {
        roomRule = groupCallNumber->valuestring;
    }

    callNumber = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_CALL_NUMBER);
    if(callNumber && cJSON_IsString(callNumber) && callNumber->valuestring && callNumber->valuestring[0])
    {
        roomDisplay = callNumber->valuestring;
        if(!roomRule)
        {
            roomRule = callNumber->valuestring;
        }
    }

    if(displayNumber)
    {
        *displayNumber = roomDisplay ? roomDisplay : roomRule;
    }
    return roomRule;
}

/* 解析 FCMS group_contacts_act 的一条 data；unitNumber/unitName 成对下发，前者为楼栋 rule 键，后者为展示名。 */
STATIC status_t mqttGroupCallRuleParse(cJSON *arrayItem, ulist_t *blockList)
{
    cJSON *contactsArray = NULL;
    cJSON *contactNode = NULL;
    cJSON *nameNode = NULL;
    cJSON *numberNode = NULL;
    cJSON *macNode = NULL;
    cJSON *ipNode = NULL;
    cJSON *devTypeNode = NULL;
    mqttGroupCallRuleBlock_t *block = NULL;
    mqttGroupCallRuleContact_t *row = NULL;
    char unitNumberBuf[MQTT_BUFFER_SIZE_64] = {0};
    char unitNameBuf[MQTT_BUFFER_SIZE_64] = {0};
    const char *belongGroup = NULL;
    const char *roomRule = NULL;
    const char *roomDisplay = NULL;
    const char *memberNumber = NULL;
    const char *memberName = NULL;
    const char *memberMac = NULL;
    const char *memberIp = NULL;
    const char *memberSipNumber = NULL;
    int32_t total = 0;
    int32_t i = 0;
    int32_t entryTypeForMember = 0;
    int32_t clientVal = 0;
    status_t appendRet = 0;

    roomRule = mqttGroupCallRuleRoomNumberGet(arrayItem, &roomDisplay);
    if(!roomRule || !roomRule[0])
    {
        logWarn(mqttFvJsonLogName, "[%s][%d] groupCallNumber/callNumber missing or empty", __FUNCTION__, __LINE__);
        return ERROR;
    }

    block = (mqttGroupCallRuleBlock_t *)uMalloc(sizeof(mqttGroupCallRuleBlock_t));
    if(!block)
    {
        logError(mqttFvJsonLogName, "[%s][%d] block malloc fail", __FUNCTION__, __LINE__);
        return ERROR;
    }
    memset(block, 0, sizeof(*block));
    block->contactList = uListInit(FALSE);
    if(!block->contactList)
    {
        logError(mqttFvJsonLogName, "[%s][%d] contactList init fail", __FUNCTION__, __LINE__);
        uFree(block);
        return ERROR;
    }

    (void)mqttGroupCallRuleUnitNameToBuf(cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_UNIT_NUMBER), unitNumberBuf,
        sizeof(unitNumberBuf));
    (void)mqttGroupCallRuleUnitNameToBuf(cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_UNIT_NAME), unitNameBuf,
        sizeof(unitNameBuf));

    belongGroup = "";
    if(unitNumberBuf[0] && unitNameBuf[0])
    {
        belongGroup = unitNumberBuf;
        uStrSafeCopy(block->buildingName, sizeof(block->buildingName), unitNameBuf);
    }
    else if(unitNumberBuf[0] || unitNameBuf[0])
    {
        logWarn(mqttFvJsonLogName, "[%s][%d] unitNumber and unitName must both be present or both absent",
            __FUNCTION__, __LINE__);
    }

    row = mqttGroupCallRuleContactNew(roomDisplay ? roomDisplay : roomRule, roomRule, belongGroup,
        (int32_t)MQTT_GROUP_CALL_ENTRY_TYPE_ROOM, MQTT_GROUP_CALL_RULE_SIP_LINE_AUTO, NULL, NULL);
    if(!row)
    {
        logError(mqttFvJsonLogName, "[%s][%d] group header row malloc fail", __FUNCTION__, __LINE__);
        goto error;
    }
    appendRet = uListAppend(block->contactList, (addr_t)row);
    if(appendRet == ERROR)
    {
        logError(mqttFvJsonLogName, "[%s][%d] group header contactList append fail", __FUNCTION__, __LINE__);
        goto error;
    }
    row = NULL;

    contactsArray = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_GROUP_CONTACTS);
    if(!contactsArray)
    {
        uListAppend(blockList, (addr_t)block);
        return OK;
    }
    if(!cJSON_IsArray(contactsArray))
    {
        logError(mqttFvJsonLogName, "[%s][%d] groupContacts not array", __FUNCTION__, __LINE__);
        goto error;
    }
    total = cJSON_GetArraySize(contactsArray);

    for(i = 0; i < total; i++)
    {
        contactNode = cJSON_GetArrayItem(contactsArray, i);
        if(!contactNode || !cJSON_IsObject(contactNode))
        {
            logError(mqttFvJsonLogName, "[%s][%d] groupContacts[%d] invalid", __FUNCTION__, __LINE__, (int)i);
            goto error;
        }

        numberNode = cJSON_GetObjectItem(contactNode, FV_JSON_KEY_SIP_NUMBER);
        ipNode = cJSON_GetObjectItem(contactNode, FV_JSON_KEY_IP);
        memberMac = NULL;
        memberIp = NULL;
        memberSipNumber = NULL;
        macNode = cJSON_GetObjectItem(contactNode, FV_JSON_KEY_MAC);
        if(macNode && cJSON_IsString(macNode) && macNode->valuestring && macNode->valuestring[0])
        {
            memberMac = macNode->valuestring;
        }
        if(numberNode && cJSON_IsString(numberNode) && numberNode->valuestring && numberNode->valuestring[0])
        {
            memberSipNumber = numberNode->valuestring;
        }
        if(ipNode && cJSON_IsString(ipNode) && ipNode->valuestring && ipNode->valuestring[0])
        {
            memberIp = ipNode->valuestring;
        }
        memberNumber = memberMac;
        if(!memberNumber)
        {
            logError(mqttFvJsonLogName, "[%s][%d] groupContacts[%d] mac invalid", __FUNCTION__, __LINE__, (int)i);
            goto error;
        }
        if((!memberSipNumber || !memberSipNumber[0]) && (!memberIp || !memberIp[0]))
        {
            logError(mqttFvJsonLogName, "[%s][%d] groupContacts[%d] sipNumber/ip invalid", __FUNCTION__, __LINE__, (int)i);
            goto error;
        }

        nameNode = cJSON_GetObjectItem(contactNode, FV_JSON_KEY_NAME);
        memberName = memberSipNumber ? memberSipNumber : (memberIp ? memberIp : memberNumber);
        if(nameNode && cJSON_IsString(nameNode) && nameNode->valuestring && nameNode->valuestring[0])
        {
            memberName = nameNode->valuestring;
        }

        entryTypeForMember = (int32_t)MQTT_GROUP_CALL_ENTRY_TYPE_CONTACT;
        devTypeNode = cJSON_GetObjectItem(contactNode, FV_JSON_KEY_DEVICE_TYPE);
        if(devTypeNode)
        {
            if(cJSON_IsString(devTypeNode) && devTypeNode->valuestring && devTypeNode->valuestring[0])
            {
                clientVal = (int32_t)atoi(devTypeNode->valuestring);
                entryTypeForMember = mqttGroupCallRuleClientValueToEntryType(clientVal);
            }
            else if(cJSON_IsNumber(devTypeNode))
            {
                clientVal = devTypeNode->valueint;
                entryTypeForMember = mqttGroupCallRuleClientValueToEntryType(clientVal);
            }
        }

        row = mqttGroupCallRuleContactNew(memberName, memberNumber, roomRule,
            entryTypeForMember, MQTT_GROUP_CALL_RULE_SIP_LINE_AUTO, memberIp, memberSipNumber);
        if(!row)
        {
            logError(mqttFvJsonLogName, "[%s][%d] member row malloc fail", __FUNCTION__, __LINE__);
            goto error;
        }
        appendRet = uListAppend(block->contactList, (addr_t)row);
        if(appendRet == ERROR)
        {
            logError(mqttFvJsonLogName, "[%s][%d] groupContacts[%d] contactList append fail", __FUNCTION__, __LINE__, (int)i);
            goto error;
        }
        row = NULL;
    }

    uListAppend(blockList, (addr_t)block);
    return OK;
error:
    if(row)
    {
        uFree(row);
        row = NULL;
    }
    mqttGroupCallRuleBlockDestroy(block);
    return ERROR;
}

STATIC status_t egsMqttEventProfileAdd(mqttTimesInfo_t *timesInfo)
{
    egsProfileInfo_t info;
    int32_t id;

    if (!timesInfo)
    {
        logWarn(mqttFvJsonLogName, "%s param error !", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFvJsonLogName, "%s action=%d !", __FUNCTION__, timesInfo->action);

    if (strlen(timesInfo->refid) == 0)
    {
        logWarn(mqttFvJsonLogName, "%s refid empty !", __FUNCTION__);
        return ERROR;
    }

    id = mqttGetEgsProfileIdByRefId(timesInfo->refid);
    if (timesInfo->action == MQTT_LIST_DEL)
    {
        if (!id)
        {
            logInfo(mqttFvJsonLogName, "%s not exit !", __FUNCTION__);
            return OK;
        }
        mqttDelEgsProfileById(id);
        return OK;
    }

    memset(&info, 0, sizeof(egsProfileInfo_t));
    info.source = EGS_SOURCE_MANUAL_HTTPAPI;
    info.type = timesInfo->type-1;
    uStrSafeCopy(info.name, sizeof(info.name), timesInfo->name); 
    uStrSafeCopy(info.date, sizeof(info.date), timesInfo->data);
    uStrSafeCopy(info.sTime, sizeof(info.sTime), timesInfo->sTime);
    uStrSafeCopy(info.eTime, sizeof(info.eTime), timesInfo->eTime);
    uStrSafeCopy(info.refId, sizeof(info.refId), timesInfo->refid);

    if (id)
    {
        mqttSetEgsProfileById(&info, id);
    }
    else
    {
        mqttAddEgsProfile(&info);
    }
    
    return OK;
}

STATIC status_t mqttAlarmZoneModeSet(int32_t mode)
{
    int32_t ret = -1;
    char value[NAME_LEN_MAX] = {0};

    snprintf(value,sizeof(value),"%d",mode);
    ret = configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_INPUT_ALARM_MODE, value);
    if(ret)
    {
        logWarn(mqttFvJsonLogName, "%s value[%s] set error!", __FUNCTION__,value);
    }

    ret = configApplySave();
    if(ret)
    {
        logWarn(mqttFvJsonLogName, "%s configApplySave error! error code = [%d]", __FUNCTION__,configErrNoGet());
    }

    return OK;
}

STATIC status_t mqttGroupCallRuleDelete(cJSON *arrayItem)
{
    cJSON *item = NULL;
    int32_t i = 0;
    int32_t arraySize = 0;
    char value[NAME_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};
    char groupNumber[NAME_LEN_MAX] = {0};

    if(item = cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_CALL_NUMBER))
    {
        uStrSafeCopy(groupNumber,sizeof(groupNumber),item->valuestring);
        arraySize = configGroupTotalNumberGet(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST);
        for(i = 1; i <= arraySize;i++)
        {
            snprintf(itemName,sizeof(itemName),"%s%d %s",DIALPLAN_PREFIX,i,CONFIG_CFM_DIALPLAN_NUMBER);
            configItemValueGetWithLen(CONFIG_CFM_MODULE, CONFIG_CFM_DIALPLAN_LIST, itemName, value, sizeof(value));
            if(0 == strncmp(groupNumber,value,strlen(value)))
            {
                configGroupDelete(CONFIG_CFM_MODULE,CONFIG_CFM_DIALPLAN_LIST,i);
                break;
            }
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get callNumber fail ",__FUNCTION__);
    }

    return OK;
}

STATIC void mqttEgsUpdateRetryProcess(void *arg)
{
    mtUpdateResult_e ret = MT_UPDATE_RESULT_NONE;

    mqttUpdateLock();
    if (NULL == gMqttEgsUpdateRetryCtx)
    {
        logWarn(mqttFvJsonLogName, "[%s] gMqttEgsUpdateRetryCtx is NULL.", __FUNCTION__);
        mqttUpdateUnlock();
        return;
    }

    ret = mtUpdateRequest(&gMqttEgsUpdateRetryCtx->requestInfo);
    if ((MT_UPDATE_RESULT_OK==ret) || (MT_UPDATE_RESULT_SAME_FILE==ret)
        || (MT_UPDATE_RESULT_ERROR_CONTACT_FULL==ret)
        || (MT_UPDATE_RESULT_USER_LIST_FULL==ret) || (MT_UPDATE_RESULT_PERIOD_LIST_FULL==ret)
        || (MT_UPDATE_RESULT_REBOOT_WAITING==ret))
    {
        logInfo(mqttFvJsonLogName, "[%s] update success, ret=%d.", __FUNCTION__, (int)ret);
    }
    else
    {
        gMqttEgsUpdateRetryCtx->downloadCount++;
        if (gMqttEgsUpdateRetryCtx->downloadCount < gMqttEgsUpdateRetryCtx->requestInfo.retryTimes)
        {
            logWarn(mqttFvJsonLogName, "[%s] update fail ret=%d, retry %d/%d, url=%s.",
                    __FUNCTION__, (int)ret, gMqttEgsUpdateRetryCtx->downloadCount, gMqttEgsUpdateRetryCtx->requestInfo.retryTimes,
                    gMqttEgsUpdateRetryCtx->requestInfo.requestParam.fromUrl.url);
            gMqttEgsUpdateRetryCtx->timerId = uTimerAddSec(mqttEgsUpdateTimeOut, NULL, MQTT_MT_REUPDATE_TIME);
            mqttUpdateUnlock();
            return;
        }
    }

    gMqttEgsUpdateRetryCtx->downloadCount = 0;
    uFree(gMqttEgsUpdateRetryCtx->requestInfo.requestParam.fromUrl.url);
    gMqttEgsUpdateRetryCtx->requestInfo.requestParam.fromUrl.url = NULL;
    uFree(gMqttEgsUpdateRetryCtx);
    gMqttEgsUpdateRetryCtx = NULL;
    mqttUpdateUnlock();
}

STATIC void mqttEgsUpdateTimeOut(void *arg)
{
    mqttUpdateLock();
    if (gMqttEgsUpdateRetryCtx)
    {
        gMqttEgsUpdateRetryCtx->timerId = 0;
    }
    mqttUpdateUnlock();

    uAsyncCall(mqttEgsUpdateRetryProcess, NULL);
}

STATIC status_t mqttEgsUpdateProcess(char *updateUrl)
{
    int32_t itemValue = 0;
    bool_t needUpdate = TRUE;

    if(NULL == updateUrl)
    {
        logWarn(mqttFvJsonLogName, "%s updateUrl is NULL",__FUNCTION__);
        return ERROR;
    }

    logDebug(mqttFvJsonLogName, "[%s]updateUrl = [%s]",__FUNCTION__,updateUrl);

    itemValue = configItemValueGetInteger(CONFIG_MODULE_AP, "", CONFIG_AP_CHECK_FAILTIMES);

    mqttUpdateLock();
    if (NULL == gMqttEgsUpdateRetryCtx)
    {
        gMqttEgsUpdateRetryCtx = (mqttEgsUpdateRetryCtx_t *)uMalloc(sizeof(mqttEgsUpdateRetryCtx_t));
        if (NULL == gMqttEgsUpdateRetryCtx)
        {
            uFree(updateUrl);
            mqttUpdateUnlock();
            return ERROR;
        }
        memset(gMqttEgsUpdateRetryCtx, 0, sizeof(mqttEgsUpdateRetryCtx_t));

        gMqttEgsUpdateRetryCtx->requestInfo.mode = MT_FILE_UPDATE_BLOCKING;
        gMqttEgsUpdateRetryCtx->requestInfo.infc = MT_UPDATE_INTERFACE_WEB;
        gMqttEgsUpdateRetryCtx->requestInfo.from = MT_UPDATE_FROM_URL;
        gMqttEgsUpdateRetryCtx->requestInfo.fileType = MT_FILE_UPDATE_USERLIST;
        gMqttEgsUpdateRetryCtx->requestInfo.fileName = NULL;
        gMqttEgsUpdateRetryCtx->requestInfo.digest = NULL;
        gMqttEgsUpdateRetryCtx->requestInfo.key = NULL;
        gMqttEgsUpdateRetryCtx->requestInfo.requestParam.fromUrl.url = uStrGetCopy(updateUrl);
        gMqttEgsUpdateRetryCtx->requestInfo.requestParam.fromUrl.user = NULL;
        gMqttEgsUpdateRetryCtx->requestInfo.requestParam.fromUrl.password = NULL;
    }
    else
    {
        if (gMqttEgsUpdateRetryCtx->timerId)
        {
            uTimerDel(gMqttEgsUpdateRetryCtx->timerId);
            gMqttEgsUpdateRetryCtx->timerId = 0;
        }
        else
        {
            needUpdate = FALSE;
        }

        uFree(gMqttEgsUpdateRetryCtx->requestInfo.requestParam.fromUrl.url);
        gMqttEgsUpdateRetryCtx->requestInfo.requestParam.fromUrl.url = uStrGetCopy(updateUrl);
    }

    uFree(updateUrl);
    updateUrl = NULL;

    if (itemValue > 0)
    {
        gMqttEgsUpdateRetryCtx->requestInfo.retryTimes = itemValue;
    }
    else
    {
        gMqttEgsUpdateRetryCtx->requestInfo.retryTimes = 1;
    }
    
    if (NULL == gMqttEgsUpdateRetryCtx->requestInfo.requestParam.fromUrl.url)
    {
        logError(mqttFvJsonLogName, "[%s] uStrGetCopy fail.", __FUNCTION__);
        uFree(gMqttEgsUpdateRetryCtx->requestInfo.requestParam.fromUrl.url);
        uFree(gMqttEgsUpdateRetryCtx);
        gMqttEgsUpdateRetryCtx = NULL;
        mqttUpdateUnlock();
        return ERROR;
    }
    mqttUpdateUnlock();

    uEventRaise("EGS_SUMMARY_INFO_DEL_DEFAULT_PWD_DB", NULL, 0);
    uEventRaise("EGS_SUMMARY_INFO_DEL_FCMS_SOURCE_DB", NULL, 0);
    
    if (needUpdate)
    {
        mqttEgsUpdateTimeOut(NULL);
    }

    return OK;
}

status_t fvCfgMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst)
{
    cJSON *root, *item, *array, *arrayItem, *data;
    cJSON *membersArray, *membersArrayItem;
    int32_t ret = OK;
    int32_t total,i;
    int32_t membersTotal,membersCount;
    bool_t checkRes;

    root = cJSON_Parse(src);
    if(!root) 
    {
        logWarn(mqttFvJsonLogName, "%s parse error",__FUNCTION__);
        return ERROR;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_TYPE)) 
    {
        if (!item->valuestring)
        {
            logWarn(mqttFvJsonLogName, "%s msgType value empty ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_DEVICE_MANAGE_ADD_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_DEVICE_MANAGE_ADD;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_DEVICE_MANAGE_DELETE_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_DEVICE_MANAGE_DELETE;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_DEVICE_MANAGE_MODIFY_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_DEVICE_MANAGE_MODIFY;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_CFG_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_CFG;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_TIMES_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_TIMES_SET;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_EGS_CSV_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_EGS_CSV_SET;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_EGS_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_EGS_SET;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_DEVICE_BLUETOOTH_SET_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_BLUETOOTH_SET;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_GROUP_CALL_RULE_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_GROUP_CALL_RULE;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_GROUP_CONTACTS_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_GROUP_CONTACTS;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_DEVICE_ARMING_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_ALARM_ZONE_SET;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_LIFT_CONTROL_CONFIG_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_LIFT_CONTROL_CONFIG;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_PUBLIC_EGS_ADD_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_PUBLIC_EGS_ADD;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_PUBLIC_EGS_DELETE_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_PUBLIC_EGS_DELETE;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_DOOR_OPEN_TYPE_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_DOOR_OPEN_TYPE;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_IPC_CAMERA_SET_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_IPC_CAMERA_SET;
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s msgType fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgType fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_ID)) 
    {
        uStrSafeCopy(dst->msgId, sizeof(dst->msgId), item->valuestring);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgId fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    checkRes = mqttMsgIdHaveCheck(dst->msgId);
    if(TRUE == checkRes)
    {
        logWarn(mqttFvJsonLogName, "%s mqtt msg id repeat",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
    else
    {
        //do nothing
    }
    if(MQTT_FV_MSG_TYPE_DEVICE_MANAGE_ADD == dst->type)
    {
        if(gMqttInfoHandle.onMqttDeviceManageHandleCb)
        {
            ulist_t *deviceList = NULL;
            if(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
            {
                deviceList = uListInit(FALSE);
                if(deviceList)
                {
                    total = cJSON_GetArraySize(array); 
                    for(i = 0; i < total; i++)
                    {
                        if (arrayItem = cJSON_GetArrayItem(array, i))
                        {
                            mqttDeviceManageParse(arrayItem, deviceList, FALSE);
                        }
                    }
                    gMqttInfoHandle.onMqttDeviceManageHandleCb(deviceList,MQTT_LIST_SET);
                }
                else
                {
                    logError(mqttFvJsonLogName, "[%s][%d] deviceList is NULL!",__FUNCTION__,__LINE__);
                    ret = ERROR;
                    goto funcExit;
                }
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "[%s][%d] DeviceManage add cb is NULL!",__FUNCTION__,__LINE__);
        }
    }
    else if(MQTT_FV_MSG_TYPE_PUBLIC_EGS_ADD == dst->type)
    {
        if(gMqttInfoHandle.onMqttDeviceManageHandleCb)
        {
            ulist_t *deviceList = NULL;
            if(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
            {
                deviceList = uListInit(FALSE);
                if(deviceList)
                {
                    total = cJSON_GetArraySize(array); 
                    for(i = 0; i < total; i++)
                    {
                        if (arrayItem = cJSON_GetArrayItem(array, i))
                        {
                            mqttDeviceManageParse(arrayItem,deviceList, TRUE);
                        }
                    }
                    gMqttInfoHandle.onMqttDeviceManageHandleCb(deviceList, MQTT_LIST_SET);
                }
                else
                {
                    logError(mqttFvJsonLogName, "[%s][%d] deviceList is NULL!",__FUNCTION__,__LINE__);
                    ret = ERROR;
                    goto funcExit;
                }
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "[%s][%d] DeviceManage add cb is NULL!",__FUNCTION__,__LINE__);
        }
    }
    else if(MQTT_FV_MSG_TYPE_DEVICE_MANAGE_MODIFY == dst->type)
    {
        if(gMqttInfoHandle.onMqttDeviceManageHandleCb)
        {
            ulist_t *deviceList = NULL;
            if(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
            {
                deviceList = uListInit(FALSE);
                if(deviceList)
                {
                    total = cJSON_GetArraySize(array); 
                    for(i = 0; i < total; i++)
                    {
                        if (arrayItem = cJSON_GetArrayItem(array, i))
                        {
                            mqttDeviceManageParse(arrayItem,deviceList,FALSE);
                        }
                    }
                    gMqttInfoHandle.onMqttDeviceManageHandleCb(deviceList,MQTT_LIST_MODIFY);
                }
                else
                {
                    logError(mqttFvJsonLogName, "[%s][%d] deviceList is NULL!",__FUNCTION__,__LINE__);
                    ret = ERROR;
                    goto funcExit;
                }
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "[%s][%d] DeviceManage modify cb is NULL!",__FUNCTION__,__LINE__);
        }
    }
    else if(MQTT_FV_MSG_TYPE_DEVICE_MANAGE_DELETE == dst->type)
    {
        if(gMqttInfoHandle.onMqttDeviceManageHandleCb)
        {
            ulist_t *deviceList = NULL;
            if(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
            {
                deviceList = uListInit(FALSE);
                if(deviceList)
                {
                    total = cJSON_GetArraySize(array); 
                    for(i = 0; i < total; i++)
                    {
                        if (arrayItem = cJSON_GetArrayItem(array, i))
                        {
                            mqttDeviceManageParse(arrayItem,deviceList,FALSE);
                        }
                    }
                    gMqttInfoHandle.onMqttDeviceManageHandleCb(deviceList,MQTT_LIST_DEL);
                }
                else
                {
                    logError(mqttFvJsonLogName, "[%s][%d] deviceList is NULL!",__FUNCTION__,__LINE__);
                    ret = ERROR;
                    goto funcExit;
                }
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "[%s][%d] DeviceManage delete cb is NULL!",__FUNCTION__,__LINE__);
        }
    }
    else if(MQTT_FV_MSG_TYPE_PUBLIC_EGS_DELETE == dst->type)
    {
        if(gMqttInfoHandle.onMqttDeviceManageHandleCb)
        {
            ulist_t *deviceList = NULL;
            if(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
            {
                deviceList = uListInit(FALSE);
                if(deviceList)
                {
                    total = cJSON_GetArraySize(array); 
                    for(i = 0; i < total; i++)
                    {
                        if (arrayItem = cJSON_GetArrayItem(array, i))
                        {
                            mqttDeviceManageParse(arrayItem,deviceList,FALSE);
                        }
                    }
                    gMqttInfoHandle.onMqttDeviceManageHandleCb(deviceList,MQTT_LIST_DEL);
                }
                else
                {
                    logError(mqttFvJsonLogName, "[%s][%d] deviceList is NULL!",__FUNCTION__,__LINE__);
                    ret = ERROR;
                    goto funcExit;
                }
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "[%s][%d] DeviceManage delete cb is NULL!",__FUNCTION__,__LINE__);
        }
    }
    else if (MQTT_FV_MSG_TYPE_CFG == dst->type)
    {
        if(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
        {            
            total = cJSON_GetArraySize(array); 
            for(i = 0; i < total; i++)
            {
                if (arrayItem = cJSON_GetArrayItem(array, i))
                {
                    char dotName[NC_DOT_NAME_LEN_MAX], value[NC_VALUE_LEN_MAX];
                    
                    if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_KEY)) 
                    {
                        if (item->valuestring)
                        {
                            if (strncmp(item->valuestring, "cfg.", 4) == 0)
                            {
                                uStrSafeCopy(dotName, NC_DOT_NAME_LEN_MAX, item->valuestring);
                            }
                            else
                            {
                                memset(dotName, 0, NC_DOT_NAME_LEN_MAX);
                                sprintf(dotName, "cfg.%s", item->valuestring);
                            }
                        }
                    }
                    else 
                    {
                        logWarn(mqttFvJsonLogName, "%s get key fail ",__FUNCTION__);
                        ret = ERROR;
                        goto funcExit;
                    }
                    
                    if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_VALUE)) 
                    {
                        uStrSafeCopy(value, NC_VALUE_LEN_MAX, item->valuestring);
                    }
                    else 
                    {
                        logWarn(mqttFvJsonLogName, "%s get value fail ",__FUNCTION__);
                        ret = ERROR;
                        goto funcExit;
                    }
                    logDebug(mqttFvJsonLogName, "%s dotName=[%s],value=[%s] ",__FUNCTION__,dotName,value);
                    ncSetValue(dotName, value);
                }
            }
            ncExecute("rpc.config.save()");
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else if (MQTT_FV_MSG_TYPE_TIMES_SET == dst->type)
    {
        mqttTimesInfo_t timesInfo;
        if(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
        {
            total = cJSON_GetArraySize(array); 
            
            for(i = 0; i < total; i++)
            {
                if (arrayItem = cJSON_GetArrayItem(array, i))
                {
                    memset(&timesInfo, 0, sizeof(mqttTimesInfo_t));
                    if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_REFID)) 
                    {
                        uStrSafeCopy(timesInfo.refid, sizeof(timesInfo.refid), item->valuestring);
                    }
                    else
                    {
                        logWarn(mqttFvJsonLogName, "%s get refid fail ",__FUNCTION__);
                        ret = ERROR;
                        goto funcExit;
                    }
                    
                    if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_ACTION)) 
                    {
                        timesInfo.action = item->valueint;
                    }
                    
                    if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_TYPE)) 
                    {
                        timesInfo.type = item->valueint;
                    }
                    
                    if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_NAME)) 
                    {
                        uStrSafeCopy(timesInfo.name, sizeof(timesInfo.name), item->valuestring);
                    }                 
                    
                    
                    if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_DATA)) 
                    {
                        uStrSafeCopy(timesInfo.data, sizeof(timesInfo.data), item->valuestring);
                    }

                    if(item = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_FORMAT_TYPE)) 
                    {
                        mqttEgsProfileGetByFormatType(item->valueint, arrayItem, timesInfo.sTime,timesInfo.eTime);
                    }

                    egsMqttEventProfileAdd(&timesInfo);
                }
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else if(MQTT_FV_MSG_TYPE_EGS_CSV_SET == dst->type)
    {
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
        {
            if(item = cJSON_GetObjectItem(data,FV_JSON_KEY_URL))
            {
                uAsyncCall(mqttEgsUpdateProcess, uStrGetCopy(item->valuestring));
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get csv url fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else if(MQTT_FV_MSG_TYPE_EGS_SET == dst->type)
    {
        egsSummaryInfo_t egsInfo = {0};
        if(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
        {
            total = cJSON_GetArraySize(array);
            
            for(i = 0; i < total; i++)
            {
                if (arrayItem = cJSON_GetArrayItem(array, i))
                {
                    memset(&egsInfo, 0, sizeof(egsSummaryInfo_t));
                    mqttEgsHandlerProcess(arrayItem,&egsInfo);
                }
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else if(MQTT_FV_MSG_TYPE_BLUETOOTH_SET == dst->type)
    {
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
        {
            ret = mqttBlueToothInfoParse(data);
            if(ERROR == ret)
            {
                goto funcExit;
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else if(MQTT_FV_MSG_TYPE_GROUP_CALL_RULE == dst->type)
    {
        if(gMqttInfoHandle.onMqttGroupCalleHandleCb)
        {
            ulist_t *groupCallList = NULL;
            bool_t modify = FALSE;
            mqttListAction_e action = MQTT_LIST_INVALID;

            if(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
            {
                groupCallList = uListInit(FALSE);
                if(groupCallList)
                {
                    total = cJSON_GetArraySize(array);
                
                    for(i = 0; i < total; i++)
                    {
                        if (arrayItem = cJSON_GetArrayItem(array, i))
                        {
                            mqttGroupCallParse(arrayItem,groupCallList,&modify);
                        }
                    }
                    if(TRUE == modify)
                    {
                        gMqttInfoHandle.onMqttGroupCalleHandleCb(groupCallList,MQTT_LIST_MODIFY);
                    }
                    else
                    {
                        if(MQTT_LIST_SET == cJSON_GetObjectItem(arrayItem,FV_JSON_KEY_ACTION)->valueint)
                        {
                            gMqttInfoHandle.onMqttGroupCalleHandleCb(groupCallList,MQTT_LIST_SET);
                        }
                        else
                        {
                            gMqttInfoHandle.onMqttGroupCalleHandleCb(groupCallList,MQTT_LIST_DEL);
                        }
                    }
                }
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "[%s][%d] group call cb is NULL!",__FUNCTION__,__LINE__);
        }
    }
    else if(MQTT_FV_MSG_TYPE_GROUP_CONTACTS == dst->type)
    {
        if(gMqttInfoHandle.onMqttFcmsGroupCallRuleHandleCb)
        {
            cJSON *fcmsDataArray = NULL;
            cJSON *fcmsRuleLastItem = NULL;
            ulist_t *fcmsRuleList = NULL;
            mqttListAction_e fcmsAction = MQTT_LIST_INVALID;
            int32_t fcmsTotal = 0;
            int32_t j = 0;

            if(!(fcmsDataArray = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)))
            {
                logWarn(mqttFvJsonLogName, "%s group contacts get data fail ", __FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }

            fcmsTotal = cJSON_GetArraySize(fcmsDataArray);
            if(0 < fcmsTotal)
            {
                fcmsRuleLastItem = cJSON_GetArrayItem(fcmsDataArray, fcmsTotal - 1);
            }

            fcmsRuleList = uListInit(FALSE);
            if(fcmsRuleList)
            {
                for(j = 0; j < fcmsTotal; j++)
                {
                    if(arrayItem = cJSON_GetArrayItem(fcmsDataArray, j))
                    {
                        if(ERROR == mqttGroupCallRuleParse(arrayItem, fcmsRuleList))
                        {
                            mqttGroupCallRuleListFree(fcmsRuleList);
                            ret = ERROR;
                            goto funcExit;
                        }
                    }
                }
                if(fcmsRuleLastItem && (item = cJSON_GetObjectItem(fcmsRuleLastItem, FV_JSON_KEY_ACTION))
                    && MQTT_LIST_SET == item->valueint)
                {
                    fcmsAction = MQTT_LIST_SET;
                }
                else
                {
                    fcmsAction = MQTT_LIST_DEL;
                }
                gMqttInfoHandle.onMqttFcmsGroupCallRuleHandleCb(fcmsRuleList, fcmsAction);
            }
            else
            {
                logError(mqttFvJsonLogName, "[%s][%d] fcmsRuleList init fail", __FUNCTION__, __LINE__);
                ret = ERROR;
                goto funcExit;
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "[%s][%d] group contacts cb is NULL!", __FUNCTION__, __LINE__);
        }
    }
    else if(MQTT_FV_MSG_TYPE_ALARM_ZONE_SET == dst->type)
    {
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
        {
            if(item = cJSON_GetObjectItem(data,FV_JSON_KEY_MODE))
            {
                mqttAlarmZoneModeSet(item->valueint);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get mode fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else if(MQTT_FV_MSG_TYPE_LIFT_CONTROL_CONFIG == dst->type)
    {
        int32_t doorNum = 0;
        if(gMqttInfoHandle.onMqttLiftControlHandleCb)
        {            
            mqttLiftControlConfigInfo_t liftConfig;

            liftConfig.liftList = uListInit(FALSE);

            if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
            {
                doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);

                if(0 == doorNum) //indoor
                {
                    mqttLiftControlIndoorConfigInfoParse(item, &liftConfig);
                }
                else
                {
                    mqttLiftControlDoorphoneConfigInfoParse(item, &liftConfig);
                }
                gMqttInfoHandle.onMqttLiftControlHandleCb(&liftConfig);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
                ret = ERROR;
            }
            mqttLiftControlIndoorConfigInfoFree(&liftConfig);
            uListUninit(liftConfig.liftList);
        }
        else
        {
            logWarn(mqttFvJsonLogName, "[%s][%d] onMqttLiftControlHandleCb is NULL!",__FUNCTION__,__LINE__);
        }
    }
    else if(MQTT_FV_MSG_TYPE_DOOR_OPEN_TYPE == dst->type)
    {
        cJSON *doorNoItem = NULL;
        cJSON *openTypeItem = NULL;
        int32_t doorNoMask = 0;
        const char *openTypeStr = NULL;
        int32_t doorNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);

        if(array = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA))
        {
            total = cJSON_GetArraySize(array);
            for(i = 0; i < total; i++)
            {
                if(arrayItem = cJSON_GetArrayItem(array, i))
                {
                    doorNoItem = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_DOOR_NO);
                    openTypeItem = cJSON_GetObjectItem(arrayItem, FV_JSON_KEY_DOOR_OPEN_TYPE);
                    if (doorNoItem == NULL || openTypeItem == NULL)
                    {
                        continue;
                    }
                    /* doorNo 按二进制位解析：01=门锁1 10=门锁2 100=门锁3 1000=门锁4 ... */
                    doorNoMask = cJSON_IsNumber(doorNoItem) ? doorNoItem->valueint : 0;
                    openTypeStr = cJSON_IsString(openTypeItem) ? openTypeItem->valuestring : "";
                    if (openTypeStr == NULL)
                    {
                        openTypeStr = "";
                    }
                    if (doorNoMask & (1 << 0))
                    {
                        configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_RELAY1_OPEN_MODE, openTypeStr);
                    }
                    if (doorNoMask & (1 << 1) && doorNums >= 2)
                    {
                        configItemValueSet(CONFIG_EGS_MODULE, NULL, CONFIG_EGS_RELAY2_OPEN_MODE, openTypeStr);
                    }
                }
            }
            configApplySave();
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else if(MQTT_FV_MSG_TYPE_IPC_CAMERA_SET == dst->type)
    {
        ret = mqttFvCfgIpcCameraSetProcess(root);
        if (OK != ret)
        {
            goto funcExit;
        }
    }
    else
    {
        //do nothing
    }
funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

status_t fvDiagMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst)
{
    cJSON *root, *item, *data;
    int32_t ret = OK;
    bool_t checkRes;

    root = cJSON_Parse(src);
    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_ID))
    {
        uStrSafeCopy(dst->msgId, sizeof(dst->msgId), item->valuestring);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgId fail ", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    checkRes = mqttMsgIdHaveCheck(dst->msgId);
    if(TRUE == checkRes)
    {
        logWarn(mqttFvJsonLogName, "%s mqtt msg id repeat", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_TYPE))
    {
        if (!item->valuestring)
        {
            logWarn(mqttFvJsonLogName, "%s msgType value empty ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_SCREENSHOT_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_SCREENSHOT;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_UPLOAD_CFG_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_UPLOAD_CFG;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_GET_INFO_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_GET_INFO;
            goto funcExit;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_PING_START_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_PING_START;
        }
        else if(0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_PING_STOP_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_PING_STOP;
            goto funcExit;
        }
        else if(0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_TRACEROUTE_START_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_TRACEROUTE_START;
        }
        else if(0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_TRACEROUTE_STOP_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_TRACEROUTE_STOP;
            goto funcExit;
        }
        else if(0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_PCAP_START_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_PCAP_START;
        }
        else if(0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_PCAP_STOP_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_PCAP_STOP;
            goto funcExit;
        }
        else if(0 ==strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_LOG_START_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_LOG_START;
        }
        else if(0 ==strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_LOG_STOP_ACT))
        {
            dst->type = MQTT_FV_MSG_TYPE_LOG_STOP;
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s msgType fail ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgType fail ", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA))
    {
        if(MQTT_FV_MSG_TYPE_SCREENSHOT == dst->type || MQTT_FV_MSG_TYPE_UPLOAD_CFG  == dst->type ||
           MQTT_FV_MSG_TYPE_PING_START == dst->type || MQTT_FV_MSG_TYPE_TRACEROUTE_START == dst->type ||
           MQTT_FV_MSG_TYPE_PCAP_START == dst->type || MQTT_FV_MSG_TYPE_LOG_STOP == dst->type)
        {
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_UPLOAD_URL))
            {
                uStrSafeCopy(dst->u.diagInfo.url, sizeof(dst->u.diagInfo.url), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get upload url fail ", __FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_USERNAME))
            {
                uStrSafeCopy(dst->u.diagInfo.username, sizeof(dst->u.diagInfo.username), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get username fail ", __FUNCTION__);
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_PWD))
            {
                uStrSafeCopy(dst->u.diagInfo.password, sizeof(dst->u.diagInfo.password), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get password fail ", __FUNCTION__);
            }

            if(MQTT_FV_MSG_TYPE_UPLOAD_CFG  == dst->type)
            {
                if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_FILE_TYPE))
                {
                    uStrSafeCopy(dst->u.diagInfo.dataStr, sizeof(dst->u.diagInfo.dataStr), item->valuestring);
                }
                else
                {
                    logWarn(mqttFvJsonLogName, "%s get file type fail ", __FUNCTION__);
                    ret = ERROR;
                    goto funcExit;
                }
            }
            else if(MQTT_FV_MSG_TYPE_PING_START == dst->type || MQTT_FV_MSG_TYPE_TRACEROUTE_START == dst->type)
            {
                if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_DST_HOST))
                {
                    uStrSafeCopy(dst->u.diagInfo.dataStr, sizeof(dst->u.diagInfo.dataStr), item->valuestring);
                }
                else
                {
                    logWarn(mqttFvJsonLogName, "%s get dst host fail ", __FUNCTION__);
                    ret = ERROR;
                    goto funcExit;
                }

                if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_TIMES))
                {
                    if(item->valueint <= 0)
                    {
                        dst->u.diagInfo.times = 8;   //默认为8次
                    }
                    else
                    {
                        dst->u.diagInfo.times = item->valueint;
                    }
                }
                else
                {
                    logWarn(mqttFvJsonLogName, "%s get times fail ", __FUNCTION__);
                    ret = ERROR;
                    goto funcExit;
                }
            }
            else if(MQTT_FV_MSG_TYPE_PCAP_START == dst->type)
            {
                if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_DURATION))
                {
                    dst->u.diagInfo.times = item->valueint;
                }
                else
                {
                    logWarn(mqttFvJsonLogName, "%s get duration fail ", __FUNCTION__);
                    ret = ERROR;
                    goto funcExit;
                }
            }
        }

        if(MQTT_FV_MSG_TYPE_LOG_START == dst->type || MQTT_FV_MSG_TYPE_LOG_STOP == dst->type)
        {
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_LOG_LEVEL))
            {
                uStrSafeCopy(dst->u.diagInfo.dataStr, sizeof(dst->u.diagInfo.dataStr), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get log level fail ", __FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get data fail ", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

status_t fvNotifyMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst)
{
    cJSON *root, *item, *data;
    int32_t ret = OK;
    bool_t checkRes;

    root = cJSON_Parse(src);
    if(!root)
    {
        logWarn(mqttFvJsonLogName, "%s parse error", __FUNCTION__);
        return ERROR;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_ID))
    {
        uStrSafeCopy(dst->msgId, sizeof(dst->msgId), item->valuestring);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgId fail ", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    checkRes = mqttMsgIdHaveCheck(dst->msgId);
    if(TRUE == checkRes)
    {
        logWarn(mqttFvJsonLogName, "%s mqtt msg id repeat", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_TYPE))
    {
        if (!item->valuestring)
        {
            logWarn(mqttFvJsonLogName, "%s msgType value empty ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_MSG_PUSH))
        {
            dst->type = MQTT_FV_MSG_TYPE_MSG_PUSH;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_DEVICE_INFO_CHANGE_NOTIFY))
        {
            dst->type = MQTT_FV_MSG_TYPE_INFO_CHANGE_NOTIFY;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_CALL_MODE_NOTIFY))
        {
            dst->type = MQTT_FV_MSG_TYPE_CALL_MODE_NOTIFY;
        }
        else if (0 == strcasecmp(item->valuestring, FV_JSON_MSG_TYPE_CALL_SEQUENCE_NOTIFY))
        {
            dst->type = MQTT_FV_MSG_TYPE_CALL_SEQUENCE_NOTIFY;
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s msgType fail ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgType fail ", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(MQTT_FV_MSG_TYPE_MSG_PUSH == dst->type)
    {
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA))
        {
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_ID))
            {
                dst->u.notifyInfo.id = item->valueint;
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get id fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_CONTENT))
            {
                uStrSafeCopy(dst->u.notifyInfo.content, sizeof(dst->u.notifyInfo.content), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get content fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_CREATE_TIME))
            {
                uStrSafeCopy(dst->u.notifyInfo.createTime, sizeof(dst->u.notifyInfo.createTime), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get createTime fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_TITLE))
            {
                uStrSafeCopy(dst->u.notifyInfo.title, sizeof(dst->u.notifyInfo.title), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get title fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }

        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else if (MQTT_FV_MSG_TYPE_INFO_CHANGE_NOTIFY == dst->type)
    {
        mqttBaseInfoChangeInfo_t info = {0};
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA))
        {
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_MAC))
            {
                uStrSafeCopy(info.mac, sizeof(info.mac), item->valuestring);
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_IP))
            {
                uStrSafeCopy(info.ip, sizeof(info.ip), item->valuestring);
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_USERNAME))
            {
                uStrSafeCopy(info.username, sizeof(info.username), item->valuestring);
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_PWD))
            {
                uStrSafeCopy(info.password, sizeof(info.password), item->valuestring);
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_NAME))
            {
                uStrSafeCopy(info.name, sizeof(info.name), item->valuestring);
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_DOOR_USERNAME))
            {
                uStrSafeCopy(info.doorUsername, sizeof(info.doorUsername), item->valuestring);
            }

            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_DOOR_PASSWORD))
            {
                uStrSafeCopy(info.doorPassword, sizeof(info.doorPassword), item->valuestring);
            }
            
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_BLUETOOTH_MAC))
            {
                uStrSafeCopy(info.bluetoothMac, sizeof(info.bluetoothMac), item->valuestring);
            }

            if ((item = cJSON_GetObjectItem(data, FCMS_PNP_FDDP_KEY_HTTP_PORT)))
            {
                if (cJSON_IsNumber(item)) 
                {
                    info.port = item->valueint;
                } 
                else if (cJSON_IsString(item) && (item->valuestring != NULL)) 
                {
                    info.port = atoi(item->valuestring);
                }
            }

            if(gMqttInfoHandle.onMqttBaseInfoChangeHandleCb)
            {
                gMqttInfoHandle.onMqttBaseInfoChangeHandleCb(&info);
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else if(MQTT_FV_MSG_TYPE_CALL_MODE_NOTIFY == dst->type)
    {
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA))
        {
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_CALL_MODE))
            {
                if(gMqttInfoHandle.onMqttCallModeSetCb)
                {
                    gMqttInfoHandle.onMqttCallModeSetCb(item->valueint);
                }
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get callMode fail ", __FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
        
    }
    else if(MQTT_FV_MSG_TYPE_CALL_SEQUENCE_NOTIFY == dst->type)
    {
        mqttDialCallType_e dialCallType = MQTT_DIAL_CALL_NOROMAL;
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA))
        {
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_CALL_SEQUENCE))
            {
                dialCallType = item->valueint;
                uEventRaise("FCMS_DIAL_CALL_TYPE_SET", &dialCallType, sizeof(mqttDialCallType_e));
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get callSequence fail ", __FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
        
    }
    else
    {
        //do nothing
    }
    

    funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

status_t fvTokenAckMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst)
{
    mqttFvRinoLinkTokenAckInfo_t tokenInfo = {0};
    cJSON *root, *item, *data, *rtcToekn;
    int32_t ret = OK;
    bool_t checkRes;

    root = cJSON_Parse(src);
    if(!root)
    {
        logWarn(mqttFvJsonLogName, "%s parse error", __FUNCTION__);
        return ERROR;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_ID))
    {
        uStrSafeCopy(dst->msgId, sizeof(dst->msgId), item->valuestring);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgId fail ", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    checkRes = mqttMsgIdHaveCheck(dst->msgId);
    if(TRUE == checkRes)
    {
        logWarn(mqttFvJsonLogName, "%s mqtt msg id repeat", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
    dst->type = MQTT_FV_MSG_TYPE_TOKEN_ACK;
    if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_RAW_DATA))
    {
        if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_REJOIN))
        {
            tokenInfo.tokenGetInfo.rejoin = item->valueint;
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get rejoin fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }

        if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_CONNECT_ID))
        {
            tokenInfo.tokenGetInfo.connectId = item->valueint;
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get connectId fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }

        if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_TYPE))
        {
            tokenInfo.tokenGetInfo.type = item->valueint;
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get connectId fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }

        if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_REMOTE_NUMBER))
        {
            uStrSafeCopy(tokenInfo.tokenGetInfo.remoteNumber, sizeof(tokenInfo.tokenGetInfo.remoteNumber), item->valuestring);
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get connectId fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }

    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get rawData fail ", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA))
    {
        if(rtcToekn = cJSON_GetObjectItem(data, FV_JSON_KEY_RTC_TOKEN))
        {
            if(item = cJSON_GetObjectItem(rtcToekn, FV_JSON_KEY_UID))
            {
                tokenInfo.tokenGetInfo.uid = item->valueint;
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get uid fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }

            if(item = cJSON_GetObjectItem(rtcToekn, FV_JSON_KEY_CHANNEL_NAME))
            {
                uStrSafeCopy(tokenInfo.tokenGetInfo.channelName, sizeof(tokenInfo.tokenGetInfo.channelName), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get channelName fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }

            if(item = cJSON_GetObjectItem(rtcToekn, FV_JSON_KEY_RTC_TOKEN))
            {
                uStrSafeCopy(tokenInfo.tokenStr, sizeof(tokenInfo.tokenStr), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get tokenInfo fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }

            if(item = cJSON_GetObjectItem(rtcToekn, FV_JSON_KEY_EXPIRE_SECOND))
            {
                tokenInfo.timeout = item->valueint;
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get uid fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get rtcToken fail ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get data fail ", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
    if(gFvRinoLinkCallbacks.onFvRinoLinkTokenSetCb != NULL)
    {
        gFvRinoLinkCallbacks.onFvRinoLinkTokenSetCb(&tokenInfo);
    }
funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

status_t fvSipDownMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst)
{
    cJSON *root, *item, *callIdItem;
    int32_t ret = OK;
    bool_t checkRes;
    bool_t monitor = FALSE;
    char remoteNumber[16] = {0};
    char channelStr[MQTT_MAX_CHANNEL_NAME_LENGTH] = {0};
    char callIdStr[MQTT_BUFFER_SIZE_128] = {0};

    if((gFvRinoLinkCallbacks.onFvRinoLinkSipRegGetCb != NULL) && (0 != gFvRinoLinkCallbacks.onFvRinoLinkSipRegGetCb()))
    {
        logError(mqttFvJsonLogName, "%s rino not connect", __FUNCTION__);
        return ERROR;
    }

    root = cJSON_Parse(src);
    if(!root)
    {
        logWarn(mqttFvJsonLogName, "%s parse error", __FUNCTION__);
        return ERROR;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_CHANNEL_NAME))
    {
        uStrSafeCopy(channelStr,sizeof(channelStr),item->valuestring);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get channelName fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_AID))
    {
        snprintf(remoteNumber,sizeof(remoteNumber),"%d",item->valueint);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get aid fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_SIP_BODY))
    {
        if(0 == strncmp(item->valuestring,"SIP/2.0 183",strlen("SIP/2.0 183")))
        {
            if(gFvRinoLinkCallbacks.onFvRinoLinkRecvSipPreviewCb != NULL)
            {
                gFvRinoLinkCallbacks.onFvRinoLinkRecvSipPreviewCb(remoteNumber);
            }
        }
        else
        {
            //do nothing
        }

        if(0 == strncmp(item->valuestring,"INVITE",strlen("INVITE")))
        {
            if((gFvRinoLinkCallbacks.onFvRinoLinkCallChannelHaveCheckCb != NULL) && 
               (FALSE == gFvRinoLinkCallbacks.onFvRinoLinkCallChannelHaveCheckCb(remoteNumber)))
            {
                if(NULL != strstr(item->valuestring,"X-Monitor"))
                {
                    monitor = TRUE;
                }
                if (callIdItem = cJSON_GetObjectItem(root, FV_JSON_KEY_CALL_ID))
                {
                    uStrSafeCopy(callIdStr, sizeof(callIdStr), callIdItem->valuestring);
                }
                if ((NULL != gFvRinoLinkCallbacks.onFvRinoLinkCallIdExistCheckCb) && 
                    (FALSE == gFvRinoLinkCallbacks.onFvRinoLinkCallIdExistCheckCb(remoteNumber, callIdStr)))
                {
                    if(gFvRinoLinkCallbacks.onFvRinoLinkChannelBoundCb != NULL)
                    {
                        gFvRinoLinkCallbacks.onFvRinoLinkChannelBoundCb(remoteNumber,channelStr,monitor);
                    }
                }
                
            }
        }
        else
        {
            //do nothing
        }
        lbMqttMsgIncoming(item->valuestring,strlen(item->valuestring));
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get sipBody fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

status_t fvChannelDownMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst)
{
    cJSON *root, *item, *data;
    int32_t ret = OK;
    bool_t checkRes;

    root = cJSON_Parse(src);
    if(!root) 
    {
        logWarn(mqttFvJsonLogName, "%s parse error",__FUNCTION__);
        return ERROR;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_ID)) 
    {
        uStrSafeCopy(dst->msgId, sizeof(dst->msgId), item->valuestring);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgId fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    checkRes = mqttMsgIdHaveCheck(dst->msgId);
    if(TRUE == checkRes)
    {
        logWarn(mqttFvJsonLogName, "%s mqtt msg id repeat",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
    else
    {
        //do nothing
    }
    dst->type = MQTT_FV_MSG_TYPE_APP_ONLINE;
    if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA)) 
    {
        if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_SIP_NUMBER))
        {
            sipRefreshInvite(1,item->valuestring);
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get sipNumber fail ",__FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get data fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
funcExit:
    if(root)
    {
        cJSON_Delete(root);
    }
    return ret;
}

status_t fvFrpReqMsgParse(char *src, int32_t size, mqttFvMsgInfo_t *dst)
{
    cJSON *root, *item, *data;
    int32_t ret = OK;
    bool_t checkRes;

    root = cJSON_Parse(src);
    if(!root)
    {
        logWarn(mqttFvJsonLogName, "%s parse error", __FUNCTION__);
        return ERROR;
    }

    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_ID))
    {
        uStrSafeCopy(dst->msgId, sizeof(dst->msgId), item->valuestring);
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgId fail ", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    checkRes = mqttMsgIdHaveCheck(dst->msgId);
    if(TRUE == checkRes)
    {
        logWarn(mqttFvJsonLogName, "%s mqtt msg id repeat", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
    
    
    if(item = cJSON_GetObjectItem(root, FV_JSON_KEY_MSG_TYPE))
    {
        if (!item->valuestring)
        {
            logWarn(mqttFvJsonLogName, "%s msgType value empty ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
        else if(0 == strcasecmp(item->valuestring, "device_frp_enable"))
        {
            dst->type = MQTT_FV_MSG_TYPE_FRP_START;
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s msgType fail ", __FUNCTION__);
            ret = ERROR;
            goto funcExit;
        }
    }
    else
    {
        logWarn(mqttFvJsonLogName, "%s get msgType fail ", __FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(MQTT_FV_MSG_TYPE_FRP_START == dst->type)
    {
        if(data = cJSON_GetObjectItem(root, FV_JSON_KEY_DATA))
        {
            if(item = cJSON_GetObjectItem(data, FV_JSON_KEY_CONFIG))
            {                
                uStrSafeCopy(dst->u.config, sizeof(dst->u.config), item->valuestring);
            }
            else
            {
                logWarn(mqttFvJsonLogName, "%s get config fail ",__FUNCTION__);
                ret = ERROR;
                goto funcExit;
            }
        }
        else
        {
            logWarn(mqttFvJsonLogName, "%s get data fail ", __FUNCTION__);
            ret = ERROR;
        }
    }
    else
    {
        //do nothing
    }
    
funcExit:
    if(root)
    {
        cJSON_Delete(root);
    }
    return ret;
}

status_t mqttFanvilJsonInit()
{
    gLockSem = semMCreate(SEM_Q_FIFO);
    return OK;
}

status_t mqttFanvilJsonUninit()
{
    if(gLockSem)
    {
        semDelete(gLockSem);
        gLockSem = NULL;
    }

    return OK;
}
