/**
 * @file fcmsPnpDB.c
 * @brief fcmsPnpDB 数据库相关处理
 * @author Lyx 2024
 */
#include "storageApi.h"
#include "storageReset.h"
#include "sqlite3.h"
#include "uMem.h"
#include "logApi.h"
#include "fcmsPnpDb.h"
#include "uString.h"
#include "imUtils.h"
#include "uAsyncCall.h"
#include "osa.h"
#include "osaSocket.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

STATIC char *gFcmsPnpDbLog = "fcmsPnp.db";

STATIC sDB *gfcmsPnpDbPtr = NULL;
STATIC bool_t gFcmsGroupCallDbBatchMode = FALSE;

STATIC void fcmsGroupCallDbTransactionBegin(void)
{
    if (NULL == gfcmsPnpDbPtr || TRUE == gFcmsGroupCallDbBatchMode)
    {
        return;
    }

    sDbBeginTransaction(gfcmsPnpDbPtr);
}

STATIC void fcmsGroupCallDbTransactionEnd(void)
{
    if (NULL == gfcmsPnpDbPtr || TRUE == gFcmsGroupCallDbBatchMode)
    {
        return;
    }

    sDbEndTransaction(gfcmsPnpDbPtr);
}

STATIC status_t fcmsPnpDbRecreateGroupCallTable(sqlite3 *db)
{
    int32_t rc = SQLITE_OK;
    char *errmsg = NULL;
    char cmdStr[128] = {0};

    if (NULL == db)
    {
        logError(gFcmsPnpDbLog, "%s: db is NULL.", __FUNCTION__);
        return ERROR;
    }

    snprintf(cmdStr, sizeof(cmdStr), "DROP TABLE IF EXISTS %s;", FCMS_PNP_TABLE_NAME_GROUP_CALL);
    rc = sqlite3_exec(db, cmdStr, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(gFcmsPnpDbLog, "%s: cmdStr[%s] error '%s'.",
            __FUNCTION__, cmdStr, NULL == errmsg ? "" : errmsg);
        sqlite3_free(errmsg);
        errmsg = NULL;
        return ERROR;
    }

    rc = sqlite3_exec(db, DB_CREATE_FCMS_GROUP_CALL_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(gFcmsPnpDbLog, "%s: cmdStr[%s] error '%s'.",
            __FUNCTION__, DB_CREATE_FCMS_GROUP_CALL_TABLE, NULL == errmsg ? "" : errmsg);
        sqlite3_free(errmsg);
        errmsg = NULL;
        return ERROR;
    }

    return OK;
}

STATIC status_t fcmsPnpDbEnsureGroupCallTable(sqlite3 *db)
{
    sqlite3_stmt *stmt = NULL;
    int32_t rc = SQLITE_OK;
    int32_t columnCount = 0;
    char checkColumnCmd[128] = {0};
    const char *expectedColumns[] =
    {
        FCMS_GROUP_CALL_ITEM_ID,
        FCMS_GROUP_CALL_ITEM_NAME,
        FCMS_GROUP_CALL_ITEM_RULE,
        FCMS_GROUP_CALL_ITEM_PARENT_RULE,
        FCMS_GROUP_CALL_ITEM_TYPE,
        FCMS_GROUP_CALL_ITEM_SOURCE,
        FCMS_GROUP_CALL_ITEM_SIP_LINE,
        FCMS_GROUP_CALL_ITEM_IP,
        FCMS_GROUP_CALL_ITEM_SIP_NUMBER,
        FCMS_GROUP_CALL_ITEM_ALIAS,
        FCMS_GROUP_CALL_ITEM_CONTECT_ID,
        FCMS_GROUP_CALL_ITEM_CUSTOM,
    };
    bool_t expectedSchemaMatch = TRUE;

    if (NULL == db)
    {
        logError(gFcmsPnpDbLog, "%s: db is NULL.", __FUNCTION__);
        return ERROR;
    }

    snprintf(checkColumnCmd, sizeof(checkColumnCmd), "PRAGMA table_info(%s);", FCMS_PNP_TABLE_NAME_GROUP_CALL);
    rc = sqlite3_prepare_v2(db, checkColumnCmd, -1, &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        logError(gFcmsPnpDbLog, "%s: prepare error '%s'.", __FUNCTION__, sqlite3_errmsg(db));
        return ERROR;
    }

    while (SQLITE_ROW == sqlite3_step(stmt))
    {
        const char *currentColumn = (const char *)sqlite3_column_text(stmt, 1);

        if (columnCount >= sizeof(expectedColumns) / sizeof(expectedColumns[0])
            || NULL == currentColumn || 0 != strcmp(currentColumn, expectedColumns[columnCount]))
        {
            expectedSchemaMatch = FALSE;
        }
        columnCount++;
    }
    sqlite3_finalize(stmt);
    stmt = NULL;

    if (columnCount == sizeof(expectedColumns) / sizeof(expectedColumns[0]) && TRUE == expectedSchemaMatch)
    {
        return OK;
    }

    return fcmsPnpDbRecreateGroupCallTable(db);
}

/**
 * @brief 确保设备表包含deviceMac列，旧库缺失时自动补齐并回填
 */
STATIC status_t fcmsPnpDbEnsureDeviceMacColumn(sqlite3 *db, const char *tableName)
{
    sqlite3_stmt *stmt = NULL;
    int32_t rc = SQLITE_OK;
    bool_t hasDeviceMac = FALSE;
    char pragmaCmd[128] = {0};
    char alterCmd[160] = {0};
    char updateCmd[160] = {0};
    char *errmsg = NULL;

    if (NULL == db || NULL == tableName || '\0' == tableName[0])
    {
        return ERROR;
    }

    snprintf(pragmaCmd, sizeof(pragmaCmd), "PRAGMA table_info(%s);", tableName);
    rc = sqlite3_prepare_v2(db, pragmaCmd, -1, &stmt, NULL);
    if (rc != SQLITE_OK)
    {
        logError(gFcmsPnpDbLog, "%s: prepare error '%s'.", __FUNCTION__, sqlite3_errmsg(db));
        return ERROR;
    }

    while (SQLITE_ROW == sqlite3_step(stmt))
    {
        const char *currentColumn = (const char *)sqlite3_column_text(stmt, 1);

        if (NULL != currentColumn && 0 == strcmp(currentColumn, FCMS_PNP_ITEM_DEVICE_MAC))
        {
            hasDeviceMac = TRUE;
            break;
        }
    }
    sqlite3_finalize(stmt);
    stmt = NULL;

    if (TRUE == hasDeviceMac)
    {
        return OK;
    }

    snprintf(alterCmd, sizeof(alterCmd), "ALTER TABLE %s ADD COLUMN %s text;", tableName, FCMS_PNP_ITEM_DEVICE_MAC);
    rc = sqlite3_exec(db, alterCmd, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(gFcmsPnpDbLog, "%s: cmdStr[%s] error '%s'.",
            __FUNCTION__, alterCmd, NULL == errmsg ? "" : errmsg);
        sqlite3_free(errmsg);
        errmsg = NULL;
        return ERROR;
    }

    snprintf(updateCmd, sizeof(updateCmd), "UPDATE %s SET %s = %s WHERE %s IS NULL OR %s = '';",
        tableName, FCMS_PNP_ITEM_DEVICE_MAC, FCMS_PNP_ITEM_MAC, FCMS_PNP_ITEM_DEVICE_MAC, FCMS_PNP_ITEM_DEVICE_MAC);
    rc = sqlite3_exec(db, updateCmd, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(gFcmsPnpDbLog, "%s: cmdStr[%s] error '%s'.",
            __FUNCTION__, updateCmd, NULL == errmsg ? "" : errmsg);
        sqlite3_free(errmsg);
        errmsg = NULL;
        return ERROR;
    }

    return OK;
}

STATIC status_t fcmsPnpDbEnsureExtraTables(sqlite3 *db)
{
    int32_t rc = SQLITE_OK;
    char *errmsg = NULL;

    if (NULL == db)
    {
        logError(gFcmsPnpDbLog, "%s: db is NULL.", __FUNCTION__);
        return ERROR;
    }

    rc = sqlite3_exec(db, DB_CREATE_FCMS_PNP_TABLE_CONFERENCE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(gFcmsPnpDbLog, "%s: cmdStr[%s] error '%s'.",
            __FUNCTION__, DB_CREATE_FCMS_PNP_TABLE_CONFERENCE, NULL == errmsg ? "" : errmsg);
        sqlite3_free(errmsg);
        errmsg = NULL;
    }

    if (OK != fcmsPnpDbEnsureDeviceMacColumn(db, FCMS_PNP_TABLE_NAME_LATEST))
    {
        logError(gFcmsPnpDbLog, "%s: ensure latest table deviceMac failed.", __FUNCTION__);
    }

    if (OK != fcmsPnpDbEnsureDeviceMacColumn(db, FCMS_PNP_TABLE_NAME_CONFERENCE))
    {
        logError(gFcmsPnpDbLog, "%s: ensure conference table deviceMac failed.", __FUNCTION__);
    }

    rc = fcmsPnpDbEnsureGroupCallTable(db);
    if (OK != rc)
    {
        logError(gFcmsPnpDbLog, "%s: ensure group call table failed.", __FUNCTION__);
    }

    return OK;
}

void fcmsPnpSearchResultFree(sDbResult_t *searchResult)
{
    if (NULL == searchResult)
    {
        logWarn(gFcmsPnpDbLog, "%s: param error\n", __FUNCTION__);
        return;
    }
    
    sDbFreeResult(gfcmsPnpDbPtr, (sDbResult_t*)searchResult);
    uFree(searchResult);
    searchResult = NULL;
}

STATIC status_t fcmsPnpGetInfoToList(columnValue_t *columnValueList, fcmsPnpDbInfo_t *info)
{
    if (NULL == columnValueList || NULL == info)
    {
        logError(gFcmsPnpDbLog, "[%s][%d]: param error.",__FUNCTION__,__LINE__);
        return ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_MAC);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->mac);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_SOURCE);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_LOCATION);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%s", info->location);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DEV_TYPE);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->deviceType);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DEV_NAME);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->deviceName);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_USERNAME);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->username);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_PASSWORD);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->password);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DEV_IP);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->ip);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DEV_SIP);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%s", info->sip);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_CALL_MODE);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%d", info->callMode);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DOOR_USERNAME);
    snprintf(columnValueList[10].columnValue, URL_LEN_MAX, "%s", info->doorUsername);
    uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DOOR_PASSWORD);
    snprintf(columnValueList[11].columnValue, URL_LEN_MAX, "%s", info->doorPassword);
    uStrSafeCopy(columnValueList[12].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DEV_PORT);
    snprintf(columnValueList[12].columnValue, URL_LEN_MAX, "%d", info->port);
    uStrSafeCopy(columnValueList[13].columnName, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DEVICE_MAC);
    snprintf(columnValueList[13].columnValue, URL_LEN_MAX, "%s", info->deviceMac);

    return OK;
}

STATIC status_t fcmsPnpGetListToInfo(sDbResult_t searchResult, fcmsPnpDbInfo_t *info)
{
    int32_t column = 0;

    if (NULL == info)
    {
        logError(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    column = searchResult.column;
    
    if (searchResult.result[column+0])
    {
        info->id = atoi(searchResult.result[column+0]);
    }

    snprintf(info->mac, sizeof(info->mac), "%s", searchResult.result[column+1]);
    if (searchResult.column > FCMS_PNP_ITEM_DEVICE_MAC_DB_NUM && NULL != searchResult.result[column+FCMS_PNP_ITEM_DEVICE_MAC_DB_NUM])
    {
        snprintf(info->deviceMac, sizeof(info->deviceMac), "%s", searchResult.result[column+FCMS_PNP_ITEM_DEVICE_MAC_DB_NUM]);
    }
    else
    {
        snprintf(info->deviceMac, sizeof(info->deviceMac), "%s", info->mac);
    }

    if (searchResult.result[column+2])
    {
        info->source = atoi(searchResult.result[column+2]);
    }

    snprintf(info->location, sizeof(info->location), "%s", searchResult.result[column+3]);

    if (searchResult.result[column+4])
    {
        info->deviceType = atoi(searchResult.result[column+4]);
    }

    snprintf(info->deviceName, sizeof(info->deviceName), "%s", searchResult.result[column+5]);
    snprintf(info->username, sizeof(info->username), "%s", searchResult.result[column+6]);
    snprintf(info->password, sizeof(info->password), "%s", searchResult.result[column+7]);
    snprintf(info->ip, sizeof(info->ip), "%s", searchResult.result[column+8]);
    snprintf(info->sip, sizeof(info->sip), "%s", searchResult.result[column+9]);
    if (searchResult.result[column+10])
    {
        info->callMode = atoi(searchResult.result[column+10]);
    }
    snprintf(info->doorUsername, sizeof(info->doorUsername), "%s", searchResult.result[column+11]);
    snprintf(info->doorPassword, sizeof(info->doorPassword), "%s", searchResult.result[column+12]);
    if (searchResult.result[column+13])
    {
        info->port = atoi(searchResult.result[column+13]);
    }

    return OK;
}

STATIC status_t fcmsGroupCallGetInfoToList(columnValue_t *columnValueList, fcmsGroupCallEntry_t *info)
{
    if (NULL == columnValueList || NULL == info)
    {
        logError(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_NAME);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_RULE);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->rule);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_PARENT_RULE);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%s", info->parentRule);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_TYPE);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->type);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_SOURCE);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_SIP_LINE);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%d", info->sipLine);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_IP);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->ip);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_SIP_NUMBER);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->sipNumber);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_ALIAS);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%s", info->alias);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_CONTECT_ID);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%d", info->contectId);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_CUSTOM);
    snprintf(columnValueList[10].columnValue, URL_LEN_MAX, "%s", info->custom);

    return OK;
}

STATIC status_t fcmsGroupCallGetListToInfo(sDbResult_t searchResult, int32_t rowIndex, fcmsGroupCallEntry_t *info)
{
    int32_t baseIndex = 0;

    if (NULL == info || rowIndex < 0)
    {
        logError(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    if (searchResult.column != FCMS_GROUP_CALL_COLUMN_NUM || rowIndex >= searchResult.row)
    {
        logError(gFcmsPnpDbLog, "%s: result invalid column=%d row=%d rowIndex=%d.",
            __FUNCTION__, searchResult.column, searchResult.row, rowIndex);
        return ERROR;
    }

    baseIndex = searchResult.column * (rowIndex + 1);

    if (searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_ID_DB_NUM])
    {
        info->id = atoi(searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_ID_DB_NUM]);
    }

    snprintf(info->name, sizeof(info->name), "%s",
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_NAME_DB_NUM] ?
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_NAME_DB_NUM] : "");
    snprintf(info->rule, sizeof(info->rule), "%s",
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_RULE_DB_NUM] ?
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_RULE_DB_NUM] : "");
    snprintf(info->parentRule, sizeof(info->parentRule), "%s",
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_PARENT_RULE_DB_NUM] ?
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_PARENT_RULE_DB_NUM] : "");

    if (searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_TYPE_DB_NUM])
    {
        info->type = atoi(searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_TYPE_DB_NUM]);
    }

    if (searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_SOURCE_DB_NUM])
    {
        info->source = atoi(searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_SOURCE_DB_NUM]);
    }

    if (searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_SIP_LINE_DB_NUM])
    {
        info->sipLine = atoi(searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_SIP_LINE_DB_NUM]);
    }

    snprintf(info->ip, sizeof(info->ip), "%s",
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_IP_DB_NUM] ?
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_IP_DB_NUM] : "");
    snprintf(info->sipNumber, sizeof(info->sipNumber), "%s",
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_SIP_NUMBER_DB_NUM] ?
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_SIP_NUMBER_DB_NUM] : "");
    snprintf(info->alias, sizeof(info->alias), "%s",
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_ALIAS_DB_NUM] ?
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_ALIAS_DB_NUM] : "");
    if (searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_CONTECT_ID_DB_NUM])
    {
        info->contectId = atoi(searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_CONTECT_ID_DB_NUM]);
    }
    snprintf(info->custom, sizeof(info->custom), "%s",
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_CUSTOM_DB_NUM] ?
        searchResult.result[baseIndex + FCMS_GROUP_CALL_ITEM_CUSTOM_DB_NUM] : "");

    return OK;
}

STATIC int32_t fcmsPnpListTotalGetByTableName(char *tableName)
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(gfcmsPnpDbPtr, tableName);
    if (0 > ret)
    {
        logError(gFcmsPnpDbLog, "fcmsPnpListTotalGet error. table = [%s]",tableName);
        return 0;
    }
    
    return ret;
}

int32_t fcmsPnpListTotalGet()
{
    return fcmsPnpListTotalGetByTableName(FCMS_PNP_TABLE_NAME_LATEST);
}

status_t fcmsPnpDbTableClear()
{
    status_t status = ERROR;

    sDbBeginTransaction(gfcmsPnpDbPtr);
    status = sDbClearTable(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_LATEST);
    if (OK != status)
    {
        sDbEndTransaction(gfcmsPnpDbPtr);
        logError(gFcmsPnpDbLog, "%s error.", __FUNCTION__);
        return ERROR;
    }   
    sDbEndTransaction(gfcmsPnpDbPtr);
    logInfo(gFcmsPnpDbLog, "%s OK.", __FUNCTION__);
    return OK;
}

status_t fcmsPnpInfoAdd(fcmsPnpDbInfo_t *info)
{
    columnValue_t *columnValueList = NULL;
    int32_t ret = -1;
    int32_t column = 0;

    if(NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "[%s][%d]: gfcmsPnpDbPtr is NULL.", __FUNCTION__,__LINE__);
        return ERROR;
    }

    if(NULL == info)
    {
        logError(gFcmsPnpDbLog, "[%s][%d]: param error.",__FUNCTION__,__LINE__);
        return ERROR;
    }

    column = FCMS_PNP_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(sizeof(columnValue_t) * column);
    if(NULL == columnValueList)
    {
        logError(gFcmsPnpDbLog, "[%s][%d]: uMalloc error.",__FUNCTION__,__LINE__);
        return ERROR;
    }

    fcmsPnpGetInfoToList(columnValueList, info);
    sDbBeginTransaction(gfcmsPnpDbPtr);
    ret = sDbAddRow(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_LATEST, column, columnValueList);
    if (ret < 0)
    {
        uFree(columnValueList);
        columnValueList = NULL;
        sDbEndTransaction(gfcmsPnpDbPtr);
        logError(gFcmsPnpDbLog, "sDbAddRow error.");
        return ERROR;
    }
    info->id = ret;
    sDbEndTransaction(gfcmsPnpDbPtr);
    uFree(columnValueList);
    columnValueList = NULL;

    logDebug(gFcmsPnpDbLog, "[%s] fcmsPnpInfoAdd success id=[%d] "
                                "mac = [%s] deviceMac = [%s] source = [%d] location = [%s] "
                                "devType = [%d] devName = [%s] username = [%s] "
                                "doorUsername = [%s] devIp = [%s] devPort = [%d] devSip = [%s]",
                            __FUNCTION__,ret,
                                info->mac,info->deviceMac,info->source,info->location,
                                info->deviceType,info->deviceName,info->username,
                                info->doorUsername, info->ip, info->port, info->sip);

    return OK;
}

status_t fcmsPnpInfoDelById(int32_t id)
{
    status_t status = ERROR;

    if(NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    sDbBeginTransaction(gfcmsPnpDbPtr);
    status = sDbDeleteRow(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_LATEST, id);
    if (OK != status)
    {
        sDbEndTransaction(gfcmsPnpDbPtr);
        logError(gFcmsPnpDbLog, "fcmsPnpInfoDelById id=[%d]error.", id);
        return ERROR;
    }
    sDbEndTransaction(gfcmsPnpDbPtr);
    logInfo(gFcmsPnpDbLog, "[%s] id = %d",__FUNCTION__,id);
    return OK; 
}

/**
 * @brief 根据表名和列名查询对应记录ID
 */
STATIC int32_t fcmsPnpDbGetIdByColumn(const char *tableName, const char *columnName, const char *columnValue)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return id;
    }

    if (NULL == tableName || NULL == columnName || NULL == columnValue || 0 == strlen(columnValue))
    {
        logWarn(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return id;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, columnName);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", columnValue);
    searchInfo.limitNums = 1;

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, tableName, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(gFcmsPnpDbLog, "%s: sDbSearch ..error '%s'.", __FUNCTION__,
            searchResult.erroMsg ? searchResult.erroMsg : "param invalid");
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return id;
    }

    if (1 != searchResult.row)
    {
        logInfo(gFcmsPnpDbLog, "%s: result error column %d row %d.",
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return id;
    }

    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }

        if (0 == strcasecmp(FCMS_PNP_ITEM_ID, searchResult.result[i]))
        {
            id = atoi(searchResult.result[column+i]);
            break;
        }
    }

    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);

    return id;
}

int32_t fcmsPnpGetIdByMac(char *mac)
{
    return fcmsPnpDbGetIdByColumn(FCMS_PNP_TABLE_NAME_LATEST, FCMS_PNP_ITEM_MAC, mac);
}

int32_t fcmsPnpGetIdByDeviceMac(char *deviceMac)
{
    return fcmsPnpDbGetIdByColumn(FCMS_PNP_TABLE_NAME_LATEST, FCMS_PNP_ITEM_DEVICE_MAC, deviceMac);
}

status_t fcmsPnpInfoDeleteByGroupCallNumber(char *groupCallNumber)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));

    searchInfo.type = TYPE_ANY_LIKE;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_LOCATION);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s",groupCallNumber);

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(gFcmsPnpDbLog, "%s: searchResult uMalloc error.", __FUNCTION__);
        return ERROR;
    }
    
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_LATEST, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(gFcmsPnpDbLog, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        fcmsPnpSearchResultFree(searchResult);
        return ERROR;
    }

    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        if (!searchResult->result[i])
        {
            continue;
        }
        else
        {
            id = atoi(searchResult->result[i]);
            fcmsPnpInfoDelById(id);
        }
    }
    
    fcmsPnpSearchResultFree(searchResult);

    return OK;
    
}

status_t fcmsPnpInfoGetByMac(char *mac, fcmsPnpDbInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    int32_t i = 0;
    
    if (NULL == info)
    {
        logError(gFcmsPnpDbLog, "param error.");
        return ERROR;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_MAC);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", mac);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_LATEST, &searchInfo, &searchResult);
    if (OK != status || FCMS_PNP_COLUMN_NUM != searchResult.column)
    {
        logError(gFcmsPnpDbLog, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(gFcmsPnpDbLog, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    fcmsPnpGetListToInfo(searchResult, info);
    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
    
    return OK;
}

status_t fcmsPnpInfoSetById(int32_t id, fcmsPnpDbInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int i = 0;

    if (NULL == info)
    {
        logError(gFcmsPnpDbLog, "%s param error.", __FUNCTION__);
        return ERROR;
    }

    column = FCMS_PNP_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(gFcmsPnpDbLog, "%s uMalloc error.", __FUNCTION__);
        return ERROR;
    }

    fcmsPnpGetInfoToList(columnValueList, info);
    
    sDbBeginTransaction(gfcmsPnpDbPtr);
    status = sDbSetRow(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_LATEST, id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(gfcmsPnpDbPtr);
    
    if (OK != status)
    {
        logError(gFcmsPnpDbLog, "%s error.", __FUNCTION__);

        return ERROR;
    }

    logDebug(gFcmsPnpDbLog, "[%s] fcmsPnpInfoSetById success id=[%d] "
                                "mac = [%s] deviceMac = [%s] source = [%d] location = [%s] "
                                "devType = [%d] devName = [%s] username = [%s] "
                                "doorUsername = [%s] devIp = [%s] devSip = [%s]"
                                "devPort = [%d]",
                            __FUNCTION__,id,
                                info->mac,info->deviceMac,info->source,info->location,
                                info->deviceType,info->deviceName,info->username,
                                info->doorUsername, info->ip, info->sip, info->port);

    return OK;    
}

status_t fcmsPnpInfoGetByIndex(int32_t rowIndex, fcmsPnpDbInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_ID);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_LATEST, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(gFcmsPnpDbLog, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    if (FCMS_PNP_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(gFcmsPnpDbLog, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }
    
    fcmsPnpGetListToInfo(searchResult, info);
    
    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
    
    return OK;
    
}

/**
 * @brief 将号码中的*转换为.
 */
void fcmsPnpChangeStarToDotFormat(char *number)
{
    int32_t i = 0;

    if (NULL == number)
    {
        return;
    }

    for (i=0; i<strlen(number); i++)
    {
        if (number[i] == '*')
        {
            number[i] = '.';
        }
    }
}

/**
 * @brief 检验字符串是否是IP地址
 * @pram string 要验证的字符串
 * @return 如果不是IP，返回-1
 */
int32_t fcmsPnpIsValidateIpFormat(char *string)
{
    char ipDotNumber[4];
    char *searchStart = NULL;
    char *index = NULL;
    char *endIndex = NULL;
    int32_t number = 0;
    int32_t i = 0;
    char newIpNumber[48] = {'\0'};
    
    
    if (string==NULL || strlen(string)==0)
    {
        return -1;
    }

    memset(newIpNumber, 0, sizeof(newIpNumber));
    uStrSafeCopy(newIpNumber, sizeof(newIpNumber), string);

    fcmsPnpChangeStarToDotFormat(newIpNumber);

    if (sockIsValidAddr(newIpNumber))
    {
        return 0;
    }
    else
    {
        return -1;
    }

}

/**
 * @brief 检验号码是否是IP地址，可以是带端口的号码
 * @param number 要检查的号码
 * @return 如果不是IP 返回-1
 */
int32_t fcmsPnpNumberIsIp(char *number)
{
    int32_t ret = 0;
    char *str = NULL;
    char *pLeftBracket = NULL;
    char *pRightBracket = NULL;
    char ipStr[48];

    if (NULL == number)
    {
        return -1;
    }

    memset(ipStr, 0, sizeof(ipStr));
    str = strchr(number,':');

    pLeftBracket = strchr(number, '[');
    if (pLeftBracket)
    {
        pRightBracket = strchr(pLeftBracket, ']');
    }
    
    if (pLeftBracket && pRightBracket && pRightBracket>pLeftBracket)
    {
        if (str>pLeftBracket && str<pRightBracket)
        {
            str = strchr(pRightBracket+1, ':');
        }
    }
    
    if (str)
    {
        uStrnSafeCopy(ipStr, sizeof(ipStr), number, str-number);
    }
    else
    {
        snprintf(ipStr, sizeof(ipStr), "%s", number);
    }
    
    ret = fcmsPnpIsValidateIpFormat(ipStr);

    if (ret < 0)
    {
        logWarn(gFcmsPnpDbLog, "num=[%s] is ip? ret = %d", ipStr, ret);
    }
    
    return ret;
}

fcmsPnpDeviceType_e fcmsPnpGetDeviceTypeByNumber(char *number)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    fcmsPnpDeviceType_e type = 0;

    if(NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return type;
    }

    if (NULL == number || 0 == strlen(number))
    {
        logWarn(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return type;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");

    if(-1 == fcmsPnpNumberIsIp(number))
    {
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DEV_SIP);
    }
    else
    {
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DEV_IP);
    }

    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", number);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_LATEST, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(gFcmsPnpDbLog, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return type;
    }

    if (1 != searchResult.row)
    {
        logInfo(gFcmsPnpDbLog, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return type;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(FCMS_PNP_ITEM_DEV_TYPE, searchResult.result[i]))
        {
            type = atoi(searchResult.result[column+i]);   
            break;
        }
    }
    
    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
    
    return type;
}

/**
 * @brief 系统启动时初始化数据表
 */
STATIC status_t fcmsPnpDbTableInit(const char *fileName)
{
    int32_t rc = SQLITE_OK;
    sqlite3 *db = NULL;
    char* errmsg = NULL;
    char targetPath[FILE_PATH_LEN_MAX];
    
    if (NULL == fileName)
    {
        logError(gFcmsPnpDbLog, "sdevDbEmbInitTable: param fileName is NULL.");
        return ERROR;
    }

    logDebug(gFcmsPnpDbLog, "%s: fileName=%s create.\n", __FUNCTION__, fileName);

    memset(targetPath, 0, sizeof(targetPath));
    sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, targetPath);
    
    rc = sqlite3_open(targetPath, &db);
    if (rc != SQLITE_OK)
    {
        logError(gFcmsPnpDbLog, "could not open the dbfile %s.", fileName);
        return ERROR;
    }

    rc = sqlite3_exec(db, DB_CREATE_FCMS_PNP_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(gFcmsPnpDbLog, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, DB_CREATE_FCMS_PNP_TABLE, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }

    fcmsPnpDbEnsureExtraTables(db);

    sqlite3_close(db);

    return OK;
    
}

status_t fcmsPnpDeleteDatabase()
{
    sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_FCMS_PNP, STORAGE_IOCTL_DELETE, NULL);
    return OK;
}

STATIC void fcmsPnpDbTableDrop(const char *tableName)
{
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;
    char cmdStr[FILE_NAME_LEN_MAX] = {0};

    if (!tableName)
    {
        logError(gFcmsPnpDbLog, "%s param error.", __FUNCTION__);
        return ;
    }

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(gFcmsPnpDbLog, "%s: searchResult uMalloc error.", __FUNCTION__);
        return;
    }

    sprintf(cmdStr, "DROP TABLE IF EXISTS %s;", tableName);
    status = sDbExec(gfcmsPnpDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(gFcmsPnpDbLog, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
    }
    
    fcmsPnpSearchResultFree(searchResult);
    return ;
}

STATIC status_t fcmsPnpDbTableNew()
{
    int32_t rc = SQLITE_OK;
    char* errmsg = NULL;

    rc = sqlite3_exec(gfcmsPnpDbPtr->db, DB_CREATE_FCMS_PNP_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(gFcmsPnpDbLog, "%s: error '%s'.", 
            __FUNCTION__, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }

    fcmsPnpDbEnsureExtraTables(gfcmsPnpDbPtr->db);

    return OK;
    
}

STATIC status_t fcmsPnpDbTransfer(const char *oldTableName)
{
    sqlite3_stmt* stmtOld = NULL, *stmtNew = NULL;
    int32_t ret = 0,total = 0,result=OK;
    const char *msg;
    char sql[PNP_MQTT_BUFFER_SIZE_256] = {0};
    unsigned char username[FCMS_PNP_USERNAME_LEN] = {0};
    unsigned char password[FCMS_PNP_PASSWORD_LEN] = {0};

    if (!oldTableName)
    {
        logError(gFcmsPnpDbLog, "%s: oldTableName null .", __FUNCTION__);
        return ERROR;
    }
    
    total = fcmsPnpListTotalGetByTableName(oldTableName);
    if (total > 0)
    {
        sDbBeginTransaction(gfcmsPnpDbPtr);
        memset(sql, 0, sizeof(sql));
        snprintf(sql, sizeof(sql), "SELECT * FROM %s;", oldTableName);
        result = sqlite3_prepare_v2(gfcmsPnpDbPtr->db, sql, strlen(sql), &stmtOld, NULL);
        if (SQLITE_OK != result)
        {
            logError(gFcmsPnpDbLog, "%s: [%s] prepare error.", __FUNCTION__, sql);
            goto TRANS_FAIL;
        }

        memset(sql, 0, sizeof(sql));
        snprintf(sql,sizeof(sql),"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
                                        FCMS_PNP_TABLE_NAME_LATEST,FCMS_PNP_ITEM_MAC,FCMS_PNP_ITEM_SOURCE,FCMS_PNP_ITEM_LOCATION,
                                        FCMS_PNP_ITEM_DEV_TYPE,FCMS_PNP_ITEM_DEV_NAME,FCMS_PNP_ITEM_USERNAME,FCMS_PNP_ITEM_PASSWORD,
                                        FCMS_PNP_ITEM_DEV_IP,FCMS_PNP_ITEM_DEV_SIP,FCMS_PNP_ITEM_CALL_MODE,FCMS_PNP_ITEM_DOOR_USERNAME,
                                        FCMS_PNP_ITEM_DOOR_PASSWORD,FCMS_PNP_ITEM_DEV_PORT,FCMS_PNP_ITEM_DEVICE_MAC);
        result = sqlite3_prepare_v2(gfcmsPnpDbPtr->db, sql, strlen(sql), &stmtNew, NULL);
        if (SQLITE_OK != result)
        {
            logError(gFcmsPnpDbLog, "%s: [%s] prepare error.", __FUNCTION__, sql);
            goto TRANS_FAIL;
        }

        while (SQLITE_ROW == sqlite3_step(stmtOld))
        {
            msg = sqlite3_column_text(stmtOld, FCMS_PNP_ITEM_MAC_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_MAC_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_MAC_DB_NUM, "", 0, NULL);
            }

            sqlite3_bind_int(stmtNew, FCMS_PNP_ITEM_SOURCE_DB_NUM, sqlite3_column_int(stmtOld, FCMS_PNP_ITEM_SOURCE_DB_NUM));

            msg = sqlite3_column_text(stmtOld, FCMS_PNP_ITEM_LOCATION_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_LOCATION_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_LOCATION_DB_NUM, "", 0, NULL);
            }

            sqlite3_bind_int(stmtNew, FCMS_PNP_ITEM_DEV_TYPE_DB_NUM, sqlite3_column_int(stmtOld, FCMS_PNP_ITEM_DEV_TYPE_DB_NUM));

            msg = sqlite3_column_text(stmtOld, FCMS_PNP_ITEM_DEV_NAME_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DEV_NAME_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DEV_NAME_DB_NUM, "", 0, NULL);
            }

            msg = sqlite3_column_text(stmtOld, FCMS_PNP_ITEM_USERNAME_DB_NUM);
            if (msg)
            {
                snprintf(username,sizeof(username),"%s",msg);
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_USERNAME_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_USERNAME_DB_NUM, "", 0, NULL);
            }

            msg = sqlite3_column_text(stmtOld, FCMS_PNP_ITEM_PASSWORD_DB_NUM);
            if (msg)
            {
                snprintf(password,sizeof(password),"%s",msg);
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_PASSWORD_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_PASSWORD_DB_NUM, "", 0, NULL);
            }

            msg = sqlite3_column_text(stmtOld, FCMS_PNP_ITEM_DEV_IP_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DEV_IP_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DEV_IP_DB_NUM, "", 0, NULL);
            }

            msg = sqlite3_column_text(stmtOld, FCMS_PNP_ITEM_DEV_SIP_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DEV_SIP_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DEV_SIP_DB_NUM, "", 0, NULL);
            }

            sqlite3_bind_int(stmtNew, FCMS_PNP_ITEM_CALL_MODE_DB_NUM, sqlite3_column_int(stmtOld, FCMS_PNP_ITEM_CALL_MODE_DB_NUM));

            msg = sqlite3_column_text(stmtOld, FCMS_PNP_ITEM_DOOR_USERNAME_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DOOR_USERNAME_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DOOR_USERNAME_DB_NUM, username, strlen(username), NULL);
            }

            msg = sqlite3_column_text(stmtOld, FCMS_PNP_ITEM_DOOR_PASSWORD_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DOOR_PASSWORD_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DOOR_PASSWORD_DB_NUM, password,strlen(password), NULL);
            }

            sqlite3_bind_int(stmtNew, FCMS_PNP_ITEM_DEV_PORT_DB_NUM, sqlite3_column_int(stmtOld, FCMS_PNP_ITEM_DEV_PORT_DB_NUM));

            msg = sqlite3_column_text(stmtOld, FCMS_PNP_ITEM_MAC_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DEVICE_MAC_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtNew, FCMS_PNP_ITEM_DEVICE_MAC_DB_NUM, "", 0, NULL);
            }

            ret = sqlite3_step(stmtNew);
            if (SQLITE_DONE != ret)
            {
                logWarn(gFcmsPnpDbLog, "%s add failed ret = [%d]", __FUNCTION__, ret);
            }
            sqlite3_reset(stmtNew);
        }
    }

TRANS_FAIL:

    if (stmtOld)
    {
        sqlite3_finalize(stmtOld);
    }
    if (stmtNew)
    {
        sqlite3_finalize(stmtNew);
    }
    sDbEndTransaction(gfcmsPnpDbPtr);

    fcmsPnpDbTableDrop(oldTableName);

    uFree(oldTableName);

    return result;

}

STATIC void fcmsPnpDbCompatibleProcess()
{
    char cmdStr[FILE_NAME_LEN_MAX] = {0};
    char fcmsPnpTableName[FILE_NAME_LEN_MAX] = {0};
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;
    sDbResult_t *searchResult1 = NULL;
    int column = 0, ret = -1, i;

    logInfo(gFcmsPnpDbLog, "%s start.", __FUNCTION__);

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logError(gFcmsPnpDbLog, "%s: searchResult uMalloc error.", __FUNCTION__);
        return ;
    }

    snprintf(cmdStr,sizeof(cmdStr), "select name from sqlite_master where type='table' order by name;");
    status = sDbExec(gfcmsPnpDbPtr, cmdStr, searchResult);
    if (OK == status)
    {
        column = (searchResult->row-1);
        for (i = 0; i < column; i++)
        {
            if (0 == strcmp(FCMS_PNP_TABLE_NAME_STR, searchResult->result[searchResult->column+i]) || \
                0 == strcmp(FCMS_PNP_TABLE_NAME_STR_V1, searchResult->result[searchResult->column+i]))
            {
                uStrSafeCopy(fcmsPnpTableName, FILE_NAME_LEN_MAX, searchResult->result[searchResult->column+i]);
                break;
            }
            else
            {
                //do nothing
            }
        }
    }

    fcmsPnpSearchResultFree(searchResult);
    searchResult = NULL;

    if(0 != strlen(fcmsPnpTableName))
    {
        fcmsPnpDbTableNew();
        uAsyncCall((FUNCPTR)fcmsPnpDbTransfer, uStrGetCopy(fcmsPnpTableName));
    }
    else
    {
        logInfo(gFcmsPnpDbLog, "%s not need to be migrated.", __FUNCTION__);
    }

    return ;
}

status_t fcmsPnpOpenDatabase()
{
    if (ERROR == sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_FCMS_PNP, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        /*第一次启动，没有db文件*/
        fcmsPnpDbTableInit(SDEV_DB_FILE_FCMS_PNP);
        gfcmsPnpDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_FCMS_PNP);
    }
    else
    {
        gfcmsPnpDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_FCMS_PNP);
        if (gfcmsPnpDbPtr)
        {
            fcmsPnpDbCompatibleProcess();
        }
    }
    
    if (!gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: sDbOpen error.", __FUNCTION__);
        return ERROR;
    }

    fcmsPnpDbEnsureExtraTables(gfcmsPnpDbPtr->db);

    return OK;
}

/*---------------群呼接口------------------*/

int32_t fcmsGroupCallDbListTotalGet()
{
    return fcmsPnpListTotalGetByTableName(FCMS_PNP_TABLE_NAME_GROUP_CALL);
}

status_t fcmsGroupCallDbTableClear()
{
    status_t status = ERROR;

    if (NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    fcmsGroupCallDbTransactionBegin();
    status = sDbClearTable(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_GROUP_CALL);
    if (OK != status)
    {
        fcmsGroupCallDbTransactionEnd();
        logError(gFcmsPnpDbLog, "%s error.", __FUNCTION__);
        return ERROR;
    }
    fcmsGroupCallDbTransactionEnd();
    logInfo(gFcmsPnpDbLog, "%s OK.", __FUNCTION__);
    return OK;
}

status_t fcmsGroupCallDbInfoAdd(fcmsGroupCallEntry_t *info)
{
    columnValue_t *columnValueList = NULL;
    int32_t ret = -1;
    int32_t column = 0;

    if (NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    if (NULL == info)
    {
        logError(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    column = FCMS_GROUP_CALL_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(sizeof(columnValue_t) * column);
    if (NULL == columnValueList)
    {
        logError(gFcmsPnpDbLog, "%s: uMalloc error.", __FUNCTION__);
        return ERROR;
    }

    fcmsGroupCallGetInfoToList(columnValueList, info);
    fcmsGroupCallDbTransactionBegin();
    ret = sDbAddRow(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_GROUP_CALL, column, columnValueList);
    if (ret < 0)
    {
        uFree(columnValueList);
        columnValueList = NULL;
        fcmsGroupCallDbTransactionEnd();
        logError(gFcmsPnpDbLog, "%s: sDbAddRow error.", __FUNCTION__);
        return ERROR;
    }
    info->id = ret;
    fcmsGroupCallDbTransactionEnd();
    uFree(columnValueList);
    columnValueList = NULL;

    return OK;
}

status_t fcmsGroupCallDbInfoDelById(int32_t id)
{
    status_t status = ERROR;

    if (NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    fcmsGroupCallDbTransactionBegin();
    status = sDbDeleteRow(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_GROUP_CALL, id);
    if (OK != status)
    {
        fcmsGroupCallDbTransactionEnd();
        logError(gFcmsPnpDbLog, "%s: id=[%d] error.", __FUNCTION__, id);
        return ERROR;
    }
    fcmsGroupCallDbTransactionEnd();

    return OK;
}

status_t fcmsGroupCallDbInfoGetByRule(char *rule, int32_t source, fcmsGroupCallEntry_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t rowIndex = 0;
    fcmsGroupCallEntry_t infoTemp = {0};

    if (NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    if (NULL == rule || 0 == strlen(rule) || NULL == info)
    {
        logError(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_RULE);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", rule);

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_GROUP_CALL, &searchInfo, &searchResult);
    if (OK != status)
    {
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    for (rowIndex = 0; rowIndex < searchResult.row; rowIndex++)
    {
        memset(&infoTemp, 0, sizeof(infoTemp));
        if (OK != fcmsGroupCallGetListToInfo(searchResult, rowIndex, &infoTemp))
        {
            continue;
        }

        if (infoTemp.source == source)
        {
            *info = infoTemp;
            sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
            return OK;
        }
    }

    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
    return ERROR;
}

status_t fcmsGroupCallDbInfoSetById(int32_t id, fcmsGroupCallEntry_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;

    if (NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    if (NULL == info)
    {
        logError(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    column = FCMS_GROUP_CALL_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(gFcmsPnpDbLog, "%s: uMalloc error.", __FUNCTION__);
        return ERROR;
    }

    fcmsGroupCallGetInfoToList(columnValueList, info);

    fcmsGroupCallDbTransactionBegin();
    status = sDbSetRow(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_GROUP_CALL, id, column, columnValueList);
    uFree(columnValueList);
    columnValueList = NULL;
    fcmsGroupCallDbTransactionEnd();

    if (OK != status)
    {
        logError(gFcmsPnpDbLog, "%s: error.", __FUNCTION__);
        return ERROR;
    }

    return OK;
}

status_t fcmsGroupCallDbInfoGetByIndex(int32_t rowIndex, fcmsGroupCallEntry_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;

    if (NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    if (NULL == info || rowIndex < 0)
    {
        logError(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_ID);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_GROUP_CALL, &searchInfo, &searchResult);
    if (OK != status)
    {
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    status = fcmsGroupCallGetListToInfo(searchResult, 0, info);
    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);

    return status;
}

status_t fcmsGroupCallDbAllInfoGet(fcmsGroupCallEntry_t **infoList, int32_t *count)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    fcmsGroupCallEntry_t *list = NULL;
    int32_t i = 0;
    int32_t totalRows = 0;

    if (NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    if (NULL == infoList || NULL == count)
    {
        logError(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    *infoList = NULL;
    *count = 0;

    totalRows = fcmsGroupCallDbListTotalGet();
    if (totalRows <= 0)
    {
        return OK;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, FCMS_GROUP_CALL_ITEM_ID);
    searchInfo.limitNums = totalRows;

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_GROUP_CALL, &searchInfo, &searchResult);
    if (OK != status)
    {
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    if (searchResult.row <= 0)
    {
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return OK;
    }

    if (searchResult.column != FCMS_GROUP_CALL_COLUMN_NUM)
    {
        logError(gFcmsPnpDbLog, "%s: result invalid column=%d row=%d.",
                 __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    list = (fcmsGroupCallEntry_t *)malloc(sizeof(fcmsGroupCallEntry_t) * searchResult.row);
    if (NULL == list)
    {
        logError(gFcmsPnpDbLog, "%s: malloc failed. row=%d", __FUNCTION__, searchResult.row);
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    memset(list, 0, sizeof(fcmsGroupCallEntry_t) * searchResult.row);
    for (i = 0; i < searchResult.row; i++)
    {
        if (OK != fcmsGroupCallGetListToInfo(searchResult, i, &list[i]))
        {
            free(list);
            sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
            return ERROR;
        }
    }

    *infoList = list;
    *count = searchResult.row;
    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
    return OK;
}

status_t fcmsGroupCallDbBatchBegin(void)
{
    if (NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    if (TRUE == gFcmsGroupCallDbBatchMode)
    {
        return OK;
    }

    gFcmsGroupCallDbBatchMode = TRUE;
    sDbBeginTransaction(gfcmsPnpDbPtr);
    return OK;
}

status_t fcmsGroupCallDbBatchEnd(void)
{
    if (NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    if (FALSE == gFcmsGroupCallDbBatchMode)
    {
        return OK;
    }

    sDbEndTransaction(gfcmsPnpDbPtr);
    gFcmsGroupCallDbBatchMode = FALSE;
    return OK;
}

/*---------------会议接口，使用表2------------------*/

int32_t fcmsPnpConfListTotalGet()
{
    return fcmsPnpListTotalGetByTableName(FCMS_PNP_TABLE_NAME_CONFERENCE);
}

status_t fcmsPnpConfInfoAdd(fcmsPnpDbInfo_t *info)
{
    columnValue_t *columnValueList = NULL;
    int32_t ret = -1;
    int32_t column = 0;

    if(NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "[%s][%d]: gfcmsPnpDbPtr is NULL.", __FUNCTION__,__LINE__);
        return ERROR;
    }

    if(NULL == info)
    {
        logError(gFcmsPnpDbLog, "[%s][%d]: param error.",__FUNCTION__,__LINE__);
        return ERROR;
    }

    column = FCMS_PNP_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(sizeof(columnValue_t) * column);
    if(NULL == columnValueList)
    {
        logError(gFcmsPnpDbLog, "[%s][%d]: uMalloc error.",__FUNCTION__,__LINE__);
        return ERROR;
    }

    fcmsPnpGetInfoToList(columnValueList, info);
    sDbBeginTransaction(gfcmsPnpDbPtr);
    ret = sDbAddRow(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_CONFERENCE, column, columnValueList);
    if (ret < 0)
    {
        uFree(columnValueList);
        columnValueList = NULL;
        sDbEndTransaction(gfcmsPnpDbPtr);
        logError(gFcmsPnpDbLog, "sDbAddRow error.");
        return ERROR;
    }
    info->id = ret;
    sDbEndTransaction(gfcmsPnpDbPtr);
    uFree(columnValueList);
    columnValueList = NULL;

    logDebug(gFcmsPnpDbLog, "[%s] fcmsPnpInfoAdd success id=[%d] "
                                "mac = [%s] deviceMac = [%s] source = [%d] location = [%s] "
                                "devType = [%d] devName = [%s] username = [%s] "
                                "doorUsername = [%s] devIp = [%s] devSip = [%s]",
                            __FUNCTION__,ret,
                                info->mac,info->deviceMac,info->source,info->location,
                                info->deviceType,info->deviceName,info->username,
                                info->doorUsername, info->ip, info->sip);

    return OK;
}

status_t fcmsPnpConfInfoDelById(int32_t id)
{
    status_t status = ERROR;

    if(NULL == gfcmsPnpDbPtr)
    {
        logError(gFcmsPnpDbLog, "%s: gfcmsPnpDbPtr is NULL.", __FUNCTION__);
        return ERROR;
    }

    sDbBeginTransaction(gfcmsPnpDbPtr);
    status = sDbDeleteRow(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_CONFERENCE, id);
    if (OK != status)
    {
        sDbEndTransaction(gfcmsPnpDbPtr);
        logError(gFcmsPnpDbLog, "fcmsPnpInfoDelById id=[%d]error.", id);
        return ERROR;
    }
    sDbEndTransaction(gfcmsPnpDbPtr);
    logInfo(gFcmsPnpDbLog, "[%s] id = %d",__FUNCTION__,id);
    return OK; 
}

int32_t fcmsPnpGetConfIdByMac(char *mac)
{
    return fcmsPnpDbGetIdByColumn(FCMS_PNP_TABLE_NAME_CONFERENCE, FCMS_PNP_ITEM_MAC, mac);
}

int32_t fcmsPnpGetConfIdByDeviceMac(char *deviceMac)
{
    return fcmsPnpDbGetIdByColumn(FCMS_PNP_TABLE_NAME_CONFERENCE, FCMS_PNP_ITEM_DEVICE_MAC, deviceMac);
}

status_t fcmsPnpConfInfoGetByMac(char *mac, fcmsPnpDbInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    int32_t i = 0;
    
    if (NULL == info)
    {
        logError(gFcmsPnpDbLog, "param error.");
        return ERROR;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_MAC);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", mac);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_CONFERENCE, &searchInfo, &searchResult);
    if (OK != status || FCMS_PNP_COLUMN_NUM != searchResult.column)
    {
        logError(gFcmsPnpDbLog, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(gFcmsPnpDbLog, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    fcmsPnpGetListToInfo(searchResult, info);
    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
    
    return OK;
}

status_t fcmsPnpConfInfoSetById(int32_t id, fcmsPnpDbInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int i = 0;

    if (NULL == info)
    {
        logError(gFcmsPnpDbLog, "%s param error.", __FUNCTION__);
        return ERROR;
    }

    column = FCMS_PNP_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(gFcmsPnpDbLog, "%s uMalloc error.", __FUNCTION__);
        return ERROR;
    }

    fcmsPnpGetInfoToList(columnValueList, info);
    
    sDbBeginTransaction(gfcmsPnpDbPtr);
    status = sDbSetRow(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_CONFERENCE, id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(gfcmsPnpDbPtr);
    
    if (OK != status)
    {
        logError(gFcmsPnpDbLog, "%s error.", __FUNCTION__);

        return ERROR;
    }

    logDebug(gFcmsPnpDbLog, "[%s] fcmsPnpInfoSetById success id=[%d] "
                                "mac = [%s] deviceMac = [%s] source = [%d] location = [%s] "
                                "devType = [%d] devName = [%s] username = [%s] "
                                "doorUsername = [%s] devIp = [%s] devSip = [%s]",
                            __FUNCTION__,id,
                                info->mac,info->deviceMac,info->source,info->location,
                                info->deviceType,info->deviceName,info->username,
                                info->doorUsername, info->ip, info->sip);

    return OK;   
}

status_t fcmsPnpConfInfoGetByIndex(int32_t rowIndex, fcmsPnpDbInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(gFcmsPnpDbLog, "%s: param error.", __FUNCTION__);
        return ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_ID);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_CONFERENCE, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(gFcmsPnpDbLog, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    if (FCMS_PNP_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(gFcmsPnpDbLog, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }
    
    fcmsPnpGetListToInfo(searchResult, info);
    
    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
    
    return OK;
}

status_t fcmsPnpConfInfoGetByIp(char *ip, fcmsPnpDbInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    int32_t i = 0;
    
    if (NULL == info)
    {
        logError(gFcmsPnpDbLog, "param error.");
        return ERROR;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, FCMS_PNP_ITEM_DEV_IP);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", ip);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_CONFERENCE, &searchInfo, &searchResult);
    if (OK != status || FCMS_PNP_COLUMN_NUM != searchResult.column)
    {
        logError(gFcmsPnpDbLog, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(gFcmsPnpDbLog, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    fcmsPnpGetListToInfo(searchResult, info);
    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
    
    return OK;
}

status_t fcmsPnpConfDbTableClear()
{
    status_t status = ERROR;

    sDbBeginTransaction(gfcmsPnpDbPtr);
    status = sDbClearTable(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_CONFERENCE);
    if (OK != status)
    {
        sDbEndTransaction(gfcmsPnpDbPtr);
        logError(gFcmsPnpDbLog, "%s error.", __FUNCTION__);
        return ERROR;
    }   
    sDbEndTransaction(gfcmsPnpDbPtr);
    logInfo(gFcmsPnpDbLog, "%s OK.", __FUNCTION__);
    return OK;
}


/**
 * @brief 根据IP地址查询对应的用户名和密码
 * @param ip 要查询的IP地址
 * @param username 输出参数，查询到的用户名
 * @param userLen 用户名缓冲区长度
 * @param password 输出参数，密码
 * @param passLen 密码缓冲区长度
 * @return status_t 成功返回OK，失败返回ERROR
 */
status_t fcmsPnpDbGetUserPassByIp(const char *ip, char *username, int userLen, char *password, int passLen)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t foundUsername = -1;
    int32_t foundPassword = -1;
    int32_t i = 0;

    // 参数校验
    if (NULL == ip || NULL == username || userLen <= 0 || NULL == password || passLen <= 0)
    {
        logError(gFcmsPnpDbLog, "%s: param error - ip:%p, username:%p (len:%d), password:%p (len:%d).", 
                __FUNCTION__, ip, username, userLen, password, passLen);
        return ERROR;
    }

    if (strlen(ip) == 0)
    {
        logError(gFcmsPnpDbLog, "%s: ip is empty string.", __FUNCTION__);
        return ERROR;
    }

    if (NULL == gfcmsPnpDbPtr)
    {
        logInfo(gFcmsPnpDbLog, "%s: Database not opened.", __FUNCTION__);
        return ERROR;
    }

    memset(username, 0, userLen);
    memset(password, 0, passLen);

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*"); 
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, "devIp");
    uStrSafeCopy(searchInfo.columnValue, sizeof(searchInfo.columnValue), ip); 
    searchInfo.limitNums = 1;

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(gfcmsPnpDbPtr, FCMS_PNP_TABLE_NAME_LATEST, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(gFcmsPnpDbLog, "%s: sDbSearch failed. Error: '%s'", __FUNCTION__, 
                searchResult.erroMsg ? searchResult.erroMsg : "Unknown");
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    if (searchResult.row != 1 || searchResult.column < 1)
    {
        logDebug(gFcmsPnpDbLog, "%s: Device not found for IP %s (row: %d, col: %d)", 
                 __FUNCTION__, ip, searchResult.row, searchResult.column);
        sDbFreeResult(gfcmsPnpDbPtr, &searchResult);
        return ERROR;
    }

    int32_t columnCount = searchResult.column;
    int32_t index = 0;
    for (index = 0; index < columnCount; index++)
    {
        const char *colName = searchResult.result[index];
        const char *colValue = searchResult.result[columnCount + index];

        if (!colName || !colValue)
            continue;

        if (strcasecmp(colName, "username") == 0)
        {
            uStrSafeCopy(username, userLen, colValue);
            foundUsername = 0;
        }
        else if (strcasecmp(colName, "password") == 0)
        {
            uStrSafeCopy(password, passLen, colValue);
            foundPassword = 0;
        }
    }

    sDbFreeResult(gfcmsPnpDbPtr, &searchResult);

    if (0 != foundUsername || 0 != foundPassword)
    {
        return ERROR;
    }

    logDebug(gFcmsPnpDbLog, "%s: IP %s -> username='%s', password='%s'", 
             __FUNCTION__, ip, username, password[0] ? "***" : "(empty)");

    return OK;
}
