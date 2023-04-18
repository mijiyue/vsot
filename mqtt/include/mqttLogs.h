/**
 * @file mqttLogs.h
 *
 * @brief mqtt logs 模块提供给外界的接口
 *
 * @author ying.chen 2023-3-13
 */

#ifndef _MQTT_LOGS_H_
#define _MQTT_LOGS_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "storageApi.h"
#include "securityApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define SDEV_DB_FILE_MQTT  "mqtt.db"
#define MQTT_DATA_LEN_MAX     512

#define MQTT_LOGS_TABLE_NAME_STR  "mqttlogs"
#define MQTT_LOGS_COLUMN_NUM      5
#define MQTT_LOGS_LIST_NUMS_MAX   100
#define MQTT_ITEM_LOGS_ID         "ID"
#define MQTT_ITEM_LOGS_NAME       "topicName"
#define MQTT_ITEM_LOGS_DATA       "data"
#define MQTT_ITEM_LOGS_MARK       "mark"
#define MQTT_ITEM_LOGS_TIME       "time"

#define DB_CREATE_MQTT_LOGS_TABLE \
"CREATE TABLE IF NOT EXISTS "MQTT_LOGS_TABLE_NAME_STR" (\
    "MQTT_ITEM_LOGS_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "MQTT_ITEM_LOGS_NAME"      text,\
    "MQTT_ITEM_LOGS_DATA"      text,\
    "MQTT_ITEM_LOGS_MARK"      INTEGER,\
    "MQTT_ITEM_LOGS_TIME"      INTEGER\
);"

typedef struct
{
    int32_t id;      
    char name[USERNAME_LEN_MAX];
    char data[MQTT_DATA_LEN_MAX];
    int32_t mark;
    time_t time;
}mqttLogsInfo_t;

int32_t mqttLogsListTotalGet();

void mqttLogsSearchResultFree(sDbResult_t *searchResult);

sDbResult_t *mqttLogsInfoSearch(searchSort_e sort, int32_t limitNums, int32_t offset);

imTableExecResult_e mqttLogsInfoGetById(int32_t id, mqttLogsInfo_t *info);

imTableExecResult_e mqttMarkSetById(int32_t id, int32_t mark);

imTableExecResult_e mqttLogsInfoDelById(int32_t id);

imTableExecResult_e mqttLogsInfoDelAll();

imTableExecResult_e mqttLogsInfoGetByIndex(int32_t rowIndex, mqttLogsInfo_t *info);

imTableExecResult_e mqttLogsInfoAdd(mqttLogsInfo_t *info);

status_t mqttLogsOpenDatabase();

#ifdef __cplusplus
}
#endif

#endif

