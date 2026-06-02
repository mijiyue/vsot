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
    /*
    1. 将face，card，pwd, qr,person表整合成为一个
    */
    EGS_DB_V5,
    /*
    1.添加蓝牙开门用户ID
    */
    EGS_DB_V6,
    /*
    1.添加楼层权限
    */
    EGS_DB_V7,
    EGS_DB_LATEST_VERSION = EGS_DB_V7, //当前egs.db的版本
}egsVersion_e;

typedef enum
{
    EGS_ITEM_TYPE_CARD = 0,
    EGS_ITEM_TYPE_PWD,
    EGS_ITEM_TYPE_FACE,
    EGS_ITEM_TYPE_PERSON,
    EGS_ITEM_TYPE_QRCODE,
    EGS_ITEM_TYPE_PROFILE,
    EGS_ITEM_TYPE_SUMMARY,
    EGS_ITEM_TYPE_MAX,
}egsItemType_e;

typedef struct
{
    int32_t total;
    bool_t findMap;
    columnValue_t *columnValueList;
    int32_t backUpColumn;
    sDB *backDbPtr;
    int32_t column;
    egsItemType_e type;
    char* tableName;
    
}egsTransferInfo_t;

typedef enum
{
    EGS_ITEM_MAP_NAME = 0,
    EGS_ITEM_MAP_STATUS,
    EGS_ITEM_MAP_TIMES,
    EGS_ITEM_MAP_RELAY,
    EGS_ITEM_MAP_PROFILE,
    EGS_ITEM_MAP_ISSUING,
    EGS_ITEM_MAP_SOURCE,
    EGS_ITEM_MAP_REF_ID,
    EGS_ITEM_MAP_OWNER,
    EGS_ITEM_MAP_CARDTYPE,
    EGS_ITEM_MAP_CARDID,
    EGS_ITEM_MAP_PWDTYPE,
    EGS_ITEM_MAP_NUMBER,
    EGS_ITEM_MAP_SEC_NUMBER,
    EGS_ITEM_MAP_PWD,
    EGS_ITEM_MAP_LOCATION,
    EGS_ITEM_MAP_ADDRESS = EGS_ITEM_MAP_LOCATION,
    EGS_ITEM_MAP_FACE_ID,
    EGS_ITEM_MAP_PICTURE,
    EGS_ITEM_MAP_FREATURE,
    EGS_ITEM_MAP_QRNUMBER,
    EGS_ITEM_MAP_BLUETOOTH_USR_ID,
    EGS_ITEM_MAP_FLOOR_ACCESS,
    EGS_ITEM_MAP_MAX,
}newWatchMap_e;


#define FORMATNUM_MAX 5  //T1:方式带上年份的时间类别
#define CATEGORYNUM_MAX 4  //cron表达式时间类别
#define TIMELENGTH_MAX 100 //每个类别中时间的长短
#define WEEKLENGTH_MAX 7   //一周
#define MONTHLENGTH_MAX 31 //一个月

#define SDEV_DB_FILE_EGS       "egs.db"
#define SDEV_DB_FILE_EGS_BACK  "egs_back.db"

#define EGS_UPDATE_NUM 100

#define EGS_PERSON_LIST_NUMS_MAX  10000
#define EGS_COLUMN_BASE_NUM  21     //数据库最初始条目数

#define EGS_SUMMARY_COLUMN_NUM  23
#define EGS_SUMMARY_COLUMN_NUM_V6  22
#define EGS_TABLE_NAME_STR  "egsSummary"

#define EGS_ITEM_PERSON_ID          "ID"
#define EGS_ITEM_PERSON_NAME        "name"
#define EGS_ITEM_PERSON_STATUS      "status"
#define EGS_ITEM_PERSON_TIMES       "times"
#define EGS_ITEM_PERSON_RELAY       "relay"
#define EGS_ITEM_PERSON_PROFILE     "profile"
#define EGS_ITEM_PERSON_ISSUING     "issuing"
#define EGS_ITEM_PERSON_SOURCE      "source"
#define EGS_ITEM_PERSON_REF_ID      "refId"
#define EGS_ITEM_PERSON_OWNER       "owner"
/*card*/
#define EGS_ITEM_PERSON_CARD_TYPE   "cardType"
#define EGS_ITEM_PERSON_CARDID      "cardId"
/*pwd*/
#define EGS_ITEM_PERSON_PWD_TYPE    "pwdType"
#define EGS_ITEM_PERSON_NUMBER      "number"
#define EGS_ITEM_PERSON_SEC_NUMBER  "secNumber"
#define EGS_ITEM_PERSON_PWD         "pwd"
#define EGS_ITEM_PERSON_LOCATION    "location"
/*face*/
#define EGS_ITEM_PERSON_FACEID      "faceId"
#define EGS_ITEM_PERSON_PICTURE     "picture"
#define EGS_ITEM_PERSON_FEATURE     "feature"
/*qrcode*/
#define EGS_ITEM_PERSON_QR_NUMBER   "qrNumber"
/*bluetooth*/
#define EGS_ITEM_PERSON_BLUETOOTH_USR_ID "bluetoothUsrId"
/**/
#define EGS_ITEM_PERSON_FLOOR_ACCESS   "floorAccess"

#define EGS_ITEM_PERSON_ID_DB_NUM          0
#define EGS_ITEM_PERSON_NAME_DB_NUM        1
#define EGS_ITEM_PERSON_STATUS_DB_NUM      2
#define EGS_ITEM_PERSON_TIMES_DB_NUM       3
#define EGS_ITEM_PERSON_RELAY_DB_NUM       4
#define EGS_ITEM_PERSON_PROFILE_DB_NUM     5
#define EGS_ITEM_PERSON_ISSUING_DB_NUM     6
#define EGS_ITEM_PERSON_SOURCE_DB_NUM      7
#define EGS_ITEM_PERSON_REF_ID_DB_NUM      8
#define EGS_ITEM_PERSON_OWNER_DB_NUM       9
/*card*/
#define EGS_ITEM_PERSON_CARD_TYPE_DB_NUM   10
#define EGS_ITEM_PERSON_CARDID_DB_NUM      11
/*pwd*/
#define EGS_ITEM_PERSON_PWD_TYPE_DB_NUM    12
#define EGS_ITEM_PERSON_NUMBER_DB_NUM      13
#define EGS_ITEM_PERSON_SEC_NUMBER_DB_NUM  14
#define EGS_ITEM_PERSON_PWD_DB_NUM         15
#define EGS_ITEM_PERSON_LOCATION_DB_NUM    16
/*face*/
#define EGS_ITEM_PERSON_FACEID_DB_NUM      17
#define EGS_ITEM_PERSON_PICTURE_DB_NUM     18
#define EGS_ITEM_PERSON_FEATURE_DB_NUM     19
/*qrcode*/
#define EGS_ITEM_PERSON_QR_NUMBER_DB_NUM   20
/*bluetooth*/
#define EGS_ITEM_PERSON_BLUETOOTH_USR_ID_DB_NUM   21
/*floors*/
#define EGS_ITEM_PERSON_FLOORS_DB_NUM      22

#define EGS_HTTP_SEND_NUM   100
#define EGS_HTTP_SEND_SIZE  (sizeof(egsSummaryInfo_t) * (EGS_HTTP_SEND_NUM + 4))
#define EGS_HTTP_EXPORT_FACELIST_NUM_MAX     30

#define DB_CREATE_ACCESS_TABLE \
"CREATE TABLE IF NOT EXISTS "EGS_TABLE_NAME_STR" (\
    "EGS_ITEM_PERSON_ID"       INTEGER PRIMARY KEY AUTOINCREMENT,\
    "EGS_ITEM_PERSON_NAME"     text,\
    "EGS_ITEM_PERSON_STATUS"   INTEGER,\
    "EGS_ITEM_PERSON_TIMES"  INTEGER,\
    "EGS_ITEM_PERSON_RELAY"  INTEGER,\
    "EGS_ITEM_PERSON_PROFILE"    text,\
    "EGS_ITEM_PERSON_ISSUING"    INTEGER,\
    "EGS_ITEM_PERSON_SOURCE"     INTEGER,\
    "EGS_ITEM_PERSON_REF_ID"     text,\
    "EGS_ITEM_PERSON_OWNER"      text,\
    "EGS_ITEM_PERSON_CARD_TYPE"  INTEGER,\
    "EGS_ITEM_PERSON_CARDID"     text,\
    "EGS_ITEM_PERSON_PWD_TYPE"   INTEGER,\
    "EGS_ITEM_PERSON_NUMBER"     text,\
    "EGS_ITEM_PERSON_SEC_NUMBER" text,\
    "EGS_ITEM_PERSON_PWD"        text,\
    "EGS_ITEM_PERSON_LOCATION"   text,\
    "EGS_ITEM_PERSON_FACEID"     text,\
    "EGS_ITEM_PERSON_PICTURE"    text,\
    "EGS_ITEM_PERSON_FEATURE"    text,\
    "EGS_ITEM_PERSON_QR_NUMBER"  text,\
    "EGS_ITEM_PERSON_BLUETOOTH_USR_ID"  text,\
    "EGS_ITEM_PERSON_FLOOR_ACCESS"  text\
);"

typedef enum
{
    EGS_ITEM_POS_ID = 0,
    EGS_ITEM_POS_NAME,
    EGS_ITEM_POS_STATUS,
    EGS_ITEM_POS_TIMES,
    EGS_ITEM_POS_RELAY,
    EGS_ITEM_POS_PROFILE,
    EGS_ITEM_POS_ISSUING,
    EGS_ITEM_POS_SOURCE,
    EGS_ITEM_POS_REF_ID,
    EGS_ITEM_POS_OWNER,
    EGS_ITEM_POS_CARDTYPE,
    EGS_ITEM_POS_CARDID,
    EGS_ITEM_POS_PWDTYPE,
    EGS_ITEM_POS_NUMBER,
    EGS_ITEM_POS_SEC_NUMBER,
    EGS_ITEM_POS_PWD,
    EGS_ITEM_POS_LOCATION,
    EGS_ITEM_POS_FACEID,
    EGS_ITEM_POS_PICTURE,
    EGS_ITEM_POS_FEATURE,
    EGS_ITEM_POS_QRNUMBER,
    EGS_ITEM_POS_BLUETOOTH_USR_ID,
    EGS_ITEM_POS_CMD,
    EGS_ITEM_POS_FLOORS,
    EGS_ITEM_POS_MAX,
}egsItemPosition_e;


typedef struct
{
    int32_t id;
    char name[NAME_LEN_MAX];
    egsTableStatus_e status;
    int32_t times;
    relayIndex_e relay;
    char profile[EGS_PROFILE_ARRAY_LEN];
    time_t issuingTime;
    int32_t source;
    char refId[EGS_COMMENT_MAX_LEN];
    char ownerId[EGS_NUMBER_MAX_LEN];
    egsCardType_e cardType;
    char cardId[EGS_CARD_NUMBER_MAX_LEN];
    egsPwdType_e pwdType;                 /*密码类型     local or remote*/
    char number[EGS_NUMBER_MAX_LEN];
    char secNumber[EGS_ALLNUMBER_MAX_LEN];
    char pwd[EGS_LOCAL_PWD_MAX_LEN];
    char location[EGS_NUMBER_MAX_LEN];
    uint64_t faceId;
    char picturePath[FILE_PATH_LEN_MAX];
    char featurePath[FILE_PATH_LEN_MAX];
    char qrNumber[EGS_CARD_NUMBER_MAX_LEN];
    char bluetoothUsrId[EGS_NUMBER_MAX_LEN];
    char floorAccess[EGS_FLOOR_ACCESS_MAX_LEN];
}egsSummaryInfo_t;


#define EGS_CARD_TABLE_NAME_STR  "egsCard"
#define EGS_CARD_COLUMN_BASE_NUM  10     //数据库最初始条目数
#define EGS_CARD_COLUMN_NUM  11

#define EGS_PWD_TABLE_NAME_STR  "egsPwd"
#define EGS_PWD_COLUMN_BASE_NUM  11         //数据库最初始条目数
#define EGS_PWD_COLUMN_NUM  13

#define EGS_PERSON_TABLE_NAME_STR  "egsPerson"
#define EGS_PERSON_COLUMN_NUM      5
#define EGS_ITEM_PERSON_ADDRESS    "address"

#define EGS_QRCODE_TABLE_NAME_STR   "egsQrCode"
#define EGS_QRCODE_COLUMN_NUM       4
#define EGS_ITEM_QRCODE_CARDNUMBER  "cardNumber"

#define EGS_FACE_TABLE_NAME_STR  "egsFace"
#define EGS_FACE_LIST_NUMS_MAX   10000
#define EGS_FACE_COLUMN_BASE_NUM      11    //数据库最初始条目数
#define EGS_FACE_COLUMN_NUM      12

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
sDbResult_t *egsPwdInfoSearch(int32_t limitNums, int32_t offset);
sDbResult_t *egsFaceInfoSearch(int32_t limitNums, int32_t offset);
sDbResult_t *egsPersonInfoSearch(int32_t limitNums, int32_t offset);
sDbResult_t *egsPersonInfoSearch(int32_t limitNums, int32_t offset);
sDbResult_t *egsQrCodeInfoSearch(int32_t limitNums, int32_t offset);
/**
 * @brief 获取整合列表里面的总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsSummaryListTotalGet();

sDbResult_t *egsSummaryInfoSearch(int32_t limitNums, int32_t offset);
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
 * @brief 根据用户ID获取信息
 * @param bluetoothUsrId 卡号
 * @param cardInfo 保存获取到的卡信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsBluetoothInfoGetById(char *bluetoothUsrId, egsSummaryInfo_t *cardInfo, int32_t exceptId);

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsSummaryInfoGetByIndex(int32_t rowIndex, egsSummaryInfo_t *info);

/**
 * @brief 根据卡号获取卡信息
 * @param cardId 卡号
 * @param cardInfo 保存获取到的卡信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsCardInfoGetByCardId(char *cardId, egsSummaryInfo_t *cardInfo, int32_t exceptId);

/**
 * @brief 添加卡信息
 * @param info 要添加的卡信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
imTableExecResult_e egsSummaryInfoAdd(egsSummaryInfo_t *info);

/**
 * @brief 根据卡的数据库索引更新卡信息
 * @param info 要更新的卡信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsSummaryInfoSetById(egsSummaryInfo_t *info, int32_t id);

sDbResult_t *egsDbInfoGet(char *searchType, char *searchValue);

status_t egsSummaryGetInfoToList(columnValue_t *columnValueList, egsSummaryInfo_t *info);

imTableExecResult_e egsSummaryInfoIsNotExist(egsSummaryInfo_t *info, int32_t id);

imTableExecResult_e egsSummaryInfoDelWithConditions(deleteCondition_t info);

char* egsSummaryRefldGetById(int32_t id);

int32_t egsSummaryGetIDByRefId(char *refId);

imTableExecResult_e egsSummaryInfoGetById(int32_t id, egsSummaryInfo_t *info);

imTableExecResult_e egsSummaryInfoGetByRefId(char *refId, egsSummaryInfo_t *info, int32_t exceptId);

sDbResult_t *egsPwdInfoSearch(int32_t limitNums, int32_t offset);

/**
 * @brief 删除所有开门信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsSummaryInfoDelAll();

/**
 * @brief 删除所有开门信息(服务器除外)
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsSummaryInfoDelAllFilterServer();

/**
 * @brief 删除指定的卡信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsSummaryInfoDelById(int32_t id);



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
 * @brief 根据网页提供的关键字搜索满足条件的人员信息
 * 
 * @param type 网页搜索类型
 * @param value 关键字
 * @param total 返回数据的总数
 * @param limitNums 获取条数
 * @param offset 偏移量
 * @return sDbResult_t* 
 */
sDbResult_t *egsPersonInfoQuery(char *type,char *value,int32_t *total,int32_t limitNums, int32_t offset);
/**
 * @brief 根据密码获取卡信息
 * @param pwd 密码
 * @param pwdInfo 保存获取到的密码信息，可以为NULL
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsPwdInfoGetByPwd(char *pwd, egsSummaryInfo_t *pwdInfo);

/**
 * @brief 根据本地输入获取密码信息
 * @param pwd 密码
 * @param pwdInfo 保存获取到的密码信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsLocalPwdInfoGet(char *pwd, egsSummaryInfo_t *pwdInfo, int exceptId);


/**
 * @brief 根据远端输入获取密码信息
 * @param pwd 密码
 * @param pwdInfo 保存获取到的密码信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsRemotePwdInfoGet(char *pwd, char *number, egsSummaryInfo_t *pwdInfo, int32_t exceptId);

/**
 * @brief 根据faceid获取人脸信息
 * @param faceId 
 * @param info 保存获取到的信息，可以为NULL
 * @return 错误码
 */
imTableExecResult_e egsFaceInfoGetByFaceId(uint64_t faceId, egsSummaryInfo_t *info, int32_t exceptId);

imTableExecResult_e egsDbTableClear(char *tableName);

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t egsPersonListTotalGet();

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t egsQrCodeListTotalGet();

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
 * @brief 删除图片以及特征值,并通知device移除
 * @param id 指定数据库id的图片信息 ，如果为-1 表示删除全部
 * @return OK/ERROR
 */
status_t egsFacePicRemove(int32_t id);
/**
 * @brief 仅删除 summary 中 source 为 EGS_SOURCE >= 100 的人脸图与特征
 */
status_t egsFacePicRemoveSourceServer(void);
status_t egsFaceAdd(uint64_t faceId, char *picPath);

status_t egsFaceFeatureLoadBySqlStr();

int32_t egsDeleteDatabase();

bool_t egsTimeProfileCheck(const char* timeGroup);
status_t egsSummaryUploadByUrl(char *url, char *user, char *password);
imTableExecResult_e egsSummaryUpdateInsertInit(sqlite3_stmt **stmt);
imTableExecResult_e egsSummaryUpdateInsertProcess(sqlite3_stmt* stmt, egsSummaryInfo_t *info);
imTableExecResult_e egsSummaryUpdateInsertDestroy(sqlite3_stmt* stmt);
/**
 * @brief 获取整合列表里面的各类型总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsSummaryListTypeTotalGet(int32_t *faceNum, int32_t *cardNum, int32_t *pwdNum, int32_t *qrNumber);
void egsSummaryInfoInit();
/**
 * @brief 初始化egsProfile表单
 * @param void
 * @return 
 */
int32_t egsProfileListInit();

/**
 * @brief 人像存储接口
 * @param faceData 人像数据
 * @param picturePath 图片路径
 * @return OK/ERROR
 */
status_t egsFacePictureSave(char *faceData,int32_t faceDataLen,char *picturePath);

/**
 * @brief 通过refid获取profile id
 * @param refId
 * @return OK/ERROR
 */
int32_t egsProfileGetIDByRefId(char *refId);

/**
 * @brief 提交时校验时间段信息
 * @param info
 * @return OK/ERROR
 */
status_t egsProfilePeriodCheck(egsProfileInfo_t *info);

#ifdef __cplusplus
}
#endif

#endif

