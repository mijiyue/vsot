/**
 *@file pfmMemo.h
 *@brief memo通用API
 *@author summer
 *@date 2015-10-15
 */
 
#ifndef _PFM_MEMO_H_
#define _PFM_MEMO_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#define MAX_MEMO_ITEM_LEN (E164_LEN_MAX)

#define DB_MEMO_TABLE_NAME_STR SDEV_TAB_LOCAL_MEMO_NAME
#define MEMO_COLUMN_NUM 9

#define MEMO_INT_ID "ID"
#define MEMO_CHAR_TITLE "title"
#define MEMO_CHAR_CONTENT "content"
#define MEMO_INT_TIME "time"
#define MEMO_CHAR_DATE "date"
#define MEMO_INT_TYPE "type"
#define MEMO_INT_RINGENABLE "RingEnable"
#define MEMO_CHAR_RINGTYPE "Ringtype"
#define MEMO_INT_SNOOZE "Snooze"


typedef enum
{
    MEMO_ADD_SUCCESS = 0,
    MEMO_ADD_ERROR = -1,
    MEMO_EXISTING = -2,
    MEMO_FULL = -3,
    MEMO_TIME_OVER_RANGE = -4,
}pfmMemoError_e;

typedef struct
{
    int32_t id; /*the id that specified in Memo table*/
    int32_t time;
    int32_t type;
    int32_t RingEnable;
    int32_t Snooze;
    char Ringtype[FILE_NAME_LEN_MAX];
    char title[MAX_MEMO_ITEM_LEN];
    char content [MAX_MEMO_ITEM_LEN];
    char date [MAX_MEMO_ITEM_LEN];
}memoInfo_t;

/*Memo API*/

/**
 *@brief get the num of all the Memo.
 */
int32_t getMemoNum();

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。按time排序。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
status_t getMemoInfoByIndex(int32_t rowIndex, memoInfo_t *info);
/**
 *@brief get the memo info
 *@param id -  the id of memo we want to query
 *@param info – the info we will store. 
 *@param queryType – 是否需要重新查询。
 */
status_t getMemoInfo(int32_t id, memoInfo_t *info);
/**
 *@brief update the Memo info into Memo table.
 *@param info – the content of the Memo
 */
status_t setMemoInfo(memoInfo_t * info);
/**
 *@brief delete the specified Memo.
 *@param id – the Memo id in Memo table.
 */
status_t delMemo(int32_t id);
/**
 *@brief delete all the Memo in table.
 */
status_t delAllMemo();
/**
 *@brief add a Memo to Memo table.
 *@param info – the Memo info. Note: the id in info should be zero. If Memo added successful, the id should be write into info.
 */
pfmMemoError_e addMemo(memoInfo_t * info);

void pfmMemoModuleInit();
void pfmMemoModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif /* _MEMO_H_ */
