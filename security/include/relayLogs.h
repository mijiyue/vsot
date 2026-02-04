#ifndef _RELAY_LOGS_H_
#define _RELAY_LOGS_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "storageApi.h"
#include "securityApi.h"


#ifdef __cplusplus
extern "C"
{
#endif

#define RELAY_LOG_TASK_NAME            "relayLogTask"
#define RELAY_LOG_TASK_PRIORITY        100
#define RELAY_LOG_TASK_STACK_SIZE      4*1024

#define SDEV_DB_FILE_RELAY  "relay.db"
#define SDEV_DB_FILE_RELAY_BACK  "relay_back.db"

//#define SDEV_DB_FILE_RELAY_TABLE_NUM   1
#define SDEV_DB_FILE_RELAY_TABLE_NUM_V3   3
#define SDEV_DB_FILE_RELAY_TABLE_NUM_V4   4
#define SDEV_DB_FILE_RELAY_TABLE_NUM_V5   5


#define RELAY_LOG_EXPORT            "/cgi-bin/relaylogs"

#define RELAY_LOGS_TABLE_NAME_STR  "relaylogsV2"
#define NORMAL_RELAY_LOGS_TABLE_NAME_STR  "normalRelaylogsV3"
#define PASS_FACE_RELAY_LOGS_TABLE_NAME_STR  "passFaceRelaylogsV3"
#define STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR  "strangerFaceRelaylogsV3"
#define RELAY_LOGS_COLUMN_NUM  15
#define RELAY_LOGS_LIST_NUMS_MAX  200000
#define RELAY_ITEM_LOGS_ID         "ID"
#define RELAY_ITEM_LOGS_RELAY      "relay"
#define RELAY_ITEM_LOGS_TYPE       "type"
#define RELAY_ITEM_LOGS_RESULT     "result"
#define RELAY_ITEM_LOGS_TIME       "time"
#define RELAY_ITEM_LOGS_NAME       "name"
#define RELAY_ITEM_LOGS_EXTRA      "extra"
#define RELAY_ITEM_LOGS_RECORD_PIC "recordPicture"
#define RELAY_ITEM_LOGS_CURRENT_PIC "currentPicture"
#define RELAY_ITEM_LOGS_STATUS     "status"
#define RELAY_ITEM_LOGS_REASON     "reason"
#define RELAY_ITEM_LOGS_REFID      "refID"
#define RELAY_ITEM_LOGS_FACE_PIC   "facePicture"
#define RELAY_ITEM_LOGS_FACE_SIMILARITY   "faceSimilarity"
#define RELAY_ITEM_LOGS_FACE_RECT   "faceRect"

#define RELAY_ITEM_LOGS_ID_DB_NUM         0
#define RELAY_ITEM_LOGS_RELAY_DB_NUM      1
#define RELAY_ITEM_LOGS_TYPE_DB_NUM       2
#define RELAY_ITEM_LOGS_RESULT_DB_NUM     3
#define RELAY_ITEM_LOGS_TIME_DB_NUM       4
#define RELAY_ITEM_LOGS_NAME_DB_NUM       5
#define RELAY_ITEM_LOGS_EXTRA_DB_NUM      6
#define RELAY_ITEM_LOGS_RECORD_PIC_DB_NUM 7
#define RELAY_ITEM_LOGS_CURRENT_PIC_DB_NUM 8
#define RELAY_ITEM_LOGS_STATUS_DB_NUM     9
#define RELAY_ITEM_LOGS_REASON_DB_NUM     10
#define RELAY_ITEM_LOGS_REFID_DB_NUM      11
#define RELAY_ITEM_LOGS_FACE_PIC_DB_NUM   12
#define RELAY_ITEM_LOGS_FACE_SIMILARITY_DB_NUM   13
#define RELAY_ITEM_LOGS_FACE_RECT_DB_NUM   14

#define AI_DETECT_LOGS_TABLE_NAME_STR  "aiDetectLogV1"
#define AI_DETECT_LOGS_COLUMN_NUM      7
#define AI_DETECT_LOGS_LIST_NUMS_MAX  10000
#define AI_DETECT_ITEM_LOGS_ID         "ID"
#define AI_DETECT_ITEM_LOGS_TYPE       "type"
#define AI_DETECT_ITEM_LOGS_RESULT     "result"
#define AI_DETECT_ITEM_LOGS_TIME       "time"
#define AI_DETECT_ITEM_LOGS_SOURCE     "source"
#define AI_DETECT_LOGS_CURRENT_PIC     "picture"
#define AI_DETECT_LOGS_EXTRA           "extra"

#define AI_DETECT_LOGS_ID_DB_NUM                0
#define AI_DETECT_LOGS_TYPE_DB_NUM              1
#define AI_DETECT_LOGS_RESULT_DB_NUM            2
#define AI_DETECT_LOGS_TIME_DB_NUM              3
#define AI_DETECT_LOGS_SOURCE_DB_NUM            4
#define AI_DETECT_LOGS_CURRENT_PIC_DB_NUM       5
#define AI_DETECT_LOGS_EXTRA_DB_NUM             6

#define AV_RECORD_LOGS_TABLE_NAME_STR  "avRecordLogs"
#define AV_RECORD_LOGS_COLUMN_NUM      7
#define AV_RECORD_LOGS_LIST_NUMS_MAX  1000
#define AV_RECORD_ITEM_LOGS_ID         "ID"
#define AV_RECORD_ITEM_LOGS_TIME       "time"
#define AV_RECORD_ITEM_LOGS_FILE_NAME  "fileName"
#define AV_RECORD_ITEM_LOGS_SOURCE     "source"
#define AV_RECORD_ITEM_LOGS_LOCAL_PATH      "localPath"
#define AV_RECORD_ITEM_LOGS_SERVER_PATH     "serverPath"
#define AV_RECORD_ITEM_LOGS_EXTRA           "extra"

#define AV_RECORD_LOGS_ID_DB_NUM                0
#define AV_RECORD_LOGS_TIME_DB_NUM              1
#define AV_RECORD_LOGS_FILE_NAME_DB_NUM         2
#define AV_RECORD_LOGS_SOURCE_DB_NUM            3
#define AV_RECORD_LOGS_LOCAL_PATH_DB_NUM        4
#define AV_RECORD_LOGS_SERVER_PATH_DB_NUM        5
#define AV_RECORD_LOGS_EXTRA_DB_NUM             6

#define DB_CREATE_RELAY_LOGS_TABLE \
"CREATE TABLE IF NOT EXISTS "RELAY_LOGS_TABLE_NAME_STR" (\
    "RELAY_ITEM_LOGS_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "RELAY_ITEM_LOGS_RELAY"     INTEGER,\
    "RELAY_ITEM_LOGS_TYPE"      INTEGER,\
    "RELAY_ITEM_LOGS_RESULT"    INTEGER,\
    "RELAY_ITEM_LOGS_TIME"      INTEGER,\
    "RELAY_ITEM_LOGS_NAME"      text,\
    "RELAY_ITEM_LOGS_EXTRA"     text,\
    "RELAY_ITEM_LOGS_RECORD_PIC"  text,\
    "RELAY_ITEM_LOGS_CURRENT_PIC" text,\
    "RELAY_ITEM_LOGS_STATUS"      INTEGER,\
    "RELAY_ITEM_LOGS_REASON"      INTEGER,\
    "RELAY_ITEM_LOGS_REFID"      text,\
    "RELAY_ITEM_LOGS_FACE_PIC"      text,\
    "RELAY_ITEM_LOGS_FACE_SIMILARITY"  text,\
    "RELAY_ITEM_LOGS_FACE_RECT"      text\
);"

#define DB_CREATE_NORMAL_RELAY_LOGS_TABLE \
"CREATE TABLE IF NOT EXISTS "NORMAL_RELAY_LOGS_TABLE_NAME_STR" (\
    "RELAY_ITEM_LOGS_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "RELAY_ITEM_LOGS_RELAY"     INTEGER,\
    "RELAY_ITEM_LOGS_TYPE"      INTEGER,\
    "RELAY_ITEM_LOGS_RESULT"    INTEGER,\
    "RELAY_ITEM_LOGS_TIME"      INTEGER,\
    "RELAY_ITEM_LOGS_NAME"      text,\
    "RELAY_ITEM_LOGS_EXTRA"     text,\
    "RELAY_ITEM_LOGS_RECORD_PIC"  text,\
    "RELAY_ITEM_LOGS_CURRENT_PIC" text,\
    "RELAY_ITEM_LOGS_STATUS"      INTEGER,\
    "RELAY_ITEM_LOGS_REASON"      INTEGER,\
    "RELAY_ITEM_LOGS_REFID"      text,\
    "RELAY_ITEM_LOGS_FACE_PIC"      text,\
    "RELAY_ITEM_LOGS_FACE_SIMILARITY"  text,\
    "RELAY_ITEM_LOGS_FACE_RECT"      text\
);"

#define DB_CREATE_PASS_FACE_RELAY_LOGS_TABLE \
"CREATE TABLE IF NOT EXISTS "PASS_FACE_RELAY_LOGS_TABLE_NAME_STR" (\
    "RELAY_ITEM_LOGS_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "RELAY_ITEM_LOGS_RELAY"     INTEGER,\
    "RELAY_ITEM_LOGS_TYPE"      INTEGER,\
    "RELAY_ITEM_LOGS_RESULT"    INTEGER,\
    "RELAY_ITEM_LOGS_TIME"      INTEGER,\
    "RELAY_ITEM_LOGS_NAME"      text,\
    "RELAY_ITEM_LOGS_EXTRA"     text,\
    "RELAY_ITEM_LOGS_RECORD_PIC"  text,\
    "RELAY_ITEM_LOGS_CURRENT_PIC" text,\
    "RELAY_ITEM_LOGS_STATUS"      INTEGER,\
    "RELAY_ITEM_LOGS_REASON"      INTEGER,\
    "RELAY_ITEM_LOGS_REFID"      text,\
    "RELAY_ITEM_LOGS_FACE_PIC"      text,\
    "RELAY_ITEM_LOGS_FACE_SIMILARITY"  text,\
    "RELAY_ITEM_LOGS_FACE_RECT"      text\
);"

#define DB_CREATE_STRANGER_FACE_RELAY_LOGS_TABLE \
"CREATE TABLE IF NOT EXISTS "STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR" (\
    "RELAY_ITEM_LOGS_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "RELAY_ITEM_LOGS_RELAY"     INTEGER,\
    "RELAY_ITEM_LOGS_TYPE"      INTEGER,\
    "RELAY_ITEM_LOGS_RESULT"    INTEGER,\
    "RELAY_ITEM_LOGS_TIME"      INTEGER,\
    "RELAY_ITEM_LOGS_NAME"      text,\
    "RELAY_ITEM_LOGS_EXTRA"     text,\
    "RELAY_ITEM_LOGS_RECORD_PIC"  text,\
    "RELAY_ITEM_LOGS_CURRENT_PIC" text,\
    "RELAY_ITEM_LOGS_STATUS"      INTEGER,\
    "RELAY_ITEM_LOGS_REASON"      INTEGER,\
    "RELAY_ITEM_LOGS_REFID"      text,\
    "RELAY_ITEM_LOGS_FACE_PIC"      text,\
    "RELAY_ITEM_LOGS_FACE_SIMILARITY"  text,\
    "RELAY_ITEM_LOGS_FACE_RECT"      text\
);"

#define DB_CREATE_AI_DETECT_LOGS_TABLE \
"CREATE TABLE IF NOT EXISTS "AI_DETECT_LOGS_TABLE_NAME_STR" (\
    "AI_DETECT_ITEM_LOGS_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "AI_DETECT_ITEM_LOGS_TYPE"     INTEGER,\
    "AI_DETECT_ITEM_LOGS_RESULT"    INTEGER,\
    "AI_DETECT_ITEM_LOGS_TIME"      INTEGER,\
    "AI_DETECT_ITEM_LOGS_SOURCE"    INTEGER,\
    "AI_DETECT_LOGS_CURRENT_PIC"      text,\
    "AI_DETECT_LOGS_EXTRA"     text\
);"

#define DB_CREATE_AV_RECORD_LOGS_TABLE \
"CREATE TABLE IF NOT EXISTS "AV_RECORD_LOGS_TABLE_NAME_STR" (\
    "AV_RECORD_ITEM_LOGS_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "AV_RECORD_ITEM_LOGS_TIME"      INTEGER,\
    "AV_RECORD_ITEM_LOGS_FILE_NAME"     text,\
    "AV_RECORD_ITEM_LOGS_SOURCE"    INTEGER,\
    "AV_RECORD_ITEM_LOGS_LOCAL_PATH"      text,\
    "AV_RECORD_ITEM_LOGS_SERVER_PATH"      text,\
    "AV_RECORD_ITEM_LOGS_EXTRA"     text\
);"

typedef struct
{
    int32_t id;      
    relayIndex_e relay;
    relayOpenType_e openType;
    relayOpenResult_e openResult;
    time_t openTime;
    char userName[NAME_LEN_MAX];
    char extra[IM_EXTRA_DATA_LEN];
    char recordPic[FILE_PATH_LEN_MAX];
    char currentPic[FILE_PATH_LEN_MAX];
    int32_t status;
    relayReason_e reason;
    char refID[IM_EXTRA_DATA_LEN];
    char facePic[FILE_PATH_LEN_MAX];
    char faceSimilarity[IM_TEMP_VALUE_LEN];
    char faceRect[NAME_LEN_MAX];
}relayLogsInfo_t;

typedef struct
{
    int32_t id;
    int32_t type;
    int32_t result;
    time_t issuingTime;
    char picturePath[FILE_PATH_LEN_MAX];
    int32_t source;
    char extra[IM_EXTRA_DATA_LEN];
}aiDetectLogsInfo_t;

typedef struct
{
    int32_t id;
    time_t time;
    char fileName[FILE_PATH_LEN_MAX];
    int32_t source;
    char localPath[FILE_PATH_LEN_MAX];
    char serverPath[FILE_PATH_LEN_MAX];
    char extra[IM_EXTRA_DATA_LEN];
}avRecordLogsInfo_t;

typedef enum
{
    RELAY_DB_V1 = 0,
    RELAY_DB_V2, /*增加人脸相似度和坐标*/
    RELAY_DB_V3, /*原门禁日志分三个表存储*/
    RELAY_DB_V4, /*增加人形检测结果存储数据库，新表*/
    RELAY_DB_V5, /*增加音视频录制日志存储数据库，新表*/

    RELAY_DB_LATEST_VERSION = RELAY_DB_V5, //当前relay.db的版本
}relayVersion_e;

typedef enum
{
    RELAY_LOGS_DELETE_TYPE_ALL,       /*删除时不区分type*/
    RELAY_LOGS_DELETE_TYPE_FACE,      /*只删除过人日志*/
    RELAY_LOGS_DELETE_INVALID,
}relayLogsDel_e;

typedef enum
{
    RELAY_LOGS_DELETE_BY_INDEX,
    RELAY_LOGS_DELETE_BY_DATETIME,
}relayLogsTypeDel_e;

typedef struct
{
    relayLogsTypeDel_e type;
    char tableName[32];
    int startTime;
    int endTime;
    int limit;
    int offset;
}relayLogsDelInfo_t;

typedef enum
{
    RELAY_LOGS_NORMAL_TABLE = 0,
    RELAY_LOGS_PASS_TABLE,
    RELAY_LOGS_STRANGER_TABLE,
    RELAY_AI_DETECT_TABLE,
    RELAY_AV_RECORD_TABLE,
}relayLogsTable_e;

typedef enum
{
    AI_DETECT_ITEM_POS_ID = 0,
    AI_DETECT_ITEM_POS_TYPE,
    AI_DETECT_ITEM_POS_RESULT,
    AI_DETECT_ITEM_POS_TIME,
    AI_DETECT_ITEM_POS_PIC,
    AI_DETECT_ITEM_POS_EXTRA
}aiDetectTable_e;

typedef enum
{
    AV_RECORD_ITEM_POS_ID = 0,
    AV_RECORD_ITEM_POS_FILE_NAME,
    AV_RECORD_ITEM_POS_SOURCE,
    AV_RECORD_ITEM_POS_DETAILED_SOURCE,
    AV_RECORD_ITEM_POS_PATH,
    AV_RECORD_ITEM_POS_EXTRA
}avRecordTable_e;

int32_t relayLogsListTotalGetByType(relayLogsTable_e type);

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param tableName 数据库表名字
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e relayLogsInfoGetByIndex(const char *tableName,int32_t rowIndex, relayLogsInfo_t *info);

/**
 *@brief 获取数据库中人脸信息。
 *@param result:过人记录类型  startTime:开始时间            endTime:结束时间
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *relayLogsFaceInfoSearchByTime(char *result, int startTime, int endTime, int32_t limitNums, int32_t offset);

sDbResult_t *relayLogsAllInfoSearch(searchSort_e sort, int32_t limitNums, int32_t offset);

/**
 *@brief 通过时间段获取开门日志信息。
 *@param result:过人记录类型  startTime:开始时间            endTime:结束时间
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *relayLogsAllInfoSearchByTime(int startTime, int endTime);
sDbResult_t *relayLogsFaceInfoSearch(const char *tableName, searchSort_e sort, int32_t faceType, int32_t limitNums, int32_t offset);

/**
 * @brief 添加开门记录
 * @param info 要添加的开门信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
imTableExecResult_e relayLogsInfoAdd(relayLogsInfo_t *info);

/**
 * @brief 删除所有开门记录
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoDelAll();

/**
 * @brief 删除指定的开门记录
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoDelById(const char *tableName,int32_t id);

/**
 *@brief web导出日志信息的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query url参数
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int32_t relayLogsHttpExport(int32_t socket, const char *clientIp, char *query, relayLogsTable_e type);

/**
 * @brief 打开数据库
 * @param void
 * @return OK/ERROR
 */
status_t relayLogsOpenDatabase();

status_t relayLogsSubSearchInfoFree(subSearchInfo_t *subSearch);

void relayLogsSearchResultFree(sDbResult_t *searchResult);

imTableExecResult_e relayLogsInfoDelByType(relayLogsTable_e type);

/**
 * @brief 删除relaylog数据内容
 * 
 * @param delInfo 删除信息的约束结构体
 * @return imTableExecResult_e 
 */
imTableExecResult_e relayLogsDel(relayLogsDelInfo_t *delInfo);

sDbResult_t *relayLogsInfoWebDisplay(int32_t type,int32_t limit, int32_t offset,int32_t *totalList);

const char *egsOpenResultStrGet(relayOpenResult_e result);

const char *egsOpenTypeStrGet(relayOpenType_e type);

const char *egsOpenReasonStrGet(relayReason_e type);

imTableExecResult_e aiDetectLogsInfoAdd(aiDetectLogsInfo_t *info);
/**
 * @brief 删除指定的抓拍记录
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e aiDetetcLogsInfoDelById(int32_t id);

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
imTableExecResult_e aiDetectLogsInfoGetByIndex(const char *tableName,int32_t rowIndex, aiDetectLogsInfo_t *info);

/**
 * @brief 添加音视频记录日志信息到日志列表中
 *
 * 该函数用于将传入的音视频记录日志信息（avRecordLogsInfo_t）添加到全局日志列表（sAvRecordLogList）中。
 * 如果日志列表未初始化或内存分配失败，函数会返回错误码并记录错误日志。
 *
 * @param info 指向待添加的音视频记录日志信息的指针
 * @return imTableExecResult_e 执行结果：
 *   - IM_TABLE_SUCCESS: 添加成功
 *   - IM_TABLE_ERROR: 添加失败（日志列表未初始化或内存分配失败）
 */
imTableExecResult_e avRecordLogsInfoAdd(avRecordLogsInfo_t *info);

/**
 * @brief 根据ID删除音视频记录日志信息
 *
 * 该函数用于从数据库中删除指定ID的音视频记录日志信息，并更新当前日志数量。
 * 如果删除过程中发生错误，会记录错误日志并返回错误码。
 *
 * @param id 要删除的音视频记录日志的ID
 * @return imTableExecResult_e 执行结果：
 *   - IM_TABLE_SUCCESS: 删除成功
 *   - IM_TABLE_ERROR: 删除失败
 */
imTableExecResult_e avRecordLogsInfoDelById(int32_t id);


/**
 * @brief 根据行索引从指定表中获取日志记录信息。
 *
 * 该函数通过指定的表名和行索引，查询数据库并填充日志记录信息到 `info` 结构体中。
 * 如果查询成功，返回 `IM_TABLE_SUCCESS`；否则返回 `IM_TABLE_ERROR`。
 *
 * @param tableName 数据库表名。
 * @param rowIndex  要查询的行索引（从0开始）。
 * @param info      指向 `avRecordLogsInfo_t` 结构体的指针，用于存储查询结果。
 *
 * @return imTableExecResult_e 执行结果：
 *   - IM_TABLE_SUCCESS: 查询成功。
 *   - IM_TABLE_ERROR:   参数无效或查询失败。
 *
 * @note
 * - 函数会检查 `info` 是否为 NULL 以及 `rowIndex` 是否为负数。
 * - 查询结果仅返回一行数据，且按时间升序排序。
 * - 调用者需确保 `info` 指向的内存空间足够存储查询结果。
 */
imTableExecResult_e avRecordLogsInfoGetByIndex(const char *tableName,int32_t rowIndex, avRecordLogsInfo_t *info);


#ifdef __cplusplus
}
#endif

#endif

