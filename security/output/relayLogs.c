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
#include "vSotBaseDefs.h"
#include "configApi.h"
#include "osaSystem.h"
#include "uParaUrl.h"
#include "imCtiActionUrl.h"
#include "nmApi.h"
#include "cJSON.h"
#include "securityConfig.h"
#include "uSocket.h"
#include "curl_client.h"
#include "ulist.h"
#include "osa.h"
#include "sqlite3.h"
#include "uAsyncCall.h"
#include "uEvent.h"
#include "sysInfoApi.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <netdb.h>
#include <sys/vfs.h>
#include <unistd.h>

#define RELAY_LOG_INODES_USED_RATIO     0.8         //userdata分区inodes节点使用超过80%后删除部分过人记录
#define RELAY_LOG_USED_SIZE_RATIO       0.55        //userdata分区使用超过80%后删除部分过人记录
#define RELAY_LOG_DELETE_NUM_MAX        50         //userdata分区使用超过80%后删除50条
#define RELAY_LOGS_BUFFER_LEN_32_BYTES  32
#define RELAY_LOGS_BUFFER_LEN_128_BYTES  128
#define RELAY_LOGS_BUFFER_LEN_256_BYTES  256
#define RELAY_LOGS_BUFFER_LEN_512_BYTES  512

#define RELAY_LOG_HTTP_SEND_SIZE (sizeof(relayLogsInfo_t) * (RELAY_LOG_HTTP_SEND_NUM + 4))
#define RELAY_LOG_HTTP_SEND_NUM 100
#define AI_DETECT_LOG_HTTP_SEND_NUM 100
#define AI_DETECT_LOG_HTTP_SEND_SIZE (sizeof(aiDetectLogsInfo_t) * (AI_DETECT_LOG_HTTP_SEND_NUM + 4))
#define AV_RECORD_LOG_HTTP_SEND_NUM 100
#define AV_RECORD_LOG_HTTP_SEND_SIZE (sizeof(avRecordLogsInfo_t) * (AV_RECORD_LOG_HTTP_SEND_NUM + 4))


/**
 * @brief int转字符串
 * 
 */
#define SNPRINTF_INT_TO_STRING(buf,number) do {\
        if(NULL == buf)\
        {}\
        else\
        {memset(buf,0,sizeof(buf));snprintf(buf,sizeof(buf),"%d",number);}\
    } while (0)\

typedef struct
{
    sqlite3_stmt* stmtNormal;
    sqlite3_stmt* stmtPass;
    sqlite3_stmt* stmtStranger;
    sqlite3_stmt* stmtAiDetect;
    sqlite3_stmt* stmtAvRecord;
}relayLogsAddInfo_t;

STATIC char *relayLogsLogName = "relay.logs";
STATIC sDB *sRelayDbPtr = NULL;
STATIC ulist_t *sNormalRelayLogList = NULL;
STATIC ulist_t *sAiDetectLogList = NULL;
STATIC ulist_t *sAvRecordLogList = NULL;
STATIC ulist_t *sPassRelayLogList = NULL;
STATIC ulist_t *sStrangerRelayLogList = NULL;
STATIC relayLogsAddInfo_t addInfo;
STATIC int32_t normalRelayLogsMaxNums = 0;
STATIC int32_t faceRelayLogsMaxNums = 0;
STATIC int32_t aiDetectLogsMaxNums = 0;
STATIC int32_t avRecordLogsMaxNums = 0;
STATIC int32_t gNormalRelayLogsCurNums = 0;    /*记录当前正常log总共的数量*/
STATIC int32_t gPassFaceRelayLogsCurNums = 0;  /*记录当前过人记录总共的数量*/
STATIC int32_t gStrangerFaceRelayLogsCurNums = 0;  /*记录当前陌生人记录总共的数量*/
STATIC int32_t gAiDetectLogsCurNums = 0;    /*记录当前正常log总共的数量*/
STATIC int32_t gAvRecordLogsCurNums = 0;    /*记录当前正常log总共的数量*/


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
        case RELAY_OPEN_TYPE_CARD_AND_PWD:  return "card And Pwd";
        case RELAY_OPEN_TYPE_FACE_AND_CARD: return "face And Card";
        case RELAY_OPEN_TYPE_FACE_AND_PWD:  return "face And Pwd";
        case RELAY_OPEN_TYPE_BLUETOOTH:     return "bluetooth";   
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
        case RELAY_REASON_CARD_TIMEOUT:    return "card Timeout";
        case RELAY_REASON_PWD_TIMEOUT:     return "pwd Timeout";
        case RELAY_REASON_FACE_TIMEOUT:    return "face Timeout";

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


STATIC status_t relayLogsPicRemove(const char *tableName,int32_t id)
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
        status = sDbGetRow(sRelayDbPtr, tableName, id, &column, &columnValueList);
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
            else if(0 == strcasecmp(RELAY_ITEM_LOGS_RECORD_PIC, columnValueList[i].columnName))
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
                searchInfo.type = TYPE_ALL;
                uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");

                subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
                if (!subSearchInfo)
                {
                    vSotDebug(relayLogsLogName, "subSearchInfo uMalloc error \n");
                    return ERROR;
                }
                
                subSearchInfo->subType = SUB_TYPE_AND;
                subSearchInfo->type = TYPE_EQUAL;
                uStrSafeCopy(subSearchInfo->column, MAX_DB_ITEM_LEN, RELAY_ITEM_LOGS_EXTRA);
                snprintf(subSearchInfo->columnValue, MAX_DB_ITEM_LEN, "%s", extra);
                searchInfo.subSearch = subSearchInfo;

                memset(&searchResult, 0, sizeof(sDbResult_t));
                status = sDbSearch(sRelayDbPtr, tableName, &searchInfo, &searchResult);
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
        sprintf(cmd ,"rm -rf %s", EGS_PICTURE_LOGS_PATH);
        vSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd ,"rm -rf %s", EGS_IDENTITY_PATH);
        vSystem(cmd);
    }
    return OK;
}
STATIC status_t aiDetectLogsPicRemove(const char *tableName,int32_t id)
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
    char fullPath[FILE_PATH_LEN_MAX];
    
    if (id != -1)
    {
        status = sDbGetRow(sRelayDbPtr, tableName, id, &column, &columnValueList);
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
            if (0 == strcasecmp(AI_DETECT_LOGS_CURRENT_PIC, columnValueList[i].columnName))
            {
                if (strlen(columnValueList[i].columnValue))
                {
                    remove(columnValueList[i].columnValue);
                }
            }
        }
        uFree(columnValueList);
    }
    else
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd ,"rm -rf %s", EGS_PICTURE_DETECT_PATH);
        vSystem(cmd);
    }
    return OK;
}

STATIC status_t avRecordLogsVideoRemove(const char *tableName,int32_t id)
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
    char fullPath[FILE_PATH_LEN_MAX];
    
    if (id != -1)
    {
        status = sDbGetRow(sRelayDbPtr, tableName, id, &column, &columnValueList);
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
            if (0 == strcasecmp(AV_RECORD_ITEM_LOGS_LOCAL_PATH, columnValueList[i].columnName))
            {
                if (strlen(columnValueList[i].columnValue))
                {

                    remove(columnValueList[i].columnValue);
                }
            }
        }
        uFree(columnValueList);
    }
    else
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd ,"rm -rf %s", AV_RECORD_LOCAL_PATH);
        vSystem(cmd);
    }

    return OK;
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

int32_t relayLogsListTotalGetByType(relayLogsTable_e type)
{
    int32_t num = 0;
    #if 0
    char cmdStr[RELAY_LOGS_BUFFER_LEN_128_BYTES];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;
    
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return 0;
    }

    if (RELAY_LOGS_NORMAL_TABLE == type)
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "select count(*) from %s;", 
            NORMAL_RELAY_LOGS_TABLE_NAME_STR);
    }
    else if (RELAY_LOGS_PASS_TABLE == type)
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "select count(*) from %s;", 
        PASS_FACE_RELAY_LOGS_TABLE_NAME_STR);
    }
    else if (RELAY_LOGS_STRANGER_TABLE == type)
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "select count(*) from %s;", 
        STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR);
    }
    else 
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "SELECT (SELECT count(*) FROM %s)+(SELECT count(*) FROM %s) as count;", 
            PASS_FACE_RELAY_LOGS_TABLE_NAME_STR, STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR);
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
    #else
    if (RELAY_LOGS_NORMAL_TABLE == type)
    {
        num = gNormalRelayLogsCurNums;
    }
    else if (RELAY_LOGS_PASS_TABLE == type)
    {
        num = gPassFaceRelayLogsCurNums;
    }
    else if (RELAY_LOGS_STRANGER_TABLE == type)
    {
        num = gStrangerFaceRelayLogsCurNums;
    }
    else if (RELAY_AI_DETECT_TABLE == type)
    {
        num = gAiDetectLogsCurNums;
    }
    else if (RELAY_AV_RECORD_TABLE == type)
    {
        num = gAvRecordLogsCurNums;
    }
    else 
    {
        num = gPassFaceRelayLogsCurNums+gStrangerFaceRelayLogsCurNums;
    }
    #endif
    
    logDebug(relayLogsLogName, "%s: type=%d num=[%d].", __FUNCTION__, type, num);
    return num;
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
imTableExecResult_e relayLogsInfoGetByIndex(const char *tableName,int32_t rowIndex, relayLogsInfo_t *info)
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
    status = sDbSearch(sRelayDbPtr, tableName, &searchInfo, &searchResult);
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
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return 错误码
 */
imTableExecResult_e aiDetectLogsInfoGetByIndex(const char *tableName,int32_t rowIndex, aiDetectLogsInfo_t *info)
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
    status = sDbSearch(sRelayDbPtr, tableName, &searchInfo, &searchResult);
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
        
        if (0 == strcasecmp(AI_DETECT_ITEM_LOGS_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AI_DETECT_ITEM_LOGS_TYPE, searchResult.result[i]))
        {
            info->type = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AI_DETECT_ITEM_LOGS_RESULT, searchResult.result[i]))
        {
            info->result = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AI_DETECT_ITEM_LOGS_TIME, searchResult.result[i]))
        {
            info->issuingTime = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AI_DETECT_ITEM_LOGS_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AI_DETECT_LOGS_CURRENT_PIC, searchResult.result[i]))
        {
            snprintf(info->picturePath, sizeof(info->picturePath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AI_DETECT_LOGS_EXTRA, searchResult.result[i]))
        {
            snprintf(info->extra, sizeof(info->extra), "%s", searchResult.result[column+i]);
        }
        else
        {
            /*do nothing*/
        }
    }
    
    sDbFreeResult(sRelayDbPtr, &searchResult);
    return IM_TABLE_SUCCESS;
    
}

imTableExecResult_e avRecordLogsInfoGetByIndex(const char *tableName,int32_t rowIndex, avRecordLogsInfo_t *info)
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
    status = sDbSearch(sRelayDbPtr, tableName, &searchInfo, &searchResult);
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

        if (0 == strcasecmp(AV_RECORD_ITEM_LOGS_ID, searchResult.result[i]))
        {
            info->id = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AV_RECORD_ITEM_LOGS_TIME, searchResult.result[i]))
        {
            info->time = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AV_RECORD_ITEM_LOGS_FILE_NAME, searchResult.result[i]))
        {
            snprintf(info->fileName, sizeof(info->fileName), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AV_RECORD_ITEM_LOGS_SOURCE, searchResult.result[i]))
        {
            info->source = atoi(searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AV_RECORD_ITEM_LOGS_LOCAL_PATH, searchResult.result[i]))
        {
            snprintf(info->localPath, sizeof(info->localPath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AV_RECORD_ITEM_LOGS_SERVER_PATH, searchResult.result[i]))
        {
            snprintf(info->serverPath, sizeof(info->serverPath), "%s", searchResult.result[column+i]);
        }
        else if (0 == strcasecmp(AV_RECORD_ITEM_LOGS_EXTRA, searchResult.result[i]))
        {
            snprintf(info->extra, sizeof(info->extra), "%s", searchResult.result[column+i]);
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
 *@brief 获取数据库中人脸信息。
 *@param faceType 0:过人记录  1:陌生人记录 
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *relayLogsFaceInfoSearch(const char *tableName, searchSort_e sort, int32_t faceType, int32_t limitNums, int32_t offset)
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
    if (NULL == subSearchInfo)
    {
        vSotDebug(relayLogsLogName, "subSearchInfo uMalloc error.");
        return NULL;
    }
    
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
    
    status = sDbSearch(sRelayDbPtr, tableName, &searchInfo, searchResult);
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
 *@brief 获取人脸开门日志。
 *@param limitNums:获取条数
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *faceRelayLogsFaceInfoSearchByLimit(const char *tableName,int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");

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
    
    status = sDbSearch(sRelayDbPtr, tableName, &searchInfo, searchResult);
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
 *@brief 获取人形检测抓拍记录。
 *@param limitNums:获取条数
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *aiDetetcLogsInfoSearchByLimit(const char *tableName,int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");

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
    
    status = sDbSearch(sRelayDbPtr, tableName, &searchInfo, searchResult);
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

sDbResult_t *avRecordLogsInfoSearchByLimit(const char* tableName, int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_ALL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");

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

    status = sDbSearch(sRelayDbPtr, tableName, &searchInfo, searchResult);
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
}

/**
 *@brief 获取数据库中人脸信息。
 *@param result:过人记录类型  startTime:开始时间            endTime:结束时间
 *@return 搜索结果 要用 relayLogsSearchResultFree 释放
 */
sDbResult_t *relayLogsFaceInfoSearchByTime(char *result, int startTime, int endTime, int32_t limitNums, int32_t offset)
{
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    char sqlStr[RELAY_LOGS_BUFFER_LEN_512_BYTES] = {0};
    if(0 != limitNums)
    {
        if (0 == strcmp(result, "success"))
        {
            snprintf(sqlStr, sizeof(sqlStr), "select * from %s where %s >= %d and %s <= %d limit %d offset %d;", 
                                            PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_TIME,startTime,RELAY_ITEM_LOGS_TIME,endTime,
                                            limitNums,offset);
        }
        else if (0 == strcmp(result, "failed"))
        {
            snprintf(sqlStr, sizeof(sqlStr), "select * from %s where %s >= %d and %s <= %d limit %d offset %d;", 
                                            STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_TIME,startTime,RELAY_ITEM_LOGS_TIME,endTime,
                                            limitNums,offset);
        }
        else
        {
            snprintf(sqlStr,sizeof(sqlStr),"select * from (select * from %s where %s >= %d and %s <= %d limit %d offset %d) UNION ALL select * from (select * from %s where %s >= %d and %s <= %d limit %d offset %d);",
                                            PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_TIME,startTime,RELAY_ITEM_LOGS_TIME,endTime,
                                            limitNums,offset,
                                            STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_TIME,startTime,RELAY_ITEM_LOGS_TIME,endTime,
                                            limitNums,offset);
        }
    }
    else
    {
        if (0 == strcmp(result, "success"))
        {
            snprintf(sqlStr, sizeof(sqlStr), "select * from %s where %s >= %d and %s <= %d;", 
                                            PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_TIME,startTime,
                                            RELAY_ITEM_LOGS_TIME,endTime);
        }
        else if (0 == strcmp(result, "failed"))
        {
            snprintf(sqlStr, sizeof(sqlStr), "select * from %s where %s >= %d and %s <= %d;", 
                                            STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_TIME,startTime,
                                            RELAY_ITEM_LOGS_TIME,endTime);
        }
        else
        {
            snprintf(sqlStr,sizeof(sqlStr),"select * from (select * from %s where %s >= %d and %s <= %d) UNION ALL select * from (select * from %s where %s >= %d and %s <= %d);",
                                            PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_TIME,startTime,RELAY_ITEM_LOGS_TIME,endTime,
                                            STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_TIME,startTime,RELAY_ITEM_LOGS_TIME,endTime);
        }
    }
    

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }

    status = sDbExec(sRelayDbPtr,sqlStr,searchResult);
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

STATIC sDbResult_t *relayLogsNormalInfoSearch(const char *tableName, searchSort_e sort, int32_t limitNums, int32_t offset)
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
sDbResult_t *relayLogsInfoSearchBySqlStr(cJSON *responseData,const char* sql, uint32_t sqlLen)
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;
    cJSON *cardDataItem = NULL;
    cJSON *dataItem = NULL;
    relayLogsInfo_t info = {0};
    const char* msg = NULL;
    char buf[RELAY_LOGS_BUFFER_LEN_32_BYTES] = {0};
    if ((NULL == sql || 0 == strlen(sql)) || (NULL == sRelayDbPtr->db))
    {
        return ERROR;
    }

    result = sqlite3_prepare_v2(sRelayDbPtr->db, sql, sqlLen, &stmt, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return ERROR;
    }
    else
    {
        dataItem = cJSON_CreateArray();
        cJSON_AddItemToObject(responseData, "data", dataItem);
        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            cardDataItem = cJSON_CreateObject();
            memset(&info,0,sizeof(relayLogsInfo_t));
            info.id = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_ID_DB_NUM);
            SNPRINTF_INT_TO_STRING(buf,info.id);
            cJSON_AddStringToObject(cardDataItem, "id", buf);

            info.relay = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_RELAY_DB_NUM);
            SNPRINTF_INT_TO_STRING(buf,info.relay);
            cJSON_AddStringToObject(cardDataItem, "relay", buf);

            info.openType = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_TYPE_DB_NUM);
            SNPRINTF_INT_TO_STRING(buf,info.openType);
            cJSON_AddStringToObject(cardDataItem, "openType", buf);

            info.openResult = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_RESULT_DB_NUM);
            SNPRINTF_INT_TO_STRING(buf,info.openResult);
            cJSON_AddStringToObject(cardDataItem, "openResult", buf);

            info.openTime = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_TIME_DB_NUM);
            SNPRINTF_INT_TO_STRING(buf,info.openTime);
            cJSON_AddStringToObject(cardDataItem, "openTime", buf);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_NAME_DB_NUM);
            snprintf(info.userName, sizeof(info.userName), "%s", msg);
            cJSON_AddStringToObject(cardDataItem, "userName", info.userName);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_EXTRA_DB_NUM);
            snprintf(info.extra, sizeof(info.extra), "%s", msg);
            cJSON_AddStringToObject(cardDataItem, "extra", info.extra);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_RECORD_PIC_DB_NUM);
            snprintf(info.recordPic, sizeof(info.recordPic), "%s", msg);
            cJSON_AddStringToObject(cardDataItem, "picture1", info.recordPic);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_CURRENT_PIC_DB_NUM);
            snprintf(info.currentPic, sizeof(info.currentPic), "%s", msg);
            cJSON_AddStringToObject(cardDataItem, "picture2", info.currentPic);

            info.status = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_STATUS_DB_NUM);
            SNPRINTF_INT_TO_STRING(buf,info.status);
            cJSON_AddStringToObject(cardDataItem, "status", buf);

            info.reason = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_REASON_DB_NUM);
            SNPRINTF_INT_TO_STRING(buf,info.reason);
            cJSON_AddStringToObject(cardDataItem, "reason", buf);

            cJSON_AddItemToArray(dataItem, cardDataItem);
        }
        sqlite3_finalize(stmt);
        stmt = NULL;
    }

    return OK;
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
    
    status = sDbSearch(sRelayDbPtr, NORMAL_RELAY_LOGS_TABLE_NAME_STR, &searchInfo, searchResult);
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
    char cmdStr[RELAY_LOGS_BUFFER_LEN_128_BYTES];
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
                                                        NORMAL_RELAY_LOGS_TABLE_NAME_STR,startTime,endTime);
    
    status = sDbExec(sRelayDbPtr, cmdStr, searchResult);
    if (OK != status || searchResult->row == 0)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    return searchResult;
}

sDbResult_t *relayLogsInfoSearchSqlStr(const char *cmdStr, char *tableName)
{
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }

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

/**
 * @brief 批量删除face relay log
 * @param delNums:需要删除的条数
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsTableTypeDel(const char *tableName,int32_t delNum)
{
    char cmdStr[RELAY_LOGS_BUFFER_LEN_128_BYTES];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "delete from %s where id in(select id from %s limit %d);", 
                                                        tableName, tableName, delNum);

    status = sDbExec(sRelayDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        relayLogsSearchResultFree(searchResult);
        return IM_TABLE_ERROR;
    }
    
    relayLogsSearchResultFree(searchResult);

    if (strcmp(tableName, PASS_FACE_RELAY_LOGS_TABLE_NAME_STR) == 0)
    {
        gPassFaceRelayLogsCurNums -= delNum;
        if (gPassFaceRelayLogsCurNums < 0)
        {
            gPassFaceRelayLogsCurNums = 0;
        }
    }
    else if (strcmp(tableName, STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR) == 0)
    {
        gStrangerFaceRelayLogsCurNums -= delNum;
        if (gStrangerFaceRelayLogsCurNums < 0)
        {
            gStrangerFaceRelayLogsCurNums = 0;
        }
    }
    return IM_TABLE_SUCCESS;
}


/**
 * @brief 批量删除normal relay log
 * @param delNums:需要删除的条数
 * @return 返回执行结果
 */
imTableExecResult_e normalRelayLogsInfoBatchDel(int32_t delNum)
{
    char cmdStr[RELAY_LOGS_BUFFER_LEN_128_BYTES];
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logError(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    snprintf(cmdStr, sizeof(cmdStr), "delete from %s where id in(select id from %s limit %d);", 
                                                        NORMAL_RELAY_LOGS_TABLE_NAME_STR, NORMAL_RELAY_LOGS_TABLE_NAME_STR,delNum);

    status = sDbExec(sRelayDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        relayLogsSearchResultFree(searchResult);
        return IM_TABLE_ERROR;
    }
    
    relayLogsSearchResultFree(searchResult);

    gNormalRelayLogsCurNums -= delNum;
    if (gNormalRelayLogsCurNums < 0)
    {
        gNormalRelayLogsCurNums = 0;
    }
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除最早的开门记录-normal
 * @param delNums:需要删除的条数
 * @return 返回执行结果
 */
imTableExecResult_e normalRelayLogsInfoDelOldestRecord(int32_t delNums)
{
    return normalRelayLogsInfoBatchDel(delNums);
}

/**
 * @brief 删除最早的开门记录-face
 * @param delNums:需要删除的条数
 * @return 返回执行结果
 */
imTableExecResult_e faceRelayLogsInfoDelOldestRecord(const char *tableName,int32_t delNums)
{
    int32_t i = 0, start = 0;
    sDbResult_t *searchResult = NULL;
    imTableExecResult_e result = IM_TABLE_ERROR;

    searchResult = faceRelayLogsFaceInfoSearchByLimit(tableName,delNums, 0);
    if (NULL == searchResult)
    {
        logError(relayLogsLogName, "%s faceRelayLogsFaceInfoSearchByLimit error", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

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

    result = relayLogsTableTypeDel(tableName,delNums);


    return result;
}
/**
 * @brief 删除最早的抓拍记录
 * @param delNums:需要删除的条数
 * @return 返回执行结果
 */
imTableExecResult_e aiDetectLogsInfoDelOldestRecord(const char *tableName,int32_t delNums)
{
    int32_t i = 0, start = 0;
    sDbResult_t *searchResult = NULL;
    imTableExecResult_e result = IM_TABLE_ERROR;

    searchResult = aiDetetcLogsInfoSearchByLimit(tableName,delNums, 0);
    if (NULL == searchResult)
    {
        logError(relayLogsLogName, "%s faceRelayLogsFaceInfoSearchByLimit error", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {

        if (strlen(searchResult->result[i+AI_DETECT_LOGS_CURRENT_PIC_DB_NUM]) > 0)/*recordPicture*/
        {
            remove(searchResult->result[i+AI_DETECT_LOGS_CURRENT_PIC_DB_NUM]);
        }
    }
    
    relayLogsSearchResultFree(searchResult);

    result = relayLogsTableTypeDel(tableName,delNums);


    return result;
}

imTableExecResult_e avRecordLogsInfoDelOldestRecord(const char *tableName,int32_t delNums)
{
    int32_t i = 0, start = 0;
    sDbResult_t *searchResult = NULL;
    imTableExecResult_e result = IM_TABLE_ERROR;

    searchResult = avRecordLogsInfoSearchByLimit(tableName,delNums, 0);
    if (NULL == searchResult)
    {
        logError(relayLogsLogName, "%s  error", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    for (i = searchResult->column; i < (searchResult->row+1)*(searchResult->column); i+=searchResult->column)
    {
        if (strlen(searchResult->result[i+AV_RECORD_LOGS_LOCAL_PATH_DB_NUM]) > 0)/*recordPicture*/
        {
            remove(searchResult->result[i+AV_RECORD_LOGS_LOCAL_PATH_DB_NUM]);
        }
    }
    
    relayLogsSearchResultFree(searchResult);

    result = relayLogsTableTypeDel(tableName,delNums);

    return result;
}

/**
 * @brief 删除所有开门记录和识别成功的人脸数据
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoDelAll()
{
    status_t status = ERROR;

    status = sDbClearTable(sRelayDbPtr, NORMAL_RELAY_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    else
    {
        gNormalRelayLogsCurNums = 0;
    }

    status = sDbClearTable(sRelayDbPtr, PASS_FACE_RELAY_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    else
    {
        gPassFaceRelayLogsCurNums = 0;
    }
    
    status = sDbClearTable(sRelayDbPtr, STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    else
    {
        gStrangerFaceRelayLogsCurNums = 0;
    }


    logInfo(relayLogsLogName, "%s OK.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

/**
 * @brief 删除所有开门记录和所有开门照片
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e relayLogsInfoClean()
{
    status_t status = ERROR;

    status = sDbClearTable(sRelayDbPtr, NORMAL_RELAY_LOGS_TABLE_NAME_STR);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    else 
    {
        gNormalRelayLogsCurNums = 0;
    }
    
    logInfo(relayLogsLogName, "%s OK.", __FUNCTION__);
    return IM_TABLE_SUCCESS;
}

imTableExecResult_e relayLogsInfoDelByType(relayLogsTable_e type)
{
    status_t res = OK;
    char cmdStr[RELAY_LOGS_BUFFER_LEN_128_BYTES] = {0};
    char tableName[RELAY_LOGS_BUFFER_LEN_32_BYTES] = {0};
    
    if (RELAY_LOGS_NORMAL_TABLE == type)
    {
        snprintf(tableName,sizeof(tableName),"%s",NORMAL_RELAY_LOGS_TABLE_NAME_STR);
    }
    else if (RELAY_LOGS_PASS_TABLE == type)
    {
        snprintf(tableName,sizeof(tableName),"%s",PASS_FACE_RELAY_LOGS_TABLE_NAME_STR);
        sprintf(cmdStr,"rm -rf %s %s",EGS_PICTURE_LOGS_SUCCESS_FACE_PATH,EGS_SUCCESS_SCENE_LOGS_PATH);
        vSystem(cmdStr);
    }
    else if (RELAY_LOGS_STRANGER_TABLE == type)
    {
        snprintf(tableName,sizeof(tableName),"%s",STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR);
        sprintf(cmdStr,"rm -rf %s %s",EGS_PICTURE_LOGS_FAIL_FACE_PATH,EGS_FAIL_SCENE_LOGS_PATH);
        vSystem(cmdStr);
    }
    else if (RELAY_AI_DETECT_TABLE == type)
    {
        snprintf(tableName,sizeof(tableName),"%s",AI_DETECT_LOGS_TABLE_NAME_STR);
        sprintf(cmdStr,"rm -rf %s",EGS_PICTURE_DETECT_PATH);
        vSystem(cmdStr);
    }
    else if (RELAY_AV_RECORD_TABLE == type)
    {
        snprintf(tableName,sizeof(tableName),"%s",AV_RECORD_LOGS_TABLE_NAME_STR);
        sprintf(cmdStr,"rm -rf %s",AV_RECORD_LOCAL_PATH);
        vSystem(cmdStr);
    }

    res = sDbClearTable(sRelayDbPtr, tableName);

    if (ERROR==res)
    {
        logError(relayLogsLogName, "%s error %d.", __FUNCTION__, type);
        return IM_TABLE_ERROR;
    }

    if (RELAY_LOGS_NORMAL_TABLE == type)
    {
        gNormalRelayLogsCurNums = 0;
    }
    else if (RELAY_LOGS_PASS_TABLE == type)
    {
        gPassFaceRelayLogsCurNums = 0;
    }
    else if (RELAY_LOGS_STRANGER_TABLE == type)
    {
        gStrangerFaceRelayLogsCurNums = 0;
    }
    else if (RELAY_AI_DETECT_TABLE == type)
    {
        gAiDetectLogsCurNums = 0;
    }
    else if (RELAY_AV_RECORD_TABLE == type)
    {
        gAvRecordLogsCurNums = 0;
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
imTableExecResult_e relayLogsInfoDelById(const char *tableName,int32_t id)
{
    status_t status = ERROR;
    
    relayLogsPicRemove(tableName,id);
        
    status = sDbDeleteRow(sRelayDbPtr, tableName, id);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    
    if (strcmp(tableName, NORMAL_RELAY_LOGS_TABLE_NAME_STR) == 0)
    {
        gNormalRelayLogsCurNums -= 1;
        if (gNormalRelayLogsCurNums < 0)
        {
            gNormalRelayLogsCurNums = 0;
        }
    }
    else if (strcmp(tableName, PASS_FACE_RELAY_LOGS_TABLE_NAME_STR) == 0)
    {
        gPassFaceRelayLogsCurNums -= 1;
        if (gPassFaceRelayLogsCurNums < 0)
        {
            gPassFaceRelayLogsCurNums = 0;
        }
    }
    else if (strcmp(tableName, STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR) == 0)
    {
        gStrangerFaceRelayLogsCurNums -= 1;
        if (gStrangerFaceRelayLogsCurNums < 0)
        {
            gStrangerFaceRelayLogsCurNums = 0;
        }
    }
    logError(relayLogsLogName, "%s id=[%d]OK.", __FUNCTION__, id);
    return IM_TABLE_SUCCESS; 
}
/**
 * @brief 删除指定的抓拍记录
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e aiDetetcLogsInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    aiDetectLogsPicRemove(AI_DETECT_LOGS_TABLE_NAME_STR,id);

    status = sDbDeleteRow(sRelayDbPtr, AI_DETECT_LOGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }
    
    gAiDetectLogsCurNums -= 1;
    if (gAiDetectLogsCurNums < 0)
    {
        gAiDetectLogsCurNums = 0;
    }
    logError(relayLogsLogName, "%s id=[%d]OK.", __FUNCTION__, id);
    return IM_TABLE_SUCCESS; 
}

imTableExecResult_e avRecordLogsInfoDelById(int32_t id)
{
    status_t status = ERROR;
    
    avRecordLogsVideoRemove(AV_RECORD_LOGS_TABLE_NAME_STR,id);

    status = sDbDeleteRow(sRelayDbPtr, AV_RECORD_LOGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s id=[%d]error.", __FUNCTION__, id);
        return IM_TABLE_ERROR;
    }

    gAvRecordLogsCurNums -= 1;
    if (gAvRecordLogsCurNums < 0)
    {
        gAvRecordLogsCurNums = 0;
    }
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

    if (NULL == sNormalRelayLogList)
    {
        logError(relayLogsLogName, "%s sNormalRelayLogList error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL == sPassRelayLogList)
    {
        logError(relayLogsLogName, "%s sPassRelayLogList error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL == sStrangerRelayLogList)
    {
        logError(relayLogsLogName, "%s sStrangerRelayLogList error.", __FUNCTION__);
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
    if(RELAY_OPEN_TYPE_FACE == info->openType)
    {
        if(RELAY_OPEN_SUCCESS == info->openResult)
        {
            uListAppend(sPassRelayLogList, (addr_t)tempInfo);
        }
        else
        {
            uListAppend(sStrangerRelayLogList, (addr_t)tempInfo);
        }
    }
    else
    {
        uListAppend(sNormalRelayLogList, (addr_t)tempInfo);
    }

    egsRelayLogUdpReport(info);

    imCtiActionUrlAlarmReport(VSOT_ACTION_URL_NONE, CTI_EGS_OPENING_LOG, (void *)info);

    return IM_TABLE_SUCCESS;
}

/**
 * @brief 添加检测记录
 * @param info 要添加的信息
 * @return 操作结果
 */
imTableExecResult_e aiDetectLogsInfoAdd(aiDetectLogsInfo_t *info)
{
    aiDetectLogsInfo_t *tempInfo  = NULL;

    if (NULL == sAiDetectLogList)
    {
        logError(relayLogsLogName, "%s sAiDetectLogList error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    
    tempInfo = malloc(sizeof(aiDetectLogsInfo_t));
    if (NULL == tempInfo)
    {
        logError(relayLogsLogName, "%s malloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memcpy(tempInfo, info, sizeof(aiDetectLogsInfo_t));

    uListAppend(sAiDetectLogList, (addr_t)tempInfo);

    return IM_TABLE_SUCCESS;
}

imTableExecResult_e avRecordLogsInfoAdd(avRecordLogsInfo_t *info)
{
    avRecordLogsInfo_t *tempInfo  = NULL;
    
    if (NULL == sAvRecordLogList)
    {
        logError(relayLogsLogName, "%s sAvRecordLogList error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    tempInfo = uMalloc(sizeof(avRecordLogsInfo_t));
    if (NULL == tempInfo)
    {
        logError(relayLogsLogName, "%s malloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    
    memcpy(tempInfo, info, sizeof(avRecordLogsInfo_t));
    
    uListAppend(sAvRecordLogList, (addr_t)tempInfo);
    
    return IM_TABLE_SUCCESS;
}

STATIC int32_t relayLogsInfoToStr(char* data, int32_t index, const relayLogsInfo_t* info)
{
    int32_t len = 0;
    char timeStr[64] = {0};
    char picture1[FILE_NAME_LEN_MAX];
    char picture2[FILE_NAME_LEN_MAX];
    char *str = NULL;

    if (NULL == data || NULL == info || index >= RELAY_LOG_HTTP_SEND_SIZE)
    {
        return 0;
    }

    imTimetoStr(timeStr, info->openTime, sizeof(timeStr));
    if(RELAY_OPEN_TYPE_FACE == info->openType)
    {
        memset(picture2, 0, sizeof(picture2));
        str = uStrReverseChr(info->currentPic, '/');
        if (str)
        {
            uStrSafeCopy(picture2, FILE_NAME_LEN_MAX, str+1);
        }
        if(RELAY_OPEN_SUCCESS == info->openResult)
        {
            memset(picture1, 0, sizeof(picture1));
            str = uStrReverseChr(info->recordPic, '/');
            if (str)
            {
                uStrSafeCopy(picture1, FILE_NAME_LEN_MAX, str+1);
            }
            len += sprintf(data + index, "%d,%s,%s,%s,%s,%s,%s,%s\n",info->relay + 1, egsOpenResultStrGet(info->openResult),
                        info->userName, info->extra, egsOpenTypeStrGet(info->openType), timeStr, picture1, picture2);
        }
        else
        {
            len += sprintf(data + index, "%d,%s,%s,%s,%s,%s,%s,%s\n",info->relay + 1, egsOpenResultStrGet(info->openResult),
                        info->userName, info->extra, egsOpenTypeStrGet(info->openType), egsOpenReasonStrGet(info->reason),timeStr, picture2);
        }
        
    }
    else
    {
        len = sprintf(data + index, "%d,%s,%s,%s,%s,%s,%s\n", info->relay + 1, egsOpenResultStrGet(info->openResult),
                        info->userName, info->extra, egsOpenTypeStrGet(info->openType), egsOpenReasonStrGet(info->reason), timeStr);
    }
    
    return len;
}
STATIC int32_t aiDetectLogsInfoToStr(char* data, int32_t index, const aiDetectLogsInfo_t* info)
{
    int32_t len = 0;
    char timeStr[64] = {0};
    char picture1[FILE_NAME_LEN_MAX];
    char picture2[FILE_NAME_LEN_MAX];
    char *str = NULL;

    if (NULL == data || NULL == info || index >= RELAY_LOG_HTTP_SEND_SIZE)
    {
        return 0;
    }

    imTimetoStr(timeStr, info->issuingTime, sizeof(timeStr));
    
    len = sprintf(data + index, "%d,%d,%d,%s,%s,%s\n", info->type, info->result, info->source, info->picturePath, info->extra,  timeStr);

    return len;
}

STATIC int32_t avRelayLogsInfoToStr(char* data, int32_t index, const avRecordLogsInfo_t* info)
{
    int32_t len = 0;
    char timeStr[64] = {0};

    if (NULL == data || NULL == info || index >= RELAY_LOG_HTTP_SEND_SIZE)
    {
        return 0;
    }

    imTimetoStr(timeStr, info->time, sizeof(timeStr));

    len = sprintf(data + index, "%s,%s,%s,%d,%s,%s\n",info->fileName, info->localPath, info->serverPath, info->source, info->extra, timeStr);

    return len;
}

STATIC status_t normalRelayLogsHttpExportBySqlStr(int32_t socket, const char* sql, uint32_t sqlLen)
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;

    if ((NULL == sql || 0 == strlen(sql)) || (NULL == sRelayDbPtr->db))
    {
        return ERROR;
    }
    result = sqlite3_prepare_v2(sRelayDbPtr->db, sql, sqlLen, &stmt, NULL);

    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return ERROR;
    }
    else
    {
        int32_t num = 0, len = 0;
        char* data = NULL;
        char extraHeaderInfo[256] = {0};

        data = (char*)uMalloc(RELAY_LOG_HTTP_SEND_SIZE);

        if (NULL == data)
        {
            logError(relayLogsLogName, "%s: data malloc error.", __FUNCTION__);
            return ERROR;
        }

        memset(data, 0, RELAY_LOG_HTTP_SEND_SIZE);
        len = 0;
        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            relayLogsInfo_t info = {0};
            const char* msg = NULL;

            info.id = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_ID_DB_NUM);
            info.relay = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_RELAY_DB_NUM);
            info.openType = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_TYPE_DB_NUM);
            info.openResult = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_RESULT_DB_NUM);
            info.openTime = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_TIME_DB_NUM);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_NAME_DB_NUM);
            snprintf(info.userName, sizeof(info.userName), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_EXTRA_DB_NUM);
            snprintf(info.extra, sizeof(info.extra), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_RECORD_PIC_DB_NUM);
            snprintf(info.recordPic, sizeof(info.recordPic), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_CURRENT_PIC_DB_NUM);
            snprintf(info.currentPic, sizeof(info.currentPic), "%s", msg);

            info.status = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_STATUS_DB_NUM);
            info.reason = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_REASON_DB_NUM);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_REFID_DB_NUM);
            snprintf(info.refID, sizeof(info.refID), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_FACE_PIC_DB_NUM);
            snprintf(info.facePic, sizeof(info.facePic), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_FACE_SIMILARITY_DB_NUM);
            snprintf(info.faceSimilarity, sizeof(info.faceSimilarity), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_FACE_RECT_DB_NUM);
            snprintf(info.faceRect, sizeof(info.faceRect), "%s", msg);

            len += relayLogsInfoToStr(data, len, &info);
            num++;
            if (RELAY_LOG_HTTP_SEND_NUM <= num)
            {
                mtHttpSendMsgBody(socket, data, len);
                len = 0;
                num = 0;
                memset(data, 0, RELAY_LOG_HTTP_SEND_SIZE);
            }
            else
            {
                //do nothing
            }
        }

        sqlite3_finalize(stmt);
        stmt = NULL;
        if (0 < len)
        {
            mtHttpSendMsgBody(socket, data, len);
        }

        mtHttpSendMsgBody(socket, "0", strlen("0"));
        uFree(data);
        data = NULL;
    }

    return OK;
}
STATIC status_t faceRelayLogsHttpExportBySqlStr(const char* sql, uint32_t sqlLen, FILE *file)
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;

    if ((NULL == sql || 0 == strlen(sql)) ||(NULL == file || (NULL == sRelayDbPtr->db)))
    {
        return ERROR;
    }

    result = sqlite3_prepare_v2(sRelayDbPtr->db, sql, sqlLen, &stmt, NULL);

    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return ERROR;
    }
    else
    {
        int32_t num = 0, len = 0;
        char* data = NULL;
        char extraHeaderInfo[256] = {0};

        data = (char*)uMalloc(RELAY_LOG_HTTP_SEND_SIZE);

        if (NULL == data)
        {
            logError(relayLogsLogName, "%s: data malloc error.", __FUNCTION__);
            return ERROR;
        }

        memset(data, 0, RELAY_LOG_HTTP_SEND_SIZE);

        len = 0;

        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            relayLogsInfo_t info = {0};
            const char* msg = NULL;

            info.id = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_ID_DB_NUM);
            info.relay = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_RELAY_DB_NUM);
            info.openType = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_TYPE_DB_NUM);
            info.openResult = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_RESULT_DB_NUM);
            info.openTime = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_TIME_DB_NUM);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_NAME_DB_NUM);
            snprintf(info.userName, sizeof(info.userName), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_EXTRA_DB_NUM);
            snprintf(info.extra, sizeof(info.extra), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_RECORD_PIC_DB_NUM);
            snprintf(info.recordPic, sizeof(info.recordPic), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_CURRENT_PIC_DB_NUM);
            snprintf(info.currentPic, sizeof(info.currentPic), "%s", msg);

            info.status = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_STATUS_DB_NUM);
            info.reason = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_REASON_DB_NUM);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_REFID_DB_NUM);
            snprintf(info.refID, sizeof(info.refID), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_FACE_PIC_DB_NUM);
            snprintf(info.facePic, sizeof(info.facePic), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_FACE_SIMILARITY_DB_NUM);
            snprintf(info.faceSimilarity, sizeof(info.faceSimilarity), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_FACE_RECT_DB_NUM);
            snprintf(info.faceRect, sizeof(info.faceRect), "%s", msg);

            len += relayLogsInfoToStr(data, len, &info);
            num++;
            if (RELAY_LOG_HTTP_SEND_NUM - 1 <= num)
            {
                fwrite(data, 1, len, file);
                len = 0;
                num = 0;
                memset(data, 0, RELAY_LOG_HTTP_SEND_SIZE);
            }
            else
            {
                //do nothing
            }
        }
        sqlite3_finalize(stmt);
        stmt = NULL;
        if (0 < len)
        {
            fwrite(data, 1, len, file);
        }

        uFree(data);
        data = NULL;
    }

    return OK;
}
STATIC status_t aiDetectLogsHttpExportBySqlStr(const char* sql, uint32_t sqlLen, FILE *file)
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;

    if ((NULL == sql || 0 == strlen(sql)) ||(NULL == file || (NULL == sRelayDbPtr->db)))
    {
        return ERROR;
    }

    result = sqlite3_prepare_v2(sRelayDbPtr->db, sql, sqlLen, &stmt, NULL);

    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return ERROR;
    }
    else
    {
        int32_t num = 0, len = 0;
        char* data = NULL;
        char extraHeaderInfo[256] = {0};

        data = (char*)uMalloc(AI_DETECT_LOG_HTTP_SEND_SIZE);

        if (NULL == data)
        {
            logError(relayLogsLogName, "%s: data malloc error.", __FUNCTION__);
            return ERROR;
        }

        memset(data, 0, AI_DETECT_LOG_HTTP_SEND_SIZE);

        len = 0;

        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            aiDetectLogsInfo_t info = {0};
            const char* msg = NULL;

            info.id = sqlite3_column_int(stmt, AI_DETECT_LOGS_ID_DB_NUM);
            info.type = sqlite3_column_int(stmt, AI_DETECT_LOGS_TYPE_DB_NUM);
            info.result = sqlite3_column_int(stmt, AI_DETECT_LOGS_RESULT_DB_NUM);
            info.issuingTime = sqlite3_column_int(stmt, AI_DETECT_LOGS_TIME_DB_NUM);
            info.source = sqlite3_column_int(stmt, AI_DETECT_LOGS_SOURCE_DB_NUM);

            msg = sqlite3_column_text(stmt, AI_DETECT_LOGS_CURRENT_PIC_DB_NUM);
            snprintf(info.picturePath, sizeof(info.picturePath), "%s", msg);

            msg = sqlite3_column_text(stmt, AI_DETECT_LOGS_EXTRA_DB_NUM);
            snprintf(info.extra, sizeof(info.extra), "%s", msg);
            len += aiDetectLogsInfoToStr(data, len, &info);
            num++;
            if (AI_DETECT_LOG_HTTP_SEND_NUM - 1 <= num)
            {
                fwrite(data, 1, len, file);
                len = 0;
                num = 0;
                memset(data, 0, AI_DETECT_LOG_HTTP_SEND_SIZE);
            }
            else
            {
                //do nothing
            }
        }
        sqlite3_finalize(stmt);
        stmt = NULL;
        if (0 < len)
        {
            fwrite(data, 1, len, file);
        }

        uFree(data);
        data = NULL;
    }

    return OK;
}

STATIC status_t avRecordLogsHttpExportBySqlStr(const char* sql, uint32_t sqlLen, FILE *file)
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;

    if ((NULL == sql || 0 == strlen(sql)) ||(NULL == file || (NULL == sRelayDbPtr->db)))
    {
        return ERROR;
    }   

    result = sqlite3_prepare_v2(sRelayDbPtr->db, sql, sqlLen, &stmt, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return ERROR;
    }
    else
    {
        int32_t num = 0, len = 0;
        char* data = NULL;
        char extraHeaderInfo[256] = {0};
        
        data = (char*)uMalloc(AV_RECORD_LOG_HTTP_SEND_SIZE);
        if (NULL == data)
        {
            logError(relayLogsLogName, "%s: data malloc error.", __FUNCTION__);
            return ERROR;
        }

        memset(data, 0, AV_RECORD_LOG_HTTP_SEND_SIZE);
        len = 0;

        while(SQLITE_ROW == sqlite3_step(stmt))
        {
            avRecordLogsInfo_t info = {0};
            const char* msg = NULL;
            
            info.id = sqlite3_column_int(stmt, AV_RECORD_LOGS_ID_DB_NUM);
            info.time = sqlite3_column_int(stmt, AV_RECORD_LOGS_TIME_DB_NUM);
            info.source = sqlite3_column_int(stmt, AV_RECORD_LOGS_SOURCE_DB_NUM);

            msg = sqlite3_column_text(stmt, AV_RECORD_LOGS_FILE_NAME_DB_NUM);
            snprintf(info.fileName, sizeof(info.fileName), "%s", msg);

            msg = sqlite3_column_text(stmt, AV_RECORD_LOGS_LOCAL_PATH_DB_NUM);
            snprintf(info.localPath, sizeof(info.localPath), "%s", msg);

            msg = sqlite3_column_text(stmt, AV_RECORD_LOGS_SERVER_PATH_DB_NUM);
            snprintf(info.serverPath, sizeof(info.serverPath), "%s", msg);

            msg = sqlite3_column_text(stmt, AV_RECORD_LOGS_EXTRA_DB_NUM);
            snprintf(info.extra, sizeof(info.extra), "%s", msg);

            len += avRelayLogsInfoToStr(data, len, &info);
            num++;
            if (AV_RECORD_LOG_HTTP_SEND_NUM - 1 <= num)
            {
                fwrite(data, 1, len, file);
                len = 0;
                num = 0;   
                memset(data, 0, AV_RECORD_LOG_HTTP_SEND_SIZE);
            }
            else
            {
                //do nothing
            }
        }
        sqlite3_finalize(stmt);
        stmt = NULL;

        if (0 < len)
        {
            fwrite(data, 1, len, file);
        }  

        uFree(data);
        data = NULL;
    }

    return OK;
}

/*1: doorLogs; 1:passlogs; 2:strangerLogs*/
int32_t relayLogsHttpExport(int32_t socket, const char *clientIp, char *query, relayLogsTable_e logs)
{
    FILE *file = NULL;
    int32_t Len=0;
    int32_t size = 0;
    char capturePath[64] = {0};
    char extraHeaderInfo[1024];
    char cmd[FILE_PATH_LEN_MAX];
    char filePath[FILE_PATH_LEN_MAX];
    char sql[RELAY_LOGS_BUFFER_LEN_128_BYTES] = {0};

    logDebug(relayLogsLogName, "%s start .", __FUNCTION__);
    
    if (RELAY_LOGS_NORMAL_TABLE == logs)
    {
        memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
        snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "Content-Disposition: attachment; filename=logList.csv");
        HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);

        memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
        Len = snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "%c%c%cRelay,Result,Name,Extra,Type,Reason,Time\n",0xEF,0xBB,0xBF);
        mtHttpSendMsgBody(socket, extraHeaderInfo, Len);

        snprintf(sql, sizeof(sql), "SELECT * FROM %s;", NORMAL_RELAY_LOGS_TABLE_NAME_STR);

        if(OK != normalRelayLogsHttpExportBySqlStr(socket, sql, strlen(sql)))
        {
            logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
        }
    }
    else if (RELAY_LOGS_PASS_TABLE == logs)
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
            return 0;
        }

        Len = sprintf(extraHeaderInfo, "%c%c%cRelay,Result,Name,Extra,Type,Time,face,pic\n",0xEF,0xBB,0xBF);
        size = fwrite(extraHeaderInfo, 1, Len, file);
        if (size != Len)
        {
            logError(relayLogsLogName, "%s: write file error.", __FUNCTION__);
            fclose(file);
            remove(filePath);
            return 0;
        }
        
        snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", PASS_FACE_RELAY_LOGS_TABLE_NAME_STR, RELAY_ITEM_LOGS_TIME);

        if(OK != faceRelayLogsHttpExportBySqlStr(sql, strlen(sql), file))
        {
            logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
        }
        fclose(file);
        
        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/passLogs.tar", EGS_DATA_EXPORT_PATH);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "cp -rfp %s %s/", EGS_PICTURE_FACE_PATH, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -cf %s/passFace.tar -C %s .",EGS_DATA_EXPORT_PATH,EGS_PICTURE_LOGS_SUCCESS_FACE_PATH);
        vSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -cf %s -C %s .", filePath, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        
        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: tar file open error.", __FUNCTION__);
            remove(filePath);
            return 0;
        }

        sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=passLogs.tar");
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

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "rm -rf %s", EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        mtHttpSendMsgBody(socket, "0", strlen("0"));
    }
    else if (RELAY_LOGS_STRANGER_TABLE == logs)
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
            return 0;
        }

        Len = sprintf(extraHeaderInfo, "%c%c%cRelay,Result,Name,Extra,Type,Reason,Time,pic\n",0xEF,0xBB,0xBF);
        size = fwrite(extraHeaderInfo, 1, Len, file);
        if (size != Len)
        {
            logError(relayLogsLogName, "%s: write file error.", __FUNCTION__);
            fclose(file);
            remove(filePath);
            return 0;
        }
        
        snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR, RELAY_ITEM_LOGS_TIME);

        if(OK != faceRelayLogsHttpExportBySqlStr(sql, strlen(sql), file))
        {
            logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
        }

        fclose(file);
        
        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/failLogs.tar", EGS_DATA_EXPORT_PATH);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -cf %s/failFace.tar -C %s .",EGS_DATA_EXPORT_PATH,EGS_PICTURE_LOGS_FAIL_FACE_PATH);
        vSystem(cmd);
        
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -cf %s -C %s .", filePath, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        
        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: tar file open error.", __FUNCTION__);
            remove(filePath);
            return 0;
        }

        sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=failLogs.tar");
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

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "rm -rf %s", EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        mtHttpSendMsgBody(socket, "0", strlen("0"));        
    }
    else if (RELAY_AI_DETECT_TABLE == logs)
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
        snprintf(filePath, sizeof(filePath), "%s/aiDetectList.csv", EGS_DATA_EXPORT_PATH);

        file = fopen(filePath, "w+");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
            return 0;
        }

        Len = sprintf(extraHeaderInfo, "%c%c%cType,Result,Source,Picture,Extra,Time\n",0xEF,0xBB,0xBF);
        size = fwrite(extraHeaderInfo, 1, Len, file);
        if (size != Len)
        {
            logError(relayLogsLogName, "%s: write file error.", __FUNCTION__);
            fclose(file);
            remove(filePath);
            return 0;
        }
        
        snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", AI_DETECT_LOGS_TABLE_NAME_STR, AI_DETECT_ITEM_LOGS_TIME);

        if(OK != aiDetectLogsHttpExportBySqlStr(sql, strlen(sql), file))
        {
            logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
        }

        fclose(file);
        
        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/aiDetectLogs.tar", EGS_DATA_EXPORT_PATH);

        sIoctl(CAMERA_CAPTURE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, capturePath);
        if (0 == access(capturePath, 0))
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "tar -cf %s/sdCardAiDetectPic.tar -C %s .", EGS_DATA_EXPORT_PATH, capturePath);
            vSystem(cmd);
        }

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -cf %s/localAiDetectPic.tar -C %s .",EGS_DATA_EXPORT_PATH,EGS_PICTURE_DETECT_PATH);
        vSystem(cmd);
        
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -cf %s -C %s .", filePath, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: tar file open error.", __FUNCTION__);
            remove(filePath);
            return 0;
        }

        sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=aiDetectLogs.tar");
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
        sprintf(filePath, "%s/aiDetectList.csv", EGS_DATA_EXPORT_PATH);
        remove(filePath);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "rm -rf %s", EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        mtHttpSendMsgBody(socket, "0", strlen("0"));
    }
    else if (RELAY_AV_RECORD_TABLE == logs)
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
        snprintf(filePath, sizeof(filePath), "%s/avRecordList.csv", EGS_DATA_EXPORT_PATH);
        file = fopen(filePath, "w+");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
            return 0;
        }
        Len = sprintf(extraHeaderInfo, "%c%c%cName,Source,Path,Extra\n",0xEF,0xBB,0xBF);
        size = fwrite(extraHeaderInfo, 1, Len, file);
        if (size != Len)
        {  
            logError(relayLogsLogName, "%s: write file error.", __FUNCTION__);
            fclose(file);
            remove(filePath);
            return 0;
        }

        snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", AV_RECORD_LOGS_TABLE_NAME_STR, AV_RECORD_ITEM_LOGS_TIME);
        if(OK != avRecordLogsHttpExportBySqlStr(sql, strlen(sql), file))
        {
            logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
        }
        fclose(file);
        file = NULL;

        memset(filePath, 0, sizeof(filePath));
        snprintf(filePath, sizeof(filePath), "%s/avRecordLogs.tar", EGS_DATA_EXPORT_PATH);

        // Check if SD card path exists before accessing it
        memset(capturePath, 0, sizeof(capturePath));
        sIoctl(AV_RECORD_SD_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, capturePath);
        if (0 == access(capturePath, 0))
        {
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "tar -cf %s/sdCardAvRecord.tar -C %s .", EGS_DATA_EXPORT_PATH, capturePath);
            vSystem(cmd);
        }
        else
        {
            logDebug(relayLogsLogName, "%s: SD card path not accessible: %s", __FUNCTION__, capturePath);
        }

        // Check if local path exists before creating tar
        if (0 == access(AV_RECORD_LOCAL_PATH, 0))
        {
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "tar -cf %s/localAvRecord.tar -C %s .", EGS_DATA_EXPORT_PATH, AV_RECORD_LOCAL_PATH);
            vSystem(cmd);
        }
        else
        {
            logDebug(relayLogsLogName, "%s: Local path not accessible: %s", __FUNCTION__, AV_RECORD_LOCAL_PATH);
        }

        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "tar -cf %s -C %s .", filePath, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);

        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: tar file open error.", __FUNCTION__);
            remove(filePath);
            return 0;
        } 

        logDebug(relayLogsLogName, "%s: Successfully created tar file: %s", __FUNCTION__, filePath);

        memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
        snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "Content-Disposition: attachment; filename=avRecordLogs.tar");
        HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);
        Len = fread(extraHeaderInfo, 1, 256, file);
        while (Len > 0)
        {
            mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
            Len = fread(extraHeaderInfo, 1, 256, file);
        }

        fclose(file);
        file = NULL;
        remove(filePath);

        memset(filePath, 0, sizeof(filePath));
        snprintf(filePath, sizeof(filePath), "%s/avRecordList.csv", EGS_DATA_EXPORT_PATH);
        remove(filePath);  

        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "rm -rf %s", EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        mtHttpSendMsgBody(socket, "0", strlen("0"));

        return 0;
    }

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
        return relayLogsHttpExport(socket, clientIp, listMode, RELAY_LOGS_NORMAL_TABLE);
    }
    else if (0==strcasecmp("passLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, RELAY_LOGS_PASS_TABLE);
    }
    else if (0==strcasecmp("strangerLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, RELAY_LOGS_STRANGER_TABLE);
    }
    else if (0==strcasecmp("aiDetectLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, RELAY_AI_DETECT_TABLE);
    }
    else if (0==strcasecmp("avRecordLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, RELAY_AV_RECORD_TABLE);
    }
    else
    {
        logError(relayLogsLogName, "%s: listType=[%s] not support.", __FUNCTION__, listType);
    }
    
    return 0;
    
}

STATIC status_t normalRelayLogsUploadBySqlStr(int32_t fd, const char* sql, uint32_t sqlLen)
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;
    int32_t writeLen;
    if ((NULL == sql || 0 == strlen(sql)) || (NULL == sRelayDbPtr->db))
    {
        return ERROR;
    }
    result = sqlite3_prepare_v2(sRelayDbPtr->db, sql, sqlLen, &stmt, NULL);

    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return ERROR;
    }
    else
    {
        int32_t num = 0, len = 0;
        char* data = NULL;
        char extraHeaderInfo[256] = {0};

        data = (char*)uMalloc(RELAY_LOG_HTTP_SEND_SIZE);

        if (NULL == data)
        {
            logError(relayLogsLogName, "%s: data malloc error.", __FUNCTION__);
            return ERROR;
        }

        memset(data, 0, RELAY_LOG_HTTP_SEND_SIZE);
        len = 0;
        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            relayLogsInfo_t info = {0};
            const char* msg = NULL;

            info.id = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_ID_DB_NUM);
            info.relay = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_RELAY_DB_NUM);
            info.openType = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_TYPE_DB_NUM);
            info.openResult = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_RESULT_DB_NUM);
            info.openTime = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_TIME_DB_NUM);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_NAME_DB_NUM);
            snprintf(info.userName, sizeof(info.userName), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_EXTRA_DB_NUM);
            snprintf(info.extra, sizeof(info.extra), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_RECORD_PIC_DB_NUM);
            snprintf(info.recordPic, sizeof(info.recordPic), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_CURRENT_PIC_DB_NUM);
            snprintf(info.currentPic, sizeof(info.currentPic), "%s", msg);

            info.status = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_STATUS_DB_NUM);
            info.reason = sqlite3_column_int(stmt, RELAY_ITEM_LOGS_REASON_DB_NUM);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_REFID_DB_NUM);
            snprintf(info.refID, sizeof(info.refID), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_FACE_PIC_DB_NUM);
            snprintf(info.facePic, sizeof(info.facePic), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_FACE_SIMILARITY_DB_NUM);
            snprintf(info.faceSimilarity, sizeof(info.faceSimilarity), "%s", msg);

            msg = sqlite3_column_text(stmt, RELAY_ITEM_LOGS_FACE_RECT_DB_NUM);
            snprintf(info.faceRect, sizeof(info.faceRect), "%s", msg);

            len += relayLogsInfoToStr(data, len, &info);
            num++;
            if (RELAY_LOG_HTTP_SEND_NUM - 1 <= num)
            {
                writeLen = uSocketSafeWriteData(fd, data, len);
                if (writeLen != len)
                {
                    logError(relayLogsLogName, "%s: write %d error.", __FUNCTION__, writeLen);
                    uFree(data);
                    return ERROR;
                }
                len = 0;
                num = 0; 
                memset(data, 0, RELAY_LOG_HTTP_SEND_SIZE);
            }
            else
            {
                //do nothing
            }
        }

        sqlite3_finalize(stmt);
        stmt = NULL;
        if (0 < len)
        {
            writeLen = uSocketSafeWriteData(fd, data, len);
            if (writeLen != len)
            {
                logError(relayLogsLogName, "%s: write %d error.", __FUNCTION__, writeLen);
                uFree(data);
                return ERROR;
            }
        }

        uFree(data);
        data = NULL;
    }

    return OK;
}
status_t relayLogUploadByUrl(char *url, char *user, char *password, relayLogsTable_e logs)
{
    FILE *file = NULL;
    int32_t size = 0;
    int32_t fd = 0;
    int32_t Len=0,writeLen;
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    char extraHeaderInfo[1024];
    char sql[RELAY_LOGS_BUFFER_LEN_128_BYTES] = {0};

    logDebug(relayLogsLogName, "%s start .", __FUNCTION__);

    fd = curlClientWriteOpen(url, 10, user, password, NULL, NULL, NULL, NULL);
    if (fd < 0)
    {
        logError(relayLogsLogName, "%s: open failed.", __FUNCTION__);
        return ERROR;
    }
    
    if (RELAY_LOGS_NORMAL_TABLE == logs)
    {
        memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
        Len = snprintf(extraHeaderInfo, sizeof(extraHeaderInfo), "%c%c%cRelay,Result,Name,Extra,Type,Reason,Time\n",0xEF,0xBB,0xBF);
        writeLen = uSocketSafeWriteData(fd, extraHeaderInfo, Len);
        if (writeLen != Len)
        {
            logError(relayLogsLogName, "%s: head write %d error.", __FUNCTION__, writeLen);
            close(fd);
            return ERROR;
        }

        snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", NORMAL_RELAY_LOGS_TABLE_NAME_STR, RELAY_ITEM_LOGS_TIME);
        if(OK != normalRelayLogsUploadBySqlStr(fd, sql, strlen(sql)))
        {
            logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
        }
    }
    else if (RELAY_LOGS_PASS_TABLE == logs)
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
            return ERROR;
        }

        Len = sprintf(extraHeaderInfo, "%c%c%cRelay,Result,Name,Extra,Type,Time,face,pic\n",0xEF,0xBB,0xBF);
        size = fwrite(extraHeaderInfo, 1, Len, file);
        if (size != Len)
        {
            logError(relayLogsLogName, "%s: write file error.", __FUNCTION__);
            fclose(file);
            remove(filePath);
            return ERROR;
        }
        snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", PASS_FACE_RELAY_LOGS_TABLE_NAME_STR, RELAY_ITEM_LOGS_TIME);

        if(OK != faceRelayLogsHttpExportBySqlStr(sql, strlen(sql), file))
        {
            logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
        }
        fclose(file);
        
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "cp -rfp %s %s/", EGS_PICTURE_FACE_PATH, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "cp -fp %s/* %s/", EGS_PICTURE_LOGS_SUCCESS_FACE_PATH, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        
        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/passLogs.tar", EGS_DATA_EXPORT_PATH);
        
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -cf %s -C %s .", filePath, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);

        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/logList.csv", EGS_DATA_EXPORT_PATH);
        remove(filePath);

        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/passLogs.tar", EGS_DATA_EXPORT_PATH);
        
        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: tar file open error.", __FUNCTION__);
            close(fd);
            remove(filePath);
            return ERROR;
        }
        
        Len = fread(extraHeaderInfo, 1, 512, file);
        while (Len > 0)
        {
            writeLen = uSocketSafeWriteData(fd, extraHeaderInfo, Len);
            if (writeLen != Len)
            {
                logError(relayLogsLogName, "%s: write %d error.", __FUNCTION__, writeLen);
                fclose(file);
                close(fd);
                remove(filePath);
                return ERROR;
            }
            Len = fread(extraHeaderInfo, 1, 512, file);
        }

        fclose(file);
        remove(filePath);
    }
    else if (RELAY_LOGS_STRANGER_TABLE == logs)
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
            return ERROR;
        }
        snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR, RELAY_ITEM_LOGS_TIME);

        if(OK != faceRelayLogsHttpExportBySqlStr(sql, strlen(sql), file))
        {
            logError(relayLogsLogName, "%s: search error.", __FUNCTION__);
        }
        fclose(file);
        
        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/failLogs.tar", EGS_DATA_EXPORT_PATH);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "cp -fp %s/* %s/", EGS_PICTURE_LOGS_FAIL_FACE_PATH, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);
        
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "tar -cf %s -C %s .", filePath, EGS_DATA_EXPORT_PATH);
        vSystem(cmd);

        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/logList.csv", EGS_DATA_EXPORT_PATH);
        remove(filePath);

        memset(filePath, 0, sizeof(filePath));
        sprintf(filePath, "%s/failLogs.tar", EGS_DATA_EXPORT_PATH);
        
        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(relayLogsLogName, "%s: tar file open error.", __FUNCTION__);
            close(fd);
            remove(filePath);
            return ERROR;
        }
        
        Len = fread(extraHeaderInfo, 1, 512, file);
        while (Len > 0)
        {
            writeLen = uSocketSafeWriteData(fd, extraHeaderInfo, Len);
            if (writeLen != Len)
            {
                logError(relayLogsLogName, "%s: write %d error.", __FUNCTION__, writeLen);
                fclose(file);
                close(fd);
                remove(filePath);
                return ERROR;
            }
            Len = fread(extraHeaderInfo, 1, 512, file);
        }

        fclose(file);
        remove(filePath);
    }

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

STATIC int32_t avRecordLogsInfoAddProcess(const char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    avRecordLogsInfo_t *info = NULL;

    info = (avRecordLogsInfo_t *)eventParam;
    if (NULL == info)
    {
        logError(relayLogsLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    avRecordLogsInfoAdd(info);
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

    rc = sqlite3_exec(db, DB_CREATE_NORMAL_RELAY_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(relayLogsLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    rc = sqlite3_exec(db, DB_CREATE_PASS_FACE_RELAY_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(relayLogsLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    rc = sqlite3_exec(db, DB_CREATE_STRANGER_FACE_RELAY_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(relayLogsLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }

    rc = sqlite3_exec(db, DB_CREATE_AI_DETECT_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(relayLogsLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }

    rc = sqlite3_exec(db, DB_CREATE_AV_RECORD_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {   
        logError(relayLogsLogName, "%s: cmdStr[%s] error '%s'.",    
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
            sqlite3_free(errmsg);
    }

    sqlite3_close(db);

    return OK;
    
}

STATIC imTableExecResult_e relayLogsInfoRollingDeletionProcess(relayLogsInfo_t *info)
{
    relayLogsInfo_t delInfo;
    int32_t ret = -1;
    int32_t curNums = 0;
    uint64_t totalSize = 0, freeSize = 0;
    double usedRatio = 0.0;
    double inodesUsedRatio = 0.0;
    bool_t refreshSystemPartitionInfo = FALSE;
    int32_t passRelayLogsNum = 0;
    int32_t strangerRelayLogsNum = 0;
    
    if(RELAY_OPEN_TYPE_FACE == info->openType)
    {
        ret = systemPartitionSizeGet("/userdata", &totalSize, &freeSize, &inodesUsedRatio);
        if (ret >= 0 && totalSize > 0)
        {
            usedRatio = 1.0 - ((double)freeSize / (double)totalSize);
            if (usedRatio > RELAY_LOG_USED_SIZE_RATIO)
            {
                /*删除旧的*/
                //normalRelayLogsInfoDelOldestRecord(RELAY_LOG_DELETE_NUM_MAX);
                passRelayLogsNum = relayLogsListTotalGetForName(PASS_FACE_RELAY_LOGS_TABLE_NAME_STR);
                strangerRelayLogsNum = relayLogsListTotalGetForName(STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR);
                if (passRelayLogsNum > strangerRelayLogsNum)
                {
                    faceRelayLogsInfoDelOldestRecord(PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_LOG_DELETE_NUM_MAX);
                }
                else
                {
                    faceRelayLogsInfoDelOldestRecord(STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_LOG_DELETE_NUM_MAX);
                }
                refreshSystemPartitionInfo = TRUE;
            }
        }

        if (TRUE == refreshSystemPartitionInfo)
        {
            inodesUsedRatio = 0.0;
            ret = systemPartitionSizeGet("/userdata", &totalSize, &freeSize, &inodesUsedRatio);
        }

        if (ret >= 0 && inodesUsedRatio > RELAY_LOG_INODES_USED_RATIO)
        {
            /*删除旧的*/
            passRelayLogsNum = relayLogsListTotalGetForName(PASS_FACE_RELAY_LOGS_TABLE_NAME_STR);
            strangerRelayLogsNum = relayLogsListTotalGetForName(STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR);
            if (passRelayLogsNum > strangerRelayLogsNum)
            {
                faceRelayLogsInfoDelOldestRecord(PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_LOG_DELETE_NUM_MAX);
            }
            else
            {
                faceRelayLogsInfoDelOldestRecord(STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_LOG_DELETE_NUM_MAX);
            }
        }

        
        if(RELAY_OPEN_SUCCESS == info->openResult)
        {
            curNums = relayLogsListTotalGetByType(RELAY_LOGS_PASS_TABLE);
            if(curNums >= faceRelayLogsMaxNums)
            {
                memset(&delInfo, 0, sizeof(relayLogsInfo_t));
                relayLogsInfoGetByIndex(PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,0, &delInfo);
                relayLogsInfoDelById(PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,delInfo.id);
            }
            else
            {
                //do nothing
            }
        }
        else
        {
            curNums = relayLogsListTotalGetByType(RELAY_LOGS_STRANGER_TABLE);
            if(curNums >= faceRelayLogsMaxNums)
            {
                memset(&delInfo, 0, sizeof(relayLogsInfo_t));
                relayLogsInfoGetByIndex(STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,0, &delInfo);
                relayLogsInfoDelById(STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,delInfo.id);
            }
            else
            {
                //do nothing
            }
        }
    }
    else
    {
        curNums = relayLogsListTotalGetByType(RELAY_LOGS_NORMAL_TABLE);
        if(curNums >= normalRelayLogsMaxNums)
        {
            normalRelayLogsInfoDelOldestRecord(RELAY_LOG_DELETE_NUM_MAX);
        }
        else
        {
            //do nothing
        }
    }
    if (info->openTime == 0)
    {
        info->openTime = time(NULL);
    }
    return IM_TABLE_SUCCESS;
}
STATIC imTableExecResult_e aiDetectLogsInfoRollingDeletionProcess(aiDetectLogsInfo_t *info)
{
    aiDetectLogsInfo_t delInfo;
    int32_t ret = -1;
    int32_t curNums = 0;
    uint64_t totalSize = 0, freeSize = 0;
    double usedRatio = 0.0;
    double inodesUsedRatio = 0.0;
    bool_t refreshSystemPartitionInfo = FALSE;
    int32_t passRelayLogsNum = 0;
    int32_t strangerRelayLogsNum = 0;
    
    ret = systemPartitionSizeGet("/userdata", &totalSize, &freeSize, &inodesUsedRatio);
    if (ret >= 0 && totalSize > 0)
    {
        usedRatio = 1.0 - ((double)freeSize / (double)totalSize);
        if (usedRatio > RELAY_LOG_USED_SIZE_RATIO)
        {
            aiDetectLogsInfoDelOldestRecord(AI_DETECT_LOGS_TABLE_NAME_STR,RELAY_LOG_DELETE_NUM_MAX);
        }
    }


    curNums = relayLogsListTotalGetByType(RELAY_AI_DETECT_TABLE);
    if(curNums >= aiDetectLogsMaxNums)
    {
        memset(&delInfo, 0, sizeof(aiDetectLogsInfo_t));
        aiDetectLogsInfoGetByIndex(AI_DETECT_LOGS_TABLE_NAME_STR, 0, &delInfo);
        aiDetetcLogsInfoDelById(delInfo.id);
    }
    
    return IM_TABLE_SUCCESS;
}

STATIC imTableExecResult_e avRecordLogsInfoRollingDeletionProcess(avRecordLogsInfo_t *info)
{
    avRecordLogsInfo_t delInfo;
    int32_t ret = -1;
    int32_t curNums = 0;
    uint64_t totalSize = 0, freeSize = 0;
    double usedRatio = 0.0;
    double inodesUsedRatio = 0.0;
    bool_t refreshSystemPartitionInfo = FALSE;
    
    ret = systemPartitionSizeGet("/userdata", &totalSize, &freeSize, &inodesUsedRatio);
    if (ret >= 0 && totalSize > 0)
    {
        usedRatio = 1.0 - ((double)freeSize / (double)totalSize);
        if (usedRatio > RELAY_LOG_USED_SIZE_RATIO)
        {
            avRecordLogsInfoDelOldestRecord(AV_RECORD_LOGS_TABLE_NAME_STR,RELAY_LOG_DELETE_NUM_MAX);
        }
    }

    curNums = relayLogsListTotalGetByType(RELAY_AV_RECORD_TABLE);
    if(curNums >= avRecordLogsMaxNums)
    {
        memset(&delInfo, 0, sizeof(avRecordLogsInfo_t));
        avRecordLogsInfoGetByIndex(AV_RECORD_LOGS_TABLE_NAME_STR, 0, &delInfo);
        avRecordLogsInfoDelById(delInfo.id);
    }
}

STATIC imTableExecResult_e relayLogInfoAddInit(relayLogsAddInfo_t *info)
{
    int32_t result = -1;
    char sqlStr[EGS_BUFFER_LEN_256_BYTES] = {0};
    snprintf(sqlStr,EGS_BUFFER_LEN_256_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
                                    NORMAL_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_RELAY,RELAY_ITEM_LOGS_TYPE,RELAY_ITEM_LOGS_RESULT,
                                    RELAY_ITEM_LOGS_TIME,RELAY_ITEM_LOGS_NAME,RELAY_ITEM_LOGS_EXTRA,RELAY_ITEM_LOGS_RECORD_PIC,
                                    RELAY_ITEM_LOGS_CURRENT_PIC,RELAY_ITEM_LOGS_STATUS,RELAY_ITEM_LOGS_REASON,RELAY_ITEM_LOGS_REFID,
                                    RELAY_ITEM_LOGS_FACE_PIC,RELAY_ITEM_LOGS_FACE_SIMILARITY,RELAY_ITEM_LOGS_FACE_RECT);
    result = sqlite3_prepare_v2(sRelayDbPtr->db, sqlStr, strlen(sqlStr), &info->stmtNormal, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(info->stmtNormal);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    snprintf(sqlStr,EGS_BUFFER_LEN_256_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
                                    PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_RELAY,RELAY_ITEM_LOGS_TYPE,RELAY_ITEM_LOGS_RESULT,
                                    RELAY_ITEM_LOGS_TIME,RELAY_ITEM_LOGS_NAME,RELAY_ITEM_LOGS_EXTRA,RELAY_ITEM_LOGS_RECORD_PIC,
                                    RELAY_ITEM_LOGS_CURRENT_PIC,RELAY_ITEM_LOGS_STATUS,RELAY_ITEM_LOGS_REASON,RELAY_ITEM_LOGS_REFID,
                                    RELAY_ITEM_LOGS_FACE_PIC,RELAY_ITEM_LOGS_FACE_SIMILARITY,RELAY_ITEM_LOGS_FACE_RECT);
    result = sqlite3_prepare_v2(sRelayDbPtr->db, sqlStr, strlen(sqlStr), &info->stmtPass, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(info->stmtNormal);
        sqlite3_finalize(info->stmtPass);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    snprintf(sqlStr,EGS_BUFFER_LEN_256_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
                                    STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_RELAY,RELAY_ITEM_LOGS_TYPE,RELAY_ITEM_LOGS_RESULT,
                                    RELAY_ITEM_LOGS_TIME,RELAY_ITEM_LOGS_NAME,RELAY_ITEM_LOGS_EXTRA,RELAY_ITEM_LOGS_RECORD_PIC,
                                    RELAY_ITEM_LOGS_CURRENT_PIC,RELAY_ITEM_LOGS_STATUS,RELAY_ITEM_LOGS_REASON,RELAY_ITEM_LOGS_REFID,
                                    RELAY_ITEM_LOGS_FACE_PIC,RELAY_ITEM_LOGS_FACE_SIMILARITY,RELAY_ITEM_LOGS_FACE_RECT);
    result = sqlite3_prepare_v2(sRelayDbPtr->db, sqlStr, strlen(sqlStr), &info->stmtStranger, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(info->stmtNormal);
        sqlite3_finalize(info->stmtPass);
        sqlite3_finalize(info->stmtStranger);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    snprintf(sqlStr,EGS_BUFFER_LEN_256_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?);",
                                    AI_DETECT_LOGS_TABLE_NAME_STR,AI_DETECT_ITEM_LOGS_TYPE,AI_DETECT_ITEM_LOGS_RESULT,AI_DETECT_ITEM_LOGS_TIME,AI_DETECT_ITEM_LOGS_TIME,
                                    AI_DETECT_LOGS_CURRENT_PIC,AI_DETECT_LOGS_EXTRA);
    result = sqlite3_prepare_v2(sRelayDbPtr->db, sqlStr, strlen(sqlStr), &info->stmtAiDetect, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(info->stmtNormal);
        sqlite3_finalize(info->stmtPass);
        sqlite3_finalize(info->stmtStranger);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    snprintf(sqlStr,EGS_BUFFER_LEN_256_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?);",
                                    AV_RECORD_LOGS_TABLE_NAME_STR,AV_RECORD_ITEM_LOGS_TIME,AV_RECORD_ITEM_LOGS_FILE_NAME,AV_RECORD_ITEM_LOGS_SOURCE,
                                    AV_RECORD_ITEM_LOGS_LOCAL_PATH,AV_RECORD_ITEM_LOGS_SERVER_PATH,AV_RECORD_ITEM_LOGS_EXTRA);
    result = sqlite3_prepare_v2(sRelayDbPtr->db, sqlStr, strlen(sqlStr), &info->stmtAvRecord, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(info->stmtNormal);
        sqlite3_finalize(info->stmtPass);
        sqlite3_finalize(info->stmtStranger);
        logError(relayLogsLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
                                    
    return IM_TABLE_SUCCESS;
}

STATIC imTableExecResult_e relayLogInfoAddProcess(ulist_t *list,sqlite3_stmt* stmt, relayLogsTable_e type)
{
    relayLogsInfo_t *info;
    aiDetectLogsInfo_t *detectInfo = {0};
    avRecordLogsInfo_t *avRecordInfo = {0};
    int32_t ret;
    int32_t addNum = 0;
    
    if(NULL == list || NULL == stmt)
    {
        return IM_TABLE_ERROR;
    }
    if(0 == uListSize(list))
    {
        return IM_TABLE_SUCCESS;
    }
    sDbBeginTransaction(sRelayDbPtr);
    while(TRUE)
    {
        if (RELAY_AI_DETECT_TABLE == type)
        {
            detectInfo = (aiDetectLogsInfo_t *)uListRemove(list,0);
            if(detectInfo)
            {
                aiDetectLogsInfoRollingDeletionProcess(detectInfo);
                sqlite3_bind_int(stmt, AI_DETECT_LOGS_TYPE_DB_NUM, detectInfo->type);/*sql语句的第1个问号*/
                sqlite3_bind_int(stmt, AI_DETECT_LOGS_RESULT_DB_NUM, detectInfo->result);/*sql语句的第2个问号*/
                sqlite3_bind_int(stmt, AI_DETECT_LOGS_TIME_DB_NUM, detectInfo->issuingTime);/*sql语句的第3个问号*/
                sqlite3_bind_int(stmt, AI_DETECT_LOGS_SOURCE_DB_NUM, detectInfo->source);
                sqlite3_bind_text(stmt, AI_DETECT_LOGS_CURRENT_PIC_DB_NUM,detectInfo->picturePath, strlen(detectInfo->picturePath), NULL);
                sqlite3_bind_text(stmt, AI_DETECT_LOGS_EXTRA_DB_NUM, detectInfo->extra, strlen(detectInfo->extra), NULL);

                ret = sqlite3_step(stmt);
                sqlite3_reset(stmt);
                if (SQLITE_DONE == ret)
                {
                    addNum++;
                }
                else
                {
                    logWarn(relayLogsLogName, "%s add failed ret = [%d]", __FUNCTION__, ret);
                }

                uFree(detectInfo);
                detectInfo = NULL;
            }
            else
            {
                break;
            }
        }
        else if (RELAY_AV_RECORD_TABLE == type)
        {
            avRecordInfo = (avRecordLogsInfo_t *)uListRemove(list,0);
            if(avRecordInfo)
            {
                avRecordLogsInfoRollingDeletionProcess(avRecordInfo);
                sqlite3_bind_int(stmt, AV_RECORD_LOGS_TIME_DB_NUM , avRecordInfo->time);/*sql语句的第1个问号*/
                sqlite3_bind_text(stmt, AV_RECORD_LOGS_FILE_NAME_DB_NUM , avRecordInfo->fileName, strlen(avRecordInfo->fileName), NULL);/*sql语句的第2个问号*/
                sqlite3_bind_int(stmt, AV_RECORD_LOGS_SOURCE_DB_NUM, avRecordInfo->source);/*sql语句的第3个问号*/
                sqlite3_bind_text(stmt, AV_RECORD_LOGS_LOCAL_PATH_DB_NUM, avRecordInfo->localPath, strlen(avRecordInfo->localPath), NULL);/*sql语句的第4个问号*/
                sqlite3_bind_text(stmt, AV_RECORD_LOGS_SERVER_PATH_DB_NUM, avRecordInfo->serverPath, strlen(avRecordInfo->serverPath), NULL);/*sql语句的第5个问号*/
                sqlite3_bind_text(stmt, AV_RECORD_LOGS_EXTRA_DB_NUM, avRecordInfo->extra, strlen(avRecordInfo->extra), NULL);/*sql语句的第6个问号*/

                ret = sqlite3_step(stmt);
                sqlite3_reset(stmt);    
                if (SQLITE_DONE == ret)
                {
                    addNum++;
                }
                else
                {
                    logWarn(relayLogsLogName, "%s add failed ret = [%d]", __FUNCTION__, ret);
                }
                
                uFree(avRecordInfo);
                avRecordInfo = NULL;
            }
            else
            {
                break;
            }
        }
        else
        {
            info = (relayLogsInfo_t *)uListRemove(list,0);
            if(info)
            {
                relayLogsInfoRollingDeletionProcess(info);
                sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_RELAY_DB_NUM, info->relay);/*sql语句的第1个问号*/
                sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_TYPE_DB_NUM, info->openType);/*sql语句的第2个问号*/
                sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_RESULT_DB_NUM, info->openResult);/*sql语句的第3个问号*/
                sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_TIME_DB_NUM, info->openTime);
                sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_NAME_DB_NUM, info->userName, strlen(info->userName), NULL);
                sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_EXTRA_DB_NUM, info->extra, strlen(info->extra), NULL);
                sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_RECORD_PIC_DB_NUM, info->recordPic, strlen(info->recordPic), NULL);
                sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_CURRENT_PIC_DB_NUM, info->currentPic, strlen(info->currentPic), NULL);
                sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_STATUS_DB_NUM, info->status);
                sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_REASON_DB_NUM, info->reason);
                sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_REFID_DB_NUM, info->refID, strlen(info->refID), NULL);
                sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_FACE_PIC_DB_NUM, info->facePic, strlen(info->facePic), NULL);
                sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_FACE_SIMILARITY_DB_NUM, info->faceSimilarity, strlen(info->faceSimilarity), NULL);
                sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_FACE_RECT_DB_NUM, info->faceRect, strlen(info->faceRect), NULL);

                ret = sqlite3_step(stmt);
                sqlite3_reset(stmt);
                if (SQLITE_DONE == ret)
                {
                    addNum++;
                }
                else
                {
                    logWarn(relayLogsLogName, "%s add failed ret = [%d]", __FUNCTION__, ret);
                }

                uFree(info);
                info = NULL;
            }
            else
            {
                break;
            }
        }
    }
    sDbEndTransaction(sRelayDbPtr);

    if (RELAY_LOGS_NORMAL_TABLE == type)
    {
        gNormalRelayLogsCurNums += addNum;
    }
    else if (RELAY_LOGS_PASS_TABLE == type)
    {
        gPassFaceRelayLogsCurNums += addNum;
    }
    else if (RELAY_LOGS_STRANGER_TABLE == type)
    {
        gStrangerFaceRelayLogsCurNums += addNum;
    }
    else if (RELAY_AI_DETECT_TABLE == type)
    {
        gAiDetectLogsCurNums += addNum;
    }
    else if (RELAY_AV_RECORD_TABLE == type)
    {
        gAvRecordLogsCurNums += addNum;
    }
    else
    {
        //do nothing
    }
    return IM_TABLE_SUCCESS;
}
STATIC imTableExecResult_e relayLogInfoAddDestroy(relayLogsAddInfo_t info)
{
    if(info.stmtNormal != NULL)
    {
        sqlite3_finalize(info.stmtNormal);
        info.stmtNormal = NULL;
    }
    if(info.stmtPass != NULL)
    {
        sqlite3_finalize(info.stmtPass);
        info.stmtPass = NULL;
    }
    if(info.stmtStranger != NULL)
    {
        sqlite3_finalize(info.stmtStranger);
        info.stmtStranger = NULL;
    }
    if(info.stmtAiDetect != NULL)
    {
        sqlite3_finalize(info.stmtAiDetect);
        info.stmtAiDetect = NULL;
    }
    if (NULL != info.stmtAvRecord)
    {
        sqlite3_finalize(info.stmtAvRecord);
        info.stmtAvRecord = NULL;
    }

    return IM_TABLE_SUCCESS;
}
STATIC void relayLogTaskCenter()
{
    while (1)
    {
        if ((uListSize(sNormalRelayLogList) <= 0) && 
            (uListSize(sPassRelayLogList) <= 0) && 
            (uListSize(sStrangerRelayLogList) <= 0) &&
            (uListSize(sAiDetectLogList) <= 0) && 
            (uListSize(sAvRecordLogList) <= 0))
        {
            sleep(5);
            continue;
        }
        else
        {
            relayLogInfoAddProcess(sNormalRelayLogList, addInfo.stmtNormal, RELAY_LOGS_NORMAL_TABLE);
            relayLogInfoAddProcess(sPassRelayLogList, addInfo.stmtPass, RELAY_LOGS_PASS_TABLE);
            relayLogInfoAddProcess(sStrangerRelayLogList, addInfo.stmtStranger, RELAY_LOGS_STRANGER_TABLE);
            relayLogInfoAddProcess(sAiDetectLogList, addInfo.stmtAiDetect, RELAY_AI_DETECT_TABLE);
            relayLogInfoAddProcess(sAvRecordLogList, addInfo.stmtAvRecord, RELAY_AV_RECORD_TABLE);
            vSystem("sync");
        }
    }
    relayLogInfoAddDestroy(addInfo);
}

STATIC status_t normalRelayLogsDbTransfer(sDB *backDbPtr,const char *oldTableName)
{
    int32_t ret,total,i,j,result=OK;
    sDbResult_t *searchResult = NULL;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;

    columnValueList = (columnValue_t *)uMalloc(20 * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(relayLogsLogName, "columnValueList uMalloc error.");
        result = ERROR;
        goto TRANS_FAIL;
    }

    //total = relayLogsListTotalGetByType(RELAY_LOGS_NORMAL_TABLE);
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
            searchResult = relayLogsNormalInfoSearch(oldTableName, SORT_ASC, 100, i);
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
                    ret = sDbAddRow(backDbPtr, NORMAL_RELAY_LOGS_TABLE_NAME_STR, column, columnValueList);
                    if (ret < 0)
                    {
                        logError(relayLogsLogName, "%s: relay logs sDbAddRow error.", __FUNCTION__);
                        result = ERROR;
                        goto TRANS_FAIL;
                    }
                }
                i+=searchResult->row;
                relayLogsSearchResultFree(searchResult);
                searchResult = NULL;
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
    if (columnValueList)
    {
        uFree(columnValueList);
        columnValueList = NULL;
    }
    relayLogsSearchResultFree(searchResult);
    return result;
}

STATIC status_t passFaceRelayLogsDbTransfer(sDB *backDbPtr,const char *oldTableName)
{
    int32_t ret,total,i,j,result=OK;
    sDbResult_t *searchResult = NULL;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;

    columnValueList = (columnValue_t *)uMalloc(20 * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(relayLogsLogName, "columnValueList uMalloc error.");
        result = ERROR;
        goto TRANS_FAIL;
    }

    //total = relayLogsListTotalGetByType(RELAY_LOGS_PASS_TABLE);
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
            searchResult = relayLogsFaceInfoSearch(oldTableName, SORT_INVALID, 0, 100, i);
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
                    ret = sDbAddRow(backDbPtr, PASS_FACE_RELAY_LOGS_TABLE_NAME_STR, column, columnValueList);
                    if (ret < 0)
                    {
                        logError(relayLogsLogName, "%s: relay logs sDbAddRow error.", __FUNCTION__);
                        result = ERROR;
                        goto TRANS_FAIL;
                    }
                }
                i+=searchResult->row;
                relayLogsSearchResultFree(searchResult);
                searchResult = NULL;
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
    if (columnValueList)
    {
        uFree(columnValueList);
        columnValueList = NULL;
    }
    relayLogsSearchResultFree(searchResult);
    return result;
}

STATIC status_t strangerFaceRelayLogsDbTransfer(sDB *backDbPtr,const char *oldTableName)
{
    int32_t ret,total,i,j,result=OK;
    sDbResult_t *searchResult = NULL;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;

    columnValueList = (columnValue_t *)uMalloc(20 * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(relayLogsLogName, "columnValueList uMalloc error.");
        result = ERROR;
        goto TRANS_FAIL;
    }

    //total = relayLogsListTotalGetByType(RELAY_LOGS_STRANGER_TABLE);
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
            searchResult = relayLogsFaceInfoSearch(oldTableName, SORT_INVALID, 1, 100, i);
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
                    ret = sDbAddRow(backDbPtr, STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR, column, columnValueList);
                    if (ret < 0)
                    {
                        logError(relayLogsLogName, "%s: relay logs sDbAddRow error.", __FUNCTION__);
                        result = ERROR;
                        goto TRANS_FAIL;
                    }
                }
                i+=searchResult->row;
                relayLogsSearchResultFree(searchResult);
                searchResult = NULL;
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
    if (columnValueList)
    {
        uFree(columnValueList);
        columnValueList = NULL;
    }
    relayLogsSearchResultFree(searchResult);
    return result;
}
#if 0
STATIC status_t relayLogsDbTransfer(const char *oldTableName)
{
    int32_t ret,total,i,j,result=OK;
    sDB *backDbPtr = NULL;

    ret = relayLogsDbTableInit(SDEV_DB_FILE_RELAY_BACK);
    if (ret == ERROR)
    {
        logError(relayLogsLogName, "%s %s init error.", __FUNCTION__, SDEV_DB_FILE_RELAY_BACK);
        return ERROR;
    }
    backDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_RELAY_BACK);

    total = relayLogsListTotalGetForName(oldTableName);
    logDebug(relayLogsLogName, "%s relay logs total=%d.", __FUNCTION__, total);
    if (total > 0)
    {
        ret = normalRelayLogsDbTransfer(backDbPtr,oldTableName);
        if(ret != OK)
        {
            logError(relayLogsLogName, "%s: normalRelayLogsDbTransfer error.", __FUNCTION__);
            result = ERROR;
            goto TRANS_FAIL;
        }
        ret = passFaceRelayLogsDbTransfer(backDbPtr,oldTableName);
        if(ret != OK)
        {
            logError(relayLogsLogName, "%s: passFaceRelayLogsDbTransfer error.", __FUNCTION__);
            result = ERROR;
            goto TRANS_FAIL;
        }
        ret = strangerFaceRelayLogsDbTransfer(backDbPtr,oldTableName);
        if(ret != OK)
        {
            logError(relayLogsLogName, "%s: strangerFaceRelayLogsDbTransfer error.", __FUNCTION__);
            result = ERROR;
            goto TRANS_FAIL;
        }
    }

TRANS_FAIL:
    
    if (backDbPtr)
    {
        sDbClose(backDbPtr);
        backDbPtr = NULL;
    }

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
#else

STATIC void relayLogsDbTableDrop(const char *tableName)
{
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;
    char cmdStr[FILE_NAME_LEN_MAX] = {0};

    if (!tableName)
    {
        logError(relayLogsLogName, "%s param error.", __FUNCTION__);
        return ;
    }

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return;
    }

    sprintf(cmdStr, "DROP TABLE IF EXISTS %s;", tableName);
    status = sDbExec(sRelayDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
    }
    
    relayLogsSearchResultFree(searchResult);
    return ;
}


STATIC status_t relayLogsDbTableNew()
{
    int32_t i = 0;
    int32_t rc = SQLITE_OK;
    sqlite3 *db = NULL;
    char* errmsg = NULL;

    rc = sqlite3_exec(sRelayDbPtr->db, DB_CREATE_NORMAL_RELAY_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(relayLogsLogName, "%s: error '%s'.", 
            __FUNCTION__, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    
    rc = sqlite3_exec(sRelayDbPtr->db, DB_CREATE_PASS_FACE_RELAY_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(relayLogsLogName, "%s: error '%s'.", 
            __FUNCTION__, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    
    rc = sqlite3_exec(sRelayDbPtr->db, DB_CREATE_STRANGER_FACE_RELAY_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logError(relayLogsLogName, "%s: error '%s'.", 
            __FUNCTION__, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }

    return OK;
    
}

STATIC status_t relayLogsDbTransfer(const char *oldTableName)
{
    int32_t ret,total,result=OK;
    char sql[EGS_BUFFER_LEN_256_BYTES] = {0};
    sqlite3_stmt* stmtGet=NULL, *stmtNormal=NULL, *stmtPass=NULL, *stmtStranger=NULL, *stmtTemp=NULL;
    relayOpenType_e openType;
    relayOpenResult_e openResult;
    const char *msg;
    time_t start;

    if (!oldTableName)
    {
        logError(relayLogsLogName, "%s: oldTableName null .", __FUNCTION__);
        return ERROR;
    }

    logInfo(relayLogsLogName, "%s: oldTableName=[%s] .", __FUNCTION__, oldTableName);
    start = tickGet();
    
    total = relayLogsListTotalGetForName(oldTableName);
    logDebug(relayLogsLogName, "%s relay logs total=%d.", __FUNCTION__, total);
    if (total > 0)
    {
        memset(sql, 0, EGS_BUFFER_LEN_256_BYTES);
        snprintf(sql, EGS_BUFFER_LEN_256_BYTES, "SELECT * FROM %s;", oldTableName);
        result = sqlite3_prepare_v2(sRelayDbPtr->db, sql, strlen(sql), &stmtGet, NULL);
        if (SQLITE_OK != result)
        {
            logError(relayLogsLogName, "%s: [%s] prepare error.", __FUNCTION__, sql);
            goto TRANS_FAIL;
        }

        memset(sql, 0, EGS_BUFFER_LEN_256_BYTES);
        snprintf(sql,EGS_BUFFER_LEN_256_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
                                        NORMAL_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_RELAY,RELAY_ITEM_LOGS_TYPE,RELAY_ITEM_LOGS_RESULT,
                                        RELAY_ITEM_LOGS_TIME,RELAY_ITEM_LOGS_NAME,RELAY_ITEM_LOGS_EXTRA,RELAY_ITEM_LOGS_RECORD_PIC,
                                        RELAY_ITEM_LOGS_CURRENT_PIC,RELAY_ITEM_LOGS_STATUS,RELAY_ITEM_LOGS_REASON,RELAY_ITEM_LOGS_REFID,
                                        RELAY_ITEM_LOGS_FACE_PIC,RELAY_ITEM_LOGS_FACE_SIMILARITY,RELAY_ITEM_LOGS_FACE_RECT);
        result = sqlite3_prepare_v2(sRelayDbPtr->db, sql, strlen(sql), &stmtNormal, NULL);
        if (SQLITE_OK != result)
        {
            logError(relayLogsLogName, "%s: [%s] prepare error.", __FUNCTION__, sql);
            goto TRANS_FAIL;
        }

        memset(sql, 0, EGS_BUFFER_LEN_256_BYTES);
        snprintf(sql,EGS_BUFFER_LEN_256_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
                                        PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_RELAY,RELAY_ITEM_LOGS_TYPE,RELAY_ITEM_LOGS_RESULT,
                                        RELAY_ITEM_LOGS_TIME,RELAY_ITEM_LOGS_NAME,RELAY_ITEM_LOGS_EXTRA,RELAY_ITEM_LOGS_RECORD_PIC,
                                        RELAY_ITEM_LOGS_CURRENT_PIC,RELAY_ITEM_LOGS_STATUS,RELAY_ITEM_LOGS_REASON,RELAY_ITEM_LOGS_REFID,
                                        RELAY_ITEM_LOGS_FACE_PIC,RELAY_ITEM_LOGS_FACE_SIMILARITY,RELAY_ITEM_LOGS_FACE_RECT);
        result = sqlite3_prepare_v2(sRelayDbPtr->db, sql, strlen(sql), &stmtPass, NULL);
        if (SQLITE_OK != result)
        {
            logError(relayLogsLogName, "%s: [%s] prepare error.", __FUNCTION__, sql);
            goto TRANS_FAIL;
        }

        memset(sql, 0, EGS_BUFFER_LEN_256_BYTES);
        snprintf(sql,EGS_BUFFER_LEN_256_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
                                        STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,RELAY_ITEM_LOGS_RELAY,RELAY_ITEM_LOGS_TYPE,RELAY_ITEM_LOGS_RESULT,
                                        RELAY_ITEM_LOGS_TIME,RELAY_ITEM_LOGS_NAME,RELAY_ITEM_LOGS_EXTRA,RELAY_ITEM_LOGS_RECORD_PIC,
                                        RELAY_ITEM_LOGS_CURRENT_PIC,RELAY_ITEM_LOGS_STATUS,RELAY_ITEM_LOGS_REASON,RELAY_ITEM_LOGS_REFID,
                                        RELAY_ITEM_LOGS_FACE_PIC,RELAY_ITEM_LOGS_FACE_SIMILARITY,RELAY_ITEM_LOGS_FACE_RECT);
        result = sqlite3_prepare_v2(sRelayDbPtr->db, sql, strlen(sql), &stmtStranger, NULL);
        if (SQLITE_OK != result)
        {
            logError(relayLogsLogName, "%s: [%s] prepare error.", __FUNCTION__, sql);
            goto TRANS_FAIL;
        }

        while (SQLITE_ROW == sqlite3_step(stmtGet))
        {
            openType = sqlite3_column_int(stmtGet, RELAY_ITEM_LOGS_TYPE_DB_NUM);
            openResult = sqlite3_column_int(stmtGet, RELAY_ITEM_LOGS_RESULT_DB_NUM);

            if (RELAY_OPEN_TYPE_FACE == openType)
            {
                if (RELAY_OPEN_SUCCESS == openResult)
                {
                    stmtTemp = stmtPass;
                }
                else
                {
                    stmtTemp = stmtStranger;
                }
            }
            else
            {
                stmtTemp = stmtNormal;
            }

            sqlite3_bind_int(stmtTemp, RELAY_ITEM_LOGS_RELAY_DB_NUM, sqlite3_column_int(stmtGet, RELAY_ITEM_LOGS_RELAY_DB_NUM));
            sqlite3_bind_int(stmtTemp, RELAY_ITEM_LOGS_TYPE_DB_NUM, openType);
            sqlite3_bind_int(stmtTemp, RELAY_ITEM_LOGS_RESULT_DB_NUM, openResult);
            sqlite3_bind_int(stmtTemp, RELAY_ITEM_LOGS_TIME_DB_NUM, sqlite3_column_int(stmtGet, RELAY_ITEM_LOGS_TIME_DB_NUM));
            msg = sqlite3_column_text(stmtGet, RELAY_ITEM_LOGS_NAME_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_NAME_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_NAME_DB_NUM, "", 0, NULL);
            }
            
            msg = sqlite3_column_text(stmtGet, RELAY_ITEM_LOGS_EXTRA_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_EXTRA_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_EXTRA_DB_NUM, "", 0, NULL);
            }
            
            msg = sqlite3_column_text(stmtGet, RELAY_ITEM_LOGS_RECORD_PIC_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_RECORD_PIC_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_RECORD_PIC_DB_NUM, "", 0, NULL);
            }
            
            msg = sqlite3_column_text(stmtGet, RELAY_ITEM_LOGS_CURRENT_PIC_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_CURRENT_PIC_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_CURRENT_PIC_DB_NUM, "", 0, NULL);
            }
            sqlite3_bind_int(stmtTemp, RELAY_ITEM_LOGS_STATUS_DB_NUM, sqlite3_column_int(stmtGet, RELAY_ITEM_LOGS_STATUS_DB_NUM));
            sqlite3_bind_int(stmtTemp, RELAY_ITEM_LOGS_REASON_DB_NUM, sqlite3_column_int(stmtGet, RELAY_ITEM_LOGS_REASON_DB_NUM));
            msg = sqlite3_column_text(stmtGet, RELAY_ITEM_LOGS_REFID_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_REFID_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_REFID_DB_NUM, "", 0, NULL);
            }
            
            msg = sqlite3_column_text(stmtGet, RELAY_ITEM_LOGS_FACE_PIC_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_FACE_PIC_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_FACE_PIC_DB_NUM, "", 0, NULL);
            }
            
            msg = sqlite3_column_text(stmtGet, RELAY_ITEM_LOGS_FACE_SIMILARITY_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_FACE_SIMILARITY_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_FACE_SIMILARITY_DB_NUM, "", 0, NULL);
            }
            
            msg = sqlite3_column_text(stmtGet, RELAY_ITEM_LOGS_FACE_RECT_DB_NUM);
            if (msg)
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_FACE_RECT_DB_NUM, msg, strlen(msg), NULL);
            }
            else
            {
                sqlite3_bind_text(stmtTemp, RELAY_ITEM_LOGS_FACE_RECT_DB_NUM, "", 0, NULL);
            }

            ret = sqlite3_step(stmtTemp);
            if (SQLITE_DONE == ret)
            {
                if (RELAY_OPEN_TYPE_FACE == openType)
                {
                    if (RELAY_OPEN_SUCCESS == openResult)
                    {
                        gPassFaceRelayLogsCurNums++;
                    }
                    else
                    {
                        gStrangerFaceRelayLogsCurNums++;
                    }
                }
                else
                {
                    gNormalRelayLogsCurNums++;
                }
            }
            else
            {
                logWarn(relayLogsLogName, "%s add failed ret = [%d]", __FUNCTION__, ret);
            }
            sqlite3_reset(stmtTemp);
        }
    }

TRANS_FAIL:
    

    if (stmtGet)
    {
        sqlite3_finalize(stmtGet);
    }
    if (stmtNormal)
    {
        sqlite3_finalize(stmtNormal);
    }
    if (stmtPass)
    {
        sqlite3_finalize(stmtPass);
    }
    if (stmtStranger)
    {
        sqlite3_finalize(stmtStranger);
    }

    relayLogsDbTableDrop(oldTableName);

    uFree((void *)oldTableName);

    if (result == OK)
    {
        logInfo(relayLogsLogName, "%s: success useTime=[%d]ms", __FUNCTION__, (tickGet() - start)*10);
    }
    else 
    {
        logError(relayLogsLogName, "%s: failed useTime=[%d]ms", __FUNCTION__, (tickGet() - start)*10);
    }
    return result;

}
#endif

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
    if (OK == status && searchResult)
    {
        column = (searchResult->row-1);
        if((SDEV_DB_FILE_RELAY_TABLE_NUM_V5) == column)
        {
            for (i = 0; i < column; i++)
            {
                if(0 == strstr(searchResult->result[searchResult->column+i], AV_RECORD_LOGS_TABLE_NAME_STR))
                {
                    relayLogsSearchResultFree(searchResult);
                    return ;
                }
            }
        }
        else
        {
            if ((SDEV_DB_FILE_RELAY_TABLE_NUM_V4) == column)
            {
                int32_t rc = SQLITE_OK;
                sqlite3 *db = NULL;
                char* errmsg = NULL;
                rc = sqlite3_exec(sRelayDbPtr->db, DB_CREATE_AV_RECORD_LOGS_TABLE, NULL, NULL, &errmsg);
                if (rc != SQLITE_OK)
                {
                    logError(relayLogsLogName, "%s: error '%s'.", 
                        __FUNCTION__, NULL==errmsg?"":errmsg);
                    sqlite3_free(errmsg);
                }
                relayLogsSearchResultFree(searchResult);
                return ;
            }

            if ((SDEV_DB_FILE_RELAY_TABLE_NUM_V3) == column)
            {
                int32_t rc = SQLITE_OK;
                sqlite3 *db = NULL;
                char* errmsg = NULL;
                rc = sqlite3_exec(sRelayDbPtr->db, DB_CREATE_AI_DETECT_LOGS_TABLE, NULL, NULL, &errmsg);
                if (rc != SQLITE_OK)
                {
                    logError(relayLogsLogName, "%s: error '%s'.", 
                        __FUNCTION__, NULL==errmsg?"":errmsg);
                    sqlite3_free(errmsg);
                }
                relayLogsSearchResultFree(searchResult);
                return ;
            }
            
            for (i = 0; i < column; i++)
            {
                if (0 == strncasecmp(tableNameBasic, searchResult->result[searchResult->column+i], strlen(tableNameBasic)))
                {
                    if (0 == strcasecmp(RELAY_LOGS_TABLE_NAME_STR, searchResult->result[searchResult->column+i]))
                    {
                        uStrSafeCopy(relaylogTableName, FILE_NAME_LEN_MAX, searchResult->result[searchResult->column+i]);
                        break;
                    }
                    else if(0 == strcasecmp("relaylogsV1", searchResult->result[searchResult->column+i]))
                    {
                        uStrSafeCopy(relaylogTableName, FILE_NAME_LEN_MAX, searchResult->result[searchResult->column+i]);
                        break;
                    }
                    else
                    {
                        //do nothing
                    }
                }
                else
                {
                
                }
            }
        }
        relayLogsSearchResultFree(searchResult);
    }
    relayLogsDbTableNew();

    uAsyncCall(relayLogsDbTransfer, uStrGetCopy(relaylogTableName));
    #if 0
    if (relayLogsDbTransfer((const)relaylogTableName) != OK)
    {
        logError(relayLogsLogName, "%s transfer failed.", __FUNCTION__);
    }
    else
    {
        logInfo(relayLogsLogName, "%s transfer success.", __FUNCTION__);
    }
    #endif
    return ;
}

/**
 * @brief 打开数据库
 * @param void
 * @return OK/ERROR
 */
status_t relayLogsOpenDatabase()
{
    imTableExecResult_e ret;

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

    if (!sRelayDbPtr)
    {
        logError(relayLogsLogName, "%s: sDbOpen error.", __FUNCTION__);
        return ERROR;
    }
    
    ret = relayLogInfoAddInit(&addInfo);
    if(IM_TABLE_SUCCESS != ret)
    {
        logError(relayLogsLogName, "%s: relayLogInfoAddInit error.", __FUNCTION__);
        return ERROR;
    }
    
    sNormalRelayLogList = uListInit(TRUE);
    if (!sNormalRelayLogList)
    {
        logError(relayLogsLogName, "%s: sNormalRelayLogList init error.", __FUNCTION__);
    }
    sPassRelayLogList = uListInit(TRUE);
    if (!sPassRelayLogList)
    {
        logError(relayLogsLogName, "%s: sPassRelayLogList init error.", __FUNCTION__);
    }
    sStrangerRelayLogList = uListInit(TRUE);
    if (!sStrangerRelayLogList)
    {
        logError(relayLogsLogName, "%s: sStrangerRelayLogList init error.", __FUNCTION__);
    }
    sAiDetectLogList = uListInit(TRUE);
    if (!sAiDetectLogList)
    {
        logError(relayLogsLogName, "%s: sAiDetectLogList init error.", __FUNCTION__);
    }
    sAvRecordLogList = uListInit(TRUE);
    if (!sAvRecordLogList)
    {
        logError(relayLogsLogName, "%s: sAvRecordLogList init error.", __FUNCTION__);
    }

    normalRelayLogsMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_RELAY_LOGS_NUMS);
    faceRelayLogsMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_FACE_RELAY_LOGS_NUMS);
    aiDetectLogsMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_AI_DETECT_LOGS_NUMS);
    avRecordLogsMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_AV_RECORD_LOGS_NUMS);
    gNormalRelayLogsCurNums = relayLogsListTotalGetForName(NORMAL_RELAY_LOGS_TABLE_NAME_STR);
    gPassFaceRelayLogsCurNums = relayLogsListTotalGetForName(PASS_FACE_RELAY_LOGS_TABLE_NAME_STR);
    gStrangerFaceRelayLogsCurNums = relayLogsListTotalGetForName(STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR);
    gAiDetectLogsCurNums = relayLogsListTotalGetForName(AI_DETECT_LOGS_TABLE_NAME_STR);
    gAvRecordLogsCurNums = relayLogsListTotalGetForName(AV_RECORD_LOGS_TABLE_NAME_STR);
    
    taskSpawn(RELAY_LOG_TASK_NAME, RELAY_LOG_TASK_PRIORITY, 0, RELAY_LOG_TASK_STACK_SIZE, (FUNCPTR)relayLogTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    
    mtAddHttpGetFunc(NULL, RELAY_LOG_EXPORT, (FUNCPTR)relayDataHttpExport, MT_HTTP_GET_SYNC_SELF_RSP);
    uEventCare("AV_RECORD_TRIGGER_EVENT_NAME", avRecordLogsInfoAddProcess, NULL);
    
    //sRelayDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_RELAY);

    uEventCare(STORAGE_RESET_EVENT_NAME, relayLogsDbEventResetPhoneProcess, NULL);
    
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
    char cmdStr[RELAY_LOGS_BUFFER_LEN_256_BYTES] = {0};
    status_t status = ERROR;
    sDbResult_t *deleteResult = NULL;
    int32_t num = 0;
    deleteResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == deleteResult)
    {
        logError(relayLogsLogName, "%s: deleteResult uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    switch (delInfo->type)
    {
        case RELAY_LOGS_DELETE_BY_INDEX:
            snprintf(cmdStr, sizeof(cmdStr), "delete from %s where id in (select id from %s limit %d offset %d);", 
                            delInfo->tableName, delInfo->tableName, delInfo->limit,delInfo->offset);
            break;
        case RELAY_LOGS_DELETE_BY_DATETIME:
            snprintf(cmdStr, sizeof(cmdStr), "delete from %s where time >=%d and time <=%d ;", 
                            delInfo->tableName,delInfo->startTime,delInfo->endTime);
            break;
        default:
            break;
    }
    logInfo(relayLogsLogName, "%s cmdStr = [%s].", __FUNCTION__, cmdStr);
    status = sDbExec(sRelayDbPtr, cmdStr, deleteResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, deleteResult->erroMsg?deleteResult->erroMsg:"");
        relayLogsSearchResultFree(deleteResult);
        return IM_TABLE_ERROR;
    }
    if (deleteResult && deleteResult->result && deleteResult->result[1])
    {
        num = atoi(deleteResult->result[1]);
    }
    relayLogsSearchResultFree(deleteResult);

    if (strcmp(delInfo->tableName, NORMAL_RELAY_LOGS_TABLE_NAME_STR) == 0)
    {
        gNormalRelayLogsCurNums -= delInfo->limit;
        if (gNormalRelayLogsCurNums < 0)
        {
            gNormalRelayLogsCurNums = 0;
        }
    }
    else if (strcmp(delInfo->tableName, PASS_FACE_RELAY_LOGS_TABLE_NAME_STR) == 0)
    {
        gPassFaceRelayLogsCurNums -= delInfo->limit;
        if (gPassFaceRelayLogsCurNums < 0)
        {
            gPassFaceRelayLogsCurNums = 0;
        }
    }
    else if (strcmp(delInfo->tableName, STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR) == 0)
    {
        gStrangerFaceRelayLogsCurNums -= delInfo->limit;
        if (gStrangerFaceRelayLogsCurNums < 0)
        {
            gStrangerFaceRelayLogsCurNums = 0;
        }
    }
    return IM_TABLE_SUCCESS;
}
sDbResult_t *relayLogsInfoWebDisplay(int32_t type,int32_t limit, int32_t offset,int32_t *totalList)
{
    int32_t id = 0;
    int32_t total = 0;
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;
    char sqlStr[RELAY_LOGS_BUFFER_LEN_256_BYTES] = {0};

    switch (type)
    {
        case RELAY_LOGS_NORMAL_TABLE:
            total = relayLogsListTotalGetByType(RELAY_LOGS_NORMAL_TABLE);
            snprintf(sqlStr, RELAY_LOGS_BUFFER_LEN_256_BYTES, "select * from %s where rowid in (select rowid from %s order by rowid desc limit %d offset %d)order by %s desc;", 
                                                    NORMAL_RELAY_LOGS_TABLE_NAME_STR,NORMAL_RELAY_LOGS_TABLE_NAME_STR,
                                                    limit,offset,RELAY_ITEM_LOGS_TIME);
            break;
        case RELAY_LOGS_PASS_TABLE:
            total = relayLogsListTotalGetByType(RELAY_LOGS_PASS_TABLE);
            snprintf(sqlStr, RELAY_LOGS_BUFFER_LEN_256_BYTES, "select * from %s where rowid in (select rowid from %s order by rowid desc limit %d offset %d)order by %s desc;", 
                                                    PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,PASS_FACE_RELAY_LOGS_TABLE_NAME_STR,
                                                    limit,offset,RELAY_ITEM_LOGS_TIME);
            break;
        case RELAY_LOGS_STRANGER_TABLE:
            total = relayLogsListTotalGetByType(RELAY_LOGS_STRANGER_TABLE);
            snprintf(sqlStr, RELAY_LOGS_BUFFER_LEN_256_BYTES, "select * from %s where rowid in (select rowid from %s order by rowid desc limit %d offset %d)order by %s desc;", 
                                                    STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,STRANGER_FACE_RELAY_LOGS_TABLE_NAME_STR,
                                                    limit,offset,RELAY_ITEM_LOGS_TIME);
            break;
        case RELAY_AI_DETECT_TABLE:
                    total = relayLogsListTotalGetByType(RELAY_AI_DETECT_TABLE);
                    snprintf(sqlStr, RELAY_LOGS_BUFFER_LEN_256_BYTES, "select * from %s where rowid in (select rowid from %s order by rowid desc limit %d offset %d)order by %s desc;", 
                                                            AI_DETECT_LOGS_TABLE_NAME_STR,AI_DETECT_LOGS_TABLE_NAME_STR,
                                                            limit,offset,AI_DETECT_ITEM_LOGS_TIME);
            break;
        case RELAY_AV_RECORD_TABLE:
                    total = relayLogsListTotalGetByType(RELAY_AV_RECORD_TABLE);
                    snprintf(sqlStr, RELAY_LOGS_BUFFER_LEN_256_BYTES, "select * from %s where rowid in (select rowid from %s order by rowid desc limit %d offset %d)order by %s desc;", 
                                                            AV_RECORD_LOGS_TABLE_NAME_STR,AV_RECORD_LOGS_TABLE_NAME_STR,
                                                            limit,offset,AV_RECORD_ITEM_LOGS_TIME);
        default:
            break;
    }
    if(totalList != NULL)
    {
        *totalList = total;
    }
    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logError(relayLogsLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }

    status = sDbExec(sRelayDbPtr, sqlStr, searchResult);
    if (OK != status)
    {
        logError(relayLogsLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, sqlStr, searchResult->erroMsg?searchResult->erroMsg:"");
        relayLogsSearchResultFree(searchResult);
        return NULL;
    }
    return searchResult;
}

#if 0
static int relayAddTestRunning = 0;
void relayLogsAddTestTask(int num)
{
    relayLogsInfo_t *info;
    int32_t ret, i;
    sqlite3_stmt* stmt = addInfo.stmtNormal;
    time_t start,now;

    printf("->>> %s start\n", __FUNCTION__);
    relayAddTestRunning = 1;
    info = uMalloc(sizeof(relayLogsInfo_t));
    info->relay = RELAY_1;
    info->openType = RELAY_OPEN_TYPE_CARD;
    info->openResult = RELAY_OPEN_SUCCESS;
    uStrSafeCopy(info->userName, sizeof(info->userName), "cardAddTest");
    uStrSafeCopy(info->extra, sizeof(info->extra), "0123456789");

    start = time(NULL);
    sDbBeginTransaction(sRelayDbPtr);
    i = 0;
    while(i<num && relayAddTestRunning)
    {
        info->openTime = time(NULL);
        sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_RELAY_DB_NUM, info->relay);
        sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_TYPE_DB_NUM, info->openType);
        sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_RESULT_DB_NUM, info->openResult);
        sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_TIME_DB_NUM, info->openTime);
        sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_NAME_DB_NUM, info->userName, strlen(info->userName), NULL);
        sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_EXTRA_DB_NUM, info->extra, strlen(info->extra), NULL);
        sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_RECORD_PIC_DB_NUM, info->recordPic, strlen(info->recordPic), NULL);
        sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_CURRENT_PIC_DB_NUM, info->currentPic, strlen(info->currentPic), NULL);
        sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_STATUS_DB_NUM, info->status);
        sqlite3_bind_int(stmt, RELAY_ITEM_LOGS_REASON_DB_NUM, info->reason);
        sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_REFID_DB_NUM, info->refID, strlen(info->refID), NULL);
        sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_FACE_PIC_DB_NUM, info->facePic, strlen(info->facePic), NULL);
        sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_FACE_SIMILARITY_DB_NUM, info->faceSimilarity, strlen(info->faceSimilarity), NULL);
        sqlite3_bind_text(stmt, RELAY_ITEM_LOGS_FACE_RECT_DB_NUM, info->faceRect, strlen(info->faceRect), NULL);

        ret = sqlite3_step(stmt);
        sqlite3_reset(stmt);
        now = time(NULL);
        i++;
    }
    sDbEndTransaction(sRelayDbPtr);
    now = time(NULL);

    uFree(info);
    relayAddTestRunning = 0;
    printf("->>> %s exit ! total time=[%d]ms\n", __FUNCTION__, (now-start)*10);
    return ;
}

void relayLogsAddTest(int num)
{
    if (!relayAddTestRunning)
    {
        uAsyncCall(relayLogsAddTestTask, num);
    }
    else
    {
        relayAddTestRunning = 0;
    }
}
#endif
