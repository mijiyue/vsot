/**
 *@file pfmWhiteList.h
 *@brief whiteList通用API
 *@author summer
 *@date 2015-10-15
 */
 
#ifndef _PFM_WHITELIST_H_
#define _PFM_WHITELIST_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_WHITELIST_ITEM_LEN (E164_LEN_MAX)

#define DB_WHITELIST_TABLE_NAME_STR SDEV_TAB_LOCAL_WHITELIST_NAME
#define WHITELIST_COLUMN_NUM 6

#define WHITELIST_INT_ID "ID"
#define WHITELIST_INT_CONTACTID "contactId"
#define WHITELIST_CHAR_NUMBER "number"
#define WHITELIST_INT_LINE "line"
#define WHITELIST_INT_TYPE "type"
#define WHITELIST_INT_ISAUTOPRO "isAutoPro"

typedef enum
{
    WHITELIST_TYPE_INVALID = -1,
    WHITELIST_TYPE_DEFAULT = 0, /*默认是DND，前传都生效*/
    WHITELIST_TYPE_DND = 1,     /*只是DND生效*/
    WHITELIST_TYPE_FWD = 2,     /*前传生效*/
    
    WHITELIST_TYPE_MAX,
    
}whiteListType_e;

typedef enum
{
    WHITELIST_ADD_SUCCESS = 0,
    WHITELIST_ADD_ERROR = -1,
    WHITELIST_EXISTING = -2,
    WHITELIST_FULL = -3,
    EXISTING_IN_BLACKLIST = -4,
}addWhiteListResult_e;

typedef struct
{
    int32_t id;        /**<the id that specified in whiteList table*/
    int32_t contactId; /**<the contact_id is ID from contact table if number is in contact table, else contact_id is 0*/
    int32_t line;
    whiteListType_e type;
    char number[MAX_WHITELIST_ITEM_LEN];
    int32_t isAutoPro;
}whiteListInfo_t;


/********************************WhiteList API*************/

/**
 * @brief 获取白名单的数量
 * @param void
 * @return 返回白名单的数量
 */
int32_t getWhiteListNum();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 < rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
status_t getWhiteListInfoByIndex(int32_t rowIndex, whiteListInfo_t *info); 

/**
 *@brief get the whiteList info
 *@param index—the index of whiteList we want to query
 *@param info – the info we will store.
 *@param queryType – the query type, for example: time desc or asc
 */
status_t getWhiteListInfo(int32_t id, whiteListInfo_t *info);

/**
 *@brief update the whiteList info into whiteList table. This function mainly used to modify the dur in out call mode.
 *@param info - the content of the whiteList, it should include the correct whiteList id.
 */
addWhiteListResult_e setWhiteListInfo(whiteListInfo_t *info);

/**
 *@brief delete the specified whitelist.
 *@param id – the row id in whitelist table.
 */
status_t delWhiteList(int32_t id);

/**
 *@brief delete all the WhiteList in table.
 */
status_t delAllWhiteList();

/**
 *@brief add a msg to WhiteList table.
 *@param info the whiteList info. Note: the id in info should be zero. If WhiteList added successful, the id should be write into info.
 */
addWhiteListResult_e addWhiteList(whiteListInfo_t * info);

/**
 * @brief 判断指定的号码和线路是否在白名单中
 * @param number 要判断的号码
 * @param 号码对应的线路，可以是默认线路，即不区分线路
 * @param type 白名单的类型，dnd白名单或者前传白名单或者默认类型即不区分DND还是前传
 * @return TRUE/FALSE
 */
bool_t isNumberInWhiteList(const char *number, int32_t line, whiteListType_e type);

/**
 * @brief pfm WhiteList 模块初始化接口
 */
void pfmWhiteListModuleInit();

/**
 * @brief pfm WhiteList 模块取消初始化接口
 */
void pfmWhiteListModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif  // _WHITELIST_H_  
