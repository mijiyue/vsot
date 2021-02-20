/**
 *@file accessCard.c
 *@brief 门禁卡数据库相关的操作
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

#define EGS_CARD_LIST_NUMS_MAX  20
#define EGS_CARD_ID_TABLE_NAME_STR  "accessCard"
#define EGS_CARD_COLUMN_NUM  7

#define EGS_CARD_INT_ID      "ID"
#define EGS_CARD_INT_TYPE    "type"
#define EGS_CARD_INT_STATUS  "status"
#define EGS_CARD_INT_ISSUING "issuing"
#define EGS_CARD_CHAR_OWNER  "owner"
#define EGS_CARD_CHAR_CARDID "cardId"
#define EGS_CARD_CHAR_OTHER  "other"


STATIC char *egsCardLogName = "egs.accessCard";

/**
 * @brief 获取卡列表里面的总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsCardListTotalGet()
{
    int32_t ret = -1;

    ret = sDbGetRowsTotal(sDbPtr, EGS_CARD_ID_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsCardLogName, "egsCardListTotalGet error.");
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
egsAccessResult_e egsCardInfoGetByIndex(int32_t rowIndex, egsCardInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(egsCardLogName, "%s: param error.", __FUNCTION__);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_DESC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_CARD_INT_ISSUING);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_CARD_ID_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsCardLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_EXEC_ERROR;
    }

    if (EGS_CARD_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(egsCardLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_CARD_INT_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
            id = info->id;
        }
        else if (0 == strcasecmp(EGS_CARD_INT_TYPE, searchResult.result[i]))
        {
            info->type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_INT_STATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_INT_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_CHAR_OWNER, searchResult.result[i]))
        {
            snprintf(info->owner, sizeof(info->owner), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_CHAR_CARDID, searchResult.result[i]))
        {
            snprintf(info->cardId, sizeof(info->cardId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_CHAR_OTHER, searchResult.result[i]))
        {
            snprintf(info->otherInfo, sizeof(info->otherInfo), "%s", searchResult.result[column+i]);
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
egsSearchResult_t * GetegsCardInfoBySearchType(egsSearchType_e searchType)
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
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_CARD_INT_ISSUING);
    searchInfo.limitNums = EGS_CARD_LIST_NUMS_MAX;
    
     searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
     if (NULL == searchResult)
     {
         logInfo(egsCardLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
         return EGS_ACCESS_EXEC_ERROR;
     }
     
    status = sDbSearch(sDbPtr, EGS_CARD_ID_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsCardLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, searchResult);
        return EGS_ACCESS_EXEC_ERROR;
    }


   logDebug(egsCardLogName, "GetegsCardInfoBySearchType %d.", searchResult->column);

    return (egsSearchResult_t*)searchResult;
}

/**
 * @brief 根据卡号获取卡信息
 * @param cardId 卡号
 * @param cardInfo 保存获取到的卡信息，可以为NULL
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
egsAccessResult_e egsCardInfoGetByCardId(char *cardId, egsCardInfo_t *cardInfo)
{
    egsCardInfo_t info;
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    
    if (NULL == cardId)
    {
        logError(egsCardLogName, "egsCardInfoGetByCardId: param error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_CARD_CHAR_CARDID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", cardId);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_CARD_ID_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_CARD_COLUMN_NUM != searchResult.column)
    {
        logError(egsCardLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsCardLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_NO_EXISTING;
    }
    
    memset(&info, 0, sizeof(egsCardInfo_t));
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_CARD_INT_ID, searchResult.result[i]))
        {
            info.id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_INT_TYPE, searchResult.result[i]))
        {
            info.type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_INT_STATUS, searchResult.result[i]))
        {
            info.status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_INT_ISSUING, searchResult.result[i]))
        {
            info.issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_CHAR_OWNER, searchResult.result[i]))
        {
            snprintf(info.owner, sizeof(info.owner), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_CHAR_CARDID, searchResult.result[i]))
        {
            snprintf(info.cardId, sizeof(info.cardId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_CARD_CHAR_OTHER, searchResult.result[i]))
        {
            snprintf(info.otherInfo, sizeof(info.otherInfo), "%s", searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    if (cardInfo)
    {
        memcpy(cardInfo, &info, sizeof(egsCardInfo_t));
    }
    
    return info.id;
    
}

/**
 * @brief 添加卡信息
 * @param info 要添加的卡信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
egsAccessResult_e egsCardInfoAdd(egsCardInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;

    if (NULL == info)
    {
        logError(egsCardLogName, "egsCardInfoAdd: param error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    maxNums = EGS_CARD_LIST_NUMS_MAX;
    curNums = egsCardListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(egsCardLogName, "%s: card list full, total=[%d].\n", __FUNCTION__, curNums);
        return EGS_ACCESS_FULL;
    }

    if (egsCardInfoGetByCardId(info->cardId, NULL) > 0)
    {
        logInfo(egsCardLogName, "%s: cardId=[%s] exiting.\n", __FUNCTION__, info->cardId);
        return EGS_ACCESS_EXISTING;
    }

    column = EGS_CARD_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsCardLogName, "egsCardInfoAdd: columnValueList uMalloc error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_CARD_INT_TYPE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->type);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_CARD_INT_STATUS);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_CARD_INT_ISSUING);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_CARD_CHAR_OWNER);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%s", info->owner);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_CARD_CHAR_CARDID);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->cardId);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_CARD_CHAR_OTHER);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->otherInfo);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_CARD_ID_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(egsCardLogName, "egsCardInfoAdd error.");
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(egsCardLogName, "egsCardInfo add success id=[%d].", ret);
    
    return ret;
    
}

/**
 * @brief 根据卡的数据库索引更新卡信息
 * @param info 要更新的卡信息
 * @param id
 * @return 返回更新结果
 */
egsAccessResult_e egsCardInfoSetById(egsCardInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    
    if (NULL == info)
    {
        logError(egsCardLogName, "egsCardInfoSetById param error.");
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    column = EGS_CARD_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsCardLogName, "egsCardInfoSetById uMalloc error.");
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_CARD_INT_TYPE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->type);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_CARD_INT_STATUS);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_CARD_INT_ISSUING);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_CARD_CHAR_OWNER);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%s", info->owner);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_CARD_CHAR_CARDID);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->cardId);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_CARD_CHAR_OTHER);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->otherInfo);

    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_CARD_ID_TABLE_NAME_STR, info->id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(sDbPtr);
    
    if (OK != status)
    {
        logError(egsCardLogName, "egsCardInfoSetById error.");

        return EGS_ACCESS_EXEC_ERROR;
    }
    
    return EGS_ACCESS_EXEC_SUCCESS;
    
}



/**
 * @brief 删除所有的卡信息
 * @param void
 * @return 返回执行结果
 */
egsAccessResult_e egsCardInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_CARD_ID_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(egsCardLogName, "egsCardInfoDelAll error.");
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    
    return EGS_ACCESS_EXEC_SUCCESS;
}

/**
 * @brief 删除指定的卡信息
 * @param id
 * @return 返回执行结果
 */
egsAccessResult_e egsCardInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_CARD_ID_TABLE_NAME_STR, id);
    if (OK != status)
    {
        logError(egsCardLogName, "egsCardInfoDelById id=[%d]error.", id);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    
    return EGS_ACCESS_EXEC_SUCCESS; 
}

