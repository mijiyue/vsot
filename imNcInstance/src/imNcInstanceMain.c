/**
 * @file imNcInstanceMain.c
 * @brief vSot的imNcInstance模块，提供初始化函数
 * @author Shawn 2019-04-28
 */

#include "imNcInstanceApi.h"
#include "sysInfoApi.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include "ncApi.h"
#include "nmApi.h"
#include "propApi.h"
#include "pfmLine.h"
#include "pmProtocol.h"
#include "configApi.h"
#include "configItemDefine.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define IM_NC_FDMS_INFO_LEN_MAX 64
#define IM_NC_IP_LEN_MAX        32
#define IM_NC_MAC_LEN_MAX       32

STATIC char *imNcInstanceLogName = "vsot.imNcInstance.main";

STATIC void imNcRpcGetDeviceInfo(char *buf, int32_t size)
{
    int32_t len = 0;
    int32_t i = 0;
    int32_t regCode = 0;
    int32_t lineNum = 0;
    char strMac[IM_NC_IP_LEN_MAX];
    char strIp[IM_NC_MAC_LEN_MAX];
    char softVer[VERSION_LEN_MAX];
    char vendor[VENDOR_LEN_MAX];
    char displayName[VSOT_VALUE_MAX_LEN];
    char number[E164_LEN_MAX];
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    char itemValue[VSOT_VALUE_MAX_LEN];
    char communityName[IM_NC_FDMS_INFO_LEN_MAX];
    char floorNumber[IM_NC_FDMS_INFO_LEN_MAX];
    char roomNumber[IM_NC_FDMS_INFO_LEN_MAX];
    struct in_addr addr;

    if (NULL==buf || 0>=size)
    {
        vSotInfo(imNcInstanceLogName, "param error!\n");
        return;
    }
    
    memset(strMac, 0, sizeof(strMac));
    memset(strIp, 0, sizeof(strIp));
    memset(softVer, 0, sizeof(softVer));
    memset(vendor, 0, sizeof(vendor));
    memset(communityName, 0, sizeof(communityName));
    memset(floorNumber, 0, sizeof(floorNumber));
    memset(roomNumber, 0, sizeof(roomNumber));
    memset(&addr, 0, sizeof(struct in_addr));

    nmGetMacAddress(strMac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    addr.s_addr = nmGetActiveIp(NULL);
    inet_ntoa_b(addr, strIp);

    snprintf(softVer, sizeof(softVer), "%s", propGetSoftwareVersion());
    snprintf(vendor, sizeof(vendor), "%s", propGetDeviceVendor());

    len = snprintf(buf, size, "mac=%s&ip=%s&version=%s&vendor=%s", strMac, strIp, softVer, vendor);

    lineNum = pfmGetProtocolInstanceNum(pfmGetSipProtocolVal(), PFM_PROTO_LINE);
    if (lineNum > 2)
    {
        lineNum = 2;
    }

    for (i = 0; i < lineNum; i++)
    {
        memset(itemName, 0, sizeof(itemName));
        memset(displayName, 0, sizeof(displayName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, i + 1, SIP_DISPLAY_NAME);
        configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, displayName, sizeof(displayName));

        len += snprintf(buf + len, size - len, "&displayname%d=%s", i + 1, displayName);
    }

    for (i = 0; i < lineNum; i++)
    {
        memset(itemName, 0, sizeof(itemName));
        memset(number, 0, sizeof(number));
        snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, i + 1, SIP_PHONE_NUMBER);
        configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, number, sizeof(number));

        len += snprintf(buf + len, size - len, "&number%d=%s", i + 1, number);
    }

    for (i = 0; i < lineNum; i++)
    {
        regCode = 0;
        
        pmGetRegisterStatebyProtocol(SIP_PROTOCOL, i + 1, NULL, &regCode);
        len += snprintf(buf + len, size - len, "&srv%dreg=%d", i + 1, regCode);
    }

    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_COMMUNITY_NAME, communityName, sizeof(communityName));
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_FLOOR_NUM, floorNumber, sizeof(floorNumber));
    configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_ROOM_NUM, roomNumber, sizeof(roomNumber));
    
    snprintf(buf + len, size - len, "&positionA=%s&positionB=%s&positionC=%s", communityName, floorNumber, roomNumber);
}

STATIC status_t imRpcUploadEgsCard(char *url, char *username, char *password)
{
    return egsCardUploadByUrl(url, username, password);
}

STATIC status_t imRpcUploadEgsPwd(char *url, char *username, char *password)
{
    return egsPwdUploadByUrl(url, username, password);
}

STATIC status_t imRpcUploadEgsFace(char *url, char *username, char *password)
{
    return egsFaceUploadByUrl(url, username, password);
}

STATIC status_t imRpcUploadEgsProfile(char *url, char *username, char *password)
{
    return egsProfileUploadByUrl(url, username, password);
}

STATIC status_t imRpcUploadEgsRelayLog(char *url, char *username, char *password)
{
    return relayLogUploadByUrl(url, username, password, 0);
}

STATIC status_t imRpcUploadEgsPassingRecord(char *url, char *username, char *password)
{
    return relayLogUploadByUrl(url, username, password, 1);
}

STATIC status_t imRpcUploadEgsStrangerRecord(char *url, char *username, char *password)
{
    return relayLogUploadByUrl(url, username, password, 2);
}

status_t imNcInstanceInit()
{
    int32_t doorNum;
    
    ncRegisterExecElement("rpc.sys.getDeviceInfo", "void rpcGetDeviceInfo(char *buf, int32_t size)", (ncExecFuncPtr)imNcRpcGetDeviceInfo);
    doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    if (doorNum > 0)
    {
        ncRegisterExecElement("rpc.sys.uploadEgsCard", "status_t imRpcUploadEgsCard(char *url, char *username, char *password)", imRpcUploadEgsCard);
        ncRegisterExecElement("rpc.sys.uploadEgsPassword", "status_t imRpcUploadEgsPwd(char *url, char *username, char *password)", imRpcUploadEgsPwd);
        ncRegisterExecElement("rpc.sys.uploadEgsFaceImage", "status_t imRpcUploadEgsFace(char *url, char *username, char *password)", imRpcUploadEgsFace);
        ncRegisterExecElement("rpc.sys.uploadEgsTimeProfile", "status_t imRpcUploadEgsProfile(char *url, char *username, char *password)", imRpcUploadEgsProfile);
    }
    ncRegisterExecElement("rpc.sys.uploadDoorPhoneLog", "status_t imRpcUploadEgsRelayLog(char *url, char *username, char *password)", imRpcUploadEgsRelayLog);
    ncRegisterExecElement("rpc.sys.uploadEgsPassingRecord", "status_t imRpcUploadEgsPassingRecord(char *url, char *username, char *password)", imRpcUploadEgsPassingRecord);
    ncRegisterExecElement("rpc.sys.uploadEgsStrangerRecord", "status_t imRpcUploadEgsStrangerRecord(char *url, char *username, char *password)", imRpcUploadEgsStrangerRecord);
    
    vSotDebug(imNcInstanceLogName, "imNcInstance init finished!\n");

    return OK;
}

status_t imNcInstanceUninit()
{    
    return OK;
}

#if 0
void ncUpload(int key)
{
    printf("->>> %s start\n", __FUNCTION__);
    if (key == 1)
    {
        ncExecute("rpc.sys.uploadDoorPhoneLog(%s, %s, %s)", "ftp://172.16.12.29/upload/relayLogs.csv", "11", "11");
    }
    printf("->>> %s stop\n", __FUNCTION__);
}


void ncUploadTest(int32_t key     )
{
    uAsyncCall(ncUpload, key);
}
#endif
