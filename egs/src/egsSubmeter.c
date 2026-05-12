#include "egsDbApi.h"
#include "egsApi.h"
#include "egsUtils.h"
#include "imUtils.h"
#include "logApi.h"
#include "storageApi.h"
#include "uString.h"
#include "uMem.h"
#include "mtHttp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "configApi.h"
#include "curl_client.h"
#include "sqlite3.h"

STATIC char *egsSubmeterLogName = "egs.Submeter";

/**
 * @brief 获取卡列表里面的总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsCardListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sDbPtr, EGS_CARD_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsSubmeterLogName, "egsCardListTotalGet error.");
        return 0;
    }
    
    return ret;
}

sDbResult_t *egsCardInfoSearch(int32_t limitNums, int32_t offset)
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
        logInfo(egsSubmeterLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_CARD_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
    
}

/**
 * @brief 根据卡号获取卡信息
 * @param cardId 卡号
 * @param cardInfo 保存获取到的卡信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsCardInfoGetByCardId(char *cardId, egsSummaryInfo_t *cardInfo, int32_t exceptId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    subSearchInfo_t *subSearchInfo= NULL;
    status_t status = ERROR;

    if (NULL == cardId)
    {
        logError(egsSubmeterLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_CARDID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", cardId);

    if (exceptId != -1)
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        if (NULL == subSearchInfo)
        {
            vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
            return IM_TABLE_ERROR;
        }
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_NOT_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ID);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", exceptId);
        searchInfo.subSearch = subSearchInfo;
    }

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status)
    {
        logError(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (0 == searchResult.row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == cardInfo)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_SUCCESS;
    }
    egsSummaryGetListToInfo(searchResult, cardInfo);
    
    sDbFreeResult(sDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}

/**
 * @brief 根据用户ID获取信息
 * @param bluetoothUsrId 卡号
 * @param cardInfo 保存获取到的卡信息，可以为NULL
 * @param exceptId 此id不匹配，-1 无效
 * @return 如果获取成功，返回卡的数据库索引，否则返回错误原因
 */
imTableExecResult_e egsBluetoothInfoGetById(char *bluetoothUsrId, egsSummaryInfo_t *cardInfo, int32_t exceptId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    subSearchInfo_t *subSearchInfo= NULL;
    status_t status = ERROR;

    if(NULL == sDbPtr)
    {
        logError(egsSubmeterLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL == bluetoothUsrId)
    {
        logError(egsSubmeterLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_BLUETOOTH_USR_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", bluetoothUsrId);

    if (exceptId != -1)
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        if (NULL == subSearchInfo)
        {
            vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
            return IM_TABLE_ERROR;
        }
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_NOT_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ID);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", exceptId);
        searchInfo.subSearch = subSearchInfo;
    }

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status)
    {
        logError(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (0 == searchResult.row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == cardInfo)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_SUCCESS;
    }
    egsSummaryGetListToInfo(searchResult, cardInfo);
    
    sDbFreeResult(sDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}

/*密码相关接口*/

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
        logError(egsSubmeterLogName, "%s error.", __FUNCTION__);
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
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ISSUING);
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsSubmeterLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    status = sDbSearch(sDbPtr, EGS_PWD_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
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
    int32_t offset = 0;

    if (NULL==location || strlen(location)==0)
    {
        logError(egsSubmeterLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }
	
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_LOCATION);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", location);
    searchInfo.limitNums = 1;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_AND;
    subSearchInfo->type = TYPE_NOT_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NUMBER);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", "");
    searchInfo.subSearch = subSearchInfo;

    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status || EGS_SUMMARY_COLUMN_NUM != searchResult.column)
    {
        logError(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == number)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_SUCCESS;
    }
    column = searchResult.column;

    offset += snprintf(number, size, "%s", searchResult.result[column+13]);
    snprintf(number+offset, size, "|%s", searchResult.result[column+14]);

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
imTableExecResult_e egsRemotePwdInfoGet(char *pwd, char *number, egsSummaryInfo_t *pwdInfo, int32_t exceptId)
{
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    char* num;
    bool_t ret = FALSE;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column, row;
    int32_t i, j;
	    
    if (NULL==pwd || NULL==number)
    {
        logError(egsSubmeterLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD);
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
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD_TYPE);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", EGS_PWD_REMOTE);
    subSearchInfo->brackets = BRACKET_TYPE_LEFT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, "(");
    searchInfo.subSearch = subSearchInfo;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_OR;
    subSearchInfo->type = TYPE_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD_TYPE);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", EGS_PWD_LOCAL_AND_REMOTE);
    subSearchInfo->brackets = BRACKET_TYPE_RIGHT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, ")");
    searchInfo.subSearch->next = subSearchInfo;

    /*number*/
    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_AND;
    subSearchInfo->type = TYPE_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NUMBER);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", number);
    subSearchInfo->brackets = BRACKET_TYPE_LEFT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, "(");
    searchInfo.subSearch->next->next = subSearchInfo;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_OR;
    subSearchInfo->type = TYPE_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NUMBER);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", "");
    subSearchInfo->brackets = BRACKET_TYPE_RIGHT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, ")");
    searchInfo.subSearch->next->next->next = subSearchInfo;

    if (exceptId != -1)
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        if (NULL == subSearchInfo)
        {
            egsSubSearchInfoFree(searchInfo.subSearch);
            vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
            return IM_TABLE_ERROR;
        }
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_NOT_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ID);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", exceptId);
        searchInfo.subSearch->next->next->next->next = subSearchInfo;
    }
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status || EGS_SUMMARY_COLUMN_NUM != searchResult.column)
    {
        logError(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == pwdInfo)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_SUCCESS;
    }

    egsSummaryGetListToInfo(searchResult, pwdInfo);
	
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
imTableExecResult_e egsLocalPwdInfoGet(char *pwd, egsSummaryInfo_t *pwdInfo, int32_t exceptId)
{
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL==pwd)
    {
        logError(egsSubmeterLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD);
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
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD_TYPE);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", EGS_PWD_LOCAL);
    subSearchInfo->brackets = BRACKET_TYPE_LEFT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, "(");
    searchInfo.subSearch = subSearchInfo;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    if (NULL == subSearchInfo)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
        vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
        return IM_TABLE_ERROR;
    }
    subSearchInfo->subType = SUB_TYPE_OR;
    subSearchInfo->type = TYPE_EQUAL;
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD_TYPE);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", EGS_PWD_LOCAL_AND_REMOTE);
    subSearchInfo->brackets = BRACKET_TYPE_RIGHT;
    uStrSafeCopy(subSearchInfo->bracketValue, MAX_DB_BRACKET_LEN, ")");
    searchInfo.subSearch->next = subSearchInfo;

    if (exceptId != -1)
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        if (NULL == subSearchInfo)
        {
            egsSubSearchInfoFree(searchInfo.subSearch);
            vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
            return IM_TABLE_ERROR;
        }
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_NOT_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ID);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", exceptId);
        searchInfo.subSearch->next->next = subSearchInfo;
    }
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status || EGS_SUMMARY_COLUMN_NUM != searchResult.column)
    {
        logError(egsSubmeterLogName, "%s: sDbSearch ..error '%s' '%d'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid", searchResult.column);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == pwdInfo)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_SUCCESS;
    }
    
    egsSummaryGetListToInfo(searchResult, pwdInfo);
    
    sDbFreeResult(sDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}


/*二维码接口*/
/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t egsQrCodeListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sDbPtr, EGS_QRCODE_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsSubmeterLogName, "%s error.", __FUNCTION__);
        return 0;
    }
    
    return ret;
}

sDbResult_t *egsQrCodeInfoSearch(int32_t limitNums, int32_t offset)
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
        logInfo(egsSubmeterLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

int32_t egsQrCodeGetIDByCardNumber(char *cardNumberStr)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = -1;

    if (NULL==cardNumberStr || strlen(cardNumberStr)==0)
    {
        logWarn(egsSubmeterLogName, "%s: param error.", __FUNCTION__);
        return id;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_QR_NUMBER);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", cardNumberStr);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return id;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsSubmeterLogName, "%s: result error column %d row %d.", 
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

int32_t egsQrCodeGetRefIdByCardNumber(char *cardNumber,char *refIdStr)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL==cardNumber || strlen(cardNumber)==0 || refIdStr == NULL)
    {
        logWarn(egsSubmeterLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_QR_NUMBER);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", cardNumber);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return ERROR;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsSubmeterLogName, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sDbPtr, &searchResult);
        return ERROR;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_ITEM_PERSON_REF_ID, searchResult.result[i]))
        {
            uStrSafeCopy(refIdStr,EGS_BUFFER_LEN_128_BYTES,searchResult.result[column+i]);
            break;
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return OK;
}


/**
 * @brief 根据卡号获取二维码信息
 * @param refId 
 * @param info 保存获取到的信息，可以为NULL
 * @return 错误码
 */
imTableExecResult_e egsQrCodeInfoGetByCardNumber(char *cardNumber, egsSummaryInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_QR_NUMBER);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", cardNumber);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_SUMMARY_COLUMN_NUM != searchResult.column)
    {
        logError(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == info)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_INVALID_INFO;
    }

    egsSummaryGetListToInfo(searchResult, info);
    sDbFreeResult(sDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}


/*人员*/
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
        logError(egsSubmeterLogName, "%s error.", __FUNCTION__);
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
        logInfo(egsSubmeterLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_PERSON_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 * @brief 获取列表里面的总数目
 * @param void
 * @return 返回获取到的数目
 */
int32_t egsFaceListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sDbPtr, EGS_FACE_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsSubmeterLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR ;
    }
    
    return ret;
}

sDbResult_t *egsFaceInfoSearch(int32_t limitNums, int32_t offset)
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
        logInfo(egsSubmeterLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_FACE_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
    
}
status_t egsFaceFeatureLoadBySqlStr()
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;
    char sql[EGS_BUFFER_LEN_128_BYTES] = {0};

    if (!sDbPtr)
    {
        return ERROR;
    }
    snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", EGS_TABLE_NAME_STR, EGS_ITEM_PERSON_ISSUING);

    sDbBeginTransaction(sDbPtr);

    result = sqlite3_prepare_v2(sDbPtr->db, sql, strlen(sql), &stmt, NULL);

    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(egsSubmeterLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        sDbEndTransaction(sDbPtr);
        return ERROR;
    }
    else
    {
        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            egsSummaryInfo_t info = {0};
            const char* msg = NULL;

            info.faceId = sqlite3_column_int64(stmt, EGS_ITEM_PERSON_FACEID_DB_NUM);
            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_FEATURE_DB_NUM);
            snprintf(info.featurePath, sizeof(info.featurePath), "%s", msg);

            egsFaceFeatureLoad(info.faceId, info.featurePath);
        }

    }
    sqlite3_finalize(stmt);
    stmt = NULL;
    sDbEndTransaction(sDbPtr);
    return OK;
}
/**
 * @brief 根据faceid获取人脸信息
 * @param faceId 
 * @param info 保存获取到的信息，可以为NULL
 * @return 错误码
 */
imTableExecResult_e egsFaceInfoGetByFaceId(uint64_t faceId, egsSummaryInfo_t *info, int32_t exceptId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    subSearchInfo_t *subSearchInfo= NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if(faceId == 0)
    {
        return IM_TABLE_ERROR;
    }
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_FACEID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%llu", faceId);
    if (exceptId != -1)
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        if (NULL == subSearchInfo)
        {
            vSotDebug(egsSubmeterLogName, "subSearchInfo uMalloc error.");
            return IM_TABLE_ERROR;
        }
        
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_NOT_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ID);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", exceptId);
        searchInfo.subSearch = subSearchInfo;
    }
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (searchInfo.subSearch)
    {
        egsSubSearchInfoFree(searchInfo.subSearch);
    }
    if (OK != status || EGS_SUMMARY_COLUMN_NUM != searchResult.column)
    {
        logError(egsSubmeterLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    if (0 == searchResult.row)
    {
        logInfo(egsSubmeterLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }
    if (NULL == info)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_INVALID_INFO;
    }
    egsSummaryGetListToInfo(searchResult, info);
    sDbFreeResult(sDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}
/**
 * @brief 删除图片以及特征值,并通知device移除
 * @param id 指定数据库id的图片信息 ，如果为-1 表示删除全部
 * @return OK/ERROR
 */
status_t egsFacePicRemove(int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t i = 0;
    int32_t j = 0;
    int32_t total = 0;
    sDbResult_t *searchResult = NULL;
    int64_t tempTime = 0;
    int32_t ret = -1;
    uint64_t faceId = 0;

    logInfo(egsSubmeterLogName, "%s id=[%d] delete.", __FUNCTION__, id);
    if (id != -1)
    {
        status = sDbGetRow(sDbPtr, EGS_TABLE_NAME_STR, id, &column, &columnValueList);
        if (OK != status || EGS_SUMMARY_COLUMN_NUM != column || NULL == columnValueList)
        {
            if (columnValueList)
            {
                uFree(columnValueList);
            }
            logInfo(egsSubmeterLogName, "%s id=[%d] sDbGetRow error.", __FUNCTION__, id);
            return IM_TABLE_ERROR;
        }

        for (i = 0; i < column; i++)
        {
            if (0 == strcasecmp(EGS_ITEM_PERSON_FACEID, columnValueList[i].columnName))
            {
                ret = egsFaceDel(strtoull(columnValueList[i].columnValue, NULL, 0));
                logInfo(egsSubmeterLogName, "%s delete face id = %ld.", __FUNCTION__, columnValueList[i].columnValue);
            }
            else if (0 == strcasecmp(EGS_ITEM_PERSON_PICTURE, columnValueList[i].columnName))
            {
                remove(columnValueList[i].columnValue);
                logInfo(egsSubmeterLogName, "%s delete picture path = %s.", __FUNCTION__, columnValueList[i].columnValue);
            }
            else if (0 == strcasecmp(EGS_ITEM_PERSON_FEATURE, columnValueList[i].columnName))
            {
                remove(columnValueList[i].columnValue);
                logInfo(egsSubmeterLogName, "%s delete feature path = %s.", __FUNCTION__, columnValueList[i].columnValue);
            }
        }
        
        uFree(columnValueList);
    }
    else
    {
        total = egsSummaryListTotalGet();
        if (total == 0)
        {
            return IM_TABLE_NUMBER_EMPTY;
        }

        while (i < total)
        {
            searchResult = egsSummaryInfoSearch(100, i);
            if (searchResult)
            {
                if (searchResult->row <= 0)
                {
                    logError(egsSubmeterLogName, "%s: search row failed.", __FUNCTION__);
                    egsSearchResultFree(searchResult);
                    ret = IM_TABLE_ERROR;
                    break;
                }
                
                for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                {
                    faceId = strtoull(searchResult->result[j+EGS_ITEM_PERSON_FACEID_DB_NUM], NULL, 0);
                    if (faceId > 0)
                    {
                        egsFaceDel(faceId);
                        remove(searchResult->result[j+EGS_ITEM_PERSON_PICTURE_DB_NUM]);
                        remove(searchResult->result[j+EGS_ITEM_PERSON_FEATURE_DB_NUM]);
                    }
                }
                i += searchResult->row;
                egsSearchResultFree(searchResult);
            }
            else 
            {
                ret = IM_TABLE_ERROR;
                break;
            }
        }
    }
    return ret;
}

/**
 * @brief 仅删除 summary 中 EGS_SOURCE >= 100 的人脸图与特征
 */
status_t egsFacePicRemoveSourceServer(void)
{
    int32_t i = 0;
    int32_t j = 0;
    int32_t total = 0;
    sDbResult_t *searchResult = NULL;
    int32_t ret = -1;
    uint64_t faceId = 0;
    int32_t rowSource = 0;
    const char *refIdStr = NULL;

    logInfo(egsSubmeterLogName, "%s.", __FUNCTION__);

    total = egsSummaryListTotalGet();
    if (total == 0)
    {
        return IM_TABLE_NUMBER_EMPTY;
    }

    while (i < total)
    {
        searchResult = egsSummaryInfoSearch(100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0)
            {
                logError(egsSubmeterLogName, "%s: search row failed.", __FUNCTION__);
                egsSearchResultFree(searchResult);
                ret = IM_TABLE_ERROR;
                break;
            }

            for (j = searchResult->column; j < (searchResult->row + 1) * (searchResult->column); j += searchResult->column)
            {
                if (NULL == searchResult->result[j + EGS_ITEM_PERSON_SOURCE_DB_NUM])
                {
                    continue;
                }
                rowSource = atoi(searchResult->result[j + EGS_ITEM_PERSON_SOURCE_DB_NUM]);
                if (rowSource < (int)EGS_SOURCE_MANUAL_HTTPAPI)
                {
                    continue;
                }

                faceId = strtoull(searchResult->result[j + EGS_ITEM_PERSON_FACEID_DB_NUM], NULL, 0);
                if (faceId > 0)
                {
                    egsFaceDel(faceId);
                    remove(searchResult->result[j + EGS_ITEM_PERSON_PICTURE_DB_NUM]);
                    remove(searchResult->result[j + EGS_ITEM_PERSON_FEATURE_DB_NUM]);
                }
            }
            i += searchResult->row;
            egsSearchResultFree(searchResult);
        }
        else
        {
            ret = IM_TABLE_ERROR;
            break;
        }
    }

    return (IM_TABLE_ERROR == ret) ? ERROR : OK;
}

/**
 * @brief 获取整合列表里面的人脸总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsSummaryListTypeTotalGet(int32_t *faceNum, int32_t *cardNum, int32_t *pwdNum, int32_t *qrNumber)
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;
    char sql[EGS_BUFFER_LEN_128_BYTES] = {0};

    if (!sDbPtr)
    {
        return 0;
    }
    snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC;", EGS_TABLE_NAME_STR, EGS_ITEM_PERSON_ISSUING);

    result = sqlite3_prepare_v2(sDbPtr->db, sql, strlen(sql), &stmt, NULL);

    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(egsSubmeterLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        sDbEndTransaction(sDbPtr);
        return 0;
    }
    else
    {
        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            uint64_t faceid = 0;
            const char* msg = NULL;
            faceid = sqlite3_column_int64(stmt, EGS_ITEM_PERSON_FACEID_DB_NUM);
            if (faceid > 0 && faceNum)
            {
                *faceNum += 1;
            }
            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_CARDID_DB_NUM);
            if (strlen(msg) > 0 && cardNum)
            {
                *cardNum += 1;
            }
            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_PWD_DB_NUM);
            if (strlen(msg) > 0 && pwdNum)
            {
                *pwdNum += 1;
            }
            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_QR_NUMBER_DB_NUM);
            if (strlen(msg) > 0 && qrNumber)
            {
                *qrNumber += 1;
            }
        }

    }
    sqlite3_finalize(stmt);
    stmt = NULL;
    sDbEndTransaction(sDbPtr);
    return OK;  
}