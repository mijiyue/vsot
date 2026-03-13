#include "egsDbApi.h"
#include "egsApi.h"
#include "egsUtils.h"
#include "logApi.h"
#include "storageApi.h"
#include "uString.h"
#include "mtHttp.h"
#include "uMem.h"
#include "imUtils.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include "vSotConfigItem.h"
#include "configApi.h"
#include "sqlite3.h"


STATIC char *egsPwdLogName = "egs.Pwd";

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t egsPwdListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sDbPtr, EGS_PWD_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsPwdLogName, "%s error.", __FUNCTION__);
        return 0;
    }
    
    return ret;
}

sDbResult_t *egsPwdInfoSearch(int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_ISSUING);
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;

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
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsPwdLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}
/**
 * @brief 根据网页提供的关键字搜索满足条件的密码信息
 * 
 * @param type 网页搜索类型
 * @param value 关键字
 * @param total 返回数据的总数
 * @param limitNums 获取条数
 * @param offset 偏移量
 * @return sDbResult_t* 
 */
sDbResult_t *egsPwdInfoQuery(char *type,char *value,int32_t *total,int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    if(0 == strcmp(type, "pwdName"))
    {
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NAME);
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NAME);
    }
    else if (0 == strcmp(type, "pwdNum"))
    {
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
    }
    else if (0 == strcmp(type, "pwd"))
    {
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
    }
    else
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }
    searchInfo.type = TYPE_ANY_LIKE;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s",value);
    searchInfo.sort = SORT_ASC;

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
        egsSearchResultFree(searchResult);
        return NULL;
    }

    *total = searchResult->row;
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;

    memset(searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsPwdLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    logDebug(egsPwdLogName, "%s: total = %d\n", __FUNCTION__,*total);
    if (0 == searchResult->row)
    {
        logInfo(egsPwdLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
    
}

int32_t egsPwdGetIDByRefId(char *refId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL==refId || strlen(refId)==0)
    {
        logWarn(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return id;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsPwdLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return id;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsPwdLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_PWD_ID, searchResult.result[i]))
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
 * @return OK/ERROR
 */
char* egsPwdRefldGetById(int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t i = 0;
        
    status = sDbGetRow(sDbPtr, EGS_PWD_TABLE_NAME_STR, id, &column, &columnValueList);
    if (OK != status || NULL == columnValueList)
    {
        if (columnValueList)
        {
            uFree(columnValueList);
        }
        logError(egsPwdLogName, "sDbGetRow error.");
        return NULL;
    }
    
    for (i = 0; i < column; i++)
    {
        if (0 == strcasecmp(EGS_ITEM_PWD_REF_ID, columnValueList[i].columnName))
        {
            return columnValueList[i].columnValue;
        }
    }

    return NULL;
}


/**
 * @brief 根据ID获取信息
 * @param id
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
imTableExecResult_e egsPwdInfoGetById(int32_t id, egsPwdInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t i = 0;
    
    if (NULL == info)
    {
        logError(egsPwdLogName, "param error.");
        return IM_TABLE_INVALID_INFO;
    }
        
    status = sDbGetRow(sDbPtr, EGS_PWD_TABLE_NAME_STR, id, &column, &columnValueList);
    if (OK != status || NULL == columnValueList)
    {
        if (columnValueList)
        {
            uFree(columnValueList);
        }
        logError(egsPwdLogName, "sDbGetRow error.");
        return IM_TABLE_ERROR;
    }

    for (i = 0; i < column; i++)
    {
        if (0 == strcasecmp(EGS_ITEM_PWD_ID, columnValueList[i].columnName))
        {
            info->id = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_TYPE, columnValueList[i].columnName))
        {
            info->type = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_STATUS, columnValueList[i].columnName))
        {
            info->status = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_ISSUING, columnValueList[i].columnName))
        {
            info->issuingTime = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_TIMES, columnValueList[i].columnName))
        {
            info->times = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_RELAY, columnValueList[i].columnName))
        {
            info->relay = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_PROFILE, columnValueList[i].columnName))
        {
            snprintf(info->profile, sizeof(info->profile), "%s", columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_NAME, columnValueList[i].columnName))
        {
            snprintf(info->name, sizeof(info->name), "%s", columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_NUMBER, columnValueList[i].columnName))
        {
            snprintf(info->number, sizeof(info->number), "%s", columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_PWD, columnValueList[i].columnName))
        {
            snprintf(info->pwd, sizeof(info->pwd), "%s", columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_SOURCE, columnValueList[i].columnName))
        {
            info->source = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_REF_ID, columnValueList[i].columnName))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_LOCATION, columnValueList[i].columnName))
        {
            snprintf(info->location, sizeof(info->location), "%s", columnValueList[i].columnValue);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    uFree(columnValueList);
    
    return IM_TABLE_SUCCESS;
}


/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsPwdInfoGetByIndex(int32_t rowIndex, egsPwdInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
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
        return IM_TABLE_ERROR;
    }

    if (EGS_PWD_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(egsPwdLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_PWD_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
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
            snprintf(info->profile, sizeof(info->profile), "%s", searchResult.result[column+i]);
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
        else if (0 == strcasecmp(EGS_ITEM_PWD_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_REF_ID, searchResult.result[i]))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_LOCATION, searchResult.result[i]))
        {
            snprintf(info->location, sizeof(info->location), "%s", searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return IM_TABLE_SUCCESS;
    
}
imTableExecResult_e egsPwdInfoGetByRefId(char *refId, egsPwdInfo_t *pwdInfo)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    subSearchInfo_t *subSearchInfo= NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    
    if (NULL==refId)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status || EGS_PWD_COLUMN_NUM != searchResult.column)
    {
        logError(egsPwdLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsPwdLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == pwdInfo)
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
            snprintf(pwdInfo->profile, sizeof(pwdInfo->profile), "%s", searchResult.result[column+i]);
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
        else if (0 == strcasecmp(EGS_ITEM_PWD_SOURCE, searchResult.result[i]))
        {
            pwdInfo->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_REF_ID, searchResult.result[i]))
        {
            snprintf(pwdInfo->refId, sizeof(pwdInfo->refId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_LOCATION, searchResult.result[i]))
        {        
            snprintf(pwdInfo->location, sizeof(pwdInfo->location), "%s", searchResult.result[column+i]);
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
 * @brief 根据密码获取卡信息
 * @param pwd 密码
 * @param pwdInfo 保存获取到的密码信息，可以为NULL
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsPwdInfoGetByPwd(char *pwd, egsPwdInfo_t *pwdInfo)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    
    if (NULL==pwd)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", pwd);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_PWD_COLUMN_NUM != searchResult.column)
    {
        logError(egsPwdLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsPwdLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == pwdInfo)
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
            snprintf(pwdInfo->profile, sizeof(pwdInfo->profile), "%s", searchResult.result[column+i]);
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
        else if (0 == strcasecmp(EGS_ITEM_PWD_SOURCE, searchResult.result[i]))
        {
            pwdInfo->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_REF_ID, searchResult.result[i]))
        {
            snprintf(pwdInfo->refId, sizeof(pwdInfo->refId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_LOCATION, searchResult.result[i]))
        {
            snprintf(pwdInfo->location, sizeof(pwdInfo->location), "%s", searchResult.result[column+i]);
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
 * @brief 根据本地输入获取密码信息
 * @param pwd 密码
 * @param pwdInfo 保存获取到的密码信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsLocalPwdInfoGet(char *pwd, egsPwdInfo_t *pwdInfo, int32_t exceptId)
{
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    
    if (NULL==pwd)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", pwd);
    searchInfo.limitNums = 1;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_AND;
    subSearchInfo->type = TYPE_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TYPE);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", EGS_PWD_LOCAL);
    subSearchInfo->brackets = BRACKET_TYPE_LEFT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, "(");
    searchInfo.subSearch = subSearchInfo;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        egsSubSearchInfoFree(searchInfo.subSearch);
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_OR;
    subSearchInfo->type = TYPE_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TYPE);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", EGS_PWD_LOCAL_AND_REMOTE);
    subSearchInfo->brackets = BRACKET_TYPE_RIGHT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, ")");
    searchInfo.subSearch->next = subSearchInfo;

    if (exceptId != -1)
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        if (NULL == subSearchInfo)
        {
            vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
            egsSubSearchInfoFree(searchInfo.subSearch);
            return IM_TABLE_ERROR;
        }
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_NOT_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_ID);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", exceptId);
        searchInfo.subSearch->next->next = subSearchInfo;
    }
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status || EGS_PWD_COLUMN_NUM != searchResult.column)
    {
        logError(egsPwdLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsPwdLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == pwdInfo)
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
            snprintf(pwdInfo->profile, sizeof(pwdInfo->profile), "%s", searchResult.result[column+i]);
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
        else if (0 == strcasecmp(EGS_ITEM_PWD_SOURCE, searchResult.result[i]))
        {
            pwdInfo->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_REF_ID, searchResult.result[i]))
        {
            snprintf(pwdInfo->refId, sizeof(pwdInfo->refId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PWD_LOCATION, searchResult.result[i]))
        {
            snprintf(pwdInfo->location, sizeof(pwdInfo->location), "%s", searchResult.result[column+i]);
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
 * @brief 根据远端输入获取密码信息
 * @param pwd 密码
 * @param pwdInfo 保存获取到的密码信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsRemotePwdInfoGet(char *pwd, char *number, egsPwdInfo_t *pwdInfo, int32_t exceptId)
{
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    char allNumber[EGS_ALLNUMBER_MAX_LEN];
    char* num;
    bool_t ret = FALSE;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column, row;
    int32_t i, j;
	    
    if (NULL==pwd || NULL==number)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", pwd);

    /*pwd type*/
    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_AND;
    subSearchInfo->type = TYPE_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TYPE);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", EGS_PWD_REMOTE);
    subSearchInfo->brackets = BRACKET_TYPE_LEFT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, "(");
    searchInfo.subSearch = subSearchInfo;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        egsSubSearchInfoFree(searchInfo.subSearch);
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_OR;
    subSearchInfo->type = TYPE_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TYPE);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", EGS_PWD_LOCAL_AND_REMOTE);
    subSearchInfo->brackets = BRACKET_TYPE_RIGHT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, ")");
    searchInfo.subSearch->next = subSearchInfo;

    /*number*/
    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        egsSubSearchInfoFree(searchInfo.subSearch);
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_AND;
    subSearchInfo->type = TYPE_ANY_LIKE;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", number);
    subSearchInfo->brackets = BRACKET_TYPE_LEFT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, "(");
    searchInfo.subSearch->next->next = subSearchInfo;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        egsSubSearchInfoFree(searchInfo.subSearch);
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_OR;
    subSearchInfo->type = TYPE_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", "");
    subSearchInfo->brackets = BRACKET_TYPE_RIGHT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, ")");
    searchInfo.subSearch->next->next->next = subSearchInfo;

    if (exceptId != -1)
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        if (NULL == subSearchInfo)
        {
            vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
            egsSubSearchInfoFree(searchInfo.subSearch);
            return IM_TABLE_ERROR;
        }
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_NOT_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_ID);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", exceptId);
        searchInfo.subSearch->next->next->next->next = subSearchInfo;
    }
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status || EGS_PWD_COLUMN_NUM != searchResult.column)
    {
        logError(egsPwdLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsPwdLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == pwdInfo)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_SUCCESS;
    }
    row = searchResult.row;
    column = searchResult.column;
    for (j = 1; j <= row; j++)
    {
	for (i = 0; i < column; i++)
	{
       	    if (!searchResult.result[i] || !searchResult.result[column+i])
 	    {
 	    	continue;
	    }

	    if (0 == strcasecmp(EGS_ITEM_PWD_NUMBER, searchResult.result[i]))
	    {
	    	memset(allNumber, 0, sizeof(allNumber));
	        snprintf(allNumber,EGS_ALLNUMBER_MAX_LEN, "%s", searchResult.result[j*column+i]);
	   	if (strlen(allNumber) == 0)
	    	{
	    		ret = TRUE;
	    	}
		else if (strchr(allNumber, ','))
		{
		    num = strtok(allNumber, ",");
		    while(num != NULL)
		    {
		        if (0 == strcmp(num, number))
		    	{
			    ret = TRUE;
			    break;
		        }
		        num = strtok(NULL, ",");
		    }
		    	
		}
		else if (0 == strcmp(allNumber, number))
		{
		    ret = TRUE;
		}

		if (ret == FALSE)
		{
		    break;
		}
	        snprintf(pwdInfo->number, sizeof(pwdInfo->number), "%s", searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_ID, searchResult.result[i]))
	    {
	        pwdInfo->id = atoi(searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_TYPE, searchResult.result[i]))
	    {
	        pwdInfo->type = atoi(searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_STATUS, searchResult.result[i]))
	    {
	        pwdInfo->status = atoi(searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_ISSUING, searchResult.result[i]))
	    {
	        pwdInfo->issuingTime = atoi(searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_TIMES, searchResult.result[i]))
	    {
	        pwdInfo->times= atoi(searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_RELAY, searchResult.result[i]))
	    {
	        pwdInfo->relay = atoi(searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_PROFILE, searchResult.result[i]))
	    {
	        snprintf(pwdInfo->profile, sizeof(pwdInfo->profile), "%s", searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_NAME, searchResult.result[i]))
	    {
	        snprintf(pwdInfo->name, sizeof(pwdInfo->name), "%s", searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_PWD, searchResult.result[i]))
	    {
	        snprintf(pwdInfo->pwd, sizeof(pwdInfo->pwd), "%s", searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_SOURCE, searchResult.result[i]))
	    {
	        pwdInfo->source = atoi(searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_REF_ID, searchResult.result[i]))
	    {
	        snprintf(pwdInfo->refId, sizeof(pwdInfo->refId), "%s", searchResult.result[j*column+i]);
	    }
	    else if (0 == strcasecmp(EGS_ITEM_PWD_LOCATION, searchResult.result[i]))
	    {
	        snprintf(pwdInfo->location, sizeof(pwdInfo->location), "%s", searchResult.result[j*column+i]);
	    }
	    else
	    {
	        /*do nothing*/
	    }
	}
	if (ret)
	{
	    break;
	}
    }
	
    sDbFreeResult(sDbPtr, &searchResult);

    if (ret != TRUE)
    {
	return IM_TABLE_ERROR;
    }
	
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 根据位置获取号码
 * @param location 位置
 * @param number 保存获取到的号码信息，可以为NULL
 * @return 返回执行结果
 */
imTableExecResult_e egsPwdNumberGet(char *location, char *number, int32_t size)
{
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL==location || strlen(location)==0)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }
	
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_LOCATION);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", location);
    searchInfo.limitNums = 1;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        vSotDebug(egsPwdLogName, "subSearchInfo uMalloc error.");
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_AND;
    subSearchInfo->type = TYPE_NOT_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", "");
    searchInfo.subSearch = subSearchInfo;

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status || EGS_PWD_COLUMN_NUM != searchResult.column)
    {
        logError(egsPwdLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsPwdLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == number)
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
        
        if (0 == strcasecmp(EGS_ITEM_PWD_NUMBER, searchResult.result[i]))
        {	
            snprintf(number, size, "%s", searchResult.result[column+i]);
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
 * @brief 添加密码信息
 * @param info 要添加的密码信息
 * @return 添加成功返回密码的数据库索引，添加失败返回错误原因
 */
imTableExecResult_e egsPwdInfoAdd(egsPwdInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;

    if (NULL == info)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_PASSWORD_NUMS);
    curNums = egsPwdListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(egsPwdLogName, "%s: pwd list full, total=[%d].\n", __FUNCTION__, curNums);
        return IM_TABLE_FULL;
    }

    if (strlen(info->pwd) == 0)
    {
        logInfo(egsPwdLogName, "%s: pwd empty.\n", __FUNCTION__);
        return IM_TABLE_PWD_EMPTY;
    }

    if (curNums>0)
    {
        if (info->type==EGS_PWD_LOCAL || info->type==EGS_PWD_LOCAL_AND_REMOTE)
        {
            ret = egsLocalPwdInfoGet(info->pwd, NULL, -1);
            if (ret == IM_TABLE_SUCCESS)
            {
                logInfo(egsPwdLogName, "%s: local pwd exiting.\n", __FUNCTION__);
                return IM_TABLE_PWD_EXIST;
            }
        }

        if (info->type==EGS_PWD_REMOTE || info->type==EGS_PWD_LOCAL_AND_REMOTE)
        {            
            ret = egsRemotePwdInfoGet(info->pwd, info->number, NULL, -1);
            if (ret == IM_TABLE_SUCCESS)
            {
                logInfo(egsPwdLogName, "%s: remote pwd exiting.\n", __FUNCTION__);
                return IM_TABLE_PWD_EXIST;
            }
        }
    }

    if (info->issuingTime == 0)
    {
        info->issuingTime = time(NULL);
    }

    column = EGS_PWD_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsPwdLogName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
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
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PROFILE);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->profile);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NAME);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->number);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%s", info->pwd);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_SOURCE);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_REF_ID);
    snprintf(columnValueList[10].columnValue, URL_LEN_MAX, "%s", info->refId);
    uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_LOCATION);
    snprintf(columnValueList[11].columnValue, URL_LEN_MAX, "%s", info->location);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_PWD_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        logError(egsPwdLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(egsPwdLogName, "[%s] add success id=[%d]."
                                "pwdType = [%d] pwdStatus = [%d] pwdId = [%s] "
                                "pwdSource = [%d] pwdRefid = [%s] pwdTime = [%d] "
                                "pwdIssuingTime = [%d]",
                            __FUNCTION__,ret,
                                info->type,info->status,info->pwd,
                                info->source,info->refId,info->times,
                                info->issuingTime);
    
    return IM_TABLE_SUCCESS;
    
}

/**
 * @brief 根据密码的数据库索引更新密码信息
 * @param info 要更新的密码信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsPwdInfoSetById(egsPwdInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    imTableExecResult_e ret;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    
    if (NULL == info)
    {
        logError(egsPwdLogName, "%s param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    if (info->type==EGS_PWD_LOCAL || info->type==EGS_PWD_LOCAL_AND_REMOTE)
    {
        ret = egsLocalPwdInfoGet(info->pwd, NULL, id);
        if (ret == IM_TABLE_SUCCESS)
        {
            logInfo(egsPwdLogName, "%s: local pwd exiting.\n", __FUNCTION__);
            return IM_TABLE_PWD_EXIST;
        }
    }

    if (info->type==EGS_PWD_REMOTE || info->type==EGS_PWD_LOCAL_AND_REMOTE)
    {            
        ret = egsRemotePwdInfoGet(info->pwd, info->number, NULL, id);
        if (ret == IM_TABLE_SUCCESS)
        {
            logInfo(egsPwdLogName, "%s: remote pwd exiting.\n", __FUNCTION__);
            return IM_TABLE_PWD_EXIST;
        }
    }
    
    column = EGS_PWD_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsPwdLogName, "%s uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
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
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PROFILE);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->profile);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NAME);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->number);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%s", info->pwd);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_SOURCE);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_REF_ID);
    snprintf(columnValueList[10].columnValue, URL_LEN_MAX, "%s", info->refId);
    uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_LOCATION);
    snprintf(columnValueList[11].columnValue, URL_LEN_MAX, "%s", info->location);

    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_PWD_TABLE_NAME_STR, id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(sDbPtr);
    
    if (OK != status)
    {
        logError(egsPwdLogName, "%s error.", __FUNCTION__);

        return IM_TABLE_ERROR;
    }
    logInfo(egsPwdLogName, "[%s] pwdType = [%d] pwdStatus = [%d] pwdId = [%s] "
                                "pwdSource = [%d] pwdRefid = [%s] pwdTime = [%d] "
                                "pwdIssuingTime = [%d]",
                         __FUNCTION__,info->type,info->status,info->pwd,
                                    info->source,info->refId,info->times,
                                    info->issuingTime);
    return IM_TABLE_SUCCESS;    
}



/**
 * @brief 删除所有的密码信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsPwdInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_PWD_TABLE_NAME_STR);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsPwdLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    logInfo(egsPwdLogName, "%s OK.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除指定的密码信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsPwdInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_PWD_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsPwdLogName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    logInfo(egsPwdLogName, "%s id=[%d]delete OK.", __FUNCTION__, id);
    return IM_TABLE_SUCCESS; 
}

void egsPwdInfoInit()
{
    egsPwdInfo_t pwdInfo;
    int32_t keyBoardEnable = 0;
    
    keyBoardEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO,"",CONFIG_VSOT_SYSINFO_KEYBOARD_ENABLE);
    if(1 == keyBoardEnable)
    {
        memset(&pwdInfo, 0, sizeof(egsPwdInfo_t));
        pwdInfo.type = EGS_PWD_LOCAL;
        pwdInfo.status = EGS_TABLE_ENABLE;
        pwdInfo.issuingTime = time(NULL);
        pwdInfo.times = 0;
        pwdInfo.relay = RELAY_1;
        uStrSafeCopy(pwdInfo.pwd, EGS_LOCAL_PWD_MAX_LEN, "6789");
        egsPwdInfoAdd(&pwdInfo);
    }
	
	memset(&pwdInfo, 0, sizeof(egsPwdInfo_t));
    pwdInfo.type = EGS_PWD_REMOTE;
    pwdInfo.status = EGS_TABLE_ENABLE;
    pwdInfo.issuingTime = time(NULL);
    pwdInfo.times = 0;
    pwdInfo.relay = RELAY_1;
    uStrSafeCopy(pwdInfo.pwd, EGS_LOCAL_PWD_MAX_LEN, "*");
    egsPwdInfoAdd(&pwdInfo);
}

int egsPwdHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char timeStr[80];
    char type[40];
    char mode[40];
    int32_t total=0,i=0,j=0,offset=0;
    sDbResult_t *searchResult = NULL;
    char *data = NULL;

    logDebug(egsPwdLogName, "%s.", __FUNCTION__);
    if (NULL == query)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return -1;
    }
    
    if (strstr(query, "csv") == NULL)
    {
        logError(egsPwdLogName, "%s: expanded name error.", __FUNCTION__);
        return -1;
    }

    data = uMalloc(128*1024);
    if (NULL == data)
    {
        logError(egsPwdLogName, "%s: data malloc error.", __FUNCTION__);
        return -1;
    }

    sprintf(data, "Content-Disposition: attachment; filename=passwordList.csv");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, data);

    offset = sprintf(data, "%c%c%cName,Type,Mode,Times,Relay,Period,Number,Password,Location,Issuing Time\n",0xEF,0xBB,0xBF);
    mtHttpSendMsgBody(socket, data, offset);
    total = egsPwdListTotalGet();
    while(i < total)
    {
        offset = 0;
        searchResult = egsPwdInfoSearch(100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0)
            {
                logError(egsPwdLogName, "%s: search row failed.", __FUNCTION__);
                egsSearchResultFree(searchResult);
                break;
            }
            
            for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {
                uStrSafeCopy(type, sizeof(type), egsPwdTypeStrGet(atoi(searchResult->result[j+1])));
                uStrSafeCopy(mode, sizeof(mode), egsTableStatusStrGet(atoi(searchResult->result[j+2])));
                imTimetoStr(timeStr, atoi(searchResult->result[j+3]), sizeof(timeStr));
                offset += sprintf(data+offset, "%s,%s,%s,%d,%d,%s,%s,%s,%s,%s\n",searchResult->result[j+7], type, mode, atoi(searchResult->result[j+4]), atoi(searchResult->result[j+5])+1, searchResult->result[j+6], searchResult->result[j+8], searchResult->result[j+9], searchResult->result[j+12], timeStr);
            }
            i+=searchResult->row;
            egsSearchResultFree(searchResult);
            mtHttpSendMsgBody(socket, data, offset);
        }
        else
        {
            logError(egsPwdLogName, "%s: search error.", __FUNCTION__);
            break;
        }
    }
    
    uFree(data);
    mtHttpSendMsgBody(socket, "0", strlen("0"));

    return 0;
}

status_t egsPwdUploadByUrl(char *url, char *user, char *password)
{
    int32_t fd,writeLen,ret=OK;
    char timeStr[80];
    char type[40];
    char mode[40];
    int32_t total=0,i=0,j=0,offset=0;
    sDbResult_t *searchResult = NULL;
    char *data = NULL;

    logInfo(egsPwdLogName, "%s.", __FUNCTION__);
    if (NULL == url)
    {
        logError(egsPwdLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    fd = curlClientWriteOpen(url, 10, user, password, NULL, NULL, NULL, NULL);
    if (fd < 0)
    {
        logError(egsPwdLogName, "%s: open failed.", __FUNCTION__);
        return ERROR;
    }
    
    data = uMalloc(128*1024);
    if (NULL == data)
    {
        logError(egsPwdLogName, "%s: data malloc error.", __FUNCTION__);
        close(fd);
        return ERROR;
    }
    signal(SIGPIPE, SIG_IGN);
    offset = sprintf(data, "%c%c%cName,Type,Mode,Times,Relay,Period,Number,Password,Issuing Time\n",0xEF,0xBB,0xBF);
    writeLen = uSocketSafeWriteData(fd, data, offset);
    if (writeLen != offset)
    {
        logError(egsPwdLogName, "%s: head write %d error.", __FUNCTION__, writeLen);
        uFree(data);
        close(fd);
        return ERROR;
    }
    total = egsPwdListTotalGet();
    logDebug(egsPwdLogName, "%s: total=%d.", __FUNCTION__, total);
    while(i < total)
    {
        offset = 0;
        searchResult = egsPwdInfoSearch(100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0)
            {
                logError(egsPwdLogName, "%s: search row failed.", __FUNCTION__);
                egsSearchResultFree(searchResult);
                ret = ERROR;
                break;
            }
            
            for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {
                uStrSafeCopy(type, sizeof(type), egsPwdTypeStrGet(atoi(searchResult->result[j+1])));
                uStrSafeCopy(mode, sizeof(mode), egsTableStatusStrGet(atoi(searchResult->result[j+2])));
                imTimetoStr(timeStr, atoi(searchResult->result[j+3]), sizeof(timeStr));
                offset += sprintf(data+offset, "%s,%s,%s,%d,%d,%s,%s,%s,%s\n",searchResult->result[j+7], type, mode, atoi(searchResult->result[j+4]), atoi(searchResult->result[j+5])+1, searchResult->result[j+6], searchResult->result[j+8], searchResult->result[j+9], timeStr);
            }
            i+=searchResult->row;
            egsSearchResultFree(searchResult);
            
            writeLen = uSocketSafeWriteData(fd, data, offset);
            if (writeLen != offset)
            {
                logError(egsPwdLogName, "%s: head write %d error.", __FUNCTION__, writeLen);
                ret = ERROR;
                break;
            }
        }
        else
        {
            logError(egsPwdLogName, "%s: search error.", __FUNCTION__);
            ret = ERROR;
            break;
        }
    }
    
    uFree(data);
    close(fd);
    logInfo(egsPwdLogName, "%s: finish ret=%d.", __FUNCTION__, ret);
    return ret;
}

void egsPwdInfoShow(egsPwdInfo_t *info)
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
    
    printf("-> name=%s\n", info->name);
    printf("-> location=%s\n", info->location);
    printf("-> number=%s\n", info->number);
    printf("-> pwd=%s\n", info->pwd);
}

void egsCurPwdInfoPrint()
{
    int total = egsPwdListTotalGet();
    int i = 0;
    egsPwdInfo_t info;
    
    printf("================PwdInfo==================\n");
    printf("-> total=%d\n", total);
    if (total > 0)
    {
        while (i < total)
        {
            memset(&info, 0, sizeof(egsPwdInfo_t));
            if (egsPwdInfoGetByIndex(i, &info) == IM_TABLE_SUCCESS)
            {
                egsPwdInfoShow(&info);
            }
            i++;
        }
    }
}

imTableExecResult_e egsPwdUpdateInsertInit(sqlite3_stmt **stmt)
{
    int32_t result = -1;
    char sqlStr[EGS_BUFFER_LEN_256_BYTES] = {0};
    snprintf(sqlStr,EGS_BUFFER_LEN_256_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?,?,?);",
                            EGS_PWD_TABLE_NAME_STR,EGS_ITEM_PWD_TYPE,EGS_ITEM_PWD_STATUS,EGS_ITEM_PWD_ISSUING,EGS_ITEM_PWD_TIMES,
                            EGS_ITEM_PWD_RELAY,EGS_ITEM_PWD_PROFILE,EGS_ITEM_PWD_NAME,EGS_ITEM_PWD_NUMBER,EGS_ITEM_PWD_PWD,
                            EGS_ITEM_PWD_SOURCE,EGS_ITEM_PWD_REF_ID,EGS_ITEM_PWD_LOCATION);
    result = sqlite3_prepare_v2(sDbPtr->db, sqlStr, strlen(sqlStr), stmt, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(*stmt);
        logError(egsPwdLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    return IM_TABLE_SUCCESS;
}
imTableExecResult_e egsPwdUpdateInsertProcess(sqlite3_stmt* stmt,char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos)
{
    int32_t res;
    imTableExecResult_e ret = IM_TABLE_ERROR;
    if(NULL == stmt || NULL == itemArray || NULL == itemPos)
    {
        return ret;
    }

    sqlite3_bind_int(stmt, EGS_ITEM_PWD_TYPE_DB_NUM, egsPwdTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_PWD_TYPE]]));/*sql语句的第1个问号*/
    sqlite3_bind_int(stmt, EGS_ITEM_PWD_STATUS_DB_NUM, egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_PWD_STATUS]]));/*sql语句的第2个问号*/
    sqlite3_bind_int(stmt, EGS_ITEM_PWD_ISSUING_DB_NUM, time(NULL));/*sql语句的第3个问号*/
    sqlite3_bind_int(stmt, EGS_ITEM_PWD_TIMES_DB_NUM, atoi(itemArray[itemPos[EGS_ITEM_POS_PWD_TIMES]]));
    sqlite3_bind_int(stmt, EGS_ITEM_PWD_RELAY_DB_NUM, (atoi(itemArray[itemPos[EGS_ITEM_POS_PWD_RELAY]])-1));
    sqlite3_bind_text(stmt, EGS_ITEM_PWD_PROFILE_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_PWD_PROFILE]], strlen(itemArray[itemPos[EGS_ITEM_POS_PWD_PROFILE]]), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_PWD_NAME_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_PWD_NAME]], strlen(itemArray[itemPos[EGS_ITEM_POS_PWD_NAME]]), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_PWD_NUMBER_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_PWD_NUMBER]], strlen(itemArray[itemPos[EGS_ITEM_POS_PWD_NUMBER]]), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_PWD_PWD_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_PWD_PWD]], strlen(itemArray[itemPos[EGS_ITEM_POS_PWD_PWD]]), NULL);
    sqlite3_bind_int(stmt, EGS_ITEM_PWD_SOURCE_DB_NUM, EGS_SOURCE_FILE_WEB);
    if (itemPos[EGS_ITEM_POS_PWD_REF_ID])
    {
        sqlite3_bind_text(stmt, EGS_ITEM_PWD_REF_ID_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_PWD_REF_ID]], strlen(itemArray[itemPos[EGS_ITEM_POS_PWD_REF_ID]]), NULL);
    }
    else
    {
        sqlite3_bind_text(stmt, EGS_ITEM_PWD_REF_ID_DB_NUM, "", strlen(""), NULL);
    }
    sqlite3_bind_text(stmt, EGS_ITEM_PWD_LOCATION_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_PWD_LOCATION]], strlen(itemArray[itemPos[EGS_ITEM_POS_PWD_LOCATION]]), NULL);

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
    logDebug(egsPwdLogName, "%s add res = [%d]", __FUNCTION__, res);

    return ret;
}
imTableExecResult_e egsPwdUpdateInsertDestroy(sqlite3_stmt* stmt)
{
    if(stmt != NULL)
    {
        sqlite3_finalize(stmt);
        stmt = NULL;
        return IM_TABLE_SUCCESS;
    }
    logError(egsPwdLogName, "%s: sqlite3 finalize error.", __FUNCTION__);
    return IM_TABLE_ERROR;
}
