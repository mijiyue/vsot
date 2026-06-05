/**
 * @file  sysInfoConfig.c
 * @brief system property config module
 * @author Candy 2018-12-03
 */

#include "sysInfoApi.h"
#include "sysInfoStatus.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "nmApi.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <net/if.h>

#define SYSINFO_DESCRIPTION_LEN         64
#define SYSINFO_FDMS_INFO_LEN_DEFAULT   64
#define SYSINFO_FDMS_INFO_LEN_MAX       512
#define SYSINFO_DEVICE_NIC_MAC_LEN_MAX  160
#define SYSINFO_NIC_MAC_ENTRY_SEP       ';'
#define SYSINFO_NIC_MAC_FIELD_SEP       ','

typedef struct 
{
    int32_t supportInputNuns;   /**< 支持输入口的个数*/
    int32_t supportAlarmInputNums;   /**< 支持报警输入口的个数*/
    int32_t supportOutputNums;  /**< 支持输出口的个数*/
    int32_t supportTamper;      /**< 是否支持防拆*/
    int32_t supportVmd;         /**< 是否支持移动侦测*/
    int32_t supportKeyword;    /**< 是否支持关键字检测*/
    int32_t supportBodyInduction;   /**< 是否支人体感应*/
    int32_t supportWiegandOut;      /**< 是否支持韦根输出 1支持独立输出  ；2复用in口做输出*/
    int32_t supportCardReaderNums;  /**< 支持的读卡器的个数*/
    int32_t supportDoorNums;        /**< 支持的门锁的个数*/
    int32_t supportLedNums;         /**< 支持的LED 灯的个数*/
    int32_t supportcameraNums;      /**< 支持的camera 的个数*/
    int32_t wideDynamic;            /**宽动态的模式**/
    int32_t rom;                    /**ROM大小 单位M**/
    int32_t powerType;              /** 输入电源类型**/
    int32_t supportCardNums;
    int32_t supportPasswordNums;
    int32_t supportProfileNums;
    int32_t supportPersonNums;
    int32_t supportQrCodeNums;
    int32_t supportFaceNums;
    int32_t supportRelaylogsNums;
    int32_t supportInputlogsNums;
    int32_t supportTamperlogsNums;
    char *description;
    char *communityName;/**< 设备所在的社区名称*/
    char *floorNumber;  /**< 设备所在的楼栋号*/
    char *roomNumber;   /**< 设备所在的房间号*/
    char *hardVersion; /*硬件版本号*/
    char *deviceMac;   /*设备MAC*/
    char *deviceNicMac; /*各网口MAC列表，格式：eth0,mac;wlan0,mac;*/
    char *productId;   /*PID*/
    char *groupId;   /*GID*/
    int32_t spkType;
    int32_t audioType;
    int32_t supportLineIn;
    int32_t supportLineOut;
    int32_t skipBootTone;
    int32_t vlanSpeed;              /**VLAN Speed**/
    int32_t temperature;
    int32_t idCardModule;           /*支持的身份证模组类型*/
    int32_t supportLowFrequencyCard;
    int32_t otherIpScan;    /*其他Ip扫描 0:关闭，1:华夏智信ice*/
    char *address;      /**< 设备所在的位置*/
    int32_t keyBoardEnable;         /*是否支持键盘 0：不支持 1：支持*/
    int32_t supportFaceRelaylogsNums;
    int32_t mqttLogsNum;            /*mqtt log */
    int32_t decetionDistanceCtiButton;
    int32_t supportSummaryNums;
    int32_t supportFace;
    int32_t supportScreen;
    int32_t supportLcd;
    int32_t supportBlueTooth;
    int32_t supportAiDetectlogsNums;
    int32_t supportKeywordLogsNums;
    char* keywordField;
    int32_t conferenceEnable;
    int32_t supportAvRecordLogsNums;
    int32_t supportAvReord;
}productConfig_t;

STATIC configErrNo_e sysInfoFdmsInfoErrorCheckCB(const char *value);
STATIC configErrNo_e sysInfoConferenceValueCheckCb(const char *value);
STATIC status_t sysInfoDeviceNicMacBuild(char *buf, int32_t bufSize);

STATIC char *sysInfoConfigLogName = "vsot.sysInfo.config";
STATIC bool_t gSysInfoInitialized = FALSE; 

STATIC productConfig_t gSysInfoConfig;
STATIC int32_t gSysInfoConfDateTotalNum = 1;
STATIC configItem_t gPropConfigTable[] = 
{
             /*name                        address                                            type                        length                       level                  error check      dscp          group id  */
{CONFIG_VSOT_SYSINFO_INPUT_NUMS,     (addr_t)&gSysInfoConfig.supportInputNuns,        CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_OUTPUT_NUMS,    (addr_t)&gSysInfoConfig.supportOutputNums,       CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_TAMPER,         (addr_t)&gSysInfoConfig.supportTamper,           CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_VMD,            (addr_t)&gSysInfoConfig.supportVmd,              CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_BODY,           (addr_t)&gSysInfoConfig.supportBodyInduction,    CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_WIEGAND_OUT,    (addr_t)&gSysInfoConfig.supportWiegandOut,       CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_CARDREADER,     (addr_t)&gSysInfoConfig.supportCardReaderNums,   CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_DOOR_NUMS,      (addr_t)&gSysInfoConfig.supportDoorNums,         CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_LED_NUMS,       (addr_t)&gSysInfoConfig.supportLedNums,          CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_CAMERA_NUMS,    (addr_t)&gSysInfoConfig.supportcameraNums,       CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_WIDE_DYNAMIC,   (addr_t)&gSysInfoConfig.wideDynamic,             CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_NORMAL,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_ROM_SIZE,       (addr_t)&gSysInfoConfig.rom,                     CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_NORMAL,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_POWER_TYPE,     (addr_t)&gSysInfoConfig.powerType,               CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_NORMAL,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_DESCRIPTION,    (addr_t)&gSysInfoConfig.description,             CONFIG_ITEM_DATA_STRING,    SYSINFO_DESCRIPTION_LEN,    CONFIG_ITEM_ACCESS_NORMAL,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_COMMUNITY_NAME, (addr_t)&gSysInfoConfig.communityName,           CONFIG_ITEM_DATA_STRING,    SYSINFO_FDMS_INFO_LEN_DEFAULT,  CONFIG_ITEM_ACCESS_NORMAL,        sysInfoFdmsInfoErrorCheckCB,          NULL,          0},
{CONFIG_VSOT_SYSINFO_FLOOR_NUM,      (addr_t)&gSysInfoConfig.floorNumber,             CONFIG_ITEM_DATA_STRING,    SYSINFO_FDMS_INFO_LEN_MAX,  CONFIG_ITEM_ACCESS_NORMAL,            sysInfoFdmsInfoErrorCheckCB,          NULL,          0},
{CONFIG_VSOT_SYSINFO_ROOM_NUM,       (addr_t)&gSysInfoConfig.roomNumber,              CONFIG_ITEM_DATA_STRING,    SYSINFO_FDMS_INFO_LEN_MAX,  CONFIG_ITEM_ACCESS_NORMAL,            sysInfoFdmsInfoErrorCheckCB,          NULL,          0},
{CONFIG_VSOT_SYSINFO_HARD_VERSION,   (addr_t)&gSysInfoConfig.hardVersion,             CONFIG_ITEM_DATA_STRING,    SYSINFO_FDMS_INFO_LEN_DEFAULT,  CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_DEVICE_MAC,     (addr_t)&gSysInfoConfig.deviceMac,               CONFIG_ITEM_DATA_STRING,    MAC_LEN_MAX,                CONFIG_ITEM_ACCESS_NORMAL,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_DEVICE_NIC_MAC, (addr_t)&gSysInfoConfig.deviceNicMac,            CONFIG_ITEM_DATA_STRING,    SYSINFO_DEVICE_NIC_MAC_LEN_MAX, CONFIG_ITEM_ACCESS_NORMAL,     NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_PRODUCT_ID,     (addr_t)&gSysInfoConfig.productId,               CONFIG_ITEM_DATA_STRING,    SYSINFO_FDMS_INFO_LEN_DEFAULT,  CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_GROUP_ID,       (addr_t)&gSysInfoConfig.groupId,                 CONFIG_ITEM_DATA_STRING,    SYSINFO_FDMS_INFO_LEN_DEFAULT,  CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_ADDRESS,        (addr_t)&gSysInfoConfig.address,                 CONFIG_ITEM_DATA_STRING,    SYSINFO_FDMS_INFO_LEN_MAX,  CONFIG_ITEM_ACCESS_NORMAL,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_SPK_TYPE,       (addr_t)&gSysInfoConfig.spkType,                 CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_NORMAL,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_AUDIO_TYPE,     (addr_t)&gSysInfoConfig.audioType,               CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_NORMAL,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_LINE_IN,        (addr_t)&gSysInfoConfig.supportLineIn,           CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_NORMAL,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_LINE_OUT,       (addr_t)&gSysInfoConfig.supportLineOut,          CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_SKIP_BOOTTONE,  (addr_t)&gSysInfoConfig.skipBootTone,            CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_VLAN_SPEED,     (addr_t)&gSysInfoConfig.vlanSpeed,               CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_NORMAL,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_TEMPER_SUPPORT, (addr_t)&gSysInfoConfig.temperature,             CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_NORMAL,            NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_CARD_NUMS,      (addr_t)&gSysInfoConfig.supportCardNums,         CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_PASSWORD_NUMS,  (addr_t)&gSysInfoConfig.supportPasswordNums,     CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_PROFILE_NUMS,   (addr_t)&gSysInfoConfig.supportProfileNums,      CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_FACE_NUMS,      (addr_t)&gSysInfoConfig.supportFaceNums,         CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_PERSON_NUMS,    (addr_t)&gSysInfoConfig.supportPersonNums,       CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_QRCODE_NUMS,    (addr_t)&gSysInfoConfig.supportQrCodeNums,       CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_SUMMARY_NUMS,    (addr_t)&gSysInfoConfig.supportSummaryNums,       CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_RELAY_LOGS_NUMS,(addr_t)&gSysInfoConfig.supportRelaylogsNums,    CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_INPUT_LOGS_NUMS,(addr_t)&gSysInfoConfig.supportInputlogsNums,    CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_TAMPER_LOGS_NUMS,(addr_t)&gSysInfoConfig.supportTamperlogsNums,  CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_ID_CARD_MODULE, (addr_t)&gSysInfoConfig.idCardModule,            CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_LOW_FREQUENCY_SUPPORT, (addr_t)&gSysInfoConfig.supportLowFrequencyCard, CONFIG_ITEM_DATA_INT32,        8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_IP_SCANNER,     (addr_t)&gSysInfoConfig.otherIpScan,             CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_KEYBOARD_ENABLE,(addr_t)&gSysInfoConfig.keyBoardEnable,          CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_NOT_EXPORT,        NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_INPUT_ALARM_NUMS,     (addr_t)&gSysInfoConfig.supportAlarmInputNums,        CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_FACE_RELAY_LOGS_NUMS, (addr_t)&gSysInfoConfig.supportFaceRelaylogsNums,        CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_MQTT_LOGS_NUMS, (addr_t)&gSysInfoConfig.mqttLogsNum,             CONFIG_ITEM_DATA_INT32,               8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_DETECTION_DISTANCE,   (addr_t)&gSysInfoConfig.decetionDistanceCtiButton,		CONFIG_ITEM_DATA_INT32, 			  8,			  CONFIG_ITEM_ACCESS_NORMAL,		    NULL,		   NULL,		  0},
{CONFIG_VSOT_SYSINFO_FACE,             (addr_t)&gSysInfoConfig.supportFace,		       CONFIG_ITEM_DATA_INT32, 			    8,			    CONFIG_ITEM_ACCESS_ONLY_IMPORT,		   NULL,		  NULL,		    0},
{CONFIG_VSOT_SYSINFO_SCREEN,           (addr_t)&gSysInfoConfig.supportScreen,		   CONFIG_ITEM_DATA_INT32, 			    8,			    CONFIG_ITEM_ACCESS_ONLY_IMPORT,		   NULL,		  NULL,		    0},
{CONFIG_VSOT_SYSINFO_LCD,              (addr_t)&gSysInfoConfig.supportLcd,             CONFIG_ITEM_DATA_INT32,              8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_BLUETOOTH,        (addr_t)&gSysInfoConfig.supportBlueTooth,       CONFIG_ITEM_DATA_INT32,              8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,        NULL,          NULL,         0},
{CONFIG_VSOT_SYSINFO_AI_DETECT_LOGS_NUMS, (addr_t)&gSysInfoConfig.supportAiDetectlogsNums,        CONFIG_ITEM_DATA_INT32,   8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_KEYWORD_SUPPORT,  (addr_t)&gSysInfoConfig.supportKeyword,         CONFIG_ITEM_DATA_INT32,              8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,        NULL,          NULL,         0},
{CONFIG_VSOT_SYSINFO_KEYWORD_LOGS_NUMS,(addr_t)&gSysInfoConfig.supportKeywordLogsNums, CONFIG_ITEM_DATA_INT32,              8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,        NULL,          NULL,         0},
{CONFIG_VSOT_SYSINFO_KEYWORD_FIELD,    (addr_t)&gSysInfoConfig.keywordField,           CONFIG_ITEM_DATA_STRING,   SYSINFO_FDMS_INFO_LEN_MAX,    CONFIG_ITEM_ACCESS_ONLY_IMPORT,    NULL,          NULL,         0},
{CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE,     (addr_t)&gSysInfoConfig.conferenceEnable,		      CONFIG_ITEM_DATA_INT32, 			    8,			    CONFIG_ITEM_ACCESS_NORMAL,		       sysInfoConferenceValueCheckCb,		  NULL,		    0},
{CONFIG_VSOT_SYSINFO_AV_RECORD_LOGS_NUMS,(addr_t)&gSysInfoConfig.supportAvRecordLogsNums, CONFIG_ITEM_DATA_INT32,              8,           CONFIG_ITEM_ACCESS_ONLY_IMPORT,        NULL,          NULL,         0},
{CONFIG_VSOT_SYSINFO_AVRECORD,        (addr_t)&gSysInfoConfig.supportAvReord,          CONFIG_ITEM_DATA_INT32,              8,              CONFIG_ITEM_ACCESS_ONLY_IMPORT,        NULL,          NULL,         0},
};

#define SYSINFO_CONFIG_ITEM_NUM  (sizeof(gPropConfigTable) / sizeof(configItem_t))

STATIC pnpConferenceFddpConfigCbRegistry_t gfcmsPnpConferenceBindHandle = { .onPnpConferenceFddpConfigPreHandle = NULL,
                                                                        .onPnpConferenceFddpConfigPostHandle = NULL,
                                                                        };

status_t fcmsPnpConferenceBindHandleCbRegistry(pnpConferenceFddpConfigCbRegistry_t *infoHandle)
{
    if(NULL == infoHandle)
    {
        vSotError(sysInfoConfigLogName, "Registry fail!\n");
        return ERROR;
    }
    memcpy(&gfcmsPnpConferenceBindHandle,infoHandle,sizeof(pnpConferenceFddpConfigCbRegistry_t));
    return OK;
}

/**
 * @brief 将单个网口信息追加到网口MAC列表缓冲区
 */
STATIC status_t sysInfoNicMacEntryAppend(char *buf, int32_t bufSize, int32_t *offset, nmNetType_e netType)
{
    char ifName[NM_NET_INTERFACE_LEN] = {0};
    char macAddr[MAC_LEN_MAX] = {0};
    int32_t entryLen = 0;

    if (NULL == buf || NULL == offset || bufSize <= 0)
    {
        return ERROR;
    }

    nmNicFullNameGet(netType, ifName, sizeof(ifName));
    if (0 == ifName[0] || 0 == if_nametoindex(ifName))
    {
        return OK;
    }

    if (OK != nmGetNetMacAddress(netType, macAddr, NM_MAC_ADDR_CHAR_WITHOUT_COLON) || 0 == macAddr[0])
    {
        return OK;
    }

    entryLen = snprintf(buf + *offset, bufSize - *offset, "%s%c%s%c",
                        ifName, SYSINFO_NIC_MAC_FIELD_SEP, macAddr, SYSINFO_NIC_MAC_ENTRY_SEP);
    if (entryLen <= 0 || (*offset + entryLen) >= bufSize)
    {
        return ERROR;
    }

    *offset += entryLen;
    return OK;
}

/**
 * @brief 构建本设备所有存在网口的 MAC 列表
 * @param buf 输出缓冲区
 * @param bufSize 缓冲区大小
 * @return OK/ERROR
 */
STATIC status_t sysInfoDeviceNicMacBuild(char *buf, int32_t bufSize)
{
    int32_t offset = 0;

    if (NULL == buf || bufSize <= 0)
    {
        return ERROR;
    }

    buf[0] = '\0';

    if (OK != sysInfoNicMacEntryAppend(buf, bufSize, &offset, NM_NET_TYPE_ETHERNET))
    {
        return ERROR;
    }

#ifdef __DUAL_ETHERNET_SUPPORT__
    if (OK != sysInfoNicMacEntryAppend(buf, bufSize, &offset, NM_NET_TYPE_ETHERNET_1))
    {
        return ERROR;
    }
#endif

    if (OK != sysInfoNicMacEntryAppend(buf, bufSize, &offset, NM_NET_TYPE_WIFI))
    {
        return ERROR;
    }

    vSotInfo(sysInfoConfigLogName, "device nic mac list: %s\n", buf);
    return OK;
}

STATIC void sysInfoConfigInitByDefault(int32_t groupId)
{
    char macAddr[MAC_LEN_MAX] = {0};
    char nicMacList[SYSINFO_DEVICE_NIC_MAC_LEN_MAX] = {0};

    memset(&gSysInfoConfig, 0, sizeof(productConfig_t));
	
    gSysInfoConfig.supportInputNuns = 1;
    gSysInfoConfig.supportOutputNums = 1;
    gSysInfoConfig.supportTamper = 1;
    gSysInfoConfig.supportCardReaderNums = 1;
    gSysInfoConfig.supportDoorNums = 1;
    gSysInfoConfig.supportLedNums = 1;
    gSysInfoConfig.supportcameraNums = 0;
    gSysInfoConfig.supportFace = 0;
    gSysInfoConfig.supportScreen = 0;
    gSysInfoConfig.supportLcd = 0;
    gSysInfoConfig.wideDynamic = 0;
    gSysInfoConfig.rom = 16;
    gSysInfoConfig.powerType = 0;
    gSysInfoConfig.supportLineIn = 1;
    gSysInfoConfig.supportLineOut = 0;
    gSysInfoConfig.skipBootTone = -1;
    gSysInfoConfig.vlanSpeed = 100;
    gSysInfoConfig.supportCardNums = 10000;
    gSysInfoConfig.supportPasswordNums = 10000;
    gSysInfoConfig.supportProfileNums = 100;
    gSysInfoConfig.supportFaceNums = 10000;
    gSysInfoConfig.supportPersonNums = 10000;
    gSysInfoConfig.supportQrCodeNums = 10000;
    gSysInfoConfig.supportSummaryNums = 10000;
    gSysInfoConfig.supportRelaylogsNums = 200000;
    gSysInfoConfig.supportInputlogsNums = 10000;
    gSysInfoConfig.supportTamperlogsNums = 100;
    gSysInfoConfig.idCardModule = 0;
    gSysInfoConfig.supportLowFrequencyCard = 0;
    gSysInfoConfig.keyBoardEnable = 0;
    gSysInfoConfig.supportFaceRelaylogsNums = 200000;
    gSysInfoConfig.mqttLogsNum = 100;
    gSysInfoConfig.decetionDistanceCtiButton = 0;
    gSysInfoConfig.supportBlueTooth = 0;
    gSysInfoConfig.supportAiDetectlogsNums = 10000;
    gSysInfoConfig.supportKeyword = 0;
    gSysInfoConfig.supportKeywordLogsNums = 10000;
    gSysInfoConfig.conferenceEnable = 0;
    gSysInfoConfig.supportAvRecordLogsNums = 1000;
    gSysInfoConfig.supportAvReord = 0;

    gSysInfoConfig.hardVersion = uStrGetCopy("V1.0");
    nmGetMacAddress(macAddr, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    gSysInfoConfig.deviceMac = uStrGetCopy(macAddr);
    if (OK == sysInfoDeviceNicMacBuild(nicMacList, sizeof(nicMacList)))
    {
        gSysInfoConfig.deviceNicMac = uStrGetCopy(nicMacList);
    }
    gSysInfoConfig.keywordField = uStrGetCopy("报警,救命,着火,别打我,打架,打人,抢劫");
}

STATIC addr_t sysInfoConfigTableCopyCb(int32_t groupId, int32_t index)
{
    productConfig_t *dataTable;

    dataTable = (productConfig_t *)uMalloc(sizeof(productConfig_t));
    if (dataTable)
    {
        *dataTable = gSysInfoConfig;
        dataTable->description = uStrGetCopy(gSysInfoConfig.description);
        dataTable->communityName = uStrGetCopy(gSysInfoConfig.communityName);
        dataTable->floorNumber = uStrGetCopy(gSysInfoConfig.floorNumber);
        dataTable->roomNumber = uStrGetCopy(gSysInfoConfig.roomNumber);
        dataTable->hardVersion = uStrGetCopy(gSysInfoConfig.hardVersion);
        dataTable->deviceMac = uStrGetCopy(gSysInfoConfig.deviceMac);
        dataTable->deviceNicMac = uStrGetCopy(gSysInfoConfig.deviceNicMac);
        dataTable->productId = uStrGetCopy(gSysInfoConfig.productId);
        dataTable->address = uStrGetCopy(gSysInfoConfig.address);
        dataTable->groupId = uStrGetCopy(gSysInfoConfig.groupId);
        dataTable->keywordField = uStrGetCopy(gSysInfoConfig.keywordField);
    }

    return (addr_t)dataTable;
}

STATIC void sysInfoConfigTableDestroyCb(addr_t dataTable)
{
    productConfig_t *tmp;

    tmp = (productConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->description);
        uFree(tmp->communityName);
        uFree(tmp->floorNumber);
        uFree(tmp->roomNumber);
        uFree(tmp->hardVersion);
        uFree(tmp->deviceMac);
        uFree(tmp->deviceNicMac);
        uFree(tmp->productId);
        uFree(tmp->address);
        uFree(tmp->groupId);
        uFree(tmp->keywordField);
        uFree(tmp);
    }
    
}

STATIC status_t sysInfoConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    if (gfcmsPnpConferenceBindHandle.onPnpConferenceFddpConfigPreHandle)
    {
        gfcmsPnpConferenceBindHandle.onPnpConferenceFddpConfigPreHandle();
    }
    else
    {
        vSotWarn(sysInfoConfigLogName, "Config pre-operation callback not registered!\n");
    }
    
    return OK;
}

STATIC status_t sysInfoConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (gfcmsPnpConferenceBindHandle.onPnpConferenceFddpConfigPostHandle)
    {
        gfcmsPnpConferenceBindHandle.onPnpConferenceFddpConfigPostHandle();
    }
    else
    {
        vSotWarn(sysInfoConfigLogName, "Config post-operation callback not registered!\n");
    }
    
    return OK;
}

STATIC configGroup_t sysInfoConfigGroupTable[] =
{
    {0, FALSE,
    NULL,
    (configGroupPreModifyCb)sysInfoConfigGroupPreModifyCb,
    (configGroupPostModifyCb)sysInfoConfigGroupPostModifyCb,
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

status_t sysInfoConfigInit()
{
    moduleConfigRegistry_t propRegistry;
    moduleAliasInfo_t moduleAlias;
    char configName[CONFIG_ITEM_NAME_LEN_MAX] = {0};
    char macAddr[MAC_LEN_MAX] = {0};
    char nicMacList[SYSINFO_DEVICE_NIC_MAC_LEN_MAX] = {0};

    memset(&propRegistry, 0, sizeof(moduleConfigRegistry_t));
    
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_MODULE_SYSINFO);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", VSOT_SYSINFO_MODULE_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(propRegistry.moduleName, sizeof(propRegistry.moduleName), CONFIG_VSOT_MODULE_SYSINFO);
    uStrSafeCopy(propRegistry.subModuleName, sizeof(propRegistry.subModuleName), "");
    uStrSafeCopy(propRegistry.prefix, sizeof(propRegistry.prefix), "");
    
    propRegistry.dataTable = (addr_t)&gSysInfoConfig;
    propRegistry.dataTableSize = sizeof(productConfig_t);
    propRegistry.dataTableTotal = &gSysInfoConfDateTotalNum;
    
    propRegistry.itemTable = gPropConfigTable;
    propRegistry.itemTotal = SYSINFO_CONFIG_ITEM_NUM;
    
    propRegistry.groupTable = sysInfoConfigGroupTable;
    propRegistry.groupTotal = sizeof(sysInfoConfigGroupTable)/sizeof(configGroup_t);;
    
    propRegistry.initState = MODULE_CONFIG_INIT_NONE;
    propRegistry.initByDefault = sysInfoConfigInitByDefault;
    propRegistry.dataTableCopyCb = sysInfoConfigTableCopyCb;
    propRegistry.dataTableDestoryCb = sysInfoConfigTableDestroyCb;

    if (moduleConfigRegister(&propRegistry) != OK)
    {
        vSotInfo(sysInfoConfigLogName, "sysInfo config register error!\n");
        return ERROR;
    }

    nmGetMacAddress(macAddr, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    if (NULL == gSysInfoConfig.deviceMac || 0 != strcmp(gSysInfoConfig.deviceMac, macAddr))
    {
        configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DEVICE_MAC, macAddr);
        configApply();
    }

    if (OK == sysInfoDeviceNicMacBuild(nicMacList, sizeof(nicMacList)))
    {
        if (NULL == gSysInfoConfig.deviceNicMac || 0 != strcmp(gSysInfoConfig.deviceNicMac, nicMacList))
        {
            vSotInfo(sysInfoConfigLogName, "device nic mac updated: %s -> %s\n",
                     gSysInfoConfig.deviceNicMac ? gSysInfoConfig.deviceNicMac : "", nicMacList);
            configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DEVICE_NIC_MAC, nicMacList);
            configApply();
        }
    }

    if (gSysInfoConfig.skipBootTone != -1)
    {
        snprintf(configName, sizeof(configName), "P1 %s", CONFIG_CFM_BOOT_UP_TONE);
        if (gSysInfoConfig.skipBootTone == 0)
        {
            configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, configName, "1");  
        }
        else if(gSysInfoConfig.skipBootTone == 1)
        {
            configItemValueSet(CONFIG_CFM_MODULE, CONFIG_CFM_PORT_MODULE, configName, "0");  
        }
        configItemValueSet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SKIP_BOOTTONE, "-1");
        configApply(); /* 这里不能用 configApplySave 因为可能其他模块配置还没有注册 save 会丢失配置*/
    }
    
    return OK;
}

STATIC status_t sysInfoConfigUninit()
{
    return moduleConfigUnregister(CONFIG_VSOT_MODULE_SYSINFO, "");
}

STATIC configErrNo_e sysInfoFdmsInfoErrorCheckCB(const char *value)
{
    if (strlen(value) >= SYSINFO_FDMS_INFO_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e sysInfoConferenceValueCheckCb(const char *value)
{
    if(0 == atoi(value) || 1 == atoi(value))
    {
        return CONF_OK;
    }
    return CONF_EVAL_ILLEGAL;
}

/**
 * @brief 获取系统支持的输入口的个数
 * @param void
 * @return 返回支持的输入口的个数
 */
int32_t sysInfoGetInputNums()
{
    return gSysInfoConfig.supportInputNuns;
}

/**
 * @brief 获取系统支持的报警输入口的个数
 * @param void
 * @return 返回支持的输入口的个数
 */
int32_t sysInfoGetAlarmInputNums()
{
    return gSysInfoConfig.supportAlarmInputNums;
}

/**
 * @brief 获取系统支持的摄像头的个数
 * @param void
 * @return 返回支持的摄像头的个数
 */
int32_t sysInfoGetCameraNums()
{
    return gSysInfoConfig.supportcameraNums;
}

/**
 * @brief 获取产品支持的输出口的个数
 * @param void
 * @return 返回产品支持的输出口的个数
 */
int32_t sysInfoGetOutputNums()
{
    return gSysInfoConfig.supportOutputNums;
}

/**
 * @brief 判断是否支持防拆
 * @param void
 * @return 返回0不支持防拆，1支持防拆
 */
int32_t sysInfoGetTamperNums()
{
    return gSysInfoConfig.supportTamper;
}

/**
 * @brief 获取支持的读卡器的个数
 * @param void
 * @return 返回读卡器的个数
 */
int32_t sysInfoGetCardReaderNums()
{
    return gSysInfoConfig.supportCardReaderNums;
}

/**
 * @brief 判断是否支持蓝牙
 * @param void
 * @return 返回0不支持蓝牙，1支持蓝牙
 */
bool_t sysInfoGetBlueToothSupport()
{
    return gSysInfoConfig.supportBlueTooth;
}

/**
 * @brief 获取支持的LED的个数
 * @param void
 * @return 返回LED的个数
 */
int32_t sysInfoGetLedNums()
{
    return gSysInfoConfig.supportLedNums;
}

/**
 * @brief 获取支持的门锁的个数
 * @param void
 * @return 返回支持的门锁的个数
 */
int32_t sysInfoGetDoorNums()
{
    return gSysInfoConfig.supportDoorNums;
}

/**
 * @brief 获取设备所在的位置信息
 * @param buf 保存获取到的信息的buf
 * @param size buf的大小
 * @return OK/ERROR
 */
status_t sysInfoGetAddress(char *buf, int32_t size)
{
    if (NULL==buf || size<=0)
    {
        return ERROR;
    }

    uStrSafeCopy(buf, size, (NULL!=gSysInfoConfig.address) ? gSysInfoConfig.address : "");

    return OK;
}

/**
 * @brief 获取设备所在的社区名称
 * @param buf 保存获取到的信息的buf
 * @param size buf的大小
 * @return OK/ERROR
 */
status_t sysInfoGetCommunityName(char *buf, int32_t size)
{
    if (NULL==buf || size<=0)
    {
        return ERROR;
    }

    uStrSafeCopy(buf, size, (NULL!=gSysInfoConfig.communityName) ? gSysInfoConfig.communityName : "");

    return OK;
}

/**
 * @brief 获取设备所在的楼栋号
 * @param buf 保存获取到的信息的buf
 * @param size buf的大小
 * @return OK/ERROR
 */
status_t sysInfoGetFloorNumber(char *buf, int32_t size)
{
    if (NULL==buf || size<=0)
    {
        return ERROR;
    }

    uStrSafeCopy(buf, size, (NULL!=gSysInfoConfig.floorNumber) ? gSysInfoConfig.floorNumber : "");

    return OK;
}

/**
 * @brief 获取设备所在的房间号
 * @param buf 保存获取到的信息的buf
 * @param size buf的大小
 * @return OK/ERROR
 */
status_t sysInfoGetRoomNumber(char *buf, int32_t size)
{
    if (NULL==buf || size<=0)
    {
        return ERROR;
    }

    uStrSafeCopy(buf, size, (NULL!=gSysInfoConfig.roomNumber) ? gSysInfoConfig.roomNumber : "");

    return OK;
}

int32_t sysInfoGetWiegandOutSupport()
{
    return gSysInfoConfig.supportWiegandOut;
}

int32_t sysInfoLowFrequencyCardSupport()
{
    return gSysInfoConfig.supportLowFrequencyCard;
}


/**
 * @brief 获取其他扫描工具
 * @return 扫描方式索引
 */
int32_t sysInfoGetOtherIpScan()
{
    return gSysInfoConfig.otherIpScan;
}

/**
 * @brief 获取距离检测按键
 * @return  开启/关闭
 */
int32_t sysInfoGetDectionDistanceCtiButton()
{
    return gSysInfoConfig.decetionDistanceCtiButton;
}

/**
 * @brief 获取是否支持人脸
 * @return  支持/不支持
 */
int32_t sysInfoGetFaceSupport()
{
    return gSysInfoConfig.supportFace;
}

/**
 * @brief sysInfo模块初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoModuleInit()
{
    if (TRUE == gSysInfoInitialized)
    {
        vSotInfo(sysInfoConfigLogName, "sysInfo already init!\n");
        return OK;
    }

    sysInfoConfigInit();
    sysInfoStatusInit();
    gSysInfoInitialized = TRUE;
    
    vSotDebug(sysInfoConfigLogName, "sysInfo init finished!\n");
    
    return OK;
}

/**
 * @brief sysInfo模块取消初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoModuleUnInit()
{
    if (FALSE == gSysInfoInitialized)
    {
        vSotInfo(sysInfoConfigLogName, "sysInfo already Uninit!\n");
        return OK;
    }

    sysInfoConfigUninit();
    gSysInfoInitialized = FALSE;
    
    vSotDebug(sysInfoConfigLogName, "sysInfo Uninit finished!\n");
    
    return OK;
}


