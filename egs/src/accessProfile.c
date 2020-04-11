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

#define EGS_PROFILE_LIST_NUMS_MAX  10
#define EGS_PROFILE_TABLE_NAME_STR  SDEV_TAB_LOCAL_DOORACCESS_NAME
#define EGS_PROFILE_COLUMN_NUM  6

#define EGS_PROFILE_INT_ID      "ID"
#define EGS_PROFILE_INT_ACTIVE  "active"
#define EGS_PROFILE_CHAR_NAME   "name"
#define EGS_PROFILE_CHAR_DATE   "date"
#define EGS_PROFILE_CHAR_STIME  "stime"
#define EGS_PROFILE_CHAR_ETIME  "etime"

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
        return ERROR;
    }
        
    status = sDbGetRow(sDbPtr, EGS_PROFILE_TABLE_NAME_STR, id, &column, &columnValueList);
    if (OK != status || EGS_PROFILE_COLUMN_NUM != column || NULL == columnValueList)
    {
        if (columnValueList)
        {
            uFree(columnValueList);
        }
        logError(egsProfileLogName, "sDbGetRow error.");
        return ERROR;
    }

    for (i = 0; i < column; i++)
    {
        if (0 == strcasecmp("ID", columnValueList[i].columnName))
        {
            info->id = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_PROFILE_INT_ACTIVE, columnValueList[i].columnName))
        {
            info->active = atoi(columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_PROFILE_CHAR_NAME, columnValueList[i].columnName))
        {
            uStrSafeCopy(info->name, sizeof(info->name), columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_PROFILE_CHAR_DATE, columnValueList[i].columnName))
        {
            uStrSafeCopy(info->date, sizeof(info->date), columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_PROFILE_CHAR_STIME, columnValueList[i].columnName))
        {
            uStrSafeCopy(info->sTime, sizeof(info->sTime), columnValueList[i].columnValue);
        }
        else if (0 == strcasecmp(EGS_PROFILE_CHAR_ETIME, columnValueList[i].columnName))
        {
            uStrSafeCopy(info->eTime, sizeof(info->eTime), columnValueList[i].columnValue);
        }
    }
    
    uFree(columnValueList);
    
    return OK;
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
    
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_PROFILE_INT_ACTIVE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->active);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_PROFILE_CHAR_NAME);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_PROFILE_CHAR_DATE);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%s", info->date);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_PROFILE_CHAR_STIME);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%s", info->sTime);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_PROFILE_CHAR_ETIME);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->eTime);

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

    column = EGS_PROFILE_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsProfileLogName, "egsProfileInfoAdd: columnValueList uMalloc error.");
        return EGS_ACCESS_EXEC_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_PROFILE_INT_ACTIVE);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->active);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_PROFILE_CHAR_NAME);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_PROFILE_CHAR_DATE);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%s", info->date);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_PROFILE_CHAR_STIME);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%s", info->sTime);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_PROFILE_CHAR_ETIME);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->eTime);
    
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

status_t egsProfileDbInit()
{
    egsProfileInfo_t info;
    int32_t maxSize = 0;
    int32_t i = 0;

    maxSize = EGS_PROFILE_LIST_NUMS_MAX;
    for (i=0; i<maxSize; i++)
    {
        memset(&info, 0, sizeof(egsProfileInfo_t));
        info.active = 0;
        uStrSafeCopy(info.sTime, sizeof(info.sTime), "00:00");
        uStrSafeCopy(info.eTime, sizeof(info.eTime), "00:00");

        egsProfileInfoAdd(&info);
    }

    return OK;
}

