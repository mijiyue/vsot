/**
 *@file pfmCallBarring.h
 *@brief callBarring通用API
 *@author summer
 *@date 2015-10-15
 */
 
#ifndef _PFM_CALLBARRING_H_
#define _PFM_CALLBARRING_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_CALLBARRING_ITEM_LEN (E164_LEN_MAX)

#define DB_CALLBARRING_TABLE_NAME_STR SDEV_TAB_LOCAL_CALLBARRING_NAME
#define CALLBARRING_COLUMN_NUM 5

#define CALLBARRING_INT_ID "ID"
#define CALLBARRING_INT_CONTACTID "contactId"
#define CALLBARRING_CHAR_NUMBER "number"
#define CALLBARRING_INT_LINE "line"
#define CALLBARRING_INT_ISAUTOPRO "isAutoPro"

typedef enum
{
    CALLBARRING_ADD_SUCCESS = 0,
    CALLBARRING_ADD_ERROR = -1,
    CALLBARRING_EXISTING = -2,
    CALLBARRING_FULL = -3,
}addCallBarringResult_e;

typedef struct
{
    int32_t id;        /**<the id that specified in callBarring table*/
    int32_t contactId; /**<the contact_id is ID from contact table if number is in contact table, else contact_id is 0*/
    char number[MAX_CALLBARRING_ITEM_LEN];
    int32_t line;
    int32_t isAutoPro;
}callBarringInfo_t;

/*******************CallBarring API********************/
/**
 * @brief 获取限制呼出号码的总数目
 * @param void
 * @return 返回限制呼出号码的总数目
 */
int32_t getCallBarringNum();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 < rowIndex < maxNum
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
status_t getCallBarringInfoByIndex(int32_t rowIndex, callBarringInfo_t *info); 

/**
 *@brief get the callBarring info
 *@param index—the index of callBarring we want to query
 *@param info – the info we will store.
 *@param queryType – the query type, for example: time desc or asc
 */
status_t getCallBarringInfo(int32_t id, callBarringInfo_t *info);

addCallBarringResult_e setCallBarringInfo(callBarringInfo_t *info);

/**
 *@brief delete the specified callBarring.
 *@param id – the row id in callBarring table.
 */
status_t delCallBarring(int32_t id);

/**
 *@brief delete all the callBarring in table.
 */
status_t delAllCallBarring();

/**
 *@brief add a msg to callBarring table.
 *@param info the callBarring info. Note: the id in info should be zero. If callBarring added successful, the id should be write into info.
 */
addCallBarringResult_e addCallBarring(callBarringInfo_t * info);

/**
 *如果line传0，只查numbe(所有line),否则匹配line，匹配成功返回true
 */
bool_t isNumberInCallBarring(const char *number,int line);

/**
 * @brief pfm callBarring 模块初始化接口
 * @param void
 * @param void
 */
void pfmCallBarringModuleInit();

/**
 * @brief pfm callBarring 模块取消初始化接口
 * @param void
 * @return void
 */
void pfmCallBarringModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif  // _CALLBARRING_H_  
