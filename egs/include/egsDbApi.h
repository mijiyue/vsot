/**
 * @file egsDbApi.h
 * @brief EGS 数据库操作相关的接口
 * @author Candy 2020-03-30
 */

#ifndef _EGS_DB_API_H
#define _EGS_DB_API_H

#include "coreBaseTypes.h"
#include "storageApi.h"
#include "egsApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SDEV_DB_FILE_EGS  "egs.db"

#define EGS_CARD_TABLE_NAME_STR  "accessCard"
#define EGS_CARD_LIST_NUMS_MAX  10000
#define EGS_CARD_COLUMN_NUM  9
#define EGS_ITEM_CARD_ID          "ID"
#define EGS_ITEM_CARD_TYPE        "type"
#define EGS_ITEM_CARD_STATUS      "status"
#define EGS_ITEM_CARD_ISSUING     "issuing"
#define EGS_ITEM_CARD_TIMES       "times"
#define EGS_ITEM_CARD_RELAY       "relay"
#define EGS_ITEM_CARD_PROFILE     "profile"
#define EGS_ITEM_CARD_CARDID      "cardId"
#define EGS_ITEM_CARD_NAME        "name"
#define DB_CREATE_ACCESS_CARD_TABLE \
"CREATE TABLE IF NOT EXISTS "EGS_CARD_TABLE_NAME_STR" (\
    "EGS_ITEM_CARD_ID"       INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_CARD_TYPE"     INTEGER,\
    "EGS_ITEM_CARD_STATUS"   INTEGER,\
    "EGS_ITEM_CARD_ISSUING"  INTEGER,\
    "EGS_ITEM_CARD_TIMES"    INTEGER,\
    "EGS_ITEM_CARD_RELAY"    INTEGER,\
    "EGS_ITEM_CARD_PROFILE"  INTEGER,\
    "EGS_ITEM_CARD_CARDID"   text,\
    "EGS_ITEM_CARD_NAME"     text\
);"

typedef struct
{
    int32_t id;
    egsCardType_e type;
    egsTableStatus_e status;
    time_t issuingTime;
    int32_t times;
    int32_t relay;
    int profileId;
    char cardId[EGS_CARD_ID_MAX_LEN];
    char name[EGS_USERNAME_MAX_LEN];
}egsCardInfo_t;


#define EGS_PWD_TABLE_NAME_STR  "accessPwd"
#define EGS_PWD_LIST_NUMS_MAX  10000
#define EGS_PWD_COLUMN_NUM  10
#define EGS_ITEM_PWD_ID          "ID"
#define EGS_ITEM_PWD_TYPE        "type"
#define EGS_ITEM_PWD_STATUS      "status"
#define EGS_ITEM_PWD_ISSUING     "issuing"
#define EGS_ITEM_PWD_TIMES       "times"
#define EGS_ITEM_PWD_RELAY       "relay"
#define EGS_ITEM_PWD_PROFILE     "profile"
#define EGS_ITEM_PWD_NAME        "name"
#define EGS_ITEM_PWD_NUMBER      "number"
#define EGS_ITEM_PWD_PWD         "pwd"
#define DB_CREATE_ACCESS_PWD_TABLE \
"CREATE TABLE IF NOT EXISTS "EGS_PWD_TABLE_NAME_STR" (\
    "EGS_ITEM_PWD_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_PWD_TYPE"      INTEGER,\
    "EGS_ITEM_PWD_STATUS"    INTEGER,\
    "EGS_ITEM_PWD_ISSUING"   INTEGER,\
    "EGS_ITEM_PWD_TIMES"     INTEGER,\
    "EGS_ITEM_PWD_RELAY"     INTEGER,\
    "EGS_ITEM_PWD_PROFILE"   INTEGER,\
    "EGS_ITEM_PWD_NAME"      text,\
    "EGS_ITEM_PWD_NUMBER"    text,\
    "EGS_ITEM_PWD_PWD"       text\
);"

typedef struct
{
    int32_t id;
    egsPwdType_e type;                 /*密码类型     local or remote*/
    egsTableStatus_e status;           /*门锁*/
    time_t issuingTime;                /*添加时间*/
    int32_t times;                     /*次数*/
    int32_t relay;                     /*门锁*/
    int32_t profileId;                 /*时间段*/
    char name[EGS_USERNAME_MAX_LEN];
    char number[EGS_NUMBER_MAX_LEN];
    char pwd[EGS_LOCAL_PWD_MAX_LEN];
}egsPwdInfo_t;


#define DOOR_LOGS_TABLE_NAME_STR  "accesslogs"
#define DOOR_LOGS_COLUMN_NUM  7
#define DOOR_LOGS_LIST_NUMS_MAX  200000
#define DOOR_LOGS_TABLE_NUMS_MAX  20
#define EGS_ITEM_LOGS_ID         "ID"
#define EGS_ITEM_LOGS_RELAY      "relay"
#define EGS_ITEM_LOGS_TYPE       "type"
#define EGS_ITEM_LOGS_RESULT     "result"
#define EGS_ITEM_LOGS_TIME       "time"
#define EGS_ITEM_LOGS_NAME       "name"
#define EGS_ITEM_LOGS_EXTRA      "extra"
#define DB_CREATE_ACCESS_LOGS_TABLE \
"CREATE TABLE IF NOT EXISTS "DOOR_LOGS_TABLE_NAME_STR" (\
    "EGS_ITEM_LOGS_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_LOGS_RELAY"     INTEGER,\
    "EGS_ITEM_LOGS_TYPE"      INTEGER,\
    "EGS_ITEM_LOGS_RESULT"    INTEGER,\
    "EGS_ITEM_LOGS_TIME"      INTEGER,\
    "EGS_ITEM_LOGS_NAME"      text,\
    "EGS_ITEM_LOGS_EXTRA"     text\
);"

typedef struct
{
    int32_t id;      
    int32_t relay;
    doorOpenType_e openType;
    doorOpenResult_e openResult;
    uint32_t openTime;
    char userName[EGS_USERNAME_MAX_LEN];
    char extra[EGS_EXTRA_DATA_LEN];
}doorLogsInfo_t;


#define EGS_PROFILE_TABLE_NAME_STR  "accessProfile"
#define EGS_PROFILE_LIST_NUMS_MAX  10
#define EGS_PROFILE_COLUMN_NUM  5
#define EGS_ITEM_PROFILE_ID         "ID"
#define EGS_ITEM_PROFILE_NAME       "name"
#define EGS_ITEM_PROFILE_DATE       "date"
#define EGS_ITEM_PROFILE_STIME      "stime"
#define EGS_ITEM_PROFILE_ETIME      "etime"


#define DB_CREATE_ACCESS_PROFILES_TABLE \
"CREATE TABLE IF NOT EXISTS "EGS_PROFILE_TABLE_NAME_STR" (\
    "EGS_ITEM_PROFILE_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_PROFILE_NAME"      text,\
    "EGS_ITEM_PROFILE_DATE"      text,\
    "EGS_ITEM_PROFILE_STIME"     text,\
    "EGS_ITEM_PROFILE_ETIME"     text\
);"

typedef struct
{
    int32_t id;
    char name[EGS_USERNAME_MAX_LEN];
    char date[EGS_EXTRA_DATA_LEN];
    char sTime[EGS_PROFILE_MAX_LEN];
    char eTime[EGS_PROFILE_MAX_LEN];
}egsProfileInfo_t;

typedef enum
{
    EGS_ACCESS_EXEC_SUCCESS = 0,
    EGS_ACCESS_EXEC_ERROR = -1,
    EGS_ACCESS_EXISTING = -2,
    EGS_ACCESS_FULL = -3,
    EGS_ACCESS_NO_EXISTING = -4,
    EGS_ACCESS_INVALID_INFO = -5,
    
}egsAccessResult_e;


/**
 * @brief 为了快速查询数据库，
 * PFM把数据库中所有的数据都取出来，
 * 让调用者自己去解析
 */
typedef struct
{
    char **table;   /*按行列排列的数据*/
    int32_t row;    /*数据库中的行数目*/
    int32_t column; /*数据库中的列数目*/
    char *erroMsg;  /*如果失败，存放失败原因*/  
}egsSearchResult_t;


extern sDB *sDbPtr;


/**
 * @brief 打开数据库
 * @param void
 * @return OK/ERROR
 */
status_t egsOpenDatabase();

status_t egsSubSearchInfoFree(subSearchInfo_t *subSearch);

/**
 *@brief 释放由contactSearch函数返回的结构体
 *@param contactSearchResult contactSearch返回的结构体地址
 */
void freeSearchResult(egsSearchResult_t *searchResult, sDB *pb);

/**
 * @brief 获取卡列表里面的总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsCardListTotalGet();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
egsAccessResult_e egsCardInfoGetByIndex(int32_t rowIndex, egsCardInfo_t *info);

/**
 * @brief 根据卡号获取卡信息
 * @param cardId 卡号
 * @param cardInfo 保存获取到的卡信息，可以为NULL
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
egsAccessResult_e egsCardInfoGetByCardId(char *cardId, egsCardInfo_t *cardInfo);

/**
 *@brief 取数据库中的数据。
 *@param searchType 以哪种目的查询
 *@return 从数据库中取到的信息
 */
egsSearchResult_t *egsCardInfoGetBySearchType(searchType_e searchType);

/**
 * @brief 添加卡信息
 * @param info 要添加的卡信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
egsAccessResult_e egsCardInfoAdd(egsCardInfo_t *info);

/**
 * @brief 根据卡的数据库索引更新卡信息
 * @param info 要更新的卡信息
 * @param id
 * @return 返回更新结果
 */
egsAccessResult_e egsCardInfoSetById(egsCardInfo_t *info, int32_t id);

/**
 * @brief 删除所有的卡信息
 * @param void
 * @return 返回执行结果
 */
egsAccessResult_e egsCardInfoDelAll();

/**
 * @brief 删除指定的卡信息
 * @param id
 * @return 返回执行结果
 */
egsAccessResult_e egsCardInfoDelById(int32_t id);



/**
 * @brief 获取访问权限个数
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsProfileListTotalGet();

/**
 * @brief 根据ID获取信息
 * @param id
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
egsAccessResult_e egsProfileInfoGetById(int32_t id, egsProfileInfo_t *info);

/**
 * @brief 更新权限信息
 * @param info 要更新的信息
 * @param id
 * @return 返回更新结果
 */
egsAccessResult_e egsProfileInfoSetById(egsProfileInfo_t *info, int32_t id);

/**
 * @brief 获取开门记录总的数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t doorLogsListTotalGet();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
egsAccessResult_e doorLogsInfoGetByIndex(int32_t rowIndex, doorLogsInfo_t *info);

/**
 * @brief 添加开门记录
 * @param info 要添加的开门信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
egsAccessResult_e doorLogsInfoAdd(doorLogsInfo_t *info);

/**
 * @brief 删除所有开门记录
 * @param void
 * @return 返回执行结果
 */
egsAccessResult_e doorLogsInfoDelAll();

/**
 * @brief 删除指定的开门记录
 * @param id
 * @return 返回执行结果
 */
egsAccessResult_e doorLogsInfoDelById(int32_t id);

#ifdef __cplusplus
}
#endif

#endif

