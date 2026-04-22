#include "egsDbApi.h"
#include "egsApi.h"
#include "egsUtils.h"
#include "imUtils.h"
#include "logApi.h"
#include "storageApi.h"
#include "uString.h"
#include "uMem.h"
#include "sysInfoApi.h"
#include "mtHttp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <stdbool.h>
#include <unistd.h>
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "configApi.h"
#include "curl_client.h"
#include "sqlite3.h"

STATIC char *egsSummaryLogName = "egs.summary";

/**
 * @brief 导出楼层字段时将英文逗号转换为分号，避免与CSV列分隔冲突
 * @param src 原始楼层字符串（数据库中一般为逗号分隔）
 * @param dst 输出缓冲区（用于CSV内容）
 * @param dstLen 输出缓冲区长度
 */
STATIC void egsSummaryCsvQuote(const char *src, char *dst, size_t dstLen)
{
    if (!dst || dstLen == 0)
    {
        return;
    }
    if (!src)
    {
        src = "";
    }

    uStrSafeCopy(dst, dstLen, src);
    uStrReplaceKey(dst, (int32_t)dstLen, ",", ";");
}

STATIC bool_t egsRelayMaxErrorCheck(relayIndex_e relay)
{
    int32_t doorNum = sysInfoGetDoorNums();
    if(1 == doorNum)
    {
        if(RELAY_1 < relay && relay < RELAY_ALL)
        {
            return TRUE;
        }
        else
        {
            //do nothing
        }
    }
    else if(2 == doorNum)
    {
        if(RELAY_MAX < relay)
        {
            return TRUE;
        }
        else
        {
            //do nothing
        }
    }
    else
    {
        //do nothing
        logError(egsSummaryLogName, "[%s] device doot num error[%d]!",__FUNCTION__, doorNum);
    }
    return FALSE;
}

/**
 * @brief 获取整合列表里面的总数目
 * @param void
 * @return 成功返回获取到的数目，失败返回错误码
 */
int32_t egsSummaryListTotalGet()
{
    int32_t ret = 0;

    ret = sDbGetRowsTotal(sDbPtr, EGS_TABLE_NAME_STR);
    if (0 > ret)
    {
        logError(egsSummaryLogName, "egsSummaryListTotalGet error.");
        return 0;
    }
    
    return ret;
}

status_t egsSummaryGetListToInfo(sDbResult_t searchResult, egsSummaryInfo_t *info)
{
    int32_t column = 0;

    if (NULL == info)
    {
        logError(egsSummaryLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    column = searchResult.column;
    
    if (searchResult.result[column+0])
    {
        info->id = atoi(searchResult.result[column+0]);
    }

    if (searchResult.result[column+1])
    {
        snprintf(info->name, sizeof(info->name), "%s", searchResult.result[column+1]);
    }

    if (searchResult.result[column+2])
    {
        info->status = atoi(searchResult.result[column+2]);
    }
    
    if (searchResult.result[column+3])
    {
        info->times = atoi(searchResult.result[column+3]);
    }

    if (searchResult.result[column+4])
    {
        info->relay = atoi(searchResult.result[column+4]);
    }

    if (searchResult.result[column+5])
    {
        snprintf(info->profile, sizeof(info->profile), "%s", searchResult.result[column+5]);
    }

    if (searchResult.result[column+6])
    {
        info->issuingTime = atoi(searchResult.result[column+6]);
    }

    if (searchResult.result[column+7])
    {
        info->source = atoi(searchResult.result[column+7]);
    }
    if (searchResult.result[column+8])
    {
        snprintf(info->refId, sizeof(info->refId), "%s", searchResult.result[column+8]);

    }
    if (searchResult.result[column+9])
    {
        snprintf(info->ownerId, sizeof(info->profile), "%s", searchResult.result[column+9]);
    }

    if (searchResult.result[column+10])
    {
        info->cardType = atoi(searchResult.result[column+10]);
    }

    if (searchResult.result[column+11])
    {
        snprintf(info->cardId, sizeof(info->cardId), "%s", searchResult.result[column+11]);
    }
    
    if (searchResult.result[column+12])
    {
        info->pwdType = atoi(searchResult.result[column+12]);
    }
    
    if (searchResult.result[column+13])
    {
        snprintf(info->number, sizeof(info->number), "%s", searchResult.result[column+13]);
    }

    if (searchResult.result[column+14])
    {
        snprintf(info->secNumber, sizeof(info->secNumber), "%s", searchResult.result[column+14]);
    }

    if (searchResult.result[column+15])
    {
        snprintf(info->pwd, sizeof(info->pwd), "%s", searchResult.result[column+15]);
    }

    if (searchResult.result[column+16])
    {
        snprintf(info->location, sizeof(info->location), "%s", searchResult.result[column+16]);
    }


    if (searchResult.result[column+17])
    {
        info->faceId = strtoull(searchResult.result[column+17], NULL, 0);
    }

    if (searchResult.result[column+18])
    {
        snprintf(info->picturePath , sizeof(info->picturePath), "%s", searchResult.result[column+18]);
    }

    if (searchResult.result[column+19])
    {
        snprintf(info->featurePath , sizeof(info->featurePath), "%s", searchResult.result[column+19]);
    }
   
    if (searchResult.result[column+20])
    {
        snprintf(info->qrNumber , sizeof(info->qrNumber), "%s", searchResult.result[column+20]);
    }

    if (searchResult.result[column+21])
    {
        snprintf(info->bluetoothUsrId , sizeof(info->bluetoothUsrId), "%s", searchResult.result[column+21]);
    }

    if (searchResult.result[column+22])
    {
        snprintf(info->floorAccess , sizeof(info->floorAccess), "%s", searchResult.result[column+22]);
    }



    return OK;
}

status_t egsSummaryGetInfoToList(columnValue_t *columnValueList, egsSummaryInfo_t *info)
{
    if (!columnValueList || !info)
    {
        logError(egsSummaryLogName, "egsCardInfoAdd: param error.");
        return ERROR;
    }

    if (RELAY_INVALID == info->relay || info->relay > RELAY_MAX || TRUE == egsRelayMaxErrorCheck(info->relay))
    {
        logWarn(egsSummaryLogName, "%s name = [%s] refid = [%s]relay is invalid!\n.", __FUNCTION__,info->name,info->refId);
        return ERROR;
    }
    
    if(sysInfoGetDoorNums() == 1 && info->relay == RELAY_ALL)
    {
        info->relay = RELAY_1;
        logWarn(egsSummaryLogName, "%s: Only 1 relay is supported,relay all maps to relay 1", __FUNCTION__);
    }

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NAME);
    snprintf(columnValueList[0].columnValue, URL_LEN_MAX, "%s", info->name);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_STATUS);
    snprintf(columnValueList[1].columnValue, URL_LEN_MAX, "%d", info->status);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_TIMES);
    snprintf(columnValueList[2].columnValue, URL_LEN_MAX, "%d", info->times);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_RELAY);
    snprintf(columnValueList[3].columnValue, URL_LEN_MAX, "%d", info->relay);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PROFILE);
    snprintf(columnValueList[4].columnValue, URL_LEN_MAX, "%s", info->profile);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ISSUING);
    snprintf(columnValueList[5].columnValue, URL_LEN_MAX, "%d", info->issuingTime);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_SOURCE);
    snprintf(columnValueList[6].columnValue, URL_LEN_MAX, "%d", info->source);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_REF_ID);
    snprintf(columnValueList[7].columnValue, URL_LEN_MAX, "%s", info->refId);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_OWNER);
    snprintf(columnValueList[8].columnValue, URL_LEN_MAX, "%s", info->ownerId);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_CARD_TYPE);
    snprintf(columnValueList[9].columnValue, URL_LEN_MAX, "%d", info->cardType);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_CARDID);
    snprintf(columnValueList[10].columnValue, URL_LEN_MAX, "%s", info->cardId);
    uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD_TYPE);
    snprintf(columnValueList[11].columnValue, URL_LEN_MAX, "%d", info->pwdType);
    uStrSafeCopy(columnValueList[12].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NUMBER);
    snprintf(columnValueList[12].columnValue, URL_LEN_MAX, "%s", info->number);
    uStrSafeCopy(columnValueList[13].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_SEC_NUMBER);
    snprintf(columnValueList[13].columnValue, URL_LEN_MAX, "%s", info->secNumber);
    uStrSafeCopy(columnValueList[14].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD);
    snprintf(columnValueList[14].columnValue, URL_LEN_MAX, "%s", info->pwd);
    uStrSafeCopy(columnValueList[15].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_LOCATION);
    snprintf(columnValueList[15].columnValue, URL_LEN_MAX, "%s", info->location);
    uStrSafeCopy(columnValueList[16].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_FACEID);
    snprintf(columnValueList[16].columnValue, URL_LEN_MAX, "%llu", info->faceId);
    uStrSafeCopy(columnValueList[17].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PICTURE);
    snprintf(columnValueList[17].columnValue, URL_LEN_MAX, "%s", info->picturePath);
    uStrSafeCopy(columnValueList[18].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_FEATURE);
    snprintf(columnValueList[18].columnValue, URL_LEN_MAX, "%s", info->featurePath);
    uStrSafeCopy(columnValueList[19].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_QR_NUMBER);
    snprintf(columnValueList[19].columnValue, URL_LEN_MAX, "%s", info->qrNumber);
    uStrSafeCopy(columnValueList[20].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_BLUETOOTH_USR_ID);
    snprintf(columnValueList[20].columnValue, URL_LEN_MAX, "%s", info->bluetoothUsrId);
    uStrSafeCopy(columnValueList[21].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_FLOOR_ACCESS);
    snprintf(columnValueList[21].columnValue, URL_LEN_MAX, "%s", info->floorAccess);

    return OK;
}

imTableExecResult_e egsSummaryInfoIsNotExist(egsSummaryInfo_t *info, int32_t id)
{
    imTableExecResult_e ret;

    if (NULL == info)
    {
        return IM_TABLE_ERROR;
    }

    if (NULL != info->cardId && 0 != strlen(info->cardId))
    {
        ret = egsCardInfoGetByCardId(info->cardId, NULL, id);
        if (ret == IM_TABLE_SUCCESS)
        {
            logInfo(egsSummaryLogName, "%s: card exiting.\n", __FUNCTION__);
            return IM_TABLE_CARD_EXIST;
        }
    }

    if (NULL != info->pwd && 0 != strlen(info->pwd))
    {
        if (info->pwdType==EGS_PWD_LOCAL || info->pwdType==EGS_PWD_LOCAL_AND_REMOTE)
        {
            ret = egsLocalPwdInfoGet(info->pwd, NULL, id);
            if (ret == IM_TABLE_SUCCESS)
            {
                logInfo(egsSummaryLogName, "%s: local pwd exiting.\n", __FUNCTION__);
                return IM_TABLE_PWD_EXIST;
            }
        }

        if (info->pwdType==EGS_PWD_REMOTE || info->pwdType==EGS_PWD_LOCAL_AND_REMOTE)
        {            
            ret = egsRemotePwdInfoGet(info->pwd, info->number, NULL, id);
            if (ret == IM_TABLE_SUCCESS)
            {
                logInfo(egsSummaryLogName, "%s: remote pwd exiting.\n", __FUNCTION__);
                return IM_TABLE_PWD_EXIST;
            }
        }
    }

    if (NULL != info->refId && 0 != strlen(info->refId))
    {
        ret = egsSummaryInfoGetByRefId(info->refId, NULL, id);
        if (ret == IM_TABLE_SUCCESS)
        {
            logInfo(egsSummaryLogName, "%s: refID exiting.\n", __FUNCTION__);
            return IM_TABLE_REFID_EXIST;
        }
    }

    if (info->faceId > 0)
    {
        ret = egsFaceInfoGetByFaceId(info->faceId, NULL, id);
        if (ret == IM_TABLE_SUCCESS)
        {
            logInfo(egsSummaryLogName, "%s: faceID exiting.\n", __FUNCTION__);
            return IM_TABLE_FACEID_EXIST;
        }
    
    }

    if (NULL != info->bluetoothUsrId && 0 != strlen(info->bluetoothUsrId))
    {
        ret = egsBluetoothInfoGetById(info->bluetoothUsrId, NULL, id);
        if (ret == IM_TABLE_SUCCESS)
        {
            logInfo(egsSummaryLogName, "%s: bluetoothUsrId exiting.\n", __FUNCTION__);
            return IM_TABLE_BLUETOOTHUSRID_EXIST;
        }
    }

    return IM_TABLE_SUCCESS;
}


/**
 * @brief 根据ID获取信息
 * @param id
 * @param refId 保存获取到的信息
 * @return 获取到的信息 ，需要调用方释放
 */
char* egsSummaryRefldGetById(int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    char *refId = NULL;
    columnValue_t *columnValueList = NULL;
    int32_t i = 0;
        
    status = sDbGetRow(sDbPtr, EGS_TABLE_NAME_STR, id, &column, &columnValueList);
    if (OK != status || NULL == columnValueList)
    {
        if (columnValueList)
        {
            uFree(columnValueList);
        }
        logError(egsSummaryLogName, "sDbGetRow error.");
        return NULL;
    }
    
    for (i = 0; i < column; i++)
    {
        if (0 == strcasecmp(EGS_ITEM_PERSON_REF_ID, columnValueList[i].columnName))
        {
            refId = uStrGetCopy(columnValueList[i].columnValue);
            break;
        }
    }

    uFree(columnValueList);
    columnValueList = NULL;
    return refId;
}


sDbResult_t *egsSummaryInfoSearch(int32_t limitNums, int32_t offset)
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
        logInfo(egsSummaryLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    if (!sDbPtr)
    {
        egsSearchResultFree(searchResult);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsSummaryLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }

    if (0 == searchResult->row)
    {
        logInfo(egsSummaryLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }
    return searchResult;
    
}

int32_t egsSummaryGetIDByRefId(char *refId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;
    int32_t id = 0;

    if(NULL == sDbPtr)
    {
        logError(egsSummaryLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL==refId || strlen(refId)==0)
    {
        logWarn(egsSummaryLogName, "%s: param error.", __FUNCTION__);
        return id;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    searchInfo.limitNums = 1;
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsSummaryLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return id;
    }

    if (1 != searchResult.row)
    {
        logInfo(egsSummaryLogName, "%s: result error column %d row %d.", 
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
 * @brief 根据ID获取信息
 * @param id
 * @param info 保存获取到的信息
 * @return OK/ERROR
 */
imTableExecResult_e egsSummaryInfoGetById(int32_t id, egsSummaryInfo_t *info)
{
    status_t status = ERROR;
    int32_t column = 0;
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    int32_t i = 0;
    
    if (NULL == info)
    {
        logError(egsSummaryLogName, "param error.");
        return IM_TABLE_INVALID_INFO;
    }

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d", id);
    
    memset(&searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status || EGS_SUMMARY_COLUMN_NUM != searchResult.column)
    {
        logError(egsSummaryLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    if (0 == searchResult.row)
    {
        logInfo(egsSummaryLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    egsSummaryGetListToInfo(searchResult, info);
    sDbFreeResult(sDbPtr, &searchResult);
    
    return IM_TABLE_SUCCESS;
}



/**
 * @brief 根据refId获取整表信息
 * @param refId
 * @param cardInfo 保存获取到的整表信息，可以为NULL
 * @return 如果获取成功，返回数据库索引，否则返回错误原因
 */
imTableExecResult_e egsSummaryInfoGetByRefId(char *refId, egsSummaryInfo_t *info, int32_t exceptId)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    subSearchInfo_t *subSearchInfo= NULL;
    status_t status = ERROR;
    
    if (NULL==refId)
    {
        logError(egsSummaryLogName, "%s: param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }
    
    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_REF_ID);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", refId);
    if (exceptId != -1)
    {
        subSearchInfo = (subSearchInfo_t *)uMalloc(sizeof(subSearchInfo_t));
        if (NULL == subSearchInfo)
        {
            vSotDebug(egsSummaryLogName, "subSearchInfo uMalloc error.");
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
        logError(egsSummaryLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    if (0 == searchResult.row)
    {
        logInfo(egsSummaryLogName, "%s: get num=0\n", __FUNCTION__);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_NO_EXISTING;
    }

    if (NULL == info)
    {
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_SUCCESS;
    }

    egsSummaryGetListToInfo(searchResult, info);
    
    sDbFreeResult(sDbPtr, &searchResult);

    return IM_TABLE_SUCCESS;
}

/**
 * @brief 根据数据库索引更新整表信息
 * @param info 要更新的整表信息
 * @param id
 * @return 返回更新结果
 */
imTableExecResult_e egsSummaryInfoSetById(egsSummaryInfo_t *info, int32_t id)
{
    status_t status = ERROR;
    int32_t column = 0;
    imTableExecResult_e ret = IM_TABLE_SUCCESS;
    columnValue_t *columnValueList = NULL;
    int i = 0;
    int32_t infoToListResult = OK;

    if (NULL == info)
    {
        logError(egsSummaryLogName, "%s param error.", __FUNCTION__);
        return IM_TABLE_INVALID_INFO;
    }

    uStrToLower(info->cardId); //统一转小写存储，方便大写的卡号做数据迁移
    ret = egsSummaryInfoIsNotExist(info, id);
    if (ret != IM_TABLE_SUCCESS)
    {
        return ret;
    }

    if (info->faceId != EGS_INVALID_FACE_ID && strlen(info->refId) == 0) //同add逻辑一致，修改一条用户的人脸信息时，同时更新refId，避免http上报faceId为空
    {
        snprintf(info->refId, sizeof(info->refId), "%llu", info->faceId);
    }

    column = EGS_SUMMARY_COLUMN_NUM-1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsSummaryLogName, "%s uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    infoToListResult = egsSummaryGetInfoToList(columnValueList, info);
    if(infoToListResult == ERROR)
    {
        ret = IM_TABLE_INVALID_INFO;
        logError(egsSummaryLogName, "%s add to device failed id=[%d].", __FUNCTION__, ret);
        uFree(columnValueList);
        return ret;
    }
    
    sDbBeginTransaction(sDbPtr);
    status = sDbSetRow(sDbPtr, EGS_TABLE_NAME_STR, id, column, columnValueList);
    uFree(columnValueList);
    sDbEndTransaction(sDbPtr);
    
    if (OK != status)
    {
        logError(egsSummaryLogName, "%s error.", __FUNCTION__);

        return IM_TABLE_ERROR;
    }

    logDebug(egsSummaryLogName, "[%s] egsSummaryInfo add success id=[%d] "
                                "name = [%s] status = [%d] times = [%d] "
                                "relay = [%d] profile = [%s] issuingTime = [%d] "
                                "source = [%d] refId = [ %s ] ownerId = [ %s ] "
                                "cardType = [ %d ] cardId = [ %s ] pwdType = [ %d ]"
                                "number = [ %s ] secNumber = [ %s ] pwd = [ %s ]"
                                "location = [ %s ] faceId = [ %llu ] picturePath = [ %s ]"
                                "featurePath = [ %s ], qrNumber = [ %s ], bluetoothUsrID = [ %s ]"
                                "floor = [ %s ]",
                            __FUNCTION__,id,
                                info->name,info->status,info->times,
                                info->relay,info->profile,info->issuingTime,
                                info->source, info->refId, info->ownerId, 
                                info->cardType, info->cardId, info->pwdType,
                                info->number, info->secNumber, info->pwd,
                                info->location, info->faceId, info->picturePath,
                                info->featurePath, info->qrNumber, info->bluetoothUsrId,info->floorAccess);

    return IM_TABLE_SUCCESS;    
}

/**
 *@brief 获取数据库中第rowIndex行的数据，0 <= rowIndex < maxNum。
 *@param rowIndex 指定第几行
 *@param info 存储获取的信息
 *@return OK/ERROR
 */
imTableExecResult_e egsSummaryInfoGetByIndex(int32_t rowIndex, egsSummaryInfo_t *info)
{
    searchInfo_t searchInfo;
    sDbResult_t searchResult;
    status_t status = ERROR;
    int32_t column = 0;
    int32_t i = 0;

    if (NULL == info || rowIndex < 0)
    {
        logWarn(egsSummaryLogName, "%s: param error.", __FUNCTION__);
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
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, &searchResult);
    if (OK != status)
    {
        logInfo(egsSummaryLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult.erroMsg?searchResult.erroMsg:"param invalid");
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }

    if (EGS_SUMMARY_COLUMN_NUM != searchResult.column || 1 != searchResult.row)
    {
        logInfo(egsSummaryLogName, "%s: result error column %d row %d.", 
            __FUNCTION__, searchResult.column, searchResult.row);
        sDbFreeResult(sDbPtr, &searchResult);
        return IM_TABLE_ERROR;
    }
    
    egsSummaryGetListToInfo(searchResult, info);
    
    sDbFreeResult(sDbPtr, &searchResult);
    
    return IM_TABLE_SUCCESS;
    
}

/**
 * @brief 删除egsSummer表中的特定信息
 * @param info 删除的条件
 * @return  处理结果
 */
imTableExecResult_e egsSummaryInfoDelWithConditions(deleteCondition_t info)
{
    int ret = 0;

    if(NULL == sDbPtr)
    {
        logError(egsSummaryLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    ret = sDbDeleteWithConditions(sDbPtr, EGS_TABLE_NAME_STR ,&info);

    return ret;
}

/**
 * @brief 添加整表信息
 * @param info 要添加的整表信息
 * @return 添加成功返回卡的数据库索引，添加失败返回错误原因
 */
imTableExecResult_e egsSummaryInfoAdd(egsSummaryInfo_t *info)
{
    int32_t ret = -1;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;
    int32_t maxNums = 0;
    int32_t curNums = 0;
    struct timeval second;
    int32_t facePictureDisplayMode = 0;
    int32_t infoToListResult = OK;

    if(NULL == sDbPtr)
    {
        logError(egsSummaryLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL == info)
    {
        logError(egsSummaryLogName, "egsSummaryInfoAdd: param error.");
        return IM_TABLE_INVALID_INFO;
    }

    if (info->issuingTime == 0)
    {
        info->issuingTime = time(NULL);
    }

    maxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SUMMARY_NUMS);
    curNums = egsSummaryListTotalGet();
    if (curNums >= maxNums)
    {
        logInfo(egsSummaryLogName, "%s: summary list full, total=[%d].\n", __FUNCTION__, curNums);
        return IM_TABLE_FULL;
    }

    uStrToLower(info->cardId); //统一转小写存储，方便大写的卡号做数据迁移
    ret = egsSummaryInfoIsNotExist(info, -1);
    if (ret != IM_TABLE_SUCCESS)
    {
        return ret;
    }

    column = EGS_SUMMARY_COLUMN_NUM - 1;
    columnValueList = (columnValue_t *)uMalloc(column * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsSummaryLogName, "egsSummaryInfoAdd: columnValueList uMalloc error.");
        return IM_TABLE_ERROR;
    }

    if (strlen(info->picturePath) > 0)
    {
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
            snprintf(info->refId, sizeof(info->refId), "%llu", info->faceId);
        }

        if (egsFaceAdd(info->faceId, info->picturePath) == OK)
        {
            sprintf(info->featurePath ,"%s/%llu", EGS_FEATURE_PATH, info->faceId);
            logDebug(egsSummaryLogName, "%s add to device success. feature=[%s]", __FUNCTION__, info->featurePath);
        }
        else
        {
            ret = IM_TABLE_INVALID_FACE;
            logError(egsSummaryLogName, "%s add to device failed id=[%d].", __FUNCTION__, ret);
            uFree(columnValueList);
            columnValueList = NULL;
            return ret;
        }    
    }

    facePictureDisplayMode = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_FACE_SETTING, CONFIG_VSOT_FACE_PICTURE_DISPLAY_MODE);
    if (FACE_PICTURE_NOT_DISPLAY == facePictureDisplayMode)//不显示人像图片
    {
        remove(info->picturePath);
        memset(info->picturePath, 0, sizeof(info->picturePath));
    }

    infoToListResult = egsSummaryGetInfoToList(columnValueList, info);
    if(infoToListResult == ERROR)
    {
        ret = IM_TABLE_INVALID_INFO;
        logError(egsSummaryLogName, "%s add to device failed id=[%d].", __FUNCTION__, ret);
        uFree(columnValueList);
        columnValueList = NULL;
        return ret;
    }

    sDbBeginTransaction(sDbPtr);
    ret = sDbAddRow(sDbPtr, EGS_TABLE_NAME_STR, column, columnValueList);
    if (ret < 0)
    {
        uFree(columnValueList);
        columnValueList = NULL;
        sDbEndTransaction(sDbPtr);
        logError(egsSummaryLogName, "egsSummaryInfoAdd error.");
        return IM_TABLE_ERROR;
    }
    info->id = ret;
    sDbEndTransaction(sDbPtr);
    uFree(columnValueList);
    columnValueList = NULL;

    logInfo(egsSummaryLogName, "[%s] egsSummaryInfo add success id=[%d] "
                                "name = [%s] status = [%d] times = [%d] "
                                "relay = [%d] profile = [%s] issuingTime = [%d] "
                                "source = [%d] refId = [ %s ] ownerId = [ %s ] "
                                "cardType = [ %d ] cardId = [ %s ] pwdType = [ %d ]"
                                "number = [ %s ] secNumber = [ %s ] pwd = [ %s ]"
                                "location = [ %s ] faceId = [ %llu ] picturePath = [ %s ]"
                                "featurePath = [ %s ], qrNumber = [ %s ] bluetoothUsrId = [ %s ]"
                                "floor = [ %s ]",
                            __FUNCTION__,ret,
                                info->name,info->status,info->times,
                                info->relay,info->profile,info->issuingTime,
                                info->source, info->refId, info->ownerId, 
                                info->cardType, info->cardId, info->pwdType,
                                info->number, info->secNumber, info->pwd,
                                info->location, info->faceId, info->picturePath,
                                info->featurePath, info->qrNumber, info->bluetoothUsrId, info->floorAccess);
    
    return IM_TABLE_SUCCESS;
    
}

/**
 * @brief 删除所有的卡信息
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsSummaryInfoDelAll()
{
    status_t status = ERROR;

    if (sysInfoGetFaceSupport())
    {
        egsFacePicRemove(-1);
    }
    
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, EGS_TABLE_NAME_STR);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsSummaryLogName, "egsSummaryInfoDelAll error.");
        return IM_TABLE_ERROR;
    }
    
    sDbEndTransaction(sDbPtr);
    logInfo(egsSummaryLogName, "[%s] OK.",__FUNCTION__);
    return IM_TABLE_SUCCESS;
}



imTableExecResult_e egsSummaryInfoDelAllFilterServer()
{
    searchInfo_t searchInfo = {0};
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    int32_t i = 0;
    int32_t id = 0;
    int32_t total = egsSummaryListTotalGet();

    if(0 == total)
    {
        return IM_TABLE_SUCCESS;
    }

    searchInfo.type = TYPE_LESS;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ID);
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_SOURCE);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%d",EGS_SOURCE_MANUAL_HTTPAPI);

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsSummaryLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsSummaryLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return IM_TABLE_ERROR;
    }

    logDebug(egsSummaryLogName, "[%s][%d]total = %d row = %d",__FUNCTION__,__LINE__,total,searchResult->row);

    if(total == searchResult->row)
    {
        egsSummaryInfoDelAll();
    }
    else if(0 != searchResult->row)
    {
        for (i = 1; i <= searchResult->row; i++)
        {
            if (searchResult->result[i] && strlen(searchResult->result[i]) > 0)
            {
                id = atoi(searchResult->result[i]);
                egsSummaryInfoDelById(id);
            }
        }
    }
    else
    {
        //do nothing
    }

    egsSearchResultFree(searchResult);

    return IM_TABLE_SUCCESS;
    
}

/**
 * @brief 删除指定的卡信息
 * @param id
 * @return 返回执行结果
 */
imTableExecResult_e egsSummaryInfoDelById(int32_t id)
{
    status_t status = ERROR;
    egsSummaryInfo_t info = {0};

    if(NULL == sDbPtr)
    {
        logError(egsSummaryLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    egsSummaryInfoGetById(id, &info);
    if (info.faceId > 0)
    {
        egsFaceDel(info.faceId);
        if (strlen(info.picturePath) > 0)
        {
            remove(info.picturePath);
        }
        if (strlen(info.featurePath) > 0)
        {
            remove(info.featurePath);
        }
    }
    sDbBeginTransaction(sDbPtr);
    status = sDbDeleteRow(sDbPtr, EGS_TABLE_NAME_STR, id);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsSummaryLogName, "egsSummaryInfoDelById id=[%d]error.", id);
        return IM_TABLE_ERROR;
    }
    sDbEndTransaction(sDbPtr);
    logInfo(egsSummaryLogName, "[%s] id = %d",__FUNCTION__,id);
    return IM_TABLE_SUCCESS; 
}


imTableExecResult_e egsSummaryUpdateInsertInit(sqlite3_stmt **stmt)
{
    int32_t result = -1;
    char sqlStr[EGS_BUFFER_LEN_512_BYTES] = {0};

    if(NULL == sDbPtr)
    {
        logError(egsSummaryLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    snprintf(sqlStr,EGS_BUFFER_LEN_512_BYTES,"INSERT INTO %s(%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s) VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?);",
                                    EGS_TABLE_NAME_STR,EGS_ITEM_PERSON_NAME,EGS_ITEM_PERSON_STATUS,EGS_ITEM_PERSON_TIMES,
                                    EGS_ITEM_PERSON_RELAY,EGS_ITEM_PERSON_PROFILE,EGS_ITEM_PERSON_ISSUING,EGS_ITEM_PERSON_SOURCE,
                                    EGS_ITEM_PERSON_REF_ID,EGS_ITEM_PERSON_OWNER,EGS_ITEM_PERSON_CARD_TYPE,EGS_ITEM_PERSON_CARDID,
                                    EGS_ITEM_PERSON_PWD_TYPE,EGS_ITEM_PERSON_NUMBER,EGS_ITEM_PERSON_SEC_NUMBER,EGS_ITEM_PERSON_PWD,
                                    EGS_ITEM_PERSON_LOCATION,EGS_ITEM_PERSON_FACEID,EGS_ITEM_PERSON_PICTURE,EGS_ITEM_PERSON_FEATURE,
                                    EGS_ITEM_PERSON_QR_NUMBER,EGS_ITEM_PERSON_BLUETOOTH_USR_ID,EGS_ITEM_PERSON_FLOOR_ACCESS);
    result = sqlite3_prepare_v2(sDbPtr->db, sqlStr, strlen(sqlStr), stmt, NULL);
    if (SQLITE_OK != result)
    {
        sqlite3_finalize(*stmt);
        logError(egsSummaryLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }
    return IM_TABLE_SUCCESS;
}

imTableExecResult_e egsSummaryUpdateInsertProcess(sqlite3_stmt* stmt, egsSummaryInfo_t *info)
{
    int32_t res;
    imTableExecResult_e ret = IM_TABLE_ERROR;
    int32_t relay = -1;
    char picturePath[FILE_PATH_LEN_MAX];
    char featurePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    uint64_t faceId = 0;
    struct timeval second;
    int32_t facePictureDisplayMode = 0;

    if(NULL == stmt || NULL == info)
    {
        return ret;
    }

    relay = info->relay;
    if (RELAY_INVALID == relay || relay > RELAY_MAX || TRUE == egsRelayMaxErrorCheck(info->relay))
    {
        logWarn(egsSummaryLogName, "%s name = [%s] refid = [%s]relay is invalid!\n.", __FUNCTION__,info->name,info->refId);
        return ERROR;
    }

    if(sysInfoGetDoorNums() == 1 && info->relay == RELAY_ALL)
    {
        relay = RELAY_1;
        logWarn(egsSummaryLogName, "%s: Only 1 relay is supported,relay all maps to relay 1", __FUNCTION__);
    }

    gettimeofday(&second,NULL);

    if (strlen(info->picturePath) > 0)
    {
        snprintf(picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, info->picturePath);
        faceId = (uint64_t)(second.tv_sec) * 1000 + (int64_t)(second.tv_usec / 1000);
        if (egsFaceAdd(faceId,picturePath) == OK)
        {
            sprintf(featurePath,"%s/%llu", EGS_FEATURE_PATH, faceId);
            facePictureDisplayMode = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_FACE_SETTING, CONFIG_VSOT_FACE_PICTURE_DISPLAY_MODE);
            if (FACE_PICTURE_NOT_DISPLAY == facePictureDisplayMode)//不显示人像图片
            {
                remove(picturePath);
                memset(picturePath, 0, sizeof(picturePath));
            }
            logDebug(egsSummaryLogName, "%s add to device success. feature=[%s]", __FUNCTION__,featurePath);
        }
        else
        {
            remove(picturePath);
            logWarn(egsSummaryLogName, "%s: add file error=%d.", __FUNCTION__, IM_TABLE_INVALID_FACE);
            return ret;
        }
    }
    else if (strlen(info->featurePath) > 0)
    {
        if (-1 == access(EGS_FEATURE_PATH, F_OK))
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "mkdir -p %s", EGS_FEATURE_PATH);
            osaSystem(cmd);
        }
        if (-1 == access(EGS_FEATURE_ORIGN_PATH, F_OK))
        {
            memset(cmd, 0, sizeof(cmd));
            sprintf(cmd, "mkdir -p %s", EGS_FEATURE_ORIGN_PATH);
            osaSystem(cmd);
        }

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mv %s/%s %s", EGS_PICTURE_FEATURE_EXPORT_PATH, info->featurePath, EGS_FEATURE_PATH);
        osaSystem(cmd);

        memset(featurePath, 0, sizeof(featurePath));
        faceId = (uint64_t)(second.tv_sec) * 1000 + (int64_t)(second.tv_usec / 1000);
        snprintf(featurePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_FEATURE_PATH, info->featurePath);
        if (egsFaceFeatureLoad(faceId, featurePath) == OK)
        {
            logDebug(egsSummaryLogName, "%s add to device success. feature=[%s]", __FUNCTION__,featurePath);
        }
        else
        {
            remove(featurePath);
            logWarn(egsSummaryLogName, "%s: add failed error=%d.", __FUNCTION__, IM_TABLE_INVALID_FACE);
            return ret;
        }
    }

    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_NAME_DB_NUM, info->name, strlen(info->name), NULL);
    sqlite3_bind_int(stmt, EGS_ITEM_PERSON_STATUS_DB_NUM, info->status);
    sqlite3_bind_int(stmt, EGS_ITEM_PERSON_TIMES_DB_NUM, info->times);
    sqlite3_bind_int(stmt, EGS_ITEM_PERSON_RELAY_DB_NUM, relay);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_PROFILE_DB_NUM,info->profile, strlen(info->profile), NULL);
    sqlite3_bind_int(stmt, EGS_ITEM_PERSON_ISSUING_DB_NUM, time(NULL));/*sql语句的第3个问号*/
    sqlite3_bind_int(stmt, EGS_ITEM_PERSON_SOURCE_DB_NUM, info->source);
    

    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_REF_ID_DB_NUM, info->refId, strlen(info->refId), NULL);

    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_OWNER_DB_NUM, info->ownerId, strlen(info->ownerId), NULL);

    //sqlite3_bind_text(stmt, EGS_ITEM_PERSON_OWNER_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_OWNER]], strlen(itemArray[itemPos[EGS_ITEM_POS_OWNER]]), NULL);
    sqlite3_bind_int(stmt, EGS_ITEM_PERSON_CARD_TYPE_DB_NUM, info->cardType);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_CARDID_DB_NUM,info->cardId, strlen(info->cardId), NULL);
    sqlite3_bind_int(stmt, EGS_ITEM_PERSON_PWD_TYPE_DB_NUM, info->pwdType);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_NUMBER_DB_NUM, info->number, strlen(info->number), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_SEC_NUMBER_DB_NUM, info->secNumber, strlen(info->secNumber), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_PWD_DB_NUM, info->pwd, strlen(info->pwd), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_LOCATION_DB_NUM, info->location, strlen(info->location), NULL);

    sqlite3_bind_int64(stmt, EGS_ITEM_PERSON_FACEID_DB_NUM, faceId);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_PICTURE_DB_NUM, picturePath, strlen(picturePath), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_FEATURE_DB_NUM, featurePath, strlen(featurePath), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_QR_NUMBER_DB_NUM, info->qrNumber, strlen(info->qrNumber), NULL);

    //sqlite3_bind_text(stmt, EGS_ITEM_PERSON_QR_NUMBER_DB_NUM, itemArray[itemPos[EGS_ITEM_POS_QRNUMBER]], strlen(itemArray[itemPos[EGS_ITEM_POS_QRNUMBER]]), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_BLUETOOTH_USR_ID_DB_NUM, info->bluetoothUsrId, strlen(info->bluetoothUsrId), NULL);
    sqlite3_bind_text(stmt, EGS_ITEM_PERSON_FLOORS_DB_NUM, info->floorAccess, strlen(info->floorAccess), NULL);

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

    logDebug(egsSummaryLogName, "%s add res = [%d]", __FUNCTION__, res);
    return ret;
}
imTableExecResult_e egsSummaryUpdateInsertDestroy(sqlite3_stmt* stmt)
{
    if(stmt != NULL)
    {
        sqlite3_finalize(stmt);
        stmt = NULL;
        return IM_TABLE_SUCCESS;
    }
    logError(egsSummaryLogName, "%s: sqlite3 finalize error.", __FUNCTION__);
    return IM_TABLE_ERROR;
}

int egsSummaryHttpExport(int32_t socket, const char *clientIp, char *query)
{
    char timeStr[80] = {0};
    char pwdType[40] = {0};
    char cardType[40] = {0};
    char mode[40] = {0};
    int32_t total=0,i=0,j=0,offset=0;
    sDbResult_t *searchResult = NULL;
    char picture[FILE_NAME_LEN_MAX];
    char *str = NULL;
    char cmdStr[FILE_NAME_LEN_MAX] = {0};
    status_t status = ERROR;
    sDbResult_t *searchResultForFields = NULL;
    bool_t facePicExport = FALSE;
    uint16_t index = 0;

    logDebug(egsSummaryLogName, "%s.", __FUNCTION__);
    if (NULL == query)
    {
        logError(egsSummaryLogName, "%s: param error.", __FUNCTION__);
        return -1;
    }

    if (egsFaceNumGet() > 0)
    {
        egsSummaryHttpExportByTar(socket, clientIp, query);
    }
    else
    {
        egsSummaryHttpExportByCsv(socket, clientIp, query);
    }
    
    return 0;
}

int32_t egsSummaryHttpSelectExport(int32_t socket, const char *clientIp, char *query,char *selectItem)
{
    FILE *file = NULL;
    int32_t i=0,Len=0,size,num;
    egsSummaryInfo_t info;
    imTableExecResult_e res = 0;
    char extraHeaderInfo[1024] = {0};
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    char selectList[EGS_HTTP_EXPORT_FACELIST_NUM_MAX][8];
    char timeStr[80];
    char picture[FILE_NAME_LEN_MAX];
    char feature[FILE_NAME_LEN_MAX];
    char tarPath[FILE_NAME_LEN_MAX];
    char *str = NULL;
    char pwdType[40] = {0};
    char cardType[40] = {0};
    char temp[FILE_NAME_LEN_MAX]={0};
    bool_t featureExportPathExist = false;

    logDebug(egsSummaryLogName, "%s selectItem = [%s].", __FUNCTION__,selectItem);
    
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
        osaSystem(cmd);
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mkdir %s",tarPath);
        osaSystem(cmd);
    }
    else
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mkdir %s",tarPath);
        osaSystem(cmd);
    }
    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/personList.csv", tarPath);

    file = fopen(filePath, "w+");
    if (file == NULL)
    {
        logError(egsSummaryLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
        return OK;
    }

    Len = sprintf(extraHeaderInfo, "%c%c%cName,Status,Times,Relay,Period,Owner,Card Type,Card Number,Password Type,Number,Call ForWard,Password,Location,Floors,Picture,Feature,Source,Issuing Time\n",0xEF,0xBB,0xBF);
    size = fwrite(extraHeaderInfo, 1, Len, file);
    if (size != Len)
    {
        logError(egsSummaryLogName, "%s: write file error.", __FUNCTION__);
        fclose(file);
        remove(filePath);
        return OK;
    }

    snprintf(temp, FILE_NAME_LEN_MAX, "%s/feature",tarPath);
    while (num > i)
    {
        memset(&info, 0, sizeof(egsSummaryInfo_t));
        memset(cardType, 0, sizeof(cardType));
        memset(pwdType, 0, sizeof(pwdType));

        res = egsSummaryInfoGetById(atoi(selectList[i]), &info);
        if (IM_TABLE_SUCCESS == res)
        {
            imTimetoStr(timeStr, info.issuingTime, sizeof(timeStr));
            memset(picture, 0, sizeof(picture));
            memset(feature, 0, sizeof(feature));

            str = uStrReverseChr(info.picturePath, '/');
            if (str)
            {
                uStrSafeCopy(picture, FILE_NAME_LEN_MAX, str+1);
            }
            str = uStrReverseChr(info.featurePath, '/');
            if (str)
            {
                uStrSafeCopy(feature, FILE_NAME_LEN_MAX, str+1);
            }
            if (0 != strlen(info.cardId))
            {
                uStrSafeCopy(cardType, sizeof(cardType), egsCardTypeStrGet(info.cardType));
            }

            if (0 != strlen(info.pwd))
            {
                uStrSafeCopy(pwdType, sizeof(pwdType), egsPwdTypeStrGet(info.pwdType));
            }
            {
                char floorCsv[256] = {0};
                egsSummaryCsvQuote(info.floorAccess, floorCsv, sizeof(floorCsv));
                Len = sprintf(extraHeaderInfo, "%s,%s,%d,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%d,%s\n",info.name, egsTableStatusStrGet(info.status),info.times,(info.relay)+1, info.profile,
                            info.ownerId, cardType, info.cardId, pwdType, info.number, info.secNumber, info.pwd, info.location, floorCsv, picture, feature, info.source, timeStr);
            }
            size = fwrite(extraHeaderInfo, 1, Len, file);
            if (size != Len)
            {
                logError(egsSummaryLogName, "%s: write file error.", __FUNCTION__);
                fclose(file);
                remove(filePath);
                return OK;
            }

            if (strlen(info.picturePath) <= 0)
            {
                if (strlen(info.featurePath) > 0)
                {
                    if (false == featureExportPathExist)
                    {
                        memset(cmd, 0, sizeof(cmd));
                        sprintf(cmd, "mkdir -p %s", temp);
                        osaSystem(cmd);
                        featureExportPathExist = true;
                    }
                    memset(cmd, 0, sizeof(cmd));
                    sprintf(cmd, "cp %s %s", info.featurePath, temp);
                    osaSystem(cmd);
                }
            }
            else
            {
                memset(cmd, 0, sizeof(cmd));
                sprintf(cmd,"cp %s/%s %s",EGS_PICTURE_FACE_PATH,picture,tarPath);
                osaSystem(cmd);
            }

            i++;

        }
        else
        {
            logError(egsSummaryLogName, "%s: search error.", __FUNCTION__);
            break;
        }
        
    }
    fclose(file);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/personList.tar.gz", tarPath);

    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "tar -czf %s -C %s .", filePath, tarPath);
    osaSystem(cmd);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/personList.csv", tarPath);
    remove(filePath);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/personList.tar.gz", tarPath);

    file = fopen(filePath, "r");
    if (file == NULL)
    {
        logError(egsSummaryLogName, "%s: tar file open error.", __FUNCTION__);
        remove(filePath);
        return OK;
    }

    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=personList.tar.gz");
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
    osaSystem(cmd);

    mtHttpSendMsgBody(socket, "0", strlen("0"));

    return OK;
}
STATIC int32_t egsSummaryInfoToStr(char* data, int32_t index, egsSummaryInfo_t* info)
{
    int32_t len = 0;
    char timeStr[64] = {0};
    char picture1[FILE_NAME_LEN_MAX];
    char featurePath[FILE_NAME_LEN_MAX];
    char floorCsv[256] = {0};
    char cardType[32] = {'\0'};
    char pwdType[32] = {'\0'};
    char *str = NULL;

    if (NULL == data || NULL == info || index >= EGS_HTTP_SEND_SIZE)
    {
        return 0;
    }

    imTimetoStr(timeStr, info->issuingTime, sizeof(timeStr));

    memset(picture1, 0, sizeof(picture1));
    memset(featurePath, 0, sizeof(featurePath));
    str = uStrReverseChr(info->picturePath, '/');
    if (str)
    {
        uStrSafeCopy(picture1, FILE_NAME_LEN_MAX, str+1);
    }

    str = uStrReverseChr(info->featurePath, '/');
    if (str)
    {
        uStrSafeCopy(featurePath, FILE_NAME_LEN_MAX, str+1);
    }

    if (strlen(info->pwd) > 0)
    {
        uStrSafeCopy(pwdType, sizeof(pwdType), egsPwdTypeStrGet(info->pwdType));
    }
    if (strlen(info->cardId) > 0)
    {
        uStrSafeCopy(cardType, sizeof(cardType), egsCardTypeStrGet(info->cardType));
    }
    egsSummaryCsvQuote(info->floorAccess, floorCsv, sizeof(floorCsv));
    len += sprintf(data + index, "%s,%s,%d,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%d,%s\n",info->name,egsTableStatusStrGet(info->status),info->times,
                    info->relay,info->profile,info->ownerId,cardType,info->cardId,pwdType,info->number,info->secNumber,info->pwd,
                    info->location,floorCsv,picture1,featurePath,info->source,timeStr);

    return len;
}
STATIC status_t egsSummaryHttpExportBySqlStr(const char* sql, uint32_t sqlLen, FILE *file)
{
    sqlite3_stmt* stmt = NULL;
    int32_t result = -1;
    char cmd[FILE_PATH_LEN_MAX];
    bool_t featureExportPathExist = false;

    if ((NULL == sql || 0 == strlen(sql)) ||(NULL == file || (NULL == sDbPtr->db)))
    {
        return ERROR;
    }

    sDbBeginTransaction(sDbPtr);

    result = sqlite3_prepare_v2(sDbPtr->db, sql, sqlLen, &stmt, NULL);

    if (SQLITE_OK != result)
    {
        sqlite3_finalize(stmt);
        logError(egsSummaryLogName, "%s: sqlite3 prepare error.", __FUNCTION__);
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
            logError(egsSummaryLogName, "%s: data malloc error.", __FUNCTION__);
            sDbEndTransaction(sDbPtr);
            return ERROR;
        }

        memset(data, 0, EGS_HTTP_SEND_SIZE);

        len = 0;

        while (SQLITE_ROW == sqlite3_step(stmt))
        {
            egsSummaryInfo_t info = {0};
            const char* msg = NULL;

            info.id = sqlite3_column_int(stmt, EGS_ITEM_PERSON_ID_DB_NUM);
            info.status = sqlite3_column_int(stmt, EGS_ITEM_PERSON_STATUS_DB_NUM);
            info.issuingTime = sqlite3_column_int(stmt, EGS_ITEM_PERSON_ISSUING_DB_NUM);
            info.times = sqlite3_column_int(stmt, EGS_ITEM_PERSON_TIMES_DB_NUM);
            info.relay = sqlite3_column_int(stmt, EGS_ITEM_PERSON_RELAY_DB_NUM)+1;
            info.cardType = sqlite3_column_int(stmt, EGS_ITEM_PERSON_CARD_TYPE_DB_NUM);
            info.pwdType = sqlite3_column_int(stmt, EGS_ITEM_PERSON_PWD_TYPE_DB_NUM);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_PROFILE_DB_NUM);
            snprintf(info.profile, sizeof(info.profile), "%s", msg);

            info.faceId = sqlite3_column_int64(stmt, EGS_ITEM_PERSON_FACEID_DB_NUM);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_PICTURE_DB_NUM);
            snprintf(info.picturePath, sizeof(info.picturePath), "%s", msg);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_FEATURE_DB_NUM);
            snprintf(info.featurePath, sizeof(info.featurePath), "%s", msg);

            if (strlen(info.picturePath) <= 0 && strlen(info.featurePath) > 0)
            {
                if (false == featureExportPathExist)
                {
                    memset(cmd, 0, sizeof(cmd));
                    sprintf(cmd, "mkdir -p %s", EGS_PICTURE_FEATURE_EXPORT_PATH);
                    osaSystem(cmd);
                    featureExportPathExist = true;
                }

                memset(cmd, 0, sizeof(cmd));
                sprintf(cmd, "cp %s %s", info.featurePath, EGS_PICTURE_FEATURE_EXPORT_PATH);
                osaSystem(cmd);
            }
            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_NAME_DB_NUM);
            snprintf(info.name, sizeof(info.name), "%s", msg);

            info.source = sqlite3_column_int64(stmt, EGS_ITEM_PERSON_SOURCE_DB_NUM);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_REF_ID_DB_NUM);
            snprintf(info.refId, sizeof(info.refId), "%s", msg);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_OWNER_DB_NUM);
            snprintf(info.ownerId, sizeof(info.ownerId), "%s", msg);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_CARDID_DB_NUM);
            snprintf(info.cardId, sizeof(info.cardId), "%s", msg);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_PWD_DB_NUM);
            snprintf(info.pwd, sizeof(info.pwd), "%s", msg);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_LOCATION_DB_NUM);
            snprintf(info.location, sizeof(info.location), "%s", msg);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_FLOORS_DB_NUM);
            snprintf(info.floorAccess, sizeof(info.floorAccess), "%s", msg ? msg : "");

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_NUMBER_DB_NUM);
            snprintf(info.number, sizeof(info.number), "%s", msg);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_SEC_NUMBER_DB_NUM);
            snprintf(info.secNumber, sizeof(info.secNumber), "%s", msg);

            msg = sqlite3_column_text(stmt, EGS_ITEM_PERSON_QR_NUMBER_DB_NUM);
            snprintf(info.qrNumber, sizeof(info.qrNumber), "%s", msg);

            len += egsSummaryInfoToStr(data, len, &info);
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

int egsSummaryHttpExportByTar(int32_t socket, const char *clientIp, char *query)
{
    FILE *file = NULL;
    char timeStr[80] = {0};
    char pwdType[40] = {0};
    char cardType[40] = {0};
    char mode[40] = {0};
    int32_t total=0,i=0,j=0,offset=0;
    sDbResult_t *searchResult = NULL;
    char *data = NULL;
    char picture[FILE_NAME_LEN_MAX];
    char *str = NULL;
    char filePath[FILE_PATH_LEN_MAX];
    int32_t len = 0,size = 0;
    char sql[EGS_BUFFER_LEN_128_BYTES] = {0};
    char cmd[FILE_PATH_LEN_MAX];
    char extraHeaderInfo[1024] = {0};
    bool_t featureExportPathExist = false;

    logDebug(egsSummaryLogName, "%s.", __FUNCTION__);


    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/personList.csv", EGS_PICTURE_FACE_PATH);

    file = fopen(filePath, "w+");
    if (file == NULL)
    {
        logError(egsSummaryLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
        return 0;
    }

    len = sprintf(extraHeaderInfo, "%c%c%cName,Status,Times,Relay,Period,Owner,Card Type,Card Number,Password Type,Number,Call ForWard,Password,Location,Floors,Picture,Feature,Source,Issuing Time\n",0xEF,0xBB,0xBF);
    size = fwrite(extraHeaderInfo, 1, len, file);
    if (size != len)
    {
        logError(egsSummaryLogName, "%s: write file error.", __FUNCTION__);
        fclose(file);
        remove(filePath);
        return 0;
    }   

    snprintf(sql, sizeof(sql), "SELECT * FROM %s ORDER BY %s DESC; ", EGS_TABLE_NAME_STR, EGS_ITEM_PERSON_ISSUING);
    
    if(OK != egsSummaryHttpExportBySqlStr(sql, strlen(sql), file))
    {
        logError(egsSummaryLogName, "%s: search error.", __FUNCTION__);
    }

    fclose(file);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/personList.tar", EGS_PICTURE_FACE_PATH);
 
    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "tar -cf %s -C %s .", filePath, EGS_PICTURE_FACE_PATH);
    osaSystem(cmd);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/personList.csv", EGS_PICTURE_FACE_PATH);
    remove(filePath);

    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/personList.tar", EGS_PICTURE_FACE_PATH);
    
    file = fopen(filePath, "r");
    if (file == NULL)
    {
        logError(egsSummaryLogName, "%s: tar file open error.", __FUNCTION__);
        remove(filePath);
        return 0;
    }

    memset(extraHeaderInfo, 0, sizeof(extraHeaderInfo));
    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=personList.tar");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);
    
    len = fread(extraHeaderInfo, 1, 512, file);
    while (len > 0)
    {
        mtHttpSendMsgBody(socket, extraHeaderInfo, len);
        len = fread(extraHeaderInfo, 1, 512, file);
    }

    fclose(file);
    remove(filePath);

    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "rm -rf %s", EGS_PICTURE_FEATURE_EXPORT_PATH);
    osaSystem(cmd);
    mtHttpSendMsgBody(socket, "0", strlen("0"));

    return 0;
}
int egsSummaryHttpExportByCsv(int32_t socket, const char *clientIp, char *query)
{
    char timeStr[80] = {0};
    char pwdType[40] = {0};
    char cardType[40] = {0};
    char mode[40] = {0};
    int32_t total=0,i=0,j=0,offset=0;
    sDbResult_t *searchResult = NULL;
    char *data = NULL;
    char picture[FILE_NAME_LEN_MAX];
    char feature[FILE_NAME_LEN_MAX];
    char *str = NULL;

    logDebug(egsSummaryLogName, "%s.", __FUNCTION__);
    if (NULL == query)
    {
        logError(egsSummaryLogName, "%s: param error.", __FUNCTION__);
        return -1;
    }

    // if (strstr(query, "csv") == NULL)
    // {
    //     logError(egsSummaryLogName, "%s: expanded name error.", __FUNCTION__);
    //     return -1;
    // }

    data = uMalloc(128*1024);
    if (NULL == data)
    {
        logError(egsSummaryLogName, "%s: data malloc error.", __FUNCTION__);
        return -1;
    }


    sprintf(data, "Content-Disposition: attachment; filename=personList.csv");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, data);

    offset = sprintf(data, "%c%c%cName,Status,Times,Relay,Period,Owner,Card Type,Card Number,Password Type,Number,Call ForWard,Password,Location,Floors,Picture,Feature,Source,Issuing Time\n",0xEF,0xBB,0xBF);
    mtHttpSendMsgBody(socket, data, offset);
    total = egsSummaryListTotalGet();
    while(i < total)
    {
        offset = 0;
        searchResult = egsSummaryInfoSearch(100, i);

        if (searchResult)
        {
            if (searchResult->row <= 0)
            {
                logError(egsSummaryLogName, "%s: search row failed.", __FUNCTION__);
                egsSearchResultFree(searchResult);
                break;
            }
            
            for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {
                memset(cardType, 0, sizeof(cardType));
                memset(pwdType, 0, sizeof(pwdType));
                memset(mode, 0, sizeof(mode));
                memset(timeStr, 0, sizeof(timeStr));
                memset(picture, 0, sizeof(picture));
                memset(feature, 0, sizeof(feature));

                str = uStrReverseChr(searchResult->result[j+18], '/');
                if (str)
                {
                    uStrSafeCopy(picture, FILE_NAME_LEN_MAX, str+1);
                }
                
                str = uStrReverseChr(searchResult->result[j+19], '/');
                if (str)
                {
                    uStrSafeCopy(feature, FILE_NAME_LEN_MAX, str+1);
                }

                if (0 != strlen(searchResult->result[j+10]))
                {
                    uStrSafeCopy(cardType, sizeof(cardType), egsCardTypeStrGet(atoi(searchResult->result[j+10])));
                }

                if (0 != strlen(searchResult->result[j+12]))
                {
                    uStrSafeCopy(pwdType, sizeof(pwdType), egsPwdTypeStrGet(atoi(searchResult->result[j+12])));
                }
                uStrSafeCopy(mode, sizeof(mode), egsTableStatusStrGet(atoi(searchResult->result[j+2])));
                imTimetoStr(timeStr, atoi(searchResult->result[j+6]), sizeof(timeStr));
                {
                    char floorCsv[256] = {0};
                    egsSummaryCsvQuote(searchResult->result[j+22], floorCsv, sizeof(floorCsv));
                    offset += sprintf(data+offset, "%s,%s,%d,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",searchResult->result[j+1], mode, atoi(searchResult->result[j+3]), atoi(searchResult->result[j+4])+1, 
                    searchResult->result[j+5], searchResult->result[j+9],cardType ,searchResult->result[j+11], pwdType,searchResult->result[j+13], searchResult->result[j+14],searchResult->result[j+15],
                    searchResult->result[j+16], floorCsv, picture,feature, searchResult->result[j+7], timeStr);
                }
            }
            i+=searchResult->row;
            egsSearchResultFree(searchResult);
            mtHttpSendMsgBody(socket, data, offset);
        }
        else
        {
            logError(egsSummaryLogName, "%s: search error.", __FUNCTION__);
            break;
        }
    }
    
    uFree(data);
    mtHttpSendMsgBody(socket, "0", strlen("0"));

    return 0;
}
status_t egsSummaryUploadByUrl(char *url, char *user, char *password)
{
    int32_t fd,writeLen,ret=OK;
    char timeStr[80] = {0};
    char pwdType[40] = {0};
    char cardType[40] = {0};
    char mode[40] = {0};
    int32_t total=0,i=0,j=0,offset=0;
    sDbResult_t *searchResult = NULL;
    char *data = NULL;

    logInfo(egsSummaryLogName, "%s.", __FUNCTION__);
    if (NULL == url)
    {
        logError(egsSummaryLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    fd = curlClientWriteOpen(url, 10, user, password, NULL, NULL, NULL, NULL);
    if (fd < 0)
    {
        logError(egsSummaryLogName, "%s: open failed.", __FUNCTION__);
        return ERROR;
    }
    
    data = uMalloc(128*1024);
    if (NULL == data)
    {
        logError(egsSummaryLogName, "%s: data malloc error.", __FUNCTION__);
        close(fd);
        return ERROR;
    }
    signal(SIGPIPE, SIG_IGN);
    offset = sprintf(data, "%c%c%cName,Status,Times,Relay,Period,Owner,Card Type,Card Number,Password Type,Number,Call ForWard,Password,Location,Picture,Source,Issuing Time\n",0xEF,0xBB,0xBF);
    writeLen = uSocketSafeWriteData(fd, data, offset);
    if (writeLen != offset)
    {
        logError(egsSummaryLogName, "%s: head write %d error.", __FUNCTION__, writeLen);
        uFree(data);
        close(fd);
        return ERROR;
    }
    total = egsSummaryListTotalGet();
    logDebug(egsSummaryLogName, "%s: total=%d.", __FUNCTION__, total);
    while(i < total)
    {
        offset = 0;
        searchResult = egsSummaryInfoSearch(100, i);
        if (searchResult)
        {
            if (searchResult->row <= 0)
            {
                logError(egsSummaryLogName, "%s: search row failed.", __FUNCTION__);
                egsSearchResultFree(searchResult);
                ret = ERROR;
                break;
            }
            
             for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
            {
                memset(cardType, 0, sizeof(cardType));
                memset(pwdType, 0, sizeof(pwdType));
                memset(mode, 0, sizeof(mode));
                memset(timeStr, 0, sizeof(timeStr));
                
                if (0 != strlen(searchResult->result[j+10]))
                {
                    uStrSafeCopy(cardType, sizeof(cardType), egsCardTypeStrGet(atoi(searchResult->result[j+10])));
                }

                if (0 != strlen(searchResult->result[j+12]))
                {
                    uStrSafeCopy(pwdType, sizeof(pwdType), egsPwdTypeStrGet(atoi(searchResult->result[j+12])));
                }
                uStrSafeCopy(mode, sizeof(mode), egsTableStatusStrGet(atoi(searchResult->result[j+2])));
                imTimetoStr(timeStr, atoi(searchResult->result[j+6]), sizeof(timeStr));
                offset += sprintf(data+offset, "%s,%s,%d,%d,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n",searchResult->result[j+1], mode, atoi(searchResult->result[j+3]), atoi(searchResult->result[j+4])+1, 
                    searchResult->result[j+5], searchResult->result[j+9],cardType ,searchResult->result[j+11], pwdType,searchResult->result[j+13], searchResult->result[j+14],searchResult->result[j+15],
                    searchResult->result[j+16],searchResult->result[j+18],searchResult->result[i+7],timeStr);
            }
            i+=searchResult->row;
            egsSearchResultFree(searchResult);
            
            writeLen = uSocketSafeWriteData(fd, data, offset);
            if (writeLen != offset)
            {
                logError(egsSummaryLogName, "%s: head write %d error.", __FUNCTION__, writeLen);
                ret = ERROR;
                break;
            }
        }
        else
        {
            logError(egsSummaryLogName, "%s: search error.", __FUNCTION__);
            ret = ERROR;
            break;
        }
    }
    
    uFree(data);
    close(fd);
    logInfo(egsSummaryLogName, "%s: finish ret=%d.", __FUNCTION__, ret);
    return ret;
}

/**
 * @brief 根据网页提供的关键字搜索满足条件的人员信息
 * 
 * @param type 网页搜索类型
 * @param value 关键字
 * @param total 返回数据的总数
 * @param limitNums 获取条数
 * @param offset 偏移量
 * @return sDbResult_t* 
 */
sDbResult_t *egsPersonInfoQuery(char *type,char *value,int32_t *total,int32_t limitNums, int32_t offset)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    if(0 == strcmp(type, "personName"))
    {
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NAME);
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NAME);
    }
    else if (0 == strcmp(type, "pwdNum"))
    {
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NUMBER);
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NUMBER);
    }
    else if (0 == strcmp(type, "pwd"))
    {
        uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD);
        uStrSafeCopy(searchInfo.sortByColumn, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD);
    }
    else
    {
        logError(egsSummaryLogName, "%s: param error.", __FUNCTION__);
        return NULL;
    }
    searchInfo.type = TYPE_ANY_LIKE;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s",value);
    searchInfo.sort = SORT_ASC;

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsSummaryLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return NULL;
    }
    
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsSummaryLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }

    *total = searchResult->row;
    searchInfo.limitNums = limitNums;
    searchInfo.offset = offset;

    memset(searchResult, 0, sizeof(sDbResult_t));
    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logInfo(egsSummaryLogName, "%s: sDbSearch ..error '%s'.", __FUNCTION__, 
            searchResult->erroMsg?searchResult->erroMsg:"param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }
    logDebug(egsSummaryLogName, "%s: total = %d\n", __FUNCTION__,*total);
    if (0 == searchResult->row)
    {
        logInfo(egsSummaryLogName, "%s: get num=0\n", __FUNCTION__);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
    
}

void egsSummaryInfoInit()
{
    egsSummaryInfo_t personInfo;
    int32_t keyBoardEnable = 0;
    
    keyBoardEnable = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO,"",CONFIG_VSOT_SYSINFO_KEYBOARD_ENABLE);
    if(1 == keyBoardEnable)
    {
        memset(&personInfo, 0, sizeof(egsSummaryInfo_t));
        personInfo.pwdType = EGS_PWD_LOCAL;
        personInfo.status = EGS_TABLE_ENABLE;
        personInfo.issuingTime = time(NULL);
        personInfo.times = 0;
        personInfo.relay = RELAY_1;
        uStrSafeCopy(personInfo.refId, EGS_COMMENT_MAX_LEN, EGS_SUMMARY_REFID_DEFALUT_LOCAL);
        uStrSafeCopy(personInfo.pwd, EGS_LOCAL_PWD_MAX_LEN, "6789");
        egsSummaryInfoAdd(&personInfo);
    }
	
	memset(&personInfo, 0, sizeof(egsSummaryInfo_t));
    personInfo.pwdType = EGS_PWD_REMOTE;
    personInfo.status = EGS_TABLE_ENABLE;
    personInfo.issuingTime = time(NULL);
    personInfo.times = 0;
    personInfo.relay = RELAY_1;
    uStrSafeCopy(personInfo.refId, EGS_COMMENT_MAX_LEN, EGS_SUMMARY_REFID_DEFALUT_REMOTE);
    uStrSafeCopy(personInfo.pwd, EGS_LOCAL_PWD_MAX_LEN, "*");
    egsSummaryInfoAdd(&personInfo);

}

