#include "fcmsDeviceMain.h"
#include "mqttMain.h"
#include "mtApi.h"
#include "configApi.h"
#include "logApi.h"
#include "uSocket.h"
#include "curl_client.h"
#include "uDigest.h"
#include "nmApi.h"
#include "mqttApi.h"
#include "uTimer.h"
#include "mqttConfig.h"
#include "uMem.h"
#include "configItemDefine.h"
#include "vSotConfigItem.h"
#include "uEvent.h"
#include "uString.h"
#include "cJSON.h"
#include "mqttFanvil.h"
#include "sysInfoApi.h"
#include "fcmsPnpFddp.h"
#include "fcmsPnpMain.h"
#include "lb.h"

#include <openssl/md5.h>
#include <errno.h>
#define FLS_JSON_KEY_DATA          "data"
#define FLS_JSON_KEY_USERNAME      "username"
#define FLS_JSON_KEY_MQTT_URL      "url"
#define FLS_JSON_KEY_PASSWORD      "password"

#define SIP_SERVER_REGISTER_PORT        9999
#define SIP_SERVER_REGISTER_ADDR        "127.0.0.1"
#define SIP_SERVER_SERVER_TYPE          "43" //外挂filter(rino)
#define FLS_BUFFER_SIZE          1024
#define SIP_LINE_AUDIO_CODE_MAP     "PCMA,G722,PCMU,opus"

#define MQTT_INFO_GET_URL_POSTFIX       "/api/cfg/dev"
#define MQTT_LOG_REPORT_URL_POSTFIX     "/api/noAuth/uploadEvent"

#define MQTT_FANVIL_MAGIC    "-<_>)<(>*<&>^<%>"
#define MQTT_FANVIL_SERVER_WAIT    2  /*s*/
#define MQTT_FANVIL_SIP_SESSION_TIMEOUT "90"

typedef enum
{
    VSOT_PLATFORM_ACCESS_SERVER_DISABLE  = 0,
    VSOT_PLATFORM_ACCESS_SERVER_TYPE_IP_TECH_VIEM  = 1,
    VSOT_PLATFORM_ACCESS_SERVER_TYPE_FLS  = 2,
    VSOT_PLATFORM_ACCESS_SERVER_TYPE_COMMON  = 3,
}vsotPlatformAccessServerType_e;

STATIC char *connectFlsLogName = "fv.connect.fls";
STATIC bool_t gRequestRunning = FALSE;
STATIC fcmsConnectedCb_t g_fcmsConnectedCb = NULL;


STATIC void fcmsConnectInfoParse(char *mqttUrl,fvlReqMqttClientInfo_t *dst)
{
    int32_t offset;
    char server[FV_SERVER_SERVER_LEN];
    char *start=NULL,*temp=NULL,*end=NULL;
    
    if(NULL == mqttUrl)
    {
        logError(connectFlsLogName, "%s mqttUrl is NULL!",__FUNCTION__);
        return;
    }

    uStrSafeCopy(server, sizeof(server), mqttUrl);
    uStrStripSpace(server);
    offset = 0;

    if (strlen(server))
    {
        start = server;
        if (strncasecmp(server, "tcp://", 6) == 0)
        {
            mqttEnableTlsSet(FALSE);
            start += 6;
            memset(dst->mqttPort,0,sizeof(dst->mqttPort));
            uStrSafeCopy(dst->mqttPort, sizeof(dst->mqttPort), "1883");
        }
        else if (0 == strncasecmp(server, "tls://", 6) || 0 == strncasecmp(server, "ssl://", 6))
        {
            mqttEnableTlsSet(TRUE);
            start += 6;
            memset(dst->mqttPort,0,sizeof(dst->mqttPort));
            uStrSafeCopy(dst->mqttPort, sizeof(dst->mqttPort), "8883");
        }
        else
        {
            logError(connectFlsLogName, "%s server parse error[%s]",__FUNCTION__,server);
            return;
        }

        memset(dst->mqttUrl,0,sizeof(dst->mqttUrl));
        temp = strchr(start, ':');
        if (temp)
        {
            memset(dst->mqttPort,0,sizeof(dst->mqttPort));
            uStrSafeCopy(dst->mqttPort, sizeof(dst->mqttPort), temp+1);
            offset = temp-start;
            uStrnSafeCopy(dst->mqttUrl, sizeof(dst->mqttUrl), start, offset);
        }
        else
        {
            uStrSafeCopy(dst->mqttUrl, sizeof(dst->mqttUrl), start);
        }
    }
    return;
}

STATIC status_t fvRegisterMsgParse(char *src, int32_t size, fvlReqMqttClientInfo_t *dst)
{
    cJSON *root, *item, *data;
    int32_t ret = OK;
    int32_t total,i;

    root = cJSON_Parse(src);
    if(!root) 
    {
        logWarn(connectFlsLogName, "%s parse error",__FUNCTION__);
        return ERROR;
    }

    if(item = cJSON_GetObjectItem(root, FLS_JSON_KEY_MQTT_URL)) 
    {
        fcmsConnectInfoParse(item->valuestring,dst);  //主机是fsds，需要对mqtt client连接信息进行解析
    }
    else
    {
        logWarn(connectFlsLogName, "%s get url fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }

    if(item = cJSON_GetObjectItem(root, FLS_JSON_KEY_USERNAME)) 
    {
        uStrSafeCopy(dst->username, sizeof(dst->username), item->valuestring);
    }

    if(item = cJSON_GetObjectItem(root, FLS_JSON_KEY_PASSWORD)) 
    {
        uStrSafeCopy(dst->password, sizeof(dst->password), item->valuestring);
    }
    else
    {
        logWarn(connectFlsLogName, "%s get key fail ",__FUNCTION__);
        ret = ERROR;
        goto funcExit;
    }
funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

void fcmsGetHEXDigestByMemory(char *address,long int length, char *digest)
{
    unsigned char md[DIGEST_LENGTH];
    int32_t i = 0;
    int32_t j = 0;
        
    memset(md, 0, sizeof(md));
    MD5((unsigned char *)address, length, md); /* md 16 bytes */
    i = 0;
    j = 0;
    while(i < DIGEST_LENGTH)
    {
        sprintf(digest+j, "%02x", md[i]);
        i += 1;
        j += 2;
    }
    *(digest+32) = '\0';
}

STATIC status_t sipAdapterConfigSet()
{
    int32_t doorNum = 0;
    char mac[NAME_LEN_MAX] = {0};
    char port[PORT_LEN] = {0};
    char itemName[NAME_LEN_MAX] = {0};

    // snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_PROXY_ADDR);
    // configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, SIP_SERVER_REGISTER_ADDR);

    // snprintf(port,sizeof(port),"%d",SIP_SERVER_REGISTER_PORT);
    // snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_PROXY_PORT);
    // configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, port);

    snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);
    configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, SIP_SERVER_SERVER_TYPE);

    snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_DTMF_MODE);
    configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "2");

    snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_VOICE_CODEC_MAP);
    configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, SIP_LINE_AUDIO_CODE_MAP);

    configItemValueSet(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER, "0");
    configItemValueSet(FNRP_CONFIG_MODULE, NULL, FNRP_ENABLE, "1");

    doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    if(0 == doorNum)
    {
        snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_ENBALE_PREVIEW);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "1");

        snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_PREVIEW_MODE);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
    }
    else
    {
        snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SESSION_TIMER);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "1");

        snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_S_TIMER_EXPRIRES);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, MQTT_FANVIL_SIP_SESSION_TIMEOUT);

        configItemValueSet(CONFIG_DSSKEY_MODULE, NULL, CONFIG_DSS_DIAL_SWITCH_MODE, "2");

        snprintf(itemName, sizeof(itemName), "%s%d %s", PORT_PREFIX, 1, CONFIG_CFM_TRYING_TONE_ENABLE);
        configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, itemName, "1");
    }
    configApply();
    return OK;
}

STATIC status_t fcmsLogReportConfigSet(char *platformUrl)
{
    int32_t doorNum = 0;
    char itemName[NAME_LEN_MAX] = {0};
    char serverUrl[DISPLAY_INFO_LEN_MAX] = {0};

    doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    if(0 != doorNum)
    {
        snprintf(serverUrl, sizeof(serverUrl), "%s%s", platformUrl,MQTT_LOG_REPORT_URL_POSTFIX);
        //开门日志
        configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_LOG_EXPORT_ENABLE, "1");
        configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_SERVER_ADDR, serverUrl);
        configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_SERVER_TYPE, "2");
        configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_RELAY_LOG_SNAPSHOT_ENABLE, "1");
        //移动侦测
        configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_SERVER_TYPE, "1");
        // configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_SNAP_VMD, "1");
        configItemValueSet(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_SERVER_URL, serverUrl);
    }
    else
    {
        //do nothing
    }
    configApply();
    return OK;
}

STATIC status_t sipAdapterConfigReset(bool_t enablePlatform)
{
    char value[MAC_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};

    snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_PHONE_NUMBER);
    configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD,itemName,value,sizeof(value));
    if(TRUE == enablePlatform)
    {
        if(0 != strlen(value))
        {
            snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);
            configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
            snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_STRICT_PROXY);
            configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
            snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_DIRECT_CONTACT);
            configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "1");
            configItemValueSet(FNRP_CONFIG_MODULE, NULL, FNRP_ENABLE, "1");
        }
    }
    else
    {
        // snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);
        // configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");

        // if(0 == strlen(value))
        // {
        //     snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_STRICT_PROXY);
        //     configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "1");
        //     snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_DIRECT_CONTACT);
        //     configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
        //     // configItemValueSet(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER, "1");
        // }
        // else
        // {
        //     snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_STRICT_PROXY);
        //     configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
        //     snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_DIRECT_CONTACT);
        //     configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "1");
        //     configItemValueSet(FNRP_CONFIG_MODULE, NULL, FNRP_ENABLE, "1");
        // }
    }

    configApply();
    return OK;
}

void fcmsConnectedCallbackRegister(fcmsConnectedCb_t cb)
{
    g_fcmsConnectedCb = cb;
}

STATIC status_t devGetMqttClientInfo(vsotPlatformAccessServerType_e platformType, char *platformUrl)
{
    fvlReqMqttClientInfo_t info;
    int32_t fd, ret;
    char *buf = NULL;
    char digestStr[DIGEST_HEX_STR];
    char cmd[URL_LEN_MAX];
    char mac[16];
    char mqttHostUrl[DISPLAY_INFO_LEN_MAX] = {0};
    char *postData = NULL;

    logInfo(connectFlsLogName, "%s platformUrl = %s", __FUNCTION__, platformUrl);

    postData = fvRegisterMsgCreate();
    if(!postData)
    {
        logWarn(connectFlsLogName, "%s postData error !\n", __FUNCTION__);
        return ERROR;
    }

    if(platformType == VSOT_PLATFORM_ACCESS_SERVER_TYPE_FLS)
    {
        snprintf(mqttHostUrl, sizeof(mqttHostUrl), "%s%s", platformUrl,MQTT_INFO_GET_URL_POSTFIX);
    }
    else
    {
        snprintf(mqttHostUrl, sizeof(mqttHostUrl), "%s", platformUrl);
    }

    fd = curlClientPostOpen(mqttHostUrl, 20, NULL, NULL, NULL, NULL, NULL, postData);
    if (fd < 0)
    {
        logWarn(connectFlsLogName, "%s fd open fail !\n", __FUNCTION__);
    }
    else
    {
        buf = uMalloc(FLS_BUFFER_SIZE);
        if (buf)
        {
            ret = uSocketReadNormalData(fd, buf, FLS_BUFFER_SIZE);
            if (ret > 0)
            {
                memset(&info, 0, sizeof(info));
                ret = fvRegisterMsgParse(buf, ret, &info);
                if (OK == ret)
                {
                    sipAdapterConfigSet();
                    fcmsLogReportConfigSet(platformUrl);
                    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_ENABLE, "1");
                    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_TYPE, "1"); /*MQTT_SERVER_FSDS*/
                    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_SERVER, info.mqttUrl);
                    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_PORT, info.mqttPort);//目前不支持tls/ssl加密,先不设置端口默认写死1883
                    if (strlen(info.username))
                    {
                        configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_USER, info.username);
                    }
                    else
                    {
                        configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_USER, "admin");
                    }
                    
                    memset(digestStr, 0, DIGEST_HEX_STR);
                    memset(cmd, 0, sizeof(cmd));
                    memset(mac, 0, sizeof(mac));
                    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
                    ret = sprintf(cmd, "%s%s%s", info.password, mac, MQTT_FANVIL_MAGIC);
                    fcmsGetHEXDigestByMemory(cmd, ret, digestStr);
                    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_PWD, digestStr);
                    if (g_fcmsConnectedCb)
                    {
                        g_fcmsConnectedCb();
                    }
                    configApply();

                    uFree(postData);
                    postData = NULL;
                    uFree(buf);
                    buf = NULL;
                    close(fd);

                    logInfo(connectFlsLogName, "%s register success !\n", __FUNCTION__);
                    return OK;
                }
                else
                {
                    logWarn(connectFlsLogName, "%s msg parse fail !\n", __FUNCTION__);
                }
            }
            else
            {
                logWarn(connectFlsLogName, "%s socket read fail !\n", __FUNCTION__);
            }
            uFree(buf);
            buf = NULL;
        }
        else
        {
            logWarn(connectFlsLogName, "%s buf malloc fail !\n", __FUNCTION__);
        }
        close(fd);
    }

    if(postData)
    {
        uFree(postData);
        postData = NULL;
    }
    
    return ERROR;
}

STATIC void devConnectFlsAccTaskCenter()
{
    char serverUrl[DISPLAY_INFO_LEN_MAX] = {0};
    int32_t times = 0;
    int32_t serverType = 0;
    int32_t ret = ERROR;
    int32_t platformType = -1;

    logInfo(connectFlsLogName, "%s start !\n", __FUNCTION__);

    while(TRUE)
    {
        platformType = configItemValueGetInteger(PLATFORM_ACCESS_CONFIG_MODULE, NULL, PLATFORM_ACCESS_SERVER_TYPE);
        memset(serverUrl, 0, DISPLAY_INFO_LEN_MAX);
        configItemValueGet(PLATFORM_ACCESS_CONFIG_MODULE, NULL, PLATFORM_ACCESS_URL, serverUrl);

        if((VSOT_PLATFORM_ACCESS_SERVER_TYPE_FLS != platformType && VSOT_PLATFORM_ACCESS_SERVER_TYPE_COMMON != platformType) || 0 == strlen(serverUrl))/*FLS*/
        {
            break;
        }

        ret = devGetMqttClientInfo(platformType, serverUrl);   //配置改变时，会调用mqttClientReset

        if(OK == ret)
        {
            break;
        }

        if(times <= 9)
        {
            times++;
        }
        sleep(MQTT_FANVIL_SERVER_WAIT * times);
    }
    gRequestRunning = FALSE;
    return;
}

STATIC void devConnectFlsAccServerStart()
{
    if(TRUE == gRequestRunning)
    {
        logWarn(connectFlsLogName, "%s devConnectFlsAccTaskCenter running !\n", __FUNCTION__);
        return;
    }
    gRequestRunning = TRUE;
    taskSpawn("connectFlsAccTask", MQTT_TASK_PRIORITY, 0, MQTT_TASK_STACK_SIZE, (FUNCPTR)devConnectFlsAccTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    return;
}


/**
 * @brief 查找一个可用的端口。
 * 
 * 该函数从指定的起始端口开始检查，如果端口被占用，则自动尝试下一个端口。
 * 有最大尝试次数,尝试内找到一个空闲端口，则返回该端口号。
 * 如果所有尝试的端口都被占用，则返回0。
 * 
 * @param start_port 要开始检查的起始端口号。
 * @return 返回找到的可用端口号。如果未找到，则返回0。
 */
uint16_t fcmsFindAvailableUdpPort(uint16_t start_port)
{
    const int max_attempts = 10;
    int attempt = 0;

    while (attempt < max_attempts)
    {
        uint16_t current_port = start_port + attempt;

        int sock = socket(AF_INET, SOCK_DGRAM, 0);
        if (sock == -1)
        {
            logError(connectFlsLogName,"%s, Socket Creation Failed, Error Info:%s", __FUNCTION__, strerror(errno));
            return 0;
        }


        // 设置 SO_REUSEADDR 选项，以便能够绑定到处于 TIME_WAIT 状态的端口。
        int opt = 1;
        if (setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        {
            logError(connectFlsLogName, "%s, setsockopt(SO_REUSEADDR) failed, Error Info:%s", __FUNCTION__, strerror(errno));
            close(sock);
            return 0;
        }

        struct sockaddr_in sin;
        memset(&sin, 0, sizeof(sin));
        sin.sin_family = AF_INET;
        sin.sin_port = htons(current_port);
        sin.sin_addr.s_addr = htonl(INADDR_ANY);

        // 尝试绑定端口
        int ret = bind(sock, (struct sockaddr *)&sin, sizeof(sin));

        close(sock);

        if (ret == 0)
        {
            logDebug(connectFlsLogName,"%s, Port %u is available", __FUNCTION__,  current_port);
            return current_port;
        }
        else
        {
            // 如果绑定失败，可以打印一个更详细的日志，方便调试
            // logDebug(connectFlsLogName,"%s, Port %u is occupied, Error: %s", __FUNCTION__, current_port, strerror(errno));
            attempt++;
        }
    }

    logError(connectFlsLogName,"%s, Failed to find an available port after %d attempts starting from %u", __FUNCTION__, 
             max_attempts, start_port);

    return 0;
}



/**
 * 回环模块不需要在上电的时候来检查配置决定是否初始化
 * 上电会设置sipAdapterConfigReset函数
 * 然后连接上fcms以后会更改sip相关配置
 * 配置改变会检查代理服务器地址
*/
STATIC status_t fcmsSipServerConfigChangeCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    int32_t port = 0;
    int32_t ret = ERROR;
    char value[MAC_LEN_MAX] = {0};
    char itemName[NAME_LEN_MAX] = {0};
    configChangeEvent_t *newEventParam = (configChangeEvent_t*)eventParam;

    if(newEventParam && 0 == strcmp(newEventParam->moduleName, SIP_CONF_TABLE_HEAD) 
                    && 0 == strcmp(newEventParam->subModuleName, SIP_LINE_TABLE_HEAD))
    {
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_PROXY_ADDR);
        configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD,itemName,value,sizeof(value));
        if(0 == strlen(value) || 0 != strcmp(value,SIP_SERVER_REGISTER_ADDR))
        {
            memset(value,0,sizeof(value));
            snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);
            configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD,itemName,value,sizeof(value));
            if(0 == strncmp(value,SIP_SERVER_SERVER_TYPE,strlen(SIP_SERVER_SERVER_TYPE)))
            {
                snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);
                configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
                configApply();
                logInfo(connectFlsLogName, "%s sip server type set default", __FUNCTION__);
            }
            lbUnInit();
        }
        else if(0 == strcmp(value,SIP_SERVER_REGISTER_ADDR))
        {
            memset(value,0,sizeof(value));
            snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_PROXY_PORT);
            configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD,itemName,value,sizeof(value));
            if(0 != strlen(value) && TRUE == uStrIsDigit(value))
            {
                port = atoi(value);

                ret = lbInit(port);
                if(ret == LB_INIT_ERROR)
                {
                    int findPort = 0;
                    findPort = fcmsFindAvailableUdpPort(port);

                    char findPortStr[32];
                    snprintf(findPortStr, sizeof(findPortStr), "%d", findPort);
                    configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD,itemName,findPortStr);
                    configApply();
                }
                else if(ret != LB_INIT_OK)
                {
                    if(ret == LB_INIT_ALREADY_RUNNING)
                    {
                        logError(connectFlsLogName, "%s lb already init!", __FUNCTION__);
                    }
                    else
                    {
                        logError(connectFlsLogName, "%s lbInit unknown error!", __FUNCTION__);
                    }
                }
            }
            else
            {
                logError(connectFlsLogName, "%s value error[%s]!", __FUNCTION__,value);
            }

            memset(value,0,sizeof(value));
            snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);
            configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD,itemName,value,sizeof(value));
            if(0 != strcmp(value,SIP_SERVER_SERVER_TYPE))
            {
                snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);
                configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "43");
                configApply();
                logInfo(connectFlsLogName, "%s sip server type set default", __FUNCTION__);
            }
        }
        else
        {
            //do nothing
        }
    }
    return OK;
}

STATIC status_t devConnectFlsConfigChangeCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    int32_t platformType = -1;
    char platformUrl[URL_LEN_MAX] = {0};
    configChangeEvent_t *newEventParam = (configChangeEvent_t*)eventParam;

    if(newEventParam && strcmp(newEventParam->moduleName, PLATFORM_ACCESS_CONFIG_MODULE) == 0)
    {
        platformType = configItemValueGetInteger(PLATFORM_ACCESS_CONFIG_MODULE, NULL, PLATFORM_ACCESS_SERVER_TYPE);
        configItemValueGetWithLen(PLATFORM_ACCESS_CONFIG_MODULE, NULL, PLATFORM_ACCESS_URL,platformUrl,URL_LEN_MAX);
        if((VSOT_PLATFORM_ACCESS_SERVER_TYPE_FLS == platformType  || VSOT_PLATFORM_ACCESS_SERVER_TYPE_COMMON == platformType) && 0 != strlen(platformUrl))/*FLS*/
        {
            devConnectFlsAccServerStart();
        }
    }
    
    return OK;
}

status_t fcmsDeviceMoudleInit()
{
    int32_t platformType = -1;
    char platformUrl[URL_LEN_MAX] = {0};
    mqttInfoHandleCbRegistry_t infoHandle;

    logInfo(connectFlsLogName, "%s", __FUNCTION__);
    // fvRinoLinkMoudleInit();
    fcmsMqttReconnectCbRegister(devConnectFlsAccServerStart);
    mqttClientMoudleInit();
    platformType = configItemValueGetInteger(PLATFORM_ACCESS_CONFIG_MODULE, NULL, PLATFORM_ACCESS_SERVER_TYPE);
    configItemValueGetWithLen(PLATFORM_ACCESS_CONFIG_MODULE, NULL, PLATFORM_ACCESS_URL,platformUrl,URL_LEN_MAX);
    if((VSOT_PLATFORM_ACCESS_SERVER_TYPE_FLS == platformType  || VSOT_PLATFORM_ACCESS_SERVER_TYPE_COMMON == platformType) && 0 != strlen(platformUrl))/*FLS*/
    {
        sipAdapterConfigReset(TRUE);
        devConnectFlsAccServerStart();
        fcmsPnpCloudEnableSet();
    }
    else
    {
        sipAdapterConfigReset(FALSE);
        uEventCare(CONFIG_EVENT_NAME, (EVENTPROCESS)devConnectFlsConfigChangeCb, NULL);
    }
    uEventCare(CONFIG_EVENT_NAME, (EVENTPROCESS)fcmsSipServerConfigChangeCb, NULL);
    // fcmsPnpMoudleInit();
    dsskeyNumberGroupListGetCbRegister(fcmsPnpDialCallListGetCb);

    memset(&infoHandle,0,sizeof(mqttInfoHandleCbRegistry_t));
    infoHandle.onMqttDeviceManageHandleCb = fcmsPnpCloudMsgSend;
    infoHandle.onMqttGroupCalleHandleCb = fcmsPnpCallGroupMsgSend;
#ifdef __FCMS_GROUP_CALL__
    infoHandle.onMqttFcmsGroupCallRuleHandleCb = fcmsPnpGroupCallRuleMqttHandle;
#else
    infoHandle.onMqttFcmsGroupCallRuleHandleCb = NULL;
#endif
    infoHandle.onMqttCallModeSetCb = fcmsPnpCallModeSet;
    infoHandle.onMqttBaseInfoChangeHandleCb = fcmsPnpBaseInfoUpdateMsgSend;
    infoHandle.onMqttLiftControlHandleCb = fcmsPnpLiftControlMsgSend;
    infoHandle.onMqttIpcCameraHandleCb = fcmsPnpIpcCameraMsgSend;
    mqttInfoHandleCbRegistry(&infoHandle);

    return OK;
}

status_t fcmsDeviceMoudleUninit()
{
    logInfo(connectFlsLogName, "%s", __FUNCTION__);
    mqttClientMoudleUninit();
    return OK;
}