/**
 * @file fcmsPnpMain.h
 * @brief fcms pnp　主流程处理
 * @author Lyx 2024
 */

#ifndef _FCMS_PNP_FDDP_H
#define _FCMS_PNP_FDDP_H


#include "coreBaseDefs.h"
#include "fddpApi.h"
#include "mqttFanvil.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FDDP_DEVICE_LOCATION_LEN        16

/**
 * @brief 即插即用结构体
*/
typedef struct
{
    fddpDiscoveryInfo_t *response;
    fddpClientGetAdminAccountResponse_t *auth;
}fcmsPnpFddpInfo_t;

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
status_t fcmsPnpBaseChangeSend(char *ip,char *username,char *password);

/**
 * @brief 套装通知请求fdps接口
 * @param mac 
 * @return OK/ERROR
 */
status_t fcmsPnpFdpsStarSend(char *mac);

/**
 * @brief 获取设备类型
 * @return 设备类型
 */
mqttClientDeviceType_e fcmsPnpDeviceTypeGet();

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

#ifdef __cplusplus
}
#endif

#endif
