/**
 *@file doorlog.c
 *@brief 开门日志数据库相关的处理
 *@author Candy
 *@date 2020-03-30
 */

#include "egsDbApi.h"
#include "egsApi.h"

#include "logApi.h"
#include "storageApi.h"
#include "uString.h"
#include "uMem.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

STATIC char *doorLogsLogName = "egs.doorLogs";

/**
 * @brief 获取开门记录总的数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t doorLogsListTotalGet()
{
    int32_t ret = -1;

    ret = sDbGetRowsTotal(sDbPtr, DOOR_LOGS_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(doorLogsLogName, "doorLogsListTotalGet error.");
        return ERROR;
    }
    
    return ret;
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
egsAccessResult_e doorLogsInfoGetByIndex(int32_t rowIndex, doorLogsInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(doorLogsLogName, "%s: param error.", __FUNCTION__);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_DESC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_TIME);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, DOOR_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(doorLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_EXEC_ERROR;
    }

    if (DOOR_LOGS_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(doorLogsLogName, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_ITEM_LOGS_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
            id = info->id;
        }
        else if (0 == strcasecmp(EGS_ITEM_LOGS_RELAY, searchResult.result[i]))
        {
            info->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_LOGS_TYPE, searchResult.result[i]))
        {
            info->openType = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_LOGS_RESULT, searchResult.result[i]))
        {
            info->openResult = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_LOGS_TIME, searchResult.result[i]))
        {
            info->openTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_LOGS_NAME, searchResult.result[i]))
        {
            snprintf(info->userName, sizeof(info->userName), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_LOGS_NAME, searchResult.result[i]))
        {
            snprintf(info->extra, sizeof(info->extra), "%s", searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return id;
    
}

/**
 *@brief 取数据库中的数据。
 *@param searchType 以哪种目的查询
 *@return 从数据库中取到的信息
 */
egsSearchResult_t * doorLogsInfoGetBySearchType(searchType_e searchType)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = searchType;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_DESC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_TIME);
    searchInfo.limitNums = DOOR_LOGS_TABLE_NUMS_MAX;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(doorLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, DOOR_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(doorLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, searchResult);
        uFree(searchResult);
        return NULL;
    }
    return (egsSearchResult_t*)searchResult;
}

/**
 * @brief 删除所有开门记录
 * @param void
 * @return 返回执行结果
 */
egsAccessResult_e doorLogsInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, DOOR_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(doorLogsLogName, "doorLogsInfoDelAll error.");
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    
    return EGS_ACCESS_EXEC_SUCCESS;
}

/**
 * @brief 删除指定的开门记录
 * @param id
 * @return 返回执行结果
 */
egsAccessResult_e doorLogsInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, DOOR_LOGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        logError(doorLogsLogName, "doorLogsInfoDelById id=[%d]error.", id);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    
    return EGS_ACCESS_EXEC_SUCCESS; 
}


/**
 * @brief 添加开门记录
 * @param info 要添加的开门信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
egsAccessResult_e doorLogsInfoAdd(doorLogsInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;
    doorLogsInfo_t delInfo;

    if (NULL == info)
    {
        logError(doorLogsLogName, "doorLogsInfoAdd: param error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    maxNums = DOOR_LOGS_LIST_NUMS_MAX;
    curNums = doorLogsListTotalGet();
    if (curNums >= maxNums)
    {
        /*删除旧的*/
        doorLogsInfoGetByIndex(0, &delInfo);
        doorLogsInfoDelById(delInfo.id);
    }

    column = DOOR_LOGS_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(doorLogsLogName, "doorLogsInfoAdd: columnValueList uMalloc error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_RELAY);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->relay);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_TYPE);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->openType);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_RESULT);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->openResult);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_TIME);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->openTime);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_NAME);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->userName);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_NAME);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->extra);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, DOOR_LOGS_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(doorLogsLogName, "doorLogsInfoAdd error.");
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(doorLogsLogName, "doorLogsInfo add success id=[%d].", ret);
    
    return ret;
    
}


