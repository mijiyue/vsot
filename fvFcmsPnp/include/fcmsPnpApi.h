/**
 * @file fcmsPnpApi.h
 * @brief fcms pnp模块API
 * @author Lyx 2024
 */

#ifndef _FCMS_PNP_API_H
#define _FCMS_PNP_API_H


#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif
//存储位置格式："groupCall:xxx;contacts:xxx;dssCall:xxx;rtsp:xxxx;door:xxx,xxx;"xxx为index
#define FCMS_PNP_LOCALTION_GROUP_CALL       "groupCall:"
#define FCMS_PNP_LOCALTION_CONTACTS         "contacts:"
#define FCMS_PNP_LOCALTION_DSS_CALL         "dssCall:"
#define FCMS_PNP_LOCALTION_RTSP             "rtsp:"
#define FCMS_PNP_LOCALTION_DOOR             "door:"
#define FCMS_PNP_LOCALTION_ACCESS           "access:"
#define FCMS_PNP_LOCALTION_LIFT             "lift:"
#define FCMS_PNP_LOCALTION_CONFERENCE       "Conference:"

#define FCMS_PNP_BIND_INFO_LEN              128
#define FCMS_PNP_BIND_LOCATION_LEN          64
#define FCMS_PNP_BIND_NAME_LEN              64

/**
 * @brief 数据操作
*/
typedef enum
{
    FCMS_PNP_SET = 0,
    FCMS_PNP_DEL,
    FCMS_PNP_MODIFY,
}fcmsPnpAction_e;

/**
 * @brief 设备类型
*/
typedef enum
{
    PNP_DEVICE_CLIENT_INDOORS = 1,
    PNP_DEVICE_CLIENT_DOOR_PHONE,
    //暂定话机 = 3
    PNP_PNP_DEVICE_CLIENT_APP = 4,
    PNP_PNP_DEVICE_CLIENT_MANAGEMENT_MACHINE = 5,
    PNP_PNP_DEVICE_CLIENT_H501X = 100,
}pnpMqttClientDeviceType_e;

typedef enum
{
    PNP_PNP_APP_CLIEN_NORMAL_USER = 1,
    PNP_PNP_APP_CLIEN_PROPERTY_MANAGER = 2,
}pnpMqttClientAppType_e;

/**
 * @brief 数据绑定结构体
*/
typedef struct
{
    char newInfo[FCMS_PNP_BIND_INFO_LEN];
    char oldInfo[FCMS_PNP_BIND_INFO_LEN];
    char newName[FCMS_PNP_BIND_NAME_LEN];
    char oldName[FCMS_PNP_BIND_NAME_LEN];
    char location[FCMS_PNP_BIND_LOCATION_LEN];
    pnpMqttClientDeviceType_e deviceType;
    pnpMqttClientAppType_e appType;
}fcmsPnpBindInfo_t;

typedef status_t (*fcmsPnpContactHandleCb)(fcmsPnpAction_e action,fcmsPnpBindInfo_t *info);
typedef status_t (*fcmsPnpRtspHandleCb)(fcmsPnpAction_e action,fcmsPnpBindInfo_t *info);
typedef status_t (*fcmsPnpOpenDoorHandleCb)(fcmsPnpAction_e action,fcmsPnpBindInfo_t *info);
typedef status_t (*fcmsPnpConferenceHandleCb)(fcmsPnpAction_e action,fcmsPnpBindInfo_t *info);
typedef status_t (*fcmsPnpDssCallHandleCb)(fcmsPnpAction_e action,fcmsPnpBindInfo_t *info);
typedef status_t (*fcmsPnpSupportCheckCb)(pnpMqttClientDeviceType_e deviceType);
typedef status_t (*fcmsPnpConferenceSupportCheckCb)(pnpMqttClientDeviceType_e deviceType);


/**
 * @brief 服务器下发的数据处理回调结构体
 */
typedef struct
{
    fcmsPnpContactHandleCb onFcmsPnpContactHandleCb;
    fcmsPnpRtspHandleCb onFcmsPnpRtspHandleCb;
    fcmsPnpOpenDoorHandleCb onFcmsPnpOpenDoorHandleCb;
    fcmsPnpConferenceHandleCb onFcmsPnpConferenceHandleCb;
    fcmsPnpDssCallHandleCb onFcmsPnpDssCallHandleCb;
    fcmsPnpSupportCheckCb onFcmsPnpSupportCheckCb;
    fcmsPnpConferenceSupportCheckCb onFcmsPnpConferenceSupportCheckCb;
}fcmsPnpBindHandleCbRegistry_t;

/**
 * @brief 信息绑定回调注册
 * @param infoHandle 回调接口
 * @return OK/ERROR
 */
status_t fcmsPnpBindHandleCbRegistry(fcmsPnpBindHandleCbRegistry_t *infoHandle);

/**
 * @brief 套装通知请求fdps接口
 * @param mac 
 * @return OK/ERROR
 */
extern status_t fcmsPnpFdpsStarSend(char *mac);

/**
 * @brief 设置是否受FCMS下发的call Type控制
 * @param  
 * @return OK/ERROR
 */
extern status_t setFcmsPnpCallTypeControl(bool_t enableControl);

/**
 * @brief 扫描周围设备
 */
extern void fcmsPnpScanDevice();

/**
 * @brief 根据IP获取数据库中保存的设备名
 * @return OK/ERROR
 */
extern status_t fcmsPnpGetDeviceNameByIp(char *ip, char *deviceName, int deviceNameSize);

/**
 * @brief 根据IP设置其他设备的设备名
 * @return OK/ERROR
 */
extern status_t fcmsPnpSetDeviceNameByIp(char *ip, char *deviceName);


/**
 * @brief 通过ip查询pnp数据库中对应的用户名和密码
 * @param ip ip地址
 * @param username 要查询的用户名
 * @param userLen 用户名缓冲区长度
 * @param password 要查询的密码
 * @param passLen 密码缓冲区长度
 * @return OK/ERROR
 */
extern status_t fcmsPnpGetUserPassByIp(const char *ip, char *username, int userLen, char *password, int passLen);


/**
 * @brief fcmsPnp模块初始化
 * @return OK/ERROR
 */
status_t fcmsPnpMoudleInit();

#ifdef __cplusplus
}
#endif

#endif
