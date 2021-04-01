/**
 *@file accessProfile.c
 *@brief 访问权限数据库相关操作
 *@author Candy
 *@date 2020-03-30
 */

#include "egsDbApi.h"
#include "egsApi.h"

#include "logApi.h"
#include "storageApi.h"
#include "uString.h"
#include "uMem.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

STATIC char *egsProfileLogName = "egs.accessProfile";

/**
 * @brief 获取访问权限个数
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsProfileListTotalGet()
{
    int32_t ret = -1;

    ret = sDbGetRowsTotal(sDbPtr, EGS_PROFILE_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsProfileLogName, "egsProfileListTotalGet error.");
        return ERROR;
    }
    
    return ret;
}

/**
 * @brief 根据ID获取信息
 * @param id
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
egsAccessResult_e egsProfileInfoGetById(int32_t id, egsProfileInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t i = 0;
    
    if (NULL == info)
    {
        logError(egsProfileLogName, "param error.");
        return EGS_ACCESS_INVALID_INFO;
    }
        
    status = sDbGetRow(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, id, &column, &columnValueList);
    if (OK != status || EGS_PROFILE_COLUMN_NUM != column || NULL == columnValueList)
    {
        if (columnValueList)
        {
            uFree(columnValueList);
        }
        logError(egsProfileLogName, "sDbGetRow error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    for (i = 0; i < column; i++)
    {
        if (0 == strcasecmp(EGS_ITEM_PROFILE_ID, columnValueList[i].columnName))
        {
            info->id = atoi(columnValueList[i].columnValue);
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
    }
    
    uFree(columnValueList);
    
    return EGS_ACCESS_EXEC_SUCCESS;
}

/**
 * @brief 更新权限信息
 * @param info 要更新的信息
 * @param id
 * @return 返回更新结果
 */
egsAccessResult_e egsProfileInfoSetById(egsProfileInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    
    if (NULL == info)
    {
        logError(egsProfileLogName, "egsProfileInfoSetById param error.");
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    column = EGS_PROFILE_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsProfileLogName, "egsProfileInfoSetById uMalloc error.");
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_NAME);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_DATE);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->date);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_STIME);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%s", info->sTime);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ETIME);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%s", info->eTime);

    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, info->id, column, columnValueList);
    sDbEndTransaction(sDbPtr);

    uFree(columnValueList);
    
    if (OK != status)
    {
        logError(egsProfileLogName, "egsProfileInfoSetById error.");

        return EGS_ACCESS_EXEC_ERROR;
    }
    
    return EGS_ACCESS_EXEC_SUCCESS;
    
}

/*加数据库*/
STATIC egsAccessResult_e egsProfileInfoAdd(egsProfileInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;

    if (NULL == info)
    {
        logError(egsProfileLogName, "egsProfileInfoAdd: param error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    maxNums = EGS_PROFILE_LIST_NUMS_MAX;
    curNums = egsProfileListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(egsProfileLogName, "%s: profile list full, total=[%d].\n", __FUNCTION__, curNums);
        return EGS_ACCESS_FULL;
    }

    column = EGS_PROFILE_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsProfileLogName, "egsProfileInfoAdd: columnValueList uMalloc error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_NAME);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_DATE);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->date);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_STIME);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%s", info->sTime);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ETIME);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%s", info->eTime);
    
    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(egsProfileLogName, "egsProfileInfoAdd error.");
        uFree(columnValueList);
        sDbEndTransaction(sDbPtr);
        return EGS_ACCESS_EXEC_ERROR;
    }
    
    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(egsProfileLogName, "egsProfileInfoAdd add success id=[%d].", ret);
    
    return ret;
    
}

int egsProfileHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char extraHeaderInfo[100] = {0};
    char strLength[32] = {0};
    char fileExten[12] = {0};

    logDebug(egsProfileLogName, "%s.", __FUNCTION__);
    if (NULL == query)
    {
        logError(egsProfileLogName, "%s: param error.", __FUNCTION__);
    }
    
    if (strstr(query, "csv"))
    {
        uStrSafeCopy(fileExten, 12, "csv");
    }
    else
    {
        return 0;
    }

    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=accessProfile.%s", fileExten);
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);
    /*
    send data
    */
    mtHttpSendMsgBody(socket, "0", strlen("0"));

    return 0;
}


