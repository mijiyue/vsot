/**
 *@file accessProfile.c
 *@brief 访问权限数据库相关操作
 *@author Candy
 *@date 2020-03-30
 */

#include "egsDbApi.h"
#include "egsApi.h"
#include "egsUtils.h"
#include "logApi.h"
#include "storageApi.h"
#include "uString.h"
#include "uMem.h"
#include "mtHttp.h"
#include "imUtils.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include "vSotConfigItem.h"
#include "configApi.h"


STATIC char *egsProfileLogName = "egs.profile";

/**
 * @brief 获取访问权限个数
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsProfileListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sDbPtr, EGS_PROFILE_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsProfileLogName, "%s error.", __FUNCTION__);
        return 0;
    }
    
    return ret;
}

sDbResult_t *egsProfileInfoSearch(int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ISSUING);
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsProfileLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsProfileLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsProfileLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

int32_t egsProfileGetIDByRefId(char *refId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL==refId || strlen(refId)==0)
    {
        logWarn(egsProfileLogName, "%s: param error.", __FUNCTION__);
        return id;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsProfileLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return id;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsProfileLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_PROFILE_ID, searchResult.result[i]))
        {
            id = atoi(searchResult.result[column+i]);
            break;
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return id;
}



/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsProfileInfoGetByIndex(int32_t rowIndex, egsProfileInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(egsProfileLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ISSUING);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsProfileLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (EGS_PROFILE_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(egsProfileLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_PROFILE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_TYPE, searchResult.result[i]))
        {
            info->type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_DATE, searchResult.result[i]))
        {
            snprintf(info->date, sizeof(info->date), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_STIME, searchResult.result[i]))
        {
            snprintf(info->sTime, sizeof(info->sTime), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_ETIME, searchResult.result[i]))
        {
            snprintf(info->eTime, sizeof(info->eTime), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_REF_ID, searchResult.result[i]))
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
 * @brief 根据ID获取信息
 * @param id
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
imTableExecResult_e egsProfileInfoGetById(int32_t id, egsProfileInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t i = 0;
    
    if (NULL == info)
    {
        logError(egsProfileLogName, "param error.");
        return IM_TABLE_INVALID_INFO;
    }
        
    status = sDbGetRow(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, id, &column, &columnValueList);
    if (OK != status || EGS_PROFILE_COLUMN_NUM != column || NULL == columnValueList)
    {
        if (columnValueList)
        {
            uFree(columnValueList);
        }
        logError(egsProfileLogName, "sDbGetRow error.");
        return IM_TABLE_ERROR;
    }

    for (i = 0; i < column; i++)
    {
        if (0 == strcasecmp(EGS_ITEM_PROFILE_ID, columnValueList[i].columnName))
        {
            info->id = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_TYPE, columnValueList[i].columnName))
        {
            info->type = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_ISSUING, columnValueList[i].columnName))
        {
            info->issuingTime = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_NAME, columnValueList[i].columnName))
        {
            uStrSafeCopy(info->name, sizeof(info->name), columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_DATE, columnValueList[i].columnName))
        {
            uStrSafeCopy(info->date, sizeof(info->date), columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_STIME, columnValueList[i].columnName))
        {
            uStrSafeCopy(info->sTime, sizeof(info->sTime), columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_ETIME, columnValueList[i].columnName))
        {
            uStrSafeCopy(info->eTime, sizeof(info->eTime), columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_SOURCE, columnValueList[i].columnName))
        {
            info->source = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_REF_ID, columnValueList[i].columnName))
        {
            uStrSafeCopy(info->refId, sizeof(info->refId), columnValueList[i].columnValue);
        }
    }
    
    uFree(columnValueList);
    
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 根据名字获取信息
 * @param name
 * @param info 保存获取到的信息
 * @param exceptId 此id不匹配，-1 无效
 * @return OK/ERROR
 */
imTableExecResult_e egsProfileInfoGetByName(char *name, egsProfileInfo_t *info, int32_t exceptId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    subSearchInfo_t *subSearchInfo= NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    
    if (NULL==name)
    {
        logError(egsProfileLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_NAME);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", name);

    if (exceptId != -1)
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_NOT_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ID);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", exceptId);
        searchInfo.subSearch = subSearchInfo;
    }
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status || EGS_PROFILE_COLUMN_NUM != searchResult.column)
    {
        logError(egsProfileLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsProfileLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == info)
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
        
        if (0 == strcasecmp(EGS_ITEM_PROFILE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_TYPE, searchResult.result[i]))
        {
            info->type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_DATE, searchResult.result[i]))
        {
            snprintf(info->date, sizeof(info->date), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_STIME, searchResult.result[i]))
        {
            snprintf(info->sTime, sizeof(info->sTime), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_ETIME, searchResult.result[i]))
        {
            snprintf(info->eTime, sizeof(info->eTime), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_REF_ID, searchResult.result[i]))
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
 * @brief 更新权限信息
 * @param info 要更新的信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsProfileInfoSetById(egsProfileInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    
    if (NULL == info)
    {
        logError(egsProfileLogName, "%s param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (strlen(info->name) == 0)
    {
        logError(egsProfileLogName, "%s: name empty.",__FUNCTION__);
        return IM_TABLE_NAME_EMPTY;
    }

    if (egsProfileInfoGetByName(info->name, NULL, id) == IM_TABLE_SUCCESS)
    {
        logInfo(egsProfileLogName, "%s: name exiting.\n", __FUNCTION__);
        return IM_TABLE_NAME_EXIST;
    }
    
    column = EGS_PROFILE_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsProfileLogName, "%s uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_TYPE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->type);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ISSUING);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_NAME);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_DATE);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%s", info->date);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_STIME);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->sTime);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ETIME);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->eTime);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_SOURCE);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_REF_ID);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->refId);

    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, id, column, columnValueList);
    sDbEndTransaction(sDbPtr);

    uFree(columnValueList);
    
    if (OK != status)
    {
        logError(egsProfileLogName, "%s error.", __FUNCTION__);

        return IM_TABLE_ERROR;
    }
    
    return IM_TABLE_SUCCESS;
    
}

/*加数据库*/
imTableExecResult_e egsProfileInfoAdd(egsProfileInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;

    if (NULL == info)
    {
        logError(egsProfileLogName, "%s: param error.",__FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (strlen(info->name) == 0)
    {
        logError(egsProfileLogName, "%s: name empty.",__FUNCTION__);
        return IM_TABLE_NAME_EMPTY;
    }

    if (info->issuingTime == 0)
    {
        info->issuingTime = time(NULL);
    }

    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_PROFILE_NUMS);
    curNums = egsProfileListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(egsProfileLogName, "%s: profile list full, total=[%d].\n", __FUNCTION__, curNums);
        return IM_TABLE_FULL;
    }

    if (curNums>0 && egsProfileInfoGetByName(info->name, NULL, -1) == IM_TABLE_SUCCESS)
    {
        logInfo(egsProfileLogName, "%s: name=[%s] exiting.\n", __FUNCTION__, info->name);
        return IM_TABLE_NAME_EXIST;
    }

    column = EGS_PROFILE_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsProfileLogName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_TYPE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->type);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ISSUING);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_NAME);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_DATE);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%s", info->date);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_STIME);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->sTime);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ETIME);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->eTime);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_SOURCE);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_REF_ID);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->refId);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(egsProfileLogName, "%s error.", __FUNCTION__);
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        return IM_TABLE_ERROR;
    }
    
    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(egsProfileLogName, "%s add success id=[%d].", __FUNCTION__, ret);
    
    return ret;
    
}

/**
 * @brief 删除所有的信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsProfileInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_PROFILE_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(egsProfileLogName, "%s error.", __FUNCTION__);
        sDbEndTransaction(sDbPtr);
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除指定的信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsProfileInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, id);
    if (OK != status)
    {
        logError(egsProfileLogName, "%s id=[%d]error.", __FUNCTION__, id);
        sDbEndTransaction(sDbPtr);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    
    return IM_TABLE_SUCCESS; 
}

int egsProfileHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char extraHeaderInfo[128] = {0};
    char timeStr[80];
    char type[40];
    int32_t total=0,i=0,Len=0;
    egsProfileInfo_t info;

    logDebug(egsProfileLogName, "%s.", __FUNCTION__);
    if (NULL == query)
    {
        logError(egsProfileLogName, "%s: param error.", __FUNCTION__);
        return -1;
    }
    
    if (strstr(query, "csv") == NULL)
    {
        logError(egsProfileLogName, "%s: expanded name error.", __FUNCTION__);
        return -1;
    }

    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=timeProfileList.csv");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);

    memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
    Len = sprintf(extraHeaderInfo, "%c%c%cName,Type,Period,Start Time,End Time,Issuing Time\n",0xEF,0xBB,0xBF);
    mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
    total = egsProfileListTotalGet();
    while(i < total)
    {
        memset(&info, 0, sizeof(egsProfileInfo_t));
        if (egsProfileInfoGetByIndex(i, &info) == IM_TABLE_SUCCESS)
        {
            memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
            uStrSafeCopy(type, sizeof(type), egsProfileTypeStrGet(info.type));
            imTimetoStr(timeStr, info.issuingTime, sizeof(timeStr));
            Len = sprintf(extraHeaderInfo, "%s,%s,%s,%s,%s,%s\n",info.name, type, info.date, info.sTime, info.eTime, timeStr);
            
            mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
        }
        i++;
    }
    /*
    send data
    */
    mtHttpSendMsgBody(socket, "0", strlen("0"));

    return 0;
}

status_t egsProfileUploadByUrl(char *url, char *user, char *password)
{
    int32_t fd,writeLen,ret=OK;
    char timeStr[80];
    char type[40];
    char mode[40];
    int32_t total=0,i=0,j=0,offset=0;
    sDbResult_t *searchResult = NULL;
    char *data = NULL;

    logInfo(egsProfileLogName, "%s.", __FUNCTION__);
    if (NULL == url)
    {
        logError(egsProfileLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    fd = curlClientWriteOpen(url, 10, user, password, NULL, NULL, NULL, NULL);
    if (fd < 0)
    {
        logError(egsProfileLogName, "%s: open failed.", __FUNCTION__);
        return ERROR;
    }
    
    data = uMalloc(128*1024);
    if (NULL == data)
    {
        logError(egsProfileLogName, "%s: data malloc error.", __FUNCTION__);
        close(fd);
        return ERROR;
    }
    signal(SIGPIPE, SIG_IGN);
    offset = sprintf(data, "%c%c%cName,Type,Period,Start Time,End Time,Issuing Time\n",0xEF,0xBB,0xBF);
    writeLen = uSocketSafeWriteData(fd, data, offset);
    if (writeLen != offset)
    {
        logError(egsProfileLogName, "%s: head write %d error.", __FUNCTION__, writeLen);
        uFree(data);
        close(fd);
        return ERROR;
    }
    total = egsProfileListTotalGet();
    logDebug(egsProfileLogName, "%s: total=%d.", __FUNCTION__, total);
    while(i < total)
    {
        offset = 0;
        searchResult = egsProfileInfoSearch(100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0)
            {
                logError(egsProfileLogName, "%s: search row failed.", __FUNCTION__);
                egsSearchResultFree(searchResult);
                ret = ERROR;
                break;
            }
            
            for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {
                uStrSafeCopy(type, sizeof(type), egsProfileTypeStrGet(atoi(searchResult->result[j+1])));
                imTimetoStr(timeStr, searchResult->result[j+2], sizeof(timeStr));
                offset = sprintf(data+offset, "%s,%s,%s,%s,%s,%s\n",(searchResult->result[j+3]), type, (searchResult->result[j+4]),(searchResult->result[j+5]), (searchResult->result[j+6]), timeStr);
            }

            i+=searchResult->row;
            egsSearchResultFree(searchResult);
            
            writeLen = uSocketSafeWriteData(fd, data, offset);
            if (writeLen != offset)
            {
                logError(egsProfileLogName, "%s: head write %d error.", __FUNCTION__, writeLen);
                ret = ERROR;
                break;
            }
        }
        else
        {
            logError(egsProfileLogName, "%s: search error.", __FUNCTION__);
            ret = ERROR;
            break;
        }
    }
    
    uFree(data);
    close(fd);
    logInfo(egsProfileLogName, "%s: finish ret=%d.", __FUNCTION__, ret);
    return ret;
}


void egsProfileInfoShow(egsProfileInfo_t *info)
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
    printf("-> timeStr=%s\n", timeStr);
    printf("-> name=%s\n", info->name);
    printf("-> date=%s\n", info->date);
    printf("-> sTime=%s\n", info->sTime);
    printf("-> eTime=%s\n", info->eTime);
}

void egsCurProfileInfoPrint()
{
    int total = egsProfileListTotalGet();
    int i = 0;
    egsProfileInfo_t info;
    
    printf("================ProfileInfo==================\n");
    printf("-> total=%d\n", total);
    if (total > 0)
    {
        while (i < total)
        {
            memset(&info, 0, sizeof(egsProfileInfo_t));
            if (egsProfileInfoGetByIndex(i, &info) == IM_TABLE_SUCCESS)
            {
                egsProfileInfoShow(&info);
            }
            i++;
        }
    }
}

/**
 * @brief 将cron表达式转换成profile库存储的形式
 *
 * @param conversion 输入的cron结构字符串
 * @return 无
 */
int32_t egsCronConversion(const char *conversion, egsProfileInfo_t *Info)
{
    char conlist[CATEGORYNUM_MAX][TIMELENGTH_MAX];
    char *value;
    int cortl1, cortl2;
    int judge = 0, weakjudge = 0;
    int offset = 0;
    int i = 0;
    int ArrayNum = 0;

    if (NULL == conversion || NULL == Info)
    {
        return ERROR;
    }
    
    memset(conlist, 0, CATEGORYNUM_MAX * TIMELENGTH_MAX);
    ArrayNum = uStrListGet(conversion, conlist, CATEGORYNUM_MAX, TIMELENGTH_MAX, ' ');
    if (ArrayNum != CATEGORYNUM_MAX)
    {
        return ERROR;
    }
    
    //小时和分钟
    sscanf(conlist[0], "%[^-]-%s", Info->sTime, Info->eTime);

    //日期
    if ('?' == conlist[1][0]) // ？
    {
        Info->type = EGS_PROFILE_REPAT_WEEKLY;
        judge = 1;
    }
    else if (NULL != strstr(conlist[1], "-") || NULL != strstr(conlist[1], ",")) // - ,
    {
        int cortl1, cortl2;
        value = strtok(conlist[1], ",");
        do
        {
            if (NULL != strstr(value, "-"))
            {
                while (cortl1 <= cortl2)
                {
                    offset += sprintf(Info->date + offset, "%d;", cortl1);
                    cortl1++;
                }
            }
            else
            {
                offset += sprintf(Info->date + offset, "%s;", value);
            }
            value = strtok(NULL, ",");
        } while (value != NULL);
    }
    else if ('*' == conlist[1][0]) // *
    {
        offset = 0;
        for (i = 1; i <= MONTHLENGTH_MAX; i++)
        {
            offset += sprintf(Info->date + offset, "%d;", i);
        }
        Info->type = EGS_PROFILE_REPAT_DAILY;
    }
    else
    {
        sprintf(Info->date, "%s;", conlist[1]);
    }

    //月
    if ('*' == conlist[2][0])
    {
        Info->type = EGS_PROFILE_REPAT_MONTHLY;
    }
    else if (judge == 0)
    {
        Info->type = EGS_PROFILE_REPAT_NONE;
    }

    //星期
    if ('?' == conlist[3][0])
    {
        if (judge)
        {
            return ERROR;
        }
        else
        {
            weakjudge = 1;
        }
    }
    else if (0 == judge && 0 == weakjudge)
    {
        return ERROR;
    }
    else if ('*' == conlist[3][0])
    {
        offset = 0;
        for (i = 0; i < WEEKLENGTH_MAX; i++)
        {
            offset += sprintf(Info->date + offset, "%d;", i);
        }
        Info->type = EGS_PROFILE_REPAT_WEEKLY;
    }
    else if (NULL != strstr(conlist[3], ",") || NULL != strstr(conlist[3], "-"))
    {
        offset = 0;
        value = strtok(conlist[3], ",");

        do
        {
            if (NULL != strstr(value, "-"))
            {
                sscanf(value, "%d-%d", &cortl1, &cortl2);
                while (cortl1 <= cortl2)
                {
                    offset += sprintf(Info->date + offset, "%d;", cortl1);
                    cortl1++;
                }    
            }
            else
            {
                sprintf(Info->date, "%s%s;", Info->date, value);
            }
            value = strtok(NULL, ",");
        } while (NULL != value);
    }
    else
    {
        sprintf(Info->date, "%s;", conlist[3]);
    }

    //年
    return OK;
}

