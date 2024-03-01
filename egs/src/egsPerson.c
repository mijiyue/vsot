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


STATIC char *egsPersonLogName = "egs.Person";

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t egsPersonListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sDbPtr, EGS_PERSON_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsPersonLogName, "%s error.", __FUNCTION__);
        return 0;
    }
    
    return ret;
}

sDbResult_t *egsPersonInfoSearch(int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ISSUING);
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsPersonLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_PERSON_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsPersonLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsPersonLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

int32_t egsPersonGetIDByRefId(char *refId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL==refId || strlen(refId)==0)
    {
        logWarn(egsPersonLogName, "%s: param error.", __FUNCTION__);
        return id;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PERSON_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsPersonLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return id;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsPersonLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_PERSON_ID, searchResult.result[i]))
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
imTableExecResult_e egsPersonInfoGetByIndex(int32_t rowIndex, egsPersonInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(egsPersonLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ISSUING);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PERSON_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsPersonLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (EGS_PERSON_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(egsPersonLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_PERSON_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PERSON_REF_ID, searchResult.result[i]))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PERSON_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PERSON_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PERSON_ADDRESS, searchResult.result[i]))
        {
            snprintf(info->address, sizeof(info->address), "%s", searchResult.result[column+i]);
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
 * @brief 根据refId获取人员信息
 * @param refId 
 * @param info 保存获取到的信息，可以为NULL
 * @return 错误码
 */
imTableExecResult_e egsPersonInfoGetByRefId(char *refId, egsPersonInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_PERSON_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_PERSON_COLUMN_NUM != searchResult.column)
    {
        logError(egsPersonLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsPersonLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == info)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_INVALID_INFO;
    }
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_ITEM_PERSON_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PERSON_REF_ID, searchResult.result[i]))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PERSON_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PERSON_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PERSON_ADDRESS, searchResult.result[i]))
        {
            snprintf(info->address, sizeof(info->address), "%s", searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}

imTableExecResult_e egsPersonInfoAdd(egsPersonInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;

    if (NULL == info)
    {
        logError(egsPersonLogName, "%s: param error.",__FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    if (strlen(info->name) == 0)
    {
        logError(egsPersonLogName, "%s: name empty.",__FUNCTION__);
        return IM_TABLE_NAME_EMPTY;
    }

    if (info->issuingTime == 0)
    {
        info->issuingTime = time(NULL);
    }

    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_PERSON_NUMS);
    curNums = egsPersonListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(egsPersonLogName, "%s: person list full, total=[%d].\n", __FUNCTION__, curNums);
        return IM_TABLE_FULL;
    }

    column = EGS_PERSON_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsPersonLogName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_REF_ID);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->refId);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NAME);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ISSUING);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ADDRESS);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%s", info->address);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_PERSON_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        logError(egsPersonLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(egsPersonLogName, "[%s] add success id=[%d]."
                                    "refId = [%s] name = [%s] issuingTime = [%d] "
                                    "address = [%s]",
                                __FUNCTION__,ret,
                                    info->refId,info->name,info->issuingTime,
                                    info->address);
    
    return ret;
    
}

/**
 * @brief 根据数据库索引更新人员信息
 * @param info 要更新的人员信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsPersonInfoSetById(egsPersonInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    
    if (NULL == info)
    {
        logError(egsPersonLogName, "%s param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }
    
    column = EGS_PERSON_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsPersonLogName, "%s uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_REF_ID);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->refId);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NAME);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ISSUING);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ADDRESS);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%s", info->address);

    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_PERSON_TABLE_NAME_STR, id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(sDbPtr);
    
    if (OK != status)
    {
        logError(egsPersonLogName, "egsPersonInfoSetById error.");

        return IM_TABLE_ERROR;
    }
    logInfo(egsPersonLogName, "[%s] refId = [%s] name = [%s] issuingTime = [%d] "
                                    "address = [%s]",
                        __FUNCTION__,info->refId,info->name,info->issuingTime,
                                    info->address);       
    return IM_TABLE_SUCCESS;
    
}

/**
 * @brief 删除所有的信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsPersonInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_PERSON_TABLE_NAME_STR);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsPersonLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    logInfo(egsPersonLogName, "%s OK.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除指定的人员信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsPersonInfoDelById(int32_t id)
{
    status_t status = ERROR;
    int32_t ret = -1;

    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_PERSON_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsPersonLogName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    logInfo(egsPersonLogName, "%s id=[%d]OK.", __FUNCTION__, id);
    return status; 
}

void egsPersonInfoShow(egsPersonInfo_t *info)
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
    printf("-> timeStr=%s\n", timeStr);
    printf("-> name=%s\n", info->name);
    printf("-> refId=%s\n", info->refId);
    printf("-> address=%s\n", info->address);
}

void egsCurPersonInfoPrint()
{
    int total = egsPersonListTotalGet();
    int i = 0;
    egsPersonInfo_t info;
    
    printf("================PersonInfo==================\n");
    printf("-> total=%d\n", total);
    if (total > 0)
    {
        while (i < total)
        {
            memset(&info, 0, sizeof(egsProfileInfo_t));
            if (egsPersonInfoGetByIndex(i, &info) == IM_TABLE_SUCCESS)
            {
                egsPersonInfoShow(&info);
            }
            i++;
        }
    }
}

