#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "fcmsPnpFddp.h"
#include "fcmsPnpMain.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotConfigItem.h"
#include "nmApi.h"
#include "osaTask.h"
#include "fddpApi.h"
#include "uString.h"
#include "networkDevice.h"
#include "uMem.h"
#include "logApi.h"
#include "cJSON.h"
#include "otaApi.h"
#include <string.h>
#include <strings.h>
#include <stdio.h>
#include "sysInfoApi.h"
#include "fcmsPnpMsgIdList.h"

#define PNP_TASK_NAME               "fcmsPnpTask"
#define PNP_TASK_PRIORITY           104
#define PNP_TASK_STACK_SIZE         4*1024

#define FDPS_START_TASK_NAME               "fdpsStartTask"
#define FDPS_START_TASK_PRIORITY           104
#define FDPS_START_TASK_STACK_SIZE         4*1024

#define PNP_BROADCAST_FLAG                  "ffffffffffff"
#define PNP_NO_MAC                          "000000000000"
#define PNP_REBOOT_BROADCAST_TIMEOUT        10
#define PNP_BROADCAST_TIMEOUT               3
#define PNP_UNICAST_TIMEOUT                 1
#define CONFERENCE_UNICAST_TIMEOUT         1
#define FCMS_PNP_FDDP_CONFIG_TIMEOUT        1

#define FCMS_PNP_NC_CONFIG_LINE_LEN         256
#define FCMS_PNP_NC_CONFIG_KEYS             "cfg.sysInfo.DeviceMac\r\n"

#define FCMS_PNP_FDPS_TIMES                 50
#define FCMS_PNP_FDPS_INTERVAL              60

#define FCMS_PNP_FDDP_KEY_MSG       "msg"
#define FCMS_PNP_FDDP_KEY_NAME      "name"
#define FCMS_PNP_FDDP_KEY_IP        "ip"
#define FCMS_PNP_FDDP_KEY_USERNAME  "username"
#define FCMS_PNP_FDDP_KEY_PASSWORD  "password"
#define FCMS_PNP_FDDP_KEY_DOOR_USERNAME  "doorUsername"
#define FCMS_PNP_FDDP_KEY_DOOR_PASSWORD  "doorPassword"
#define FCMS_PNP_FDDP_KEY_BLUETOOTH_MAC "bluetoothMac"
#define FCMS_PNP_FDDP_KEY_MAC "nicMac"
#define FCMS_PNP_FDDP_KEY_VALUE "value"
#define FCMS_PNP_FDDP_KEY_MSG_ID        "msgId"

#define FCMS_PNP_FDDP_VALUE_NAME_CHANGE   "name"
#define FCMS_PNP_FDDP_VALUE_BASE_CHANGE   "base"
#define FCMS_PNP_FDDP_VALUE_PNP_DISABLE   "pnpDisable"
#define FCMS_PNP_FDDP_VALUE_CONFERENCE_DISABLE   "ConferenceDisable"
#define FCMS_PNP_FDDP_VALUE_CONFERENCE_GET   "Conference"
#define FCMS_PNP_FDDP_VALUE_KIT_START     "kit"
#define FCMS_PNP_FDDP_VALUE_AUTH_GET      "authGet"
#define FCMS_PNP_FDDP_VALUE_AUTH_INFO     "authInfo"
#define FCMS_PNP_FDDP_VALUE_DEVICENAME_SET     "deviceName"

#define FCMS_PNP_FDDP_VALUE_ENABLE     "enable"
#define FCMS_PNP_FDDP_VALUE_DISABLE     "disable"

 #define FCMS_PNP_FDDP_ETH1             "eth1"

STATIC char *gFddpLogName = "fcmsPnp.fddp";

STATIC bool_t gFcmsEnable = FALSE;
STATIC bool_t gFddpPnpEnable = FALSE;
STATIC bool_t gFddpConferenceEnable = FALSE;
STATIC char gFddpPnpName[FCMS_PNP_NAME_LEN] = {0};

STATIC bool_t gPnpScanRun = FALSE;
STATIC bool_t gInternetState = FALSE;
STATIC pnpMqttClientDeviceType_e gPnpDeviceType = 0;
STATIC char gLocation[FDDP_DEVICE_LOCATION_LEN] = {0};

STATIC bool_t gFdpsRun = FALSE;
STATIC char gMsgIdMac[MAC_LEN_MAX] = {0};

STATIC void fcmsPnpCurTimeGet(char *buf, int32_t size)
{
    time_t now;
    struct tm *tm;

    now = time(NULL);
    tm = localtime(&now);
    strftime(buf, size, "%Y-%m-%d %H:%M:%S", tm);
}

/**
 * @brief 获取时间戳转为字符串
 * 
 */
#define GET_TIME_MAC_TO_STR(time, mac, bufTime) do {\
        memset(bufTime,0,sizeof(bufTime));\
		gettimeofday(&time,NULL);\
        snprintf(bufTime,sizeof(bufTime),"dev_%s_%ld%ld",mac,time.tv_sec,time.tv_usec);\
	} while (0)

/**
 * @brief 获取当前使用的网络接口类型和MAC地址
 * @param mac [out] 可选的缓冲区，用于接收MAC地址（无冒号格式），可为NULL
 * @return 网络类型，NM_NET_TYPE_NONE表示无网络连接
 */
STATIC nmNetType_e fcmsPnpUsedNicMacGet(char *mac)
{
    if(NULL != nmGetLinkProperties(NM_NET_TYPE_ETHERNET))
    {
        if (NULL != mac)
        {
            nmGetNetMacAddress(NM_NET_TYPE_ETHERNET, mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
        }
        return NM_NET_TYPE_ETHERNET;
    }
#ifdef __DUAL_ETHERNET_SUPPORT__
    else if(NULL != nmGetLinkProperties(NM_NET_TYPE_ETHERNET_1))
    {
        if (NULL != mac)
        {
            nmGetNetMacAddress(NM_NET_TYPE_ETHERNET_1, mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
        }
        return NM_NET_TYPE_ETHERNET_1;
    }
#endif
    else if(NULL != nmGetLinkProperties(NM_NET_TYPE_WIFI))
    {
        if (NULL != mac)
        {
            nmGetNetMacAddress(NM_NET_TYPE_WIFI, mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
        }
        
        return NM_NET_TYPE_WIFI;
    }

    return NM_NET_TYPE_NONE;
}

STATIC const char *fcmsPnpSendMethodStringGet(fcmsPnpSendMethod_e method)
{
    switch (method)
    {
        case SEND_TYPE_FDDP:
            return "layer2";
        case SEND_TYPE_UDP:
            return "udp";
        case SEND_TYPE_ALL:
            return "all";
        default:
            return "unknown";
    }
}

/**
 * @brief 判断当前是否需经 NAT Share 网络共享口（eth/br0）做 FDDP 二层通信
 * @note 上行走 WiFi 时，下级设备在 NAT Share 侧，wlan0 二层/三层扫描无法覆盖该网段
 */
STATIC bool_t fcmsPnpNatShareWifiL2ShouldUse(void)
{
#ifdef __NETWORK_GROUP_SUPPORT__
    char ethIfName[NM_NET_INTERFACE_LEN] = {0};

    if (NM_NET_TYPE_WIFI != fcmsPnpUsedNicMacGet(NULL))
    {
        return FALSE;
    }

    nmNicFullNameGet(NM_NET_TYPE_ETHERNET, ethIfName, sizeof(ethIfName));
    if ('\0' != ethIfName[0])
    {
        return TRUE;
    }

    return FALSE;
#else
    return FALSE;
#endif /* __NETWORK_GROUP_SUPPORT__ */
}

STATIC void fcmsPnpLayer2IfNameGet(char *ifName, int32_t ifNameSize)
{
    nmNetType_e netType = NM_NET_TYPE_NONE;
    char ethIfName[NM_NET_INTERFACE_LEN] = {0};

    if (NULL == ifName || ifNameSize <= 0)
    {
        return;
    }

    ifName[0] = '\0';
    netType = fcmsPnpUsedNicMacGet(NULL);
#ifdef __DUAL_ETHERNET_SUPPORT__
    if (NM_NET_TYPE_ETHERNET_1 == netType)
    {
        uStrSafeCopy(ifName, ifNameSize, FCMS_PNP_FDDP_ETH1);
        return;
    }
#endif
    if (NM_NET_TYPE_ETHERNET == netType)
    {
        nmNicFullNameGet(NM_NET_TYPE_ETHERNET, ethIfName, sizeof(ethIfName));
        if ('\0' != ethIfName[0])
        {
            uStrSafeCopy(ifName, ifNameSize, ethIfName);
        }
        else
        {
            uStrSafeCopy(ifName, ifNameSize, nmDevNicFullNameGet());
        }
        return;
    }

    /* 上行 WiFi、下级在 NAT Share 网络共享侧时，二层通信需走 eth/br0 而非 wlan0 */
    if (NM_NET_TYPE_WIFI == netType && TRUE == fcmsPnpNatShareWifiL2ShouldUse())
    {
        nmNicFullNameGet(NM_NET_TYPE_ETHERNET, ethIfName, sizeof(ethIfName));
        if ('\0' != ethIfName[0])
        {
            uStrSafeCopy(ifName, ifNameSize, ethIfName);
        }
    }
}

/**
 * @brief 获取扫描结果对应的设备身份 MAC
 */
STATIC status_t fcmsPnpDeviceIdentifyInfoGet(const char *scanMac, const char *ip, fcmsPnpSendMethod_e method,
    char *deviceMac, int32_t deviceMacSize)
{
    int32_t ret = ERROR;
    fddpClientOption_t client = {0};
    fddpClientGetConfigRequest_t dataInfo = {0};
    fddpClientGetConfigResponse_t *configResponse = NULL;
    fddpClientGetAdminAccountResponse_t *adminAccount = NULL;
    char layer2IfName[NM_NET_INTERFACE_LEN] = {0};
    char configLine[FCMS_PNP_NC_CONFIG_LINE_LEN] = {0};
    const char *delimiter = " = ";
    const char *cursor = NULL;
    const char *endOfLine = NULL;
    char configKeys[] = FCMS_PNP_NC_CONFIG_KEYS;
    char *equalsPos = NULL;
    int32_t lineLen = 0;

    if (NULL == scanMac || '\0' == scanMac[0] || NULL == deviceMac || deviceMacSize <= 0)
    {
        return ERROR;
    }

    deviceMac[0] = '\0';

    logDebug(gFddpLogName, "[%s] scanMac=%s ip=%s via=%s\n",
        __FUNCTION__, scanMac, (NULL != ip) ? ip : "", fcmsPnpSendMethodStringGet(method));

    dataInfo.ncCfgName = (char *)uMalloc(sizeof(configKeys));
    if (NULL == dataInfo.ncCfgName)
    {
        logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__, __LINE__);
        goto cleanup;
    }
    snprintf(dataInfo.ncCfgName, sizeof(configKeys), "%s", configKeys);

    uStrSafeCopy(client.dstMac, sizeof(client.dstMac), scanMac);
    client.recvTimeout = FCMS_PNP_FDDP_CONFIG_TIMEOUT;

    if (SEND_TYPE_UDP == method)
    {
        if (NULL == ip || '\0' == ip[0])
        {
            logWarn(gFddpLogName, "[%s][%d] udp ip empty, mac=%s\n", __FUNCTION__, __LINE__, scanMac);
            goto cleanup;
        }
        ret = fddpClientUdpSendGetAdminAccount((char *)ip, (char *)scanMac, FCMS_PNP_FDDP_CONFIG_TIMEOUT, &adminAccount);
    }
    else
    {
        fcmsPnpLayer2IfNameGet(layer2IfName, sizeof(layer2IfName));
        if ('\0' != layer2IfName[0])
        {
            client.ifName = layer2IfName;
            ret = fddpClientSendGetAdminAccount(&client, &adminAccount);
        }
        else
        {
            logWarn(gFddpLogName, "[%s][%d] layer2 ifname empty, mac=%s\n", __FUNCTION__, __LINE__, scanMac);
            ret = ERROR;
        }

        /* 二层拉取管理员账号失败时，设备扫描结果中已有 IP，改走 UDP 继续 identify */
        if ((OK != ret || NULL == adminAccount) && SEND_TYPE_ALL == method
            && TRUE == fcmsPnpNatShareWifiL2ShouldUse()
            && NULL != ip && '\0' != ip[0])
        {
            if (NULL != adminAccount)
            {
                fddpClientGetAdminAccountResponseFree(adminAccount);
                adminAccount = NULL;
            }
            ret = fddpClientUdpSendGetAdminAccount((char *)ip, (char *)scanMac,
                                                   FCMS_PNP_FDDP_CONFIG_TIMEOUT, &adminAccount);
        }
        else if ('\0' == layer2IfName[0]
                 && !(SEND_TYPE_ALL == method && TRUE == fcmsPnpNatShareWifiL2ShouldUse()))
        {
            goto cleanup;
        }
    }

    if (OK != ret || NULL == adminAccount || NULL == adminAccount->username || NULL == adminAccount->password)
    {
        logWarn(gFddpLogName, "[%s][%d] get admin account failed, mac=%s ret=%d\n",
            __FUNCTION__, __LINE__, scanMac, ret);
        goto cleanup;
    }

    client.username = adminAccount->username;
    client.password = adminAccount->password;
    if (SEND_TYPE_UDP == method)
    {
        ret = fddpClientUdpSendGetConfig((char *)ip, FCMS_PNP_FDDP_CONFIG_TIMEOUT, client.username,
            client.password, &dataInfo, &configResponse);
    }
    else
    {
        if ('\0' != layer2IfName[0])
        {
            ret = fddpClientSendGetConfig(&client, &dataInfo, &configResponse);
        }
        else
        {
            ret = ERROR;
        }
        /* 二层拉取配置失败时，同样可按扫描到的 IP 走 UDP 完成 identify */
        if ((OK != ret || NULL == configResponse) && SEND_TYPE_ALL == method
            && TRUE == fcmsPnpNatShareWifiL2ShouldUse()
            && NULL != ip && '\0' != ip[0])
        {
            if (NULL != configResponse)
            {
                fddpClientGetConfigResponseFree(configResponse);
                configResponse = NULL;
            }
            ret = fddpClientUdpSendGetConfig((char *)ip, FCMS_PNP_FDDP_CONFIG_TIMEOUT, client.username,
                client.password, &dataInfo, &configResponse);
        }
    }

    if (OK != ret || NULL == configResponse || NULL == configResponse->ncCfgData)
    {
        logWarn(gFddpLogName, "[%s][%d] get config failed, mac=%s ret=%d\n",
            __FUNCTION__, __LINE__, scanMac, ret);
        goto cleanup;
    }

    cursor = configResponse->ncCfgData;
    while ('\0' != *cursor)
    {
        char *key = NULL;
        char *value = NULL;

        endOfLine = strstr(cursor, "\r\n");
        if (NULL == endOfLine)
        {
            break;
        }

        lineLen = (int32_t)(endOfLine - cursor);
        if (lineLen >= (int32_t)sizeof(configLine))
        {
            lineLen = sizeof(configLine) - 1;
        }

        strncpy(configLine, cursor, lineLen);
        configLine[lineLen] = '\0';
        cursor = endOfLine + 2;

        equalsPos = strstr(configLine, delimiter);
        if (NULL == equalsPos)
        {
            continue;
        }

        *equalsPos = '\0';
        key = configLine;
        value = equalsPos + strlen(delimiter);

        if (0 == strcmp(key, "cfg.sysInfo.DeviceMac"))
        {
            uStrSafeCopy(deviceMac, deviceMacSize, value);
        }
    }

    logDebug(gFddpLogName, "[%s] deviceMac=%s scanMac=%s\n",
        __FUNCTION__, ('\0' != deviceMac[0]) ? deviceMac : scanMac, scanMac);
    ret = OK;

cleanup:
    if (NULL != dataInfo.ncCfgName)
    {
        uFree(dataInfo.ncCfgName);
        dataInfo.ncCfgName = NULL;
    }

    if (NULL != configResponse)
    {
        fddpClientGetConfigResponseFree(configResponse);
        configResponse = NULL;
    }

    if (NULL != adminAccount)
    {
        fddpClientGetAdminAccountResponseFree(adminAccount);
        adminAccount = NULL;
    }

    return ret;
}

STATIC fcmsPnpFddpInfo_t *fcmsPnpInfoFindByMac(ulist_t *list, const char *mac)
{
    fcmsPnpFddpInfo_t *fcmsPnpInfo = NULL;
    int32_t pos = 0;

    if (NULL == list || NULL == mac || '\0' == mac[0])
    {
        return NULL;
    }

    while (NULL != (fcmsPnpInfo = uListGet(list, pos)))
    {
        if ('\0' != fcmsPnpInfo->deviceMac[0]
            && 0 == strcasecmp(mac, fcmsPnpInfo->deviceMac))
        {
            return fcmsPnpInfo;
        }
        pos++;
    }

    return NULL;
}

/**
 * @brief 等待网络连接就绪
 * 
 * 该函数用于等待设备获取有效的网络连接（以太网或WiFi）。
 * 如果当前无网络连接，会循环检测直到获取到IP地址或超时。
 * 成功获取网络连接后，会更新全局网络状态标志。
 * 
 * @return status_t 返回OK表示网络已就绪，ERROR表示等待超时
 */
STATIC status_t fcmsPnpWaitInternet()
{
    int times = 0;

    if (FALSE == gInternetState)
    {
#ifdef __DUAL_ETHERNET_SUPPORT__
        /* 对于 V4 平台，需要检查三个网络接口 */
        while (NULL == nmGetLinkProperties(NM_NET_TYPE_ETHERNET) && 
               NULL == nmGetLinkProperties(NM_NET_TYPE_WIFI) && 
               NULL == nmGetLinkProperties(NM_NET_TYPE_ETHERNET_1))
#else
        /* 对于其他平台，只检查两个网络接口 */
        while (NULL == nmGetLinkProperties(NM_NET_TYPE_ETHERNET) && 
               NULL == nmGetLinkProperties(NM_NET_TYPE_WIFI))
#endif
        {
            times++;
            if(times > 20)
            {
                logError(gFddpLogName, "[%s][%d] not get ip!\n", __FUNCTION__, __LINE__);
                return ERROR;
            }

            sleep(1);
        }
    }
    gInternetState = TRUE;
    return OK;
}

/**
 * @brief 检查设备是否已存在于链表或是本机设备
 * 
 * 该函数首先检查指定的MAC地址是否为本机设备的以太网或WiFi MAC地址，
 * 如果是则直接返回TRUE（避免将本机设备信息误判为外部设备）。
 * 然后检查设备信息链表中是否已存在相同MAC地址的设备记录，
 * 用于在设备发现过程中避免重复添加同一设备。
 * 
 * @param list 设备信息链表，包含已发现的fcmsPnpFddpInfo_t设备信息
 * @param mac 待检查的MAC地址字符串（无冒号格式）
 * @return bool_t TRUE-设备已存在或是本机设备，FALSE-设备不存在且非本机设备
 */
STATIC bool_t fcmsPnpInfoHaveCheck(ulist_t *list,char *mac)
{
    char localDeviceMac[MAC_LEN_MAX] = {0};
    char deviceEthMac[MAC_LEN_MAX] = {0};
    char deviceWifiMac[MAC_LEN_MAX] = {0};
#ifdef __DUAL_ETHERNET_SUPPORT__
    char deviceEth1Mac[MAC_LEN_MAX] = {0};
#endif

    if (NULL == mac || 0 == strlen(mac))
    {
        logWarn(gFddpLogName, "[%s][%d] Invalid parameters: list=%p, mac=%p\n", 
                __FUNCTION__, __LINE__, list, mac);
        return FALSE;
    }

    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DEVICE_MAC,
        localDeviceMac, sizeof(localDeviceMac));
    nmGetNetMacAddress(NM_NET_TYPE_ETHERNET, deviceEthMac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    nmGetNetMacAddress(NM_NET_TYPE_WIFI, deviceWifiMac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
#ifdef __DUAL_ETHERNET_SUPPORT__
    nmGetNetMacAddress(NM_NET_TYPE_ETHERNET_1, deviceEth1Mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
#endif

    if (('\0' != localDeviceMac[0] && 0 == strcasecmp(mac, localDeviceMac))
        || ('\0' != deviceEthMac[0] && 0 == strcasecmp(mac, deviceEthMac))
        || ('\0' != deviceWifiMac[0] && 0 == strcasecmp(mac, deviceWifiMac))
#ifdef __DUAL_ETHERNET_SUPPORT__
        || ('\0' != deviceEth1Mac[0] && 0 == strcasecmp(mac, deviceEth1Mac))
#endif
        )
    {
        return TRUE;
    }

    return (NULL != fcmsPnpInfoFindByMac(list, mac));
}

STATIC bool_t fcmsPnpDiscoveryInfoHaveCheck(ulist_t *list,char *mac)
{
    fddpDiscoveryInfo_t *fddpDiscoveryInfo = NULL;
    int pos = 0;

    while(NULL != (fddpDiscoveryInfo = uListGet(list,pos)))
    {
        if(0 == strcmp(mac, fddpDiscoveryInfo->mac))
        {
            return TRUE;
        }
        pos++;
    }

    return FALSE;
}

status_t fcmsPnpCloudEnableSet()
{
    logDebug(gFddpLogName, "[%s][%d]\n", __FUNCTION__,__LINE__);
    gFcmsEnable = TRUE;
    return OK;
}

pnpMqttClientDeviceType_e fcmsPnpDeviceTypeGet()
{
    return gPnpDeviceType;
}

STATIC bool_t fdpsRequestResultCheck(otaUpdateResult_e downloadResult)
{
    if (OTA_UPDATE_RESULT_OK==downloadResult)
    {
        return FALSE;
    }
    else
    {
        return TRUE;
    }
}

/**
 * @brief 套装-重新请求fdps
 */
STATIC void fdpsStartHandle()
{
    otaUpdateResult_e ret;

    logDebug(gFddpLogName, "[%s][%d] begin\n", __FUNCTION__, __LINE__);
    gFdpsRun = TRUE;
    ret = otaFdpsManualRun(FCMS_PNP_FDPS_TIMES,FCMS_PNP_FDPS_INTERVAL,fdpsRequestResultCheck);
    if(OTA_UPDATE_RESULT_OK != ret)
    {
        logError(gFddpLogName, "[%s][%d] request fdps error! ret = [%d]\n", __FUNCTION__,__LINE__,ret);
    }
    else
    {
        logDebug(gFddpLogName, "[%s][%d] request fdps success\n", __FUNCTION__, __LINE__);
    }
    gFdpsRun = FALSE;
    return;
}

STATIC status_t fcmsPnpSendNotify(fcmsPnpNotify_t *info, fcmsPnpSendMethod_e method)
{
    fddpClientNotifyRequest_t reqData = {0};
    fddpClientNotifyRequest_t reqUdpData = {0};
    fddpClientOption_t clientInfo = {0};
    status_t ret = FALSE;
    char devMac[MAC_LEN_MAX];
    nmNetType_e nicType = fcmsPnpUsedNicMacGet(NULL);

    if (SEND_TYPE_FDDP == method || SEND_TYPE_ALL == method)
    {
        reqData.data = cJSON_PrintUnformatted(info->root);
        if(reqData.data)
        {
            reqData.dataLen = strlen(reqData.data);
            uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),info->dstMac);
#ifdef __DUAL_ETHERNET_SUPPORT__
            if (NM_NET_TYPE_ETHERNET == nicType)
            {
                clientInfo.ifName = nmDevNicFullNameGet();
            }
            else
            {
                clientInfo.ifName = FCMS_PNP_FDDP_ETH1;
            }
#else
            clientInfo.ifName = nmDevNicFullNameGet();
#endif
            clientInfo.recvTimeout = info->recvTimeout;
            logDebug(gFddpLogName, "[%s] notify_fddp: %s, %s\n", __FUNCTION__,info->dstMac, info->dstIp);
            ret = fddpClientSendNotify(&clientInfo,&reqData,info->responseList);
            logDebug(gFddpLogName, "[%s] notify_fddp finish!\n", __FUNCTION__);
            if(OK != ret)
            {
                logError(gFddpLogName, "[%s][%d] send notify error!\n", __FUNCTION__,__LINE__);
            }

            uFree(reqData.data);
            reqData.data = NULL;
        }
    }
    
    if (NM_NET_TYPE_NONE != fcmsPnpUsedNicMacGet(devMac) && (SEND_TYPE_UDP == method || SEND_TYPE_ALL == method))
    {
        cJSON_AddStringToObject(info->root,FCMS_PNP_FDDP_KEY_MAC,devMac);
        reqUdpData.data = cJSON_PrintUnformatted(info->root);
        if (reqUdpData.data)
        {
            reqUdpData.dataLen = strlen(reqUdpData.data);
            logDebug(gFddpLogName, "[%s] notify_udp: %s, %s\n", __FUNCTION__,info->dstMac, info->dstIp);
            ret = fddpClientUdpSendNotify(info->dstIp, info->recvTimeout, &reqUdpData, info->responseUdpList);
            logDebug(gFddpLogName, "[%s] notify_udp finish!\n", __FUNCTION__);
            if(OK != ret)
            {
                logError(gFddpLogName, "[%s][%d] udp send notify error!\n", __FUNCTION__,__LINE__);
            }
            uFree(reqUdpData.data);
            reqUdpData.data = NULL;
        }
    }

    return ret;
}

status_t fcmsPnpNameChangeSend(char *name)
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    status_t ret = ERROR;
    char dstIp[IP_ADDRESS_LEN_MAX] = {0};
    char timeStr[64];
    struct timeval time;
    fcmsPnpNotify_t notifyInfo = {0};

    fcmsPnpCurTimeGet(timeStr, 64);
    GET_TIME_MAC_TO_STR(time,gMsgIdMac,timeStr);

    if (NULL == name || 0 == strlen(name))
    {
        logError(gFddpLogName, "[%s][%d] name is empty!\n", __FUNCTION__, __LINE__);
        return ERROR;
    }

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    response = uListInit(FALSE);
    if(NULL == response)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    logDebug(gFddpLogName, "[%s][%d] name [%s]!\n", __FUNCTION__,__LINE__,name);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_NAME_CHANGE);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_NAME,name);
    cJSON_AddStringToObject(root, FCMS_PNP_FDDP_KEY_MSG_ID, timeStr);

    fddpGetServiceMcastAddr(dstIp, sizeof(dstIp));

    notifyInfo.dstIp = dstIp;
    notifyInfo.dstMac = PNP_BROADCAST_FLAG;
    notifyInfo.recvTimeout = 0;
    notifyInfo.root = root;
    notifyInfo.responseList = response;
    notifyInfo.responseUdpList = response;

    ret = fcmsPnpSendNotify(&notifyInfo, SEND_TYPE_ALL);

    while (FALSE == uListEol(response, 0))
    {
        uListRemoveAndFree(response, 0,fddpClientNotifyResponseFree);
    }
    uListUninit(response);
    response = NULL;

    cJSON_Delete(root);
    root = NULL;

    return ret;
}

STATIC char *fcmsPnpAuthInfoCreate()
{
    cJSON *root = NULL;
    char *data = NULL;
    char itemName[NAME_LEN_MAX] = {0};
    char username[FCMS_PNP_USERNAME_LEN] = {0};
    char password[FCMS_PNP_PASSWORD_LEN] = {0};

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return data;
    }

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_AUTH_INFO);

    snprintf(itemName, sizeof(itemName), "%s1 %s", MMI_ACCOUNT_PREFIX, MMI_ACCOUNT_NAME);
    configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, username, sizeof(username));
    
    snprintf(itemName, sizeof(itemName), "%s1 %s", MMI_ACCOUNT_PREFIX, MMI_ACCOUNT_PASSWORD);
    configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, password, sizeof(password));

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_DOOR_USERNAME,username);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_DOOR_PASSWORD,password);

    memset(username,0,sizeof(username));
    memset(password,0,sizeof(password));
    configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, NULL, CONFIG_VSOT_RTSP_SERVER_USER, username, sizeof(username));
    configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, NULL, CONFIG_VSOT_RTSP_SERVER_PASSWD, password, sizeof(password));

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_USERNAME,username);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_PASSWORD,password);

    data = cJSON_PrintUnformatted(root);

    cJSON_Delete(root);
    root = NULL;

    return data;
}

STATIC char *conferenceInfoCreate()
{
    cJSON *root = NULL;
    char *data = NULL;

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return data;
    }

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_CONFERENCE_GET);

    if (TRUE == configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE))
    {
        cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_VALUE,FCMS_PNP_FDDP_VALUE_ENABLE);
    }
    else
    {
        cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_VALUE,FCMS_PNP_FDDP_VALUE_DISABLE);
    }

    data = cJSON_PrintUnformatted(root);

    cJSON_Delete(root);
    root = NULL;

    return data;
}

STATIC fcmsPnpAuthInfo_t *fcmsPnpAuthInfoParse(fddpClientNotifyResponse_t *response)
{
    cJSON *root = NULL;
    cJSON *item = NULL;
    fcmsPnpAuthInfo_t *authInfo = NULL;

    root = cJSON_Parse(response->data);
    if(!root)
    {
        logError(gFddpLogName, "[%s][%d] data parse error!\n", __FUNCTION__,__LINE__);
        return authInfo;
    }

    logDebug(gFddpLogName, "[%s][%d] mac = [%s]!\n", __FUNCTION__,__LINE__,response->peerMac);

    if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_MSG))
    {
        if(0 == strcmp(FCMS_PNP_FDDP_VALUE_AUTH_INFO,item->valuestring))
        {
            authInfo = (fcmsPnpAuthInfo_t *)uMalloc(sizeof(fcmsPnpAuthInfo_t));
            if(authInfo)
            {
                if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_USERNAME))
                {
                    uStrSafeCopy(authInfo->username,sizeof(authInfo->username),item->valuestring);
                }
                if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_PASSWORD))
                {
                    uStrSafeCopy(authInfo->password,sizeof(authInfo->password),item->valuestring);
                }
                if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_DOOR_USERNAME))
                {
                    uStrSafeCopy(authInfo->doorUsername,sizeof(authInfo->doorUsername),item->valuestring);
                }
                if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_DOOR_PASSWORD))
                {
                    uStrSafeCopy(authInfo->doorPassword,sizeof(authInfo->doorPassword),item->valuestring);
                }
            }
            else
            {
                logError(gFddpLogName, "[%s][%d] authInfo create error!\n", __FUNCTION__,__LINE__);
            }
        }
        else
        {
            logError(gFddpLogName, "[%s][%d] msg = [%s]!\n", __FUNCTION__,__LINE__,item->valuestring);
        }
    }
    else
    {
        logError(gFddpLogName, "[%s][%d] get %s error!\n", __FUNCTION__,__LINE__,FCMS_PNP_FDDP_KEY_MSG);
    }

    cJSON_Delete(root);
    root = NULL;

    return authInfo;
}

STATIC int conferenceInfoParse(fddpClientNotifyResponse_t *response)
{
    cJSON *root = NULL;
    cJSON *item = NULL;
    fcmsPnpAuthInfo_t *authInfo = NULL;
    int ret = FALSE;

    root = cJSON_Parse(response->data);
    if(!root)
    {
        logError(gFddpLogName, "[%s][%d] data parse error!\n", __FUNCTION__,__LINE__);
        return ret;
    }

    logDebug(gFddpLogName, "[%s][%d] mac = [%s]!\n", __FUNCTION__,__LINE__,response->peerMac);

    if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_MSG))
    {
        if(0 == strcmp(FCMS_PNP_FDDP_VALUE_CONFERENCE_GET,item->valuestring))
        {
            if (item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_VALUE))
            {
                if (0 == strcmp(FCMS_PNP_FDDP_VALUE_ENABLE,item->valuestring))
                {
                    ret = TRUE;
                }
            }
        }
        else
        {
            logError(gFddpLogName, "[%s][%d] msg = [%s]!\n", __FUNCTION__,__LINE__,item->valuestring);
        }
    }
    else
    {
        logError(gFddpLogName, "[%s][%d] get %s error!\n", __FUNCTION__,__LINE__,FCMS_PNP_FDDP_KEY_MSG);
    }

    cJSON_Delete(root);
    root = NULL;

    return ret;
}

STATIC fcmsPnpAuthInfo_t *fcmsPnpAuthGetHandle(char *mac, char *ip, fcmsPnpSendMethod_e method)
{
    cJSON *root = NULL;
    ulist_t *responseList = NULL;
    ulist_t *responseUdp = NULL;
    fddpClientNotifyResponse_t *responseItem = NULL;
    fcmsPnpAuthInfo_t *authInfo = NULL;
    status_t ret = ERROR;
    char timeStr[64];
    struct timeval time;
    fcmsPnpNotify_t notifyInfo = {0};

    fcmsPnpCurTimeGet(timeStr, 64);
    GET_TIME_MAC_TO_STR(time,gMsgIdMac,timeStr);

    if(NULL == mac || 0 == strlen(mac))
    {
        logError(gFddpLogName, "[%s][%d] mac info error!\n", __FUNCTION__,__LINE__);
        return authInfo;
    }

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return authInfo;
    }

    responseList = uListInit(FALSE);
    if(NULL == responseList)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return authInfo;
    }

    responseUdp = uListInit(FALSE);
    if(NULL == responseUdp)
    {
        cJSON_Delete(root);
        root = NULL;

        uListUninit(responseList);
        responseList = NULL;

        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return authInfo;
    }

    logDebug(gFddpLogName, "[%s][%d] mac = [%s]!\n", __FUNCTION__,__LINE__,mac);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_AUTH_GET);
    cJSON_AddStringToObject(root, FCMS_PNP_FDDP_KEY_MSG_ID, timeStr);

    notifyInfo.dstIp = ip;
    notifyInfo.dstMac = mac;
    notifyInfo.recvTimeout = PNP_UNICAST_TIMEOUT;
    notifyInfo.root = root;
    notifyInfo.responseList = responseList;
    notifyInfo.responseUdpList = responseUdp;

    ret = fcmsPnpSendNotify(&notifyInfo, method);

    while (FALSE == uListEol(responseList, 0))
    {
        if((NULL != (responseItem = (fddpClientNotifyResponse_t *)uListRemove(responseList,0))))
        {
            if(NULL == authInfo)
            {
                authInfo = fcmsPnpAuthInfoParse(responseItem);
            }
            fddpClientNotifyResponseFree(responseItem);
            responseItem = NULL;
        }
    }
    uListUninit(responseList);
    responseList = NULL;

    while (FALSE == uListEol(responseUdp, 0))
    {
        if((NULL != (responseItem = (fddpClientNotifyResponse_t *)uListRemove(responseUdp,0))))
        {
            if(NULL == authInfo)
            {
                authInfo = fcmsPnpAuthInfoParse(responseItem);
            }
            fddpClientNotifyResponseFree(responseItem);
            responseItem = NULL;
        }
    }
    uListUninit(responseUdp);
    responseUdp = NULL;

    cJSON_Delete(root);
    root = NULL;
    return authInfo;
}

STATIC bool_t conferenceEnableGetHandle(char *mac, char *ip, fcmsPnpSendMethod_e method)
{
    cJSON *root = NULL;
    ulist_t *responseList = NULL;
    ulist_t *responseUdp = NULL;
    fddpClientNotifyResponse_t *responseItem = NULL;
    status_t ret = FALSE;
    char timeStr[64];
    struct timeval time;
    fcmsPnpNotify_t notifyInfo = {0};

    fcmsPnpCurTimeGet(timeStr, 64);
    GET_TIME_MAC_TO_STR(time,gMsgIdMac,timeStr);

    if(NULL == mac || 0 == strlen(mac))
    {
        logError(gFddpLogName, "[%s][%d] mac info error!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    responseList = uListInit(FALSE);
    if(NULL == responseList)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    responseUdp = uListInit(FALSE);
    if(NULL == responseUdp)
    {
        cJSON_Delete(root);
        root = NULL;

        uListUninit(responseList);
        responseList = NULL;

        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ret;
    }

    logDebug(gFddpLogName, "[%s][%d] mac = [%s]!\n", __FUNCTION__,__LINE__,mac);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_CONFERENCE_GET);
    cJSON_AddStringToObject(root, FCMS_PNP_FDDP_KEY_MSG_ID, timeStr);

    notifyInfo.dstIp = ip;
    notifyInfo.dstMac = mac;
    notifyInfo.recvTimeout = CONFERENCE_UNICAST_TIMEOUT;
    notifyInfo.root = root;
    notifyInfo.responseList = responseList;
    notifyInfo.responseUdpList = responseUdp;

    fcmsPnpSendNotify(&notifyInfo, method);

    while (FALSE == uListEol(responseList, 0))
    {
        if((NULL != (responseItem = (fddpClientNotifyResponse_t *)uListRemove(responseList,0))))
        {
            ret = conferenceInfoParse(responseItem);
            fddpClientNotifyResponseFree(responseItem);
            responseItem = NULL;
        }
    }
    uListUninit(responseList);
    responseList = NULL;

    while (FALSE == uListEol(responseUdp, 0))
    {
        if((NULL != (responseItem = (fddpClientNotifyResponse_t *)uListRemove(responseUdp,0))))
        {
            ret = conferenceInfoParse(responseItem);
            fddpClientNotifyResponseFree(responseItem);
            responseItem = NULL;
        }
    }
    uListUninit(responseUdp);
    responseUdp = NULL;

    cJSON_Delete(root);
    root = NULL;
    return ret;
}

bool_t conferenceSetOtherDeviceNameHandle(char *mac, char *deviceName, char *ip)
{
    cJSON *root = NULL;
    ulist_t *responseList = NULL;
    fddpClientNotifyResponse_t *responseItem = NULL;
    status_t ret = FALSE;
    char timeStr[64];
    struct timeval time;
    fcmsPnpNotify_t notifyInfo = {0};

    fcmsPnpCurTimeGet(timeStr, 64);
    GET_TIME_MAC_TO_STR(time,gMsgIdMac,timeStr);

    if(NULL == mac || 0 == strlen(mac))
    {
        logError(gFddpLogName, "[%s][%d] mac info error!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }

    responseList = uListInit(FALSE);
    if(NULL == responseList)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return FALSE;
    }
    
    logDebug(gFddpLogName, "[%s][%d] mac = [%s]!\n", __FUNCTION__,__LINE__,mac);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_DEVICENAME_SET);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_VALUE,deviceName);
    cJSON_AddStringToObject(root, FCMS_PNP_FDDP_KEY_MSG_ID, timeStr);

    notifyInfo.dstIp = ip;
    notifyInfo.dstMac = mac;
    notifyInfo.recvTimeout = 0;
    notifyInfo.root = root;
    notifyInfo.responseList = responseList;
    notifyInfo.responseUdpList = responseList;

    ret = fcmsPnpSendNotify(&notifyInfo, SEND_TYPE_ALL);

    while (FALSE == uListEol(responseList, 0))
    {
        if((NULL != (responseItem = (fddpClientNotifyResponse_t *)uListRemove(responseList,0))))
        {
            fddpClientNotifyResponseFree(responseItem);
            responseItem = NULL;
        }
    }
    uListUninit(responseList);
    responseList = NULL;
    
    cJSON_Delete(root);
    root = NULL;
    return ret;
}

status_t fcmsPnpBaseChangeSend(pnpMqttBaseInfoChangeInfo_t *info)
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    status_t ret = ERROR;
    char dstIp[IP_ADDRESS_LEN_MAX] = {0};
    char timeStr[64];
    struct timeval time;
    fcmsPnpNotify_t notifyInfo = {0};

    fcmsPnpCurTimeGet(timeStr, 64);
    GET_TIME_MAC_TO_STR(time,gMsgIdMac,timeStr);

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    response = uListInit(FALSE);
    if(NULL == response)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    logDebug(gFddpLogName, "[%s][%d] ip [%s] rtsp user [%s] door user [%s]!\n", __FUNCTION__,__LINE__,
                                        info->ip,info->username,info->doorUsername);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_BASE_CHANGE);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_IP,info->ip);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_USERNAME,info->username);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_PASSWORD,info->password);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_DOOR_USERNAME,info->doorUsername);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_DOOR_PASSWORD,info->doorPassword);
    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_BLUETOOTH_MAC,info->bluetoothMac);
    cJSON_AddStringToObject(root, FCMS_PNP_FDDP_KEY_MSG_ID, timeStr);

    fddpGetServiceMcastAddr(dstIp, sizeof(dstIp));

    notifyInfo.dstIp = dstIp;
    notifyInfo.dstMac = PNP_BROADCAST_FLAG;
    notifyInfo.recvTimeout = 0;
    notifyInfo.root = root;
    notifyInfo.responseList = response;
    notifyInfo.responseUdpList = response;

    ret = fcmsPnpSendNotify(&notifyInfo, SEND_TYPE_ALL);

    while (FALSE == uListEol(response, 0))
    {
        uListRemoveAndFree(response, 0,fddpClientNotifyResponseFree);
    }
    uListUninit(response);
    response = NULL;

    cJSON_Delete(root);
    root = NULL;

    return OK;
}

status_t fcmsPnpFdpsStarSend(char *mac, char *ip, fcmsPnpSendMethod_e method)
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    fcmsPnpNotify_t notifyInfo = {0};
    status_t ret = ERROR;

    if ((SEND_TYPE_FDDP == method || SEND_TYPE_ALL == method) && (NULL == mac || 0 == strlen(mac)))
    {
        logError(gFddpLogName, "[%s][%d] mac info error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    if ((SEND_TYPE_UDP == method || SEND_TYPE_ALL == method) && (NULL == ip || 0 == strlen(ip)))
    {
        logError(gFddpLogName, "[%s][%d] ip info error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }
    response = uListInit(FALSE);
    if(NULL == response)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    logDebug(gFddpLogName, "[%s][%d] dest mac = [%s], ip = [%s], method = [%d]!\n",
             __FUNCTION__,__LINE__, (NULL == mac) ? "" : mac, (NULL == ip) ? "" : ip, method);

    cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_KIT_START);
    notifyInfo.dstIp = ip;
    notifyInfo.dstMac = mac;
    notifyInfo.recvTimeout = 0;
    notifyInfo.root = root;
    notifyInfo.responseList = response;
    notifyInfo.responseUdpList = response;

    ret = fcmsPnpSendNotify(&notifyInfo, method);

    while (FALSE == uListEol(response, 0))
    {
        uListRemoveAndFree(response, 0,fddpClientNotifyResponseFree);
    }
    uListUninit(response);
    response = NULL;

    cJSON_Delete(root);
    root = NULL;
    return ret;
}

STATIC status_t fcmsPnpDisabelSend(pnpConferenceMatchResult_e type)
{
    cJSON *root = NULL;
    ulist_t *response = NULL;
    status_t ret = ERROR;
    char dstIp[IP_ADDRESS_LEN_MAX] = {0};
    char timeStr[64];
    struct timeval time;
    fcmsPnpNotify_t notifyInfo = {0};

    fcmsPnpCurTimeGet(timeStr, 64);
    GET_TIME_MAC_TO_STR(time,gMsgIdMac,timeStr);

    root = cJSON_CreateObject();
    if(NULL == root)
    {
        logError(gFddpLogName, "[%s][%d] root is NULL!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }
    response = uListInit(FALSE);
    if(NULL == response)
    {
        cJSON_Delete(root);
        root = NULL;
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return ERROR;
    }

    logDebug(gFddpLogName, "[%s][%d]!\n", __FUNCTION__,__LINE__);

    if (FCMS_PNP_TYPE == type)
    {
        cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_PNP_DISABLE);
    }
    else
    {
        cJSON_AddStringToObject(root,FCMS_PNP_FDDP_KEY_MSG,FCMS_PNP_FDDP_VALUE_CONFERENCE_DISABLE);
    }

    cJSON_AddStringToObject(root, FCMS_PNP_FDDP_KEY_MSG_ID, timeStr);

    fddpGetServiceMcastAddr(dstIp, sizeof(dstIp));

    notifyInfo.dstIp = dstIp;
    notifyInfo.dstMac = PNP_BROADCAST_FLAG;
    notifyInfo.recvTimeout = 0;
    notifyInfo.root = root;
    notifyInfo.responseList = response;
    notifyInfo.responseUdpList = response;

    ret = fcmsPnpSendNotify(&notifyInfo, SEND_TYPE_ALL);

    while (FALSE == uListEol(response, 0))
    {
        uListRemoveAndFree(response, 0,fddpClientNotifyResponseFree);
    }
    uListUninit(response);
    response = NULL;

    cJSON_Delete(root);
    root = NULL;
    return OK;
}

STATIC void fcmsPnpSetDeviceList(ulist_t *resultList, ulist_t *deviceListPnp, ulist_t *deviceListConference, fcmsPnpSendMethod_e method)
{
    fddpDiscoveryInfo_t *listItem = NULL;
    fddpDiscoveryInfo_t *listItemTemp = NULL;
    fcmsPnpAuthInfo_t *authInfo = NULL;
    fcmsPnpFddpInfo_t *fcmsPnpInfo = NULL;
    char deviceMac[MAC_LEN_MAX] = {0};
    char scanMac[MAC_LEN_MAX] = {0};

    while(NULL != (listItem = (fddpDiscoveryInfo_t *)uListRemove(resultList,0)))
    {
        if(/*NULL == listItem->description || */NULL == listItem->deviceLocation || NULL == listItem->deviceName 
            || NULL == listItem->ip || NULL == listItem->mac/* || NULL == listItem->model */
            /*|| NULL == listItem->softwareVersion*/)
        {
            fddpDiscoveryInfoFree(listItem);
            continue;
        }

        if (0 != strcmp(gLocation, listItem->deviceLocation))
        {
            fddpDiscoveryInfoFree(listItem);
            continue;
        }

        if (TRUE != fcmsPnpDeviceSupportCheck(FCMS_PNP_TYPE, listItem->deviceType)
            && TRUE != fcmsPnpDeviceSupportCheck(PNP_CONFERENCE_TYPE, listItem->deviceType))
        {
            fddpDiscoveryInfoFree(listItem);
            continue;
        }

        uStrSafeCopy(scanMac, sizeof(scanMac), listItem->mac);
        memset(deviceMac, 0, sizeof(deviceMac));
        if (OK != fcmsPnpDeviceIdentifyInfoGet(scanMac, listItem->ip, method,
            deviceMac, sizeof(deviceMac)))
        {
            logWarn(gFddpLogName, "[%s][%d] skip device, scanMac=%s ip=%s via=%s\n",
                __FUNCTION__, __LINE__, scanMac, listItem->ip, fcmsPnpSendMethodStringGet(method));
            fddpDiscoveryInfoFree(listItem);
            continue;
        }

        if ('\0' == deviceMac[0])
        {
            uStrSafeCopy(deviceMac, sizeof(deviceMac), scanMac);
        }

        if (0 != strcasecmp(deviceMac, scanMac))
        {
            logDebug(gFddpLogName, "[%s] map device mac, scanMac=%s deviceMac=%s\n",
                __FUNCTION__, scanMac, deviceMac);
        }

        if (TRUE == fcmsPnpDeviceSupportCheck(FCMS_PNP_TYPE, listItem->deviceType))
        {
            if (TRUE == listItem->autoDiscovery && TRUE != fcmsPnpInfoHaveCheck(deviceListPnp, deviceMac)
                && 0 == strcmp(gLocation, listItem->deviceLocation))
            {
                listItemTemp = (fddpDiscoveryInfo_t *)uMalloc(sizeof(fddpDiscoveryInfo_t));
                if (listItemTemp)
                {
                    listItemTemp->description = uStrGetCopy(listItem->description);
                    listItemTemp->deviceLocation = uStrGetCopy(listItem->deviceLocation);
                    listItemTemp->deviceName = uStrGetCopy(listItem->deviceName);
                    listItemTemp->deviceType = listItem->deviceType;
                    listItemTemp->ip = uStrGetCopy(listItem->ip);
                    listItemTemp->mac = uStrGetCopy(scanMac);
                    listItemTemp->model = uStrGetCopy(listItem->model);
                    listItemTemp->softwareVersion = uStrGetCopy(listItem->softwareVersion);

                    if(PNP_DEVICE_CLIENT_DOOR_PHONE == listItem->deviceType)
                    {
                        authInfo = fcmsPnpAuthGetHandle(scanMac, listItem->ip, method);
                    }

                    fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uMalloc(sizeof(fcmsPnpFddpInfo_t));
                    if(fcmsPnpInfo)
                    {
                        memset(fcmsPnpInfo, 0, sizeof(fcmsPnpFddpInfo_t));
                        fcmsPnpInfo->response = listItemTemp;
                        fcmsPnpInfo->authInfo = authInfo;
                        uStrSafeCopy(fcmsPnpInfo->scanMac, sizeof(fcmsPnpInfo->scanMac), scanMac);
                        uStrSafeCopy(fcmsPnpInfo->deviceMac, sizeof(fcmsPnpInfo->deviceMac), deviceMac);
                        uListAppend(deviceListPnp,(addr_t)fcmsPnpInfo);

                        logDebug(gFddpLogName, "[%s] Pnp add new devcie, ip: %s, scanMac: %s, deviceMac: %s!\n",
                            __FUNCTION__, listItemTemp->ip, listItemTemp->mac, fcmsPnpInfo->deviceMac);

                        authInfo = NULL;
                        fcmsPnpInfo = NULL;
                    }
                    else
                    {
                        fddpDiscoveryInfoFree(listItemTemp);
                        if(authInfo)
                        {
                            uFree(authInfo);
                            authInfo = NULL;
                        }
                        logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
                    }

                    listItemTemp = NULL;
                }
                else
                {
                    logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
                }
            }
        }

        if (TRUE == fcmsPnpDeviceSupportCheck(PNP_CONFERENCE_TYPE, listItem->deviceType))
        {
            if (TRUE != fcmsPnpInfoHaveCheck(deviceListConference, deviceMac)
                && TRUE == conferenceEnableGetHandle(scanMac, listItem->ip, method)
                && 0 == strcmp(gLocation, listItem->deviceLocation))
            {
                listItemTemp = (fddpDiscoveryInfo_t *)uMalloc(sizeof(fddpDiscoveryInfo_t));
                if (listItemTemp)
                {
                    listItemTemp->description = uStrGetCopy(listItem->description);
                    listItemTemp->deviceLocation = uStrGetCopy(listItem->deviceLocation);
                    listItemTemp->deviceName = uStrGetCopy(listItem->deviceName);
                    listItemTemp->deviceType = listItem->deviceType;
                    listItemTemp->ip = uStrGetCopy(listItem->ip);
                    listItemTemp->mac = uStrGetCopy(scanMac);
                    listItemTemp->model = uStrGetCopy(listItem->model);
                    listItemTemp->softwareVersion = uStrGetCopy(listItem->softwareVersion);

                    if(PNP_DEVICE_CLIENT_DOOR_PHONE == listItem->deviceType)
                    {
                        authInfo = fcmsPnpAuthGetHandle(scanMac, listItem->ip, method);
                    }

                    fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uMalloc(sizeof(fcmsPnpFddpInfo_t));
                    if(fcmsPnpInfo)
                    {
                        memset(fcmsPnpInfo, 0, sizeof(fcmsPnpFddpInfo_t));
                        fcmsPnpInfo->response = listItemTemp;
                        fcmsPnpInfo->authInfo = authInfo;
                        uStrSafeCopy(fcmsPnpInfo->scanMac, sizeof(fcmsPnpInfo->scanMac), scanMac);
                        uStrSafeCopy(fcmsPnpInfo->deviceMac, sizeof(fcmsPnpInfo->deviceMac), deviceMac);
                        uListAppend(deviceListConference,(addr_t)fcmsPnpInfo);

                        logDebug(gFddpLogName, "[%s] Conference add new devcie, ip: %s, scanMac: %s, deviceMac: %s!\n",
                            __FUNCTION__, listItemTemp->ip, listItemTemp->mac, fcmsPnpInfo->deviceMac);

                        authInfo = NULL;
                        fcmsPnpInfo = NULL;
                    }
                    else
                    {
                        fddpDiscoveryInfoFree(listItemTemp);
                        if(authInfo)
                        {
                            uFree(authInfo);
                            authInfo = NULL;
                        }
                        logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
                    }

                    listItemTemp = NULL;
                }
                else
                {
                    logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
                }
            }
        }

        fddpDiscoveryInfoFree(listItem);
    }
}

/**
 * @brief 即插即用功能
 */
STATIC void pnpScanHandle(bool_t reboot)
{
    fddpClientOption_t clientInfo = {0};
    ulist_t *layer2Results = NULL;
    ulist_t *layer3Results = NULL;
    ulist_t *tempResults = NULL;
    ulist_t *deviceList = NULL;
    ulist_t *deviceListConference = NULL;
    fddpDiscoveryInfo_t *listItem = NULL;
    fcmsPnpFddpInfo_t *fcmsPnpInfo = NULL;
    fddpStatusCode_e retCode = -1;
    bool_t fddpPnpEnable = FALSE;
    bool_t pnpConferenceEnable = FALSE;
    fcmsPnpAuthInfo_t *authInfo = NULL;
    nmNetType_e nmNetType = NM_NET_TYPE_NONE;
    int receiveTimeout = 0;
    char *ifNameUdp = NULL;
    bool_t natShareL2Used = FALSE;

    gPnpScanRun = TRUE;
    logDebug(gFddpLogName, "[%s][%d] start!\n", __FUNCTION__,__LINE__);

    if (FALSE == gInternetState)
    {
        if (ERROR == fcmsPnpWaitInternet())
        {
            gPnpScanRun = FALSE;
            return;
        }
    }

    if(TRUE == reboot)
    {
        receiveTimeout = PNP_REBOOT_BROADCAST_TIMEOUT; 
    }
    else
    {
        receiveTimeout = PNP_BROADCAST_TIMEOUT;
    }

    deviceList = uListInit(FALSE);
    if(NULL == deviceList)
    {
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        gPnpScanRun = FALSE;
        return;
    }

    deviceListConference = uListInit(FALSE);
    if(NULL == deviceListConference)
    {
        uListUninit(deviceList);
        deviceList = NULL;

        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        gPnpScanRun = FALSE;
        return;
    }

    layer2Results = uListInit(FALSE);
    if(NULL == layer2Results)
    {
        uListUninit(deviceList);
        deviceList = NULL;

        uListUninit(deviceListConference);
        deviceListConference = NULL;

        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        gPnpScanRun = FALSE;
        return;
    }

    tempResults = uListInit(FALSE);
    if (NULL == tempResults)
    {
        uListUninit(deviceList);
        deviceList = NULL;

        uListUninit(deviceListConference);
        deviceListConference = NULL;

        uListUninit(layer2Results);
        layer2Results = NULL;

        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        gPnpScanRun = FALSE;
        return;
    }

    layer3Results = uListInit(FALSE);
    if (NULL == layer3Results)
    {
        uListUninit(deviceList);
        deviceList = NULL;

        uListUninit(deviceListConference);
        deviceListConference = NULL;

        uListUninit(layer2Results);
        layer2Results = NULL;

        uListUninit(tempResults);
        tempResults = NULL;

        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        gPnpScanRun = FALSE;
        return;
    }

    nmNetType = fcmsPnpUsedNicMacGet(NULL);
#ifdef __DUAL_ETHERNET_SUPPORT__
    if (NM_NET_TYPE_ETHERNET == nmNetType || NM_NET_TYPE_ETHERNET_1 == nmNetType)
#else
    if (NM_NET_TYPE_ETHERNET == nmNetType)
#endif
    {
        // 扫描二层设备
        uStrSafeCopy(clientInfo.dstMac,sizeof(clientInfo.dstMac),PNP_BROADCAST_FLAG);
        clientInfo.recvTimeout = receiveTimeout;
        clientInfo.ifName = nmDevNicFullNameGet();

#ifdef __DUAL_ETHERNET_SUPPORT__
        if (NM_NET_TYPE_ETHERNET_1 == nmNetType)
        {
            clientInfo.ifName = FCMS_PNP_FDDP_ETH1;
        }
#endif
        retCode = fddpClientSendDiscovery(&clientInfo,tempResults);


        // 去掉二层扫描中mac重复的链表成员
        while(NULL != (listItem = (fddpDiscoveryInfo_t *)uListRemove(tempResults,0)))
        {
            if (TRUE != fcmsPnpDiscoveryInfoHaveCheck(layer2Results,listItem->mac))
            {
                uListAppend(layer2Results, listItem);
                logDebug(gFddpLogName, "[%s] layer2 device: %s\n", __FUNCTION__,listItem->mac);
            }
            else
            {
                fddpDiscoveryInfoFree(listItem);
            }
        }      

        // 扫描三层设备
        ifNameUdp = nmDevNicFullNameGet();
#ifdef __DUAL_ETHERNET_SUPPORT__
        if (NM_NET_TYPE_ETHERNET_1 == nmNetType)
        {
            ifNameUdp = FCMS_PNP_FDDP_ETH1;
        }
#endif
        retCode = fddpClientUdpSendDiscovery(ifNameUdp, receiveTimeout, layer3Results);
    }
    else if (NM_NET_TYPE_WIFI == nmNetType)
    {
        // 扫描三层设备（WiFi 上行侧）
        ifNameUdp = nmDevWifiNicFullNameGet();
        retCode = fddpClientUdpSendDiscovery(ifNameUdp, receiveTimeout, layer3Results);

#ifdef __NETWORK_GROUP_SUPPORT__
        {
            char natShareEthIfName[NM_NET_INTERFACE_LEN] = {0};
            bool_t needNatShareL2 = FALSE;

            /* WiFi 三层扫描覆盖上行侧，NAT Share 侧下级需补做二层发现才能进入自动绑定 */
            needNatShareL2 = fcmsPnpNatShareWifiL2ShouldUse();
            nmNicFullNameGet(NM_NET_TYPE_ETHERNET, natShareEthIfName, sizeof(natShareEthIfName));
            if (TRUE == needNatShareL2 && '\0' != natShareEthIfName[0])
            {
                uStrSafeCopy(clientInfo.dstMac, sizeof(clientInfo.dstMac), PNP_BROADCAST_FLAG);
                clientInfo.recvTimeout = receiveTimeout;
                clientInfo.ifName = natShareEthIfName;
                retCode = fddpClientSendDiscovery(&clientInfo, tempResults);
                natShareL2Used = TRUE;

                while (NULL != (listItem = (fddpDiscoveryInfo_t *)uListRemove(tempResults, 0)))
                {
                    if (TRUE != fcmsPnpDiscoveryInfoHaveCheck(layer2Results, listItem->mac))
                    {
                        uListAppend(layer2Results, listItem);
                        logDebug(gFddpLogName, "[%s] natShare layer2 device: %s ip=%s\n",
                                 __FUNCTION__, listItem->mac,
                                 (NULL != listItem->ip) ? listItem->ip : "");
                    }
                    else
                    {
                        fddpDiscoveryInfoFree(listItem);
                    }
                }
            }
        }
#endif /* __NETWORK_GROUP_SUPPORT__ */
    }
    else
    {
        // do nothing
    }


    // 去掉三层扫描中mac重复的链表成员
    while(NULL != (listItem = (fddpDiscoveryInfo_t *)uListRemove(layer3Results,0)))
    {
        if (TRUE != fcmsPnpDiscoveryInfoHaveCheck(tempResults,listItem->mac))
        {
            uListAppend(tempResults, listItem);
            logDebug(gFddpLogName, "[%s] layer3 device: %s\n", __FUNCTION__,listItem->mac);
        }
        else
        {
            fddpDiscoveryInfoFree(listItem);
        }
    }
 

    // 去掉三层扫描中，二层的mac重复的链表成员
    while(NULL != (listItem = (fddpDiscoveryInfo_t *)uListRemove(tempResults,0)))
    {
        if (TRUE != fcmsPnpDiscoveryInfoHaveCheck(layer2Results,listItem->mac))
        {
            uListAppend(layer3Results, listItem);
            
        }
        else
        {
            fddpDiscoveryInfoFree(listItem);
        }
    }
    uListUninit(tempResults);
    tempResults = NULL;
    
    if(FDDP_STATUS_OK != retCode)
    {
        logError(gFddpLogName, "[%s][%d] error code = [%d]!\n", __FUNCTION__,__LINE__,retCode);
    }

    /* NAT Share 二层发现的设备走 ALL，identify/auth 可先二层再 UDP，避免鉴权失败被跳过 */
    fcmsPnpSetDeviceList(layer2Results, deviceList, deviceListConference,
                         (TRUE == natShareL2Used) ? SEND_TYPE_ALL : SEND_TYPE_FDDP);
    uListUninit(layer2Results);
    layer2Results = NULL;

    fcmsPnpSetDeviceList(layer3Results, deviceList, deviceListConference, SEND_TYPE_UDP);
    uListUninit(layer3Results);
    layer3Results = NULL;


    fddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    if(TRUE == fddpPnpEnable && FALSE == gFcmsEnable)
    {
        fcmsPnpFddpMsgSend(deviceList);
    }
    else
    {
        logWarn(gFddpLogName, "[%s][%d] fddpPnpEnable is [%d]!\n", __FUNCTION__,__LINE__,fddpPnpEnable);
        while(NULL != (fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uListRemove(deviceList,0)))//遍历链表
        {
            if(NULL != fcmsPnpInfo->response)
            {
                fddpDiscoveryInfoFree(fcmsPnpInfo->response);
            }
            if(fcmsPnpInfo->authInfo)
            {
                uFree(fcmsPnpInfo->authInfo);
                fcmsPnpInfo->authInfo = NULL;
            }
            else
            {
                //do nothing
            }
            uFree(fcmsPnpInfo);
            fcmsPnpInfo = NULL;
        }
        uListUninit(deviceList);
        deviceList = NULL;
    }

    pnpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);
    if(TRUE == pnpConferenceEnable)
    {
        conferenceFddpMsgSend(deviceListConference);
    }
    else
    {
        logWarn(gFddpLogName, "[%s][%d] pnpConferenceEnable is [%d]!\n", __FUNCTION__,__LINE__,fddpPnpEnable);
        while(NULL != (fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uListRemove(deviceListConference,0)))//遍历链表
        {
            if(NULL != fcmsPnpInfo->response)
            {
                fddpDiscoveryInfoFree(fcmsPnpInfo->response);
            }
            if(fcmsPnpInfo->authInfo)
            {
                uFree(fcmsPnpInfo->authInfo);
                fcmsPnpInfo->authInfo = NULL;
            }
            else
            {
                //do nothing
            }
            uFree(fcmsPnpInfo);
            fcmsPnpInfo = NULL;
        }
        uListUninit(deviceListConference);
        deviceListConference = NULL;
    }
    logDebug(gFddpLogName, "[%s][%d] end!\n", __FUNCTION__,__LINE__);
    gPnpScanRun = FALSE;
	return;
}

STATIC bool_t scanDevice()
{
    if(FALSE == gPnpScanRun)
    {
        taskSpawn(PNP_TASK_NAME, PNP_TASK_PRIORITY, 0, PNP_TASK_STACK_SIZE, (FUNCPTR)pnpScanHandle, FALSE, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    }
    return TRUE;
}

STATIC status_t fcmsPnpFddpEnableHandle()
{
    if(TRUE != gFcmsEnable)
    {
        //起任务扫描fddp
        scanDevice();
    }
    else
    {
        logDebug(gFddpLogName, "[%s][%d] fcms enable!\n", __FUNCTION__,__LINE__);
        //do nothing
    }
    return OK;
}

STATIC status_t fcmsPnpFddpDisableHandle()
{
    if(TRUE != gFcmsEnable)
    {
        fcmsPnpDisabelSend(FCMS_PNP_TYPE);
        fcmsPnpInfoClearMsgSend(FCMS_PNP_SOURCE_LOCAL);
    }
    else
    {
        logDebug(gFddpLogName, "[%s][%d] fcms enable!\n", __FUNCTION__,__LINE__);
        //do nothing
    }
    return OK;
}

STATIC status_t conferenceFddpEnableHandle()
{

    //起任务扫描fddp
    scanDevice();

    return OK;
}

STATIC status_t conferenceFddpDisableHandle()
{

    fcmsPnpDisabelSend(PNP_CONFERENCE_TYPE);
    fcmsPnpInfoClearMsgSend(FCMS_PNP_CONFERENCE_LOCAL);

    return OK;
}

void fcmsPnpFddpConfigPostHandle()
{
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    bool_t kitEnbale = FALSE;
    bool_t fddpPnpEnable = FALSE;
    bool_t pnpConferenceEnable = FALSE;
    char fddpPnpName[FCMS_PNP_NAME_LEN] = {0};
    char mac[MAC_LEN_MAX] = {0};
    char location[FDDP_DEVICE_LOCATION_LEN] = {0};

    fddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    pnpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME,fddpPnpName,sizeof(fddpPnpName));
    if(fddpPnpEnable != gFddpPnpEnable)
    {
        if(TRUE == fddpPnpEnable)
        {
            configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));
            fcmsPnpFddpEnableHandle();
        }
        else
        {
            fcmsPnpFddpDisableHandle();
        }
    }

    kitEnbale = configItemValueGetInteger(CONFIG_UI_MODULE, NULL, CONFIG_UI_KIT_MODE);
    if(TRUE == kitEnbale || TRUE == fddpPnpEnable || TRUE == pnpConferenceEnable)
    {
        if(0 != strcmp(gFddpPnpName,fddpPnpName))
        {
            uStrSafeCopy(baseInfo.name,sizeof(baseInfo.name),fddpPnpName);
            nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
            fcmsPnpNameChangeSend(fddpPnpName);
            if(TRUE == kitEnbale)
            {
                uEventRaise("MQTT_CLINET_BASE_INFO_EVENT", &baseInfo, sizeof(pnpMqttBaseInfoChangeInfo_t));
            }
        }
    }

    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,location,sizeof(location));
    if(0 != strcmp(gLocation,location))
    {
        if(TRUE == fddpPnpEnable)
        {
            fcmsPnpFddpDisableHandle();
        }
        
        if(TRUE == pnpConferenceEnable)
        {
            conferenceFddpDisableHandle();
        }
        
        configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));

        if(TRUE == fddpPnpEnable)
        {
            fcmsPnpFddpEnableHandle();
        }

        if(TRUE == pnpConferenceEnable)
        {
            conferenceFddpEnableHandle();
        }
    }

    return;
}

void fcmsPnpFddpConfigPreHandle()
{
    gFddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME,gFddpPnpName,sizeof(gFddpPnpName));
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));
    return;
}

void pnpConferenceFddpConfigPostHandle()
{
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    bool_t kitEnbale = FALSE;
    bool_t pnpConferenceEnable = FALSE;
    char fddpPnpName[FCMS_PNP_NAME_LEN] = {0};
    char mac[MAC_LEN_MAX] = {0};

    pnpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME,fddpPnpName,sizeof(fddpPnpName));
    if(pnpConferenceEnable != gFddpConferenceEnable)
    {
        if(TRUE == pnpConferenceEnable)
        {
            configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));
            conferenceFddpEnableHandle();
        }
        else
        {
            conferenceFddpDisableHandle();
        }
    }

    return;
}

void pnpConferenceFddpConfigPreHandle()
{
    gFddpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME,gFddpPnpName,sizeof(gFddpPnpName));
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));
    return;
}

void fcmsPnpFddpRecvHandle(fddpDiscoveryInfo_t *discoveryInfo)
{
    fddpClientOption_t clientInfo = {0};
    fcmsPnpFddpInfo_t *fcmsPnpInfo = NULL;
    fddpDiscoveryInfo_t *listItem = NULL;
    fcmsPnpAuthInfo_t *authInfo = NULL;
    ulist_t *deviceList = NULL;
    ulist_t *deviceConferenceList = NULL;
    fddpStatusCode_e retCode = -1;
    char localNicMac[MAC_LEN_MAX] = {0};
    char scanMac[MAC_LEN_MAX] = {0};
    char identifyDeviceMac[MAC_LEN_MAX] = {0};

    int32_t deviceListSent = FALSE;
    int32_t deviceConferenceListSent = FALSE;

    int PnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    int ConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);

    if(NM_NET_TYPE_NONE != fcmsPnpUsedNicMacGet(localNicMac) && NULL != discoveryInfo && NULL != discoveryInfo->mac)
    {
        if (0 == strcmp(localNicMac, discoveryInfo->mac))
        {
            logWarn(gFddpLogName, "[%s][%d] mac same error!\n", __FUNCTION__,__LINE__);
            return;
        }
    }
    else
    {
        logError(gFddpLogName, "[%s][%d] nm net type none!\n", __FUNCTION__,__LINE__);
        return;
    }

    deviceList = uListInit(FALSE);
    if(NULL == deviceList)
    {
        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return;
    }

    deviceConferenceList = uListInit(FALSE);
    if(NULL == deviceConferenceList)
    {
        uListUninit(deviceList);
        deviceList = NULL;

        logError(gFddpLogName, "[%s][%d] list init error!\n", __FUNCTION__,__LINE__);
        return;
    }

    if(/*NULL == listItem->description || */NULL == discoveryInfo->deviceLocation || NULL == discoveryInfo->deviceName 
            || NULL == discoveryInfo->ip || NULL == discoveryInfo->mac/* || NULL == listItem->model */
            /*|| NULL == listItem->softwareVersion*/)
    {
        uListUninit(deviceList);
        deviceList = NULL;

        uListUninit(deviceConferenceList);
        deviceConferenceList = NULL;

        return;
    }

    uStrSafeCopy(scanMac, sizeof(scanMac), discoveryInfo->mac);
    if (OK != fcmsPnpDeviceIdentifyInfoGet(scanMac, discoveryInfo->ip, SEND_TYPE_ALL,
        identifyDeviceMac, sizeof(identifyDeviceMac)))
    {
        logWarn(gFddpLogName, "[%s][%d] skip device, scanMac=%s ip=%s via=%s\n",
            __FUNCTION__, __LINE__, scanMac, discoveryInfo->ip, fcmsPnpSendMethodStringGet(SEND_TYPE_ALL));

        uListUninit(deviceList);
        deviceList = NULL;

        uListUninit(deviceConferenceList);
        deviceConferenceList = NULL;
        return;
    }

    if ('\0' == identifyDeviceMac[0])
    {
        uStrSafeCopy(identifyDeviceMac, sizeof(identifyDeviceMac), scanMac);
    }

    if (0 != strcasecmp(identifyDeviceMac, scanMac))
    {
        logDebug(gFddpLogName, "[%s] map device mac, scanMac=%s deviceMac=%s\n",
            __FUNCTION__, scanMac, identifyDeviceMac);
    }

    if (TRUE == fcmsPnpDeviceSupportCheck(FCMS_PNP_TYPE, discoveryInfo->deviceType))
    {
        if (TRUE == PnpEnable && TRUE == discoveryInfo->autoDiscovery && 0 == strcmp(gLocation,discoveryInfo->deviceLocation)
            && TRUE != fcmsPnpInfoHaveCheck(deviceList, identifyDeviceMac))
        {
            logDebug(gFddpLogName, "[%s][%d] mac = [%s] type = [%d] location = [%s]!\n", 
                        __FUNCTION__,__LINE__,discoveryInfo->mac,discoveryInfo->deviceType,discoveryInfo->deviceLocation);

            if(PNP_DEVICE_CLIENT_DOOR_PHONE == discoveryInfo->deviceType)
            {
                authInfo = fcmsPnpAuthGetHandle(scanMac, discoveryInfo->ip, SEND_TYPE_ALL);
            }

            fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uMalloc(sizeof(fcmsPnpFddpInfo_t));

            if(fcmsPnpInfo)
            {
                memset(fcmsPnpInfo, 0, sizeof(fcmsPnpFddpInfo_t));
                listItem = (fddpDiscoveryInfo_t *)uMalloc(sizeof(fddpDiscoveryInfo_t));
                if(listItem)
                {
                    listItem->description = uStrGetCopy(discoveryInfo->description);
                    listItem->deviceLocation = uStrGetCopy(discoveryInfo->deviceLocation);
                    listItem->deviceName = uStrGetCopy(discoveryInfo->deviceName);
                    listItem->deviceType = discoveryInfo->deviceType;
                    listItem->ip = uStrGetCopy(discoveryInfo->ip);
                    listItem->mac = uStrGetCopy(scanMac);
                    listItem->model = uStrGetCopy(discoveryInfo->model);
                    listItem->softwareVersion = uStrGetCopy(discoveryInfo->softwareVersion);

                    fcmsPnpInfo->response = listItem;
                    fcmsPnpInfo->authInfo = authInfo;
                    uStrSafeCopy(fcmsPnpInfo->scanMac, sizeof(fcmsPnpInfo->scanMac), scanMac);
                    uStrSafeCopy(fcmsPnpInfo->deviceMac, sizeof(fcmsPnpInfo->deviceMac), identifyDeviceMac);
                    uListAppend(deviceList,(addr_t)fcmsPnpInfo);

                    logDebug(gFddpLogName, "[%s] Pnp add new devcie, ip: %s, scanMac: %s, deviceMac: %s!\n",
                        __FUNCTION__, listItem->ip, listItem->mac, fcmsPnpInfo->deviceMac);
                }

                authInfo = NULL;
                fcmsPnpInfo = NULL;
            }
            else
            {
                if(authInfo)
                {
                    uFree(authInfo);
                    authInfo = NULL;
                }
                logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
            }

            fcmsPnpFddpMsgSend(deviceList);
            deviceListSent = TRUE;
        }
        else
        {
            uListUninit(deviceList);
            deviceList = NULL;
        }
    }

    if (TRUE == fcmsPnpDeviceSupportCheck(PNP_CONFERENCE_TYPE, discoveryInfo->deviceType))
    {
        if (TRUE == ConferenceEnable && TRUE == conferenceEnableGetHandle(scanMac, discoveryInfo->ip, SEND_TYPE_ALL)
            && 0 == strcmp(gLocation,discoveryInfo->deviceLocation)
            && TRUE != fcmsPnpInfoHaveCheck(deviceConferenceList, identifyDeviceMac))
        {
            logDebug(gFddpLogName, "[%s][%d] mac = [%s] type = [%d] location = [%s]!\n", 
                        __FUNCTION__,__LINE__,discoveryInfo->mac,discoveryInfo->deviceType,discoveryInfo->deviceLocation);

            if(PNP_DEVICE_CLIENT_DOOR_PHONE == discoveryInfo->deviceType)
            {
                authInfo = fcmsPnpAuthGetHandle(scanMac, discoveryInfo->ip, SEND_TYPE_ALL);
            }

            fcmsPnpInfo = (fcmsPnpFddpInfo_t *)uMalloc(sizeof(fcmsPnpFddpInfo_t));
            if(fcmsPnpInfo)
            {
                memset(fcmsPnpInfo, 0, sizeof(fcmsPnpFddpInfo_t));
                listItem = (fddpDiscoveryInfo_t *)uMalloc(sizeof(fddpDiscoveryInfo_t));
                if(listItem)
                {
                    listItem->description = uStrGetCopy(discoveryInfo->description);
                    listItem->deviceLocation = uStrGetCopy(discoveryInfo->deviceLocation);
                    listItem->deviceName = uStrGetCopy(discoveryInfo->deviceName);
                    listItem->deviceType = discoveryInfo->deviceType;
                    listItem->ip = uStrGetCopy(discoveryInfo->ip);
                    listItem->mac = uStrGetCopy(scanMac);
                    listItem->model = uStrGetCopy(discoveryInfo->model);
                    listItem->softwareVersion = uStrGetCopy(discoveryInfo->softwareVersion);

                    fcmsPnpInfo->response = listItem;
                    fcmsPnpInfo->authInfo = authInfo;
                    uStrSafeCopy(fcmsPnpInfo->scanMac, sizeof(fcmsPnpInfo->scanMac), scanMac);
                    uStrSafeCopy(fcmsPnpInfo->deviceMac, sizeof(fcmsPnpInfo->deviceMac), identifyDeviceMac);
                    uListAppend(deviceConferenceList,(addr_t)fcmsPnpInfo);

                    logDebug(gFddpLogName, "[%s] Conference add new devcie, ip: %s, scanMac: %s, deviceMac: %s!\n",
                        __FUNCTION__, listItem->ip, listItem->mac, fcmsPnpInfo->deviceMac);
                }

                authInfo = NULL;
                fcmsPnpInfo = NULL;
            }
            else
            {
                if(authInfo)
                {
                    uFree(authInfo);
                    authInfo = NULL;
                }
                logError(gFddpLogName, "[%s][%d] malloc error!\n", __FUNCTION__,__LINE__);
            }

            conferenceFddpMsgSend(deviceConferenceList);
            deviceConferenceListSent = TRUE;
        }
        else
        {
            uListUninit(deviceConferenceList);
            deviceConferenceList = NULL;
        }
    }
    if (!deviceListSent && deviceList)
    {
        uListUninit(deviceList);
        deviceList = NULL;
    }

    if (!deviceConferenceListSent && deviceConferenceList)
    {
        uListUninit(deviceConferenceList);
        deviceConferenceList = NULL;
    }
}

fddpServerResponseParam_t *fcmsPnpAuthInfoGet()
{
    fddpServerResponseParam_t *result = NULL;

    result = (fddpServerResponseParam_t *)uMalloc(sizeof(fddpServerResponseParam_t));
    if(NULL != result)
    {
        result->data = fcmsPnpAuthInfoCreate();
        if(NULL != result->data)
        {
            result->dataLen = strlen(result->data);
            result->statusCode = FDDP_STATUS_OK;
        }
        else
        {
            uFree(result);
            result = NULL;
        }
    }
    else
    {
        //do nothing
    }

    return result;
}

fddpServerResponseParam_t *pnpConferenceInfoGet()
{
    fddpServerResponseParam_t *result = NULL;

    result = (fddpServerResponseParam_t *)uMalloc(sizeof(fddpServerResponseParam_t));
    if(NULL != result)
    {
        result->data = conferenceInfoCreate();
        if(NULL != result->data)
        {
            result->dataLen = strlen(result->data);
            result->statusCode = FDDP_STATUS_OK;
        }
        else
        {
            uFree(result);
            result = NULL;
        }
    }
    else
    {
        //do nothing
    }

    return result;
}

fddpServerResponseParam_t *fcmsPnpNotifyHandle(fddpServerRequestParam_t *reqData)
{
    cJSON *root = NULL;
    cJSON *item = NULL;
    pnpMqttBaseInfoChangeInfo_t baseInfo = {0};
    fddpServerResponseParam_t *result = NULL;
    char deviceMac[MAC_LEN_MAX];

    char itemValue[128] = {0};
    int32_t ret = -1;

    root = cJSON_Parse(reqData->data);
    if(!root)
    {
        logError(gFddpLogName, "[%s][%d] data parse error!\n", __FUNCTION__,__LINE__);
        return result;
    }
    logDebug(gFddpLogName, "[%s][%d] src mac = [%s]!\n", __FUNCTION__,__LINE__,reqData->peerMac);


    if (0 == strcmp(PNP_NO_MAC, reqData->peerMac))
    {
        if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_MAC))
        {
            snprintf(reqData->peerMac, sizeof(reqData->peerMac), "%s", item->valuestring);
        }
        else
        {
            logError(gFddpLogName, "[%s][%d] mac error!\n", __FUNCTION__,__LINE__);
        }
    }
    else
    {
        // do nothing
    }
    
    if(NM_NET_TYPE_NONE != fcmsPnpUsedNicMacGet(deviceMac))
    {
        if (0 == strcmp(deviceMac, reqData->peerMac))
        {
            cJSON_Delete(root);
            root = NULL;
            return result;
        }
    }
    else
    {
        cJSON_Delete(root);
        root = NULL;
        return result;
    }
    
    if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_MSG))
    {
        if(0 == strcmp(FCMS_PNP_FDDP_KEY_NAME,item->valuestring))
        {
            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_VALUE_NAME_CHANGE))
            {
                fcmsPnpNameUpdateMsgSend(reqData->peerMac,item->valuestring);
            }
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_BASE_CHANGE,item->valuestring))
        {
            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_IP))
            {
                uStrSafeCopy(baseInfo.ip,sizeof(baseInfo.ip),item->valuestring);
            }

            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_USERNAME))
            {
                uStrSafeCopy(baseInfo.username,sizeof(baseInfo.username),item->valuestring);
            }

            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_DOOR_USERNAME))
            {
                uStrSafeCopy(baseInfo.doorUsername,sizeof(baseInfo.doorUsername),item->valuestring);
            }

            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_DOOR_PASSWORD))
            {
                uStrSafeCopy(baseInfo.doorPassword,sizeof(baseInfo.doorPassword),item->valuestring);
            }

            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_PASSWORD))
            {
                uStrSafeCopy(baseInfo.password,sizeof(baseInfo.password),item->valuestring);
            }

            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_BLUETOOTH_MAC))
            {
                uStrSafeCopy(baseInfo.bluetoothMac,sizeof(baseInfo.bluetoothMac),item->valuestring);
            }
            
            uStrSafeCopy(baseInfo.mac,sizeof(baseInfo.mac),reqData->peerMac);
            fcmsPnpBaseInfoUpdateMsgSend(&baseInfo);
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_PNP_DISABLE,item->valuestring))
        {
            fcmsPnpRecvPnpDisableMsgSend(reqData->peerMac, FCMS_PNP_TYPE);
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_CONFERENCE_DISABLE,item->valuestring))
        {
            fcmsPnpRecvPnpDisableMsgSend(reqData->peerMac, PNP_CONFERENCE_TYPE);
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_KIT_START,item->valuestring))
        {
            if(FALSE == gFdpsRun)
            {
                status_t spawnRet = ERROR;

                spawnRet = taskSpawn(FDPS_START_TASK_NAME, FDPS_START_TASK_PRIORITY, 0, FDPS_START_TASK_STACK_SIZE,
                                     (FUNCPTR)fdpsStartHandle, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
                logDebug(gFddpLogName, "[%s][%d] received kit start, peerMac=%s, spawn ret=%d\n",
                         __FUNCTION__, __LINE__,
                         (NULL == reqData->peerMac) ? "NULL" : reqData->peerMac, spawnRet);
            }
            else
            {
                logWarn(gFddpLogName, "[%s][%d] fdps task already running, ignore kit start from %s\n",
                        __FUNCTION__, __LINE__,
                        (NULL == reqData->peerMac) ? "NULL" : reqData->peerMac);
            }
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_AUTH_GET,item->valuestring))
        {
            result = fcmsPnpAuthInfoGet();
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_CONFERENCE_GET,item->valuestring))
        {
            result = pnpConferenceInfoGet();
        }
        else if(0 == strcmp(FCMS_PNP_FDDP_VALUE_DEVICENAME_SET,item->valuestring))
        {
            if(item = cJSON_GetObjectItem(root,FCMS_PNP_FDDP_KEY_VALUE))
            {
                configItemValueGet(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME, itemValue);
                if (0 == strcmp(item->valuestring, itemValue))
                {
                    // do nothing
                }
                else
                {
                    configItemValueSet(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_NAME, item->valuestring);
                    ret = configApply();
                }
            }
        }
        else
        {
            //do nothing
        }
    }
    else
    {
        logError(gFddpLogName, "[%s][%d] get %s error!\n", __FUNCTION__,__LINE__,FCMS_PNP_FDDP_KEY_MSG);
    }

    cJSON_Delete(root);
    root = NULL;

    return result;
}

void fcmsPnpScanDevice()
{
    bool_t fddpPnpEnable = FALSE;
    bool_t fddpConferenceEnable = FALSE;
    fddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    fddpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);

    if(((FALSE == gFcmsEnable && TRUE == fddpPnpEnable) || (TRUE == fddpConferenceEnable)))
    {
        scanDevice();
    }
    else
    {
        //do nothing
    }
}

status_t fcmsPnpFddpAdapterInit()
{
    fddpCbSet_t fddpCb;
    bool_t fddpPnpEnable = FALSE;
    pnpConferenceFddpConfigCbRegistry_t fddpConferenceCb;

    memset(&fddpCb,0,sizeof(fddpCbSet_t));
    fddpCb.fddpConfigPreModifyCb = fcmsPnpFddpConfigPreHandle;
    fddpCb.fddpConfigPostModifyCb = fcmsPnpFddpConfigPostHandle;
    fddpCb.fddpServerRecvDiscoveryCb = fcmsPnpFddpRecvHandle;
    fddpCb.fddpServerRecvNotifyCb = fcmsPnpNotifyHandle;
    fddpCbSetRegister(&fddpCb);

    memset(&fddpConferenceCb,0,sizeof(pnpConferenceFddpConfigCbRegistry_t));
    fddpConferenceCb.onPnpConferenceFddpConfigPreHandle = pnpConferenceFddpConfigPreHandle;
    fddpConferenceCb.onPnpConferenceFddpConfigPostHandle = pnpConferenceFddpConfigPostHandle;
    fcmsPnpConferenceBindHandleCbRegistry(&fddpConferenceCb);

    gPnpDeviceType = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_TYPE);
    fddpPnpEnable = configItemValueGetInteger(FDDP_CONFIG_MODULE, NULL, FDDP_AUTO_DISCOVER);
    gFddpConferenceEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE);

    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_LOCATION,gLocation,sizeof(gLocation));

    nmGetMacAddress(gMsgIdMac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    fcmsPnpMsgIdListInit();

    if(((FALSE == gFcmsEnable && TRUE == fddpPnpEnable) || (TRUE == gFddpConferenceEnable)))
    {
        scanDevice();
    }
    else
    {
        //do nothing
    }
    return OK;
}

status_t fcmsPnpFddpMoudleUninit()
{
    fcmsPnpMsgIdListUninit();
    return OK;
}