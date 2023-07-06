/**
 *@file pfmBlackList.h
 *@brief blackList通用API
 *@author summer
 *@date 2015-10-15
 */
 
#ifndef _PFM_BLACKLIST_H_
#define _PFM_BLACKLIST_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_BLACKLIST_ITEM_LEN (E164_LEN_MAX)

#define DB_BLACKLIST_TABLE_NAME_STR SDEV_TAB_LOCAL_BLACKLIST_NAME
#define BLACKLIST_COLUMN_NUM 5

#define BLACKLIST_INT_ID "ID"
#define BLACKLIST_INT_CONTACTID "contactId"
#define BLACKLIST_CHAR_NUMBER "number"
#define BLACKLIST_INT_LINE "line"
#define BLACKLIST_INT_ISAUTOPRO "isAutoPro"

typedef enum
{
    BLACKLIST_ADD_SUCCESS = 0,
    BLACKLIST_ADD_ERROR = -1,
    BLACKLIST_EXISTING = -2,
    BLACKLIST_FULL = -3,
    EXISTING_IN_WHITELIST = -4,
}addBlackListResult_e;

typedef struct
{
    int32_t id;        /**<the id that specified in blackList table*/
    int32_t contactId; /**<the contact_id is ID from contact table if number is in contact table, else contact_id is 0*/
    char number[MAX_BLACKLIST_ITEM_LEN];
    int32_t line;
    int32_t isAutoPro;
}blackListInfo_t;

/*******************BlackList API********************/
/**
 * @brief 获取黑名单的总数目
 * @param void
 * @return 返回黑名单的总数目
 */
int32_t getBlackListNum();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 < rowIndex < maxNum
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
status_t getBlackListInfoByIndex(int32_t rowIndex, blackListInfo_t *info); 

/**
 *@brief get the blackList info
 *@param index—the index of blackList we want to query
 *@param info – the info we will store.
 *@param queryType – the query type, for example: time desc or asc
 */
status_t getBlackListInfo(int32_t id, blackListInfo_t *info);

addBlackListResult_e setBlackListInfo(blackListInfo_t *info);

/**
 *@brief delete the specified blacklist.
 *@param id – the row id in blacklist table.
 */
status_t delBlackList(int32_t id);

/**
 *@brief delete all the BlackList in table.
 */
status_t delAllBlackList();

/**
 *@brief add a msg to BlackList table.
 *@param info the blackList info. Note: the id in info should be zero. If BlackList added successful, the id should be write into info.
 */
addBlackListResult_e addBlackList(blackListInfo_t * info);

/**
 * @brief 
 */
bool_t isNumberInBlackList(const char *number, int32_t line);

/**
 * @brief pfm BlackList 模块初始化接口
 * @param void
 * @param void
 */
void pfmBlackListModuleInit();

/**
 * @brief pfm BlackList 模块取消初始化接口
 * @param void
 * @return void
 */
void pfmBlackListModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif  // _BLACKLIST_H_  
