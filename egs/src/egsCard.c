/**
 *@file accessCard.c
 *@brief 门禁卡数据库相关的操作
 *@author Candy
 *@date 2020-03-30
 */

#include "egsDbApi.h"
#include "egsApi.h"
#include "egsUtils.h"
#include "imUtils.h"
#include "logApi.h"
#include "storageApi.h"
#include "uString.h"
#include "uMem.h"
#include "mtHttp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include "vSotConfigItem.h"
#include "configApi.h"
#include "curl_client.h"
#include "sqlite3.h"

STATIC char *egsCardLogName = "egs.card";

/**
 * @brief 获取卡列表里面的总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsCardListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sDbPtr, EGS_CARD_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsCardLogName, "egsCardListTotalGet error.");
        return 0;
    }
    
    return ret;
}

int32_t egsCardGetIDByRefId(char *refId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL==refId || strlen(refId)==0)
    {
        logWarn(egsCardLogName, "%s: param error.", __FUNCTION__);
        return id;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_CARD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsCardLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return id;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsCardLogName, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sDbPtr, &searchResult);
        return id;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_ITEM_CARD_ID, searchResult.result[i]))
        {
            id = atoi(searchResult.result[column+i]);
            break;
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return id;
}


/**
 * @brief 根据ID获取信息
 * @param id
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
imTableExecResult_e egsCardInfoGetById(int32_t id, egsCardInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t i = 0;
    
    if (NULL == info)
    {
        logError(egsCardLogName, "param error.");
        return IM_TABLE_INVALID_INFO;
    }
        
    status = sDbGetRow(sDbPtr, EGS_CARD_TABLE_NAME_STR, id, &column, &columnValueList);
    if (OK != status || NULL == columnValueList)
    {
        if (columnValueList)
        {
            uFree(columnValueList);
        }
        logError(egsCardLogName, "sDbGetRow error.");
        return IM_TABLE_ERROR;
    }

    for (i = 0; i < column; i++)
    {
        if (0 == strcasecmp(EGS_ITEM_CARD_ID, columnValueList[i].columnName))
        {
            info->id = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_TYPE, columnValueList[i].columnName))
        {
            info->type = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_STATUS, columnValueList[i].columnName))
        {
            info->status = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_ISSUING, columnValueList[i].columnName))
        {
            info->issuingTime = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_TIMES, columnValueList[i].columnName))
        {
            info->times = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_RELAY, columnValueList[i].columnName))
        {
            info->relay = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_PROFILE, columnValueList[i].columnName))
        {
            snprintf(info->profile, sizeof(info->profile), "%s", columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_CARDID, columnValueList[i].columnName))
        {
            snprintf(info->cardId, sizeof(info->cardId), "%s", columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_NAME, columnValueList[i].columnName))
        {
            snprintf(info->name, sizeof(info->name), "%s", columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_SOURCE, columnValueList[i].columnName))
        {
            info->source = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_REF_ID, columnValueList[i].columnName))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", columnValueList[i].columnValue);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    uFree(columnValueList);
    
    return IM_TABLE_SUCCESS;
}


sDbResult_t *egsCardInfoSearch(int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_ISSUING);
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsCardLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_CARD_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsCardLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsCardLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
    
}

sDbResult_t *egsCardInfoQuery(char *type,char *value,int32_t *total,int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    if(0 == strcmp(type, "cardNumber"))
    {
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_CARDID);
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_CARDID);
    }
    else if (0 == strcmp(type, "cardName"))
    {
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_NAME);
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_NAME);
    }
    else
    {
        logError(egsCardLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }
    searchInfo.type = TYPE_ANY_LIKE;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s",value);
    searchInfo.sort = SORT_ASC;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsCardLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_CARD_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsCardLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }

    *total = searchResult->row;
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;

    memset(searchResult, 0, sizeof(searchResult));
    status = sDbSearch(sDbPtr, EGS_CARD_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsCardLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    logDebug(egsCardLogName, "%s: total = %d\n", __FUNCTION__,*total);
    if (0 == searchResult->row)
    {
        logInfo(egsCardLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
    
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsCardInfoGetByIndex(int32_t rowIndex, egsCardInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(egsCardLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_ISSUING);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_CARD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsCardLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (EGS_CARD_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(egsCardLogName, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_ITEM_CARD_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_TYPE, searchResult.result[i]))
        {
            info->type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_STATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_TIMES, searchResult.result[i]))
        {
            info->times = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_RELAY, searchResult.result[i]))
        {
            info->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_PROFILE, searchResult.result[i]))
        {
            snprintf(info->profile, sizeof(info->profile), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_CARDID, searchResult.result[i]))
        {
            snprintf(info->cardId, sizeof(info->cardId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_REF_ID, searchResult.result[i]))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return IM_TABLE_SUCCESS;
    
}

/**
 * @brief 根据refId获取卡信息
 * @param refId
 * @param cardInfo 保存获取到的卡信息，可以为NULL
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsCardInfoGetByRefId(char *refId, egsCardInfo_t *cardInfo)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    subSearchInfo_t *subSearchInfo= NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    
    if (NULL==refId)
    {
        logError(egsCardLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_CARD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status || EGS_CARD_COLUMN_NUM != searchResult.column)
    {
        logError(egsCardLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsCardLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == cardInfo)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_SUCCESS;
    }
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_ITEM_CARD_ID, searchResult.result[i]))
        {
            cardInfo->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_TYPE, searchResult.result[i]))
        {
            cardInfo->type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_STATUS, searchResult.result[i]))
        {
            cardInfo->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_ISSUING, searchResult.result[i]))
        {
            cardInfo->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_TIMES, searchResult.result[i]))
        {
            cardInfo->times= atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_RELAY, searchResult.result[i]))
        {
            cardInfo->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_PROFILE, searchResult.result[i]))
        {
            snprintf(cardInfo->profile, sizeof(cardInfo->profile), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_CARDID, searchResult.result[i]))
        {
            snprintf(cardInfo->cardId, sizeof(cardInfo->cardId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_NAME, searchResult.result[i]))
        {
            snprintf(cardInfo->name, sizeof(cardInfo->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_SOURCE, searchResult.result[i]))
        {
            cardInfo->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_REF_ID, searchResult.result[i]))
        {
            snprintf(cardInfo->refId, sizeof(cardInfo->refId), "%s", searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}

/**
 * @brief 根据卡号获取卡信息
 * @param cardId 卡号
 * @param cardInfo 保存获取到的卡信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsCardInfoGetByCardId(char *cardId, egsCardInfo_t *cardInfo, int32_t exceptId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    subSearchInfo_t *subSearchInfo= NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    
    if (NULL==cardId)
    {
        logError(egsCardLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_CARDID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", cardId);

    if (exceptId != -1)
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        if (NULL == subSearchInfo)
        {
            vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
            return IM_TABLE_ERROR;
        }
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_NOT_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_ID);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", exceptId);
        searchInfo.subSearch = subSearchInfo;
    }
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_CARD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status)
    {
        logError(egsCardLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    if (0 == searchResult.row)
    {
        logInfo(egsCardLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == cardInfo)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_SUCCESS;
    }
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_ITEM_CARD_ID, searchResult.result[i]))
        {
            cardInfo->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_TYPE, searchResult.result[i]))
        {
            cardInfo->type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_STATUS, searchResult.result[i]))
        {
            cardInfo->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_ISSUING, searchResult.result[i]))
        {
            cardInfo->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_TIMES, searchResult.result[i]))
        {
            cardInfo->times= atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_RELAY, searchResult.result[i]))
        {
            cardInfo->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_PROFILE, searchResult.result[i]))
        {
            snprintf(cardInfo->profile, sizeof(cardInfo->profile), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_CARDID, searchResult.result[i]))
        {
            snprintf(cardInfo->cardId, sizeof(cardInfo->cardId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_NAME, searchResult.result[i]))
        {
            snprintf(cardInfo->name, sizeof(cardInfo->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_SOURCE, searchResult.result[i]))
        {
            cardInfo->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_CARD_REF_ID, searchResult.result[i]))
        {
            snprintf(cardInfo->refId, sizeof(cardInfo->refId), "%s", searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}

/**
 * @brief 添加卡信息
 * @param info 要添加的卡信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
imTableExecResult_e egsCardInfoAdd(egsCardInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;

    if (NULL == info)
    {
        logError(egsCardLogName, "egsCardInfoAdd: param error.");
        return IM_TABLE_ERROR;
    }

    if (strlen(info->cardId) == 0)
    {
        logInfo(egsCardLogName, "%s: card empty.\n", __FUNCTION__, curNums);
        return IM_TABLE_CARD_EMPTY;
    }

    if (info->issuingTime == 0)
    {
        info->issuingTime = time(NULL);
    }

    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CARD_NUMS);
    curNums = egsCardListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(egsCardLogName, "%s: card list full, total=[%d].\n", __FUNCTION__, curNums);
        return IM_TABLE_FULL;
    }

    if (curNums>0 && egsCardInfoGetByCardId(info->cardId, NULL, -1) == IM_TABLE_SUCCESS)
    {
        logInfo(egsCardLogName, "%s: cardId=[%s] exiting.\n", __FUNCTION__, info->cardId);
        return IM_TABLE_CARD_EXIST;
    }

    column = EGS_CARD_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsCardLogName, "egsCardInfoAdd: columnValueList uMalloc error.");
        return IM_TABLE_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_TYPE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->type);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_STATUS);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_ISSUING);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_TIMES);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->times);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_RELAY);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%d", info->relay);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_PROFILE);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->profile);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_CARDID);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->cardId);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_NAME);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_SOURCE);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_REF_ID);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%s", info->refId);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_CARD_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        logError(egsCardLogName, "egsCardInfoAdd error.");
        return IM_TABLE_ERROR;
    }
    
    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(egsCardLogName, "[%s] egsCardInfo add success id=[%d] "
                                "cardType = [%d] cardStatus = [%d] cardId = [%s] "
                                "cardSource = [%d] cardRefid = [%s] cardTime = [%d] "
                                "cardIssuingTime = [%d]",
                            __FUNCTION__,ret,
                                info->type,info->status,info->cardId,
                                info->source,info->refId,info->times,
                                info->issuingTime);
    
    return IM_TABLE_SUCCESS;
    
}

/**
 * @brief 根据卡的数据库索引更新卡信息
 * @param info 要更新的卡信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsCardInfoSetById(egsCardInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    imTableExecResult_e ret;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    
    if (NULL == info)
    {
        logError(egsCardLogName, "%s param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    ret = egsCardInfoGetByCardId(info->cardId, NULL, id);
    if (ret == IM_TABLE_SUCCESS)
    {
        logInfo(egsCardLogName, "%s: card exiting.\n", __FUNCTION__);
        return IM_TABLE_CARD_EXIST;
    }
    
    column = EGS_CARD_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsCardLogName, "%s uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_TYPE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->type);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_STATUS);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_ISSUING);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_TIMES);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->times);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_RELAY);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%d", info->relay);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_PROFILE);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->profile);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_CARDID);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->cardId);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_NAME);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_SOURCE);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_REF_ID);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%s", info->refId);

    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_CARD_TABLE_NAME_STR, id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(sDbPtr);
    
    if (OK != status)
    {
        logError(egsCardLogName, "%s error.", __FUNCTION__);

        return IM_TABLE_ERROR;
    }
    logInfo(egsCardLogName, "[%s] cardType = [%d] cardStatus = [%d] cardId = [%s] "
                                "cardSource = [%d] cardRefid = [%s] cardTime = [%d] "
                                "cardIssuingTime = [%d]",
                            __FUNCTION__,info->type,info->status,info->cardId,
                                info->source,info->refId,info->times,
                                info->issuingTime);
    return IM_TABLE_SUCCESS;    
}

/**
 * @brief 删除所有的卡信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsCardInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_CARD_TABLE_NAME_STR);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsCardLogName, "egsCardInfoDelAll error.");
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    logInfo(egsCardLogName, "[%s] OK.",__FUNCTION__);
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除指定的卡信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsCardInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_CARD_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsCardLogName, "egsCardInfoDelById id=[%d]error.", id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    logInfo(egsCardLogName, "[%s] id = %d",__FUNCTION__,id);
    return IM_TABLE_SUCCESS; 
}

int egsCardHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char timeStr[80];
    char type[40];
    char mode[40];
    int32_t total=0,i=0,j=0,offset=0;
    sDbResult_t *searchResult = NULL;
    char *data = NULL;

    logDebug(egsCardLogName, "%s.", __FUNCTION__);
    if (NULL == query)
    {
        logError(egsCardLogName, "%s: param error.", __FUNCTION__);
        return -1;
    }
    
    if (strstr(query, "csv") == NULL)
    {
        logError(egsCardLogName, "%s: expanded name error.", __FUNCTION__);
        return -1;
    }

    data = uMalloc(128*1024);
    if (NULL == data)
    {
        logError(egsCardLogName, "%s: data malloc error.", __FUNCTION__);
        return -1;
    }

    sprintf(data, "Content-Disposition: attachment; filename=cardList.csv");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, data);

    offset = sprintf(data, "%c%c%cName,Type,Mode,Times,Relay,Period,Card Number,Issuing Time\n",0xEF,0xBB,0xBF);
    mtHttpSendMsgBody(socket, data, offset);
    total = egsCardListTotalGet();
    while(i < total)
    {
        offset = 0;
        searchResult = egsCardInfoSearch(100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0)
            {
                logError(egsCardLogName, "%s: search row failed.", __FUNCTION__);
                egsSearchResultFree(searchResult);
                break;
            }
            
            for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {
                uStrSafeCopy(type, sizeof(type), egsCardTypeStrGet(atoi(searchResult->result[j+1])));
                uStrSafeCopy(mode, sizeof(mode), egsTableStatusStrGet(atoi(searchResult->result[j+2])));
                imTimetoStr(timeStr, atoi(searchResult->result[j+3]), sizeof(timeStr));
                offset += sprintf(data+offset, "%s,%s,%s,%d,%d,%s,%s,%s\n",searchResult->result[j+8], type, mode, atoi(searchResult->result[j+4]), atoi(searchResult->result[j+5])+1, searchResult->result[j+6], searchResult->result[j+7], timeStr);
            }
            i+=searchResult->row;
            egsSearchResultFree(searchResult);
            mtHttpSendMsgBody(socket, data, offset);
        }
        else
        {
            logError(egsCardLogName, "%s: search error.", __FUNCTION__);
            break;
        }
    }
    
    uFree(data);
    mtHttpSendMsgBody(socket, "0", strlen("0"));

    return 0;
}

status_t egsCardUploadByUrl(char *url, char *user, char *password)
{
    int32_t fd,writeLen,ret=OK;
    char timeStr[80];
    char type[40];
    char mode[40];
    int32_t total=0,i=0,j=0,offset=0;
    sDbResult_t *searchResult = NULL;
    char *data = NULL;

    logInfo(egsCardLogName, "%s.", __FUNCTION__);
    if (NULL == url)
    {
        logError(egsCardLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    fd = curlClientWriteOpen(url, 10, user, password, NULL, NULL, NULL, NULL);
    if (fd < 0)
    {
        logError(egsCardLogName, "%s: open failed.", __FUNCTION__);
        return ERROR;
    }
    
    data = uMalloc(128*1024);
    if (NULL == data)
    {
        logError(egsCardLogName, "%s: data malloc error.", __FUNCTION__);
        close(fd);
        return ERROR;
    }
    signal(SIGPIPE, SIG_IGN);
    offset = sprintf(data, "%c%c%cName,Type,Mode,Times,Relay,Period,Card Number,Issuing Time\n",0xEF,0xBB,0xBF);
    writeLen = uSocketSafeWriteData(fd, data, offset);
    if (writeLen != offset)
    {
        logError(egsCardLogName, "%s: head write %d error.", __FUNCTION__, writeLen);
        uFree(data);
        close(fd);
        return ERROR;
    }
    total = egsCardListTotalGet();
    logDebug(egsCardLogName, "%s: total=%d.", __FUNCTION__, total);
    while(i < total)
    {
        offset = 0;
        searchResult = egsCardInfoSearch(100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0)
            {
                logError(egsCardLogName, "%s: search row failed.", __FUNCTION__);
                egsSearchResultFree(searchResult);
                ret = ERROR;
                break;
            }
            
            for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {
                uStrSafeCopy(type, sizeof(type), egsCardTypeStrGet(atoi(searchResult->result[j+1])));
                uStrSafeCopy(mode, sizeof(mode), egsTableStatusStrGet(atoi(searchResult->result[j+2])));
                imTimetoStr(timeStr, atoi(searchResult->result[j+3]), sizeof(timeStr));
                offset += sprintf(data+offset, "%s,%s,%s,%d,%d,%s,%s,%s\n",searchResult->result[j+8], type, mode, atoi(searchResult->result[j+4]), atoi(searchResult->result[j+5])+1, searchResult->result[j+6], searchResult->result[j+7], timeStr);
            }
            i+=searchResult->row;
            egsSearchResultFree(searchResult);
            
            writeLen = uSocketSafeWriteData(fd, data, offset);
            if (writeLen != offset)
            {
                logError(egsCardLogName, "%s: head write %d error.", __FUNCTION__, writeLen);
                ret = ERROR;
                break;
            }
        }
        else
        {
            logError(egsCardLogName, "%s: search error.", __FUNCTION__);
            ret = ERROR;
            break;
        }
    }
    
    uFree(data);
    close(fd);
    logInfo(egsCardLogName, "%s: finish ret=%d.", __FUNCTION__, ret);
    return ret;
}

void egsCardInfoShow(egsCardInfo_t *info)
{
    struct tm *tm = NULL;
    char timeStr[64];
    
    if (NULL == info)
    {
        printf("%s info error \n", __FUNCTION__);
        return;
    }
    printf("+++++ id[%d] Show +++++\n", info->id);

    tm = localtime(&info->issuingTime);
    strftime(timeStr, 64, "%Y/%m/%d %H:%M:%S", tm);

    printf("-> id=%d\n", info->id);
    printf("-> type=%d\n", info->type);
    printf("-> status=%d\n", info->status);
    printf("-> issuingTime=%s\n", timeStr);
    printf("-> times=%d\n", info->times);
    printf("-> relay=%d\n", info->relay);
    printf("-> profile=%s\n", info->profile);
    printf("-> cardId=%s\n", info->cardId);
    printf("-> name=%s\n", info->name);
}

void egsCurCardInfoPrint()
{
    int total = egsCardListTotalGet();
    int i = 0;
    egsCardInfo_t info;
    
    printf("================CardInfo==================\n");
    printf("-> total=%d\n", total);
    if (total > 0)
    {
        while (i < total)
        {
            memset(&info, 0, sizeof(egsCardInfo_t));
            if (egsCardInfoGetByIndex(i, &info) == IM_TABLE_SUCCESS)
            {
                egsCardInfoShow(&info);
            }
            i++;
        }
    }
}

imTableExecResult_e egsCardUpdateInsertInit(sqlite3_stmt **stmt)
{
    int32_t result = -1;
    char sqlStr[EGS_BUFFER_LEN_256_BYTES] = {0};
    snprintf(sqlStr,EGS_BUFFER_LEN_256_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?);",
                                    EGS_CARD_TABLE_NAME_STR,EGS_ITEM_CARD_TYPE,EGS_ITEM_CARD_STATUS,EGS_ITEM_CARD_ISSUING,
                                    EGS_ITEM_CARD_TIMES,EGS_ITEM_CARD_RELAY,EGS_ITEM_CARD_PROFILE,EGS_ITEM_CARD_CARDID,
                                    EGS_ITEM_CARD_NAME,EGS_ITEM_CARD_SOURCE,EGS_ITEM_CARD_REF_ID);
    result = sqlite3_prepare_v2(sDbPtr->db, sqlStr, strlen(sqlStr), stmt, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(*stmt);
        logError(egsCardLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    return IM_TABLE_SUCCESS;
}
imTableExecResult_e egsCardUpdateInsertProcess(sqlite3_stmt* stmt,char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos)
{
    int32_t res;
    imTableExecResult_e ret = IM_TABLE_ERROR;
    int32_t relay = -1;
    if(NULL == stmt || NULL == itemArray || NULL == itemPos)
    {
        return ret;
    }
    
    relay = atoi(itemArray[itemPos[EGS_ITEM_POS_CARD_RELAY]])-1;
    if (RELAY_INVALID == relay || relay > RELAY_MAX)
    {
        logDebug(egsCardLogName, "%s relay is invalid, use default relay1!\n.", __FUNCTION__);
        relay = RELAY_1;
    }
    sqlite3_bind_int(stmt, EGS_ITEM_CARD_TYPE_DB_NUM, egsCardTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_CARD_TYPE]]));/*sql语句的第1个问号*/
    sqlite3_bind_int(stmt, EGS_ITEM_CARD_STATUS_DB_NUM, egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_CARD_STATUS]]));/*sql语句的第2个问号*/
    sqlite3_bind_int(stmt, EGS_ITEM_CARD_ISSUING_DB_NUM, time(NULL));/*sql语句的第3个问号*/
    sqlite3_bind_int(stmt, EGS_ITEM_CARD_TIMES_DB_NUM, atoi(itemArray[itemPos[EGS_ITEM_POS_CARD_TIMES]]));
    sqlite3_bind_int(stmt, EGS_ITEM_CARD_RELAY_DB_NUM, relay);
    sqlite3_bind_text(stmt, EGS_ITEM_CARD_PROFILE_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_CARD_PROFILE]], strlen(itemArray[itemPos[EGS_ITEM_POS_CARD_PROFILE]]), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_CARD_CARDID_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_CARD_CARDID]], strlen(itemArray[itemPos[EGS_ITEM_POS_CARD_CARDID]]), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_CARD_NAME_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_CARD_NAME]], strlen(itemArray[itemPos[EGS_ITEM_POS_CARD_NAME]]), NULL);
    sqlite3_bind_int(stmt, EGS_ITEM_CARD_SOURCE_DB_NUM, EGS_SOURCE_FILE_WEB);
    if(itemPos[EGS_ITEM_POS_CARD_REF_ID])
    {
        sqlite3_bind_text(stmt, EGS_ITEM_CARD_REF_ID_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_CARD_REF_ID]], strlen(itemArray[itemPos[EGS_ITEM_POS_CARD_REF_ID]]), NULL);
    }
    else
    {
        sqlite3_bind_text(stmt, EGS_ITEM_CARD_REF_ID_DB_NUM, "", strlen(""), NULL);
    }

    res = sqlite3_step(stmt);
    if(SQLITE_DONE == res)
    {
        ret = IM_TABLE_SUCCESS;
    }
    else
    {
        ret = IM_TABLE_ERROR;
    }
    sqlite3_reset(stmt);
    logDebug(egsCardLogName, "%s add res = [%d]", __FUNCTION__, res);
    return ret;
}
imTableExecResult_e egsCardUpdateInsertDestroy(sqlite3_stmt* stmt)
{
    if(stmt != NULL)
    {
        sqlite3_finalize(stmt);
        stmt = NULL;
        return IM_TABLE_SUCCESS;
    }
    logError(egsCardLogName, "%s: sqlite3 finalize error.", __FUNCTION__);
    return IM_TABLE_ERROR;
}
