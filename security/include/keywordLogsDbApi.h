/**
 * @file keywordLogsDbApi.h
 * @brief keyword Log模块对外提供的API
 */
#ifndef _VSOT_KEYWORD_LOGS_API_H_
#define _VSOT_KEYWORD_LOGS_API_H_

#include "coreBaseTypes.h"
#include "imDeviceApi.h"
#include "coreKeyDefs.h"
#include "storageApi.h"
#include "securityApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define KEYWORD_LOGS_EXPORT              "/cgi-bin/keywordlogs"

#define KEYWORD_LOGS_TASK_NAME           "keywordLogsTask"
#define KEYWORD_LOGS_TASK_PRIORITY       100
#define KEYWORD_LOGS_TASK_STACK_SIZE     4*1024

#define SDEV_DB_FILE_KEYWORD_LOGS        "keywordLogs.db"

#define SDEV_DB_FILE_KEYWORD_LOGS_TABLE_NUM   1

#define KEYWORD_LOGS_TABLE_NAME_STR  "keywordLogs"
#define KEYWORD_LOGS_LIST_NUMS_MAX   10000
#define KEYWORD_LOGS_COLUMN_NUM      4
#define KEYWORD_LOGS_ITEM_ID         "ID"
#define KEYWORD_LOGS_ITEM_TYPE       "triggerType"
#define KEYWORD_LOGS_ITEM_ACTION     "triggerAction"
#define KEYWORD_LOGS_ITEM_TIME       "time"

#define DB_CREATE_KEYWORD_TABLE \
"CREATE TABLE IF NOT EXISTS "KEYWORD_LOGS_TABLE_NAME_STR" (\
    "KEYWORD_LOGS_ITEM_ID"       INTEGER PRIMARY KEY AUTOINCREMENT,\
    "KEYWORD_LOGS_ITEM_TYPE"        text,\
    "KEYWORD_LOGS_ITEM_ACTION"      text,\
    "KEYWORD_LOGS_ITEM_TIME"     INTEGER\
);"

typedef struct
{
    int32_t id;
    char triggerType[32];     /*触发关键字*/
    char triggerAction[64];   /*触发动作*/
    time_t issuingTime;       /*触发时间*/
}keywordLogInfo_t;

/**
 * @brief 打开keyword logs数据库
 * @param void
 * @return OK/ERROR
 */
status_t keywordLogsOpenDatabase();

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t keywordLogsDbListTotalGet();

/**
 * @brief 添加关键字触发记录
 * @param info 要添加的关键字触发信息
 * @return 操作结果
 */
imTableExecResult_e keywordLogsInfoAdd(keywordLogInfo_t *info);

/**
 * @brief 释放查询关键字触发结果的接口
 * @param searchResult 的地址
 */
void keywordLogsSearchResultFree(sDbResult_t *searchResult);

/**
 * @brief 获取关键字触发的最新的数据
 * @param newNums 获取的条数
 * @return searchResult 查询的结果
 * 需要调用 keywordLogsSearchResultFree 释放
 */
sDbResult_t *keywordLogsInfoGetNewRecords(int32_t newNums);

/**
 * @brief 获取关键字触发的数据
 * @param sort 排序方式 limitNums  条数  offset 偏移
 * @return searchResult 查询的结果
 * 需要调用 keywordLogsSearchResultFree 释放
 */
sDbResult_t *keywordLogsNormalInfoSearch(searchSort_e sort, int32_t limitNums, int32_t offset);

/**
 * @brief 删除所有关键字触发记录
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e keywordLogsInfoDelAll();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
imTableExecResult_e keywordLogsInfoGetByIndex(int32_t rowIndex, keywordLogInfo_t *info);

/**
 * @brief 删除指定的关键字触发记录
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e keywordLogsInfoDelById(int32_t id);

#ifdef __cplusplus
}
#endif

#endif
