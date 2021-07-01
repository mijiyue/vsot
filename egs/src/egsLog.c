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

STATIC char *egsLogsLogName = "egs.logs";

STATIC status_t egsLogPicRemove(int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t i,j,total;
    searchInfo_t searchInfo;
    sDbResult_t searchResult;

    if (id != -1)
    {
        status = sDbGetRow(sDbPtr, EGS_LOGS_TABLE_NAME_STR, id, &column, &columnValueList);
        if (OK != status || EGS_LOGS_COLUMN_NUM != column || NULL == columnValueList)
        {
            if (columnValueList)
            {
                uFree(columnValueList);
            }
            logInfo(egsLogsLogName, "%s id=[%d] sDbGetRow error.", __FUNCTION__, id);
            return;
        }

        for (i = 0; i < column; i++)
        {
            if (0 == strcasecmp(EGS_ITEM_LOGS_CURRENT_PIC, columnValueList[i].columnName))
            {
                if (strlen(columnValueList[i].columnValue))
                {
                    remove(columnValueList[i].columnValue);
                }
            }
        }
        
        uFree(columnValueList);
    }
    else
    {
        total = egsLogsListTotalGet();
        if (total == 0)
        {
            return;
        }

        memset(&searchInfo, 0, sizeof(searchInfo_t));
        searchInfo.type = TYPE_ALL;
        uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
        searchInfo.sort = SORT_ASC;
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_TIME);
        searchInfo.limitNums = 1;
        
        for (i = 0; i < total; i++)
        {
            searchInfo.offset = i;
    
            memset(&searchResult, 0, sizeof(sDbResult_t));
            status = sDbSearch(sDbPtr, EGS_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
            if (OK != status)
            {
                logInfo(egsLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
                    searchResult.erroMsg?searchResult.erroMsg:"param invalid");
                sDbFreeResult(sDbPtr, &searchResult);
                continue;
            }
            
            column = searchResult.column;
            for (j = 0; j < column; j++)
            {
                if (!searchResult.result[j] || !searchResult.result[column+j])
                {
                    continue;
                }

                if (0 == strcasecmp(EGS_ITEM_LOGS_CURRENT_PIC, searchResult.result[j]))
                {
                    if (strlen(searchResult.result[column+j]))
                    {
                        remove(searchResult.result[column+j]);
                    }
                }
            }
            sDbFreeResult(sDbPtr, &searchResult);
        }
    }
    return ;
}


/**
 * @brief 获取开门记录总的数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsLogsListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sDbPtr, EGS_LOGS_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsLogsLogName, "%s error.", __FUNCTION__);
        return 0;
    }
    
    return ret;
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
egsAccessResult_e egsLogsInfoGetByIndex(int32_t rowIndex, egsLogsInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(egsLogsLogName, "%s: param error.", __FUNCTION__);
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
    status = sDbSearch(sDbPtr, EGS_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_EXEC_ERROR;
    }

    if (EGS_LOGS_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(egsLogsLogName, "%s: result error column %d row %d.", 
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
        else if (0 == strcasecmp(EGS_ITEM_LOGS_EXTRA, searchResult.result[i]))
        {
            snprintf(info->extra, sizeof(info->extra), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_LOGS_RECORD_PIC, searchResult.result[i]))
        {
            snprintf(info->recordPic, sizeof(info->recordPic), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_LOGS_CURRENT_PIC, searchResult.result[i]))
        {
            snprintf(info->currentPic, sizeof(info->currentPic), "%s", searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return EGS_ACCESS_EXEC_SUCCESS;
    
}

/**
 *@brief 获取数据库中人脸信息。
 *@param faceType 0:过人记录  1:陌生人记录 
 *@return 搜索结果 要用 egsSearchResultFree 释放
 */
sDbResult_t *egsLogsFaceInfoSearch(int32_t faceType)
{
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    sDbResult_t *searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_TYPE);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);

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
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_NAME);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", "");
    searchInfo.subSearch = subSearchInfo;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        if (searchInfo.subSearch)
        {
            egsSubSearchInfoFree(searchInfo.subSearch);
        }
        logInfo(egsLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    
    if (OK != status || EGS_LOGS_COLUMN_NUM != searchResult->column)
    {
        logError(egsLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsLogsLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}


/**
 * @brief 删除所有开门记录
 * @param void
 * @return 返回执行结果
 */
egsAccessResult_e egsLogsInfoDelAll()
{
    status_t status = ERROR;

    egsLogPicRemove(-1);
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(egsLogsLogName, "%s error.", __FUNCTION__);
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
egsAccessResult_e egsLogsInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    egsLogPicRemove(id);
        
    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_LOGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        logError(egsLogsLogName, "%s id=[%d]error.", __FUNCTION__, id);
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
egsAccessResult_e egsLogsInfoAdd(egsLogsInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;
    egsLogsInfo_t delInfo;

    if (NULL == info)
    {
        logError(egsLogsLogName, "%s: param error.", __FUNCTION__);
        return EGS_ACCESS_EXEC_ERROR;
    }

    maxNums = EGS_LOGS_LIST_NUMS_MAX;
    curNums = egsLogsListTotalGet();
    if (curNums >= maxNums)
    {
        /*删除旧的*/
        egsLogsInfoGetByIndex(0, &delInfo);
        egsLogsInfoDelById(delInfo.id);
    }

    if (info->openTime == 0)
    {
        info->openTime = time(NULL);
    }

    column = EGS_LOGS_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsLogsLogName, "%s: columnValueList uMalloc error.", __FUNCTION__);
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
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_EXTRA);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->extra);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_RECORD_PIC);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->recordPic);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_LOGS_CURRENT_PIC);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->currentPic);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_LOGS_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(egsLogsLogName, "%s error.", __FUNCTION__);
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(egsLogsLogName, "%s success id=[%d].", __FUNCTION__, ret);
    
    return ret;
    
}

int32_t egsLogsHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char extraHeaderInfo[100];
    char timeStr[80];
    char type[24];
    char result[12];
    int32_t total=0,i=0,Len=0;
    egsLogsInfo_t info;

    logDebug(egsLogsLogName, "%s.", __FUNCTION__);
    if (NULL == query)
    {
        logError(egsLogsLogName, "%s: param error.", __FUNCTION__);
    }
    
    if (strstr(query, "csv")==NULL)
    {
        logError(egsLogsLogName, "%s: expanded name error.", __FUNCTION__);
        return 0;
    }

    memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=logList.csv");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);

    memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
    Len = sprintf(extraHeaderInfo, "%c%c%cRelay,Result,Name,Extra,Type,Time\n",0xEF,0xBB,0xBF);
    mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
    total = egsLogsListTotalGet();
    while(total > 0)
    {
        memset(&info, 0, sizeof(egsLogsInfo_t));
        if (egsLogsInfoGetByIndex(total, &info) == EGS_ACCESS_EXEC_SUCCESS)
        {
            memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
            uStrSafeCopy(result, sizeof(result), egsOpenResultStrGet(info.openResult));
            uStrSafeCopy(type, sizeof(type), egsOpenTypeStrGet(info.openType));
            egsTimetoStr(timeStr, info.openTime, sizeof(timeStr));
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


void egsLogsInfoShow(egsLogsInfo_t *info)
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

void egsCurLogsInfoPrint()
{
    int total = egsLogsListTotalGet();
    int i = 0;
    egsLogsInfo_t info;
    
    printf("================LogsInfo==================\n");
    printf("-> total=%d\n", total);
    if (total > 0)
    {
        while (i < total)
        {
            memset(&info, 0, sizeof(egsLogsInfo_t));
            if (egsLogsInfoGetByIndex(i, &info) == EGS_ACCESS_EXEC_SUCCESS)
            {
                egsLogsInfoShow(&info);
            }
            i++;
        }
    }
}

