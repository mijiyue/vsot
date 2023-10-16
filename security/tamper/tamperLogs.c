#include "tamperLogsApi.h"
#include "tamperApi.h"
#include "sqlite3.h"
#include "logApi.h"
#include "storageApi.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include "vSotConfigItem.h"
#include "configApi.h"

STATIC char *tamperLogsName = "vsot.tamper.logs";
STATIC sDB *sTamperDbPtr = NULL;
STATIC ulist_t *sTamperLogList = NULL;
#define TAMPER_LOGS_BUFFER_LEN  128

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t tamperLogsDbListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sTamperDbPtr, TAMPER_LOGS_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(tamperLogsName, "%s error.", __FUNCTION__);
        return 0;
    }
    return ret;
}

void tamperLogsSearchResultFree(sDbResult_t *searchResult)
{
    if (NULL == searchResult)
    {
        logWarn(tamperLogsName, "%s: param error\n", __FUNCTION__);
        return;
    }
    sDbFreeResult(sTamperDbPtr, (sDbResult_t*)searchResult);
    uFree(searchResult);
    searchResult = NULL;
}

/**
 * @brief 删除指定的防拆记录
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e tamperLogsInfoDelById(int32_t id)
{
    status_t status = ERROR;

    sDbBeginTransaction(sTamperDbPtr);
    status = sDbDeleteRow(sTamperDbPtr, TAMPER_LOGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sTamperDbPtr);
        logError(tamperLogsName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sTamperDbPtr);

    logError(tamperLogsName, "%s del id=[%d]OK.", __FUNCTION__, id);

    return IM_TABLE_SUCCESS; 
}

/**
 *@brief 获取防拆记录信息。
 *@param startTime:开始时间     endTime:结束时间
 *@return 搜索结果 要用 tamperLogsSearchResultFree 释放
 */
sDbResult_t *tamperLogsInfoGetByTime(int startTime, int endTime)
{
    char cmdStr[TAMPER_LOGS_BUFFER_LEN];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(tamperLogsName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "select * from %s where time >= %d and time <= %d;", 
                                                        TAMPER_LOGS_TABLE_NAME_STR,startTime,endTime);

    status = sDbExec(sTamperDbPtr, cmdStr, searchResult);
    if (OK != status || searchResult->row == 0)
    {
        logError(tamperLogsName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        tamperLogsSearchResultFree(searchResult);
        return NULL;
    }
    return searchResult;
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
imTableExecResult_e tamperLogsInfoGetByIndex(int32_t rowIndex, tamperLogInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(tamperLogsName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, TAMPER_LOGS_ITEM_ID);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sTamperDbPtr, TAMPER_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(tamperLogsName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sTamperDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (1 != searchResult.row)
    {
        logInfo(tamperLogsName, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sTamperDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(TAMPER_LOGS_ITEM_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(TAMPER_LOGS_ITEM_TRIGGER, searchResult.result[i]))
        {
            info->trigger = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(TAMPER_LOGS_ITEM_TIME, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sTamperDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}

/**
 *@brief 获取防拆数据库中记录信息。
 *@param  limitNums：搜索条数       offset：偏移
 *@return 搜索结果 要用 tamperLogsSearchResultFree 释放
 */
sDbResult_t *tamperLogsInfoSearch(int32_t limitNums, int32_t offset)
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
        logInfo(tamperLogsName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sTamperDbPtr, TAMPER_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(tamperLogsName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        tamperLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(tamperLogsName, "%s: get num=0\n", __FUNCTION__);
        tamperLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 * @brief 获取最新的防拆记录
 * @param newNums:需要的条数
 * @return 返回执行结果
 */
sDbResult_t *tamperLogsInfoGetNewRecords(int32_t newNums)
{
    int32_t i = 0, start = 0 ,offset = 0;
    sDbResult_t *searchResult = NULL;
    imTableExecResult_e result = IM_TABLE_ERROR;
    int32_t j = 0;
    char timeStr[80];

    offset = tamperLogsDbListTotalGet() - newNums;
    if(0 < offset && 0 < newNums)
    {
        searchResult = tamperLogsInfoSearch(newNums, offset);
    }
    else
    {
        searchResult = tamperLogsInfoSearch(tamperLogsDbListTotalGet(), 0);
    }

    if (NULL == searchResult || 0 > newNums)
    {
        logError(tamperLogsName, "%s tamperLogsInfoGetNewRecords error", __FUNCTION__);
        tamperLogsSearchResultFree(searchResult);
        return NULL;
    }
    return searchResult;
}

/**
 * @brief 添加防拆记录
 * @param info 要添加的防拆信息
 * @return 操作结果
 */
imTableExecResult_e tamperLogsInfoAdd(tamperLogInfo_t *info)
{
    tamperLogInfo_t *tempInfo  = NULL;
    if (NULL == sTamperLogList)
    {
        logError(tamperLogsName, "%s sTamperLogList error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL == info)
    {
        logError(tamperLogsName, "%s param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    tempInfo = malloc(sizeof(tamperLogInfo_t));
    if (NULL == tempInfo)
    {
        logError(tamperLogsName, "%s malloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memcpy(tempInfo, info, sizeof(tamperLogInfo_t));
    uListAppend(sTamperLogList, (addr_t)tempInfo);

    return IM_TABLE_SUCCESS;
}

imTableExecResult_e tamperLogsInfoAddToDB(tamperLogInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;
    tamperLogInfo_t delInfo;
    if (NULL == info)
    {
        logError(tamperLogsName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_TAMPER_LOGS_NUMS);
    curNums = tamperLogsDbListTotalGet();
    if (curNums >= maxNums)
    {
        /*删除旧的*/
        memset(&delInfo, 0, sizeof(tamperLogInfo_t));
        tamperLogsInfoGetByIndex(0, &delInfo);
        tamperLogsInfoDelById(delInfo.id);
    }

    if (info->issuingTime == 0)
    {
        info->issuingTime = time(NULL);
    }
    info->type = 0;

    column = TAMPER_LOGS_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(tamperLogsName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, TAMPER_LOGS_ITEM_TRIGGER);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->trigger);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, TAMPER_LOGS_ITEM_TIME);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->issuingTime);    
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, TAMPER_LOGS_ITEM_TYPE);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->type);

    ret = sDbAddRow(sTamperDbPtr, TAMPER_LOGS_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(tamperLogsName, "%s error.", __FUNCTION__);
        uFree(columnValueList);
        return IM_TABLE_ERROR;
    }
    
    info->id = ret;
    uFree(columnValueList);
    logInfo(tamperLogsName, "%s success id=[%d].", __FUNCTION__, ret);
    
    return ret;
}

STATIC status_t tamperLogsDbTableInit(const char *fileName)
{
    int32_t i = 0;
    int32_t rc = SQLITE_OK;
    sqlite3 *db = NULL;
    char* errmsg = NULL;
    char targetPath[FILE_PATH_LEN_MAX];
    char cmdStr[1024];
    
    if (NULL == fileName)
    {
        logError(tamperLogsName, "tamperLogsDbTableInit: param fileName is NULL.");
        return ERROR;
    }

    logDebug(tamperLogsName, "%s: fileName=%s create.\n", __FUNCTION__, fileName);

    memset(targetPath, 0, sizeof(targetPath));
    sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, targetPath);
    
    rc = sqlite3_open(targetPath, &db);
    if (rc != SQLITE_OK)
    {
        logError(tamperLogsName, "could not open the dbfile %s.", fileName);
        return ERROR;
    }

    rc = sqlite3_exec(db, DB_CREATE_TAMPER_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(tamperLogsName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    
    sqlite3_close(db);

    return OK;
}

/**
 * @brief 打开防拆数据库
 * @param void
 * @return OK/ERROR
 */
status_t tamperLogsOpenDatabase()
{
    sTamperLogList = uListInit(TRUE);
    if (!sTamperLogList)
    {
        logError(tamperLogsName, "%s: sTamperLogList init error.", __FUNCTION__);
    }

    if (ERROR == sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_TAMPER_LOGS, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        tamperLogsDbTableInit(SDEV_DB_FILE_TAMPER_LOGS);
        sTamperDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_TAMPER_LOGS);
    }
    else
    {
        sTamperDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_TAMPER_LOGS);
    }
    if (!sTamperDbPtr)
    {
        logError(tamperLogsName, "%s: sTamperDbPtr error.", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

