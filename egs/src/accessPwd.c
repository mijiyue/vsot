#include "egsDbApi.h"
#include "egsApi.h"
#include "logApi.h"
#include "storageApi.h"
#include "uString.h"
#include "uMem.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

STATIC char *egsPwdLogName = "egs.accessPwd";

int32_t egsPwdListTotalGet()
{
    int32_t ret = -1;

    ret = sDbGetRowsTotal(sDbPtr, EGS_PWD_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsPwdLogName, "%s error.", __FUNCTION__);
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
egsAccessResult_e egsPwdInfoGetByIndex(int32_t rowIndex, egsPwdInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_DESC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_ISSUING);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsPwdLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_EXEC_ERROR;
    }

    if (EGS_PWD_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(egsPwdLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_PWD_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
            id = info->id;
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_TYPE, searchResult.result[i]))
        {
            info->type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_STATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_TIMES, searchResult.result[i]))
        {
            info->times = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_RELAY, searchResult.result[i]))
        {
            info->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_PROFILE, searchResult.result[i]))
        {
            info->profileId = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_NUMBER, searchResult.result[i]))
        {
            snprintf(info->number, sizeof(info->number), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_PWD, searchResult.result[i]))
        {
            snprintf(info->pwd, sizeof(info->pwd), "%s", searchResult.result[column+i]);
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
egsSearchResult_t * egsPwdInfoGetBySearchType(searchType_e searchType)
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
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_ISSUING);
    searchInfo.limitNums = EGS_PWD_LIST_NUMS_MAX;
    
     searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
     if (NULL == searchResult)
     {
         logInfo(egsPwdLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
         return NULL;
     }
     
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsPwdLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, searchResult);
        uFree(searchResult);
        return NULL;
    }


    logDebug(egsPwdLogName, "%s %d.", __FUNCTION__, searchResult->column);

    return (egsSearchResult_t*)searchResult;
}

/**
 * @brief 根据卡号获取卡信息
 * @param pwd 密码
 * @param pwdInfo 保存获取到的密码信息，可以为NULL
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
egsAccessResult_e egsPwdInfoGetByPwd(char *pwd, egsPwdInfo_t *pwdInfo)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    
    if (NULL==pwd)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return EGS_ACCESS_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", pwd);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_CARD_COLUMN_NUM != searchResult.column)
    {
        logError(egsPwdLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsPwdLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_NO_EXISTING;
    }

    if (NULL == pwdInfo)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_EXEC_SUCCESS;
    }
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_ITEM_PWD_ID, searchResult.result[i]))
        {
            pwdInfo->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_TYPE, searchResult.result[i]))
        {
            pwdInfo->type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_STATUS, searchResult.result[i]))
        {
            pwdInfo->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_ISSUING, searchResult.result[i]))
        {
            pwdInfo->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_TIMES, searchResult.result[i]))
        {
            pwdInfo->times= atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_RELAY, searchResult.result[i]))
        {
            pwdInfo->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_PROFILE, searchResult.result[i]))
        {
            pwdInfo->profileId = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_NAME, searchResult.result[i]))
        {
            snprintf(pwdInfo->name, sizeof(pwdInfo->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_NUMBER, searchResult.result[i]))
        {
            snprintf(pwdInfo->number, sizeof(pwdInfo->number), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_PWD, searchResult.result[i]))
        {
            snprintf(pwdInfo->pwd, sizeof(pwdInfo->pwd), "%s", searchResult.result[column+i]);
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
 * @brief 添加卡信息
 * @param info 要添加的密码信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
egsAccessResult_e egsPwdInfoAdd(egsPwdInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;

    if (NULL == info)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return EGS_ACCESS_EXEC_ERROR;
    }

    maxNums = EGS_PWD_LIST_NUMS_MAX;
    curNums = egsPwdListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(egsPwdLogName, "%s: pwd list full, total=[%d].\n", __FUNCTION__, curNums);
        return EGS_ACCESS_FULL;
    }

    if (egsPwdInfoGetByPwd(info->pwd, NULL) == EGS_ACCESS_EXEC_SUCCESS)
    {
        logInfo(egsPwdLogName, "%s: pwd=[%s] exiting.\n", __FUNCTION__, info->pwd);
        return EGS_ACCESS_EXISTING;
    }

    column = EGS_PWD_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsPwdLogName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return EGS_ACCESS_EXEC_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TYPE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->type);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_STATUS);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_ISSUING);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TIMES);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->times);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_RELAY);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%d", info->relay);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PROFILE);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%d", info->profileId);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NAME);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->number);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->pwd);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_PWD_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(egsPwdLogName, "%s error.", __FUNCTION__);
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(egsPwdLogName, "%s add success id=[%d].", __FUNCTION__, ret);
    
    return ret;
    
}

/**
 * @brief 根据密码的数据库索引更新卡信息
 * @param info 要更新的密码信息
 * @param id
 * @return 返回更新结果
 */
egsAccessResult_e egsPwdInfoSetById(egsPwdInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    
    if (NULL == info)
    {
        logError(egsPwdLogName, "%s param error.", __FUNCTION__);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    column = EGS_PWD_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsPwdLogName, "%s uMalloc error.", __FUNCTION__);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TYPE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->type);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_STATUS);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_ISSUING);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TIMES);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->times);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_RELAY);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->relay);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PROFILE);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->profileId);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NAME);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->number);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->pwd);

    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_PWD_TABLE_NAME_STR, info->id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(sDbPtr);
    
    if (OK != status)
    {
        logError(egsPwdLogName, "%s error.", __FUNCTION__);

        return EGS_ACCESS_EXEC_ERROR;
    }
    
    return EGS_ACCESS_EXEC_SUCCESS;
    
}



/**
 * @brief 删除所有的密码信息
 * @param void
 * @return 返回执行结果
 */
egsAccessResult_e egsPwdInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_PWD_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(egsPwdLogName, "%s error.", __FUNCTION__);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    
    return EGS_ACCESS_EXEC_SUCCESS;
}

/**
 * @brief 删除指定的密码信息
 * @param id
 * @return 返回执行结果
 */
egsAccessResult_e egsPwdInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_PWD_TABLE_NAME_STR, id);
    if (OK != status)
    {
        logError(egsPwdLogName, "%s id=[%d]error.", __FUNCTION__, id);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    
    return EGS_ACCESS_EXEC_SUCCESS; 
}

int egsPwdHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char extraHeaderInfo[100] = {0};
    char strLength[32] = {0};
    char fileExten[12] = {0};

    logDebug(egsPwdLogName, "%s.", __FUNCTION__);
    if (NULL == query)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
    }
    
    if (strstr(query, "csv"))
    {
        uStrSafeCopy(fileExten, 12, "csv");
    }
    else
    {
        return 0;
    }

    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=accessPwd.%s", fileExten);
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);
    /*
    send data
    */
    mtHttpSendMsgBody(socket, "0", strlen("0"));

    return 0;
}


