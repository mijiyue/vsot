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


STATIC char *egsQrCodeLogName = "egs.QrCode";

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
        logError(egsQrCodeLogName, "%s error.", __FUNCTION__);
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
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_ISSUING);
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsQrCodeLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsQrCodeLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsQrCodeLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

int32_t egsQrCodeGetIDByRefId(char *refId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL==refId || strlen(refId)==0)
    {
        logWarn(egsQrCodeLogName, "%s: param error.", __FUNCTION__);
        return id;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsQrCodeLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return id;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsQrCodeLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_QRCODE_ID, searchResult.result[i]))
        {
            id = atoi(searchResult.result[column+i]);
            break;
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return id;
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
        logWarn(egsQrCodeLogName, "%s: param error.", __FUNCTION__);
        return id;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_CARDNUMBER);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", cardNumberStr);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsQrCodeLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return id;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsQrCodeLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_QRCODE_ID, searchResult.result[i]))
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
        logWarn(egsQrCodeLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_CARDNUMBER);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", cardNumber);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsQrCodeLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return ERROR;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsQrCodeLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_QRCODE_REF_ID, searchResult.result[i]))
        {
            uStrSafeCopy(refIdStr,EGS_BUFFER_LEN_128_BYTES,searchResult.result[column+i]);
            break;
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return OK;
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsQrCodeInfoGetByIndex(int32_t rowIndex, egsQrCodeInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(egsQrCodeLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_ISSUING);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsQrCodeLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (EGS_QRCODE_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(egsQrCodeLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_QRCODE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_QRCODE_REF_ID, searchResult.result[i]))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_QRCODE_CARDNUMBER, searchResult.result[i]))
        {
            snprintf(info->cardNumber, sizeof(info->cardNumber), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_QRCODE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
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
 * @brief 根据refId获取二维码信息
 * @param refId 
 * @param info 保存获取到的信息，可以为NULL
 * @return 错误码
 */
imTableExecResult_e egsQrCodeInfoGetByRefId(char *refId, egsQrCodeInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_QRCODE_COLUMN_NUM != searchResult.column)
    {
        logError(egsQrCodeLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsQrCodeLogName, "%s: get num=0\n", __FUNCTION__);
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
        
        if (0 == strcasecmp(EGS_ITEM_QRCODE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_QRCODE_REF_ID, searchResult.result[i]))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_QRCODE_CARDNUMBER, searchResult.result[i]))
        {
            snprintf(info->cardNumber, sizeof(info->cardNumber), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_QRCODE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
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
 * @brief 根据卡号获取二维码信息
 * @param refId 
 * @param info 保存获取到的信息，可以为NULL
 * @return 错误码
 */
imTableExecResult_e egsQrCodeInfoGetByCardNumber(char *cardNumber, egsQrCodeInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_CARDNUMBER);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", cardNumber);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_QRCODE_COLUMN_NUM != searchResult.column)
    {
        logError(egsQrCodeLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsQrCodeLogName, "%s: get num=0\n", __FUNCTION__);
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
        
        if (0 == strcasecmp(EGS_ITEM_QRCODE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_QRCODE_REF_ID, searchResult.result[i]))
        {
            snprintf(info->refId, sizeof(info->refId), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_QRCODE_CARDNUMBER, searchResult.result[i]))
        {
            snprintf(info->cardNumber, sizeof(info->cardNumber), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_QRCODE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}

imTableExecResult_e egsQrCodeInfoAdd(egsQrCodeInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;

    if (NULL == info)
    {
        logError(egsQrCodeLogName, "%s: param error.",__FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    if (strlen(info->cardNumber) == 0)
    {
        logError(egsQrCodeLogName, "%s: cardNumber empty.",__FUNCTION__);
        return IM_TABLE_NAME_EMPTY;
    }

    if (info->issuingTime == 0)
    {
        info->issuingTime = time(NULL);
    }

    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_QRCODE_NUMS);
    curNums = egsQrCodeListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(egsQrCodeLogName, "%s: qrCode list full, total=[%d].\n", __FUNCTION__, curNums);
        return IM_TABLE_FULL;
    }

    column = EGS_QRCODE_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsQrCodeLogName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_REF_ID);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->refId);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_CARDNUMBER);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->cardNumber);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_ISSUING);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        logError(egsQrCodeLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(egsQrCodeLogName, "[%s] add success id=[%d]."
                                    "refId = [%s] cardNumber = [%s] issuingTime = [%d]",
                                __FUNCTION__,ret,
                                    info->refId,info->cardNumber,info->issuingTime);
    
    return ret;
    
}

/**
 * @brief 根据数据库索引更新二维码信息
 * @param info 要更新的二维码信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsQrCodeInfoSetById(egsQrCodeInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    
    if (NULL == info)
    {
        logError(egsQrCodeLogName, "%s param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }
    
    column = EGS_QRCODE_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsQrCodeLogName, "%s uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_REF_ID);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->refId);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_CARDNUMBER);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->cardNumber);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_ISSUING);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->issuingTime);

    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(sDbPtr);
    
    if (OK != status)
    {
        logError(egsQrCodeLogName, "egsQrCodeInfoSetById error.");

        return IM_TABLE_ERROR;
    }
    logInfo(egsQrCodeLogName, "[%s] refId = [%s] cardNumber = [%s] issuingTime = [%d]",
                        __FUNCTION__,info->refId,info->cardNumber,info->issuingTime);     
    return IM_TABLE_SUCCESS;
    
}

/**
 * @brief 删除所有的信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsQrCodeInfoDelAll()
{
    status_t status = ERROR;
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_QRCODE_TABLE_NAME_STR);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsQrCodeLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    logInfo(egsQrCodeLogName, "%s OK.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除指定的二维码信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsQrCodeInfoDelById(int32_t id)
{
    status_t status = ERROR;
    int32_t ret = -1;

    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_QRCODE_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsQrCodeLogName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    logInfo(egsQrCodeLogName, "%s id=[%d]OK.", __FUNCTION__, id);
    return status; 
}
