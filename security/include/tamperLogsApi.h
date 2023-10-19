/**
 * @file tamperLogsApi.h
 * @brief tamper Log模块对外提供的API
 */
#ifndef _VSOT_TAMPER_LOGS_API_H_
#define _VSOT_TAMPER_LOGS_API_H_

#include "imDeviceApi.h"
#include "coreKeyDefs.h"
#include "storageApi.h"
#include "securityApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define TAMPER_LOG_EXPORT            "/cgi-bin/tamperlogs"
#define TAMPER_LOGS_TASK_NAME            "tamperLogsTask"
#define TAMPER_LOGS_TASK_PRIORITY        100
#define TAMPER_LOGS_SAVE_MAX_NUM      100
#define TAMPER_LOGS_TASK_STACK_SIZE      4*1024
#define TAMPER_DEVICE_NAME_LEN 128
#define TAMPER_LOGS_TYPE_LEN 16

#define SDEV_DB_FILE_TAMPER_LOGS       "tamper.db"
#define SDEV_DB_FILE_TAMPER_LOGS_TABLE_NUM   1
#define TAMPER_LOGS_TABLE_NAME_STR  "tamperLogs"
#define TAMPER_LOGS_COLUMN_NUM      4
#define TAMPER_LOGS_ITEM_ID         "ID"
#define TAMPER_LOGS_ITEM_TRIGGER    "trigger"
#define TAMPER_LOGS_ITEM_TIME       "time"
#define TAMPER_LOGS_ITEM_TYPE       "type"

#define DB_CREATE_TAMPER_TABLE \
    "CREATE TABLE IF NOT EXISTS "TAMPER_LOGS_TABLE_NAME_STR" (\
        "TAMPER_LOGS_ITEM_ID"       INTEGER PRIMARY KEY AUTOINCREMENT,\
        "TAMPER_LOGS_ITEM_TRIGGER"  INTEGER,\
        "TAMPER_LOGS_ITEM_TIME"     INTEGER,\
        "TAMPER_LOGS_ITEM_TYPE"     INTEGER\
    );"

/**
 * @brief 防拆触发/复位日志信息
 */
typedef struct
{
    int32_t id;
    int32_t trigger;  /*0是复位，1是触发*/
    time_t issuingTime; /*触发时间*/
    int32_t type; /**< 触发类型：防拆*/
}tamperLogInfo_t;

/**
 * @brief 打开tamper logs数据库
 * @param void
 * @return OK/ERROR
 */
status_t tamperLogsOpenDatabase();

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t tamperLogsDbListTotalGet();

/**
 * @brief 添加防拆记录
 * @param info 要添加的防拆记录信息
 * @return 操作结果
 */
imTableExecResult_e tamperLogsInfoAdd(tamperLogInfo_t *info);

/**
 * @brief 添加防拆记录到数据库中
 * @param info 要添加的防拆记录信息
 * @return 操作结果
 */
imTableExecResult_e tamperLogsInfoAddToDB(tamperLogInfo_t *info);

/**
 * @brief 获取防拆的最新的数据
 * @param newNums 获取的条数
 * @return searchResult 查询的结果
 *需要调用 去释放tamperLogsSearchResultFree 释放
 */
sDbResult_t *tamperLogsInfoGetNewRecords(int32_t newNums);

/**
 *@brief 根据时间获取防拆记录信息。
 *@param startTime:开始时间     endTime:结束时间
 *@return 搜索结果 要用 tamperLogsSearchResultFree 释放
 */
sDbResult_t *tamperLogsInfoGetByTime(int startTime, int endTime);

/**
 * @brief 释放查询防拆结果的接口
 * @param searchResult 的地址
 */
void tamperLogsSearchResultFree(sDbResult_t *searchResult);

#ifdef __cplusplus
}
#endif

#endif

