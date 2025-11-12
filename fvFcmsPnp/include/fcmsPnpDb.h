/**
 * @file fcmsPnpDb.h
 * @brief fcms pnp 数据库操作相关的接口
 * @author Lyx 2024
 */

#ifndef _FCMS_PNP_DB_H
#define _FCMS_PNP_DB_H

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FCMS_PNP_LOCATION_LEN           265
#define FCMS_PNP_USERNAME_LEN           32
#define FCMS_PNP_PASSWORD_LEN           64
#define FCMS_PNP_IP_LEN                 16
#define FCMS_PNP_SIP_LEN                16
#define FCMS_PNP_NAME_LEN               64

#define PNP_MQTT_DOORS_MUN_MAX      2
#define PNP_DOOR_NO_ACCESS          "-1"
#define PNP_DOOR_SEPARATOR          ","

#define DOOR_PHONE_LIST_P2P         0
#define DOOR_PHONE_LIST_AUTO        -1

#define PNP_MQTT_BUFFER_SIZE_16      16
#define PNP_MQTT_BUFFER_SIZE_32      32
#define PNP_MQTT_BUFFER_SIZE_64      64
#define PNP_MQTT_BUFFER_SIZE_128     128
#define PNP_MQTT_BUFFER_SIZE_256     256
#define PNP_MQTT_NUMBER_LEN          32

#define SDEV_DB_FILE_FCMS_PNP           "fcmsPnp.db"
#define FCMS_PNP_TABLE_NAME_STR         "fcmsPnp"
#define FCMS_PNP_TABLE_NAME_STR_V1      "fcmsPnpV1"
#define FCMS_PNP_TABLE_NAME_STR_V2      "fcmsPnpV2"
#define FCMS_PNP_TABLE_NAME_CONFERENCE      "PnpConference"

#define FCMS_PNP_TABLE_NAME_LATEST       FCMS_PNP_TABLE_NAME_STR_V2

#define FCMS_PNP_COLUMN_NUM             14

#define FCMS_PNP_ITEM_ID                "ID"
#define FCMS_PNP_ITEM_MAC               "mac"
#define FCMS_PNP_ITEM_SOURCE            "source"
#define FCMS_PNP_ITEM_LOCATION          "location"
#define FCMS_PNP_ITEM_DEV_TYPE          "devType"
#define FCMS_PNP_ITEM_DEV_NAME          "devName"
#define FCMS_PNP_ITEM_USERNAME          "username"
#define FCMS_PNP_ITEM_PASSWORD          "password"
#define FCMS_PNP_ITEM_DOOR_USERNAME     "doorUsername"
#define FCMS_PNP_ITEM_DOOR_PASSWORD     "doorPassword"
#define FCMS_PNP_ITEM_DEV_IP            "devIp"
#define FCMS_PNP_ITEM_DEV_SIP           "devSip"
#define FCMS_PNP_ITEM_CALL_MODE         "callMode"
#define FCMS_PNP_ITEM_DEV_PORT          "devPort"

#define FCMS_PNP_ITEM_ID_DB_NUM                0
#define FCMS_PNP_ITEM_MAC_DB_NUM               1
#define FCMS_PNP_ITEM_SOURCE_DB_NUM            2
#define FCMS_PNP_ITEM_LOCATION_DB_NUM          3
#define FCMS_PNP_ITEM_DEV_TYPE_DB_NUM          4
#define FCMS_PNP_ITEM_DEV_NAME_DB_NUM          5
#define FCMS_PNP_ITEM_USERNAME_DB_NUM          6
#define FCMS_PNP_ITEM_PASSWORD_DB_NUM          7
#define FCMS_PNP_ITEM_DEV_IP_DB_NUM            8
#define FCMS_PNP_ITEM_DEV_SIP_DB_NUM           9
#define FCMS_PNP_ITEM_CALL_MODE_DB_NUM         10
#define FCMS_PNP_ITEM_DOOR_USERNAME_DB_NUM     11
#define FCMS_PNP_ITEM_DOOR_PASSWORD_DB_NUM     12
#define FCMS_PNP_ITEM_DEV_PORT_DB_NUM          13

#define DB_CREATE_FCMS_PNP_TABLE \
"CREATE TABLE IF NOT EXISTS "FCMS_PNP_TABLE_NAME_LATEST" (\
    "FCMS_PNP_ITEM_ID"       INTEGER PRIMARY KEY AUTOINCREMENT,\
    "FCMS_PNP_ITEM_MAC"     text,\
    "FCMS_PNP_ITEM_SOURCE"   INTEGER,\
    "FCMS_PNP_ITEM_LOCATION"  text,\
    "FCMS_PNP_ITEM_DEV_TYPE"  INTEGER,\
    "FCMS_PNP_ITEM_DEV_NAME"  text,\
    "FCMS_PNP_ITEM_USERNAME"    text,\
    "FCMS_PNP_ITEM_PASSWORD"    text,\
    "FCMS_PNP_ITEM_DEV_IP"    text,\
    "FCMS_PNP_ITEM_DEV_SIP"     text,\
    "FCMS_PNP_ITEM_CALL_MODE"     INTEGER,\
    "FCMS_PNP_ITEM_DOOR_USERNAME"    text,\
    "FCMS_PNP_ITEM_DOOR_PASSWORD"    text,\
    "FCMS_PNP_ITEM_DEV_PORT"         INTEGER\
);"

#define DB_CREATE_FCMS_PNP_TABLE_CONFERENCE \
"CREATE TABLE IF NOT EXISTS "FCMS_PNP_TABLE_NAME_CONFERENCE" (\
    "FCMS_PNP_ITEM_ID"       INTEGER PRIMARY KEY AUTOINCREMENT,\
    "FCMS_PNP_ITEM_MAC"     text,\
    "FCMS_PNP_ITEM_SOURCE"   INTEGER,\
    "FCMS_PNP_ITEM_LOCATION"  text,\
    "FCMS_PNP_ITEM_DEV_TYPE"  INTEGER,\
    "FCMS_PNP_ITEM_DEV_NAME"  text,\
    "FCMS_PNP_ITEM_USERNAME"    text,\
    "FCMS_PNP_ITEM_PASSWORD"    text,\
    "FCMS_PNP_ITEM_DEV_IP"    text,\
    "FCMS_PNP_ITEM_DEV_SIP"     text,\
    "FCMS_PNP_ITEM_CALL_MODE"     INTEGER,\
    "FCMS_PNP_ITEM_DOOR_USERNAME"    text,\
    "FCMS_PNP_ITEM_DOOR_PASSWORD"    text,\
    "FCMS_PNP_ITEM_DEV_PORT"         INTEGER\
);"

/**
 * @brief 数据来源
*/
typedef enum
{
    FCMS_PNP_SOURCE_UNKNOWN = -1,
    FCMS_PNP_SOURCE_CLOUD = 0,
    FCMS_PNP_SOURCE_LOCAL,
    FCMS_PNP_CONFERENCE_LOCAL,
}fcmsPnpSource_e;

/**
 * @brief 设备类型
*/
typedef enum
{
    FCMS_PNP_DEVICE_INDOORS = 1,
    FCMS_PNP_DEVICE_PHONE,
    //暂定话机 = 3
    FCMS_PNP_DEVICE_APP = 4,
}fcmsPnpDeviceType_e;

/**
 * @brief 呼叫优先级
*/
typedef enum
{
    PNP_MQTT_CALL_MODE_CLOUD = 1,
    PNP_MQTT_CALL_MODE_LOCAL,
}pnpMqttCallMode_e;

/**
 * @brief 数据库结构体
*/
typedef struct
{
    int32_t id;
    char mac[MAC_LEN_MAX];
    fcmsPnpSource_e source;
    char location[FCMS_PNP_LOCATION_LEN];
    fcmsPnpDeviceType_e deviceType;
    char deviceName[FCMS_PNP_NAME_LEN];
    char username[FCMS_PNP_USERNAME_LEN];
    char password[FCMS_PNP_PASSWORD_LEN];
    char ip[FCMS_PNP_IP_LEN];
    char sip[FCMS_PNP_SIP_LEN];
    pnpMqttCallMode_e callMode;
    char doorUsername[FCMS_PNP_USERNAME_LEN];
    char doorPassword[FCMS_PNP_PASSWORD_LEN];
    int32_t port;
}fcmsPnpDbInfo_t;

/**
 * @brief 获取表里面的总数目
 * @param 
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t fcmsPnpListTotalGet();

/**
 * @brief 删除表数据
 * @param 
 * @return 成功返回获取到的数目，失败返回错误码
 */
status_t fcmsPnpDbTableClear();

/**
 * @brief 添加数据库信息
 * @param info 要添加的信息
 * @return ERROR/OK
 */
status_t fcmsPnpInfoAdd(fcmsPnpDbInfo_t *info);


/**
 * @brief 根据id删除数据库信息
 * @param id
 * @return 返回执行结果
 */
status_t fcmsPnpInfoDelById(int32_t id);

/**
 * @brief 根据mac获取id
 * @param mac
 * @return 返回执行结果
 */
int32_t fcmsPnpGetIdByMac(char *mac);

/**
 * @brief 删除模糊匹配　dial plan number　成功的数据
 * @param groupCallNumber dial plan number
 * @return 返回执行结果
 */
status_t fcmsPnpInfoDeleteByGroupCallNumber(char *groupCallNumber);

/**
 * @brief 根据mac获取信息
 * @param mac
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
status_t fcmsPnpInfoGetByMac(char *mac, fcmsPnpDbInfo_t *info);

/**
 * @brief 根据id更新信息
 * @param id 
 * @param info 要更新的整表信息
 * @return 返回更新结果
 */
status_t fcmsPnpInfoSetById(int32_t id, fcmsPnpDbInfo_t *info);

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
status_t fcmsPnpInfoGetByIndex(int32_t rowIndex, fcmsPnpDbInfo_t *info);

/**
 *@brief 查询数据库中是否存在某种来源的数据
 *@param source 来源
 *@return TRUE/FALSE
 */
bool_t fcmsPnpSourceCheck(int32_t source);

/**
 *@brief 通过ip/sip号码获取设备类型
 *@param number ip/sip
 *@return fcmsPnpDeviceType_e
 */
fcmsPnpDeviceType_e fcmsPnpGetDeviceTypeByNumber(char *number);

/**
 * @brief 删除数据库
 * @param 
 * @return OK/ERROR
 */
status_t fcmsPnpDeleteDatabase();

/**
 * @brief 打开数据库
 * @param 
 * @return OK/ERROR
 */
status_t fcmsPnpOpenDatabase();

/*---------------会议接口，使用表2------------------*/

/**
 * @brief 根据ip获取表2信息
 * @param mac
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
status_t fcmsPnpConfInfoGetByIp(char *ip, fcmsPnpDbInfo_t *info);

/**
 * @brief 获取表2里面的总数目
 * @param 
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t fcmsPnpConfListTotalGet();

/**
 * @brief 添加数据库表2信息
 * @param info 要添加的信息
 * @return ERROR/OK
 */
status_t fcmsPnpConfInfoAdd(fcmsPnpDbInfo_t *info);

/**
 * @brief 根据id删除数据库表2信息
 * @param id
 * @return 返回执行结果
 */
status_t fcmsPnpConfInfoDelById(int32_t id);

/**
 * @brief 根据mac获取表2的id
 * @param mac
 * @return 返回执行结果
 */
int32_t fcmsPnpGetConfIdByMac(char *mac);

/**
 * @brief 根据mac获取表2中的信息
 * @param mac
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
status_t fcmsPnpConfInfoGetByMac(char *mac, fcmsPnpDbInfo_t *info);

/**
 * @brief 根据id更新表2中的信息
 * @param id 
 * @param info 要更新的整表信息
 * @return 返回更新结果
 */
status_t fcmsPnpConfInfoSetById(int32_t id, fcmsPnpDbInfo_t *info);

/**
 *@brief 获取数据库中表2第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
status_t fcmsPnpConfInfoGetByIndex(int32_t rowIndex, fcmsPnpDbInfo_t *info);

/**
 * @brief 删除表2数据
 * @param 
 * @return 成功返回获取到的数目，失败返回错误码
 */
status_t fcmsPnpConfDbTableClear();

/**
 * @brief 根据IP地址查询对应的MAC地址
 * @param ip 要查询的IP地址
 * @param username 输出参数，查询到的用户名
 * @param userLen 用户名缓冲区长度
 * @param password 输出参数，查询到的密码
 * @param passlen 密码缓冲区长度
 * @return status_t 成功返回OK，失败返回ERROR
 */
status_t fcmsPnpDbGetUserPassByIp(const char *ip, char *username, int userLen, char *password, int passLen);

#ifdef __cplusplus
}
#endif

#endif

