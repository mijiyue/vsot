/**
 * @file fcmsPnpMain.h
 * @brief fcms pnp　主流程处理
 * @author Lyx 2024
 */

#ifndef _FCMS_PNP_FDDP_H
#define _FCMS_PNP_FDDP_H


#include "coreBaseDefs.h"
#include "fddpApi.h"
#include "fcmsPnpDb.h"
#include "fcmsPnpApi.h"
#include "cJSON.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FDDP_DEVICE_LOCATION_LEN        16

/**
 * @brief 传入设备信息和本机设备类型匹配结果
*/
typedef enum
{
    MISMATCH_TYPE = 0,
    FCMS_PNP_TYPE,
    PNP_CONFERENCE_TYPE,

}pnpConferenceMatchResult_e;

/*
* @brief 获取鉴权信息
*/
typedef struct
{
    char username[FCMS_PNP_USERNAME_LEN];
    char password[FCMS_PNP_PASSWORD_LEN];
    char doorUsername[FCMS_PNP_USERNAME_LEN];
    char doorPassword[FCMS_PNP_PASSWORD_LEN];
}fcmsPnpAuthInfo_t;

/**
 * @brief 即插即用结构体
*/
typedef struct
{
    fddpDiscoveryInfo_t *response;
    fcmsPnpAuthInfo_t *authInfo;
    /* 扫描命中的网口 MAC，用于二层单播鉴权等场景 */
    char scanMac[MAC_LEN_MAX];
    /* 设备身份 MAC，仅用于扫描结果去重 */
    char deviceMac[MAC_LEN_MAX];
}fcmsPnpFddpInfo_t;

typedef struct
{
    char mac[PNP_MQTT_BUFFER_SIZE_16];
    char name[PNP_MQTT_BUFFER_SIZE_64];
    char ip[PNP_MQTT_BUFFER_SIZE_16];
    int32_t port;
    char username[PNP_MQTT_BUFFER_SIZE_32];
    char password[PNP_MQTT_BUFFER_SIZE_64];
    char doorUsername[PNP_MQTT_BUFFER_SIZE_32];
    char doorPassword[PNP_MQTT_BUFFER_SIZE_64];
    char bluetoothMac[MAC_LEN_MAX];
}pnpMqttBaseInfoChangeInfo_t;

typedef struct
{
    cJSON *root;
    int32_t recvTimeout;
    char *dstMac;
    char *dstIp;
    ulist_t *responseList;
    ulist_t *responseUdpList;
}fcmsPnpNotify_t;

/**
 * @brief 设置当前处于的模式
 * @param mac 
 * @return OK/ERROR
 */
status_t fcmsPnpCloudEnableSet();

/**
 * @brief 套装名称改变通知局域网设备
 * @param name 改变以后的名称
 * @return OK/ERROR
 */
status_t fcmsPnpNameChangeSend(char *name);

/**
 * @brief 基本信息改变通知局域网设备
 * @param ip 
 * @param username 认证用户名
 * @param password 认证密码
 * @return OK/ERROR
 */
status_t fcmsPnpBaseChangeSend(pnpMqttBaseInfoChangeInfo_t *info);

/**
 * @brief 套装通知请求fdps接口
 * @param mac 目的设备mac，二层发送时使用
 * @param ip 目的设备ip，三层发送时使用
 * @param method 发送方式，支持二层、三层或同时发送
 * @return OK/ERROR
 */
status_t fcmsPnpFdpsStarSend(char *mac, char *ip, fcmsPnpSendMethod_e method);

/**
 * @brief 获取设备类型
 * @return 设备类型
 */
pnpMqttClientDeviceType_e fcmsPnpDeviceTypeGet();

/**
 * @brief fddp适配部分初始化
 * @return OK/ERROR
 */
status_t fcmsPnpFddpAdapterInit();

/**
 * @brief fddp适配部分反初始化
 * @return OK/ERROR
 */
status_t fcmsPnpFddpMoudleUninit();

/**
 * @brief fddp通过mac给其他设备发送名称变更的通知
 * @return OK/ERROR
 */
bool_t conferenceSetOtherDeviceNameHandle(char *mac, char *deviceName, char *ip);

/**
 * @brief 扫描周围设备
 */
void fcmsPnpScanDevice();

void pnpConferenceFddpConfigPostHandle();

void pnpConferenceFddpConfigPreHandle();

#ifdef __cplusplus
}
#endif

#endif
