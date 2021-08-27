#include "relayLogs.h"
#include "egsApi.h"
#include "securityApi.h"
#include "sqlite3.h"
#include "logApi.h"
#include "storageApi.h"
#include "egsUtils.h"
#include "storageReset.h"
#include "mtHttp.h"
#include "uString.h"
#include "uMem.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

STATIC char *relayLogsLogName = "relay.logs";
STATIC sDB *sRelayDbPtr = NULL;

const char *egsOpenTypeStrGet(relayOpenType_e type)
{
    switch(type)
    {
        case RELAY_OPEN_TYPE_LOCALPWD:      return "Local";
        case RELAY_OPEN_TYPE_REMOTEPWD:     return "Remote";
        case RELAY_OPEN_TYPE_CARD:          return "Card";
        case RELAY_OPEN_TYPE_ACTIVE_URI:    return "Active URI";
        case RELAY_OPEN_TYPE_TR069:         return "TR069";
        case RELAY_OPEN_TYPE_WEB:           return "Web";
        case RELAY_OPEN_TYPE_INDOOR:        return "Indoor";
        case RELAY_OPEN_TYPE_TIMEOUT:       return "Timeout";
        case RELAY_OPEN_TYPE_FACE:          return "Face";

        case RELAY_OPEN_TYPE_INPUT:         return "Input";
        case RELAY_OPEN_TYPE_SMS:           return "SMS";
        case RELAY_OPEN_TYPE_CALL_STATE:    return "Call State";
        case RELAY_OPEN_TYPE_DSS:           return "Dsskey";
        case RELAY_OPEN_TYPE_HTTP_API:      return "Http Api";
        case RELAY_OPEN_TYPE_TIME_PLAN:     return "Time Plan";
        default:                            return "Open Type Unknown";
    }    
}

const char *egsOpenResultStrGet(relayOpenResult_e result)
{
    if (RELAY_OPEN_FAILED == result)
    {
        return "Fail";
    }
    else 
    {
        return "Success";
    }
}


STATIC status_t relayLogsPicRemove(int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t i;
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    sDbResult_t searchResult;
    char cmd[512];
    char extra[IM_EXTRA_DATA_LEN];
    relayOpenType_e openType = RELAY_OPEN_TYPE_MAX;
    char fullPath[FILE_PATH_LEN_MAX];

    if (id != -1)
    {
        status = sDbGetRow(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, id, &column, &columnValueList);
        if (OK != status)
        {
            if (columnValueList)
            {
                uFree(columnValueList);
            }
            logInfo(relayLogsLogName, "%s id=[%d] sDbGetRow error.", __FUNCTION__, id);
            return ERROR;
        }

        for (i = 0; i < column; i++)
        {
            if (0 == strcasecmp(RELAY_ITEM_LOGS_CURRENT_PIC, columnValueList[i].columnName))
            {
                if (strlen(columnValueList[i].columnValue))
                {
                    remove(columnValueList[i].columnValue);
                }
            }
            else if (0 == strcasecmp(RELAY_ITEM_LOGS_TYPE, columnValueList[i].columnName))
            {
                openType = atoi(columnValueList[i].columnValue);
            }
            else if (0 == strcasecmp(RELAY_ITEM_LOGS_EXTRA, columnValueList[i].columnName))
            {
                memset(extra, 0, sizeof(extra));
                uStrSafeCopy(extra, IM_EXTRA_DATA_LEN, columnValueList[i].columnValue);
            }
        }
        
        uFree(columnValueList);

        if (openType == RELAY_OPEN_TYPE_FACE)
        {
            if (strlen(extra))
            {
                memset(&searchInfo, 0, sizeof(searchInfo_t));
                searchInfo.type = TYPE_EQUAL;
                uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
                uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
                snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);

                subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
                subSearchInfo->subType = SUB_TYPE_AND;
                subSearchInfo->type = TYPE_EQUAL;
                uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_EXTRA);
                snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", extra);
                searchInfo.subSearch = subSearchInfo;

                memset(&searchResult, 0, sizeof(sDbResult_t));
                status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
                if (searchInfo.subSearch)
                {
                    egsSubSearchInfoFree(searchInfo.subSearch);
                }
                
                if (OK != status)
                {
                    logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
                        searchResult.erroMsg?searchResult.erroMsg:"param invalid");
                }
                
                if (searchResult.row <= 1)
                {
                    memset(cmd, 0, sizeof(cmd));
                    sprintf(cmd, "rm -rf %s/%s", EGS_IDENTITY_PATH, extra);
                    osaSystem(cmd);
                    logInfo(relayLogsLogName, "%s remove identity %s.", __FUNCTION__, extra);
                }
                
                sDbFreeResult(sRelayDbPtr, &searchResult);
            }
        }
    }
    else
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd ,"rm -rf %s", EGS_PICTURE_LOGS_PATH);
        osaSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd ,"rm -rf %s", EGS_IDENTITY_PATH);
        osaSystem(cmd);
    }
    return OK;
}


/**
 * @brief 获取开门记录总的数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t relayLogsListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        return 0;
    }
    
    return ret;
}

int32_t relayLogsListTotalGetByType(int type)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    subSearchInfo_t *subSearchInfo= NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t total = 0;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return 0;
    }

    if (0==type)
    {
        memset(&searchInfo, 0, sizeof(searchInfo_t));
        searchInfo.type = TYPE_NOT_EQUAL;
        uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
    }
    else
    {
        memset(&searchInfo, 0, sizeof(searchInfo_t));
        searchInfo.type = TYPE_EQUAL;
        uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        subSearchInfo->subType = SUB_TYPE_AND;
        if (1==type)
        {
            subSearchInfo->type = TYPE_NOT_EQUAL;
        }
        else
        {
            subSearchInfo->type = TYPE_EQUAL;
        }

        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_NAME);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", "");
        searchInfo.subSearch = subSearchInfo;
        
    }
    
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (searchInfo.subSearch)
    {
        relayLogsSubSearchInfoFree(searchInfo.subSearch);
    }
    
    if (OK != status || RELAY_LOGS_COLUMN_NUM != searchResult->column)
    {
        logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return 0;
    }
    
    total = searchResult->row;
    relayLogsSearchResultFree(searchResult);
    searchResult = NULL;

    return total;
    
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
imTableExecResult_e relayLogsInfoGetByIndex(int32_t rowIndex, relayLogsInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(relayLogsLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_DESC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sRelayDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (1 != searchResult.row)
    {
        logInfo(relayLogsLogName, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sRelayDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(RELAY_ITEM_LOGS_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_RELAY, searchResult.result[i]))
        {
            info->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_TYPE, searchResult.result[i]))
        {
            info->openType = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_RESULT, searchResult.result[i]))
        {
            info->openResult = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_TIME, searchResult.result[i]))
        {
            info->openTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_NAME, searchResult.result[i]))
        {
            snprintf(info->userName, sizeof(info->userName), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_EXTRA, searchResult.result[i]))
        {
            snprintf(info->extra, sizeof(info->extra), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_RECORD_PIC, searchResult.result[i]))
        {
            snprintf(info->recordPic, sizeof(info->recordPic), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_CURRENT_PIC, searchResult.result[i]))
        {
            snprintf(info->currentPic, sizeof(info->currentPic), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_STATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_REASON, searchResult.result[i]))
        {
            info->reason = atoi(searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sRelayDbPtr, &searchResult);
    
    return IM_TABLE_SUCCESS;
    
}

/**
 *@brief 获取数据库中人脸信息。
 *@param faceType 0:过人记录  1:陌生人记录 
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *relayLogsFaceInfoSearch(int32_t faceType, int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
    searchInfo.sort = SORT_DESC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;
    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    subSearchInfo->subType = SUB_TYPE_AND;
    if (faceType)
    {
        subSearchInfo->type = TYPE_EQUAL;
    }
    else
    {
        subSearchInfo->type = TYPE_NOT_EQUAL;
    }
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_NAME);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", "");
    searchInfo.subSearch = subSearchInfo;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        if (searchInfo.subSearch)
        {
            relayLogsSubSearchInfoFree(searchInfo.subSearch);
        }
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (searchInfo.subSearch)
    {
        relayLogsSubSearchInfoFree(searchInfo.subSearch);
    }
    
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(relayLogsLogName, "%s: get num=0\n", __FUNCTION__);
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

sDbResult_t *relayLogsNormalInfoSearch(int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_NOT_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
    searchInfo.sort = SORT_DESC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(relayLogsLogName, "%s: get num=0\n", __FUNCTION__);
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 * @brief 删除所有开门记录
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoDelAll()
{
    status_t status = ERROR;

    relayLogsPicRemove(-1);
    
    sDbBeginTransaction(sRelayDbPtr);
    status = sDbClearTable(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        sDbEndTransaction(sRelayDbPtr);
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sRelayDbPtr);
    
    return IM_TABLE_SUCCESS;
}

imTableExecResult_e relayLogsInfoDelByConduction(int type)
{
    subDelCondition_t *subCondition = NULL;
    deleteCondition_t deleteCondition;
    status_t res = OK;

    if (0==type)
    {
        memset(&deleteCondition, 0, sizeof(deleteCondition_t));
        deleteCondition.type = TYPE_NOT_EQUAL;
        uStrSafeCopy(deleteCondition.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        snprintf(deleteCondition.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
    }
    else if (1==type)
    {
        memset(&deleteCondition, 0, sizeof(deleteCondition_t));
        deleteCondition.type = TYPE_EQUAL;
        uStrSafeCopy(deleteCondition.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        snprintf(deleteCondition.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);

        subCondition = (subDelCondition_t *)uMalloc(sizeof(subDelCondition_t));
        if (NULL == subCondition)
        {
            return IM_TABLE_ERROR;
        }
        else
        {
            subCondition->subType = SUB_TYPE_AND;
            subCondition->type = TYPE_NOT_EQUAL;
            uStrSafeCopy(subCondition->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_NAME);
            snprintf(subCondition->columnValue, MAX_DB_ITEM_LEN, "%s", "");
            deleteCondition.subCondition = subCondition;
        }
        
    }
    else if (2==type)
    {
        memset(&deleteCondition, 0, sizeof(deleteCondition_t));
        deleteCondition.type = TYPE_EQUAL;
        uStrSafeCopy(deleteCondition.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        snprintf(deleteCondition.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);

        subCondition = (subDelCondition_t *)uMalloc(sizeof(subDelCondition_t));
        if (NULL == subCondition)
        {
            return IM_TABLE_ERROR;
        }
        else
        {
            subCondition->subType = SUB_TYPE_AND;
            subCondition->type = TYPE_EQUAL;
            uStrSafeCopy(subCondition->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_NAME);
            snprintf(subCondition->columnValue, MAX_DB_ITEM_LEN, "%s", "");
            deleteCondition.subCondition = subCondition;
        }
        
    }
    
    res = sDbDeleteWithConditions(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &deleteCondition);

    if (subCondition)
    {
        uFree(subCondition);
        subCondition = NULL;
    }
    
    if (ERROR==res)
    {
        logError(relayLogsLogName, "%s error %d.", __FUNCTION__, type);
        return IM_TABLE_ERROR;
    }

    logError(relayLogsLogName, "%s success %d .", __FUNCTION__, type);
    
    return IM_TABLE_SUCCESS;
    
}

/**
 * @brief 删除指定的开门记录
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    relayLogsPicRemove(id);
        
    sDbBeginTransaction(sRelayDbPtr);
    status = sDbDeleteRow(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s id=[%d]error.", __FUNCTION__, id);
        sDbEndTransaction(sRelayDbPtr);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sRelayDbPtr);
    
    return IM_TABLE_SUCCESS; 
}


/**
 * @brief 添加开门记录
 * @param info 要添加的开门信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
imTableExecResult_e relayLogsInfoAdd(relayLogsInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;
    relayLogsInfo_t delInfo;

    if (NULL == info)
    {
        logError(relayLogsLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    maxNums = RELAY_LOGS_LIST_NUMS_MAX;
    curNums = relayLogsListTotalGet();
    if (curNums >= maxNums)
    {
        /*删除旧的*/
        relayLogsInfoGetByIndex(0, &delInfo);
        relayLogsInfoDelById(delInfo.id);
    }

    if (info->openTime == 0)
    {
        info->openTime = time(NULL);
    }

    column = RELAY_LOGS_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(relayLogsLogName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RELAY);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->relay);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->openType);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RESULT);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->openResult);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->openTime);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_NAME);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->userName);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_EXTRA);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->extra);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RECORD_PIC);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->recordPic);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_CURRENT_PIC);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->currentPic);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_STATUS);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_REASON);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%d", info->reason);
    
    sDbBeginTransaction(sRelayDbPtr);
    ret = sDbAddRow(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        uFree(columnValueList);
        sDbEndTransaction(sRelayDbPtr);
        return IM_TABLE_ERROR;
    }
    
    info->id = ret;
    sDbEndTransaction(sRelayDbPtr);
    uFree(columnValueList);
    
    logInfo(relayLogsLogName, "%s success id=[%d].", __FUNCTION__, ret);
    
    return ret;
    
}

int32_t relayLogsHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char extraHeaderInfo[100];
    char timeStr[80];
    char type[24];
    char result[12];
    int32_t total=0,i=0,Len=0;
    relayLogsInfo_t info;

    logDebug(relayLogsLogName, "%s.", __FUNCTION__);
    if (NULL == query)
    {
        logError(relayLogsLogName, "%s: param error.", __FUNCTION__);
    }
    
    if (strstr(query, "csv")==NULL)
    {
        logError(relayLogsLogName, "%s: expanded name error.", __FUNCTION__);
        return 0;
    }

    memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=logList.csv");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);

    memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
    Len = sprintf(extraHeaderInfo, "%c%c%cRelay,Result,Name,Extra,Type,Time\n",0xEF,0xBB,0xBF);
    mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
    total = relayLogsListTotalGet();
    while(total > 0)
    {
        memset(&info, 0, sizeof(relayLogsInfo_t));
        if (relayLogsInfoGetByIndex(total, &info) == IM_TABLE_SUCCESS)
        {
            memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
            uStrSafeCopy(result, sizeof(result), egsOpenResultStrGet(info.openResult));
            uStrSafeCopy(type, sizeof(type), egsOpenTypeStrGet(info.openType));
            imTimetoStr(timeStr, info.openTime, sizeof(timeStr));
            Len = sprintf(extraHeaderInfo, "%d,%s,%s,%s,%s,%s\n",info.relay+1, result, info.userName, info.extra, type, timeStr);
            
            mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
        }
        total--;
    }
    /*
    send data
    */
    mtHttpSendMsgBody(socket, "0", strlen("0"));

    return 0;
}


void relayLogsInfoShow(relayLogsInfo_t *info)
{
    struct tm *tm = NULL;
    char timeStr[64];
    
    if (NULL == info)
    {
        printf("%s info error \n", __FUNCTION__);
    }
    printf("+++++ id[%d] Show +++++\n", info->id);

    tm = localtime(&info->openTime);
    strftime(timeStr, 64, "%Y/%m/%d %H:%M:%S", tm);

    printf("-> id=%d\n", info->id);
    printf("-> relay=%d\n", info->relay);
    printf("-> openType=%d\n", info->openType);
    printf("-> openResult=%d\n", info->openResult);
    printf("-> timeStr=%s\n", timeStr);
    printf("-> name=%s\n", info->userName);
    printf("-> extra=%s\n", info->extra);
    printf("-> recordPic=%s\n", info->recordPic);
    printf("-> currentPic=%s\n", info->currentPic);
}

void relayCurLogsInfoPrint()
{
    int total = relayLogsListTotalGet();
    int i = 0;
    relayLogsInfo_t info;
    
    printf("================LogsInfo==================\n");
    printf("-> total=%d\n", total);
    if (total > 0)
    {
        while (i < total)
        {
            memset(&info, 0, sizeof(relayLogsInfo_t));
            if (relayLogsInfoGetByIndex(i, &info) == IM_TABLE_SUCCESS)
            {
                relayLogsInfoShow(&info);
            }
            i++;
        }
    }
}



STATIC int32_t relayLogsDbEventResetPhoneProcess(const char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    storageResetType_e resetType;

    resetType = (storageResetType_e)eventParam;
    
    logInfo(relayLogsLogName, "%s: resetType=%d.", __FUNCTION__, resetType);
    
    if (resetType == STORAGE_RESET_ALL)
    {
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_RELAY, STORAGE_IOCTL_DELETE, NULL);
    }
    return 0;
}

STATIC status_t relayLogsDbTableInit(const char *fileName)
{
    int32_t i = 0;
    int32_t rc = SQLITE_OK;
    sqlite3 *db = NULL;
    char* errmsg = NULL;
    char targetPath[FILE_PATH_LEN_MAX];
    char cmdStr[1024];
    
    if (NULL == fileName)
    {
        logError(relayLogsLogName, "sdevDbEmbInitTable: param fileName is NULL.");
        return ERROR;
    }

    logDebug(relayLogsLogName, "%s: fileName=%s create.\n", __FUNCTION__, fileName);

    memset(targetPath, 0, sizeof(targetPath));
    sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, targetPath);
    
    rc = sqlite3_open(targetPath, &db);
    if (rc != SQLITE_OK)
    {
        logError(relayLogsLogName, "could not open the dbfile %s.", fileName);
        return ERROR;
    }

    rc = sqlite3_exec(db, DB_CREATE_RELAY_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(relayLogsLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    
    sqlite3_close(db);

    return OK;
    
}


/**
 * @brief 打开数据库
 * @param void
 * @return OK/ERROR
 */
status_t relayLogsOpenDatabase()
{
    mtAddHttpGetFunc(NULL, RELAY_LOG_EXPORT, (FUNCPTR)relayLogsHttpExport, MT_HTTP_GET_SYNC_SELF_RSP);
    
    if (ERROR == sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_RELAY, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        relayLogsDbTableInit(SDEV_DB_FILE_RELAY);
    }
    sRelayDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_RELAY);

    uEventCare(STORAGE_RESET_EVENT_NAME, relayLogsDbEventResetPhoneProcess, NULL);
    
    if (!sRelayDbPtr)
    {
        logError(relayLogsLogName, "%s: sDbOpen error.", __FUNCTION__);
        return ERROR;
    }
    
    return OK;
}

status_t relayLogsSubSearchInfoFree(subSearchInfo_t *subSearch)
{
    subSearchInfo_t *subSearchInfo = NULL;
    subSearchInfo_t *tmp = NULL;

    if (NULL == subSearch)
    {
        logWarn(relayLogsLogName, "%s: param error\n", __FUNCTION__);
        return ERROR;
    }
    
    for (subSearchInfo = subSearch; NULL != subSearchInfo;)
    {
        tmp = subSearchInfo->next;
        uFree(subSearchInfo);
        subSearchInfo = tmp;
    }

    return OK;
    
}


void relayLogsSearchResultFree(sDbResult_t *searchResult)
{
    if (NULL == searchResult)
    {
        logWarn(relayLogsLogName, "%s: param error\n", __FUNCTION__);
        return;
    }
    
    sDbFreeResult(sRelayDbPtr, (sDbResult_t*)searchResult);
    uFree(searchResult);
    searchResult = NULL;
}


