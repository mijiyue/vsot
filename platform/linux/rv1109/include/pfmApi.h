/**
 *@file pfmApi.h
 *@brief pfm模块对外提供的接口，主要是模块初始化
 *@author Candy  2015-12-11
 */
 
#ifndef _PFM_API_H_
#define _PFM_API_H_

#include "coreBaseTypes.h"
#include "storageApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define PFM_MAX_ITEM_LEN  E164_LEN_MAX
#define PFM_MAX_CMD_LEN     256  /*查询数据库组合字段的最大长度*/
#define PFM_DIAL_TABLE_COLUMN  5

/**
 *@存储不定个数的id
 */
typedef struct {
    int32_t num; /**< id个数(动态数组大小) */
    int32_t *id; /**< 动态数组，需要调用者释放 */
}tIdList;

extern sDB *sdb;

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
}pfmSearchResult_t;

/**
 * @brief Union查询返回数据结构，用pfmFreeUnionSearchResult释放
 */
typedef struct
{
    char **table;   /*按行列排列的数据*/
    int32_t row;    /*数据库中的行数目*/
    int32_t column; /*数据库中的列数目*/
}pfmUnionSearchResult_t;

/**
 * @brief dial查询表类型
 */
typedef enum
{
    PFM_SEARCH_TABLE_CONTACT = 0,
    PFM_SEARCH_TABLE_XML,
    PFM_SEARCH_TABLE_CALLLOG_ALL,
    PFM_SEARCH_TABLE_CALLLOG_IN,
    PFM_SEARCH_TABLE_CALLLOG_OUT,
    PFM_SEARCH_TABLE_CALLLOG_MISS,
    PFM_SEARCH_TABLE_CALLLOG_FORWARD,
    PFM_SEARCH_TABLE_MAX,
}searchTableType_e;

/**
 * @brief dial查询结果来源
 */
typedef enum
{
    PFM_SEARCH_SOURCE_CONTACT = 0,
    PFM_SEARCH_SOURCE_XML,
    PFM_SEARCH_SOURCE_CALLLOG,
    PFM_SEARCH_SOURCE_MAX,
}pfmSearchSource_e;

/**
 *@brief pfmDialSearch查询结果的表结构
 */
typedef struct
{
    int32_t id; /*the id that specified in contact table*/
    char *name;
    char *number;
    pfmSearchSource_e source;   /* 数据来源(contact/xml/calllog) */
    int32_t contactId;  /* 该条数据在源表中的id */
}pfmUnionInfo_t;

/**
 * @brief 区分是黑名单还是白名单
 */
typedef enum
{
    PFM_BLACK_LIST   = 0,
    PFM_WHITE_LIST   = 1,

}pfmContactListType_e;

/**
 * @brief 黑白名单的查询类型
 */
typedef enum
{
    PFM_LIST_SEARCH_INVALID = -1,
    PFM_LIST_SEARCH_ALL     = 0,  /*查询所有*/
    
}pfmListSearchType_e;

/**
 * @brief 黑白名单的查询排序方法
 */
typedef enum
{
    PFM_LIST_SORT_INVALID   = -1,
    PFM_LIST_SORT_TEL_ASC   = 0,
    PFM_LIST_SORT_TEL_DESC  = 1,

}pfmListSearchSort_e;

/**
 * @brief 黑白名单号码规则匹配类型
 */
typedef enum
{
    PFM_NUMBER_PLAN_INVALID   = -1,
    PFM_NUMBER_PLAN_PREFIX    = 0,
    PFM_NUMBER_PLAN_X         = 1,
}pfmNumberPlanType_e;

/**
 * @brief 远程数据库类型
 */
typedef enum
{
    PFM_REMOTE_DB_XML  = 0,    /* remote xml phonebook */
    
    PFM_REMOTE_DB_MAX,
}remoteDbType_e;

/**
 * @brief 黑白名单
 */
typedef struct
{
    pfmListSearchType_e searchType; /**< 当前搜索的类型，全局/号码/名称/别名 等 */
    pfmListSearchSort_e searchSort; /**< 当前搜索的排序类型, 按何类型升序降序？ */
    char filterStr[PFM_MAX_ITEM_LEN]; /**< 过滤条件*/
    
}pfmListSearchInfo_t;

/**
 *@brief 释放查询数据库申请到的内存
 *@param searchResult 要释放内存的地址
 *@param pb 网络电话本传phoneBook描述符，本地电话本，黑白名单，call log 短消息等传NULL
 * 和调用查询接口传递的数据库操作符一致即可
 */
void pfmFreeSearchResult(pfmSearchResult_t *searchResult, sDB *pb);

/**
 *@brief 释放UnionSearch申请到的内存
 *@param searchResult 要释放内存的地址
 */
void pfmFreeUnionSearchResult(pfmUnionSearchResult_t *searchResult);

/**
 * @brief 联合查询数据库接口，支持分段查询及正则表达式
 * @param limit 返回结果的条数
 * @param offset 查询结果偏移量
 * @param value 查询条件,支持正则表达式查询。可以是号码，可以为null(浏览查询，不匹配正则表达式)
 * @param sortByColumn 当排序类型有效时，必须在此指定有效的列名，结果会按此列的升序/降序排列
 * @param sort 搜索结果排序类型 升序/降序 
 * @return pfmUnionSearchResult_t 查询结果的表结构
 */
pfmUnionSearchResult_t *pfmUnionSearch(int32_t limit, int32_t offset, char *value, char *sortByColumn, searchSort_e sort);

/**
 *@brief 搜索黑名单，调用者需要用pfmFreeSearchResult释放内存
 *@param info 设置搜索信息
 *@param listType 区分是查黑名单还是白名单
 *return 成功返回结果，需要用pfmFreeSearchResult函数释放内存。失败返回NULL
 */
pfmSearchResult_t *pfmContactListFullSearch(pfmListSearchInfo_t *info, pfmContactListType_e listType);

/**
 *@brief 判断号码tel是否存在于指定的通话名单中
 *@param tableName 表名(blackList/whiteList/callbarring)
 *@param type 匹配白名单类型，其它传-1
 *return 成功匹配返回OK,否则返回ERROR
 */
status_t pfmIsNumberInCallList(const char *tel, int32_t line, char *tableName, int32_t type);

/**
 *@brief 按指定规则plan判断number1，number2是否匹配
 *@param number1 匹配号码
 *@param number2 规则号码
 *return 成功匹配返回OK,否则返回ERROR
 */
status_t pfmNumberCmpByPlan(const char *number1, const char *number2, pfmNumberPlanType_e plan);

/**
 *@brief 释放查询数据库subSearchInfo申请到的内存
 */
void pfmFreeSubSearchInfo(subSearchInfo_t *subSearch);

/**
 * @brief 通过url读取数据到buffer里, buffer需要调用者释放
 * @param url 需要读取的url
 * @param buffer 存储空间指针
 * @param maxSize 限制下载大小，防止下大文件消耗太多内存死机,-1表示不用限制
 * @return 0:无效url或者读错误; -1:文件大小大于maxSize; >0:读到字节数
 */
int32_t pfmReadBufferFromUrl(char *url, char **buffer, int32_t maxSize);

/**
 * @brief 网络电话本更新接口
 * @param type 远程数据库类型
 * @param index 数据库的索引, 例如: xml1、xml2
 * @return OK/ERROR
 */
status_t pfmRemoteDbUpdate(remoteDbType_e type, int32_t index);

/**
 * @brief 执行数据库命令
 * @param pb 网络phoneBook描述符，本地电话本传NULL
 * @param cmdStr 命令
 * @return OK/ERROR
 */
status_t pfmDbExec(sDB *pb, char *cmdStr);


/**
 * @brief 数据库查询接口，支持分段查询及正则表达式
 * @param type 所查表的类型
 * @param groupType contact时为分组ID / xml电话本时为电话本编号(1开始)，不使用传-1
 * @param limit 返回结果的条数
 * @param offset 查询结果偏移量
 * @param value 查询条件,支持正则表达式查询。可以是号码，可以为null(浏览查询，不匹配正则表达式)
 * @param sortByColumn 当排序类型有效时，必须在此指定有效的列名，结果会按此列的升序/降序排列
 * @param sort 搜索结果排序类型 升序/降序 
 * @return pfmSearchResult_t 查询结果的表结构
 */
pfmSearchResult_t *pfmDbSearch(searchTableType_e type, int32_t groupType, int32_t limit, int32_t offset, char *value, char *sortByColumn, searchSort_e sort);

/**
 * @brief 添加查询子条件，用不到的填NULL或0
 */
status_t pfmSubSearchInfoAdd(searchInfo_t *searchInfo, subSearchType_e subType, searchType_e type, char *targetColumn,
    char *tableName, char *column, char *columnValue, bool_t valueIsElement, bracketsType_e brackets, char *bracketValue);

/**
 * @brief 删除符合约束条件的数据库表中内容
 * @param pb 网络phoneBook描述符，本地电话本传NULL
 * @param tableName 指定删除的表
 * @param deleteCondition 删除的约束条件
 * @return OK/ERROR
 */
status_t pfmDbDeleteWithConditions(sDB *pb, const char *tableName, deleteCondition_t *deleteCondition);

/**
 *@brief 获取联系人头像数据
 *@param pb 网络描述符，本地电话本/calllog传NULL
 *@param param 网络phoneBook传url，本地电话本/calllog传表名
 *@param imageId 头像唯一标识
 *@param imageData 存放人像数据指针，需调用者释放
 *@return 返回头像数据长度, -1表示获取出错，-2表示需要认证
 */
int32_t pfmGetImageByImageId(sDB *pb, const char *param, const char *imageId, void **imageData, char *user, char *password);

/**
 * @brief pfm 模块初始化函数
 * @param 无
 * @return OK/ERROR
 */
status_t pfmModuleInit();

/**
 * @brief pfm 模块取消初始化接口
 * @param void
 * @return OK/ERROR
 */
status_t pfmModuleUnInit();

/**
 * @brief 获取pfm模块使用的数据库
 * @return 返回当前使用的数据库
 */
sDB *pfmGetCurrentDb();

#ifdef __cplusplus
}
#endif

#endif
