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
#include "sqlite3.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    EGS_DB_V1,
        
    /*
    1. 扩展新字段 refId 记录远端服务器标识 方便执行增删改查
    2. 将faceid 改为text存储
    */
    EGS_DB_V2, 

    /*
    1. 密码列表添加 位置号;
    */
    EGS_DB_V3,

    /*
    1. 添加新表 qrCode 保存虚拟卡号和唯一标识 refId
    */
    EGS_DB_V4, 
    EGS_DB_LATEST_VERSION = EGS_DB_V4, //当前egs.db的版本
}egsVersion_e;

#define FORMATNUM_MAX 5  //T1:方式带上年份的时间类别
#define CATEGORYNUM_MAX 4  //cron表达式时间类别
#define TIMELENGTH_MAX 100 //每个类别中时间的长短
#define WEEKLENGTH_MAX 7   //一周
#define MONTHLENGTH_MAX 31 //一个月

#define SDEV_DB_FILE_EGS       "egs.db"
#define SDEV_DB_FILE_EGS_BACK  "egs_back.db"

#define EGS_UPDATE_NUM 100

#define EGS_CARD_TABLE_NAME_STR  "egsCard"
#define EGS_CARD_LIST_NUMS_MAX  10000
#define EGS_CARD_COLUMN_BASE_NUM  10     //数据库最初始条目数

#define EGS_CARD_COLUMN_NUM  11
#define EGS_ITEM_CARD_ID          "ID"
#define EGS_ITEM_CARD_TYPE        "type"
#define EGS_ITEM_CARD_STATUS      "status"
#define EGS_ITEM_CARD_ISSUING     "issuing"
#define EGS_ITEM_CARD_TIMES       "times"
#define EGS_ITEM_CARD_RELAY       "relay"
#define EGS_ITEM_CARD_PROFILE     "profile"
#define EGS_ITEM_CARD_CARDID      "cardId"
#define EGS_ITEM_CARD_NAME        "name"
#define EGS_ITEM_CARD_SOURCE      "source"
#define EGS_ITEM_CARD_REF_ID      "refId"

#define EGS_ITEM_CARD_TYPE_DB_NUM        1
#define EGS_ITEM_CARD_STATUS_DB_NUM      2
#define EGS_ITEM_CARD_ISSUING_DB_NUM     3
#define EGS_ITEM_CARD_TIMES_DB_NUM       4
#define EGS_ITEM_CARD_RELAY_DB_NUM       5
#define EGS_ITEM_CARD_PROFILE_DB_NUM     6
#define EGS_ITEM_CARD_CARDID_DB_NUM      7
#define EGS_ITEM_CARD_NAME_DB_NUM        8
#define EGS_ITEM_CARD_SOURCE_DB_NUM      9
#define EGS_ITEM_CARD_REF_ID_DB_NUM      10

typedef enum
{
    EGS_ITEM_POS_CARD_ID = 0,
    EGS_ITEM_POS_CARD_TYPE,
    EGS_ITEM_POS_CARD_STATUS,
    EGS_ITEM_POS_CARD_ISSUING,
    EGS_ITEM_POS_CARD_TIMES,
    EGS_ITEM_POS_CARD_RELAY,
    EGS_ITEM_POS_CARD_PROFILE,
    EGS_ITEM_POS_CARD_CARDID,
    EGS_ITEM_POS_CARD_NAME,
    EGS_ITEM_POS_CARD_SOURCE,
    EGS_ITEM_POS_CARD_REF_ID,
    EGS_ITEM_POS_CARD_CMD,
    EGS_ITEM_POS_CARD_MAX,
}egsItemPositionCard_e;

#define DB_CREATE_ACCESS_CARD_TABLE \
"CREATE TABLE IF NOT EXISTS "EGS_CARD_TABLE_NAME_STR" (\
    "EGS_ITEM_CARD_ID"       INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_CARD_TYPE"     INTEGER,\
    "EGS_ITEM_CARD_STATUS"   INTEGER,\
    "EGS_ITEM_CARD_ISSUING"  INTEGER,\
    "EGS_ITEM_CARD_TIMES"    INTEGER,\
    "EGS_ITEM_CARD_RELAY"    INTEGER,\
    "EGS_ITEM_CARD_PROFILE"  text,\
    "EGS_ITEM_CARD_CARDID"   text,\
    "EGS_ITEM_CARD_NAME"     text,\
    "EGS_ITEM_CARD_SOURCE"   text,\
    "EGS_ITEM_CARD_REF_ID"   text\
);"

typedef struct
{
    int32_t id;
    egsCardType_e type;
    egsTableStatus_e status;
    time_t issuingTime;
    int32_t times;
    relayIndex_e relay;
    char profile[EGS_PROFILE_ARRAY_LEN];
    char cardId[EGS_CARD_NUMBER_MAX_LEN];
    char name[NAME_LEN_MAX];
    int32_t source;
    char refId[EGS_COMMENT_MAX_LEN];
}egsCardInfo_t;


#define EGS_PWD_TABLE_NAME_STR  "egsPwd"
#define EGS_PWD_LIST_NUMS_MAX  10000
#define EGS_PWD_COLUMN_BASE_NUM  11         //数据库最初始条目数

#define EGS_PWD_COLUMN_NUM  13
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
#define EGS_ITEM_PWD_SOURCE      "source"
#define EGS_ITEM_PWD_REF_ID      "refId"
#define EGS_ITEM_PWD_LOCATION    "location"

#define EGS_ITEM_PWD_TYPE_DB_NUM        1
#define EGS_ITEM_PWD_STATUS_DB_NUM      2
#define EGS_ITEM_PWD_ISSUING_DB_NUM     3
#define EGS_ITEM_PWD_TIMES_DB_NUM       4
#define EGS_ITEM_PWD_RELAY_DB_NUM       5
#define EGS_ITEM_PWD_PROFILE_DB_NUM     6
#define EGS_ITEM_PWD_NAME_DB_NUM        7
#define EGS_ITEM_PWD_NUMBER_DB_NUM      8
#define EGS_ITEM_PWD_PWD_DB_NUM         9
#define EGS_ITEM_PWD_SOURCE_DB_NUM      10
#define EGS_ITEM_PWD_REF_ID_DB_NUM      11
#define EGS_ITEM_PWD_LOCATION_DB_NUM    12

typedef enum
{
    EGS_ITEM_POS_PWD_ID = 0,
    EGS_ITEM_POS_PWD_TYPE,
    EGS_ITEM_POS_PWD_STATUS,
    EGS_ITEM_POS_PWD_ISSUING,
    EGS_ITEM_POS_PWD_TIMES,
    EGS_ITEM_POS_PWD_RELAY,
    EGS_ITEM_POS_PWD_PROFILE,
    EGS_ITEM_POS_PWD_NAME,
    EGS_ITEM_POS_PWD_NUMBER,
    EGS_ITEM_POS_PWD_PWD,
    EGS_ITEM_POS_PWD_SOURCE,
    EGS_ITEM_POS_PWD_REF_ID,
    EGS_ITEM_POS_PWD_LOCATION,
    EGS_ITEM_POS_PWD_CMD,
    EGS_ITEM_POS_PWD_MAX,
}egsItemPositionPwd_e;

#define DB_CREATE_ACCESS_PWD_TABLE \
"CREATE TABLE IF NOT EXISTS "EGS_PWD_TABLE_NAME_STR" (\
    "EGS_ITEM_PWD_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_PWD_TYPE"      INTEGER,\
    "EGS_ITEM_PWD_STATUS"    INTEGER,\
    "EGS_ITEM_PWD_ISSUING"   INTEGER,\
    "EGS_ITEM_PWD_TIMES"     INTEGER,\
    "EGS_ITEM_PWD_RELAY"     INTEGER,\
    "EGS_ITEM_PWD_PROFILE"   text,\
    "EGS_ITEM_PWD_NAME"      text,\
    "EGS_ITEM_PWD_NUMBER"    text,\
    "EGS_ITEM_PWD_PWD"       text,\
    "EGS_ITEM_PWD_SOURCE"    text,\
    "EGS_ITEM_PWD_REF_ID"    text,\
    "EGS_ITEM_PWD_LOCATION"  text\
);"

typedef struct
{
    int32_t id;
    egsPwdType_e type;                 /*密码类型     local or remote*/
    egsTableStatus_e status;           /*列表状态*/
    time_t issuingTime;                /*添加时间*/
    int32_t times;                     /*次数*/
    relayIndex_e relay;                  /*门锁*/
    char profile[EGS_PROFILE_ARRAY_LEN];
    char name[NAME_LEN_MAX];
    char location[EGS_NUMBER_MAX_LEN];
    char number[EGS_ALLNUMBER_MAX_LEN];
    char pwd[EGS_LOCAL_PWD_MAX_LEN];
    int32_t source;
    char refId[EGS_COMMENT_MAX_LEN];
}egsPwdInfo_t;

#define EGS_FACE_TABLE_NAME_STR  "egsFace"
#define EGS_FACE_LIST_NUMS_MAX   10000
#define EGS_FACE_COLUMN_BASE_NUM      11    //数据库最初始条目数

#define EGS_FACE_COLUMN_NUM      12
#define EGS_ITEM_FACE_ID          "ID"
#define EGS_ITEM_FACE_STATUS      "status"
#define EGS_ITEM_FACE_ISSUING     "issuing"
#define EGS_ITEM_FACE_TIMES       "times"
#define EGS_ITEM_FACE_RELAY       "relay"
#define EGS_ITEM_FACE_PROFILE     "profile"
#define EGS_ITEM_FACE_FACEID      "faceId"
#define EGS_ITEM_FACE_PICTURE     "picture"
#define EGS_ITEM_FACE_FEATURE     "feature"
#define EGS_ITEM_FACE_NAME        "name"
#define EGS_ITEM_FACE_SOURCE      "source"
#define EGS_ITEM_FACE_REF_ID      "refId"

#define EGS_ITEM_FACE_ID_DB_NUM          0
#define EGS_ITEM_FACE_STATUS_DB_NUM      1
#define EGS_ITEM_FACE_ISSUING_DB_NUM     2
#define EGS_ITEM_FACE_TIMES_DB_NUM       3
#define EGS_ITEM_FACE_RELAY_DB_NUM       4
#define EGS_ITEM_FACE_PROFILE_DB_NUM     5
#define EGS_ITEM_FACE_FACEID_DB_NUM      6
#define EGS_ITEM_FACE_PICTURE_DB_NUM     7
#define EGS_ITEM_FACE_FEATURE_DB_NUM     8
#define EGS_ITEM_FACE_NAME_DB_NUM        9
#define EGS_ITEM_FACE_SOURCE_DB_NUM      10
#define EGS_ITEM_FACE_REF_ID_DB_NUM      11

typedef enum
{
    EGS_ITEM_POS_FACE_ID = 0,
    EGS_ITEM_POS_FACE_STATUS,
    EGS_ITEM_POS_FACE_ISSUING,
    EGS_ITEM_POS_FACE_TIMES,
    EGS_ITEM_POS_FACE_RELAY,
    EGS_ITEM_POS_FACE_PROFILE,
    EGS_ITEM_POS_FACE_FACEID,
    EGS_ITEM_POS_FACE_PICTURE,
    EGS_ITEM_POS_FACE_FEATURE,
    EGS_ITEM_POS_FACE_NAME,
    EGS_ITEM_POS_FACE_SOURCE,
    EGS_ITEM_POS_FACE_REF_ID,
    EGS_ITEM_POS_FACE_CMD,
    EGS_ITEM_POS_FACE_MAX,
}egsItemPositionFace_e;


#define DB_CREATE_ACCESS_FACE_TABLE \
"CREATE TABLE IF NOT EXISTS "EGS_FACE_TABLE_NAME_STR" (\
    "EGS_ITEM_FACE_ID"       INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_FACE_STATUS"   INTEGER,\
    "EGS_ITEM_FACE_ISSUING"  INTEGER,\
    "EGS_ITEM_FACE_TIMES"    INTEGER,\
    "EGS_ITEM_FACE_RELAY"    INTEGER,\
    "EGS_ITEM_FACE_PROFILE"  text,\
    "EGS_ITEM_FACE_FACEID"   text,\
    "EGS_ITEM_FACE_PICTURE"  text,\
    "EGS_ITEM_FACE_FEATURE"  text,\
    "EGS_ITEM_FACE_NAME"     text,\
    "EGS_ITEM_FACE_SOURCE"   text,\
    "EGS_ITEM_FACE_REF_ID"   text\
);"

typedef struct
{
    int32_t id;
    egsTableStatus_e status;
    time_t issuingTime;
    int32_t times;
    relayIndex_e relay;
    char profile[EGS_PROFILE_ARRAY_LEN];
    uint64_t faceId;
    char picturePath[FILE_PATH_LEN_MAX];
    char featurePath[FILE_PATH_LEN_MAX];
    char name[NAME_LEN_MAX];
    int32_t source;
    char refId[EGS_BUFFER_LEN_32_BYTES];
}egsFaceInfo_t;

#define EGS_PROFILE_TABLE_NAME_STR  "egsProfile"
#define EGS_PROFILE_LIST_NUMS_MAX  100
#define EGS_PROFILE_COLUMN_BASE_NUM  8      //数据库最初始条目数

#define EGS_PROFILE_COLUMN_NUM  9
#define EGS_ITEM_PROFILE_ID         "ID"
#define EGS_ITEM_PROFILE_TYPE       "type"
#define EGS_ITEM_PROFILE_NAME       "name"
#define EGS_ITEM_PROFILE_DATE       "date"
#define EGS_ITEM_PROFILE_STIME      "stime"
#define EGS_ITEM_PROFILE_ETIME      "etime"
#define EGS_ITEM_PROFILE_ISSUING    "issuing"
#define EGS_ITEM_PROFILE_SOURCE     "source"
#define EGS_ITEM_PROFILE_REF_ID     "refId"


typedef enum
{
    EGS_ITEM_POS_PROFILE_ID = 0,
    EGS_ITEM_POS_PROFILE_TYPE,
    EGS_ITEM_POS_PROFILE_NAME,
    EGS_ITEM_POS_PROFILE_DATE,
    EGS_ITEM_POS_PROFILE_STIME,
    EGS_ITEM_POS_PROFILE_ETIME,
    EGS_ITEM_POS_PROFILE_ISSUING,
    EGS_ITEM_POS_PROFILE_SOURCE,
    EGS_ITEM_POS_PROFILE_REF_ID,
    EGS_ITEM_POS_PROFILE_CMD,
    EGS_ITEM_POS_PROFILE_MAX,
}egsItemPositionProfile_e;

#define DB_CREATE_ACCESS_PROFILES_TABLE \
"CREATE TABLE IF NOT EXISTS "EGS_PROFILE_TABLE_NAME_STR" (\
    "EGS_ITEM_PROFILE_ID"        INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_PROFILE_TYPE"      INTEGER,\
    "EGS_ITEM_PROFILE_ISSUING"   INTEGER,\
    "EGS_ITEM_PROFILE_NAME"      text,\
    "EGS_ITEM_PROFILE_DATE"      text,\
    "EGS_ITEM_PROFILE_STIME"     text,\
    "EGS_ITEM_PROFILE_ETIME"     text,\
    "EGS_ITEM_PROFILE_SOURCE"    text,\
    "EGS_ITEM_PROFILE_REF_ID"    text\
);"

typedef struct
{
    int32_t id;
    egsProfileRepeatType_e type;
    time_t issuingTime;                /*添加时间*/
    char name[NAME_LEN_MAX];
    char date[IM_EXTRA_DATA_LEN];
    char sTime[EGS_TIME_MAX_LEN];
    char eTime[EGS_TIME_MAX_LEN];
    int32_t source;
    char refId[EGS_COMMENT_MAX_LEN];
}egsProfileInfo_t;

#define EGS_PERSON_TABLE_NAME_STR  "egsPerson"
#define EGS_PERSON_LIST_NUMS_MAX   10000
#define EGS_PERSON_COLUMN_BASE_NUM      5       //数据库最初始条目数

#define EGS_PERSON_COLUMN_NUM      5
#define EGS_ITEM_PERSON_ID         "ID"
#define EGS_ITEM_PERSON_REF_ID     "refId"
#define EGS_ITEM_PERSON_NAME       "name"
#define EGS_ITEM_PERSON_ISSUING    "issuing"
#define EGS_ITEM_PERSON_ADDRESS    "address"

typedef enum
{
    EGS_ITEM_POS_PERSON_ID = 0,
    EGS_ITEM_POS_PERSON_REF_ID,
    EGS_ITEM_POS_PERSON_NAME,
    EGS_ITEM_POS_PERSON_ISSUING,
    EGS_ITEM_POS_PERSON_ADDRESS,
}egsItemPositionPerson_e;


#define DB_CREATE_ACCESS_PERSON_TABLE \
"CREATE TABLE IF NOT EXISTS "EGS_PERSON_TABLE_NAME_STR" (\
    "EGS_ITEM_PERSON_ID"       INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_PERSON_ISSUING"  INTEGER,\
    "EGS_ITEM_PERSON_REF_ID"   text,\
    "EGS_ITEM_PERSON_NAME"     text,\
    "EGS_ITEM_PERSON_ADDRESS"  text\
);"

typedef struct
{
    int32_t id;
    char refId[EGS_COMMENT_MAX_LEN];
    char name[NAME_LEN_MAX];
    time_t issuingTime;
    char address[EGS_BUFFER_LEN_128_BYTES];
}egsPersonInfo_t;

#define EGS_QRCODE_TABLE_NAME_STR   "egsQrCode"
#define EGS_QRCODE_LIST_NUMS_MAX    10000
#define EGS_QRCODE_COLUMN_BASE_NUM       4          //数据库最初始条目数

#define EGS_QRCODE_COLUMN_NUM       4
#define EGS_ITEM_QRCODE_ID          "ID"
#define EGS_ITEM_QRCODE_REF_ID      "refId"
#define EGS_ITEM_QRCODE_CARDNUMBER  "cardNumber"
#define EGS_ITEM_QRCODE_ISSUING     "issuing"

typedef enum
{
    EGS_ITEM_POS_QRCODE_ID = 0,
    EGS_ITEM_POS_QRCODE_REF_ID,
    EGS_ITEM_POS_QRCODE_CARDNUMBER,
    EGS_ITEM_POS_QRCODE_ISSUING,
}egsItemPositionQrCode_e;


#define DB_CREATE_ACCESS_QRCODE_TABLE \
"CREATE TABLE IF NOT EXISTS "EGS_QRCODE_TABLE_NAME_STR" (\
    "EGS_ITEM_QRCODE_ID"         INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_QRCODE_ISSUING"    INTEGER,\
    "EGS_ITEM_QRCODE_REF_ID"     text,\
    "EGS_ITEM_QRCODE_CARDNUMBER" text\
);"

typedef struct
{
    int32_t id;
    char refId[EGS_COMMENT_MAX_LEN];
    char cardNumber[EGS_CARD_NUMBER_MAX_LEN];
    time_t issuingTime;
}egsQrCodeInfo_t;

extern sDB *sDbPtr;


/**
 * @brief 打开数据库
 * @param void
 * @return OK/ERROR
 */
status_t egsOpenDatabase();

status_t egsSubSearchInfoFree(subSearchInfo_t *subSearch);

void egsSearchResultFree(sDbResult_t *searchResult);


/**
 * @brief 获取卡列表里面的总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsCardListTotalGet();

sDbResult_t *egsCardInfoSearch(int32_t limitNums, int32_t offset);
/**
 * @brief 通过关键字查找卡表
 * 
 * @param type 查找类型
 * @param value 查找关键字
 * @param limitNums 获取条数
 * @param offset 偏移量
 * @return sDbResult_t* 
 */
sDbResult_t *egsCardInfoQuery(char *type,char *value,int32_t *total,int32_t limitNums, int32_t offset);

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsCardInfoGetByIndex(int32_t rowIndex, egsCardInfo_t *info);

/**
 * @brief 根据卡号获取卡信息
 * @param cardId 卡号
 * @param cardInfo 保存获取到的卡信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsCardInfoGetByCardId(char *cardId, egsCardInfo_t *cardInfo, int32_t exceptId);


/**
 * @brief 添加卡信息
 * @param info 要添加的卡信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
imTableExecResult_e egsCardInfoAdd(egsCardInfo_t *info);

/**
 * @brief 根据卡的数据库索引更新卡信息
 * @param info 要更新的卡信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsCardInfoSetById(egsCardInfo_t *info, int32_t id);

/**
 * @brief 删除所有的卡信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsCardInfoDelAll();

/**
 * @brief 删除指定的卡信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsCardInfoDelById(int32_t id);



/**
 * @brief 获取访问权限个数
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsProfileListTotalGet();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsProfileInfoGetByIndex(int32_t rowIndex, egsProfileInfo_t *info);

sDbResult_t *egsProfileInfoSearch(int32_t limitNums, int32_t offset);

/**
 * @brief 根据ID获取信息
 * @param id
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
imTableExecResult_e egsProfileInfoGetById(int32_t id, egsProfileInfo_t *info);

/**
 * @brief 根据名字获取信息
 * @param name
 * @param info 保存获取到的信息
 * @param exceptId 此id不匹配，-1 无效
 * @return OK/ERROR
 */
imTableExecResult_e egsProfileInfoGetByName(char *name, egsProfileInfo_t *info, int32_t exceptId);

/**
 * @brief 更新权限信息
 * @param info 要更新的信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsProfileInfoSetById(egsProfileInfo_t *info, int32_t id);


/**
 * @brief 添加profile信息
 * @param info 要添加的profile信息
 * @return 返回错误码
 */
imTableExecResult_e egsProfileInfoAdd(egsProfileInfo_t *info);

/**
 * @brief 删除所有的信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsProfileInfoDelAll();

/**
 * @brief 删除指定的信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsProfileInfoDelById(int32_t id);

/**
 * @brief 删除指定的信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsProfileInfoDelById(int32_t id);

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t egsPwdListTotalGet();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsPwdInfoGetByIndex(int32_t rowIndex, egsPwdInfo_t *info);

sDbResult_t *egsPwdInfoSearch(int32_t limitNums, int32_t offset);
/**
 * @brief 根据网页提供的关键字搜索满足条件的密码信息
 * 
 * @param type 网页搜索类型
 * @param value 关键字
 * @param total 返回数据的总数
 * @param limitNums 获取条数
 * @param offset 偏移量
 * @return sDbResult_t* 
 */
sDbResult_t *egsPwdInfoQuery(char *type,char *value,int32_t *total,int32_t limitNums, int32_t offset);
/**
 * @brief 根据密码获取卡信息
 * @param pwd 密码
 * @param pwdInfo 保存获取到的密码信息，可以为NULL
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsPwdInfoGetByPwd(char *pwd, egsPwdInfo_t *pwdInfo);

/**
 * @brief 根据本地输入获取密码信息
 * @param pwd 密码
 * @param pwdInfo 保存获取到的密码信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsLocalPwdInfoGet(char *pwd, egsPwdInfo_t *pwdInfo, int exceptId);


/**
 * @brief 根据远端输入获取密码信息
 * @param pwd 密码
 * @param pwdInfo 保存获取到的密码信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsRemotePwdInfoGet(char *pwd, char *number, egsPwdInfo_t *pwdInfo, int32_t exceptId);


/**
 * @brief 添加卡信息
 * @param info 要添加的密码信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
imTableExecResult_e egsPwdInfoAdd(egsPwdInfo_t *info);

/**
 * @brief 根据密码的数据库索引更新卡信息
 * @param info 要更新的密码信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsPwdInfoSetById(egsPwdInfo_t *info, int32_t id);

/**
 * @brief 删除所有的密码信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsPwdInfoDelAll();

/**
 * @brief 删除指定的密码信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsPwdInfoDelById(int32_t id);

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t egsFaceListTotalGet();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsFaceInfoGetByIndex(int32_t rowIndex, egsFaceInfo_t *info);

sDbResult_t *egsFaceInfoSearch(int32_t limitNums, int32_t offset);
/**
 * @brief 根据网页提供的关键字搜索满足条件的密码信息
 * 
 * @param value 关键字
 * @param total 返回数据的总数
 * @param limitNums 获取条数
 * @param offset 偏移量
 * @return sDbResult_t* 
 */
sDbResult_t *egsFaceInfoQuery(char *value,int32_t *total,int32_t limitNums, int32_t offset);
/**
 * @brief 根据卡号获取人脸信息
 * @param faceId 
 * @param info 保存获取到的信息，可以为NULL
 * @return 错误码
 */
imTableExecResult_e egsFaceInfoGetByFaceId(uint64_t faceId, egsFaceInfo_t *info);

/**
 * @brief 添加人脸信息
 * @param info 要添加的人脸信息
 * @return 错误码
 */
imTableExecResult_e egsFaceInfoAdd(egsFaceInfo_t *info);

/**
 * @brief 根据数据库索引更新人脸信息
 * @param info 要更新的人脸信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsFaceInfoSetById(egsFaceInfo_t *info, int32_t id);

imTableExecResult_e egsFaceInfoGetById(int32_t id, egsFaceInfo_t *info);

/**
 * @brief 删除所有的人脸信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsFaceInfoDelAll();

/**
 * @brief 删除指定的人脸信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsFaceInfoDelById(int32_t id);


imTableExecResult_e egsDbTableClear(char *tableName);

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t egsPersonListTotalGet();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsPersonInfoGetByIndex(int32_t rowIndex, egsPersonInfo_t *info);

sDbResult_t *egsPersonInfoSearch(int32_t limitNums, int32_t offset);

/**
 * @brief 添加人员信息
 * @param info 要添加的人脸信息
 * @return 错误码
 */
imTableExecResult_e egsPersonInfoAdd(egsPersonInfo_t *info);

/**
 * @brief 删除所有的人员信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsPersonInfoDelAll();

/**
 * @brief 删除指定的人员信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsPersonInfoDelById(int32_t id);

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t egsQrCodeListTotalGet();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsQrCodeInfoGetByIndex(int32_t rowIndex, egsQrCodeInfo_t *info);

sDbResult_t *egsQrCodeInfoSearch(int32_t limitNums, int32_t offset);

/**
 * @brief 添加二维码信息
 * @param info 要添加的人脸信息
 * @return 错误码
 */
imTableExecResult_e egsQrCodeInfoAdd(egsQrCodeInfo_t *info);

/**
 * @brief 根据虚拟卡号获取refid
 * @param cardNumber 虚拟卡号
 * @return 错误码
 */
int32_t egsQrCodeGetRefIdByCardNumber(char *cardNumber,char *refIdStr);

/**
 * @brief 根据虚拟卡号获取id
 * @param cardNumber 虚拟卡号
 * @return 错误码
 */
int32_t egsQrCodeGetIDByCardNumber(char *cardNumberStr);

/**
 * @brief 删除所有的二维码信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsQrCodeInfoDelAll();

/**
 * @brief 删除指定的二维码信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsQrCodeInfoDelById(int32_t id);

int32_t egsDeleteDatabase();

bool_t egsTimeProfileCheck(const char* timeGroup);
imTableExecResult_e egsFaceUpdateInsertInit(sqlite3_stmt **stmt);
imTableExecResult_e egsFaceUpdateInsertProcess(sqlite3_stmt* stmt,char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos);
imTableExecResult_e egsFaceUpdateInsertDestroy(sqlite3_stmt* stmt);

imTableExecResult_e egsCardUpdateInsertInit(sqlite3_stmt **stmt);
imTableExecResult_e egsCardUpdateInsertProcess(sqlite3_stmt* stmt,char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos);
imTableExecResult_e egsCardUpdateInsertDestroy(sqlite3_stmt* stmt);

imTableExecResult_e egsPwdUpdateInsertInit(sqlite3_stmt **stmt);
imTableExecResult_e egsPwdUpdateInsertProcess(sqlite3_stmt* stmt,char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos);
imTableExecResult_e egsPwdUpdateInsertDestroy(sqlite3_stmt* stmt);
#ifdef __cplusplus
}
#endif

#endif

