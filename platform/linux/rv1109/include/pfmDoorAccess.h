/**
 *@file pfmDoorAccess.h
 *@brief doorAccess通用API
 *@author summer
 *@date 2015-10-15
 */
 
#ifndef _PFM_DOORACCESS_H_
#define _PFM_DOORACCESS_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_DOORACCESS_ITEM_LEN (E164_LEN_MAX)

#define DB_DOORACCESS_TABLE_NAME_STR SDEV_TAB_LOCAL_DOORACCESS_NAME
#define DOORACCESS_COLUMN_NUM 7

#define DOORACCESS_INT_ID  "ID"
#define DOORACCESS_INT_CONTACTID "contactId"
#define DOORACCESS_CHAR_NAME "name"
#define DOORACCESS_CHAR_PASSWORD "password"
#define DOORACCESS_CHAR_ACCESSCODE "accessCode"
#define DOORACCESS_CHAR_NUMBER "number"
#define DOORACCESS_INT_LINE "line"

typedef enum
{
    DOORACCESS_SORT_BY_NAME = 0,
    DOORACCESS_SORT_BY_NUMBER = 1,
    DOORACCESS_SORT_BY_ID = 2,
}doorAccessSortType_e;

typedef enum
{
    DOORACCESS_ADD_SUCCESS = 0,
    DOORACCESS_ADD_ERROR = 1,
    DOORACCESS_EXISTING = -2,
    DOORACCESS_FULL = -3,
}addDoorAccessResult_e;

typedef struct
{
    int32_t id;        /**<the id that specified in doorAccess table*/
    int32_t contactId; /**<the contact_id is ID from contact table if number is in contact table, else contact_id is 0*/
    char name[MAX_DOORACCESS_ITEM_LEN];
    char password[MAX_DOORACCESS_ITEM_LEN];
    char accessCode[MAX_DOORACCESS_ITEM_LEN];
    char number[MAX_DOORACCESS_ITEM_LEN];
    int32_t line;
}doorAccessInfo_t;


/***************DoorAccess API******************/
/**
 *@brief get the num of all the doorAccesss.
 *@param queryType 每 the query type (by number, by line, etc＃)
 *@param queryInfo 每 the number or line or others that needed by the queryType.
 */
int32_t getDoorAccessNum();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 < rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
status_t getDoorAccessInfoByIndex(int32_t rowIndex, doorAccessInfo_t *info); 

/**
 *@brief 按sortType排序后获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@param sortType 排序类型
 *@return OK/ERROR
 */
status_t getDoorAccessInfoByIndexWithSort(int32_t rowIndex, doorAccessInfo_t *info, doorAccessSortType_e sortType);

/**
 *@brief get the doorAccess info
 *@param index—the index of doorAccess we want to query
 *@param info – the info we will store.
 *@param queryType – the query type, for example: time desc or asc
 */
status_t getDoorAccessInfo(int32_t id, doorAccessInfo_t *info);

/**
 *@brief update the doorAccess info into doorAccess table. This function mainly used to modify the dur in out call mode.
 *@param info - the content of the doorAccess, it should include the correct doorAccess id.
 */
addDoorAccessResult_e setDoorAccessInfo(doorAccessInfo_t *info);

/**
 *@brief delete the specified whitelist.
 *@param id – the row id in whitelist table.
 */
status_t delDoorAccess(int32_t id);

/**
 *@brief delete all the DoorAccess in table.
 */
status_t delAllDoorAccess();

/**
 *@brief add a msg to DoorAccess table.
 *@param info the doorAccess info. Note: the id in info should be zero. If DoorAccess added successful, the id should be write into info.
 */
addDoorAccessResult_e addDoorAccess(doorAccessInfo_t *info);

/**
 * @brief 查询号码和线路是否在一键开门列表中
 * @param number 要查询的号码
 * @param line 要查询的线路
 * @param 查询成功存放查询到的信息
 * @return 查询成功返回OK，并将doorAccessInfo赋值，否则返回ERROR
 */
status_t pfmCheckDoorAccessInfo(const char *number, int32_t line, doorAccessInfo_t *doorAccessInfo);

bool_t isNumberInDoorAccess(const char *number, int32_t line);


/**
 * @brief pfm DoorAccess 模块初始化接口
 */
void pfmDoorAccessModuleInit();

/**
 * @brief pfm DoorAccess 模块取消初始化接口
 */
void pfmDoorAccessModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif  // _DOORACCESS_H_  
