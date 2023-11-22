#include "egsDbApi.h"
#include "egsApi.h"

#include "logApi.h"
#include "storageApi.h"
#include "uString.h"
#include "uMem.h"
#include "osaSystem.h"
#include "egsUtils.h"
#include "egsMain.h"
#include "imUtils.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <sys/time.h>
#include "vSotConfigItem.h"
#include "configApi.h"
#include "sqlite3.h"

#define EGS_HTTP_SEND_SIZE  (sizeof(egsFaceInfo_t) * (EGS_HTTP_SEND_NUM + 4))
#define EGS_HTTP_SEND_NUM   100
#define EGS_HTTP_EXPORT_FACELIST_NUM_MAX     30

STATIC char *egsFaceLogName = "egs.face";

/**
 * @brief 删除图片以及特征值,并通知device移除
 * @param id 指定数据库id的图片信息 ，如果为-1 表示删除全部
 * @return OK/ERROR
 */
STATIC status_t egsFacePicRemove(int32_t id)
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
    logInfo(egsFaceLogName, "%s id=[%d] delete.", __FUNCTION__, id);
    if (id != -1)
    {
        status = sDbGetRow(sDbPtr, EGS_FACE_TABLE_NAME_STR, id, &column, &columnValueList);
        if (OK != status || EGS_FACE_COLUMN_NUM != column || NULL == columnValueList)
        {
            if (columnValueList)
            {
                uFree(columnValueList);
            }
            logInfo(egsFaceLogName, "%s id=[%d] sDbGetRow error.", __FUNCTION__, id);
            return IM_TABLE_ERROR;
        }

        for (i = 0; i < column; i++)
        {
            if (0 == strcasecmp(EGS_ITEM_FACE_FACEID, columnValueList[i].columnName))
            {
                ret = egsFaceDel(strtoull(columnValueList[i].columnValue, NULL, 0));
                logInfo(egsFaceLogName, "%s delete face id = %ld.", __FUNCTION__, columnValueList[i].columnValue);
            }
            else if (0 == strcasecmp(EGS_ITEM_FACE_PICTURE, columnValueList[i].columnName))
            {
                remove(columnValueList[i].columnValue);
                logInfo(egsFaceLogName, "%s delete picture path = %s.", __FUNCTION__, columnValueList[i].columnValue);
            }
            else if (0 == strcasecmp(EGS_ITEM_FACE_FEATURE, columnValueList[i].columnName))
            {
                remove(columnValueList[i].columnValue);
                logInfo(egsFaceLogName, "%s delete feature path = %s.", __FUNCTION__, columnValueList[i].columnValue);
            }
        }
        
        uFree(columnValueList);
    }
    else
    {
        total = egsFaceListTotalGet();
        if (total == 0)
        {
            return IM_TABLE_NUMBER_EMPTY;
        }

        while (i < total)
        {
            searchResult = egsFaceInfoSearch(100, i);
            if (searchResult)
            {
                if (searchResult->row <= 0)
                {
                    logError(egsFaceLogName, "%s: search row failed.", __FUNCTION__);
                    egsSearchResultFree(searchResult);
                    ret = IM_TABLE_ERROR;
                    break;
                }
                
                for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                {
                    faceId = strtoull(searchResult->result[j+6], NULL, 0);
                    egsFaceDel(faceId);
                    remove(searchResult->result[j+7]);
                    remove(searchResult->result[j+8]);
                }
            }
            
            i += searchResult->row;
            egsSearchResultFree(searchResult);
        }
    }
    return ret;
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
        logError(egsFaceLogName, "%s error.", __FUNCTION__);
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
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_ISSUING);
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsFaceLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_FACE_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsFaceLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(egsFaceLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
    
}

sDbResult_t *egsFaceInfoQuery(char *value,int32_t *total,int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));

    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_NAME);
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_NAME);

    searchInfo.type = TYPE_ANY_LIKE;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s",value);
    searchInfo.sort = SORT_ASC;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsFaceLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_FACE_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsFaceLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }

    *total = searchResult->row;
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;

    memset(searchResult, 0, sizeof(searchResult));
    status = sDbSearch(sDbPtr, EGS_FACE_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsFaceLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    logDebug(egsFaceLogName, "%s: total = %d\n", __FUNCTION__,*total);
    if (0 == searchResult->row)
    {
        logInfo(egsFaceLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
    
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsFaceInfoGetByIndex(int32_t rowIndex, egsFaceInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(egsFaceLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_ISSUING);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_FACE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsFaceLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (EGS_FACE_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(egsFaceLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_FACE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_STATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_TIMES, searchResult.result[i]))
        {
            info->times = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_RELAY, searchResult.result[i]))
        {
            info->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_PROFILE, searchResult.result[i]))
        {
            snprintf(info->profile, sizeof(info->profile), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_FACEID, searchResult.result[i]))
        {
            info->faceId = strtoull(searchResult.result[column+i], NULL, 0);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_PICTURE, searchResult.result[i]))
        {
            snprintf(info->picturePath, sizeof(info->picturePath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_FEATURE, searchResult.result[i]))
        {
            snprintf(info->featurePath, sizeof(info->featurePath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_REF_ID, searchResult.result[i]))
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

int32_t egsFaceGetIDByRefId(char *refId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if (NULL==refId || strlen(refId)==0)
    {
        logWarn(egsFaceLogName, "%s: param error.", __FUNCTION__);
        return id;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_FACE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsFaceLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return id;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsFaceLogName, "%s: result error column %d row %d.", 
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
        
        if (0 == strcasecmp(EGS_ITEM_FACE_ID, searchResult.result[i]))
        {
            id = atoi(searchResult.result[column+i]);
            break;
        }
    }
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return id;
}

/**
 * @brief 根据refId获取人脸信息
 * @param refId 
 * @param info 保存获取到的信息，可以为NULL
 * @return 错误码
 */
imTableExecResult_e egsFaceInfoGetByRefId(char *refId, egsFaceInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_FACE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_FACE_COLUMN_NUM != searchResult.column)
    {
        logError(egsFaceLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsFaceLogName, "%s: get num=0\n", __FUNCTION__);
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
        
        if (0 == strcasecmp(EGS_ITEM_FACE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_STATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_TIMES, searchResult.result[i]))
        {
            info->times= atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_RELAY, searchResult.result[i]))
        {
            info->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_PROFILE, searchResult.result[i]))
        {
            snprintf(info->profile, sizeof(info->profile), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_FACEID, searchResult.result[i]))
        {
            info->faceId = strtoull(searchResult.result[column+i], NULL, 0);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_PICTURE, searchResult.result[i]))
        {
            snprintf(info->picturePath, sizeof(info->picturePath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_FEATURE, searchResult.result[i]))
        {
            snprintf(info->featurePath, sizeof(info->featurePath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_REF_ID, searchResult.result[i]))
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
 * @brief 根据卡号获取人脸信息
 * @param faceId 
 * @param info 保存获取到的信息，可以为NULL
 * @return 错误码
 */
imTableExecResult_e egsFaceInfoGetByFaceId(uint64_t faceId, egsFaceInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_FACEID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%llu", faceId);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_FACE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_FACE_COLUMN_NUM != searchResult.column)
    {
        logError(egsFaceLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsFaceLogName, "%s: get num=0\n", __FUNCTION__);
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
        
        if (0 == strcasecmp(EGS_ITEM_FACE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_STATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_TIMES, searchResult.result[i]))
        {
            info->times= atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_RELAY, searchResult.result[i]))
        {
            info->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_PROFILE, searchResult.result[i]))
        {
            snprintf(info->profile, sizeof(info->profile), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_FACEID, searchResult.result[i]))
        {
            info->faceId = strtoull(searchResult.result[column+i], NULL, 0);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_PICTURE, searchResult.result[i]))
        {
            snprintf(info->picturePath, sizeof(info->picturePath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_FEATURE, searchResult.result[i]))
        {
            snprintf(info->featurePath, sizeof(info->featurePath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_REF_ID, searchResult.result[i]))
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
 * @brief 添加人脸信息
 * @param info 要添加的人脸信息
 * @return 错误码
 */
imTableExecResult_e egsFaceInfoAdd(egsFaceInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;
    struct timeval second;

    if (NULL == info)
    {
        logError(egsFaceLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_FACE_NUMS);
    curNums = egsFaceListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(egsFaceLogName, "%s: face list full, total=[%d].\n", __FUNCTION__, curNums);
        return IM_TABLE_FULL;
    }

    if (info->issuingTime == 0)
    {
        info->issuingTime = time(NULL);
    }

    if (info->faceId == 0)
    {
        gettimeofday(&second,NULL);
        info->faceId = (uint64_t)(second.tv_sec) * 1000 + (int64_t)(second.tv_usec / 1000);
    }
    else
    {
    }

    if (0 == strlen(info->refId))
    {
        snprintf(info->refId, sizeof(info->refId), "%lld", info->faceId);
    }

    if (egsFaceAdd(info->faceId, info->picturePath) == OK)
    {
        sprintf(info->featurePath ,"%s/%llu", EGS_FEATURE_PATH, info->faceId);
        logDebug(egsFaceLogName, "%s add to device success. feature=[%s]", __FUNCTION__, info->featurePath);
    }
    else
    {
        ret = IM_TABLE_INVALID_FACE;
        logError(egsFaceLogName, "%s add to device failed id=[%d].", __FUNCTION__, ret);
        return ret;
    }

    column = EGS_FACE_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsFaceLogName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_STATUS);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_ISSUING);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_TIMES);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->times);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_RELAY);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->relay);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_PROFILE);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->profile);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_FACEID);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%llu", info->faceId);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_PICTURE);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->picturePath);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_FEATURE);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->featurePath);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_NAME);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_SOURCE);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_REF_ID);
    snprintf(columnValueList[10].columnValue, URL_LEN_MAX, "%s", info->refId);
    
    //sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_FACE_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(egsFaceLogName, "%s error.", __FUNCTION__);
        uFree(columnValueList);
        //sDbEndTransaction(sDbPtr);
        return IM_TABLE_ERROR;
    }

    info->id = ret;
    //sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    
    logInfo(egsFaceLogName, "[%s] add success id=[%d]."
                                "faceName = [%s] faceStatus = [%d] faceId = [%llu] "
                                "faceSource = [%d] faceRefid = [%s] faceTime = [%d] "
                                "facePicturePath = [%s] faceFeaturePath = [%s] faceIssuingTime = [%d]",
                            __FUNCTION__,ret,
                                info->name,info->status,info->faceId,
                                info->source,info->refId,info->times,
                                info->picturePath,info->featurePath,info->issuingTime);
    
    return IM_TABLE_SUCCESS;
    
}

/**
 * @brief 根据数据库索引更新人脸信息
 * @param info 要更新的人脸信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsFaceInfoSetById(egsFaceInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    
    if (NULL == info)
    {
        logError(egsFaceLogName, "%s param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    column = EGS_FACE_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsFaceLogName, "%s uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_STATUS);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_ISSUING);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_TIMES);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->times);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_RELAY);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->relay);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_PROFILE);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->profile);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_FACEID);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%llu", info->faceId);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_PICTURE);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->picturePath);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_FEATURE);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->featurePath);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_NAME);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_SOURCE);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_REF_ID);
    snprintf(columnValueList[10].columnValue, URL_LEN_MAX, "%s", info->refId);

    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_FACE_TABLE_NAME_STR, id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(sDbPtr);
    
    if (OK != status)
    {
        logError(egsFaceLogName, "egsCardInfoSetById error.");

        return IM_TABLE_ERROR;
    }
    logInfo(egsFaceLogName, "[%s] faceName = [%s] faceStatus = [%d] faceId = [%llu] "
                                "faceSource = [%d] faceRefid = [%s] faceTime = [%d] "
                                "facePicturePath = [%s] faceFeaturePath = [%s] faceIssuingTime = [%d]",
                        __FUNCTION__,info->name,info->status,info->faceId,
                                info->source,info->refId,info->times,
                                info->picturePath,info->featurePath,info->issuingTime);
    return IM_TABLE_SUCCESS;
    
}

imTableExecResult_e egsFaceInfoGetById(int32_t id, egsFaceInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info)
    {
        return IM_TABLE_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", id);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_FACE_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_FACE_COLUMN_NUM != searchResult.column)
    {
        logError(egsFaceLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsFaceLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(EGS_ITEM_FACE_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_STATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_ISSUING, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_TIMES, searchResult.result[i]))
        {
            info->times= atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_RELAY, searchResult.result[i]))
        {
            info->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_PROFILE, searchResult.result[i]))
        {
            snprintf(info->profile, sizeof(info->profile), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_FACEID, searchResult.result[i]))
        {
            info->faceId = strtoull(searchResult.result[column+i], NULL, 0);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_PICTURE, searchResult.result[i]))
        {
            snprintf(info->picturePath, sizeof(info->picturePath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_FEATURE, searchResult.result[i]))
        {
            snprintf(info->featurePath, sizeof(info->featurePath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_NAME, searchResult.result[i]))
        {
            snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(EGS_ITEM_FACE_REF_ID, searchResult.result[i]))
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
 * @brief 删除所有的人脸信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsFaceInfoDelAll()
{
    status_t status = ERROR;

    egsFacePicRemove(-1);
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_FACE_TABLE_NAME_STR);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsFaceLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    logInfo(egsFaceLogName, "%s OK.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除指定的人脸信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsFaceInfoDelById(int32_t id)
{
    status_t status = ERROR;
    int32_t ret = -1;

    ret = egsFacePicRemove(id);
    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_FACE_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsFaceLogName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    logInfo(egsFaceLogName, "%s id=[%d] delete OK.", __FUNCTION__, id);
    return ret; 
}


STATIC int32_t egsFaceInfoToStr(char* data, int32_t index, egsFaceInfo_t* info)
{
    int32_t len = 0;
    char timeStr[64] = {0};
    char picture1[FILE_NAME_LEN_MAX];
    char *str = NULL;

    if (NULL == data || NULL == info || index >= EGS_HTTP_SEND_SIZE)
    {
        return 0;
    }

    imTimetoStr(timeStr, info->issuingTime, sizeof(timeStr));

    memset(picture1, 0, sizeof(picture1));
    str = uStrReverseChr(info->picturePath, '/');
    if (str)
    {
        uStrSafeCopy(picture1, FILE_NAME_LEN_MAX, str+1);
    }
    len += sprintf(data + index, "%s,%s,%d,%d,%s,%s,%s\n",info->name,egsTableStatusStrGet(info->status),info->times,
                                                            info->relay,info->profile,picture1,timeStr);

    return len;
}

status_t egsFaceFeatureLoadBySqlStr()
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;
    char sql[EGS_BUFFER_LEN_128_BYTES] = {0};

    snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", EGS_FACE_TABLE_NAME_STR, EGS_ITEM_FACE_ISSUING);

    sDbBeginTransaction(sDbPtr);

    result = sqlite3_prepare_v2(sDbPtr->db, sql, strlen(sql), &stmt, NULL);

    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(egsFaceLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        sDbEndTransaction(sDbPtr);
        return ERROR;
    }
    else
    {
        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            egsFaceInfo_t info = {0};
            const char* msg = NULL;

            info.faceId = sqlite3_column_int64(stmt, EGS_ITEM_FACE_FACEID_DB_NUM);
            msg = sqlite3_column_text(stmt, EGS_ITEM_FACE_FEATURE_DB_NUM);
            snprintf(info.featurePath, sizeof(info.featurePath), "%s", msg);

            egsFaceFeatureLoad(info.faceId, info.featurePath);
        }

    }
    sqlite3_finalize(stmt);
    stmt = NULL;
    sDbEndTransaction(sDbPtr);
    return OK;
}

STATIC status_t egsFaceHttpExportBySqlStr(const char* sql, uint32_t sqlLen, FILE *file)
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;

    if ((NULL == sql || 0 == strlen(sql)) ||(NULL == file || (NULL == sDbPtr->db)))
    {
        return ERROR;
    }

    sDbBeginTransaction(sDbPtr);

    result = sqlite3_prepare_v2(sDbPtr->db, sql, sqlLen, &stmt, NULL);

    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(egsFaceLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        sDbEndTransaction(sDbPtr);
        return ERROR;
    }
    else
    {
        int32_t num = 0, len = 0;
        char* data = NULL;
        char extraHeaderInfo[256] = {0};

        data = (char*)uMalloc(EGS_HTTP_SEND_SIZE);

        if (NULL == data)
        {
            logError(egsFaceLogName, "%s: data malloc error.", __FUNCTION__);
            sDbEndTransaction(sDbPtr);
            return ERROR;
        }

        memset(data, 0, EGS_HTTP_SEND_SIZE);

        len = 0;

        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            egsFaceInfo_t info = {0};
            const char* msg = NULL;

            info.id = sqlite3_column_int(stmt, EGS_ITEM_FACE_ID_DB_NUM);
            info.status = sqlite3_column_int(stmt, EGS_ITEM_FACE_STATUS_DB_NUM);
            info.issuingTime = sqlite3_column_int(stmt, EGS_ITEM_FACE_ISSUING_DB_NUM);
            info.times = sqlite3_column_int(stmt, EGS_ITEM_FACE_TIMES_DB_NUM);
            info.relay = sqlite3_column_int(stmt, EGS_ITEM_FACE_RELAY_DB_NUM)+1;

            msg = sqlite3_column_text(stmt, EGS_ITEM_FACE_PROFILE_DB_NUM);
            snprintf(info.profile, sizeof(info.profile), "%s", msg);

            info.faceId = sqlite3_column_int64(stmt, EGS_ITEM_FACE_FACEID_DB_NUM);

            msg = sqlite3_column_text(stmt, EGS_ITEM_FACE_PICTURE_DB_NUM);
            snprintf(info.picturePath, sizeof(info.picturePath), "%s", msg);

            msg = sqlite3_column_text(stmt, EGS_ITEM_FACE_FEATURE_DB_NUM);
            snprintf(info.featurePath, sizeof(info.featurePath), "%s", msg);

            msg = sqlite3_column_text(stmt, EGS_ITEM_FACE_NAME_DB_NUM);
            snprintf(info.name, sizeof(info.name), "%s", msg);

            info.source = sqlite3_column_int64(stmt, EGS_ITEM_FACE_SOURCE_DB_NUM);

            msg = sqlite3_column_text(stmt, EGS_ITEM_FACE_REF_ID_DB_NUM);
            snprintf(info.refId, sizeof(info.refId), "%s", msg);

            len += egsFaceInfoToStr(data, len, &info);
            num++;
            if (EGS_HTTP_SEND_NUM - 1 <= num)
            {
                fwrite(data, 1, len, file);
                len = 0;
                num = 0;
                memset(data, 0, EGS_HTTP_SEND_NUM);   
            }
            else
            {
                //do nothing
            }
        }
        sqlite3_finalize(stmt);
        stmt = NULL;
        sDbEndTransaction(sDbPtr);
        if (0 < len)
        {
            fwrite(data, 1, len, file);
        }

        uFree(data);
        data = NULL;
    }

    return OK;
}

int egsFaceHttpExport(int32_t socket, const char *clientIp, char *query)
{
    FILE *file = NULL;
    int32_t Len=0,size;
    char extraHeaderInfo[1024] = {0};
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    char sql[EGS_BUFFER_LEN_128_BYTES] = {0};

    logDebug(egsFaceLogName, "%s.", __FUNCTION__);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/faceList.csv", EGS_PICTURE_FACE_PATH);

    file = fopen(filePath, "w+");
    if (file == NULL)
    {
        logError(egsFaceLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
        return 0;
    }

    Len = sprintf(extraHeaderInfo, "%c%c%cName,Mode,Times,Relay,Period,Picture,Issuing Time\n",0xEF,0xBB,0xBF);
    size = fwrite(extraHeaderInfo, 1, Len, file);
    if (size != Len)
    {
        logError(egsFaceLogName, "%s: write file error.", __FUNCTION__);
        fclose(file);
        remove(filePath);
        return 0;
    }

    snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", EGS_FACE_TABLE_NAME_STR, EGS_ITEM_FACE_ISSUING);

    if(OK != egsFaceHttpExportBySqlStr(sql, strlen(sql), file))
    {
        logError(egsFaceLogName, "%s: search error.", __FUNCTION__);
    }

    fclose(file);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/face.tar", EGS_PICTURE_FACE_PATH);
 
    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "tar -cf %s -C %s .", filePath, EGS_PICTURE_FACE_PATH);
    vSystem(cmd);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/faceList.csv", EGS_PICTURE_FACE_PATH);
    remove(filePath);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/face.tar", EGS_PICTURE_FACE_PATH);
    
    file = fopen(filePath, "r");
    if (file == NULL)
    {
        logError(egsFaceLogName, "%s: tar file open error.", __FUNCTION__);
        remove(filePath);
        return 0;
    }

    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=faceList.tar");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);
    
    Len = fread(extraHeaderInfo, 1, 512, file);
    while (Len > 0)
    {
        mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
        Len = fread(extraHeaderInfo, 1, 512, file);
    }

    fclose(file);
    remove(filePath);

    mtHttpSendMsgBody(socket, "0", strlen("0"));
    return 0;
}

int32_t egsFaceHttpSelectExport(int32_t socket, const char *clientIp, char *query,char *selectItem)
{
    FILE *file = NULL;
    int32_t i=0,Len=0,size,num;
    egsFaceInfo_t info;
    imTableExecResult_e res = 0;
    char extraHeaderInfo[1024] = {0};
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    char selectList[EGS_HTTP_EXPORT_FACELIST_NUM_MAX][8];
    char timeStr[80];
    char picture[FILE_NAME_LEN_MAX];
    char tarPath[FILE_NAME_LEN_MAX];
    char *str = NULL;

    logDebug(egsFaceLogName, "%s selectItem = [%s].", __FUNCTION__,selectItem);
    
    num = uStrListGet(selectItem, selectList, EGS_HTTP_EXPORT_FACELIST_NUM_MAX, 8, ';');
    if(0 == num)
    {
        return ERROR;
    }
    sprintf(tarPath,"%s/selectItemFile",EGS_PICTURE_FACE_PATH);
    if(0 == access(tarPath,F_OK))
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "rm -rf %s",tarPath);
        vSystem(cmd);
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mkdir %s",tarPath);
        vSystem(cmd);
    }
    else
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mkdir %s",tarPath);
        vSystem(cmd);
    }
    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/faceList.csv", tarPath);

    file = fopen(filePath, "w+");
    if (file == NULL)
    {
        logError(egsFaceLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
        return OK;
    }

    Len = sprintf(extraHeaderInfo, "%c%c%cName,Mode,Times,Relay,Period,Picture,Issuing Time\n",0xEF,0xBB,0xBF);
    size = fwrite(extraHeaderInfo, 1, Len, file);
    if (size != Len)
    {
        logError(egsFaceLogName, "%s: write file error.", __FUNCTION__);
        fclose(file);
        remove(filePath);
        return OK;
    }

    while (num > i)
    {
        memset(&info, 0, sizeof(egsFaceInfo_t));
        res = egsFaceInfoGetById(atoi(selectList[i]), &info);
        if (IM_TABLE_SUCCESS == res)
        {
            imTimetoStr(timeStr, info.issuingTime, sizeof(timeStr));
            memset(picture, 0, sizeof(picture));
            str = uStrReverseChr(info.picturePath, '/');

            if (str)
            {

                uStrSafeCopy(picture, FILE_NAME_LEN_MAX, str+1);
            }

            Len = sprintf(extraHeaderInfo, "%s,%s,%d,%d,%s,%s,%s\n",info.name, egsTableStatusStrGet(info.status),info.times,(info.relay)+1, info.profile, picture, timeStr);
            size = fwrite(extraHeaderInfo, 1, Len, file);
            if (size != Len)
            {
                logError(egsFaceLogName, "%s: write file error.", __FUNCTION__);
                fclose(file);
                remove(filePath);
                return OK;
            }

            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd,"cp %s/%s %s",EGS_PICTURE_FACE_PATH,picture,tarPath);
            vSystem(cmd);
            i++;

        }
        else
        {
            logError(egsFaceLogName, "%s: search error.", __FUNCTION__);
            break;
        }
        
    }
    fclose(file);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/face.tar.gz", tarPath);

    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "tar -czf %s -C %s .", filePath, tarPath);
    vSystem(cmd);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/faceList.csv", tarPath);
    remove(filePath);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/face.tar.gz", tarPath);

    file = fopen(filePath, "r");
    if (file == NULL)
    {
        logError(egsFaceLogName, "%s: tar file open error.", __FUNCTION__);
        remove(filePath);
        return OK;
    }

    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=faceList.tar.gz");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);

    Len = fread(extraHeaderInfo, 1, 256, file);
    while (Len > 0)
    {
        mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
        Len = fread(extraHeaderInfo, 1, 256, file);
    }
 
    fclose(file);
    remove(filePath);

    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "rm -rf %s",tarPath);
    vSystem(cmd);

    mtHttpSendMsgBody(socket, "0", strlen("0"));

    return OK;
}

status_t egsFaceUploadByUrl(char *url, char *user, char *password)
{
    FILE *file = NULL;
    char extraHeaderInfo[1024] = {0};
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    char timeStr[80];
    char mode[40];
    char picture[FILE_NAME_LEN_MAX];
    int32_t total=0,i=0,j=0,Len=0,size;
    char *str = NULL;
    sDbResult_t *searchResult = NULL;
    int32_t fd,writeLen;

    logDebug(egsFaceLogName, "%s.", __FUNCTION__);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/faceList.csv", EGS_PICTURE_FACE_PATH);

    file = fopen(filePath, "w+");
    if (file == NULL)
    {
        logError(egsFaceLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
        return ERROR;
    }

    Len = sprintf(extraHeaderInfo, "%c%c%cName,Mode,Times,Relay,Period,Picture,Issuing Time\n",0xEF,0xBB,0xBF);
    size = fwrite(extraHeaderInfo, 1, Len, file);
    if (size != Len)
    {
        logError(egsFaceLogName, "%s: write file error.", __FUNCTION__);
        fclose(file);
        remove(filePath);
        return ERROR;
    }

    total = egsFaceListTotalGet();
    while(i < total)
    {
        searchResult = egsFaceInfoSearch(100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0)
            {
                logError(egsFaceLogName, "%s: search row failed.", __FUNCTION__);
                egsSearchResultFree(searchResult);
                break;
            }
            
            for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {
                uStrSafeCopy(mode, sizeof(mode), egsTableStatusStrGet(atoi(searchResult->result[j+1])));
                imTimetoStr(timeStr, atoi(searchResult->result[j+2]), sizeof(timeStr));
                memset(picture, 0, sizeof(picture));
                str = uStrReverseChr(searchResult->result[j+7], '/');
                if (str)
                {
                    uStrSafeCopy(picture, FILE_NAME_LEN_MAX, str+1);
                }
                Len = sprintf(extraHeaderInfo, "%s,%s,%d,%d,%s,%s,%s\n",searchResult->result[j+9], mode, atoi(searchResult->result[j+3]), atoi(searchResult->result[j+4])+1, searchResult->result[j+5], picture, timeStr);
                size = fwrite(extraHeaderInfo, 1, Len, file);
                if (size != Len)
                {
                    logError(egsFaceLogName, "%s: write file error.", __FUNCTION__);
                    fclose(file);
                    remove(filePath);
                    egsSearchResultFree(searchResult);
                    return ERROR;
                }
            }
            i += searchResult->row;
            egsSearchResultFree(searchResult);
        }
        else
        {
            logError(egsFaceLogName, "%s: search error.", __FUNCTION__);
            break;
        }
    }

    fclose(file);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/face.tar.gz", EGS_PICTURE_FACE_PATH);
    
    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "tar -czf %s -C %s .", filePath, EGS_PICTURE_FACE_PATH);
    vSystem(cmd);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/faceList.csv", EGS_PICTURE_FACE_PATH);
    remove(filePath);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/face.tar.gz", EGS_PICTURE_FACE_PATH);
    
    file = fopen(filePath, "r");
    if (file == NULL)
    {
        logError(egsFaceLogName, "%s: tar file open error.", __FUNCTION__);
        remove(filePath);
        return ERROR;
    }

    fd = curlClientWriteOpen(url, 10, user, password, NULL, NULL, NULL, NULL);
    if (fd < 0)
    {
        logError(egsFaceLogName, "%s: open failed.", __FUNCTION__);
        fclose(file);
        remove(filePath);
        return ERROR;
    }

    Len = fread(extraHeaderInfo, 1, 256, file);
    while (Len > 0)
    {
        writeLen = uSocketSafeWriteData(fd, extraHeaderInfo, Len);
        if (writeLen != Len)
        {
            fclose(file);
            close(fd);
            remove(filePath);
            return ERROR;
        }
        Len = fread(extraHeaderInfo, 1, 256, file);
    }

    fclose(file);
    close(fd);
    remove(filePath);

    logInfo(egsFaceLogName, "%s: finish ", __FUNCTION__);
    return OK;
}


void egsFaceInfoShow(egsFaceInfo_t *info)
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
    printf("-> status=%d\n", info->status);
    printf("-> issuingTime=%s\n", timeStr);
    printf("-> times=%d\n", info->times);
    printf("-> relay=%d\n", info->relay);
    printf("-> profile=%s\n", info->profile);
    printf("-> faceId=%llu\n", info->faceId);
    printf("-> picturePath=%s\n", info->picturePath);
    printf("-> featurePath=%s\n", info->featurePath);
    printf("-> name=%s\n", info->name);
}

void egsCurFaceInfoPrint()
{
    int total = egsFaceListTotalGet();
    int i = 0;
    egsFaceInfo_t info;
    
    printf("================FaceInfo==================\n");
    printf("-> total=%d\n", total);
    if (total > 0)
    {
        while (i < total)
        {
            memset(&info, 0, sizeof(egsFaceInfo_t));
            if (egsFaceInfoGetByIndex(i, &info) == IM_TABLE_SUCCESS)
            {
                egsFaceInfoShow(&info);
            }
            i++;
        }
    }
}
imTableExecResult_e egsFaceUpdateInsertInit(sqlite3_stmt **stmt)
{
    int32_t result = -1;
    char sqlStr[EGS_BUFFER_LEN_256_BYTES] = {0};
    snprintf(sqlStr,EGS_BUFFER_LEN_128_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?,?);",
                                    EGS_FACE_TABLE_NAME_STR,EGS_ITEM_FACE_STATUS,EGS_ITEM_FACE_ISSUING,EGS_ITEM_FACE_TIMES,
                                    EGS_ITEM_FACE_RELAY,EGS_ITEM_FACE_PROFILE,EGS_ITEM_FACE_FACEID,EGS_ITEM_FACE_PICTURE,
                                    EGS_ITEM_FACE_FEATURE,EGS_ITEM_FACE_NAME,EGS_ITEM_FACE_SOURCE,EGS_ITEM_FACE_REF_ID);
    result = sqlite3_prepare_v2(sDbPtr->db, sqlStr, strlen(sqlStr), stmt, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(*stmt);
        logError(egsFaceLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    return IM_TABLE_SUCCESS;
}
imTableExecResult_e egsFaceUpdateInsertProcess(sqlite3_stmt* stmt,char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos)
{
    struct timeval second;
    int32_t res;
    uint64_t faceId;
    imTableExecResult_e ret = IM_TABLE_ERROR;
    char refId[EGS_COMMENT_MAX_LEN];
    char picturePath[FILE_PATH_LEN_MAX];
    char featurePath[FILE_PATH_LEN_MAX];
    uint8_t relay = -1;
    
    if(NULL == stmt || NULL == itemArray || NULL == itemPos)
    {
        return ret;
    }

    gettimeofday(&second,NULL);
    faceId = (uint64_t)(second.tv_sec) * 1000 + (int64_t)(second.tv_usec / 1000);

    if(itemPos[EGS_ITEM_POS_CARD_REF_ID])
    {
        snprintf(refId, sizeof(refId), "%lld",faceId);
    }
    else
    {
        snprintf(refId, sizeof(refId), "%s","");
    }
    snprintf(picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_FACE_PICTURE]]);
    if (egsFaceAdd(faceId,picturePath) == OK)
    {
        sprintf(featurePath,"%s/%llu", EGS_FEATURE_PATH, faceId);
        logDebug(egsFaceLogName, "%s add to device success. feature=[%s]", __FUNCTION__,featurePath);
    }
    else
    {
        remove(picturePath);
        logWarn(egsFaceLogName, "%s: add faile error=%d.", __FUNCTION__, IM_TABLE_INVALID_FACE);
        return ret;
    }

    relay = atoi(itemArray[itemPos[EGS_ITEM_POS_FACE_RELAY]]);
    if (relay <= 0 || relay > RELAY_ALL)
    {
        relay = RELAY_1;
    }
    else
    {
        relay -= 1;
    }
    
    sqlite3_bind_int(stmt, EGS_ITEM_FACE_STATUS_DB_NUM, egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_FACE_STATUS]]));/*sql语句的第1个问号*/
    sqlite3_bind_int(stmt, EGS_ITEM_FACE_ISSUING_DB_NUM, time(NULL));/*sql语句的第2个问号*/
    sqlite3_bind_int(stmt, EGS_ITEM_FACE_TIMES_DB_NUM, atoi(itemArray[itemPos[EGS_ITEM_POS_FACE_TIMES]]));/*sql语句的第3个问号*/
    sqlite3_bind_int(stmt, EGS_ITEM_FACE_RELAY_DB_NUM, relay);
    sqlite3_bind_text(stmt, EGS_ITEM_FACE_PROFILE_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_FACE_PROFILE]], strlen(itemArray[itemPos[EGS_ITEM_POS_FACE_PROFILE]]), NULL);
    sqlite3_bind_int64(stmt, EGS_ITEM_FACE_FACEID_DB_NUM, faceId);
    sqlite3_bind_text(stmt, EGS_ITEM_FACE_PICTURE_DB_NUM, picturePath, strlen(picturePath), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_FACE_FEATURE_DB_NUM, featurePath, strlen(featurePath), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_FACE_NAME_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_FACE_NAME]], strlen(itemArray[itemPos[EGS_ITEM_POS_FACE_NAME]]), NULL);
    sqlite3_bind_int(stmt, EGS_ITEM_FACE_SOURCE_DB_NUM, EGS_SOURCE_FILE_WEB);
    sqlite3_bind_text(stmt, EGS_ITEM_FACE_REF_ID_DB_NUM, refId, strlen(refId), NULL);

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
    logDebug(egsFaceLogName, "%s add res = [%d]", __FUNCTION__, res);
    return ret;
}
imTableExecResult_e egsFaceUpdateInsertDestroy(sqlite3_stmt* stmt)
{
    if(stmt != NULL)
    {
        sqlite3_finalize(stmt);
        stmt = NULL;
        return IM_TABLE_SUCCESS;
    }
    logError(egsFaceLogName, "%s: sqlite3 finalize error.", __FUNCTION__);
    return IM_TABLE_ERROR;
}