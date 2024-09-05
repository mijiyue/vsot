/**
 * @file mqttLogs.c
 *
 * @brief mqtt 模块日志处理
 *
 * @author ying.chen 2023-3-13
 */

#include "mqttLogs.h"
#include "vSotConfigItem.h"
#include "sqlite3.h"
#include "logApi.h"

STATIC char *mqttLogsLogName = "mqtt.logs";
STATIC sDB *sMqttDbPtr = NULL;


int32_t mqttLogsListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sMqttDbPtr, MQTT_LOGS_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(mqttLogsLogName, "%s error.", __FUNCTION__);
        return 0;
    }
    
    return ret;
}

void mqttLogsSearchResultFree(sDbResult_t *searchResult)
{
    if (NULL == searchResult)
    {
        logWarn(mqttLogsLogName, "%s: param error\n", __FUNCTION__);
        return;
    }
    
    sDbFreeResult(sMqttDbPtr, (sDbResult_t*)searchResult);
    uFree(searchResult);
    searchResult = NULL;
}

sDbResult_t *mqttLogsInfoSearch(searchSort_e sort, int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    if (sort != SORT_INVALID)
    {
        searchInfo.sort = sort;
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, MQTT_ITEM_LOGS_TIME);
    }
    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(mqttLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sMqttDbPtr, MQTT_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logError(mqttLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        mqttLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(mqttLogsLogName, "%s: get num=0\n", __FUNCTION__);
        mqttLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}


imTableExecResult_e mqttLogsInfoGetById(int32_t id, mqttLogsInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t i = 0;
    
    if (NULL == info)
    {
        logError(mqttLogsLogName, "param error.");
        return IM_TABLE_INVALID_INFO;
    }
        
    status = sDbGetRow(sMqttDbPtr, MQTT_LOGS_TABLE_NAME_STR, id, &column, &columnValueList);
    if (OK != status || NULL == columnValueList)
    {
        if (columnValueList)
        {
            uFree(columnValueList);
        }
        logError(mqttLogsLogName, "sDbGetRow error.");
        return IM_TABLE_ERROR;
    }

    for (i = 0; i < column; i++)
    {
        if (0 == strcasecmp(MQTT_ITEM_LOGS_ID, columnValueList[i].columnName))
        {
            info->id = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(MQTT_ITEM_LOGS_NAME, columnValueList[i].columnName))
        {
            snprintf(info->name, sizeof(info->name), "%s", columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(MQTT_ITEM_LOGS_DATA, columnValueList[i].columnName))
        {
            snprintf(info->data, sizeof(info->data), "%s", columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(MQTT_ITEM_LOGS_MARK, columnValueList[i].columnName))
        {
            info->mark = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(MQTT_ITEM_LOGS_TIME, columnValueList[i].columnName))
        {
            info->time = atoi(columnValueList[i].columnValue);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    uFree(columnValueList);
    
    return IM_TABLE_SUCCESS;
}



imTableExecResult_e mqttMarkSetById(int32_t id, int32_t mark)
{
    mqttLogsInfo_t info;
    status_t status = ERROR;
    imTableExecResult_e ret;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;

    memset(&info, 0, sizeof(mqttLogsInfo_t));
    ret = mqttLogsInfoGetById(id, &info);
    if (ret != IM_TABLE_SUCCESS)
    {
        logInfo(mqttLogsLogName, "%s: not exiting.\n", __FUNCTION__);
        return IM_TABLE_NO_EXISTING;
    }

    info.mark = mark;
    
    column = MQTT_LOGS_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(mqttLogsLogName, "%s uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, MQTT_ITEM_LOGS_NAME);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info.name);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, MQTT_ITEM_LOGS_DATA);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info.data);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, MQTT_ITEM_LOGS_MARK);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info.mark);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, MQTT_ITEM_LOGS_TIME);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info.time);

    sDbBeginTransaction(sMqttDbPtr);
    status = sDbSetRow(sMqttDbPtr, MQTT_LOGS_TABLE_NAME_STR, id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(sMqttDbPtr);
    
    if (OK != status)
    {
        logError(mqttLogsLogName, "%s error.", __FUNCTION__);

        return IM_TABLE_ERROR;
    }

    return IM_TABLE_SUCCESS;    
}


imTableExecResult_e mqttLogsInfoDelById(int32_t id)
{
    status_t status = ERROR;
            
    sDbBeginTransaction(sMqttDbPtr);
    status = sDbDeleteRow(sMqttDbPtr, MQTT_LOGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sMqttDbPtr);
        logError(mqttLogsLogName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sMqttDbPtr);
    logDebug(mqttLogsLogName, "%s id=[%d]OK.", __FUNCTION__, id);
    return IM_TABLE_SUCCESS; 
}

imTableExecResult_e mqttLogsInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sMqttDbPtr);
    status = sDbClearTable(sMqttDbPtr, MQTT_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(mqttLogsLogName, "%s error.", __FUNCTION__);
        sDbEndTransaction(sMqttDbPtr);
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sMqttDbPtr);
    
    return IM_TABLE_SUCCESS;
}

imTableExecResult_e mqttLogsInfoGetByIndex(int32_t rowIndex, mqttLogsInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(mqttLogsLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, MQTT_ITEM_LOGS_TIME);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sMqttDbPtr, MQTT_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(mqttLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sMqttDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (1 != searchResult.row)
    {
        logInfo(mqttLogsLogName, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sMqttDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(MQTT_ITEM_LOGS_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(MQTT_ITEM_LOGS_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(MQTT_ITEM_LOGS_DATA, searchResult.result[i]))
        {
            snprintf(info->data, sizeof(info->data), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(MQTT_ITEM_LOGS_MARK, searchResult.result[i]))
        {
            info->mark = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(MQTT_ITEM_LOGS_TIME, searchResult.result[i]))
        {
            info->time = atoi(searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sMqttDbPtr, &searchResult);
    return IM_TABLE_SUCCESS;
    
}


imTableExecResult_e mqttLogsInfoAdd(mqttLogsInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;
    mqttLogsInfo_t delInfo;

    if (NULL == info)
    {
        logError(mqttLogsLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_MQTT_LOGS_NUMS);
    if (ERROR == maxNums)
    {
        maxNums = MQTT_LOGS_LIST_NUMS_MAX;
    }
    curNums = mqttLogsListTotalGet();
    if (curNums >= maxNums)
    {
        memset(&delInfo, 0, sizeof(mqttLogsInfo_t));
        mqttLogsInfoGetByIndex(0, &delInfo);
        mqttLogsInfoDelById(delInfo.id);
    }
    if (info->time == 0)
    {
        info->time = time(NULL);
    }

    column = MQTT_LOGS_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(mqttLogsLogName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, MQTT_ITEM_LOGS_NAME);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, MQTT_ITEM_LOGS_DATA);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->data);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, MQTT_ITEM_LOGS_MARK);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->mark);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, MQTT_ITEM_LOGS_TIME);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->time);
    
    ret = sDbAddRow(sMqttDbPtr, MQTT_LOGS_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(mqttLogsLogName, "%s error.", __FUNCTION__);
        uFree(columnValueList);
        return IM_TABLE_ERROR;
    }
    
    info->id = ret;
    uFree(columnValueList);
    
    logInfo(mqttLogsLogName, "%s success id=[%d].", __FUNCTION__, ret);
    
    return ret;
    
}


STATIC status_t mqttLogsDbTableInit(const char *fileName)
{
    int32_t i = 0;
    int32_t rc = SQLITE_OK;
    sqlite3 *db = NULL;
    char* errmsg = NULL;
    char targetPath[FILE_PATH_LEN_MAX];
    char cmdStr[1024];
    
    if (NULL == fileName)
    {
        logError(mqttLogsLogName, "%s: param fileName is NULL.", __FUNCTION__);
        return ERROR;
    }

    logDebug(mqttLogsLogName, "%s: fileName=%s create.\n", __FUNCTION__, fileName);

    memset(targetPath, 0, sizeof(targetPath));
    sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, targetPath);
    
    rc = sqlite3_open(targetPath, &db);
    if (rc != SQLITE_OK)
    {
        logError(mqttLogsLogName, "could not open the dbfile %s.", fileName);
        return ERROR;
    }

    rc = sqlite3_exec(db, DB_CREATE_MQTT_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(mqttLogsLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    
    sqlite3_close(db);

    return OK;
    
}

status_t mqttLogsOpenDatabase()
{

    if (ERROR == sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_MQTT, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        mqttLogsDbTableInit(SDEV_DB_FILE_MQTT);
        
    }
    sMqttDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_MQTT);
    
    if (!sMqttDbPtr)
    {
        logError(mqttLogsLogName, "%s: sDbOpen error.", __FUNCTION__);
        return ERROR;
    }
    
    return OK;
}

