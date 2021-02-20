/**
 *@file accessUsr.c
 *@brief 访问列表数据库相关的实现
 *@author Candy
 *@date 2020-03-30
 */

#include "egsDbApi.h"
#include "egsApi.h"

#include "logApi.h"
#include "storageApi.h"
#include "uString.h"
#include "uMem.h"
#include "pfmApi.h"
#include "pfmContact.h"
#include "mtHttp.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define EGS_AEECSS_USER_TABLE_NAME_STR  "accessUser"
#define EGS_ACCESS_USER_COLUMN_NUM  14
#define EGS_ACCESS_USER_LIST_NUMS_MAX  2000
#define EGS_ACCESS_USER_TABLE_NUMS_MAX  25

#define EGS_USER_INT_ID         "ID"
#define EGS_USER_INT_PROFILE    "profile"
#define EGS_USER_INT_SOURCE     "source"
#define EGS_USER_INT_DOUBLEAUTH "doubleAuth"
#define EGS_USER_INT_ISSUING    "issuing"
#define EGS_USER_CHAR_NAME      "userName"
#define EGS_USER_CHAR_DEPART    "department"
#define EGS_USER_CHAR_NUMBER    "number"
#define EGS_USER_CHAR_SECNUMBER "secNumber"
#define EGS_USER_CHAR_SUBNUMBER "subNumber"
#define EGS_USER_CHAR_PASSWORD  "password"
#define EGS_USER_CHAR_OTHER     "other"
#define EGS_USER_INT_CARDSTATUS "status"
#define EGS_USER_CHAR_CARDID    "cardId"

typedef enum
{
    ACCESS_SEARCH_NUMBER,
    ACCESS_SEARCH_SECNUMBER,
    ACCESS_SEARCH_SUBNUMBER,
    ACCESS_SEARCH_CARDID,
    
}accessSearchType_e;

STATIC char *accessUsrLogName = "egs.accessUsr";
STATIC egsSearchResult_t *exportSearchResult = NULL;

/**
 * @brief 获取访问列表的总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t accessUsrListTotalGet()
{
    int32_t ret = -1;

    ret = sDbGetRowsTotal(sDbPtr, EGS_AEECSS_USER_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(accessUsrLogName, "accessUsrListTotalGet error.");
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
egsAccessResult_e accessUsrInfoGetByIndex(int32_t rowIndex, accessUsrInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(accessUsrLogName, "%s: param error.", __FUNCTION__);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_USER_INT_ISSUING);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_AEECSS_USER_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(accessUsrLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_EXEC_ERROR;
    }

    if (EGS_ACCESS_USER_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(accessUsrLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_USER_INT_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
            id = info->id;
        }
        else if (0 == strcasecmp(EGS_USER_INT_PROFILE, searchResult.result[i]))
        {
            info->profileId = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_INT_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_INT_DOUBLEAUTH, searchResult.result[i]))
        {
            info->doubleAuth = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_INT_CARDSTATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_INT_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_NAME, searchResult.result[i]))
        {
            snprintf(info->userName, sizeof(info->userName), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_DEPART, searchResult.result[i]))
        {
            snprintf(info->department, sizeof(info->department), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_NUMBER, searchResult.result[i]))
        {
            snprintf(info->number, sizeof(info->number), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_SECNUMBER, searchResult.result[i]))
        {
            snprintf(info->secNumber, sizeof(info->secNumber), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_SUBNUMBER, searchResult.result[i]))
        {
            snprintf(info->subNumber, sizeof(info->subNumber), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_PASSWORD, searchResult.result[i]))
        {
            snprintf(info->accessCode, sizeof(info->accessCode), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_CARDID, searchResult.result[i]))
        {
            snprintf(info->cardId, sizeof(info->cardId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_OTHER, searchResult.result[i]))
        {
            snprintf(info->otherInfo, sizeof(info->otherInfo), "%s", searchResult.result[column+i]);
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
egsSearchResult_t * getInfoBySearchType(egsSearchType_e searchType)
{
     searchInfo_t searchInfo;
     sDbResult_t *searchResult;
     status_t status = ERROR;
     
     memset(&searchInfo, 0, sizeof(searchInfo_t));
     searchInfo.type = searchType;
     uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
     searchInfo.sort = SORT_ASC;
     uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_USER_INT_ISSUING);
     searchInfo.limitNums = EGS_ACCESS_USER_TABLE_NUMS_MAX;
     
     searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
     if (NULL == searchResult)
     {
         logInfo(accessUsrLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
         return EGS_ACCESS_EXEC_ERROR;
     }
     status = sDbSearch(sDbPtr, EGS_AEECSS_USER_TABLE_NAME_STR, &searchInfo, searchResult);
     if (OK != status)
     {
         logInfo(accessUsrLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
             searchResult->erroMsg?searchResult->erroMsg:"param invalid");
         sDbFreeResult(sDbPtr, searchResult);
         return EGS_ACCESS_EXEC_ERROR;
     }
     return (egsSearchResult_t*)searchResult;
}


/**
 *@brief 释放由contactSearch函数返回的结构体
 *@param contactSearchResult contactSearch返回的结构体地址
 */
void freeSearchResult(egsSearchResult_t *searchResult, sDB *pb)
{
    if (NULL == searchResult)
    {
        logWarn(accessUsrLogName, "%s: param error\n", __FUNCTION__);
        return;
    }
    
    sDbFreeResult(sDbPtr, (sDbResult_t*)searchResult);

    uFree(searchResult);
    searchResult = NULL;
}

/**
 * @brief 根据号码获取访问列表信息
 * @param type 号码类型
 * @param number 号码
 * @param info 保存获取到的用户信息
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
STATIC egsAccessResult_e accessUsrInfoGetBySearchType(accessSearchType_e type, char *number, accessUsrInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;
    
    if (NULL==number || NULL==info)
    {
        logError(accessUsrLogName, "accessUsrInfoGetByNumbers param error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    switch(type)
    {
        case ACCESS_SEARCH_SECNUMBER:
        {
            uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_USER_CHAR_SECNUMBER);
            break;
        }
        case ACCESS_SEARCH_SUBNUMBER:
        {
            uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_USER_CHAR_SUBNUMBER);
            break;
        }
        case ACCESS_SEARCH_NUMBER:
        {
            uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_USER_CHAR_NUMBER);
            break;
        }
        case ACCESS_SEARCH_CARDID:
        {
            uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_USER_CHAR_CARDID);
            break;
        }
        default:
        {
            return EGS_ACCESS_EXEC_ERROR;
        }
    }
    
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", number);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_AEECSS_USER_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_ACCESS_USER_COLUMN_NUM != searchResult.column)
    {
        logError(accessUsrLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(accessUsrLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return EGS_ACCESS_NO_EXISTING;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_USER_INT_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
            id = info->id;
        }
        else if (0 == strcasecmp(EGS_USER_INT_PROFILE, searchResult.result[i]))
        {
            info->profileId = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_INT_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_INT_DOUBLEAUTH, searchResult.result[i]))
        {
            info->doubleAuth = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_INT_CARDSTATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_INT_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_NAME, searchResult.result[i]))
        {
            snprintf(info->userName, sizeof(info->userName), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_DEPART, searchResult.result[i]))
        {
            snprintf(info->department, sizeof(info->department), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_NUMBER, searchResult.result[i]))
        {
            snprintf(info->number, sizeof(info->number), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_SECNUMBER, searchResult.result[i]))
        {
            snprintf(info->secNumber, sizeof(info->secNumber), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_SUBNUMBER, searchResult.result[i]))
        {
            snprintf(info->subNumber, sizeof(info->subNumber), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_PASSWORD, searchResult.result[i]))
        {
            snprintf(info->accessCode, sizeof(info->accessCode), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_CARDID, searchResult.result[i]))
        {
            snprintf(info->cardId, sizeof(info->cardId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_USER_CHAR_OTHER, searchResult.result[i]))
        {
            snprintf(info->otherInfo, sizeof(info->otherInfo), "%s", searchResult.result[column+i]);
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
 * @brief 根据通话号码获取访问列表信息
 * @param number 号码
 * @param info 保存获取到的用户信息
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
egsAccessResult_e accessUsrInfoGetByCallNumber(char *number, accessUsrInfo_t *info)
{
    return accessUsrInfoGetBySearchType(ACCESS_SEARCH_NUMBER, number, info);
}

/**
 * @brief 根据位置号获取访问列表信息
 * @param number 号码
 * @param info 保存获取到的用户信息
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
egsAccessResult_e accessUsrInfoGetByPositionNumber(char *number, accessUsrInfo_t *info)
{
    return accessUsrInfoGetBySearchType(ACCESS_SEARCH_SUBNUMBER, number, info);
}

/**
 * @brief 根据卡号获取访问列表信息
 * @param cardId
 * @param info 保存获取到的用户信息
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
egsAccessResult_e accessUsrInfoGetByCardId(char *cardId, accessUsrInfo_t *info)
{
    return accessUsrInfoGetBySearchType(ACCESS_SEARCH_CARDID, cardId, info);
}

STATIC bool_t accessUsrInfoValidCheck(accessUsrInfo_t *curInfo)
{
    if (NULL == curInfo)
    {
        logError(accessUsrLogName, "accessUserInfoSameCheck param error.");
        return FALSE;
    }

    if (0==strlen(curInfo->cardId) && 0==strlen(curInfo->number))
    {
        return FALSE;
    }

    return TRUE;
}

STATIC bool_t accessUserInfoSameCheck(accessUsrInfo_t *curInfo)
{
    accessUsrInfo_t newInfo;
    egsAccessResult_e res = 0;
    
    if (NULL == curInfo)
    {
        logError(accessUsrLogName, "accessUserInfoSameCheck param error.");
        return FALSE;
    }

    memset(&newInfo, 0, sizeof(accessUsrInfo_t));
    if (strlen(curInfo->cardId) && accessUsrInfoGetByCardId(curInfo->cardId, &newInfo) > 0)
    {
        return TRUE;
    }
    else if (strlen(curInfo->number) && accessUsrInfoGetByCallNumber(curInfo->number, &newInfo) > 0)
    {
        return TRUE;
    }

    return FALSE;
    
}

/**
 * @brief 添加访问列表信息
 * @param info 要添加的用户信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
egsAccessResult_e accessUsrInfoAdd(accessUsrInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;

    if (NULL == info)
    {
        logError(accessUsrLogName, "accessUsrInfoAdd: param error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    if (FALSE == accessUsrInfoValidCheck(info))
    {
        logError(accessUsrLogName, "accessUsrInfoAdd invalid.");
        return EGS_ACCESS_INVALID_INFO;
    }

    maxNums = EGS_ACCESS_USER_LIST_NUMS_MAX;
    curNums = accessUsrListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(accessUsrLogName, "%s: card list full, total=[%d].\n", __FUNCTION__, curNums);
        return EGS_ACCESS_FULL;
    }

    if (TRUE == accessUserInfoSameCheck(info))
    {
        logInfo(accessUsrLogName, "%s: exiting.\n", __FUNCTION__);
        return EGS_ACCESS_EXISTING;
    }

    column = EGS_ACCESS_USER_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(accessUsrLogName, "accessUsrInfoAdd: columnValueList uMalloc error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_USER_INT_PROFILE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->profileId);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_USER_INT_SOURCE);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_USER_INT_DOUBLEAUTH);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->doubleAuth);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_USER_INT_CARDSTATUS);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_USER_INT_ISSUING);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_NAME);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->userName);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_DEPART);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->department);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_NUMBER);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->number);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_SECNUMBER);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%s", info->secNumber);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_SUBNUMBER);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%s", info->subNumber);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_PASSWORD);
    snprintf(columnValueList[10].columnValue, URL_LEN_MAX, "%s", info->accessCode);
    uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_CARDID);
    snprintf(columnValueList[11].columnValue, URL_LEN_MAX, "%s", info->cardId);
    uStrSafeCopy(columnValueList[12].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_OTHER);
    snprintf(columnValueList[12].columnValue, URL_LEN_MAX, "%s", info->otherInfo);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_AEECSS_USER_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(accessUsrLogName, "accessUsrInfoAdd error.");
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(accessUsrLogName, "accessUsrInfo add success id=[%d].", ret);
    
    return ret;
    
}

/**
 * @brief 根据数据库索引更新用户信息
 * @param info 要更新的卡信息
 * @param id
 * @return 返回更新结果
 */
egsAccessResult_e accessUsrInfoSetById(accessUsrInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    
    if (NULL == info)
    {
        logError(accessUsrLogName, "accessUsrInfoSetById param error.");
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    column = EGS_ACCESS_USER_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(accessUsrLogName, "accessUsrInfoSetById uMalloc error.");
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_USER_INT_PROFILE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->profileId);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_USER_INT_SOURCE);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_USER_INT_DOUBLEAUTH);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->doubleAuth);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_USER_INT_CARDSTATUS);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_USER_INT_ISSUING);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_NAME);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->userName);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_DEPART);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->department);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_NUMBER);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->number);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_SECNUMBER);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%s", info->secNumber);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_SUBNUMBER);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%s", info->subNumber);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_PASSWORD);
    snprintf(columnValueList[10].columnValue, URL_LEN_MAX, "%s", info->accessCode);
    uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_CARDID);
    snprintf(columnValueList[11].columnValue, URL_LEN_MAX, "%s", info->cardId);
    uStrSafeCopy(columnValueList[12].columnName, MAX_DB_ITEM_LEN, EGS_USER_CHAR_OTHER);
    snprintf(columnValueList[12].columnValue, URL_LEN_MAX, "%s", info->otherInfo);
    info->id = id;

    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_AEECSS_USER_TABLE_NAME_STR, info->id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(sDbPtr);
    
    if (OK != status)
    {
        logError(accessUsrLogName, "accessUsrInfoSetById error.");

        return EGS_ACCESS_EXEC_ERROR;
    }
    
    return EGS_ACCESS_EXEC_SUCCESS;
    
}

/**
 *@brief 生成contact CSV格式的数据
 *@param data 数据写入地址
 *@param len 数据最大长度
 *@return 生成的数据的长度
 */
static int32_t getEgsCsvData(int32_t sock, mtSendDataRequestCb egsSendDataCb, char *data, int32_t len)
{
    int32_t num = 0;
    int32_t fnum = 0;
    int32_t offset = 0;
    int32_t i = 0;
    char  *pData = NULL;
    
    if (NULL != data)
    {
        offset += snprintf(data, len-offset, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\n","userName","cardId","department","number","subNumber","secNumber","password","other","doubleAuth","issuing","source","profile","status");
    }
    
    pData = (char *)uMalloc(1024);

    if (NULL == pData)
    {
        logError(accessUsrLogName, "pData uMalloc Error!!!\n");
        return ERROR;
    }

    memset(pData, 0, 1024);

    snprintf(pData, MAX_SEARCH_RES_NUM, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\n","userName","cardId","department","number","subNumber","secNumber","password","other","doubleAuth","issuing","source","profile","status");

    if (egsSendDataCb && 0!=sock)
    {
        egsSendDataCb(sock, pData);
    }

   
   if(exportSearchResult != NULL)
   {
       freeSearchResult(exportSearchResult, NULL);
   }
   exportSearchResult = NULL;
  
   exportSearchResult = getInfoBySearchType(GET_EGS_INFO);

   memset(pData, 0, sizeof(pData));

   fnum = accessUsrListTotalGet();

   for(i=0; i<fnum; i++)
   {
       num = i * exportSearchResult->column;
       snprintf(pData, MAX_SEARCH_RES_NUM, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d\",\"%d\",\"%d\",\"%d\" \n", 
                   exportSearchResult->table[num+6], exportSearchResult->table[num+12], exportSearchResult->table[num+7],
                   exportSearchResult->table[num+8], exportSearchResult->table[num+9], exportSearchResult->table[num+10],
                   exportSearchResult->table[num+11], exportSearchResult->table[num+13], exportSearchResult->table[num+3],
                   atoi(exportSearchResult->table[num+5]), atoi(exportSearchResult->table[num+2]), atoi(exportSearchResult->table[num+1]),
                   atoi(exportSearchResult->table[num+4]));
       
       
       if (egsSendDataCb && 0!=sock)
       {
           egsSendDataCb(sock, pData);
       }

   }
   uFree(pData);
   pData = NULL;
   return 0;
}


static status_t HttpEgsSendData(int32_t sock, char *data)
{
    mtHttpSendMsgBody(sock, data, strlen(data));
}

int32_t HttpGetDataByFileName(int32_t sock, mtSendDataRequestCb egsSendDataCb, char *data, int32_t len, char *name)
{
    int32_t offset = 0;

    if (strstr(name, "csv"))
    {
        offset = getEgsCsvData(sock, egsSendDataCb, data, len);
    }
    else if (strstr(name, "vcf"))
    {
        
    }
    else if (strstr(name, "xml"))
    {
        
    }

    return offset;
}

int HttpGetAccessTableData(int32_t socket, const char *clientIp, char *query)
{
    char extraHeaderInfo[100] = {0};
    char strLength[32] = {0};
    char fileExten[12] = {0};

    logDebug(accessUsrLogName, "it is HttpGetAccessTableData.");
    if (NULL == query)
    {
        logError(accessUsrLogName, "HttpGetCttData: param error.");
        goto uploadError;
    }
    
    if (strstr(query, "csv"))
    {
        uStrSafeCopy(fileExten, 12, "csv");
    }
    else
    {
        goto uploadError;
    }

    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=accessList.%s", fileExten);
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);

    
    HttpGetDataByFileName(socket, (mtSendDataRequestCb)HttpEgsSendData, NULL, 0, query);

    mtHttpSendMsgBody(socket, "0", strlen("0"));
    return 1;
        
    uploadError:
        return 0;

    }

/**
 * @brief 删除所有访问列表信息
 * @param void
 * @return 返回执行结果
 */
egsAccessResult_e accessUsrInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_AEECSS_USER_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(accessUsrLogName, "accessUsrInfoDelAll error.");
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    
    return EGS_ACCESS_EXEC_SUCCESS;
}

/**
 * @brief 删除指定的用户信息
 * @param id
 * @return 返回执行结果
 */
egsAccessResult_e accessUsrInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_AEECSS_USER_TABLE_NAME_STR, id);
    if (OK != status)
    {
        logError(accessUsrLogName, "accessUsrInfoDelById id=[%d]error.", id);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    
    return EGS_ACCESS_EXEC_SUCCESS; 
}

