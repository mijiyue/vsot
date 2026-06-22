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
#include "vSotBaseDefs.h"
#include "configApi.h"

STATIC char *egsProfileLogName = "egs.profile";

/**
 * @brief 初始化egsProfile表单
 * @param void
 * @return 
 */
int32_t egsProfileListInit()
{
    egsProfileInfo_t info = {0};

    info.issuingTime = time(NULL);
    info.type = EGS_PROFILE_REPAT_DAILY;
    snprintf(info.name, sizeof(info.name), "%s", "Daily");
    snprintf(info.sTime, sizeof(info.sTime), "%s", "00:00");
    snprintf(info.eTime, sizeof(info.eTime), "%s", "23:59");

    egsProfileInfoAdd(&info);

    return OK;
}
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

    searchResult = (sDbResult_t *)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsProfileLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }

    status = sDbSearch(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsProfileLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__,
                searchResult->erroMsg ? searchResult->erroMsg : "param invalid");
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

    if(NULL == sDbPtr)
    {
        logError(egsProfileLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return id;
    }

    if (NULL == refId || strlen(refId) == 0)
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
                searchResult.erroMsg ? searchResult.erroMsg : "param invalid");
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
        if (!searchResult.result[i] || !searchResult.result[column + i])
        {
            continue;
        }

        if (0 == strcasecmp(EGS_ITEM_PROFILE_ID, searchResult.result[i]))
        {
            id = atoi(searchResult.result[column + i]);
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
                searchResult.erroMsg ? searchResult.erroMsg : "param invalid");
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
        if (!searchResult.result[i] || !searchResult.result[column + i])
        {
            continue;
        }

        if (0 == strcasecmp(EGS_ITEM_PROFILE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_TYPE, searchResult.result[i]))
        {
            info->type = atoi(searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_DATE, searchResult.result[i]))
        {
            snprintf(info->date, sizeof(info->date), "%s", searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_STIME, searchResult.result[i]))
        {
            snprintf(info->sTime, sizeof(info->sTime), "%s", searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_ETIME, searchResult.result[i]))
        {
            snprintf(info->eTime, sizeof(info->eTime), "%s", searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_REF_ID, searchResult.result[i]))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", searchResult.result[column + i]);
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
    subSearchInfo_t *subSearchInfo = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == name)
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
        if (NULL == subSearchInfo)
        {
            vSotDebug(egsProfileLogName, "subSearchInfo uMalloc error.");
            return IM_TABLE_ERROR;
        }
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
                 searchResult.erroMsg ? searchResult.erroMsg : "param invalid");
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
        if (!searchResult.result[i] || !searchResult.result[column + i])
        {
            continue;
        }

        if (0 == strcasecmp(EGS_ITEM_PROFILE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_TYPE, searchResult.result[i]))
        {
            info->type = atoi(searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_DATE, searchResult.result[i]))
        {
            snprintf(info->date, sizeof(info->date), "%s", searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_STIME, searchResult.result[i]))
        {
            snprintf(info->sTime, sizeof(info->sTime), "%s", searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_ETIME, searchResult.result[i]))
        {
            snprintf(info->eTime, sizeof(info->eTime), "%s", searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column + i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_PROFILE_REF_ID, searchResult.result[i]))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", searchResult.result[column + i]);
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

    if(NULL == sDbPtr)
    {
        logError(egsProfileLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL == info)
    {
        logError(egsProfileLogName, "%s param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    if (strlen(info->name) == 0)
    {
        logError(egsProfileLogName, "%s: name empty.", __FUNCTION__);
        return IM_TABLE_NAME_EMPTY;
    }

    if (egsProfileInfoGetByName(info->name, NULL, id) == IM_TABLE_SUCCESS)
    {
        logInfo(egsProfileLogName, "%s: name exiting.\n", __FUNCTION__);
        return IM_TABLE_NAME_EXIST;
    }

    column = EGS_PROFILE_COLUMN_NUM - 1;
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

    if(NULL == sDbPtr)
    {
        logError(egsProfileLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL == info)
    {
        logError(egsProfileLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    if (strlen(info->name) == 0)
    {
        logError(egsProfileLogName, "%s: name empty.", __FUNCTION__);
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

    if (curNums > 0 && egsProfileInfoGetByName(info->name, NULL, -1) == IM_TABLE_SUCCESS)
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
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        logError(egsProfileLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);

    logInfo(egsProfileLogName, "[%s] add success id=[%d]."
                                    "pwdType = [%d] name = [%s] pwdSource = [%d] "
                                    "pwdRefid = [%s] pwdIssuingTime = [%d]",
                                __FUNCTION__,ret,
                                    info->type,info->name,info->source,
                                    info->refId,info->issuingTime);

    return ret;
}

/**
 * @brief 删除所有本地来源的 Profile（egsSource_e 约定：source < EGS_SOURCE_MANUAL_HTTPAPI 为本地）
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsProfileInfoDelAll()
{
    searchInfo_t searchInfo = {0};
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t i = 0;
    int32_t id = 0;
    int32_t total = 0;

    if (NULL == sDbPtr)
    {
        logError(egsProfileLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    total = egsProfileListTotalGet();
    if (0 == total)
    {
        return IM_TABLE_SUCCESS;
    }

    searchInfo.type = TYPE_LESS;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ID);
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_SOURCE);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", (int)EGS_SOURCE_MANUAL_HTTPAPI);

    searchResult = (sDbResult_t *)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logError(egsProfileLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    status = sDbSearch(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logError(egsProfileLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__,
                 searchResult->erroMsg ? searchResult->erroMsg : "param invalid");
        egsSearchResultFree(searchResult);
        return IM_TABLE_ERROR;
    }

    if (total == searchResult->row)
    {
        sDbBeginTransaction(sDbPtr);
        status = sDbClearTable(sDbPtr, EGS_PROFILE_TABLE_NAME_STR);
        if (OK != status)
        {
            sDbEndTransaction(sDbPtr);
            logError(egsProfileLogName, "%s error.", __FUNCTION__);
            egsSearchResultFree(searchResult);
            return IM_TABLE_ERROR;
        }
        sDbEndTransaction(sDbPtr);
    }
    else if (0 != searchResult->row)
    {
        for (i = 1; i <= searchResult->row; i++)
        {
            if (searchResult->result[i] && strlen(searchResult->result[i]) > 0)
            {
                id = atoi(searchResult->result[i]);
                egsProfileInfoDelById(id);
            }
        }
    }

    egsSearchResultFree(searchResult);
    logInfo(egsProfileLogName, "%s OK.", __FUNCTION__);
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

    if(NULL == sDbPtr)
    {
        logError(egsProfileLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsProfileLogName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    logInfo(egsProfileLogName, "%s id = [%d] OK.", __FUNCTION__, id);
    return IM_TABLE_SUCCESS;
}

int egsProfileHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char extraHeaderInfo[128] = {0};
    char timeStr[80];
    char type[40];
    int32_t total = 0, i = 0, Len = 0;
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
    Len = sprintf(extraHeaderInfo, "%c%c%cName,Type,Period,Start Time,End Time,Source,Issuing Time\n", 0xEF, 0xBB, 0xBF);
    mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
    total = egsProfileListTotalGet();
    while (i < total)
    {
        memset(&info, 0, sizeof(egsProfileInfo_t));
        if (egsProfileInfoGetByIndex(i, &info) == IM_TABLE_SUCCESS)
        {
            memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
            uStrSafeCopy(type, sizeof(type), egsProfileTypeStrGet(info.type));
            imTimetoStr(timeStr, info.issuingTime, sizeof(timeStr));
            Len = sprintf(extraHeaderInfo, "%s,%s,%s,%s,%s,%d,%s\n", info.name, type, info.date, info.sTime, info.eTime, info.source, timeStr);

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
    int32_t fd, writeLen, ret = OK;
    char timeStr[80];
    char type[40];
    char mode[40];
    int32_t total = 0, i = 0, j = 0, offset = 0;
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

    data = uMalloc(128 * 1024);
    if (NULL == data)
    {
        logError(egsProfileLogName, "%s: data malloc error.", __FUNCTION__);
        close(fd);
        return ERROR;
    }
    signal(SIGPIPE, SIG_IGN);
    offset = sprintf(data, "%c%c%cName,Type,Period,Start Time,End Time,Issuing Time\n", 0xEF, 0xBB, 0xBF);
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
    while (i < total)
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

            for (j = searchResult->column; j < (searchResult->row + 1) * (searchResult->column); j += searchResult->column)
            {
                uStrSafeCopy(type, sizeof(type), egsProfileTypeStrGet(atoi(searchResult->result[j + 1])));
                imTimetoStr(timeStr, searchResult->result[j + 2], sizeof(timeStr));
                offset = sprintf(data + offset, "%s,%s,%s,%s,%s,%s\n", (searchResult->result[j + 3]), type, (searchResult->result[j + 4]), (searchResult->result[j + 5]), (searchResult->result[j + 6]), timeStr);
            }

            i += searchResult->row;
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
 * @brief 新增T1:格式时间
 * 
 * @param profile 输入时间
 * @return int32_t 不符合使用时间返回ERROR 符合返回OK
 */
STATIC int32_t egsTimeSyncopation(const char* profile, bool_t checkCurTime)
{
    int32_t num,i;
    time_t curTime,startTime,endTime;
    struct tm *localTime = NULL;
    char *cronExpression = NULL;
    int32_t  sTime[FORMATNUM_MAX];
    int32_t  eTime[FORMATNUM_MAX];


    memset(sTime, 0, sizeof(sTime));
    memset(eTime, 0, sizeof(eTime));
    cronExpression = (char *) uMalloc(TIMELENGTH_MAX);
    if (NULL == cronExpression)
    {
        vSotDebug(egsProfileLogName, "cronExpression uMalloc error \n");
        return ERROR;
    }
    
    uStrListGet(profile, cronExpression, 1, TIMELENGTH_MAX, ' ');
    if (strlen(cronExpression) == 0)
    {
        profile += 1;
    }	
	
    uFree(cronExpression);
    cronExpression = NULL;

    for (i = 0; i < strlen(profile); i++)
    {
        if ((profile[i] > '9' || profile[i] < '0') && profile[i] != ' ' 
            && profile[i] != '-' && profile[i] != ':')
        {
            return ERROR;
        }
    }

    num = sscanf(profile, "%d %d %d %d:%d-%d %d %d %d:%d", &sTime[0], &sTime[1], &sTime[2], &sTime[3], &sTime[4],
            &eTime[0], &eTime[1], &eTime[2], &eTime[3], &eTime[4]);

    if (num < 10)
    {
        return ERROR;
    }

    if (sTime[1] > 12 || sTime[1] < 1 || eTime[1] > 12 || eTime[1] < 1)
    {
        return ERROR;
    }
    else if (sTime[2] > 31 || sTime[2] < 1 || eTime[2] > 31 || eTime[2] < 1)
    {
        return ERROR;
    }
    else if (sTime[3] > 23 || sTime[3] < 0 || eTime[3] > 23 || eTime[3] < 0)
    {
        return ERROR;
    }
    else if (sTime[4] > 59 || sTime[4] < 0 || eTime[4] > 59 || eTime[4] < 0)
    {
        return ERROR;
    }

    curTime = time(NULL);
    localTime = localtime(&curTime);
    if (localTime == NULL)
    {
        return ERROR;
    }

    localTime->tm_year = sTime[0] - 1900;
    localTime->tm_mon = sTime[1] - 1;
    localTime->tm_mday = sTime[2];
    localTime->tm_hour = sTime[3];
    localTime->tm_min = sTime[4];
    localTime->tm_sec = 0;
    startTime = mktime(localTime);
    localTime->tm_year = eTime[0] - 1900;
    localTime->tm_mon = eTime[1] - 1;
    localTime->tm_mday = eTime[2];
    localTime->tm_hour = eTime[3];
    localTime->tm_min = eTime[4];
    localTime->tm_sec = 59;
    endTime = mktime(localTime);
    if (endTime <= startTime)
    {
        return ERROR;
    }

    logDebug(egsProfileLogName, "[%s] | startTime: %ld, endTime: %ld, curTime: %ld\n", __FUNCTION__, startTime, endTime, curTime);

    if ((curTime >= startTime && curTime <= endTime) || FALSE == checkCurTime)
    {
        return OK;
    }

    return ERROR;
}


/**
 * @brief 判断小时:分钟域是否合法
 * 
 * @param timeDomain 
 * @return int32_t 返回OK合法，返回ERROR不合法
 */
int32_t egsTimeJudgment(const char *timeDomain)
{
    int len;
    char timeList[2][16] = {0};
    char sTime[2][16] = {0};
    char eTime[2][16] = {0};
    int i;
    int arrayNum;
    char *timeMinute;

    if (NULL == timeDomain)
    {
        return ERROR;
    }

    len = strlen(timeDomain);

    if (NULL != strstr(timeDomain, ",") || NULL != strstr(timeDomain, "*"))
    {
        return ERROR;
    }
    else if ('-' == timeDomain[0] || '-' == timeDomain[len - 1])
    {
        return ERROR;
    }
    else if (':' == timeDomain[0] || ':' == timeDomain[len -1])
    {
        return  ERROR;
    }
    else if (NULL != strstr(timeDomain, "--") || timeDomain[0] == '-' || timeDomain[len - 1] == '-')
    {
        return ERROR;
    }
    else if (NULL != strstr(timeDomain, "-:") || NULL != strstr(timeDomain, ":-") || NULL != strstr(timeDomain, "::"))
    {
        return ERROR;
    }

    for (i = 0; i < len; i++)
    {
        if (timeDomain[i] > ':' || (timeDomain[i] <'0' && timeDomain[i] != '-'))
        {
            return ERROR;
        }
    }

    arrayNum = uStrListGet(timeDomain, timeList, 2, 16, '-');
    if (arrayNum != 2)
    {
        vSotDebug(egsProfileLogName, "arrayNum is [%d]  error\n", arrayNum);
        return ERROR;
    }

    if (NULL != strchr(timeList[0], '-') || NULL != strchr(timeList[1], '-'))
    {
        vSotDebug(egsProfileLogName, "timeList[0] is [%s],timeList[1] is [%s] \n", timeList[0], timeList[1]);
        return ERROR;
    }

    if (NULL == strchr(timeList[0], ':') || NULL == strchr(timeList[1], ':'))
    {
        vSotDebug(egsProfileLogName, "timeList[0] is [%s],timeList[1] is [%s] \n", timeList[0], timeList[1]);
        return ERROR;
    }

    arrayNum = uStrListGet(timeList[0], sTime, 2, 16, ':');
    if (arrayNum != 2)
    {
        vSotDebug(egsProfileLogName, "sTime get error arrayNum is [%d]  error\n", arrayNum);
        return ERROR;
    }

    if (atoi(sTime[0]) > 23 || atoi(sTime[1]) > 59)
    {
        return ERROR;
    }

    arrayNum = uStrListGet(timeList[1], eTime, 2, 16, ':');
    if (arrayNum != 2)
    {
        vSotDebug(egsProfileLogName, "eTime get error arrayNum is [%d]  error\n", arrayNum);
        return ERROR;
    }

    if (atoi(eTime[0]) > 23 || atoi(eTime[1]) > 59)
    {
        return ERROR;
    }

    return OK;
}


/**
 * @brief 判断日期和星期是否合法输入
 * 
 * @param date_WeekDomain 
 * @return int32_t 返回OK合法，返回ERROR不合法
 */
int32_t egsDate_WeekJudgment(const char* date_WeekDomain)
{
    int len=0, i=0;
    char *timeSubstrings1 = NULL;
    char *timeSubstrings2 = NULL;
    int preDomainValue = 0;

    if (NULL == date_WeekDomain)
    {
        return ERROR;
    }

    len = strlen(date_WeekDomain);
    char timeSubstrings[len];
    char postDomainValue[len];

    memset(timeSubstrings, 0, len);
    memset(postDomainValue, 0, len);


    if ((NULL != strchr(date_WeekDomain, '*') || NULL != strchr(date_WeekDomain, '?')) && len != 1)
    {
        return ERROR;
    }

    for (i = 0; i < len; i++)
    {
        if (date_WeekDomain[i] < '0' && date_WeekDomain[i] != '*'  && date_WeekDomain[i] != ',' && date_WeekDomain[i] != '-')
        {
            return ERROR;
        }
        else if (date_WeekDomain[i] > '9' && date_WeekDomain[i] != '?')
        {
            return ERROR;
        }
    }

    if (NULL != strstr(date_WeekDomain, "-"))
    {
        timeSubstrings1 = strstr(date_WeekDomain, "-") + 1;
        strcpy(timeSubstrings, timeSubstrings1);
    }

    if (NULL != strstr(date_WeekDomain, ",") || NULL != strstr(date_WeekDomain, "-"))
    {
        if (NULL != strstr(date_WeekDomain, ",,") || NULL != strstr(date_WeekDomain, "--"))
        {
            return ERROR;
        }
        else if (NULL != strstr(date_WeekDomain, ",-") || NULL != strstr(date_WeekDomain, "-,"))
        {
            return ERROR;
        }
        else if (date_WeekDomain[0] == ',' || date_WeekDomain[len - 1] == ',')
        {
            return ERROR;
        }
        else if (date_WeekDomain[0] == '-' || date_WeekDomain[len - 1] == '-')
        {
            return ERROR;
        }
        else if (NULL != strstr(timeSubstrings, "-"))
        {
            if (NULL == strchr(timeSubstrings, ','))
            {
                return ERROR;
            }
            else
            {
                timeSubstrings2 = strtok(timeSubstrings, ",");
                do
                {
                    sscanf(timeSubstrings2, "%d-%s", &preDomainValue, postDomainValue);
                    if (NULL != postDomainValue && NULL != strstr(postDomainValue, "-"))
                    {
                        return ERROR;
                    }
                    timeSubstrings2 = strtok(NULL, ",");
                } while (timeSubstrings2 != NULL);
            }
        }
    }

    return OK;
}

/**
 * @brief 判断月份是否合法
 * 
 * @param monthDomain 
 * @return int32_t 返回OK合法，返回ERROR不合法
 */
int32_t egsMonthJudgment(const char* monthDomain)
{
    int len;
    int month;
    int i;

    if (NULL == monthDomain)
    {
        return ERROR;
    }

    len = strlen(monthDomain);

    if ((NULL != strchr(monthDomain, '*') && len != 1) || NULL != strchr(monthDomain, '?'))
    {
        return ERROR;
    }
    else if (NULL != strchr(monthDomain, '-') || NULL != strchr(monthDomain, ','))
    {
        return ERROR;
    }

    for (i = 0; i < len; i++)
    {
        if (monthDomain[i] > '9' || (monthDomain[i] < '0' && monthDomain[i] != '*'))
        {
            return ERROR;
        }
    }

    if (monthDomain[0] != '*')
    {
        sscanf(monthDomain, "%d", &month);
        if (month > 12)
        {
            return ERROR;
        }
    }

    return OK;
}

/**
 * @brief 判断日期和周期相对应是否正确
 * 
 * @param dateDomain 
 * @param weekDomain 
 * @return int32_t 返回OK合法，返回ERROR不合法
 */
int32_t egsFixedJudgment(const char* dateDomain, const char* weekDomain)
{
    if(NULL == dateDomain || NULL == weekDomain)
    {
        return ERROR;
    }

    if (dateDomain[0] == '?' && weekDomain[0] == '?') //判断日期与星期
    {
        return ERROR;
    }
    else if (dateDomain[0] != '?' && dateDomain[0] != '*' && weekDomain[0] != '?')
    {
        return ERROR;
    }
    else if (weekDomain[0] != '?' && weekDomain[0] != '*' && dateDomain[0] != '?')
    {
        return ERROR;
    }
    else if (dateDomain[0] == '*' && (weekDomain[0] != '*' && weekDomain[0] != '?'))
    {
        return ERROR;
    }
    else if (weekDomain[0] == '*' && (dateDomain[0] != '*' && dateDomain[0] != '?'))
    {
        return ERROR;
    }

    return OK;
}


/**
 * @brief 将cron表达式转换成profile库存储的形式
 *
 * @param conversion 输入的cron结构字符串
 * @return 无
 */
STATIC int32_t egsCronConversion(const char *conversion, egsProfileInfo_t *Info)
{
    char conList[CATEGORYNUM_MAX][TIMELENGTH_MAX];
    char *timePeriod;
    char *cronExpression = NULL;
    int cortl1, cortl2;
    int wmTime_Type_Judgment = 1, dmTime_Type_Judgment = 1;
    int offset = 0;
    int i = 0;
    int arrayNum = 0;
	
    if (NULL == conversion)
    {
        return ERROR;
    }

    memset(conList, 0, CATEGORYNUM_MAX * TIMELENGTH_MAX);
    cronExpression = (char *) uMalloc(TIMELENGTH_MAX);
    if (NULL == cronExpression)
    {
        vSotDebug(egsProfileLogName, "cronExpression uMalloc error \n");
        return ERROR;
    }
    
    uStrListGet(conversion, cronExpression, 1, TIMELENGTH_MAX, ' ');
    if (strlen(cronExpression) == 0)
    {
        conversion += 1;
    }	
	
    uFree(cronExpression);
    cronExpression = NULL;

    arrayNum = uStrListGet(conversion, conList, CATEGORYNUM_MAX, TIMELENGTH_MAX, ' ');
    if (arrayNum != CATEGORYNUM_MAX)
    {
        return ERROR;
    }

    //固定判断星期与日期相对是否合法
    if (egsFixedJudgment(conList[1], conList[3]) != OK)
    {
        vSotDebug(egsProfileLogName, "egsFixedJudgment error \n");
        return ERROR;
    }

    //小时和分钟
    if (egsTimeJudgment(conList[0]) != OK)
    {
        vSotDebug(egsProfileLogName, "egsTimeJudgment error \n");
        return ERROR;
    }
    sscanf(conList[0], "%[^-]-%s", Info->sTime, Info->eTime);

    //日期
    if (egsDate_WeekJudgment(conList[1]) != OK)
    {
        return ERROR;
    }
    if ('?' == conList[1][0])  // ？
    {
        Info->type = EGS_PROFILE_REPAT_WEEKLY;
        wmTime_Type_Judgment = 0;
    }
    else if (NULL != strstr(conList[1], "-") || NULL != strstr(conList[1], ","))  // - ,
    {
        int cortl1, cortl2;
        timePeriod = strtok(conList[1], ",");
        do
        {
            if (NULL != strstr(timePeriod, "-"))
            {
                sscanf(timePeriod, "%d-%d", &cortl1, &cortl2);
                if (cortl1 > cortl2 || cortl2 > 31 || cortl1 < 1)
                {
                    return ERROR;
                }

                while (cortl1 <= cortl2)
                {
                    offset += sprintf(Info->date + offset, "%d;", cortl1);
                    cortl1++;
                }
            }
            else
            {
                if (atoi(timePeriod) > 31 || atoi(timePeriod) < 1)
                {
                    return ERROR;
                }
                offset += sprintf(Info->date + offset, "%s;", timePeriod);
            }
            timePeriod = strtok(NULL, ",");
        } while (timePeriod != NULL);
        dmTime_Type_Judgment = 0;
    }
    else if ('*' == conList[1][0]) // *
    {
        offset = 0;
        for (i = 1; i <= MONTHLENGTH_MAX; i++)
        {
            offset += sprintf(Info->date + offset, "%d;", i);
        }
        Info->type = EGS_PROFILE_REPAT_DAILY;
        dmTime_Type_Judgment = 0;
    }
    else
    {
        if (atoi(conList[1]) > 31 || atoi(conList[1]) < 1)
        {
            return ERROR;
        }
        sprintf(Info->date, "%s;", conList[1]);
        wmTime_Type_Judgment = 0;
        dmTime_Type_Judgment = 0;
    }

    if (egsMonthJudgment(conList[2]) != OK)
    {
        return ERROR;
    }
    
    //月
    if ('*' == conList[2][0])
    {
        Info->type = EGS_PROFILE_REPAT_MONTHLY;
    }
    else if (wmTime_Type_Judgment == 0)
    {
        Info->type = EGS_PROFILE_REPAT_NONE;
        Info->issuingTime = time(NULL);
    }

    if (dmTime_Type_Judgment)
    {
        Info->type = EGS_PROFILE_REPAT_WEEKLY;
        //星期
        if (egsDate_WeekJudgment(conList[3]) != OK)
        {
        return ERROR;
        }

        if ('?' == conList[3][0])
        {
        }
        else if ('*' == conList[3][0])
        {
            offset = 0;
            for (i = 0; i < WEEKLENGTH_MAX; i++)
            {
                offset += sprintf(Info->date + offset, "%d;", i);
            }
        }
        else if (NULL != strstr(conList[3], ",") || NULL != strstr(conList[3], "-"))
        {
            offset = 0;
            timePeriod = strtok(conList[3], ",");

            do
            {
                if (NULL != strstr(timePeriod, "-"))
                {
                    sscanf(timePeriod, "%d-%d", &cortl1, &cortl2);
                    if (cortl1 > cortl2 || cortl2 > 6 || cortl1 < 0)
                    {
                        return ERROR;
                    }

                    while (cortl1 <= cortl2)
                    {
                        offset += sprintf(Info->date + offset, "%d;", cortl1);
                        cortl1++;
                    }
                }
                else
                {
                    if (atoi(timePeriod) > 6 || atoi(timePeriod) < 0)
                    {
                        return ERROR;
                    }
                    sprintf(Info->date, "%s%s;", Info->date, timePeriod);
                }
                timePeriod = strtok(NULL, ",");
            } while (NULL != timePeriod);
        }
        else
        {
            if (atoi(conList[3]) > 6 || atoi(conList[3]) < 0)
            {
                return ERROR;
            }
            sprintf(Info->date, "%s;", conList[3]);
        }
    }

    //年
    return OK;
}

STATIC bool_t egsTimeProfileSection(egsProfileInfo_t *info)
{
    time_t curTime,startTime,endTime;
    struct tm *localTime = NULL;
    int32_t sHour,sMinute,eHour,eMinute;
    char dataList[31][4];
    int32_t num=0,i=0;
    bool_t ret = FALSE;
    int data;

    if (NULL == info)
    {
        return FALSE;
    }

    curTime = time(NULL);
    if (info->type == EGS_PROFILE_REPAT_NONE)
    {
        localTime = localtime(&info->issuingTime);
        localTime->tm_mday = 31;
        localTime->tm_hour = 23;
        localTime->tm_min = 59;
        localTime->tm_sec = 59;
        endTime = mktime(localTime);        
        if (curTime > endTime)/*不重复时只在当月设置的几号生效*/
        {
            return FALSE;
        }
    }
    
    localTime = localtime(&curTime);
    if (NULL == localTime)
    {
        return FALSE;
    }

    if (info->type != EGS_PROFILE_REPAT_DAILY)
    {
        num = uStrListGet(info->date, dataList, 31, 4, ';');
        if (num == 0)
        {
            return FALSE;
        }
        
        if (info->type == EGS_PROFILE_REPAT_WEEKLY)
        {
            data = localTime->tm_wday;/*0~6*/
        }
        else if (info->type == EGS_PROFILE_REPAT_MONTHLY || info->type == EGS_PROFILE_REPAT_NONE)
        {
            data = localTime->tm_mday;/*1~31*/
        }
        while(i < num)
        {
            if (atoi(dataList[i]) == data)
            {
                break;
            }
            i++;
        }
        
        if (i==num)
        {
            return FALSE;
        }
    }
    
    sscanf(info->sTime,"%2d:%2d", &sHour, &sMinute);
    sscanf(info->eTime,"%2d:%2d", &eHour, &eMinute);
    localTime->tm_hour = sHour;
    localTime->tm_min = sMinute;
    localTime->tm_sec = 0;
    startTime = mktime(localTime);
    localTime->tm_hour = eHour;
    localTime->tm_min = eMinute;
    localTime->tm_sec = 59;
    endTime = mktime(localTime);
    logDebug(egsProfileLogName, "[%s] | startTime: %ld, curTime: %ld, endTime: %ld\n", __FUNCTION__, startTime, curTime, endTime);
    if (endTime < startTime) /* 配置时间允许跨天 比如 9:00~2:00 */
    {
        time_t tempTime;

        localTime->tm_hour = 23;
        localTime->tm_min = 59;
        localTime->tm_sec = 59;
        tempTime = mktime(localTime);
        if (curTime>=startTime && curTime<=tempTime)
        {
            return TRUE;
        }
        
        localTime->tm_hour = 0;
        localTime->tm_min = 0;
        localTime->tm_sec = 0;
        tempTime = mktime(localTime);
        if (curTime>=tempTime && curTime<=endTime)
        {
            return TRUE;
        }
    }
    else if (curTime>=startTime && curTime<=endTime)
    {
        return TRUE;
    }

    return FALSE;
}

STATIC bool_t egsTimeProfileNone(char* profile)
{
    time_t curTime,startTime,endTime;
    struct tm *localTime = NULL;
    int32_t  sTime[FORMATNUM_MAX];
    int32_t  eTime[FORMATNUM_MAX];

    curTime = time(NULL);
    sscanf(profile, "%d %d %d %d:%d-%d %d %d %d:%d", &sTime[0], &sTime[1], &sTime[2], &sTime[3], &sTime[4],
            &eTime[0], &eTime[1], &eTime[2], &eTime[3], &eTime[4]);

    localTime = localtime(&curTime);
    // localTime->tm_year = sTime[0] - 1900;
    // localTime->tm_mon = sTime[1] - 1;
    // localTime->tm_mday = sTime[2];
    // localTime->tm_hour = sTime[3];
    // localTime->tm_min = sTime[4];
    // localTime->tm_sec = 0;
    // startTime = mktime(localTime);

    // localTime->tm_hour = eTime[3];
    // localTime->tm_min = eTime[4];
    // localTime->tm_sec = 59;
    // endTime = mktime(localTime);
    // if(startTime <= curTime && curTime <= endTime)
    // {
    //     return TRUE;
    // }

    // localTime->tm_year = eTime[0] - 1900;
    // localTime->tm_mon = eTime[1] - 1;
    // localTime->tm_mday = eTime[2];
    // localTime->tm_hour = sTime[3];
    // localTime->tm_min = sTime[4];
    // localTime->tm_sec = 0;
    // startTime = mktime(localTime);

    // localTime->tm_hour = eTime[3];
    // localTime->tm_min = eTime[4];
    // localTime->tm_sec = 59;
    // endTime = mktime(localTime);
    // if(startTime <= curTime && curTime <= endTime)
    // {
    //     return TRUE;
    // }

    localTime->tm_year = sTime[0] - 1900;
    localTime->tm_mon = sTime[1] - 1;
    localTime->tm_mday = sTime[2];
    localTime->tm_hour = sTime[3];
    localTime->tm_min = sTime[4];
    localTime->tm_sec = 0;
    startTime = mktime(localTime);

    localTime->tm_year = eTime[0] - 1900;
    localTime->tm_mon = eTime[1] - 1;
    localTime->tm_mday = eTime[2];
    localTime->tm_hour = eTime[3];
    localTime->tm_min = eTime[4];
    localTime->tm_sec = 59;
    endTime = mktime(localTime);
    if(startTime <= curTime && curTime <= endTime)
    {
        return TRUE;
    }

    return FALSE;
}


/**
 * @brief 校验 WEEKLY/MONTHLY 的 date：仅数字与分号；只能是字符串结束
 */
STATIC int32_t egsProfileWeeklyAndMonthlyDateJudgment(const char *date, int32_t type)
{
    int32_t i = 0;
    int32_t val = 0;
    int32_t minVal = 0;
    int32_t maxVal = 0;
    /*空字符串或以分号开头或结尾*/
    if (NULL == date || 0 == strlen(date) || '\0' == date[0] || ';' == date[0] || ';' == date[strlen(date) - 1])
    {
        return ERROR;
    }
    if (EGS_PROFILE_REPAT_WEEKLY == type)
    {
        minVal = 0;
        maxVal = 6;
    }
    else if (EGS_PROFILE_REPAT_MONTHLY == type)
    {
        minVal = 1;
        maxVal = 31;
    }
    else
    {
        return ERROR;
    }
    while (i < strlen(date))
    {
        if (date[i] == ';')
        {
            i++;
            continue;
        }
        if (date[i] < '0' || date[i] > '9')
        {
            return ERROR;
        }
        val = 0;
        while (date[i] >= '0' && date[i] <= '9')
        {
            val = val * 10 + (date[i] - '0');
            i++;
        }
        if (val < minVal || val > maxVal)
        {
            return ERROR;
        }
        if (date[i] != ';' && date[i] != '\0')
        {
            return ERROR;
        }
    }
    return OK;
}

/**
 * @brief 提交时合法性检查
 * @return OK/ERROR
 */
status_t egsProfilePeriodCheck(egsProfileInfo_t *info)
{
    char timeStr[EGS_TIME_MAX_LEN * 2] = {0};


    if(NULL == info || 0 == strlen(info->sTime) || 0 == strlen(info->eTime))
    {
        return ERROR;
    }

    snprintf(timeStr, sizeof(timeStr), "%s-%s", info->sTime, info->eTime);
    // 不带空格，认为是无年份的时间段
    if(NULL == strstr(info->sTime," ") && NULL == strstr(info->eTime," "))
    {
        // 检查不带年份时间段
        if(OK != egsTimeJudgment(timeStr))
        {
            return ERROR;
        }
    }
    else if (NULL != strstr(info->sTime," ") && NULL != strstr(info->eTime," "))
    {
        if(OK != egsTimeSyncopation(timeStr, FALSE))
        {
            return ERROR;
        }
    }
    else 
    {
        return ERROR;
    }

    switch (info->type) {
        case EGS_PROFILE_REPAT_NONE:
            if (NULL == strstr(info->sTime," ") && NULL == strstr(info->eTime," "))
            {
                if(OK != egsProfileWeeklyAndMonthlyDateJudgment(info->date, EGS_PROFILE_REPAT_MONTHLY))
                {
                    return ERROR;
                }
            }
            break;
        case EGS_PROFILE_REPAT_DAILY:
            break;
        case EGS_PROFILE_REPAT_WEEKLY:
        case EGS_PROFILE_REPAT_MONTHLY:
            if(OK != egsProfileWeeklyAndMonthlyDateJudgment(info->date, info->type))
            {
                return ERROR;
            }
            break;
        default:
            return ERROR;
    }
    return OK;
}

STATIC bool_t egsTimeProfileDaily(egsProfileInfo_t *info)
{
    time_t curTime,startTime,endTime;
    struct tm *localTime = NULL;
    int32_t  sTime[FORMATNUM_MAX];
    int32_t  eTime[FORMATNUM_MAX];

    curTime = time(NULL);
    sscanf(info->sTime, "%d %d %d %d:%d", &sTime[0], &sTime[1], &sTime[2], &sTime[3], &sTime[4]);
    sscanf(info->eTime, "%d %d %d %d:%d", &eTime[0], &eTime[1], &eTime[2], &eTime[3], &eTime[4]);

    localTime = localtime(&curTime);

    localTime->tm_year = sTime[0] - 1900;
    localTime->tm_mon = sTime[1] - 1;
    localTime->tm_mday = sTime[2];
    localTime->tm_hour = sTime[3];
    localTime->tm_min = sTime[4];
    localTime->tm_sec = 0;
    startTime = mktime(localTime);

    localTime->tm_year = eTime[0] - 1900;
    localTime->tm_mon = eTime[1] - 1;
    localTime->tm_mday = eTime[2];
    localTime->tm_hour = eTime[3];
    localTime->tm_min = eTime[4];
    localTime->tm_sec = 59;
    endTime = mktime(localTime);

    if(startTime <= curTime && curTime <= endTime)
    {
        time_t tempTime;

        localTime = localtime(&curTime);

        localTime->tm_hour = sTime[3];
        localTime->tm_min = sTime[4];
        localTime->tm_sec = 0;
        startTime = mktime(localTime);

        localTime = localtime(&curTime);
        localTime->tm_hour = eTime[3];
        localTime->tm_min = eTime[4];
        localTime->tm_sec = 59;
        endTime = mktime(localTime);

        /* 当日时段允许跨天，例如 22:00~次日 02:00（与 egsTimeProfileSection 一致） */
        if (endTime < startTime)
        {
            localTime = localtime(&curTime);
            localTime->tm_hour = 23;
            localTime->tm_min = 59;
            localTime->tm_sec = 59;
            tempTime = mktime(localTime);
            if (curTime >= startTime && curTime <= tempTime)
            {
                return TRUE;
            }

            localTime = localtime(&curTime);
            localTime->tm_hour = 0;
            localTime->tm_min = 0;
            localTime->tm_sec = 0;
            tempTime = mktime(localTime);
            if (curTime >= tempTime && curTime <= endTime)
            {
                return TRUE;
            }
        }
        else if (startTime <= curTime && curTime <= endTime)
        {
            return TRUE;
        }
    }

    return FALSE;
}

STATIC bool_t egsTimeProfileWeeklyAndMonthly(egsProfileInfo_t *info)
{
    time_t curTime,startTime,endTime;
    struct tm *localTime = NULL;
    int32_t  sTime[FORMATNUM_MAX];
    int32_t  eTime[FORMATNUM_MAX];
    char dataList[31][4];
    int32_t num=0,i=0;
    int32_t data;

    num = uStrListGet(info->date, dataList, 31, 4, ';');
    if (num == 0)
    {
        return FALSE;
    }

    curTime = time(NULL);
    localTime = localtime(&curTime);
    
    if (NULL == localTime)
    {
        return FALSE;
    }

    if (info->type == EGS_PROFILE_REPAT_WEEKLY)
    {
        data = localTime->tm_wday;/*0~6*/
    }
    else if (info->type == EGS_PROFILE_REPAT_MONTHLY)
    {
        data = localTime->tm_mday;/*1~31*/
    }
    else
    {
        return FALSE;
    }
    while(i < num)
    {
        if (atoi(dataList[i]) == data)
        {
            break;
        }
        i++;
    }
    
    if (i==num)
    {
        return FALSE;
    }
    else
    {
        sscanf(info->sTime,"%d %d %d %d:%d", &sTime[0], &sTime[1], &sTime[2], &sTime[3], &sTime[4]);
        sscanf(info->eTime,"%d %d %d %d:%d", &eTime[0], &eTime[1], &eTime[2], &eTime[3], &eTime[4]);
        localTime->tm_hour = sTime[3];
        localTime->tm_min = sTime[4];
        localTime->tm_sec = 0;
        startTime = mktime(localTime);

        localTime->tm_hour = eTime[3];
        localTime->tm_min = eTime[4];
        localTime->tm_sec = 59;
        endTime = mktime(localTime);
        if(startTime <= curTime && curTime <= endTime)
        {
            return TRUE;
        }
    }

    return FALSE;
}

STATIC bool_t egsTimeProfileSectionNewSpecifications(egsProfileInfo_t *info)
{
    char cronStr[EGS_BUFFER_LEN_128_BYTES] = {0};
    bool_t ret = FALSE;

    if (NULL == info)
    {
        return ret;
    }

    sprintf(cronStr,"%s-%s",info->sTime,info->eTime);
    logDebug(egsProfileLogName, "%s cronStr = [%s] info->type = [%d]\n", __FUNCTION__,cronStr,info->type);
    if (OK == egsTimeSyncopation(cronStr, TRUE))
    {
        if(EGS_PROFILE_REPAT_NONE == info->type)
        {
            ret = egsTimeProfileNone(cronStr);
        }
        else if(EGS_PROFILE_REPAT_DAILY == info->type)
        {
            ret = egsTimeProfileDaily(info);
        }
        else if (EGS_PROFILE_REPAT_WEEKLY == info->type)
        {
            ret = egsTimeProfileWeeklyAndMonthly(info);
        }
        else if (EGS_PROFILE_REPAT_MONTHLY == info->type)
        {
            ret = egsTimeProfileWeeklyAndMonthly(info);
        }
        else
        {
            ret = FALSE;
        }
    }
    else
    {
        ret = FALSE;
    }

    return ret;
}

STATIC bool_t egsTimeProfileSectionTypeSelect(egsProfileInfo_t *info)
{
    bool_t ret = FALSE;
    char cronStr[EGS_BUFFER_LEN_128_BYTES] = {0};
    if (NULL == info)
    {
        return FALSE;
    }
    logDebug(egsProfileLogName, "%s sTime = %s eTime = %s\n", __FUNCTION__, info->sTime,info->eTime);
    if(NULL == strstr(info->sTime," ") && NULL == strstr(info->eTime," "))
    {
        ret = egsTimeProfileSection(info);
    }
    else
    {
        ret = egsTimeProfileSectionNewSpecifications(info);
    }
    return ret;
}

/**
 * @brief 预扫时间段组中的具名配置；跳过 T:/T1: 前缀项；若命中租期(LEASE)则按不重复窗口立即判定。
 * @param num dataList 项数
 * @param[out] outResult 当返回 TRUE 时为调用方应直接返回的判定结果
 * @return TRUE 表示已得出最终结论；FALSE 表示继续 egsTimeProfileCheck 后续逻辑
 */
STATIC bool_t egsTimeProfileCheckLeasePrefetch(int num, char dataList[][NAME_LEN_MAX], bool_t *outResult)
{
    int i;
    egsProfileInfo_t profileInfo;

    if (NULL == outResult)
    {
        return FALSE;
    }

    for (i = 0; i < num; i++)
    {
        if (dataList[i][0] == '\0')
        {
            continue;
        }
        if (strstr(dataList[i], "T:") != NULL && 0 == strncasecmp(dataList[i], "T:", strlen("T:")))
        {
            continue;
        }
        if (strstr(dataList[i], "T1:") != NULL && 0 == strncasecmp(dataList[i], "T1:", strlen("T1:")))
        {
            continue;
        }
        memset(&profileInfo, 0, sizeof(profileInfo));
        if (IM_TABLE_SUCCESS == egsProfileInfoGetByName(dataList[i], &profileInfo, -1))
        {
            if (EGS_PROFILE_REPAT_LEASE == profileInfo.type)
            {
                /* 复用不重复类型时间段逻辑：租期转为 NONE 再做窗口判断 */
                profileInfo.type = EGS_PROFILE_REPAT_NONE;
                if (egsTimeProfileSectionTypeSelect(&profileInfo))
                {
                    logInfo(egsProfileLogName,
                            "%s: prefetch profile[%s] type LEASE coerced to NONE, window OK -> return TRUE.\n",
                            __FUNCTION__, dataList[i]);
                    *outResult = TRUE;
                    return TRUE;
                }
                else
                {
                    logInfo(egsProfileLogName,
                            "%s: prefetch profile[%s] type LEASE coerced to NONE, window NOT in range -> return FALSE.\n",
                            __FUNCTION__, dataList[i]);
                    *outResult = FALSE;
                    return TRUE;
                }
            }
            else
            {
                logDebug(egsProfileLogName,
                         "%s: prefetch profile[%s] found, type=%d (not LEASE), no early return.\n",
                         __FUNCTION__, dataList[i], (int)profileInfo.type);
            }
        }
        else
        {
            logInfo(egsProfileLogName,
                    "%s: prefetch segment[%d] name[%s] not found in profile DB (egsProfileInfoGetByName failed).\n",
                    __FUNCTION__, i, dataList[i]);
        }
    }

    return FALSE;
}

/**
 * @brief 判断时间段组中是否含有除租期外的可检项。
 */
STATIC bool_t egsTimeProfileHasNonLeaseSegment(int num, char dataList[][NAME_LEN_MAX])
{
    int32_t i = 0;
    egsProfileInfo_t profileInfo;

    for (i = 0; i < num; i++)
    {
        if (dataList[i][0] == '\0')
        {
            continue;
        }
        if (strstr(dataList[i], "T:") != NULL && 0 == strncasecmp(dataList[i], "T:", strlen("T:")))
        {
            return TRUE;
        }
        if (strstr(dataList[i], "T1:") != NULL && 0 == strncasecmp(dataList[i], "T1:", strlen("T1:")))
        {
            return TRUE;
        }
        memset(&profileInfo, 0, sizeof(profileInfo));
        if (IM_TABLE_SUCCESS == egsProfileInfoGetByName(dataList[i], &profileInfo, -1)
            && EGS_PROFILE_REPAT_LEASE != profileInfo.type)
        {
            return TRUE;
        }
    }

    return FALSE;
}

bool_t egsTimeProfileCheck(const char* timeGroup)
{
    int i=0,num=0;
    bool_t periodCheck = FALSE;
    bool_t leasePrefetchResult = FALSE;
    egsProfileInfo_t profileInfo;
    char cronString[NAME_LEN_MAX*EGS_PROFILE_ARRAY_NUM] = {'\0'};
    char dataList[EGS_PROFILE_ARRAY_NUM][NAME_LEN_MAX];

    memset(&profileInfo, 0, sizeof(egsProfileInfo_t));
    num = uStrListGet(timeGroup, dataList, EGS_PROFILE_ARRAY_NUM, NAME_LEN_MAX, ';');

    if (egsTimeProfileCheckLeasePrefetch(num, dataList, &leasePrefetchResult))
    {
        if (FALSE == leasePrefetchResult ||
            (TRUE == leasePrefetchResult && !egsTimeProfileHasNonLeaseSegment(num, dataList)))
        {
            return leasePrefetchResult;
        }
    }

    i = 0;
    memset(&profileInfo, 0, sizeof(egsProfileInfo_t));

    while(i < num)
    {
        periodCheck = FALSE;
        if (strstr(dataList[i], "T:") && 0 == strncasecmp(dataList[i], "T:", strlen("T:")))
        {
            uStrSafeCopy(cronString, NAME_LEN_MAX, dataList[i]+strlen("T:"));
            if (OK == egsCronConversion(cronString, &profileInfo))
            {
                periodCheck = TRUE;
            }
        }
        else if (strstr(dataList[i], "T1:") && 0 == strncasecmp(dataList[i], "T1:", strlen("T1:")))
        {
            uStrSafeCopy(cronString, NAME_LEN_MAX, dataList[i]+strlen("T1:"));
            if (OK == egsTimeSyncopation(cronString, TRUE))
            {
                return TRUE;
            }
        }
        else if (egsProfileInfoGetByName(dataList[i], &profileInfo, -1)==IM_TABLE_SUCCESS)
        {
            periodCheck = TRUE;
        }

        if (TRUE == periodCheck)
        {
            if (EGS_PROFILE_REPAT_LEASE == profileInfo.type)
            {
                i++;
                continue;
            }
            if (egsTimeProfileSectionTypeSelect(&profileInfo))
            {
                return TRUE;
            }
            else
            {
                logDebug(egsProfileLogName, "%s [%s] Not valid time \n", __FUNCTION__, dataList[i]); 
            }
        }
        i++;
    }
    return FALSE;
}

