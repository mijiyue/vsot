#include "inputLogsApi.h"
#include "inputApi.h"
#include "sqlite3.h"
#include "logApi.h"
#include "storageApi.h"
#include "storageReset.h"
#include "mtHttp.h"
#include "uString.h"
#include "uMem.h"
#include "e_os.h"
#include "ulist.h"
#include "rcw_http11.h"
#include "imUtils.h"
#include "uParaUrl.h"


#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include "vSotConfigItem.h"
#include "configApi.h"

STATIC char *inputLogsName = "vsot.input.logs";
STATIC sDB *sInputDbPtr = NULL;
STATIC ulist_t *sInputLogList = NULL;

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t inputLogsDbListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sInputDbPtr, INPUT_LOGS_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(inputLogsName, "%s error.", __FUNCTION__);
        return 0;
    }
    
    return ret;
}

/**
 * @brief 删除所有输入口记录
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e inputLogsInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sInputDbPtr);
    status = sDbClearTable(sInputDbPtr, INPUT_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        sDbEndTransaction(sInputDbPtr);
        logError(inputLogsName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sInputDbPtr);
    logInfo(inputLogsName, "%s OK.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
imTableExecResult_e inputLogsInfoGetByIndex(int32_t rowIndex, inputLogInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(inputLogsName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, INPUT_LOGS_ITEM_ID);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sInputDbPtr, INPUT_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(inputLogsName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sInputDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (1 != searchResult.row)
    {
        logInfo(inputLogsName, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sInputDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(INPUT_LOGS_ITEM_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(INPUT_LOGS_ITEM_INDEX, searchResult.result[i]))
        {
            info->index = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(INPUT_LOGS_ITEM_TRIGGER, searchResult.result[i]))
        {
            info->trigger = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(INPUT_LOGS_ITEM_NAME, searchResult.result[i]))
        {
            snprintf(info->deviceName, sizeof(info->deviceName), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(INPUT_LOGS_ITEM_TIME, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(INPUT_LOGS_ITEM_ZONE_TYPE, searchResult.result[i]))
        {
            info->zone_type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(INPUT_LOGS_ITEM_IS_READ, searchResult.result[i]))
        {
            info->is_read = atoi(searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sInputDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}

/**
 *@brief 获取输入口数据库中记录信息。
 *@param  limitNums：搜索条数       offset：偏移
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *inputLogsInfoSearch(int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");

    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(inputLogsName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sInputDbPtr, INPUT_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(inputLogsName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        inputLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(inputLogsName, "%s: get num=0\n", __FUNCTION__);
        inputLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}


sDbResult_t *inputLogsNormalInfoSearch(searchSort_e sort, int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = sort;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, INPUT_LOGS_ITEM_ID);
    
    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(inputLogsName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }

    status = sDbSearch(sInputDbPtr, INPUT_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);

    if (OK != status)
    {
        logError(inputLogsName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        inputLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(inputLogsName, "%s: get num=0\n", __FUNCTION__);
        inputLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 * @brief 获取最新的input记录
 * @param newNums:需要的条数
 * @return 返回执行结果
 */
sDbResult_t *inputLogsInfoGetNewRecords(int32_t newNums)
{
    int32_t i = 0, start = 0 ,offset = 0;
    sDbResult_t *searchResult = NULL;
    imTableExecResult_e result = IM_TABLE_ERROR;

    offset = inputLogsDbListTotalGet() - newNums;    
    if(0 < offset && 0 < newNums)
    {
        searchResult = inputLogsInfoSearch(newNums, offset);
    }
    else
    {
        searchResult = inputLogsInfoSearch(inputLogsDbListTotalGet(), 0);
    }

    if (NULL == searchResult || 0 > newNums)
    {
        logError(inputLogsName, "%s inputLogsInfoGetNewRecords error", __FUNCTION__);
        inputLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    return searchResult;
}

/**
 * @brief 批量删除输入口日志
 * @param start:起始ID. end:结束ID
 * @return 返回执行结果
 */
imTableExecResult_e inputLogsInfoBatchDel(int32_t start, int32_t end)
{
    char cmdStr[128];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(inputLogsName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "delete  from %s where id Between %d and %d;", 
         INPUT_LOGS_TABLE_NAME_STR, start, end);

    status = sDbExec(sInputDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(inputLogsName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        inputLogsSearchResultFree(searchResult);
        return IM_TABLE_ERROR;
    }

    inputLogsSearchResultFree(searchResult);

    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除指定的输入口记录
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e inputLogsInfoDelById(int32_t id)
{
    status_t status = ERROR;
            
    sDbBeginTransaction(sInputDbPtr);
    status = sDbDeleteRow(sInputDbPtr, INPUT_LOGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sInputDbPtr);
        logError(inputLogsName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sInputDbPtr);

    logError(inputLogsName, "%s del id=[%d]OK.", __FUNCTION__, id);

    return IM_TABLE_SUCCESS; 
}

/**
 * @brief 添加输入口记录
 * @param info 要添加的输入口信息
 * @return 操作结果
 */
imTableExecResult_e inputLogsInfoAdd(inputLogInfo_t *info)
{
    inputLogInfo_t *tempInfo  = NULL;

    if (NULL == sInputLogList)
    {
        logError(inputLogsName, "%s sInputLogList error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL == info)
    {
        logError(inputLogsName, "%s param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    tempInfo = malloc(sizeof(inputLogInfo_t));
    if (NULL == tempInfo)
    {
        logError(inputLogsName, "%s malloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memcpy(tempInfo, info, sizeof(inputLogInfo_t));
    uListAppend(sInputLogList, (addr_t)tempInfo);

    return IM_TABLE_SUCCESS;
}

STATIC imTableExecResult_e inputLogsInfoAddToDB(inputLogInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;
    inputLogInfo_t delInfo;

    if (NULL == info)
    {
        logError(inputLogsName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_LOGS_NUMS);
    curNums = inputLogsDbListTotalGet();

    if (curNums >= maxNums)
    {
        /*删除旧的*/
        memset(&delInfo, 0, sizeof(inputLogInfo_t));
        inputLogsInfoGetByIndex(0, &delInfo);
        inputLogsInfoDelById(delInfo.id);
    }

    if (info->issuingTime == 0)
    {
        info->issuingTime = time(NULL);
    }
    info->type = 0;

    column = INPUT_LOGS_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(inputLogsName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, INPUT_LOGS_ITEM_INDEX);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->index);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, INPUT_LOGS_ITEM_TRIGGER);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->trigger);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, INPUT_LOGS_ITEM_NAME);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%s", info->deviceName);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, INPUT_LOGS_ITEM_TIME);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, INPUT_LOGS_ITEM_TYPE);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%d", info->type);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, INPUT_LOGS_ITEM_ZONE_TYPE);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%d", info->zone_type);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, INPUT_LOGS_ITEM_IS_READ);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%d", info->is_read);

    ret = sDbAddRow(sInputDbPtr, INPUT_LOGS_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(inputLogsName, "%s error.", __FUNCTION__);
        uFree(columnValueList);
        return IM_TABLE_ERROR;
    }
    
    info->id = ret;
    uFree(columnValueList);
    
    logInfo(inputLogsName, "%s success id=[%d].", __FUNCTION__, ret);
    
    return ret;
}

STATIC void inputLogsTaskCenter()
{
    inputLogInfo_t *info;
    
    while (1)
    {
        if (uListSize(sInputLogList) <= 0)
        {
            sleep(5);
            continue;
        }
        
        sDbBeginTransaction(sInputDbPtr);
        while (1)
        {
            info = (inputLogInfo_t *)uListRemove(sInputLogList, 0);
            if (info)
            {
                inputLogsInfoAddToDB(info);
                int32_t num = inputLogsCountUnread();
                uEventRaise(INPUT_LOGS_UPDATE, &num, sizeof(int32_t));
                uFree(info);
            }
            else
            {
                break;
            }
        }
        sDbEndTransaction(sInputDbPtr);
    }
}


void inputLogsSearchResultFree(sDbResult_t *searchResult)
{
    if (NULL == searchResult)
    {
        logWarn(inputLogsName, "%s: param error\n", __FUNCTION__);
        return;
    }
    
    sDbFreeResult(sInputDbPtr, (sDbResult_t*)searchResult);
    uFree(searchResult);
    searchResult = NULL;
}

STATIC status_t inputLogsDbTransfer(const char *oldTableName)//转移
{

}

STATIC void inputLogsDbCompatibleProcess()//兼容
{
    int32_t rc = SQLITE_OK;
    char* errmsg = NULL;
    char checkColumnCmd[256];
    sqlite3_stmt *stmt = NULL;
    int columnExists = 0;
    int idx = 0;

    // 定义需要检查的列名数组
    const char *columnsToCheck[] = {
        INPUT_LOGS_ITEM_ZONE_TYPE,
        INPUT_LOGS_ITEM_IS_READ
    };
    const int numColumns = sizeof(columnsToCheck) / sizeof(columnsToCheck[0]);

    for (idx = 0; idx < numColumns; idx++) {
        const char *columnName = columnsToCheck[idx];

        // 检查列是否存在
        snprintf(checkColumnCmd, sizeof(checkColumnCmd), 
            "PRAGMA table_info(%s);", INPUT_LOGS_TABLE_NAME_STR);
        rc = sqlite3_prepare_v2(sInputDbPtr->db, checkColumnCmd, -1, &stmt, NULL);
        if (rc != SQLITE_OK) {
            logError(inputLogsName, "%s: prepare failed for column %s: %s", 
                __FUNCTION__, columnName, sqlite3_errmsg(sInputDbPtr->db));
            continue;
        }

        columnExists = 0;
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const char *currentColumn = (const char *)sqlite3_column_text(stmt, 1);
            if (currentColumn && strcmp(currentColumn, columnName) == 0) {
                columnExists = 1;
                break;
            }
        }
        sqlite3_finalize(stmt);
        stmt = NULL;

        // 列不存在则添加
        if (!columnExists) {
            char alterTableCmd[128];
            snprintf(alterTableCmd, sizeof(alterTableCmd),
                "ALTER TABLE %s ADD COLUMN %s INTEGER DEFAULT 0;",
                INPUT_LOGS_TABLE_NAME_STR, columnName);

            rc = sqlite3_exec(sInputDbPtr->db, alterTableCmd, NULL, NULL, &errmsg);
            if (rc != SQLITE_OK) {
                logError(inputLogsName, "%s: Failed to add column %s: %s", 
                    __FUNCTION__, columnName, errmsg ? errmsg : "unknown error");
                sqlite3_free(errmsg);
            } else {
                logInfo(inputLogsName, "%s: Added column %s successfully", 
                    __FUNCTION__, columnName);
            }
        }
    }
}

int32_t inputLogsHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char extraHeaderInfo[1024];
    char timeStr[80];
    char type[24];
    sDbResult_t *searchResult = NULL;
    int32_t total=0;
    int32_t Len=0;
    int32_t i=0,j=0;
    int32_t inputIndex = 0;
    int32_t resType = 0;;
    char *data = NULL;
    int32_t dataLen = 128 * 1024;
    int32_t writeLen = 0;

    logDebug(inputLogsName, "%s start .", __FUNCTION__);

    data = uMalloc(dataLen);
    if (NULL == data)
    {
        logError(inputLogsName, "%s: data malloc error.", __FUNCTION__);
        return -1;
    }
    
    memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
    snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "Content-Disposition: attachment; filename=inputList.csv");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);

    memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
    Len = snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "%c%c%cIndex,Type,Status,Name,Time,ZoneType,IsRead\n",0xEF,0xBB,0xBF);
    mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
    
    total = inputLogsDbListTotalGet();
    i = 0;
    while(i < total)
    {
        Len = 0;
        searchResult = inputLogsNormalInfoSearch(SORT_INVALID, 100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0 || INPUT_LOGS_COLUMN_NUM != searchResult->column)
            {
                logError(inputLogsName, "%s: search row=%d column=%d failed.", __FUNCTION__, searchResult->row, searchResult->column);
                break;
            }

            for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {
                inputIndex = atoi(searchResult->result[j+1]);
                memset(timeStr, 0, sizeof(timeStr));
                imTimetoStr(timeStr, atoi(searchResult->result[j+4]), sizeof(timeStr));
                //Index,Type,Status,Name,Time
                writeLen = snprintf(data+Len, dataLen-Len,"%d,%d,%d,%s,%s,%d,%d\n",inputIndex,atoi(searchResult->result[j+5]),atoi(searchResult->result[j+2]),searchResult->result[j+3], timeStr,atoi(searchResult->result[j+6]),atoi(searchResult->result[j+7]));
                if (writeLen < 0 || writeLen >= (dataLen - Len))
                {
                    logError(inputLogsName, "%s: writeLen=%d error.", __FUNCTION__, writeLen);
                    break;
                }
                Len += writeLen;
            }
            i += searchResult->row;
            inputLogsSearchResultFree(searchResult);
            searchResult = NULL;
            mtHttpSendMsgBody(socket, data, Len);
        }
        else
        {
            logError(inputLogsName, "%s: search error.", __FUNCTION__);
            break;
        }
    }
    
    inputLogsSearchResultFree(searchResult);
    mtHttpSendMsgBody(socket, "0", strlen("0"));

    uFree(data);
    logDebug(inputLogsName, "%s finish .", __FUNCTION__);
    return 0;
}

int inputDataHttpExport(int32_t socket, const char *clientIp, char *query)
{
    ulist_t *queryList = NULL;
    char listType[40] = {0};
    char listMode[40] = {0};
    
    if (NULL==query)
    {
        return -1;
    }
    
    queryList = uParaUrlQuery(query);
    if (NULL == queryList)
    {
        return -1;
    }
    
    memset(listMode, 0, sizeof(listMode));
    memset(listType, 0, sizeof(listType));
    uParaQueryValueGet(queryList, "type", listType, sizeof(listType));
    uParaQueryValueGet(queryList, "mode", listMode, sizeof(listMode));
    
    if (0==strcasecmp("inputLogs", listType))
    {
        return inputLogsHttpExport(socket, clientIp, listMode);
    }
    else
    {
        logError(inputLogsName, "%s: listType=[%s] not support.", __FUNCTION__, listType);
    }
    
    return 0;
    
}

STATIC int32_t inputLogsDbEventResetPhoneProcess(const char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    storageResetType_e resetType;

    resetType = (storageResetType_e)eventParam;

    logInfo(inputLogsName, "%s: resetType=%d.", __FUNCTION__, resetType);

    if (resetType == STORAGE_RESET_ALL)
    {
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_INPUT_LOGS, STORAGE_IOCTL_DELETE, NULL);
    }
    return 0;
}

/**
 * @brief 统计is_read为1的记录数量
 * @return 符合条件的记录数，出错返回-1
 */
int32_t inputLogsCountUnread()
{
    char cmdStr[256];
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t count = -1;

    if (!sInputDbPtr) 
    {
        logError(inputLogsName, "%s: Database not initialized.", __FUNCTION__);
        return -1;
    }

    memset(&searchResult, 0, sizeof(sDbResult_t));
    snprintf(cmdStr, sizeof(cmdStr), "SELECT COUNT(*) FROM %s WHERE %s=1;", INPUT_LOGS_TABLE_NAME_STR, INPUT_LOGS_ITEM_IS_READ);

    status = sDbExec(sInputDbPtr, cmdStr, &searchResult);
    if (OK != status)
    {
        logError(inputLogsName, "%s: Query failed. Error: %s", __FUNCTION__, searchResult.erroMsg ? searchResult.erroMsg : "unknown");
        sDbFreeResult(sInputDbPtr, &searchResult);
        return -1;
    }

    if (searchResult.row == 1 && searchResult.column >= 1 && searchResult.result[searchResult.column])
    {
        count = atoi(searchResult.result[searchResult.column]);
    }
    else
    {
        logError(inputLogsName, "%s: Invalid result format. Rows=%d, Columns=%d", __FUNCTION__, searchResult.row, searchResult.column);
        count = -1;
    }

    sDbFreeResult(sInputDbPtr, &searchResult);
    return count;
}

/**
 * @brief 将所有is_read=1的记录更新为0
 * @return 返回执行结果
 */
imTableExecResult_e inputLogsMarkAllAsRead()
{
    char cmdStr[256];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    if (!sInputDbPtr) 
    {
        logError(inputLogsName, "%s: Database not initialized.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logError(inputLogsName, "%s: uMalloc failed.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    memset(searchResult, 0, sizeof(sDbResult_t));

    snprintf(cmdStr, sizeof(cmdStr), "UPDATE %s SET %s = 0 WHERE %s = 1;", INPUT_LOGS_TABLE_NAME_STR, INPUT_LOGS_ITEM_IS_READ, INPUT_LOGS_ITEM_IS_READ);

    sDbBeginTransaction(sInputDbPtr);
    status = sDbExec(sInputDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        sDbEndTransaction(sInputDbPtr);
        logError(inputLogsName, "%s error: %s", __FUNCTION__, searchResult->erroMsg ? searchResult->erroMsg : "");
        inputLogsSearchResultFree(searchResult);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sInputDbPtr);

    inputLogsSearchResultFree(searchResult);
    logInfo(inputLogsName, "%s: All is_read=1 records updated to 0.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

STATIC status_t inputLogsDbTableInit(const char *fileName)
{
    int32_t i = 0;
    int32_t rc = SQLITE_OK;
    sqlite3 *db = NULL;
    char* errmsg = NULL;
    char targetPath[FILE_PATH_LEN_MAX];
    char cmdStr[1024];
    
    if (NULL == fileName)
    {
        logError(inputLogsName, "inputLogsDbTableInit: param fileName is NULL.");
        return ERROR;
    }

    logDebug(inputLogsName, "%s: fileName=%s create.\n", __FUNCTION__, fileName);

    memset(targetPath, 0, sizeof(targetPath));
    sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, targetPath);
    
    rc = sqlite3_open(targetPath, &db);
    if (rc != SQLITE_OK)
    {
        logError(inputLogsName, "could not open the dbfile %s.", fileName);
        return ERROR;
    }

    rc = sqlite3_exec(db, DB_CREATE_INPUT_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(inputLogsName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    
    sqlite3_close(db);

    return OK;
}


/**
 * @brief 打开输入口数据库
 * @param void
 * @return OK/ERROR
 */
status_t inputLogsOpenDatabase()
{
    sInputLogList = uListInit(TRUE);
    if (!sInputLogList)
    {
        logError(inputLogsName, "%s: sInputLogList init error.", __FUNCTION__);
    }

    taskSpawn(INPUT_LOGS_TASK_NAME, INPUT_LOGS_TASK_PRIORITY, 0, INPUT_LOGS_TASK_STACK_SIZE, (FUNCPTR)inputLogsTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    mtAddHttpGetFunc(NULL, INPUT_LOG_EXPORT, (FUNCPTR)inputDataHttpExport, MT_HTTP_GET_SYNC_SELF_RSP);

    if (ERROR == sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_INPUT_LOGS, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        inputLogsDbTableInit(SDEV_DB_FILE_INPUT_LOGS);
        sInputDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_INPUT_LOGS);
        inputLogsDbCompatibleProcess(); // 新表创建后也执行兼容检查
    }
    else
    {
        sInputDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_INPUT_LOGS);
        if (sInputDbPtr)
        {
            inputLogsDbCompatibleProcess();
        }
    }

    if (!sInputDbPtr)
    {
        logError(inputLogsName, "%s: sInputDbPtr error.", __FUNCTION__);
        return ERROR;
    }

    uEventCare(STORAGE_RESET_EVENT_NAME,inputLogsDbEventResetPhoneProcess, NULL);

    return OK;
}

