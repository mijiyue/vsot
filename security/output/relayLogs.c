#include "relayLogs.h"
#include "egsApi.h"
#include "securityApi.h"
#include "sqlite3.h"
#include "logApi.h"
#include "imUtils.h"
#include "storageApi.h"
#include "egsUtils.h"
#include "storageReset.h"
#include "mtHttp.h"
#include "uString.h"
#include "uMem.h"
#include "vSotConfigItem.h"
#include "configApi.h"
#include "osaSystem.h"
#include "uParaUrl.h"
#include "imCtiActionUrl.h"
#include "nmApi.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/vfs.h>

#define RELAY_LOG_INODES_USED_RATIO     0.8         //userdata分区inodes节点使用超过80%后删除部分过人记录
#define RELAY_LOG_USED_SIZE_RATIO       0.8         //userdata分区使用超过80%后删除部分过人记录
#define RELAY_LOG_DELETE_NUM_MAX        100         //userdata分区使用超过80%后删除100条


STATIC char *relayLogsLogName = "relay.logs";
STATIC sDB *sRelayDbPtr = NULL;
STATIC ulist_t *sRelayLogList = NULL;

STATIC int systemPartitionSizeGet(char *path, uint64_t *totalSize, uint64_t *freeSize, double *inodesUsedRatio)
{
    struct statfs diskInfo;
    uint64_t blocksize = 0;
    int ret = ERROR;
    
    if (NULL == totalSize || NULL == freeSize || NULL == path)
    {
        return ERROR;
    }

    if (-1 != access(path, F_OK))
    {
        ret = statfs(path, &diskInfo);
        if (ret < 0)
        {
            return ret;
        }
        
        blocksize = diskInfo.f_bsize;                  //每个block里面包含的字节数
        
        *totalSize = blocksize * diskInfo.f_blocks;    //总的字节数
        *freeSize = blocksize * diskInfo.f_bfree;      //剩余的空间大小
        *inodesUsedRatio = 1.0 - ((double)diskInfo.f_ffree / (double)diskInfo.f_files);
    }
    else
    {
        logDebug(relayLogsLogName, "%s error, %s not exit.", __FUNCTION__, path);

    }

    return ret;
}
const char *egsOpenTypeStrGet(relayOpenType_e type)
{
    switch(type)
    {
        case RELAY_OPEN_TYPE_LOCALPWD:      return "Local";
        case RELAY_OPEN_TYPE_REMOTEPWD:     return "Remote";
        case RELAY_OPEN_TYPE_CARD:          return "Card";
        case RELAY_OPEN_TYPE_ACTIVE_URI:    return "Active URI";
        case RELAY_OPEN_TYPE_TR069:         return "TR069";
        case RELAY_OPEN_TYPE_WEB:           return "Web";
        case RELAY_OPEN_TYPE_INDOOR:        return "Indoor";
        case RELAY_OPEN_TYPE_TIMEOUT:       return "Timeout";
        case RELAY_OPEN_TYPE_FACE:          return "Face";

        case RELAY_OPEN_TYPE_INPUT:         return "Input";
        case RELAY_OPEN_TYPE_SMS:           return "SMS";
        case RELAY_OPEN_TYPE_CALL_STATE:    return "Call State";
        case RELAY_OPEN_TYPE_DSS:           return "Dsskey";
        case RELAY_OPEN_TYPE_HTTP_API:      return "Http Api";
        case RELAY_OPEN_TYPE_TIME_PLAN:     return "Time Plan";
        default:                            return "Open Type Unknown";
    }    
}

const char *egsOpenReasonStrGet(relayReason_e type)
{
    switch(type)
    {
        case RELAY_REASON_NONE:            return "None";
        case RELAY_REASON_PWD_ERROR:       return "Password Error";
        case RELAY_REASON_CARD_ERROR:      return "Card Error";
        case RELAY_REASON_FACE_ERROR:      return "Face Error";
        case RELAY_REASON_IDENTIFY_ERROR:  return "Identify Error";
        case RELAY_REASON_TIME_FAIL:       return "Time Failed";
        case RELAY_REASON_TEMP_FAIL:       return "Temperature Faile";
        case RELAY_REASON_DISABLE:         return "Disable";

        default:                           return "Unknown";
    }    
}

const char *egsOpenResultStrGet(relayOpenResult_e result)
{
    if (RELAY_OPEN_FAILED == result)
    {
        return "Fail";
    }
    else 
    {
        return "Success";
    }
}


STATIC status_t relayLogsPicRemove(int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t i;
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    sDbResult_t searchResult;
    char cmd[512];
    char extra[IM_EXTRA_DATA_LEN];
    relayOpenType_e openType = RELAY_OPEN_TYPE_MAX;
    char fullPath[FILE_PATH_LEN_MAX];

    if (id != -1)
    {
        status = sDbGetRow(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, id, &column, &columnValueList);
        if (OK != status)
        {
            if (columnValueList)
            {
                uFree(columnValueList);
            }
            logInfo(relayLogsLogName, "%s id=[%d] sDbGetRow error.", __FUNCTION__, id);
            return ERROR;
        }

        for (i = 0; i < column; i++)
        {
            if (0 == strcasecmp(RELAY_ITEM_LOGS_CURRENT_PIC, columnValueList[i].columnName))
            {
                if (strlen(columnValueList[i].columnValue))
                {
                    remove(columnValueList[i].columnValue);
                }
            }
            else if (0 == strcasecmp(RELAY_ITEM_LOGS_TYPE, columnValueList[i].columnName))
            {
                openType = atoi(columnValueList[i].columnValue);
            }
            else if (0 == strcasecmp(RELAY_ITEM_LOGS_EXTRA, columnValueList[i].columnName))
            {
                memset(extra, 0, sizeof(extra));
                uStrSafeCopy(extra, IM_EXTRA_DATA_LEN, columnValueList[i].columnValue);
            }
        }
        
        uFree(columnValueList);

        if (openType == RELAY_OPEN_TYPE_FACE)
        {
            if (strlen(extra))
            {
                memset(&searchInfo, 0, sizeof(searchInfo_t));
                searchInfo.type = TYPE_EQUAL;
                uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
                uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
                snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);

                subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
                subSearchInfo->subType = SUB_TYPE_AND;
                subSearchInfo->type = TYPE_EQUAL;
                uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_EXTRA);
                snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", extra);
                searchInfo.subSearch = subSearchInfo;

                memset(&searchResult, 0, sizeof(sDbResult_t));
                status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
                if (searchInfo.subSearch)
                {
                    relayLogsSubSearchInfoFree(searchInfo.subSearch);
                }
                
                if (OK != status)
                {
                    logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
                        searchResult.erroMsg?searchResult.erroMsg:"param invalid");
                }
                
                if (searchResult.row <= 1)
                {
                    memset(cmd, 0, sizeof(cmd));
                    sprintf(cmd, "rm -rf %s/%s", EGS_IDENTITY_PATH, extra);
                    vSystem(cmd);
                    logInfo(relayLogsLogName, "%s remove identity %s.", __FUNCTION__, extra);
                }
                
                sDbFreeResult(sRelayDbPtr, &searchResult);
            }
        }
    }
    else
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd ,"rm -rf %s", EGS_PICTURE_LOGS_SUCCESS_FACE_PATH);
        vSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd ,"rm -rf %s", EGS_IDENTITY_PATH);
        vSystem(cmd);
    }
    return OK;
}

STATIC status_t relayLogsAllPicClean()
{
    char cmd[EGS_BUFFER_LEN_128_BYTES];

    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd ,"rm -rf %s", EGS_PICTURE_LOGS_PATH);
    vSystem(cmd);

    return OK;
}

/**
 * @brief 获取开门记录总的数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t relayLogsListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        return 0;
    }
    
    return ret;
}

int32_t relayLogsListTotalGetForName(const char *name)
{
    int32_t ret = -1;

    if (NULL == name || strlen(name) == 0)
    {
        logError(relayLogsLogName, "%s table name error.", __FUNCTION__);
        return -1;
    }
    
    ret = sDbGetRowsTotal(sRelayDbPtr, name);
    if (0 > ret)
    {
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        return 0;
    }
    
    return ret;
}

#if 0
int32_t relayLogsListTotalGetByType(int type)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    subSearchInfo_t *subSearchInfo= NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t total = 0;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return 0;
    }

    if (0==type)
    {
        memset(&searchInfo, 0, sizeof(searchInfo_t));
        searchInfo.type = TYPE_NOT_EQUAL;
        uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
    }
    else
    {
        memset(&searchInfo, 0, sizeof(searchInfo_t));
        searchInfo.type = TYPE_EQUAL;
        uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        subSearchInfo->subType = SUB_TYPE_AND;
        if (1==type)
        {
            subSearchInfo->type = TYPE_EQUAL;
            
        }
        else
        {
            subSearchInfo->type = TYPE_NOT_EQUAL;
        }

        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RESULT);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", "0");
        searchInfo.subSearch = subSearchInfo;
        
    }
    
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (searchInfo.subSearch)
    {
        relayLogsSubSearchInfoFree(searchInfo.subSearch);
    }
    
    if (OK != status || RELAY_LOGS_COLUMN_NUM != searchResult->column)
    {
        logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return 0;
    }
    
    total = searchResult->row;
    relayLogsSearchResultFree(searchResult);
    searchResult = NULL;

    return total;
    
}
#else
int32_t relayLogsListTotalGetByType(int type)
{
    char cmdStr[128];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;
    int32_t num = 0;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return 0;
    }

    if (0==type)
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "select count(*) from %s where type!=%d;", 
            RELAY_LOGS_TABLE_NAME_STR, RELAY_OPEN_TYPE_FACE);
    }
    else if (1==type)
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "select count(*) from %s where type=%d and result=%d;", 
        RELAY_LOGS_TABLE_NAME_STR, RELAY_OPEN_TYPE_FACE, RELAY_OPEN_SUCCESS);
    }
    else if (2==type)
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "select count(*) from %s where type=%d and result!=%d;", 
        RELAY_LOGS_TABLE_NAME_STR, RELAY_OPEN_TYPE_FACE, RELAY_OPEN_SUCCESS);
    }
    else 
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "select count(*) from %s where type=%d;", 
            RELAY_LOGS_TABLE_NAME_STR, RELAY_OPEN_TYPE_FACE);
    }
    
    status = sDbExec(sRelayDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        relayLogsSearchResultFree(searchResult);
        return 0;
    }

    if (searchResult && searchResult->result && searchResult->result[1])
    {
        num = atoi(searchResult->result[1]);
    }
    
    relayLogsSearchResultFree(searchResult);
    logDebug(relayLogsLogName, "%s: search result is num=[%d].", __FUNCTION__, num);
    return num;
    
}
#endif

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
imTableExecResult_e relayLogsInfoGetByIndex(int32_t rowIndex, relayLogsInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(relayLogsLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.sort = SORT_ASC;
    uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    searchInfo.limitNums = 1;
    searchInfo.offset = rowIndex;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sRelayDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (1 != searchResult.row)
    {
        logInfo(relayLogsLogName, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sRelayDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    column = searchResult.column;
    for (i = 0; i < column; i++)
    {
        if (!searchResult.result[i] || !searchResult.result[column+i])
        {
            continue;
        }
        
        if (0 == strcasecmp(RELAY_ITEM_LOGS_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_RELAY, searchResult.result[i]))
        {
            info->relay = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_TYPE, searchResult.result[i]))
        {
            info->openType = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_RESULT, searchResult.result[i]))
        {
            info->openResult = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_TIME, searchResult.result[i]))
        {
            info->openTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_NAME, searchResult.result[i]))
        {
            snprintf(info->userName, sizeof(info->userName), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_EXTRA, searchResult.result[i]))
        {
            snprintf(info->extra, sizeof(info->extra), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_RECORD_PIC, searchResult.result[i]))
        {
            snprintf(info->recordPic, sizeof(info->recordPic), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_CURRENT_PIC, searchResult.result[i]))
        {
            snprintf(info->currentPic, sizeof(info->currentPic), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_STATUS, searchResult.result[i]))
        {
            info->status = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_REASON, searchResult.result[i]))
        {
            info->reason = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_REFID, searchResult.result[i]))
        {
            snprintf(info->refID, sizeof(info->refID), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_FACE_PIC, searchResult.result[i]))
        {
            snprintf(info->facePic, sizeof(info->facePic), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_FACE_SIMILARITY, searchResult.result[i]))
        {
            snprintf(info->faceSimilarity, sizeof(info->faceSimilarity), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(RELAY_ITEM_LOGS_FACE_RECT, searchResult.result[i]))
        {
            snprintf(info->faceRect, sizeof(info->faceRect), "%s", searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sRelayDbPtr, &searchResult);
    return IM_TABLE_SUCCESS;
    
}
/**
 *@brief 获取数据库中过人记录信息。
 *@param  limitNums：搜索条数  offset：偏移
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *relayLogsInfoSearch(int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");

    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(relayLogsLogName, "%s: get num=0\n", __FUNCTION__);
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 *@brief 获取数据库中人脸信息。
 *@param faceType 0:过人记录  1:陌生人记录 
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *relayLogsFaceInfoSearch(searchSort_e sort, int32_t faceType, int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
    if (sort != SORT_INVALID)
    {
        searchInfo.sort = sort;
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    }
    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;
    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    subSearchInfo->subType = SUB_TYPE_AND;
    if (faceType)
    {
        subSearchInfo->type = TYPE_NOT_EQUAL;
        
    }
    else
    {
        subSearchInfo->type = TYPE_EQUAL;
    }
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RESULT);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", "0");
    searchInfo.subSearch = subSearchInfo;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        if (searchInfo.subSearch)
        {
            relayLogsSubSearchInfoFree(searchInfo.subSearch);
        }
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (searchInfo.subSearch)
    {
        relayLogsSubSearchInfoFree(searchInfo.subSearch);
    }
    
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(relayLogsLogName, "%s: get num=0\n", __FUNCTION__);
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 *@brief 获取数据库中人脸信息。
 *@param limitNums:获取条数
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *relayLogsFaceInfoSearchByLimit(int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);

    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        if (searchInfo.subSearch)
        {
            relayLogsSubSearchInfoFree(searchInfo.subSearch);
        }
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (searchInfo.subSearch)
    {
        relayLogsSubSearchInfoFree(searchInfo.subSearch);
    }
    
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(relayLogsLogName, "%s: get num=0\n", __FUNCTION__);
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 *@brief 获取数据库中人脸信息。
 *@param result:过人记录类型  startTime:开始时间            endTime:结束时间
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *relayLogsFaceInfoSearchByTime(searchSort_e sort, char *result, int startTime, int endTime, int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    subSearchInfo_t *subSearchInfo= NULL;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
    if (sort != SORT_INVALID)
    {
        searchInfo.sort = sort;
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    }
    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    subSearchInfo->subType = SUB_TYPE_AND;
    if (startTime)
    {
        subSearchInfo->type = TYPE_GREATER;
    }
    else
    {

    }
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", startTime);
    searchInfo.subSearch = subSearchInfo;

    subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
    subSearchInfo->subType = SUB_TYPE_AND;
    if (endTime)
    {
        subSearchInfo->type = TYPE_LESS;
    }
    else
    {

    }
    uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", endTime);
    searchInfo.subSearch->next = subSearchInfo;

    if (0 == strcmp(result, "success"))
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RESULT);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", RELAY_OPEN_SUCCESS);
        searchInfo.subSearch->next->next = subSearchInfo;
    }
    else if (0 == strcmp(result, "failed"))
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        subSearchInfo->subType = SUB_TYPE_AND;
        subSearchInfo->type = TYPE_EQUAL;
        uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RESULT);
        snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%d", RELAY_OPEN_FAILED);
        searchInfo.subSearch->next->next = subSearchInfo;
    }
    else
    {
        /*result不为success和failed时，返回全部过人记录*/
    }

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        if (searchInfo.subSearch)
        {
            relayLogsSubSearchInfoFree(searchInfo.subSearch);
        }
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }

    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (searchInfo.subSearch)
    {
        relayLogsSubSearchInfoFree(searchInfo.subSearch);
    }

    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__,
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }

    if (0 == searchResult->row)
    {
        logInfo(relayLogsLogName, "%s: get num=0\n", __FUNCTION__);
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

sDbResult_t *relayLogsNormalInfoSearch(searchSort_e sort, int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_NOT_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
    if (sort != SORT_INVALID)
    {
        searchInfo.sort = sort;
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    }
    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(relayLogsLogName, "%s: get num=0\n", __FUNCTION__);
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

sDbResult_t *relayLogsAllInfoSearch(searchSort_e sort, int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    if (sort != SORT_INVALID)
    {
        searchInfo.sort = sort;
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    }
    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(relayLogsLogName, "%s: get num=0\n", __FUNCTION__);
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 *@brief 获取开门日志信息。
 *@param result:过人记录类型  startTime:开始时间            endTime:结束时间
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *relayLogsAllInfoSearchByTime(int startTime, int endTime)
{
    char cmdStr[128];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "select * from %s where time >= %d and time <= %d;", 
                                                        RELAY_LOGS_TABLE_NAME_STR,startTime,endTime);
    
    status = sDbExec(sRelayDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    return searchResult;
}

sDbResult_t *relayLogsInfoAllSearchByName(int32_t limitNums, int32_t offset, char *tableName)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    searchInfo.offset = offset;
    searchInfo.limitNums = limitNums;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sRelayDbPtr, tableName, &searchInfo, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    
    if (0 == searchResult->row)
    {
        logInfo(relayLogsLogName, "%s: get num=0\n", __FUNCTION__);
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}

/**
 * @brief 批量删除过人记录
 * @param delNums:需要删除的条数
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsFaceTypeDel(int32_t delNum)
{
    char cmdStr[128];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "delete from %s where id in(select id from %s where type = %d limit %d);", 
                                                        RELAY_LOGS_TABLE_NAME_STR, RELAY_LOGS_TABLE_NAME_STR, RELAY_OPEN_TYPE_FACE, delNum);

    status = sDbExec(sRelayDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        relayLogsSearchResultFree(searchResult);
        return IM_TABLE_ERROR;
    }
    
    relayLogsSearchResultFree(searchResult);
    return IM_TABLE_ERROR;
}

/**
 * @brief 批量删除relay log
 * @param delNums:需要删除的条数
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoBatchDel(int32_t start, int32_t end)
{
    char cmdStr[128];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "delete  from %s where id Between %d and %d;", 
                                                        RELAY_LOGS_TABLE_NAME_STR, start, end);

    status = sDbExec(sRelayDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        relayLogsSearchResultFree(searchResult);
        return IM_TABLE_ERROR;
    }
    
    relayLogsSearchResultFree(searchResult);
    return IM_TABLE_ERROR;
}

/**
 * @brief 删除最早的开门记录
 * @param delNums:需要删除的条数
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoDelOldestRecord(int32_t delNums, relayLogsDel_e type)
{
    int32_t i = 0, start = 0;
    sDbResult_t *searchResult = NULL;
    imTableExecResult_e result = IM_TABLE_ERROR;

    if (RELAY_LOGS_DELETE_TYPE_ALL == type)
    {
        searchResult = relayLogsInfoSearch(delNums, 0);

        if (NULL == searchResult)
        {
            logError(relayLogsLogName, "%s relayLogsNormalInfoSearch error", __FUNCTION__);
            return IM_TABLE_ERROR;
        }
    }
    else if (RELAY_LOGS_DELETE_TYPE_FACE == type)
    {
        searchResult = relayLogsFaceInfoSearchByLimit(delNums, 0);
        if (NULL == searchResult)
        {
            logError(relayLogsLogName, "%s relayLogsFaceInfoSearchByLimit error", __FUNCTION__);
            return IM_TABLE_ERROR;
        }
    }
    else
    {

    }

    start = atoi(searchResult->result[searchResult->column]);
    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {

        if (strlen(searchResult->result[i+7]) > 0)/*recordPicture*/
        {
            remove(searchResult->result[i+7]);
        }
        if (strlen(searchResult->result[i+8]) > 0)/*currentPicture*/
        {
            remove(searchResult->result[i+8]);
        }
    }
    
    relayLogsSearchResultFree(searchResult);
    
    if (RELAY_LOGS_DELETE_TYPE_ALL == type)
    {
        result = relayLogsInfoBatchDel(start, start+delNums);
    }
    else if (RELAY_LOGS_DELETE_TYPE_FACE == type)
    {
        result = relayLogsFaceTypeDel(delNums);
    }
    else
    {

    }

    return result;
}

/**
 * @brief 删除所有开门记录
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoDelAll()
{
    status_t status = ERROR;

    relayLogsPicRemove(-1);
    
    sDbBeginTransaction(sRelayDbPtr);
    status = sDbClearTable(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        sDbEndTransaction(sRelayDbPtr);
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sRelayDbPtr);
    logInfo(relayLogsLogName, "%s OK.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除所有开门记录
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoClean()
{
    status_t status = ERROR;

    relayLogsAllPicClean();
    
    sDbBeginTransaction(sRelayDbPtr);
    status = sDbClearTable(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        sDbEndTransaction(sRelayDbPtr);
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sRelayDbPtr);
    logInfo(relayLogsLogName, "%s OK.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

imTableExecResult_e relayLogsInfoDelByConduction(int type)
{
    subDelCondition_t *subCondition = NULL;
    deleteCondition_t deleteCondition;
    status_t res = OK;
    char cmdStr[128] = {0};
    if (0==type)
    {
        memset(&deleteCondition, 0, sizeof(deleteCondition_t));
        deleteCondition.type = TYPE_NOT_EQUAL;
        uStrSafeCopy(deleteCondition.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        snprintf(deleteCondition.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);
    }
    else if (1==type)
    {
        memset(&deleteCondition, 0, sizeof(deleteCondition_t));
        deleteCondition.type = TYPE_EQUAL;
        uStrSafeCopy(deleteCondition.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        snprintf(deleteCondition.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);

        subCondition = (subDelCondition_t *)uMalloc(sizeof(subDelCondition_t));
        if (NULL == subCondition)
        {
            return IM_TABLE_ERROR;
        }
        else
        {
            subCondition->subType = SUB_TYPE_AND;
            subCondition->type = TYPE_EQUAL;
            uStrSafeCopy(subCondition->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RESULT);
            snprintf(subCondition->columnValue, MAX_DB_ITEM_LEN, "%s", "0");
            deleteCondition.subCondition = subCondition;
        }
        sprintf(cmdStr,"rm -rf %s %s",EGS_PICTURE_LOGS_SUCCESS_FACE_PATH,EGS_SUCCESS_SCENE_LOGS_PATH);
        vSystem(cmdStr);
    }
    else if (2==type)
    {
        memset(&deleteCondition, 0, sizeof(deleteCondition_t));
        deleteCondition.type = TYPE_EQUAL;
        uStrSafeCopy(deleteCondition.column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        snprintf(deleteCondition.columnValue, URL_LEN_MAX, "%d", RELAY_OPEN_TYPE_FACE);

        subCondition = (subDelCondition_t *)uMalloc(sizeof(subDelCondition_t));
        if (NULL == subCondition)
        {
            return IM_TABLE_ERROR;
        }
        else
        {
            subCondition->subType = SUB_TYPE_AND;
            subCondition->type = TYPE_NOT_EQUAL;
            uStrSafeCopy(subCondition->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RESULT);
            snprintf(subCondition->columnValue, MAX_DB_ITEM_LEN, "%s", "0");
            deleteCondition.subCondition = subCondition;
        }
        sprintf(cmdStr,"rm -rf %s %s",EGS_PICTURE_LOGS_FAIL_FACE_PATH,EGS_FAIL_SCENE_LOGS_PATH);
        vSystem(cmdStr);
    }
    
    res = sDbDeleteWithConditions(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, &deleteCondition);

    if (subCondition)
    {
        uFree(subCondition);
        subCondition = NULL;
    }
    
    if (ERROR==res)
    {
        logError(relayLogsLogName, "%s error %d.", __FUNCTION__, type);
        return IM_TABLE_ERROR;
    }

    logError(relayLogsLogName, "%s success %d .", __FUNCTION__, type);
    
    return IM_TABLE_SUCCESS;
    
}

STATIC status_t  egsRelaylogUdpSend(char *date)
{
    int sockfd = 0;

    struct hostent *host = NULL;
    struct sockaddr_in dst_addr;
    
    bzero(&dst_addr, sizeof(dst_addr));
    
    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if(sockfd < 0)
    {
        return 0;
    }

    dst_addr.sin_family = AF_INET;
    dst_addr.sin_port = htons(securityConfigRelayLogSeverPortGet());

    host = gethostbyname(securityConfigRelayLogSeverAddrGet());
    if (host != NULL)
    {
        logInfo(relayLogsLogName, "%s dns=[%s] , ip=[%s].", __FUNCTION__, securityConfigRelayLogSeverAddrGet(), inet_ntoa(*(struct in_addr *)host->h_addr_list[0]));
        dst_addr.sin_addr.s_addr = inet_addr(inet_ntoa(*(struct in_addr *)host->h_addr_list[0]));
    }
    else
    {
        dst_addr.sin_addr.s_addr = inet_addr(securityConfigRelayLogSeverAddrGet());
    }

    sendto(sockfd, date, strlen(date), 0, (struct sockaddr *)&dst_addr, sizeof(dst_addr));

    close(sockfd);
}

status_t egsLogInfoVarReplaceProcess(char* udpInfo, relayLogsInfo_t *reportInfo)
{
    char mac[MAC_LEN_MAX];
    char temp[FILE_NAME_LEN_MAX];
    
    memset(mac, 0, sizeof(mac));

    if (NULL == reportInfo || NULL == udpInfo)
    {
        logError(relayLogsLogName, "%s param error.", __FUNCTION__);
        return ERROR;
    }

    uStrSafeCopy(udpInfo, FILE_NAME_LEN_MAX-1, securityConfigRelayLogSeverInfoGet());
    if(udpInfo)
    {
        if(uStrCaseStr(udpInfo,"$index"))
        {
            memset(temp, 0, sizeof(temp));
            sprintf(temp, "%d", (reportInfo->relay + 1));
            uStrReplaceKey(udpInfo, FILE_NAME_LEN_MAX-1, "$index", temp);
        }
        
        if(uStrCaseStr(udpInfo,"$result"))
        {
            uStrReplaceKey(udpInfo, FILE_NAME_LEN_MAX-1, "$result", egsOpenResultStrGet(reportInfo->openResult));
        }

        if(uStrCaseStr(udpInfo, "$time"))
        {
            memset(temp, 0, sizeof(temp));
            imTimetoStr(temp, reportInfo->openTime, sizeof(temp));
            uStrReplaceKey(udpInfo, FILE_NAME_LEN_MAX-1, "$time", temp);
        }

        if(uStrCaseStr(udpInfo, "$name"))
        {
            uStrReplaceKey(udpInfo, FILE_NAME_LEN_MAX-1, "$name", reportInfo->userName);
        }

        if(uStrCaseStr(udpInfo, "$number"))
        {
            uStrReplaceKey(udpInfo, FILE_NAME_LEN_MAX-1, "$number", reportInfo->extra);
        }

        if(uStrCaseStr(udpInfo, "$type"))
        {
            uStrReplaceKey(udpInfo, FILE_NAME_LEN_MAX-1, "$type", egsOpenTypeStrGet(reportInfo->openType));
        }

        if(uStrCaseStr(udpInfo, "$mac"))
        {
            nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITH_COLON);
            if(strlen(mac))
            {
                uStrReplaceKey(udpInfo, FILE_NAME_LEN_MAX-1, "$mac", mac);
            }
        }
    }
}

STATIC status_t egsRelayLogUdpReport(relayLogsInfo_t *relayInfo)
{
    char udpInfo[FILE_NAME_LEN_MAX];

    memset(udpInfo, 0, sizeof(udpInfo));

    if (NULL == relayInfo)
    {
        logError(relayLogsLogName, "%s param error.", __FUNCTION__);
        return ERROR;
    }
    
    if(securityConfigRelayLogExportEnableGet())
    {
        egsLogInfoVarReplaceProcess(udpInfo, relayInfo);
        egsRelaylogUdpSend(udpInfo);
        logInfo(relayLogsLogName, "%s udp send msg=[%s].", __FUNCTION__, udpInfo);
    }
}

/**
 * @brief 删除指定的开门记录
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    relayLogsPicRemove(id);
        
    sDbBeginTransaction(sRelayDbPtr);
    status = sDbDeleteRow(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sRelayDbPtr);
        logError(relayLogsLogName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sRelayDbPtr);
    logError(relayLogsLogName, "%s id=[%d]OK.", __FUNCTION__, id);
    return IM_TABLE_SUCCESS; 
}


/**
 * @brief 添加开门记录
 * @param info 要添加的开门信息
 * @return 操作结果
 */
imTableExecResult_e relayLogsInfoAdd(relayLogsInfo_t *info)
{
    relayLogsInfo_t *tempInfo  = NULL;

    if (NULL == sRelayLogList)
    {
        logError(relayLogsLogName, "%s sRelayLogList error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    if (NULL == info)
    {
        logError(relayLogsLogName, "%s param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    tempInfo = malloc(sizeof(relayLogsInfo_t));
    if (NULL == tempInfo)
    {
        logError(relayLogsLogName, "%s malloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    memcpy(tempInfo, info, sizeof(relayLogsInfo_t));
    uListAppend(sRelayLogList, (addr_t)tempInfo);

    egsRelayLogUdpReport(info);

    imCtiActionUrlAlarmReport(VSOT_ACTION_URL_NONE, CTI_EGS_OPENING_LOG, (void *)info);

    return IM_TABLE_SUCCESS;
}

/*1: doorLogs; 1:passlogs; 2:strangerLogs*/
int32_t relayLogsHttpExport(int32_t socket, const char *clientIp, char *query, int32_t logs)
{
    char extraHeaderInfo[1024];
    char timeStr[80];
    char type[24];
    char reason[40];
    char result[12];
    char picture1[FILE_NAME_LEN_MAX];
    char picture2[FILE_NAME_LEN_MAX];
    sDbResult_t *searchResult = NULL;
    int32_t total=0;
    int32_t Len=0;
    int32_t i=0,j=0;
    int32_t relayIndex = 0;
    FILE *file = NULL;
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    int32_t size = 0;
    char *str = NULL;
    int32_t resType = 0;;
    char *data = NULL;
    int32_t supportFace = 0;

    logDebug(relayLogsLogName, "%s start .", __FUNCTION__);

    data = uMalloc(128*1024);
    if (NULL == data)
    {
        logError(relayLogsLogName, "%s: data malloc error.", __FUNCTION__);
        return -1;
    }
    
    if (0==logs)
    {
        int32_t faceLogNum = relayLogsListTotalGetByType(3);
        
        memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
        snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "Content-Disposition: attachment; filename=logList.csv");
        HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);

        memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
        Len = snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "%c%c%cRelay,Result,Name,Extra,Type,Reason,Time\n",0xEF,0xBB,0xBF);
        mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
        
        total = relayLogsListTotalGetByType(0);
        i = 0;
        while(i < total)
        {
            Len = 0;
            if (faceLogNum > 0)
            {
                searchResult = relayLogsNormalInfoSearch(SORT_INVALID, 100, i);
            }
            else
            {
                searchResult = relayLogsInfoAllSearchByName(100, i, RELAY_LOGS_TABLE_NAME_STR);
            }
            if (searchResult)
            {
                if (searchResult->row <= 0 || RELAY_LOGS_COLUMN_NUM != searchResult->column)
                {
                    logError(relayLogsLogName, "%s: search row=%d column=%d failed.", __FUNCTION__, searchResult->row, searchResult->column);
                    break;
                }

                for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                {
                    relayIndex = atoi(searchResult->result[j+1]);
                    resType = atoi(searchResult->result[j+3]);
                    uStrSafeCopy(result, sizeof(result), egsOpenResultStrGet(resType));
                    resType = atoi(searchResult->result[j+2]);
                    uStrSafeCopy(type, sizeof(type), egsOpenTypeStrGet(resType));
                    resType = atoi(searchResult->result[j+10]);
                    uStrSafeCopy(reason, sizeof(reason), egsOpenReasonStrGet(resType));
                    memset(timeStr, 0, sizeof(timeStr));
                    imTimetoStr(timeStr, atoi(searchResult->result[j+4]), sizeof(timeStr));
                    Len += sprintf(data+Len, "%d,%s,%s,%s,%s,%s,%s\n",relayIndex+1, result, 
                        searchResult->result[j+5], searchResult->result[j+6], type, reason, timeStr);
                }
                i += searchResult->row;
                relayLogsSearchResultFree(searchResult);
                searchResult = NULL;
                mtHttpSendMsgBody(socket, data, Len);
            }
            else
            {
                logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
                break;
            }
        }
        
        relayLogsSearchResultFree(searchResult);
        mtHttpSendMsgBody(socket, "0", strlen("0"));
    }
    else if (1==logs)
    {
        if (0 != access(EGS_DATA_EXPORT_PATH, 0))
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "mkdir -p %s", EGS_DATA_EXPORT_PATH);
            vSystem(cmd);
            logInfo(relayLogsLogName, "%s creat %s !\n", __FUNCTION__, EGS_DATA_EXPORT_PATH);
        }
        else
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "rm -f -R %s/*", EGS_DATA_EXPORT_PATH);
            vSystem(cmd);
        }
        
        memset(filePath, 0, sizeof(filePath));
        snprintf(filePath, sizeof(filePath), "%s/logList.csv", EGS_DATA_EXPORT_PATH);

        file = fopen(filePath, "w+");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
            uFree(data);
            return 0;
        }

        Len = sprintf(extraHeaderInfo, "%c%c%cRelay,Result,Name,Extra,Type,Time,face,pic\n",0xEF,0xBB,0xBF);
        size = fwrite(extraHeaderInfo, 1, Len, file);
        if (size != Len)
        {
            logError(relayLogsLogName, "%s: write file error.", __FUNCTION__);
            fclose(file);
            remove(filePath);
            uFree(data);
            return 0;
        }
        
        total = relayLogsListTotalGetByType(1);
        i = 0;
        while(i < total)
        {
            Len = 0;
            searchResult = relayLogsFaceInfoSearch(SORT_INVALID, 0, 100, i);
            if (searchResult)
            {
                if (searchResult->row <= 0 || RELAY_LOGS_COLUMN_NUM != searchResult->column)
                {
                    logError(relayLogsLogName, "%s: search row=%d column=%d failed.", __FUNCTION__, searchResult->row, searchResult->column);
                    break;
                }

                for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                {
                    relayIndex = atoi(searchResult->result[j+1]);
                    resType = atoi(searchResult->result[j+2]);
                    uStrSafeCopy(type, sizeof(type), egsOpenTypeStrGet(resType));
                    resType = atoi(searchResult->result[j+3]);
                    uStrSafeCopy(result, sizeof(result), egsOpenResultStrGet(resType));
                    memset(timeStr, 0, sizeof(timeStr));
                    imTimetoStr(timeStr, atoi(searchResult->result[j+4]), sizeof(timeStr));

                    memset(picture1, 0, sizeof(picture1));
                    str = uStrReverseChr(searchResult->result[j+7], '/');
                    if (str)
                    {
                        uStrSafeCopy(picture1, FILE_NAME_LEN_MAX, str+1);
                    }
                    
                    memset(picture2, 0, sizeof(picture2));
                    str = uStrReverseChr(searchResult->result[j+8], '/');
                    if (str)
                    {
                        uStrSafeCopy(picture2, FILE_NAME_LEN_MAX, str+1);
                    }
                    
                    Len += sprintf(data+Len, "%d,%s,%s,%s,%s,%s,%s,%s\n",relayIndex+1, result, searchResult->result[j+5], 
                        searchResult->result[j+6], type, timeStr, picture1, picture2);
                }
                i += searchResult->row;
                relayLogsSearchResultFree(searchResult);
                searchResult = NULL;
                fwrite(data, 1, Len, file);
            }
            else
            {
                logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
                break;
            }
        }

        relayLogsSearchResultFree(searchResult);
        fclose(file);
        
        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/passLogs.tar.gz", EGS_DATA_EXPORT_PATH);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "cp -rfp %s %s/", EGS_PICTURE_FACE_PATH, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "cp -fp %s/* %s/", EGS_PICTURE_LOGS_SUCCESS_FACE_PATH, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -czf %s -C %s .", filePath, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        
        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: tar file open error.", __FUNCTION__);
            remove(filePath);
            uFree(data);
            return 0;
        }

        sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=passLogs.tar.gz");
        HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);
        
        Len = fread(extraHeaderInfo, 1, 256, file);
        while (Len > 0)
        {
            mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
            Len = fread(extraHeaderInfo, 1, 256, file);
        }

        fclose(file);
        remove(filePath);

        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/logList.csv", EGS_DATA_EXPORT_PATH);
        remove(filePath);

        mtHttpSendMsgBody(socket, "0", strlen("0"));
    }
    else if (2==logs)
    {
        if (0 != access(EGS_DATA_EXPORT_PATH, 0))
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "mkdir -p %s", EGS_DATA_EXPORT_PATH);
            vSystem(cmd);
            logInfo(relayLogsLogName, "%s creat %s !\n", __FUNCTION__, EGS_DATA_EXPORT_PATH);
        }
        else
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "rm -f -R %s/*", EGS_DATA_EXPORT_PATH);
            vSystem(cmd);
        }
        
        memset(filePath, 0, sizeof(filePath));
        snprintf(filePath, sizeof(filePath), "%s/logList.csv", EGS_DATA_EXPORT_PATH);

        file = fopen(filePath, "w+");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
            uFree(data);
            return 0;
        }

        Len = sprintf(extraHeaderInfo, "%c%c%cRelay,Result,Name,Extra,Type,Reason,Time,pic\n",0xEF,0xBB,0xBF);
        size = fwrite(extraHeaderInfo, 1, Len, file);
        if (size != Len)
        {
            logError(relayLogsLogName, "%s: write file error.", __FUNCTION__);
            fclose(file);
            remove(filePath);
            uFree(data);
            return 0;
        }
        
        total = relayLogsListTotalGetByType(2);
        i = 0;
        while(i < total)
        {
            Len = 0;
            searchResult = relayLogsFaceInfoSearch(SORT_INVALID, 1, 100, i);
            if (searchResult)
            {
                if (searchResult->row <= 0 || RELAY_LOGS_COLUMN_NUM != searchResult->column)
                {
                    logError(relayLogsLogName, "%s: search row=%d column=%d failed.", __FUNCTION__, searchResult->row, searchResult->column);
                    break;
                }
                
                for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                {
                    relayIndex = atoi(searchResult->result[j+1]);
                    resType = atoi(searchResult->result[j+2]);
                    uStrSafeCopy(type, sizeof(type), egsOpenTypeStrGet(resType));
                    resType = atoi(searchResult->result[j+10]);
                    uStrSafeCopy(reason, sizeof(reason), egsOpenReasonStrGet(resType));
                    resType = atoi(searchResult->result[j+3]);
                    uStrSafeCopy(result, sizeof(result), egsOpenResultStrGet(resType));
                    memset(timeStr, 0, sizeof(timeStr));
                    imTimetoStr(timeStr, atoi(searchResult->result[j+4]), sizeof(timeStr));

                    memset(picture1, 0, sizeof(picture1));
                    str = uStrReverseChr(searchResult->result[j+8], '/');
                    if (str)
                    {
                        uStrSafeCopy(picture1, FILE_NAME_LEN_MAX, str+1);
                    }
                    
                    Len += sprintf(data+Len, "%d,%s,%s,%s,%s,%s,%s,%s\n",relayIndex+1, result, searchResult->result[j+5], 
                        searchResult->result[j+6], type, reason, timeStr, picture1);
                }
                i += searchResult->row;
                relayLogsSearchResultFree(searchResult);
                searchResult = NULL;
                fwrite(data, 1, Len, file);
            }
            else
            {
                logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
                break;
            }
        }
        relayLogsSearchResultFree(searchResult);
        fclose(file);
        
        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/failLogs.tar.gz", EGS_DATA_EXPORT_PATH);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "cp -fp %s/* %s/", EGS_PICTURE_LOGS_FAIL_FACE_PATH, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -czf %s -C %s .", filePath, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        
        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: tar file open error.", __FUNCTION__);
            remove(filePath);
            uFree(data);
            return 0;
        }

        sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=failLogs.tar.gz");
        HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);
        
        Len = fread(extraHeaderInfo, 1, 256, file);
        while (Len > 0)
        {
            mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
            Len = fread(extraHeaderInfo, 1, 256, file);
        }

        fclose(file);
        remove(filePath);

        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/logList.csv", EGS_DATA_EXPORT_PATH);
        remove(filePath);

        mtHttpSendMsgBody(socket, "0", strlen("0"));        
    }

    uFree(data);
    logDebug(relayLogsLogName, "%s finish .", __FUNCTION__);
    return 0;
}


int relayDataHttpExport(int32_t socket, const char *clientIp, char *query)
{
    ulist_t *queryList = NULL;
    char listType[40] = {0};
    char listMode[40] = {0};
    
    if (NULL==query)
    {
        return -1;
    }
    
    queryList = uParaUrlQuery(query);
    if (NULL == queryList)
    {
        return -1;
    }
    
    memset(listMode, 0, sizeof(listMode));
    memset(listType, 0, sizeof(listType));
    uParaQueryValueGet(queryList, "type", listType, sizeof(listType));
    uParaQueryValueGet(queryList, "mode", listMode, sizeof(listMode));
    
    if (0==strcasecmp("doorLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, 0);
    }
    else if (0==strcasecmp("passLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, 1);
    }
    else if (0==strcasecmp("strangerLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, 2);
    }
    else
    {
        logError(relayLogsLogName, "%s: listType=[%s] not support.", __FUNCTION__, listType);
    }
    
    return 0;
    
}

status_t relayLogUploadByUrl(char *url, char *user, char *password, int32_t logs)
{
    char extraHeaderInfo[1024];
    char timeStr[80];
    char type[24];
    char reason[40];
    char result[12];
    char picture1[FILE_NAME_LEN_MAX];
    char picture2[FILE_NAME_LEN_MAX];
    sDbResult_t *searchResult = NULL;
    int32_t total=0;
    int32_t Len=0,writeLen;
    int32_t i=0,j=0;
    int32_t relayIndex = 0;
    FILE *file = NULL;
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    int32_t size = 0;
    char *str = NULL;
    int32_t resType = 0;;
    char *data = NULL;
    int32_t fd = 0;

    logDebug(relayLogsLogName, "%s start .", __FUNCTION__);

    data = uMalloc(128*1024);
    if (NULL == data)
    {
        logError(relayLogsLogName, "%s: data malloc error.", __FUNCTION__);
        return ERROR;
    }

    fd = curlClientWriteOpen(url, 10, user, password, NULL, NULL, NULL, NULL);
    if (fd < 0)
    {
        logError(relayLogsLogName, "%s: open failed.", __FUNCTION__);
        uFree(data);
        return ERROR;
    }
    
    if (0==logs)
    {
        int32_t faceLogNum = relayLogsListTotalGetByType(3);

        memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
        Len = snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "%c%c%cRelay,Result,Name,Extra,Type,Reason,Time\n",0xEF,0xBB,0xBF);
        //mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
        writeLen = uSocketSafeWriteData(fd, extraHeaderInfo, Len);
        if (writeLen != Len)
        {
            logError(relayLogsLogName, "%s: head write %d error.", __FUNCTION__, writeLen);
            uFree(data);
            close(fd);
            return ERROR;
        }
        
        total = relayLogsListTotalGetByType(0);
        logDebug(relayLogsLogName, "%s: total=%d.", __FUNCTION__, total);
        i = 0;
        while(i < total)
        {
            Len = 0;
            if (faceLogNum > 0)
            {
                searchResult = relayLogsNormalInfoSearch(SORT_INVALID, 100, i);
            }
            else
            {
                searchResult = relayLogsInfoAllSearchByName(100, i, RELAY_LOGS_TABLE_NAME_STR);
            }
            if (searchResult)
            {
                if (searchResult->row <= 0 || RELAY_LOGS_COLUMN_NUM != searchResult->column)
                {
                    logError(relayLogsLogName, "%s: search row=%d column=%d failed.", __FUNCTION__, searchResult->row, searchResult->column);
                    break;
                }

                for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                {
                    relayIndex = atoi(searchResult->result[j+1]);
                    resType = atoi(searchResult->result[j+3]);
                    uStrSafeCopy(result, sizeof(result), egsOpenResultStrGet(resType));
                    resType = atoi(searchResult->result[j+2]);
                    uStrSafeCopy(type, sizeof(type), egsOpenTypeStrGet(resType));
                    resType = atoi(searchResult->result[j+10]);
                    uStrSafeCopy(reason, sizeof(reason), egsOpenReasonStrGet(resType));
                    memset(timeStr, 0, sizeof(timeStr));
                    imTimetoStr(timeStr, atoi(searchResult->result[j+4]), sizeof(timeStr));
                    Len += sprintf(data+Len, "%d,%s,%s,%s,%s,%s,%s\n",relayIndex+1, result, 
                        searchResult->result[j+5], searchResult->result[j+6], type, reason, timeStr);
                }
                i += searchResult->row;
                relayLogsSearchResultFree(searchResult);
                searchResult = NULL;
                //mtHttpSendMsgBody(socket, data, Len);
                writeLen = uSocketSafeWriteData(fd, data, Len);
                if (writeLen != Len)
                {
                    logError(relayLogsLogName, "%s: write %d error.", __FUNCTION__, writeLen);
                    uFree(data);
                    close(fd);
                    return ERROR;
                }                
            }
            else
            {
                logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
                break;
            }
        }
        
        relayLogsSearchResultFree(searchResult);
        //mtHttpSendMsgBody(socket, "0", strlen("0"));
    }
    else if (1==logs)
    {
        if (0 != access(EGS_DATA_EXPORT_PATH, 0))
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "mkdir -p %s", EGS_DATA_EXPORT_PATH);
            vSystem(cmd);
            logInfo(relayLogsLogName, "%s creat %s !\n", __FUNCTION__, EGS_DATA_EXPORT_PATH);
        }
        else
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "rm -f -R %s/*", EGS_DATA_EXPORT_PATH);
            vSystem(cmd);
        }
        
        memset(filePath, 0, sizeof(filePath));
        snprintf(filePath, sizeof(filePath), "%s/logList.csv", EGS_DATA_EXPORT_PATH);

        file = fopen(filePath, "w+");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
            uFree(data);
            return ERROR;
        }

        Len = sprintf(extraHeaderInfo, "%c%c%cRelay,Result,Name,Extra,Type,Time,face,pic\n",0xEF,0xBB,0xBF);
        size = fwrite(extraHeaderInfo, 1, Len, file);
        if (size != Len)
        {
            logError(relayLogsLogName, "%s: write file error.", __FUNCTION__);
            fclose(file);
            remove(filePath);
            uFree(data);
            return ERROR;
        }
        
        total = relayLogsListTotalGetByType(1);
        logDebug(relayLogsLogName, "%s: total=%d.", __FUNCTION__, total);
        i = 0;
        while(i < total)
        {
            Len = 0;
            searchResult = relayLogsFaceInfoSearch(SORT_INVALID, 0, 100, i);
            if (searchResult)
            {
                if (searchResult->row <= 0 || RELAY_LOGS_COLUMN_NUM != searchResult->column)
                {
                    logError(relayLogsLogName, "%s: search row=%d column=%d failed.", __FUNCTION__, searchResult->row, searchResult->column);
                    break;
                }

                for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                {
                    relayIndex = atoi(searchResult->result[j+1]);
                    resType = atoi(searchResult->result[j+2]);
                    uStrSafeCopy(type, sizeof(type), egsOpenTypeStrGet(resType));
                    resType = atoi(searchResult->result[j+3]);
                    uStrSafeCopy(result, sizeof(result), egsOpenResultStrGet(resType));
                    memset(timeStr, 0, sizeof(timeStr));
                    imTimetoStr(timeStr, atoi(searchResult->result[j+4]), sizeof(timeStr));

                    memset(picture1, 0, sizeof(picture1));
                    str = uStrReverseChr(searchResult->result[j+7], '/');
                    if (str)
                    {
                        uStrSafeCopy(picture1, FILE_NAME_LEN_MAX, str+1);
                    }
                    
                    memset(picture2, 0, sizeof(picture2));
                    str = uStrReverseChr(searchResult->result[j+8], '/');
                    if (str)
                    {
                        uStrSafeCopy(picture2, FILE_NAME_LEN_MAX, str+1);
                    }
                    
                    Len += sprintf(data+Len, "%d,%s,%s,%s,%s,%s,%s,%s\n",relayIndex+1, result, searchResult->result[j+5], 
                        searchResult->result[j+6], type, timeStr, picture1, picture2);
                }
                i += searchResult->row;
                relayLogsSearchResultFree(searchResult);
                searchResult = NULL;
                fwrite(data, 1, Len, file);
            }
            else
            {
                logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
                break;
            }
        }

        relayLogsSearchResultFree(searchResult);
        fclose(file);
        
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "cp -rfp %s %s/", EGS_PICTURE_FACE_PATH, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "cp -fp %s/* %s/", EGS_PICTURE_LOGS_SUCCESS_FACE_PATH, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        
        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/passLogs.tar.gz", EGS_DATA_EXPORT_PATH);
        
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -czf %s -C %s .", filePath, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);

        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/logList.csv", EGS_DATA_EXPORT_PATH);
        remove(filePath);

        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/passLogs.tar.gz", EGS_DATA_EXPORT_PATH);
        
        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: tar file open error.", __FUNCTION__);
            close(fd);
            remove(filePath);
            uFree(data);
            return ERROR;
        }
        
        Len = fread(extraHeaderInfo, 1, 256, file);
        while (Len > 0)
        {
            //mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
            writeLen = uSocketSafeWriteData(fd, extraHeaderInfo, Len);
            if (writeLen != Len)
            {
                logError(relayLogsLogName, "%s: write %d error.", __FUNCTION__, writeLen);
                fclose(file);
                close(fd);
                remove(filePath);
                return ERROR;
            }
            Len = fread(extraHeaderInfo, 1, 256, file);
        }

        fclose(file);
        remove(filePath);
    }
    else if (2==logs)
    {
        if (0 != access(EGS_DATA_EXPORT_PATH, 0))
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "mkdir -p %s", EGS_DATA_EXPORT_PATH);
            vSystem(cmd);
            logInfo(relayLogsLogName, "%s creat %s !\n", __FUNCTION__, EGS_DATA_EXPORT_PATH);
        }
        else
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "rm -f -R %s/*", EGS_DATA_EXPORT_PATH);
            vSystem(cmd);
        }
        
        memset(filePath, 0, sizeof(filePath));
        snprintf(filePath, sizeof(filePath), "%s/logList.csv", EGS_DATA_EXPORT_PATH);

        file = fopen(filePath, "w+");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
            uFree(data);
            close(fd);
            return ERROR;
        }

        Len = sprintf(extraHeaderInfo, "%c%c%cRelay,Result,Name,Extra,Type,Reason,Time,pic\n",0xEF,0xBB,0xBF);
        size = fwrite(extraHeaderInfo, 1, Len, file);
        if (size != Len)
        {
            logError(relayLogsLogName, "%s: write file error.", __FUNCTION__);
            close(fd);
            fclose(file);
            remove(filePath);
            uFree(data);
            return ERROR;
        }
        
        total = relayLogsListTotalGetByType(2);
        logDebug(relayLogsLogName, "%s: total=%d.", __FUNCTION__, total);
        i = 0;
        while(i < total)
        {
            Len = 0;
            searchResult = relayLogsFaceInfoSearch(SORT_INVALID, 1, 100, i);
            if (searchResult)
            {
                if (searchResult->row <= 0 || RELAY_LOGS_COLUMN_NUM != searchResult->column)
                {
                    logError(relayLogsLogName, "%s: search row=%d column=%d failed.", __FUNCTION__, searchResult->row, searchResult->column);
                    break;
                }
                
                for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                {
                    relayIndex = atoi(searchResult->result[j+1]);
                    resType = atoi(searchResult->result[j+2]);
                    uStrSafeCopy(type, sizeof(type), egsOpenTypeStrGet(resType));
                    resType = atoi(searchResult->result[j+10]);
                    uStrSafeCopy(reason, sizeof(reason), egsOpenReasonStrGet(resType));
                    resType = atoi(searchResult->result[j+3]);
                    uStrSafeCopy(result, sizeof(result), egsOpenResultStrGet(resType));
                    memset(timeStr, 0, sizeof(timeStr));
                    imTimetoStr(timeStr, atoi(searchResult->result[j+4]), sizeof(timeStr));

                    memset(picture1, 0, sizeof(picture1));
                    str = uStrReverseChr(searchResult->result[j+8], '/');
                    if (str)
                    {
                        uStrSafeCopy(picture1, FILE_NAME_LEN_MAX, str+1);
                    }
                    
                    Len += sprintf(data+Len, "%d,%s,%s,%s,%s,%s,%s,%s\n",relayIndex+1, result, searchResult->result[j+5], 
                        searchResult->result[j+6], type, reason, timeStr, picture1);
                }
                i += searchResult->row;
                relayLogsSearchResultFree(searchResult);
                searchResult = NULL;
                fwrite(data, 1, Len, file);
            }
            else
            {
                logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
                break;
            }
        }
        relayLogsSearchResultFree(searchResult);
        fclose(file);
        
        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/failLogs.tar.gz", EGS_DATA_EXPORT_PATH);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "cp -fp %s/* %s/", EGS_PICTURE_LOGS_FAIL_FACE_PATH, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -czf %s -C %s .", filePath, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);

        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/logList.csv", EGS_DATA_EXPORT_PATH);
        remove(filePath);

        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/failLogs.tar.gz", EGS_DATA_EXPORT_PATH);
        
        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: tar file open error.", __FUNCTION__);
            close(fd);
            remove(filePath);
            uFree(data);
            return ERROR;
        }
        
        Len = fread(extraHeaderInfo, 1, 256, file);
        while (Len > 0)
        {
            //mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
            writeLen = uSocketSafeWriteData(fd, extraHeaderInfo, Len);
            if (writeLen != Len)
            {
                logError(relayLogsLogName, "%s: write %d error.", __FUNCTION__, writeLen);
                fclose(file);
                close(fd);
                remove(filePath);
                return ERROR;
            }
            Len = fread(extraHeaderInfo, 1, 256, file);
        }

        fclose(file);
        remove(filePath);
    }

    uFree(data);
    close(fd);
    logDebug(relayLogsLogName, "%s finish .", __FUNCTION__);

    return OK;
}

void relayLogsInfoShow(relayLogsInfo_t *info)
{
    struct tm *tm = NULL;
    char timeStr[64];
    
    if (NULL == info)
    {
        printf("%s info error \n", __FUNCTION__);
        return;
    }
    printf("+++++ id[%d] Show +++++\n", info->id);

    tm = localtime(&info->openTime);
    strftime(timeStr, 64, "%Y/%m/%d %H:%M:%S", tm);

    printf("-> id=%d\n", info->id);
    printf("-> relay=%d\n", info->relay);
    printf("-> openType=%d\n", info->openType);
    printf("-> openResult=%d\n", info->openResult);
    printf("-> timeStr=%s\n", timeStr);
    printf("-> name=%s\n", info->userName);
    printf("-> extra=%s\n", info->extra);
    printf("-> recordPic=%s\n", info->recordPic);
    printf("-> currentPic=%s\n", info->currentPic);
}

void relayCurLogsInfoPrint()
{
    int total = relayLogsListTotalGet();
    int i = 0;
    relayLogsInfo_t info;
    
    printf("================LogsInfo==================\n");
    printf("-> total=%d\n", total);
    if (total > 0)
    {
        while (i < total)
        {
            memset(&info, 0, sizeof(relayLogsInfo_t));
            if (relayLogsInfoGetByIndex(i, &info) == IM_TABLE_SUCCESS)
            {
                relayLogsInfoShow(&info);
            }
            i++;
        }
    }
}



STATIC int32_t relayLogsDbEventResetPhoneProcess(const char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    storageResetType_e resetType;

    resetType = (storageResetType_e)eventParam;
    
    logInfo(relayLogsLogName, "%s: resetType=%d.", __FUNCTION__, resetType);
    
    if (resetType == STORAGE_RESET_ALL)
    {
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_RELAY, STORAGE_IOCTL_DELETE, NULL);
    }
    return 0;
}

STATIC status_t relayLogsDbTableInit(const char *fileName)
{
    int32_t i = 0;
    int32_t rc = SQLITE_OK;
    sqlite3 *db = NULL;
    char* errmsg = NULL;
    char targetPath[FILE_PATH_LEN_MAX];
    char cmdStr[1024];
    
    if (NULL == fileName)
    {
        logError(relayLogsLogName, "sdevDbEmbInitTable: param fileName is NULL.");
        return ERROR;
    }

    logDebug(relayLogsLogName, "%s: fileName=%s create.\n", __FUNCTION__, fileName);

    memset(targetPath, 0, sizeof(targetPath));
    sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, targetPath);
    
    rc = sqlite3_open(targetPath, &db);
    if (rc != SQLITE_OK)
    {
        logError(relayLogsLogName, "could not open the dbfile %s.", fileName);
        return ERROR;
    }

    rc = sqlite3_exec(db, DB_CREATE_RELAY_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(relayLogsLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    
    sqlite3_close(db);

    return OK;
    
}

STATIC imTableExecResult_e relayLogsInfoAddToDB(relayLogsInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;
    relayLogsInfo_t delInfo;
    uint64_t totalSize = 0, freeSize = 0;
    double usedRatio = 0.0;
    double inodesUsedRatio = 0.0;
    bool_t refreshSystemPartitionInfo = FALSE;

    if (NULL == info)
    {
        logError(relayLogsLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    ret = systemPartitionSizeGet("/userdata", &totalSize, &freeSize, &inodesUsedRatio);
    if (ret >= 0 && totalSize > 0)
    {
        usedRatio = 1.0 - ((double)freeSize / (double)totalSize);
        if (usedRatio > RELAY_LOG_USED_SIZE_RATIO)
        {
            /*删除旧的*/
            relayLogsInfoDelOldestRecord(RELAY_LOG_DELETE_NUM_MAX, RELAY_LOGS_DELETE_TYPE_ALL);
            refreshSystemPartitionInfo = TRUE;
        }
    }

    if (RELAY_OPEN_TYPE_FACE == info->openType)
    {
        if (TRUE == refreshSystemPartitionInfo)
        {
            inodesUsedRatio = 0.0;
            ret = systemPartitionSizeGet("/userdata", &totalSize, &freeSize, &inodesUsedRatio);
        }

        if (ret >= 0 && inodesUsedRatio > RELAY_LOG_INODES_USED_RATIO)
        {
            /*删除旧的*/
            relayLogsInfoDelOldestRecord(RELAY_LOG_DELETE_NUM_MAX, RELAY_LOGS_DELETE_TYPE_FACE);
        }
    }
    
    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_RELAY_LOGS_NUMS);
    curNums = relayLogsListTotalGet();
    if (curNums >= maxNums)
    {
        /*删除旧的*/
        memset(&delInfo, 0, sizeof(relayLogsInfo_t));
        relayLogsInfoGetByIndex(0, &delInfo);
        relayLogsInfoDelById(delInfo.id);
    }
    if (info->openTime == 0)
    {
        info->openTime = time(NULL);
    }

    column = RELAY_LOGS_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(relayLogsLogName, "%s: columnValueList uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RELAY);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%d", info->relay);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->openType);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RESULT);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->openResult);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->openTime);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_NAME);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->userName);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_EXTRA);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%s", info->extra);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RECORD_PIC);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%s", info->recordPic);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_CURRENT_PIC);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->currentPic);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_STATUS);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_REASON);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%d", info->reason);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_REFID);
    snprintf(columnValueList[10].columnValue, URL_LEN_MAX, "%s", info->refID);
    uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_FACE_PIC);
    snprintf(columnValueList[11].columnValue, URL_LEN_MAX, "%s", info->facePic);
    uStrSafeCopy(columnValueList[12].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_FACE_SIMILARITY);
    snprintf(columnValueList[12].columnValue, URL_LEN_MAX, "%s", info->faceSimilarity);
    uStrSafeCopy(columnValueList[13].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_FACE_RECT);
    snprintf(columnValueList[13].columnValue, URL_LEN_MAX, "%s", info->faceRect);
    
    //sDbBeginTransaction(sRelayDbPtr);
    ret = sDbAddRow(sRelayDbPtr, RELAY_LOGS_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        uFree(columnValueList);
        //sDbEndTransaction(sRelayDbPtr);
        return IM_TABLE_ERROR;
    }
    
    info->id = ret;
    //sDbEndTransaction(sRelayDbPtr);
    uFree(columnValueList);
    
    logInfo(relayLogsLogName, "%s success id=[%d].", __FUNCTION__, ret);
    
    return ret;
    
}


STATIC void relayLogTaskCenter()
{
    relayLogsInfo_t *info;
    
    while (1)
    {
        if (uListSize(sRelayLogList) <= 0)
        {
            sleep(5);
            continue;
        }
        
        sDbBeginTransaction(sRelayDbPtr);
        while (1)
        {
            info = uListRemove(sRelayLogList, 0);
            if (info)
            {
                relayLogsInfoAddToDB(info);
                uFree(info);
            }
            else
            {
                break;
            }
        }
        sDbEndTransaction(sRelayDbPtr);
    }
}

STATIC status_t relayLogsDbTransfer(const char *oldTableName)
{
    int32_t ret,total,i,j,result=OK;
    sDB *backDbPtr = NULL;
    sDbResult_t *searchResult = NULL;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;

    ret = relayLogsDbTableInit(SDEV_DB_FILE_RELAY_BACK);
    if (ret == ERROR)
    {
        logError(relayLogsLogName, "%s %s init error.", __FUNCTION__, SDEV_DB_FILE_RELAY_BACK);
        return ERROR;
    }
    backDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_RELAY_BACK);

    columnValueList = (columnValue_t *)uMalloc(20 * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(relayLogsLogName, "columnValueList uMalloc error.");
        result = ERROR;
        goto TRANS_FAIL;
    }

    total = relayLogsListTotalGetForName(oldTableName);
    logDebug(relayLogsLogName, "%s relay logs total=%d.", __FUNCTION__, total);

    if (total > 0)
    {
        uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RELAY);
        uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TYPE);
        uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RESULT);
        uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_TIME);
        uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_NAME);
        uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_EXTRA);
        uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_RECORD_PIC);
        uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_CURRENT_PIC);
        uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_STATUS);
        uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_REASON);
        uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_REFID);
        uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_FACE_PIC);
        uStrSafeCopy(columnValueList[12].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_FACE_SIMILARITY);
        uStrSafeCopy(columnValueList[13].columnName, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_FACE_RECT);
        column = RELAY_LOGS_COLUMN_NUM-1;

        i = 0;
        while(i < total)
        {
            searchResult = relayLogsInfoAllSearchByName(100, i, oldTableName);
            if (searchResult)
            {
                logDebug(relayLogsLogName, "%s relay logs row=%d,column=%d.", __FUNCTION__, searchResult->row, searchResult->column);
                if (searchResult->row <= 0)
                {
                    logError(relayLogsLogName, "%s: relay logs search row failed.", __FUNCTION__);
                    result = ERROR;
                    goto TRANS_FAIL;
                }
                
                for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                {

                    uStrSafeCopy(columnValueList[0].columnValue, URL_LEN_MAX, searchResult->result[j+1]);
                    uStrSafeCopy(columnValueList[1].columnValue, URL_LEN_MAX, searchResult->result[j+2]);
                    uStrSafeCopy(columnValueList[2].columnValue, URL_LEN_MAX, searchResult->result[j+3]);
                    uStrSafeCopy(columnValueList[3].columnValue, URL_LEN_MAX, searchResult->result[j+4]);
                    uStrSafeCopy(columnValueList[4].columnValue, URL_LEN_MAX, searchResult->result[j+5]);
                    uStrSafeCopy(columnValueList[5].columnValue, URL_LEN_MAX, searchResult->result[j+6]);
                    uStrSafeCopy(columnValueList[6].columnValue, URL_LEN_MAX, searchResult->result[j+7]);
                    uStrSafeCopy(columnValueList[7].columnValue, URL_LEN_MAX, searchResult->result[j+8]);
                    uStrSafeCopy(columnValueList[8].columnValue, URL_LEN_MAX, searchResult->result[j+9]);
                    uStrSafeCopy(columnValueList[9].columnValue, URL_LEN_MAX, searchResult->result[j+10]);
                    if (0 == strcasecmp("relaylogsV1", oldTableName))
                    {
                        uStrSafeCopy(columnValueList[10].columnValue, URL_LEN_MAX, searchResult->result[j+11]);
                    }

                    ret = sDbAddRow(backDbPtr, RELAY_LOGS_TABLE_NAME_STR, column, columnValueList);
                    if (ret < 0)
                    {
                        logError(relayLogsLogName, "%s: relay logs sDbAddRow error.", __FUNCTION__);
                        result = ERROR;
                        goto TRANS_FAIL;
                    }
                }
                i+=searchResult->row;
            }
            else
            {
                logError(relayLogsLogName, "%s: relay logs search error.", __FUNCTION__);
                result = ERROR;
                goto TRANS_FAIL;
            }
        }
    }

TRANS_FAIL:
    
    if (backDbPtr)
    {
        sDbClose(backDbPtr);
        backDbPtr = NULL;
    }
    if (columnValueList)
    {
        uFree(columnValueList);
        columnValueList = NULL;
    }

    relayLogsSearchResultFree(searchResult);

    if (result == OK)
    {
        char filePath[FILE_PATH_LEN_MAX];
        char cmd[FILE_PATH_LEN_MAX*2];

        sDbClose(sRelayDbPtr);
        sRelayDbPtr = NULL;
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_RELAY, STORAGE_IOCTL_DELETE, NULL);
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_RELAY_BACK, STORAGE_IOCTL_FILE_PATH_GET, filePath);
        sprintf(cmd, "mv %s/%s %s/%s", filePath, SDEV_DB_FILE_RELAY_BACK, filePath, SDEV_DB_FILE_RELAY);
        vSystem(cmd);
        sRelayDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_RELAY);
        logInfo(relayLogsLogName, "%s: success.", __FUNCTION__);
    }
    else 
    {
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_RELAY_BACK, STORAGE_IOCTL_DELETE, NULL);
        logError(relayLogsLogName, "%s: failed.", __FUNCTION__);
    }
    return result;

}

STATIC void relayLogsDbCompatibleProcess()
{
    char cmdStr[FILE_NAME_LEN_MAX] = {0};
    char relaylogTableName[FILE_NAME_LEN_MAX] = {0};
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;
    sDbResult_t *searchResult1 = NULL;
    int column = 0, ret = -1, i;
    char tableNameBasic[32] = "relayLogs";

    logInfo(relayLogsLogName, "%s start.", __FUNCTION__);

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logError(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return ;
    }
    
    sprintf(cmdStr, "select name from sqlite_master where type='table' order by name;");
    status = sDbExec(sRelayDbPtr, cmdStr, searchResult);
    logInfo(relayLogsLogName, "%s status=%d.", __FUNCTION__, status);
    if (OK == status && searchResult && SDEV_DB_FILE_RELAY_TABLE_NUM == searchResult->column)
    {
        int i = 0;
        column = searchResult->column;
        for (i = 0; i < searchResult->column; i++)
        {        
            if (!searchResult->result[i] || !searchResult->result[column+i])
            {
                continue;
            }
            
            if (0 == strncasecmp(tableNameBasic, searchResult->result[column+i], strlen(tableNameBasic)))
            {
                uStrSafeCopy(relaylogTableName, FILE_NAME_LEN_MAX, searchResult->result[column+i]);
                if (0 == strcasecmp(RELAY_LOGS_TABLE_NAME_STR, searchResult->result[column+i]))
                {
                    relayLogsSearchResultFree(searchResult);
                    return ;
                }
            }
            else
            {
                continue;
            }

        }
    }
    
    if (relayLogsDbTransfer((const)relaylogTableName) != OK)
    {
        logError(relayLogsLogName, "%s transfer failed.", __FUNCTION__);
    }
    
    if (searchResult)
    {
        relayLogsSearchResultFree(searchResult);
    }

    return ;


}

/**
 * @brief 打开数据库
 * @param void
 * @return OK/ERROR
 */
status_t relayLogsOpenDatabase()
{
    sRelayLogList = uListInit(TRUE);
    if (!sRelayLogList)
    {
        logError(relayLogsLogName, "%s: sRelayLogList init error.", __FUNCTION__);
    }
    taskSpawn(RELAY_LOG_TASK_NAME, RELAY_LOG_TASK_PRIORITY, 0, RELAY_LOG_TASK_STACK_SIZE, (FUNCPTR)relayLogTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    
    mtAddHttpGetFunc(NULL, RELAY_LOG_EXPORT, (FUNCPTR)relayDataHttpExport, MT_HTTP_GET_SYNC_SELF_RSP);
    
    if (ERROR == sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_RELAY, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        relayLogsDbTableInit(SDEV_DB_FILE_RELAY);
        sRelayDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_RELAY);
    }
    else
    {
        sRelayDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_RELAY);
        if (sRelayDbPtr)
        {
            relayLogsDbCompatibleProcess();
        }

    }
    //sRelayDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_RELAY);

    uEventCare(STORAGE_RESET_EVENT_NAME, relayLogsDbEventResetPhoneProcess, NULL);
    
    if (!sRelayDbPtr)
    {
        logError(relayLogsLogName, "%s: sDbOpen error.", __FUNCTION__);
        return ERROR;
    }
    
    return OK;
}

status_t relayLogsSubSearchInfoFree(subSearchInfo_t *subSearch)
{
    subSearchInfo_t *subSearchInfo = NULL;
    subSearchInfo_t *tmp = NULL;

    if (NULL == subSearch)
    {
        logWarn(relayLogsLogName, "%s: param error\n", __FUNCTION__);
        return ERROR;
    }
    
    for (subSearchInfo = subSearch; NULL != subSearchInfo;)
    {
        tmp = subSearchInfo->next;
        uFree(subSearchInfo);
        subSearchInfo = tmp;
    }

    return OK;
    
}


void relayLogsSearchResultFree(sDbResult_t *searchResult)
{
    if (NULL == searchResult)
    {
        logWarn(relayLogsLogName, "%s: param error\n", __FUNCTION__);
        return;
    }
    
    sDbFreeResult(sRelayDbPtr, (sDbResult_t*)searchResult);
    uFree(searchResult);
    searchResult = NULL;
}

/**
 * @brief 删除relaylog数据内容
 * 
 * @param delInfo 删除信息的约束结构体
 * @return imTableExecResult_e 
 */
imTableExecResult_e relayLogsDel(relayLogsDelInfo_t *delInfo)
{
    char cmdStr[128];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    switch (delInfo->type)
    {
        case RELAY_LOGS_ACCESS_INDEX:
            snprintf(cmdStr, sizeof(cmdStr), "delete from %s where id in (select id from %s where type = %d limit %d offset %d);", 
                            RELAY_LOGS_TABLE_NAME_STR, RELAY_LOGS_TABLE_NAME_STR, RELAY_OPEN_TYPE_FACE, delInfo->limit,delInfo->offset);
            break;
        case RELAY_LOGS_ACCESS_DATETIME:
            snprintf(cmdStr, sizeof(cmdStr), "delete from %s where  type = %d and time >=%d and time <=%d ;", 
                            RELAY_LOGS_TABLE_NAME_STR,RELAY_OPEN_TYPE_FACE,delInfo->startTime,delInfo->endTime);
            break;
        case RELAY_LOGS_DEVICE_INDEX:
            snprintf(cmdStr, sizeof(cmdStr), "delete from %s where id in (select id from %s limit %d offset %d);", 
                                    RELAY_LOGS_TABLE_NAME_STR,RELAY_LOGS_TABLE_NAME_STR,delInfo->limit,delInfo->offset);
            break;
        case RELAY_LOGS_DEVICE_DATETIME:
            snprintf(cmdStr, sizeof(cmdStr), "delete from %s where time >=%d and time <= %d;", 
                                            RELAY_LOGS_TABLE_NAME_STR,delInfo->startTime,delInfo->endTime);
            break;
        default:
            break;
    }
    logInfo(relayLogsLogName, "%s cmdStr = [%s].", __FUNCTION__, cmdStr);
    status = sDbExec(sRelayDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        relayLogsSearchResultFree(searchResult);
        return IM_TABLE_ERROR;
    }
    relayLogsSearchResultFree(searchResult);
    return IM_TABLE_SUCCESS;
}