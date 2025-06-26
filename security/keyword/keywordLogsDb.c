#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>

#include "uMem.h"
#include "e_os.h"
#include "ulist.h"
#include "logApi.h"
#include "mtHttp.h"
#include "uString.h"
#include "imUtils.h"
#include "sqlite3.h"
#include "uParaUrl.h"
#include "rcw_http11.h"
#include "storageApi.h"
#include "keywordApi.h"
#include "configApi.h"
#include "storageReset.h"
#include "vSotConfigItem.h"
#include "keywordLogsDbApi.h"

STATIC char *keywordLogsName = "vsot.keyword.logs";
STATIC sDB *sKeywordDbPtr = NULL;
STATIC ulist_t *sKeywordLogList = NULL;

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t keywordLogsDbListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sKeywordDbPtr, KEYWORD_LOGS_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(keywordLogsName, "%s error.", __FUNCTION__);
        return 0;
    }

    return ret;
}

/**
 * @brief 删除所有关键字触发记录
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e keywordLogsInfoDelAll()
{
    status_t status = ERROR;

    sDbBeginTransaction(sKeywordDbPtr);
    status = sDbClearTable(sKeywordDbPtr, KEYWORD_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        sDbEndTransaction(sKeywordDbPtr);
        logError(keywordLogsName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    sDbEndTransaction(sKeywordDbPtr);
    logInfo(keywordLogsName, "%s OK.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
imTableExecResult_e keywordLogsInfoGetByIndex(int32_t rowIndex, keywordLogInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(keywordLogsName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, KEYWORD_LOGS_ITEM_ID);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sKeywordDbPtr, KEYWORD_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(keywordLogsName, "%s: sDbSearch ..error '%s'.", __FUNCTION__,
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sKeywordDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (1 != searchResult.row)
    {
        logInfo(keywordLogsName, "%s: result error column %d row %d.",
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sKeywordDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }

        if (0 == strcasecmp(KEYWORD_LOGS_ITEM_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(KEYWORD_LOGS_ITEM_TYPE, searchResult.result[i]))
        {
            snprintf(info->triggerType, sizeof(info->triggerType), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(KEYWORD_LOGS_ITEM_ACTION, searchResult.result[i]))
        {
            snprintf(info->triggerAction, sizeof(info->triggerAction), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(KEYWORD_LOGS_ITEM_TIME, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }

    sDbFreeResult(sKeywordDbPtr, &searchResult);
    return IM_TABLE_SUCCESS;
}

/**
 *@brief 获取关键字触发日志数据库中记录信息。
 *@param  limitNums：搜索条数
 *@param  offset：偏移
 *@return 搜索结果 要用 keywordLogsSearchResultFree 释放
 */
sDbResult_t *keywordLogsInfoSearch(int32_t limitNums, int32_t offset)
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
        logInfo(keywordLogsName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }

    status = sDbSearch(sKeywordDbPtr, KEYWORD_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(keywordLogsName, "%s: sDbSearch ..error '%s'.", __FUNCTION__,
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        keywordLogsSearchResultFree(searchResult);
        return NULL;
    }

    if (0 == searchResult->row)
    {
        logInfo(keywordLogsName, "%s: get num=0\n", __FUNCTION__);
        keywordLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}


sDbResult_t *keywordLogsNormalInfoSearch(searchSort_e sort, int32_t limitNums, int32_t offset)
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
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, KEYWORD_LOGS_ITEM_ID);

    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(keywordLogsName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }

    status = sDbSearch(sKeywordDbPtr, KEYWORD_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);

    if (OK != status)
    {
        logError(keywordLogsName, "%s: sDbSearch ..error '%s'.", __FUNCTION__,
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        keywordLogsSearchResultFree(searchResult);
        return NULL;
    }

    if (0 == searchResult->row)
    {
        logInfo(keywordLogsName, "%s: get num=0\n", __FUNCTION__);
        keywordLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 * @brief 获取最新的关键字触发记录
 * @param newNums:需要的条数
 * @return 返回执行结果
 */
sDbResult_t *keywordLogsInfoGetNewRecords(int32_t newNums)
{
    int32_t i = 0, start = 0 ,offset = 0;
    sDbResult_t *searchResult = NULL;
    imTableExecResult_e result = IM_TABLE_ERROR;

    offset = keywordLogsDbListTotalGet() - newNums;
    if(0 < offset && 0 < newNums)
    {
        searchResult = keywordLogsInfoSearch(newNums, offset);
    }
    else
    {
        searchResult = keywordLogsInfoSearch(keywordLogsDbListTotalGet(), 0);
    }

    if (NULL == searchResult || 0 > newNums)
    {
        logError(keywordLogsName, "%s keywordLogsInfoGetNewRecords error", __FUNCTION__);
        keywordLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 * @brief 批量删除关键字触发日志
 * @param start:起始ID. end:结束ID
 * @return 返回执行结果
 */
imTableExecResult_e keywordLogsInfoBatchDel(int32_t start, int32_t end)
{
    char cmdStr[128];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(keywordLogsName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "delete  from %s where id Between %d and %d;",
         KEYWORD_LOGS_TABLE_NAME_STR, start, end);

    status = sDbExec(sKeywordDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(keywordLogsName, "%s: sDbExec cmdStr[%s] error %s.",
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        keywordLogsSearchResultFree(searchResult);
        return IM_TABLE_ERROR;
    }

    keywordLogsSearchResultFree(searchResult);

    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除指定的关键字触发记录
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e keywordLogsInfoDelById(int32_t id)
{
    status_t status = ERROR;

    sDbBeginTransaction(sKeywordDbPtr);
    status = sDbDeleteRow(sKeywordDbPtr, KEYWORD_LOGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sKeywordDbPtr);
        logError(keywordLogsName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sKeywordDbPtr);

    logError(keywordLogsName, "%s del id=[%d]OK.", __FUNCTION__, id);

    return IM_TABLE_SUCCESS;
}

/**
 * @brief 添加关键字触发记录
 * @param info 要添加的关键字触发信息
 * @return 操作结果
 */
imTableExecResult_e keywordLogsInfoAdd(keywordLogInfo_t *info)
{
    keywordLogInfo_t *tempInfo  = NULL;

    if (NULL == sKeywordLogList)
    {
        logError(keywordLogsName, "%s sKeywordLogList error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL == info)
    {
        logError(keywordLogsName, "%s param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    tempInfo = malloc(sizeof(keywordLogInfo_t));
    if (NULL == tempInfo)
    {
        logError(keywordLogsName, "%s malloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memcpy(tempInfo, info, sizeof(keywordLogInfo_t));
    uListAppend(sKeywordLogList, (addr_t)tempInfo);

    return IM_TABLE_SUCCESS;
}

STATIC imTableExecResult_e keywordLogsInfoAddToDB(keywordLogInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;
    keywordLogInfo_t delInfo;

    if (NULL == info)
    {
        logError(keywordLogsName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_KEYWORD_LOGS_NUMS);
    curNums = keywordLogsDbListTotalGet();

    if (curNums >= maxNums)
    {
        /*删除旧的*/
        memset(&delInfo, 0, sizeof(keywordLogInfo_t));
        keywordLogsInfoGetByIndex(0, &delInfo);
        keywordLogsInfoDelById(delInfo.id);
    }

    if (info->issuingTime == 0)
    {
        info->issuingTime = time(NULL);
    }

    column = KEYWORD_LOGS_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(keywordLogsName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, KEYWORD_LOGS_ITEM_TYPE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->triggerType);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, KEYWORD_LOGS_ITEM_ACTION);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->triggerAction);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, KEYWORD_LOGS_ITEM_TIME);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%ld", info->issuingTime);

    ret = sDbAddRow(sKeywordDbPtr, KEYWORD_LOGS_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(keywordLogsName, "%s error.", __FUNCTION__);
        uFree(columnValueList);
        return IM_TABLE_ERROR;
    }

    info->id = ret;
    uFree(columnValueList);
    logInfo(keywordLogsName, "%s success id=[%d].", __FUNCTION__, ret);
    return ret;
}

STATIC void keywordLogsTaskCenter()
{
    keywordLogInfo_t *info;

    while (1)
    {
        if (uListSize(sKeywordLogList) <= 0)
        {
            sleep(5);
            continue;
        }

        sDbBeginTransaction(sKeywordDbPtr);
        while (1)
        {
            info = (keywordLogInfo_t *)uListRemove(sKeywordLogList, 0);
            if (info)
            {
                keywordLogsInfoAddToDB(info);
                uFree(info);
            }
            else
            {
                break;
            }
        }
        sDbEndTransaction(sKeywordDbPtr);
    }
}


void keywordLogsSearchResultFree(sDbResult_t *searchResult)
{
    if (NULL == searchResult)
    {
        logWarn(keywordLogsName, "%s: param error\n", __FUNCTION__);
        return;
    }

    sDbFreeResult(sKeywordDbPtr, (sDbResult_t*)searchResult);
    uFree(searchResult);
    searchResult = NULL;
}

STATIC status_t keywordLogsDbTransfer(const char *oldTableName)//转移
{

}

STATIC void keywordLogsDbCompatibleProcess()//兼容
{

}

int32_t keywordLogsHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char extraHeaderInfo[1024];
    char timeStr[80];
    sDbResult_t *searchResult = NULL;
    int32_t total=0;
    int32_t Len=0;
    int32_t i=0, j=0;
    char *data = NULL;

    logDebug(keywordLogsName, "%s start .", __FUNCTION__);

    data = uMalloc(128*1024);
    if (NULL == data)
    {
        logError(keywordLogsName, "%s: data malloc error.", __FUNCTION__);
        return -1;
    }

    memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
    snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "Content-Disposition: attachment; filename=keywordLogs.csv");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);

    memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
    Len = snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "%c%c%cTriggerType,TriggerAction,Time\n",0xEF,0xBB,0xBF);
    mtHttpSendMsgBody(socket, extraHeaderInfo, Len);

    total = keywordLogsDbListTotalGet();
    while(i < total)
    {
        searchResult = keywordLogsNormalInfoSearch(SORT_INVALID, 100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0 || KEYWORD_LOGS_COLUMN_NUM != searchResult->column)
            {
                logError(keywordLogsName, "%s: search row=%d column=%d failed.", __FUNCTION__, searchResult->row, searchResult->column);
                break;
            }

            for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {
                memset(timeStr, 0, sizeof(timeStr));
                imTimetoStr(timeStr, atoi(searchResult->result[j+3]), sizeof(timeStr));
                //TriggerType,TriggerAction,Time
                Len += sprintf(data+Len, "%s,%s,%s\n", searchResult->result[j+1], searchResult->result[j+2], timeStr);
            }
            i += searchResult->row;
            keywordLogsSearchResultFree(searchResult);
            searchResult = NULL;
            mtHttpSendMsgBody(socket, data, Len);
        }
        else
        {
            logError(keywordLogsName, "%s: search error.", __FUNCTION__);
            break;
        }
    }

    keywordLogsSearchResultFree(searchResult);
    mtHttpSendMsgBody(socket, "0", strlen("0"));
    uFree(data);

    logDebug(keywordLogsName, "%s finish .", __FUNCTION__);
    return 0;
}

STATIC int32_t keywordLogsDbEventResetPhoneProcess(const char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    storageResetType_e resetType;

    resetType = (storageResetType_e)eventParam;

    logInfo(keywordLogsName, "%s: resetType=%d.", __FUNCTION__, resetType);

    if (resetType == STORAGE_RESET_ALL)
    {
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_KEYWORD_LOGS, STORAGE_IOCTL_DELETE, NULL);
    }
    return 0;
}

STATIC status_t keywordLogsDbTableInit(const char *fileName)
{
    int32_t i = 0;
    int32_t rc = SQLITE_OK;
    sqlite3 *db = NULL;
    char* errmsg = NULL;
    char targetPath[FILE_PATH_LEN_MAX];
    char cmdStr[1024];

    if (NULL == fileName)
    {
        logError(keywordLogsName, "keywordLogsDbTableInit: param fileName is NULL.");
        return ERROR;
    }

    logDebug(keywordLogsName, "%s: fileName=%s create.\n", __FUNCTION__, fileName);

    memset(targetPath, 0, sizeof(targetPath));
    sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, targetPath);

    rc = sqlite3_open(targetPath, &db);
    if (rc != SQLITE_OK)
    {
        logError(keywordLogsName, "could not open the dbfile %s.", fileName);
        return ERROR;
    }

    rc = sqlite3_exec(db, DB_CREATE_KEYWORD_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(keywordLogsName, "%s: cmdStr[%s] error '%s'.",
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }

    sqlite3_close(db);
    return OK;
}


/**
 * @brief 打开关键字触发日志数据库
 * @param void
 * @return OK/ERROR
 */
status_t keywordLogsOpenDatabase()
{
    sKeywordLogList = uListInit(TRUE);
    if (!sKeywordLogList)
    {
        logError(keywordLogsName, "%s: sKeywordtLogList init error.", __FUNCTION__);
    }

    taskSpawn(KEYWORD_LOGS_TASK_NAME, KEYWORD_LOGS_TASK_PRIORITY, 0, KEYWORD_LOGS_TASK_STACK_SIZE, (FUNCPTR)keywordLogsTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    mtAddHttpGetFunc(NULL, KEYWORD_LOGS_EXPORT, (FUNCPTR)keywordLogsHttpExport, MT_HTTP_GET_SYNC_SELF_RSP);

    if (ERROR == sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_KEYWORD_LOGS, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        keywordLogsDbTableInit(SDEV_DB_FILE_KEYWORD_LOGS);
        sKeywordDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_KEYWORD_LOGS);
    }
    else
    {
        sKeywordDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_KEYWORD_LOGS);
        if (sKeywordDbPtr)
        {
            //keywordLogsDbCompatibleProcess();
        }
    }

    if (!sKeywordDbPtr)
    {
        logError(keywordLogsName, "%s: sKeywordDbPtr error.", __FUNCTION__);
        return ERROR;
    }

    uEventCare(STORAGE_RESET_EVENT_NAME, keywordLogsDbEventResetPhoneProcess, NULL);

    return OK;
}
