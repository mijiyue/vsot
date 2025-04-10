/**
 * @file inputLogsApi.h
 * @brief input Log模块对外提供的API
 */
#ifndef _VSOT_INPUT_LOGS_API_H_
#define _VSOT_INPUT_LOGS_API_H_

#include "coreBaseTypes.h"
#include "imDeviceApi.h"
#include "coreKeyDefs.h"
#include "storageApi.h"
#include "securityApi.h"

#ifdef __cplusplus
extern "C"
{
#endif
#define INPUT_LOGS_UPDATE    "INPUT_LOGS_UPDATE"

#define INPUT_LOG_EXPORT            "/cgi-bin/inputlogs"

#define INPUT_LOGS_TASK_NAME            "inputLogsTask"
#define INPUT_LOGS_TASK_PRIORITY        100
#define INPUT_LOGS_TASK_STACK_SIZE      4*1024
#define INPUT_LOGS_SAVE_MAX_NUM      1000

#define SDEV_DB_FILE_INPUT_LOGS       "input.db"

#define SDEV_DB_FILE_INPUT_LOGS_TABLE_NUM   1

#define INPUT_LOGS_TABLE_NAME_STR  "inputLogs"
#define INPUT_LOGS_LIST_NUMS_MAX   10000
#define INPUT_LOGS_COLUMN_NUM      8
#define INPUT_LOGS_ITEM_ID         "ID"
#define INPUT_LOGS_ITEM_INDEX      "inputIndex"
#define INPUT_LOGS_ITEM_TRIGGER    "trigger"
#define INPUT_LOGS_ITEM_NAME       "name"
#define INPUT_LOGS_ITEM_TIME       "time"
#define INPUT_LOGS_ITEM_TYPE       "type"
#define INPUT_LOGS_ITEM_ZONE_TYPE       "zone_type"
#define INPUT_LOGS_ITEM_IS_READ    "is_read"

#define DB_CREATE_INPUT_TABLE \
"CREATE TABLE IF NOT EXISTS "INPUT_LOGS_TABLE_NAME_STR" (\
    "INPUT_LOGS_ITEM_ID"       INTEGER PRIMARY KEY AUTOINCREMENT,\
    "INPUT_LOGS_ITEM_INDEX"    INTEGER,\
    "INPUT_LOGS_ITEM_TRIGGER"  INTEGER,\
    "INPUT_LOGS_ITEM_NAME"     text,\
    "INPUT_LOGS_ITEM_TIME"     INTEGER,\
    "INPUT_LOGS_ITEM_TYPE"     INTEGER,\
    "INPUT_LOGS_ITEM_ZONE_TYPE"  INTEGER,\
    "INPUT_LOGS_ITEM_IS_READ"  INTEGER\
);"

typedef enum
{
    INPUT_TYPE_IO,
    INPUT_TYPE_ALARM,
    INPUT_TYPE_MAX
}inputLogsType_e;

/**
 * @brief 输入口触发/复位日志信息
 */
typedef struct
{
    int32_t id;
    int32_t index; /**< 输入口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
    char deviceName[INPUT_DEVICE_NAME_LEN]; /*设备名字*/
    time_t issuingTime; /*触发时间*/
    inputLogsType_e type; /**< 输入口类型*/
    int32_t zone_type;/**< 区域类型*/
    int32_t is_read;  /**< 是否已读，0表示已读 */
}inputLogInfo_t;

/**
 * @brief 打开input logs数据库
 * @param void
 * @return OK/ERROR
 */
status_t inputLogsOpenDatabase();

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t inputLogsDbListTotalGet();

/**
 * @brief 添加输入口记录
 * @param info 要添加的输入口信息
 * @return 操作结果
 */
imTableExecResult_e inputLogsInfoAdd(inputLogInfo_t *info);

/**
 * @brief 获取输入口的最新的数据
 * @param newNums 获取的条数
 * @return searchResult 查询的结果
 *需要调用 去释放inputLogsSearchResultFree 释放
 */
sDbResult_t *inputLogsInfoGetNewRecords(int32_t newNums);

/**
 * @brief 释放查询输入口结果的接口
 * @param searchResult 的地址
 */
void inputLogsSearchResultFree(sDbResult_t *searchResult);

/**
 * @brief 获取输入口的数据
 * @param sort 排序方式 limitNums  条数  offset 偏移
 * @return searchResult 查询的结果
 *需要调用 去释放inputLogsSearchResultFree 释放
 */
sDbResult_t *inputLogsNormalInfoSearch(searchSort_e sort, int32_t limitNums, int32_t offset);

/**
 * @brief 删除所有输入口记录
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e inputLogsInfoDelAll();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
imTableExecResult_e inputLogsInfoGetByIndex(int32_t rowIndex, inputLogInfo_t *info);

/**
 * @brief 删除指定的输入口记录
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e inputLogsInfoDelById(int32_t id);

/**
 * @brief 统计is_read为1的记录数量
 * @return 符合条件的记录数，出错时返回-1
 */
int32_t inputLogsCountUnread();

/**
 * @brief 将所有INPUT_LOGS_ITEM_IS_READ为1的记录标记为已读（置为0）
 * @return 返回执行结果
 */
imTableExecResult_e inputLogsMarkAllAsRead();

#ifdef __cplusplus
}
#endif

#endif

