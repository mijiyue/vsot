#include "egsConfig.h"
#include "egsMain.h"
#include "egsDbApi.h"
#include "egsApi.h"

#include "logApi.h"
#include "uString.h"
#include "coreKeyDefs.h"
#include "uMem.h"
#include "mtApi.h"
#include "uDigest.h"
#include "configItemDefine.h"
#include "curl.h"
#include "curl_md5.h"
#include "uSocket.h"
#include "vSotConfigItem.h"
#include "sqlite3.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <dirent.h>
#include <unistd.h>
#include <stdbool.h>

STATIC char *egsUpdateLogName = "egs.update";
extern const MD5_params Curl_DIGEST_MD5[1];

/* 升级包下载单次读写块大小：取 10KB 而非更大块，是为了在门禁升级重置后
 * 内存碎片化的场景下降低 uMalloc 失败概率（2MB 连续内存易失败，会直接
 * 导致人脸/人员信息拉取失败，见 T125997）。 */
#define EGS_UPDATE_RW_CHUNK_SIZE    (10 * 1024)

typedef enum
{
    EGS_UPDATE_LIST_NONE = 0,
    EGS_UPDATE_ONLY_CARD_LIST,
    EGS_UPDATE_ONLY_PWD_LIST,
    EGS_UPDATE_ONLY_FACE_LIST,
    EGS_UPDATE_CARD_AND_PWD_LIST,
    EGS_UPDATE_CARD_AND_FACE_LIST,
    EGS_UPDATE_FACE_AND_PWD_LIST,
    EGS_UPDATE_NEW_SUMMARY_LIST,

    EGS_UPDATE_LIST_MAX,
}egsUpdateListType_e;

STATIC int32_t egsGetLine(char *src, int32_t *srcOffset, char *dst, int32_t dstLen)
{
    char *str=NULL,*temp=NULL;
    int32_t copyLen=0,offset=0;
    
    if (!src || !dst)
    {
        logError(egsUpdateLogName, "%s param error !\n.", __FUNCTION__);
        return 0;
    }

    temp = src;
    
    while (*temp != '\0')
    {
        str = strchr(temp, '\n');
        if (str)
        {
            copyLen = (str-temp);
            offset += (copyLen+1);
            if (*(str-1) == '\r')
            {
                copyLen -= 1;
            }
        }
        else
        {
            str = strchr(temp, '\r');
            if (str)
            {
                copyLen = (str-temp);
                offset += (copyLen+1);
            }
            else
            {
                copyLen = strlen(temp);
                offset += copyLen;
            }
        }

        if (copyLen > 0)
        {
            uStrnSafeCopy(dst, dstLen, temp, copyLen);
            if (srcOffset)
            {
                *srcOffset = offset;
            }
            break;
        }
        else
        {
            temp = (src+offset);
        }
    }

    return copyLen;
}

/**
 * @brief 导入楼层字段时将分号恢复为英文逗号，保持数据库内存储格式一致
 * @param floorAccess 导入解析后的楼层字符串（原地修改）
 */
STATIC void egsFloorSeparatorRestore(char *floorAccess)
{
    if (!floorAccess)
    {
        return;
    }
    uStrReplaceKey(floorAccess, strlen(floorAccess) + 1, ";", ",");
}


/*
STATIC status_t moveItemArrayToCardInfo(char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos,egsCardInfo_t *info)
{
    if(NULL == itemArray || NULL == itemPos || NULL == info)
    {
        return ERROR;
    }
    if (itemPos[EGS_ITEM_POS_CARD_REF_ID])
    {
        uStrSafeCopy(info->refId, EGS_COMMENT_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_CARD_REF_ID]]);
    }
    uStrSafeCopy(info->name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_CARD_NAME]]);
    info->type = egsCardTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_CARD_TYPE]]);
    info->status = egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_CARD_STATUS]]);
    info->times = atoi(itemArray[itemPos[EGS_ITEM_POS_CARD_TIMES]]);
    info->relay = atoi(itemArray[itemPos[EGS_ITEM_POS_CARD_RELAY]])-1;
    if (RELAY_INVALID == info->relay || info->relay > RELAY_MAX)
    {
        logDebug(egsUpdateLogName, "%s card id %s relay is invalid, use default relay1!\n.", __FUNCTION__, info->cardId);
        info->relay = RELAY_1;
    }
    uStrSafeCopy(info->profile, EGS_PROFILE_ARRAY_LEN, itemArray[itemPos[EGS_ITEM_POS_CARD_PROFILE]]);
    uStrSafeCopy(info->cardId, EGS_CARD_NUMBER_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_CARD_CARDID]]);
    info->source = EGS_SOURCE_FILE_WEB;
    return OK;
}

STATIC mtUpdateResult_e cardUpdate(mtUpadateTaskContext_t *updateInfo)
{
    sqlite3_stmt* stmt = NULL;
    egsCardInfo_t cardInfo;
    int32_t itemPos[EGS_ITEM_POS_CARD_MAX];
    int32_t readLen = 0,totalLen=0;
    egsUpdateMode_e egsCardMode = EGS_UPDATE_MODE_ADD;
    int32_t num,i;
    int32_t offset=0,totalOff=0;
    imTableExecResult_e ret;
    int id,tableFull=0;
    int32_t egsCardMaxNums = 0;
    int32_t egsCardCurrentNums = 0;
    char *data=NULL,*temp=NULL;
    char localDigest[DIGEST_HEX_STR];
    char readBuf[1024];
    char itemArray[EGS_ITEM_POS_CARD_MAX][EGS_PROFILE_ARRAY_LEN];

    logInfo(egsUpdateLogName, "%s start !\n.", __FUNCTION__);
    if (NULL == updateInfo)
    {
        logError(egsUpdateLogName, "%s param error ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    totalLen = uSocketReadWithoutSize(updateInfo->fd, &data);
    if(totalLen <= 0)
    {
        logError(egsUpdateLogName, "%s read fail ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    logDebug(egsUpdateLogName, "%s: totalLen:%d !!!.", __FUNCTION__,totalLen);
    if (updateInfo->digest)
    {
        memset(localDigest, 0, DIGEST_HEX_STR);
        uDigestCalculateHex(data, totalLen, localDigest, sizeof(localDigest));
        if (0 == memcmp(localDigest, updateInfo->digest, DIGEST_HEX_LENGTH))
        {
            logInfo(egsUpdateLogName, "%s Digest is same, not update!.", __FUNCTION__);
            uFree(data);
            return MT_UPDATE_RESULT_SAME_FILE;
        }
    }

    temp = data;
    readLen = egsGetLine(temp, &offset, readBuf, 1024);
    if (readLen <= 0)
    {
        logError(egsUpdateLogName, "%s head get failed !.", __FUNCTION__);
        uFree(data);
        return MT_UPDATE_RESULT_ERROR;
    }
    totalOff += offset;
    temp = data+totalOff;
    uStrBomCheckAndDelete(readBuf);
    memset(&itemArray, 0, EGS_ITEM_POS_CARD_MAX*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, itemArray, EGS_ITEM_POS_CARD_MAX, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, readBuf);
        uFree(data);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(itemPos, 0, EGS_ITEM_POS_CARD_MAX*sizeof(int));
    i = 0;
    while (i < num)
    {
        if (strcmp(itemArray[i], "Name") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_NAME] = i;
        }
        else if (strcmp(itemArray[i], "Type") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_TYPE] = i;
        }
        else if (strcmp(itemArray[i], "Mode") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_STATUS] = i;
        }
        else if (strcmp(itemArray[i], "Times") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_TIMES] = i;
        }
        else if (strcmp(itemArray[i], "Relay") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_RELAY] = i;
        }
        else if (strcmp(itemArray[i], "Period") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_PROFILE] = i;
        }
        else if (strcmp(itemArray[i], "Card Number") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_CARDID] = i;
        }
        else if (strcasecmp(itemArray[i], "ref_id") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_REF_ID] = i;
        }
        else if (strcasecmp(itemArray[i], "cmd") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_CMD] = i;
        }
        i++;
    }

    egsCardMode = configItemValueGetInteger(CONFIG_MODULE_MT, NULL, CONFIG_MT_CONTACT_UPDATE_MODE);
    if (egsCardMode == EGS_UPDATE_MODE_CLEAR)
    {
        egsCardInfoDelAll();
        logInfo(egsUpdateLogName, "%s: del all !.", __FUNCTION__);
    }
    sDbBeginTransaction(sDbPtr);
    ret = egsCardUpdateInsertInit(&stmt);
    if(IM_TABLE_SUCCESS != ret)
    {
        uFree(data);
        logError(egsUpdateLogName, "%s egsCardUpdateInsertInit fail.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    egsCardMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SUMMARY_NUMS);
    egsCardCurrentNums = egsSummaryListTotalGet();
    logDebug(egsUpdateLogName, "%s egsCardMaxNums = %d egsCardCurrentNums = %d.", __FUNCTION__,egsCardMaxNums,egsCardCurrentNums);
    while (totalOff <= totalLen)
    {
        readLen = egsGetLine(temp, &offset, readBuf, 1024);
        if (readLen <= 0)
        {
            logInfo(egsUpdateLogName, "%s: read finish !.", __FUNCTION__);
            break;
        }
        totalOff += offset;
        temp = data+totalOff;
        
        memset(&itemArray, 0, EGS_ITEM_POS_CARD_MAX*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_ITEM_POS_CARD_MAX, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }
        if(egsCardMaxNums <= egsCardCurrentNums)
        {
            tableFull = 1;
        }
        else
        {
            tableFull = 0;
        }
        if (itemPos[EGS_ITEM_POS_CARD_CMD])
        {
            if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_CARD_CMD]], "u") == 0 && egsCardMode != EGS_UPDATE_MODE_CLEAR)
            {
                memset(&cardInfo,0,sizeof(egsCardInfo_t));
                moveItemArrayToCardInfo(itemArray,&itemPos,&cardInfo);
                if (strlen(cardInfo.refId) == 0)
                {
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                id = egsCardGetIDByRefId(cardInfo.refId);
                if (!id)
                {
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, cardInfo.refId);
                    continue;
                }
                egsCardInfoSetById(&cardInfo, id);
            }
            else if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_CARD_CMD]], "d") == 0)
            {
                if (egsCardMode == EGS_UPDATE_MODE_CLEAR)
                {
                    continue;
                }
                
                if (strlen(itemArray[itemPos[EGS_ITEM_POS_CARD_REF_ID]]) == 0)
                {
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                id = egsCardGetIDByRefId(itemArray[itemPos[EGS_ITEM_POS_CARD_REF_ID]]);
                if (!id)
                {
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, itemArray[itemPos[EGS_ITEM_POS_CARD_REF_ID]]);
                    continue;
                }
                egsCardInfoDelById(id);
                egsCardCurrentNums--;
            }
            else
            {
                if(1 != tableFull)
                {
                    if(egsCardMode == EGS_UPDATE_MODE_ADD)
                    {
                        memset(&cardInfo,0,sizeof(egsCardInfo_t));
                        moveItemArrayToCardInfo(itemArray,&itemPos,&cardInfo);
                        if (strlen(cardInfo.refId) == 0)
                        {
                            logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                            continue;
                        }
                        id = egsCardGetIDByRefId(cardInfo.refId);
                        if (id)
                        {
                            logError(egsUpdateLogName, "%s: refId=[%s] exist !!!.", __FUNCTION__, cardInfo.refId);
                            continue;
                        }
                    }
                    ret = egsCardUpdateInsertProcess(stmt,itemArray,&itemPos);
                    if(IM_TABLE_SUCCESS == ret)
                    {
                        egsCardCurrentNums++;
                    }
                    memset(&cardInfo,0,sizeof(egsCardInfo_t));
                }
            }
        }
        else
        {
            if(1 != tableFull)
            {
                if(egsCardMode == EGS_UPDATE_MODE_ADD)
                {                
                    moveItemArrayToCardInfo(itemArray,&itemPos,&cardInfo);
                    if (egsCardInfoGetByCardId(cardInfo.cardId, NULL, -1) == IM_TABLE_SUCCESS)
                    {
                        logInfo(egsUpdateLogName, "%s: cardId=[%s] existed.\n", __FUNCTION__, cardInfo.cardId);
                        continue;
                    }
                }
                
                ret = egsCardUpdateInsertProcess(stmt,itemArray,&itemPos);
                if(IM_TABLE_SUCCESS == ret)
                {
                    egsCardCurrentNums++;
                }
                memset(&cardInfo,0,sizeof(egsCardInfo_t));
            }
        }
    }
    egsCardUpdateInsertDestroy(stmt);
    sDbEndTransaction(sDbPtr);
    if (updateInfo->digest)
    {
        memcpy(updateInfo->digest, localDigest, DIGEST_HEX_LENGTH);
    }

    uFree(data);
    
    if (tableFull)
    {
        logInfo(egsUpdateLogName, "%s table full !\n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR_CONTACT_FULL;
    }

    logInfo(egsUpdateLogName, "%s finish !\n.", __FUNCTION__);
    return MT_UPDATE_RESULT_OK;
}
*/

STATIC status_t moveCardAndPwdItemArrayToSummaryInfo(char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos,egsSummaryInfo_t *info, egsUpdateListType_e listType)
{
    egsItemPosition_e i = EGS_ITEM_POS_NAME;

    if(NULL == itemArray || NULL == itemPos || NULL == info)
    {
        return ERROR;
    }

    uStrSafeCopy(info->name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_NAME]]);
    info->status = egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_STATUS]]);
    info->times = atoi(itemArray[itemPos[EGS_ITEM_POS_TIMES]]);
    info->relay = atoi(itemArray[itemPos[EGS_ITEM_POS_RELAY]])-1;
    if (RELAY_INVALID == info->relay || info->relay > RELAY_MAX)
    {
        logDebug(egsUpdateLogName, "%s pwd %s relay is invalid, use default relay1!\n.", __FUNCTION__, info->pwd);
        info->relay = RELAY_1;
    }
    
    uStrSafeCopy(info->profile, EGS_PROFILE_ARRAY_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE]]);
    if (itemPos[EGS_ITEM_POS_REF_ID] >= 0)
    {
        uStrSafeCopy(info->refId, EGS_COMMENT_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_REF_ID]]);
    }
    if (itemPos[EGS_ITEM_POS_FEATURE] >= 0)
    {
        uStrSafeCopy(info->featurePath, EGS_COMMENT_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_FEATURE]]);
    }
    if (itemPos[EGS_ITEM_POS_PICTURE] >= 0)
    {
        uStrSafeCopy(info->picturePath, EGS_COMMENT_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PICTURE]]);
    }
    if (itemPos[EGS_ITEM_POS_QRNUMBER] >= 0)
    {
        uStrSafeCopy(info->qrNumber, EGS_CARD_NUMBER_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_QRNUMBER]]);
    }
    if (EGS_UPDATE_CARD_AND_PWD_LIST == listType || EGS_UPDATE_NEW_SUMMARY_LIST == listType || EGS_UPDATE_ONLY_CARD_LIST == listType || EGS_UPDATE_CARD_AND_FACE_LIST == listType)
    {
        info->cardType = egsCardTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_CARDTYPE]]);
        uStrSafeCopy(info->cardId, EGS_NUMBER_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_CARDID]]);
    }
    if (itemPos[EGS_ITEM_POS_OWNER] >= 0)
    {
        uStrSafeCopy(info->ownerId, EGS_NUMBER_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_OWNER]]);
    }
    if (itemPos[EGS_ITEM_POS_FLOORS] >= 0) 
    {
        const char *floorStr = itemArray[itemPos[EGS_ITEM_POS_FLOORS]];

        uStrSafeCopy(info->floorAccess, sizeof(info->floorAccess), floorStr);
        egsFloorSeparatorRestore(info->floorAccess);
        
        if(uStrStr(info->floorAccess, FLOOR_ACCESS_ALL) != NULL)
        {
            uStrSafeCopy(info->floorAccess, sizeof(info->floorAccess), FLOOR_ACCESS_ALL_STR);
        }
    }

    if (EGS_UPDATE_CARD_AND_PWD_LIST == listType || EGS_UPDATE_NEW_SUMMARY_LIST == listType || EGS_UPDATE_ONLY_PWD_LIST == listType || EGS_UPDATE_FACE_AND_PWD_LIST == listType)
    { 
        info->pwdType = egsPwdTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_PWDTYPE]]);
        uStrSafeCopy(info->number, EGS_NUMBER_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_NUMBER]]);
        uStrSafeCopy(info->secNumber, EGS_NUMBER_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_SEC_NUMBER]]);
        uStrSafeCopy(info->pwd, EGS_LOCAL_PWD_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PWD]]);
        uStrSafeCopy(info->location, EGS_NUMBER_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_LOCATION]]);
    }
    info->source = (itemPos[EGS_ITEM_POS_SOURCE] > 0) ? atoi(itemArray[itemPos[EGS_ITEM_POS_SOURCE]]) : EGS_SOURCE_FILE_WEB;
    logDebug(egsUpdateLogName, "[%s] name = [%s] status = [%d] times = [%d] "
                                "relay = [%d] profile = [%s] issuingTime = [%d] "
                                "source = [%d] refId = [ %s ] ownerId = [ %s ] "
                                "cardType = [ %d ] cardId = [ %s ] pwdType = [ %d ]"
                                "number = [ %s ] secNumber = [ %s ] pwd = [ %s ]"
                                "location = [ %s ] faceId = [%llu] feature = [ %s ] picture = [ %s ]"
                                "floors = [ %s ]",
                            __FUNCTION__,
                                info->name,info->status,info->times,
                                info->relay,info->profile,info->issuingTime,
                                info->source, info->refId, info->ownerId, 
                                info->cardType, info->cardId, info->pwdType,
                                info->number, info->secNumber, info->pwd,
                                info->location, info->faceId, info->featurePath, info->picturePath,
                                info->floorAccess);
    return OK;
}

STATIC mtUpdateResult_e personsCsvDataUpdate(mtUpadateTaskContext_t *updateInfo)
{
    sqlite3_stmt* stmt = NULL;
    egsSummaryInfo_t info;
    egsUpdateListType_e listType = EGS_UPDATE_LIST_NONE;
    int32_t itemPos[EGS_ITEM_POS_MAX];
    int32_t readLen = 0, totalLen=0;
    int32_t num,i,ret,result = -1;
    int32_t offset=0,totalOff=0;
    egsUpdateMode_e egsPwdMode = EGS_UPDATE_MODE_ADD;
    int id,tableFull=0;
    int32_t egsPersonMaxNums = 0;
    int32_t egsPersonCurrentNums = 0;
    char readBuf[1024];
    char *data=NULL,*temp=NULL;
    char localDigest[DIGEST_HEX_STR];
    char itemArray[EGS_ITEM_POS_MAX][EGS_PROFILE_ARRAY_LEN];

    logInfo(egsUpdateLogName, "%s start !\n.", __FUNCTION__);
    if (NULL == updateInfo)
    {
        logError(egsUpdateLogName, "%s param error ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    totalLen = uSocketReadWithoutSize(updateInfo->fd, &data);
    if(totalLen <= 0)
    {
        logError(egsUpdateLogName, "%s read fail ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    logDebug(egsUpdateLogName, "%s: totalLen:%d !!!.", __FUNCTION__,totalLen);
    if (updateInfo->digest)
    {
        memset(localDigest, 0, DIGEST_HEX_STR);
        uDigestCalculateHex(data, totalLen, localDigest, sizeof(localDigest));
        if (0 == memcmp(localDigest, updateInfo->digest, DIGEST_HEX_LENGTH))
        {
            logInfo(egsUpdateLogName, "%s Digest is same, not update!.", __FUNCTION__);
            uFree(data);
            return MT_UPDATE_RESULT_SAME_FILE;
        }
    }

    temp = data;
    readLen = egsGetLine(temp, &offset, readBuf, 1024);
    if (readLen <= 0)
    {
        logError(egsUpdateLogName, "%s head get failed !.", __FUNCTION__);
        uFree(data);
        return MT_UPDATE_RESULT_ERROR;
    }
    totalOff += offset;
    temp = data+totalOff;
    uStrBomCheckAndDelete(readBuf);
    memset(&itemArray, 0, EGS_ITEM_POS_MAX*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, itemArray, EGS_ITEM_POS_MAX, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, readBuf);
        uFree(data);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(itemPos, -1, EGS_ITEM_POS_MAX*sizeof(int));
    i = 0;
    while (i < num)
    {
        if (strcmp(itemArray[i], "Name") == 0)
        {
            itemPos[EGS_ITEM_POS_NAME] = i;
        }
        else if (strcmp(itemArray[i], "Type") == 0)
        {
            result = i;
        }
        else if (strcmp(itemArray[i], "Mode") == 0 || strcmp(itemArray[i], "Status") == 0)
        {
            itemPos[EGS_ITEM_POS_STATUS] = i;
        }
        else if (strcmp(itemArray[i], "Password Type") == 0)
        {
            itemPos[EGS_ITEM_POS_PWDTYPE] = i;
        }
        else if (strcmp(itemArray[i], "Card Type") == 0)
        {
            itemPos[EGS_ITEM_POS_CARDTYPE] = i;
        }
        else if (strcmp(itemArray[i], "Times") == 0)
        {
            itemPos[EGS_ITEM_POS_TIMES] = i;
        }
        else if (strcmp(itemArray[i], "Relay") == 0)
        {
            itemPos[EGS_ITEM_POS_RELAY] = i;
        }
        else if (strcmp(itemArray[i], "Period") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE] = i;
        }
        else if (strcmp(itemArray[i], "Number") == 0)
        {
            itemPos[EGS_ITEM_POS_NUMBER] = i;
        }
        else if (strcmp(itemArray[i], "Call ForWard") == 0)
        {
            itemPos[EGS_ITEM_POS_SEC_NUMBER] = i;
        }
        else if (strcmp(itemArray[i], "Password") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD] = i;
            if (EGS_UPDATE_LIST_NONE == listType)
            {
                listType = EGS_UPDATE_ONLY_PWD_LIST;
            }
            else
            {
                listType = EGS_UPDATE_CARD_AND_PWD_LIST;
            }
        }
        else if (strcasecmp(itemArray[i], "Location") == 0)
        {
            itemPos[EGS_ITEM_POS_LOCATION] = i;
        }
        else if (strcasecmp(itemArray[i], "ref_id") == 0)
        {
            itemPos[EGS_ITEM_POS_REF_ID] = i;
        }
        else if (strcmp(itemArray[i], "Card Number") == 0)
        {
            itemPos[EGS_ITEM_POS_CARDID] = i;
            if (EGS_UPDATE_LIST_NONE == listType)
            {
                listType = EGS_UPDATE_ONLY_CARD_LIST;
            }
            else
            {
                listType = EGS_UPDATE_CARD_AND_PWD_LIST;
            }
        }
        else if (strcasecmp(itemArray[i], "cmd") == 0)
        {
            itemPos[EGS_ITEM_POS_CMD] = i;
        }
        else if (strcasecmp(itemArray[i], "Source") == 0)
        {
            itemPos[EGS_ITEM_POS_SOURCE] = i;
        }
        else if (strcmp(itemArray[i], "Floors") == 0)
        {
            itemPos[EGS_ITEM_POS_FLOORS] = i;
        }

        i++;
    }

    if (result >= 0)
    {
        if (EGS_UPDATE_ONLY_PWD_LIST == listType)
        {
            itemPos[EGS_ITEM_POS_PWDTYPE] = result;
        }
        else if (EGS_UPDATE_ONLY_CARD_LIST == listType)
        {
            itemPos[EGS_ITEM_POS_CARDTYPE] = result;
        }
        else if (EGS_UPDATE_CARD_AND_PWD_LIST == listType)
        {
            logError(egsUpdateLogName, "%s egsupdate new list do not have type.", __FUNCTION__);
            return MT_UPDATE_RESULT_FILE_INVALID;
        }
    }

    egsPwdMode = configItemValueGetInteger(CONFIG_MODULE_MT, NULL, CONFIG_MT_CONTACT_UPDATE_MODE);
    if (egsPwdMode == EGS_UPDATE_MODE_CLEAR)
    {
        egsSummaryInfoDelAll();
    }

    sDbBeginTransaction(sDbPtr);
    ret = egsSummaryUpdateInsertInit(&stmt);
    if(IM_TABLE_SUCCESS != ret)
    {
        uFree(data);
        sDbEndTransaction(sDbPtr);
        logError(egsUpdateLogName, "%s egsSummaryUpdateInsertInit fail.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    egsPersonMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SUMMARY_NUMS);
    egsPersonCurrentNums = egsSummaryListTotalGet();
    logDebug(egsUpdateLogName, "%s egsSummaryMaxNums = %d egsSummaryCurrentNums = %d listType = %d.", __FUNCTION__,egsPersonMaxNums,egsPersonCurrentNums, listType);
    while (totalOff <= totalLen)
    {
        readLen = egsGetLine(temp, &offset, readBuf, 1024);
        if (readLen <= 0)
        {
            logInfo(egsUpdateLogName, "%s: read finish !.", __FUNCTION__);
            break;
        }
        totalOff += offset;
        temp = data+totalOff;
        
        memset(&itemArray, 0, EGS_ITEM_POS_MAX*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_ITEM_POS_MAX, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }

        if (itemPos[EGS_ITEM_POS_CMD] >= 0)
        {
            if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_CMD]], "u") == 0 && egsPwdMode != EGS_UPDATE_MODE_CLEAR)
            {
                if (strlen(itemArray[itemPos[EGS_ITEM_POS_REF_ID]]) == 0)
                {
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                
                id = egsSummaryGetIDByRefId(itemArray[itemPos[EGS_ITEM_POS_REF_ID]]);
                if (!id)
                {
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, info.refId);
                    continue;
                }

                memset(&info,0,sizeof(egsSummaryInfo_t));
                egsSummaryInfoGetById(id, &info);
                moveCardAndPwdItemArrayToSummaryInfo(itemArray,&itemPos,&info, listType);
                
                egsSummaryInfoSetById(&info, id);
            }
            else if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_CMD]], "d") == 0)
            {
                if (egsPwdMode == EGS_UPDATE_MODE_CLEAR)
                {
                    continue;
                }
                
                if (strlen(itemArray[itemPos[EGS_ITEM_POS_REF_ID]]) == 0)
                {
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                
                id = egsSummaryGetIDByRefId(itemArray[itemPos[EGS_ITEM_POS_REF_ID]]);
                if (!id)
                {
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, itemArray[itemPos[EGS_ITEM_POS_REF_ID]]);
                    continue;
                }
                egsSummaryInfoDelById(id);
                egsPersonCurrentNums--;
                tableFull = 0;
            }
            else
            {
                if(egsPersonMaxNums > egsPersonCurrentNums)
                {
                    memset(&info,0,sizeof(egsSummaryInfo_t));
                    moveCardAndPwdItemArrayToSummaryInfo(itemArray,&itemPos,&info,listType);
                    uStrToLower(info.cardId); //统一转小写存储，方便大写的卡号做数据迁移
                    if (egsPwdMode == EGS_UPDATE_MODE_ADD && IM_TABLE_SUCCESS != egsSummaryInfoIsNotExist(&info, -1))
                    {
                        continue;
                    }

                    ret = egsSummaryUpdateInsertProcess(stmt, &info);
                    if (IM_TABLE_SUCCESS == ret)
                    {
                        egsPersonCurrentNums++;
                    }
                }
                else
                {
                    tableFull = 1;
                }
            }
        }
        else
        {
            if(egsPersonMaxNums > egsPersonCurrentNums)
            {
                memset(&info,0,sizeof(egsSummaryInfo_t));
                moveCardAndPwdItemArrayToSummaryInfo(itemArray,&itemPos,&info,listType);
                uStrToLower(info.cardId); //统一转小写存储，方便大写的卡号做数据迁移
                if (IM_TABLE_SUCCESS != egsSummaryInfoIsNotExist(&info, -1))
                {
                    continue;
                }
                
                ret = egsSummaryUpdateInsertProcess(stmt, &info);
                if (IM_TABLE_SUCCESS == ret)
                {
                    egsPersonCurrentNums++;
                }
            }
            else
            {
                tableFull = 1;
                break;
            }
        }
    }
    egsSummaryUpdateInsertDestroy(stmt);
    sDbEndTransaction(sDbPtr);
    if (updateInfo->digest)
    {
        memcpy(updateInfo->digest, localDigest, DIGEST_HEX_LENGTH);
    }

    uFree(data);
    if (tableFull)
    {
        logInfo(egsUpdateLogName, "%s table full !\n.", __FUNCTION__);
        return MT_UPDATE_RESULT_USER_LIST_FULL;
    }
    logInfo(egsUpdateLogName, "%s finish !\n.", __FUNCTION__);
    return MT_UPDATE_RESULT_OK;
}


STATIC mtUpdateResult_e profileUpdate(mtUpadateTaskContext_t *updateInfo)
{
    egsProfileInfo_t info;
    egsUpdateMode_e profileMode = EGS_UPDATE_MODE_ADD;
    char readBuf[1024];
    char itemArray[EGS_ITEM_POS_PROFILE_MAX][EGS_PROFILE_ARRAY_LEN];
    int32_t itemPos[EGS_ITEM_POS_PROFILE_MAX];
    int32_t readLen = 0, totalLen=0;
    int32_t num,i,ret;
    char *data=NULL,*temp=NULL;
    int32_t offset=0,totalOff=0;
    char localDigest[DIGEST_HEX_STR];
    int32_t updateCmd = 0; /*0:add 1:update 2:delete*/
    int id,tableFull=0;

    logInfo(egsUpdateLogName, "%s start !\n.", __FUNCTION__);
    if (NULL == updateInfo)
    {
        logError(egsUpdateLogName, "%s param error ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    
    totalLen = uSocketReadWithoutSize(updateInfo->fd, &data);
    if(totalLen <= 0)
    {
        logError(egsUpdateLogName, "%s read fail ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    logDebug(egsUpdateLogName, "%s: totalLen:%d !!!.", __FUNCTION__,totalLen);
    if (updateInfo->digest)
    {
        memset(localDigest, 0, DIGEST_HEX_STR);
        uDigestCalculateHex(data, totalLen, localDigest, sizeof(localDigest));
        if (0 == memcmp(localDigest, updateInfo->digest, DIGEST_HEX_LENGTH))
        {
            logInfo(egsUpdateLogName, "%s Digest is same, not update!.", __FUNCTION__);
            uFree(data);
            return MT_UPDATE_RESULT_SAME_FILE;
        }
    }

    temp = data;
    readLen = egsGetLine(temp, &offset, readBuf, 1024);
    if (readLen <= 0)
    {
        logError(egsUpdateLogName, "%s head get failed !.", __FUNCTION__);
        uFree(data);
        return MT_UPDATE_RESULT_ERROR;
    }
    totalOff += offset;
    temp = data+totalOff;
    uStrBomCheckAndDelete(readBuf);
    memset(&itemArray, 0, EGS_ITEM_POS_PROFILE_MAX*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, itemArray, EGS_ITEM_POS_PROFILE_MAX, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, readBuf);
        uFree(data);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(itemPos, 0, EGS_ITEM_POS_PROFILE_MAX*sizeof(int));
    i = 0;
    while (i < num)
    {
        if (strcmp(itemArray[i], "Name") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_NAME] = i;
        }
        else if (strcmp(itemArray[i], "Type") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_TYPE] = i;
        }
        else if (strcmp(itemArray[i], "Period") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_DATE] = i;
        }
        else if (strcmp(itemArray[i], "Start Time") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_STIME] = i;
        }
        else if (strcmp(itemArray[i], "End Time") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_ETIME] = i;
        }
        else if (strcasecmp(itemArray[i], "ref_id") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_REF_ID] = i;
        }
        else if (strcasecmp(itemArray[i], "cmd") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_CMD] = i;
        }
        else if (strcasecmp(itemArray[i], "Source") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_SOURCE] = i;
        }
        i++;
    }

    profileMode = configItemValueGetInteger(CONFIG_MODULE_MT, NULL, CONFIG_MT_CONTACT_UPDATE_MODE);
    if (profileMode == EGS_UPDATE_MODE_CLEAR)
    {
        egsProfileInfoDelAll();
        logInfo(egsUpdateLogName, "%s: del all !.", __FUNCTION__);
    }

    while (totalOff <= totalLen)
    {
        readLen = egsGetLine(temp, &offset, readBuf, 1024);
        if (readLen <= 0)
        {
            logInfo(egsUpdateLogName, "%s: read finish !.", __FUNCTION__);
            break;
        }
        totalOff += offset;
        temp = data+totalOff;
        
        memset(&itemArray, 0, EGS_ITEM_POS_PROFILE_MAX*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_ITEM_POS_PROFILE_MAX, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }

        memset(&info, 0, sizeof(egsProfileInfo_t));
        if (itemPos[EGS_ITEM_POS_PROFILE_REF_ID])
        {
            uStrSafeCopy(info.refId, EGS_COMMENT_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_REF_ID]]);
        }

        if (itemPos[EGS_ITEM_POS_PROFILE_CMD])
        {
            if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_PROFILE_CMD]], "u") == 0 && EGS_UPDATE_MODE_CLEAR != profileMode)
            {
                if (strlen(info.refId) == 0)
                {
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }

                id = egsProfileGetIDByRefId(info.refId);
                if (!id)
                {
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, info.refId);
                    continue;
                }

                uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_PROFILE_NAME]]);
                info.type = egsProfileTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_PROFILE_TYPE]]);
                uStrSafeCopy(info.date, IM_EXTRA_DATA_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_DATE]]);
                uStrSafeCopy(info.sTime, EGS_TIME_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_STIME]]);
                uStrSafeCopy(info.eTime, EGS_TIME_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_ETIME]]);
                info.source = (itemPos[EGS_ITEM_POS_PROFILE_SOURCE] > 0) ? atoi(itemArray[itemPos[EGS_ITEM_POS_PROFILE_SOURCE]]) : EGS_SOURCE_FILE_WEB;
                info.id = id;
                egsProfileInfoSetById(&info, id);
                continue;
            }
            else if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_PROFILE_CMD]], "d") == 0)
            {
                if (EGS_UPDATE_MODE_CLEAR == profileMode)
                {
                    logError(egsUpdateLogName, "%s: profile not exist !!!.", __FUNCTION__);
                    continue;
                }

                if (strlen(info.refId) == 0)
                {
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }

                id = egsProfileGetIDByRefId(info.refId);
                if (!id)
                {
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, info.refId);
                    continue;
                }

                egsProfileInfoDelById(id);
                continue;
                
            }
            else
            {
                if (tableFull)
                {
                    logError(egsUpdateLogName, "%s: table full continue !!!.", __FUNCTION__);
                    continue;
                }

                if (egsProfileInfoGetByName(itemArray[itemPos[EGS_ITEM_POS_PROFILE_NAME]], NULL, -1) == IM_TABLE_SUCCESS)
                {
                    logError(egsUpdateLogName, "%s: name=[%s] is exist !!!.", __FUNCTION__, itemArray[itemPos[EGS_ITEM_POS_PROFILE_NAME]]);
                    continue;
                }
            }
        }
        else
        {
            if (tableFull)
            {
                logError(egsUpdateLogName, "%s: table full continue !!!.", __FUNCTION__);
                break;
            }

            if (egsProfileInfoGetByName(itemArray[itemPos[EGS_ITEM_POS_PROFILE_NAME]], NULL, -1) == IM_TABLE_SUCCESS)
            {
                logError(egsUpdateLogName, "%s: name=[%s] is exist !!!.", __FUNCTION__, itemArray[itemPos[EGS_ITEM_POS_PROFILE_NAME]]);
                continue;
            }
        }

        uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_PROFILE_NAME]]);
        info.type = egsProfileTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_PROFILE_TYPE]]);
        uStrSafeCopy(info.date, IM_EXTRA_DATA_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_DATE]]);
        uStrSafeCopy(info.sTime, EGS_TIME_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_STIME]]);
        uStrSafeCopy(info.eTime, EGS_TIME_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_ETIME]]);
        info.source = (itemPos[EGS_ITEM_POS_PROFILE_SOURCE] > 0) ? atoi(itemArray[itemPos[EGS_ITEM_POS_PROFILE_SOURCE]]) : EGS_SOURCE_FILE_WEB;
        ret = egsProfileInfoAdd(&info);

        if (ret == IM_TABLE_FULL)
        {
            tableFull = 1;
            continue;
        }
    }

    if (updateInfo->digest)
    {
        memcpy(updateInfo->digest, localDigest, DIGEST_HEX_LENGTH);
    }

    uFree(data);
    
    if (tableFull)
    {
        logInfo(egsUpdateLogName, "%s table full !\n.", __FUNCTION__);
        return MT_UPDATE_RESULT_PERIOD_LIST_FULL;
    }
    logInfo(egsUpdateLogName, "%s finish !\n.", __FUNCTION__);
    return MT_UPDATE_RESULT_OK;
}
STATIC status_t moveItemArrayToSummaryInfo(char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos,egsSummaryInfo_t *info, egsUpdateListType_e listType)
{
    if(NULL == itemArray || NULL == itemPos || NULL == info)
    {
        return ERROR;
    }

    if ( EGS_UPDATE_ONLY_FACE_LIST == listType)
    {
        if (itemPos[EGS_ITEM_POS_REF_ID])
        {
            uStrSafeCopy(info->refId, EGS_COMMENT_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_REF_ID]]);
        }
        
        uStrSafeCopy(info->name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_NAME]]);
        info->status = egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_STATUS]]);
        info->times = atoi(itemArray[itemPos[EGS_ITEM_POS_TIMES]]);
        info->relay = atoi(itemArray[itemPos[EGS_ITEM_POS_RELAY]])-1;
        if (RELAY_INVALID == info->relay || info->relay > RELAY_MAX)
        {
            logInfo(egsUpdateLogName, "%s face id %llu relay is invalid, use default relay1!\n.", __FUNCTION__, info->faceId);
            info->relay = RELAY_1;
        }
        uStrSafeCopy(info->profile, EGS_PROFILE_ARRAY_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE]]);
        info->source = (itemPos[EGS_ITEM_POS_PROFILE_SOURCE] > 0) ? atoi(itemArray[itemPos[EGS_ITEM_POS_PROFILE_SOURCE]]) : EGS_SOURCE_FILE_WEB;
        if (itemPos[EGS_ITEM_POS_FLOORS] >= 0) 
        {
            const char *floorStr = itemArray[itemPos[EGS_ITEM_POS_FLOORS]];

            uStrSafeCopy(info->floorAccess, sizeof(info->floorAccess), floorStr);
            egsFloorSeparatorRestore(info->floorAccess);

            if(uStrStr(info->floorAccess, FLOOR_ACCESS_ALL) != NULL)
            {
                uStrSafeCopy(info->floorAccess, sizeof(info->floorAccess), FLOOR_ACCESS_ALL_STR);
            }
        }
    }
    else 
    {
        moveCardAndPwdItemArrayToSummaryInfo(itemArray, itemPos,info, listType);
    }

    if (EGS_UPDATE_CARD_AND_PWD_LIST != listType)
    {
        snprintf(info->picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_PICTURE]]);
    }
    return OK;
}
STATIC mtUpdateResult_e faceUpdate(mtUpadateTaskContext_t *updateInfo)
{
    sqlite3_stmt* stmt = NULL;
    egsSummaryInfo_t info;
    int id,tableFull=0, result = -1;
    int32_t itemPos[EGS_ITEM_POS_MAX];
    egsUpdateListType_e listType = EGS_UPDATE_LIST_NONE;
    int32_t readLen=0, writeLen=0;
    int32_t num,i,ret,offset=0;
    int32_t maxFileSingleOptSize = EGS_UPDATE_RW_CHUNK_SIZE;
    int32_t egsFaceMaxNums = 0;
    int32_t egsFaceCurrentNums = 0;
    FILE *file = NULL;
    MD5_context *ctxt = NULL;
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    char *buf = NULL;
    char readBuf[1024];
    char nameArray[EGS_ITEM_POS_MAX][EGS_PROFILE_ARRAY_LEN];
    char itemArray[EGS_ITEM_POS_MAX][EGS_PROFILE_ARRAY_LEN];
    unsigned char md[DIGEST_LENGTH];
    char localDigest[DIGEST_HEX_STR];

    mtEventRaise(MT_STATE_DOWNLOADING);

    logInfo(egsUpdateLogName, "%s start !\n.", __FUNCTION__);
    if (NULL == updateInfo)
    {
        logError(egsUpdateLogName, "%s param error ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    if (0 != access(EGS_PICTURE_FACE_PATH, 0))
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mkdir -p %s", EGS_PICTURE_FACE_PATH);
        osaSystem(cmd);
        logInfo(egsUpdateLogName, "%s creat %s !\n", __FUNCTION__, EGS_PICTURE_FACE_PATH);
    }

    memset(filePath, 0, sizeof(filePath));
    if(strstr(updateInfo->fileName,".tar.gz"))
    {
        sprintf(filePath, "%s/face.tar.gz", EGS_PICTURE_FACE_PATH);
    }
    else
    {
        sprintf(filePath, "%s/face.tar", EGS_PICTURE_FACE_PATH);
    }
    
    file = fopen(filePath, "w+");
    if (file == NULL)
    {
        logError(egsUpdateLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
        return MT_UPDATE_RESULT_ERROR;
    }

    buf = uMalloc(maxFileSingleOptSize);
    if (NULL == buf)
    {
        fclose(file);
        logError(egsUpdateLogName, "%s: malloc error", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    if (updateInfo->digest)
    {
        ctxt = Curl_MD5_init(Curl_DIGEST_MD5);
    }

    while(1)
    {
        memset(buf,0,maxFileSingleOptSize);
        readLen = uSocketReadNormalData(updateInfo->fd, buf, maxFileSingleOptSize);
        if (readLen<=0)
        {
            break;
        }
        else
        {
            writeLen = fwrite(buf, 1, readLen, file);
            offset += writeLen;
            if (writeLen != readLen)
            {
                uFree(buf);
                fclose(file);
                remove(filePath);
                if (updateInfo->digest)
                {
                    Curl_MD5_final(ctxt, md);
                }
                logError(egsUpdateLogName, "%s write error !", __FUNCTION__);
                return MT_UPDATE_RESULT_ERROR;
            }

            if (updateInfo->digest)
            {
                Curl_MD5_update(ctxt, buf, readLen);
            }
        }
    }
    
    uFree(buf);
    fclose(file);
    file = NULL;
    if (offset <= 0)
    {
        remove(filePath);
        if (updateInfo->digest)
        {
            Curl_MD5_final(ctxt, md);
        }
        logError(egsUpdateLogName, "%s read error !", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    if (updateInfo->digest)
    {
        Curl_MD5_final(ctxt, md);
        if (TRUE != uDigestToStr(md, localDigest,sizeof(localDigest)))
        {
            remove(filePath);
            logInfo(egsUpdateLogName, "%s digest to str failed !", __FUNCTION__);
            return MT_UPDATE_RESULT_ERROR;
        }
        if (0 == strncasecmp(updateInfo->digest, localDigest, DIGEST_HEX_LENGTH))
        {
            logInfo(egsUpdateLogName, "%s digest is same", __FUNCTION__);
            remove(filePath);
            return MT_UPDATE_RESULT_SAME_FILE;
        }
        else
        {
            memcpy(updateInfo->digest, localDigest, DIGEST_HEX_LENGTH);
        }
    }

    memset(cmd, 0, sizeof(cmd));
    if(strstr(updateInfo->fileName,".gz"))
    {
        sprintf(cmd, "tar -xzf %s -C %s", filePath, EGS_PICTURE_FACE_PATH);
    }
    else
    {
        sprintf(cmd, "tar -xf %s -C %s", filePath, EGS_PICTURE_FACE_PATH);
    }
    osaSystem(cmd);
    remove(filePath);
    
    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/faceList.csv", EGS_PICTURE_FACE_PATH);
    file = fopen(filePath, "r");
    if (file == NULL)
    {
        logError(egsUpdateLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(readBuf, 0, sizeof(readBuf));
    if (fgets(readBuf, sizeof(readBuf), file) == NULL)
    {
        fclose(file);
        remove(filePath);
        logError(egsUpdateLogName, "%s head read error ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    
    uStrBomCheckAndDelete(readBuf);
    memset(&nameArray, 0, EGS_ITEM_POS_MAX*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, nameArray, EGS_ITEM_POS_MAX, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        fclose(file);
        remove(filePath);
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, nameArray);
        return MT_UPDATE_RESULT_ERROR;
    }
    listType = EGS_UPDATE_ONLY_FACE_LIST;
    memset(itemPos, 0, EGS_ITEM_POS_MAX*sizeof(int));
    i = 0;
    while (i < num)
    {
        if (strcmp(nameArray[i], "Name") == 0)
        {
            itemPos[EGS_ITEM_POS_NAME] = i;
        }
        else if (strcmp(nameArray[i], "Mode") == 0)
        {
            itemPos[EGS_ITEM_POS_STATUS] = i;
        }
        else if (strcmp(nameArray[i], "Times") == 0)
        {
            itemPos[EGS_ITEM_POS_TIMES] = i;
        }
        else if (strcmp(nameArray[i], "Relay") == 0)
        {
            itemPos[EGS_ITEM_POS_RELAY] = i;
        }
        else if (strcmp(nameArray[i], "Period") == 0)
        {
           itemPos[EGS_ITEM_POS_PROFILE] = i;
        }
        else if (strcmp(nameArray[i], "Picture") == 0)
        {
            itemPos[EGS_ITEM_POS_PICTURE] = i;
        }
        else if (strcasecmp(nameArray[i], "Feature") == 0)
        {
            itemPos[EGS_ITEM_POS_FEATURE] = i;
        }
        else if (strcasecmp(nameArray[i], "ref_id") == 0)
        {
            itemPos[EGS_ITEM_POS_REF_ID] = i;
        }
        else if (strcasecmp(nameArray[i], "cmd") == 0)
        {
            itemPos[EGS_ITEM_POS_CMD] = i;
        }

        i++;
    }
    
    if (configItemValueGetInteger(CONFIG_MODULE_MT, NULL, CONFIG_MT_CONTACT_UPDATE_MODE) == EGS_UPDATE_MODE_CLEAR)
    {
        egsSummaryInfoDelAll();
    }
    sDbBeginTransaction(sDbPtr);
    ret = egsSummaryUpdateInsertInit(&stmt);
    if(IM_TABLE_SUCCESS != ret)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsUpdateLogName, "%s egsSummaryUpdateInsertInit fail.", __FUNCTION__);
        fclose(file);
        return MT_UPDATE_RESULT_ERROR;
    }
    egsFaceMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SUMMARY_NUMS);
    egsFaceCurrentNums = egsSummaryListTotalGet();
    logDebug(egsUpdateLogName, "%s egsPersonMaxNums = %d egsPersonCurrentNums = %d.", __FUNCTION__,egsFaceMaxNums,egsFaceCurrentNums);
    while (fgets(readBuf, sizeof(readBuf), file))
    {
        memset(&itemArray, 0, EGS_ITEM_POS_MAX*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_ITEM_POS_MAX, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }

        if (0==strlen(itemArray[itemPos[EGS_ITEM_POS_PICTURE]]) && 0==strlen(itemArray[itemPos[EGS_ITEM_POS_FEATURE]]))
        {
            logError(egsUpdateLogName, "%s: face picture empty !!!.", __FUNCTION__, readBuf);
            continue;
        }

        if (itemPos[EGS_ITEM_POS_CMD])
        {
            if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_CMD]], "u") == 0)
            {
                if (strlen(itemArray[itemPos[EGS_ITEM_POS_REF_ID]]) == 0)
                {
                    memset(info.picturePath, 0, sizeof(info.picturePath));
                    snprintf(info.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_PICTURE]]);
                    remove(info.picturePath);
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                
                id = egsSummaryGetIDByRefId(info.refId);
                if (!id)
                {
                    memset(info.picturePath, 0, sizeof(info.picturePath));
                    snprintf(info.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_PICTURE]]);
                    remove(info.picturePath);
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, info.refId);
                    continue;
                }
                
                memset(&info,0,sizeof(egsSummaryInfo_t));
                egsSummaryInfoGetById(id, &info);
                moveItemArrayToSummaryInfo(itemArray,&itemPos,&info,result);
                
                egsSummaryInfoSetById(&info, id);
            }
            else if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_CMD]], "d") == 0)
            {
                memset(&info,0,sizeof(egsSummaryInfo_t));
                if (strlen(itemArray[itemPos[EGS_ITEM_POS_REF_ID]]) == 0)
                {
                    memset(info.picturePath, 0, sizeof(info.picturePath));
                    snprintf(info.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_PICTURE]]);
                    remove(info.picturePath);
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                
                id = egsSummaryGetIDByRefId(itemArray[itemPos[EGS_ITEM_POS_REF_ID]]);
                if (!id)
                {
                    memset(info.picturePath, 0, sizeof(info.picturePath));
                    snprintf(info.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_PICTURE]]);
                    remove(info.picturePath);
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, itemArray[itemPos[EGS_ITEM_POS_REF_ID]]);
                    continue;
                }
                egsSummaryInfoDelById(id);
                egsFaceCurrentNums--;
                tableFull = 0;
            }
            else
            {
                if(egsFaceMaxNums > egsFaceCurrentNums)
                {
                    memset(&info,0,sizeof(egsSummaryInfo_t));
                    moveCardAndPwdItemArrayToSummaryInfo(itemArray,&itemPos,&info,listType);
                    uStrToLower(info.cardId); //统一转小写存储，方便大写的卡号做数据迁移
                    if (IM_TABLE_SUCCESS != egsSummaryInfoIsNotExist(&info, -1))
                    {
                        continue;
                    }
                    
                    ret = egsSummaryUpdateInsertProcess(stmt, &info);
                    if (IM_TABLE_SUCCESS == ret)
                    {
                        egsFaceCurrentNums++;
                    }
                }
                else
                {
                    tableFull = 1;
                }
            }
        }
        else
        {
            if(egsFaceMaxNums > egsFaceCurrentNums)
            {
                memset(&info,0,sizeof(egsSummaryInfo_t));
                moveCardAndPwdItemArrayToSummaryInfo(itemArray,&itemPos,&info,listType);
                uStrToLower(info.cardId); //统一转小写存储，方便大写的卡号做数据迁移
                if (IM_TABLE_SUCCESS != egsSummaryInfoIsNotExist(&info, -1))
                {
                    continue;
                }
                
                ret = egsSummaryUpdateInsertProcess(stmt, &info);
                if (IM_TABLE_SUCCESS == ret)
                {
                    egsFaceCurrentNums++;
                }
            }
            else
            {
                tableFull = 1;
                break;
            }
        }
    }
    egsSummaryUpdateInsertDestroy(stmt);
    sDbEndTransaction(sDbPtr);

    fclose(file);
    remove(filePath);

    if (tableFull)
    {
        logInfo(egsUpdateLogName, "%s table full !\n.", __FUNCTION__);
        return MT_UPDATE_RESULT_USER_LIST_FULL;
    }

    logInfo(egsUpdateLogName, "%s finish !\n.", __FUNCTION__);
    //egsCurFaceInfoPrint();
    return MT_UPDATE_RESULT_OK;
}

/**
 * @brief 仅按 ref_id 查找已存在记录的数据库 id，供 person 导入 upsert。
 */
STATIC int32_t egsPersonUpdateFindExistingId(egsSummaryInfo_t *info)
{
    if (NULL == info || info->refId[0] == '\0')
    {
        return 0;
    }

    return egsSummaryGetIDByRefId(info->refId);
}

STATIC mtUpdateResult_e personUpdate(mtUpadateTaskContext_t *updateInfo)
{
    sqlite3_stmt* stmt = NULL;
    egsSummaryInfo_t info;
    int id,tableFull=0, result = -1;
    int32_t itemPos[EGS_ITEM_POS_MAX] = {0};
    egsUpdateListType_e listType = EGS_UPDATE_NEW_SUMMARY_LIST;
    int32_t readLen=0, writeLen=0;
    int32_t num,i,ret,offset=0;
    int32_t maxFileSingleOptSize = EGS_UPDATE_RW_CHUNK_SIZE;
    int32_t egsMaxNums = 0;
    int32_t egsCurrentNums = 0;
    FILE *file = NULL;
    MD5_context *ctxt = NULL;
    char filePath[FILE_PATH_LEN_MAX] = {0};
    char cmd[FILE_PATH_LEN_MAX] = {0};
    char csvFilePath[FILE_PATH_LEN_MAX] = {0};
    char *buf = NULL;
    char readBuf[1024];
    char nameArray[EGS_ITEM_POS_MAX][EGS_PROFILE_ARRAY_LEN] = {0};
    char itemArray[EGS_ITEM_POS_MAX][EGS_PROFILE_ARRAY_LEN] = {0};
    unsigned char md[DIGEST_LENGTH] = {0};
    char localDigest[DIGEST_HEX_STR] = {0};
    DIR * dir = NULL;
    struct dirent *ptr = NULL;
    egsUpdateMode_e egsPwdMode = EGS_UPDATE_MODE_ADD;

    mtEventRaise(MT_STATE_DOWNLOADING);

    logInfo(egsUpdateLogName, "%s start !\n.", __FUNCTION__);

    if(NULL == sDbPtr)
    {
        logError(egsUpdateLogName, "%s: sDbPtr is NULL.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }

    if (NULL == updateInfo)
    {
        logError(egsUpdateLogName, "%s param error ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    if (0 != access(EGS_PICTURE_FACE_PATH, 0))
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mkdir -p %s", EGS_PICTURE_FACE_PATH);
        osaSystem(cmd);
        logInfo(egsUpdateLogName, "%s creat %s !\n", __FUNCTION__, EGS_PICTURE_FACE_PATH);
    }
    memset(filePath, 0, sizeof(filePath));
    if(strstr(updateInfo->fileName,".tar.gz"))
    {
        sprintf(filePath, "%s/personList.tar.gz", EGS_PICTURE_FACE_PATH);
    }
    else if(strstr(updateInfo->fileName,".zip"))
    {
        sprintf(filePath, "%s/personList.zip", EGS_PICTURE_FACE_PATH);
    }
    else
    {
        sprintf(filePath, "%s/personList.tar", EGS_PICTURE_FACE_PATH);
    }
    
    file = fopen(filePath, "w+");
    if (file == NULL)
    {
        logError(egsUpdateLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
        return MT_UPDATE_RESULT_ERROR;
    }

    buf = uMalloc(maxFileSingleOptSize);
    if (NULL == buf)
    {
        fclose(file);
        logError(egsUpdateLogName, "%s: malloc error", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    if (updateInfo->digest)
    {
        ctxt = Curl_MD5_init(Curl_DIGEST_MD5);
    }

    while(1)
    {
        memset(buf,0,maxFileSingleOptSize);
        readLen = uSocketReadNormalData(updateInfo->fd, buf, maxFileSingleOptSize);
        if (readLen<=0)
        {
            break;
        }
        else
        {
            writeLen = fwrite(buf, 1, readLen, file);
            offset += writeLen;
            if (writeLen != readLen)
            {
                uFree(buf);
                fclose(file);
                remove(filePath);
                if (updateInfo->digest)
                {
                    Curl_MD5_final(ctxt, md);
                }
                logError(egsUpdateLogName, "%s write error !", __FUNCTION__);
                return MT_UPDATE_RESULT_ERROR;
            }

            if (updateInfo->digest)
            {
                Curl_MD5_update(ctxt, buf, readLen);
            }
        }
    }
    
    uFree(buf);
    fclose(file);
    file = NULL;
    if (offset <= 0)
    {
        remove(filePath);
        if (updateInfo->digest)
        {
            Curl_MD5_final(ctxt, md);
        }
        logError(egsUpdateLogName, "%s read error !", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    if (updateInfo->digest)
    {
        Curl_MD5_final(ctxt, md);
        if (TRUE != uDigestToStr(md, localDigest,sizeof(localDigest)))
        {
            remove(filePath);
            logInfo(egsUpdateLogName, "%s digest to str failed !", __FUNCTION__);
            return MT_UPDATE_RESULT_ERROR;
        }
        if (0 == strncasecmp(updateInfo->digest, localDigest, DIGEST_HEX_LENGTH))
        {
            logInfo(egsUpdateLogName, "%s digest is same", __FUNCTION__);
            remove(filePath);
            return MT_UPDATE_RESULT_SAME_FILE;
        }
        else
        {
            memcpy(updateInfo->digest, localDigest, DIGEST_HEX_LENGTH);
        }
    }

    memset(cmd, 0, sizeof(cmd));
    if(strstr(updateInfo->fileName,".gz"))
    {
        sprintf(cmd, "tar -xzf %s -C %s", filePath, EGS_PICTURE_FACE_PATH);
    }
    else if(strstr(updateInfo->fileName,".zip"))
    {
        sprintf(cmd, "unzip -o %s -d %s", filePath, EGS_PICTURE_FACE_PATH);
    }
    else
    {
        sprintf(cmd, "tar -xf %s -C %s", filePath, EGS_PICTURE_FACE_PATH);
    }
    osaSystem(cmd);
    remove(filePath);

    dir = opendir(EGS_PICTURE_FACE_PATH);
    if (NULL == dir)
    {
        logError(egsUpdateLogName, "%s read error !", EGS_PICTURE_FACE_PATH);
        return MT_UPDATE_RESULT_ERROR;
    }
    while((ptr = readdir(dir)) != NULL)
    {
        if (strstr(ptr->d_name, ".csv") != NULL)
        {
            uStrSafeCopy(csvFilePath, FILE_PATH_LEN_MAX, ptr->d_name);
            break;
        }
    }

    closedir(dir);
    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/%s", EGS_PICTURE_FACE_PATH, csvFilePath);
    file = fopen(filePath, "r");
    if (file == NULL)
    {
        logError(egsUpdateLogName, "%s: file[%s] open error.", __FUNCTION__, filePath);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(readBuf, 0, sizeof(readBuf));
    if (fgets(readBuf, sizeof(readBuf), file) == NULL)
    {
        fclose(file);
        remove(filePath);
        logError(egsUpdateLogName, "%s head read error ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    
    uStrBomCheckAndDelete(readBuf);
    memset(&nameArray, 0, EGS_ITEM_POS_MAX*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, nameArray, EGS_ITEM_POS_MAX, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        fclose(file);
        remove(filePath);
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, nameArray);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(itemPos, -1, EGS_ITEM_POS_MAX*sizeof(int));
    i = 0;
    while (i < num)
    {
        if (strcmp(nameArray[i], "Name") == 0)
        {
            itemPos[EGS_ITEM_POS_NAME] = i;
        }
        else if (strcmp(nameArray[i], "Mode") == 0 || strcmp(nameArray[i], "Status") == 0)
        {
            itemPos[EGS_ITEM_POS_STATUS] = i;
        }
        else if (strcmp(nameArray[i], "Times") == 0)
        {
            itemPos[EGS_ITEM_POS_TIMES] = i;
        }
        else if (strcmp(nameArray[i], "Relay") == 0)
        {
            itemPos[EGS_ITEM_POS_RELAY] = i;
        }
        else if (strcmp(nameArray[i], "Period") == 0)
        {
           itemPos[EGS_ITEM_POS_PROFILE] = i;
        }
        else if (strcmp(nameArray[i], "Picture") == 0)
        {
            itemPos[EGS_ITEM_POS_PICTURE] = i;
        }
        else if (strcasecmp(nameArray[i], "ref_id") == 0)
        {
            itemPos[EGS_ITEM_POS_REF_ID] = i;
        }
        else if (strcasecmp(nameArray[i], "Owner") == 0)
        {
            itemPos[EGS_ITEM_POS_OWNER] = i;
        }
        else if (strcmp(nameArray[i], "Password Type") == 0)
        {
            itemPos[EGS_ITEM_POS_PWDTYPE] = i;
        }
        else if (strcmp(nameArray[i], "Card Type") == 0)
        {
            itemPos[EGS_ITEM_POS_CARDTYPE] = i;
        }
        else if (strcmp(nameArray[i], "Number") == 0)
        {
            itemPos[EGS_ITEM_POS_NUMBER] = i;
        }
        else if (strcmp(nameArray[i], "Call ForWard") == 0)
        {
            itemPos[EGS_ITEM_POS_SEC_NUMBER] = i;
        }
        else if (strcmp(nameArray[i], "Password") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD] = i;
        }
        else if (strcasecmp(nameArray[i], "Location") == 0)
        {
            itemPos[EGS_ITEM_POS_LOCATION] = i;
        }
        else if (strcmp(nameArray[i], "Card Number") == 0)
        {
            itemPos[EGS_ITEM_POS_CARDID] = i;
        }
        else if (strcmp(nameArray[i], "Feature") == 0)
        {
            itemPos[EGS_ITEM_POS_FEATURE] = i;
        }
        else if (strcmp(nameArray[i], "Qr Number") == 0)
        {
            itemPos[EGS_ITEM_POS_QRNUMBER] = i;
        }
        else if (strcasecmp(nameArray[i], "cmd") == 0)
        {
            itemPos[EGS_ITEM_POS_CMD] = i;
        }
        else if (strcasecmp(nameArray[i], "Source") == 0)
        {
            itemPos[EGS_ITEM_POS_SOURCE] = i;
        }
        else if (strcmp(nameArray[i], "Floors") == 0)
        {
            itemPos[EGS_ITEM_POS_FLOORS] = i;
        }
        i++;
    }
    
    egsPwdMode = configItemValueGetInteger(CONFIG_MODULE_MT, NULL, CONFIG_MT_CONTACT_UPDATE_MODE);
    if (egsPwdMode == EGS_UPDATE_MODE_CLEAR)
    {
        egsSummaryInfoDelAll();
    }

    sDbBeginTransaction(sDbPtr);
    ret = egsSummaryUpdateInsertInit(&stmt);
    if(IM_TABLE_SUCCESS != ret)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsUpdateLogName, "%s egsSummaryUpdateInsertInit fail.", __FUNCTION__);
        fclose(file);
        return MT_UPDATE_RESULT_ERROR;
    }
    egsMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_SUMMARY_NUMS);
    egsCurrentNums = egsSummaryListTotalGet();
    logDebug(egsUpdateLogName, "%s egsPersonMaxNums = %d egsPersonCurrentNums = %d.", __FUNCTION__,egsMaxNums,egsCurrentNums);
    while (fgets(readBuf, sizeof(readBuf), file))
    {
        memset(&itemArray, 0, EGS_ITEM_POS_MAX*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_ITEM_POS_MAX, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }

        if (itemPos[EGS_ITEM_POS_CMD] >= 0)
        {
            if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_CMD]], "u") == 0)
            {
                if (strlen(itemArray[itemPos[EGS_ITEM_POS_REF_ID]]) == 0)
                {
                    memset(info.picturePath, 0, sizeof(info.picturePath));
                    snprintf(info.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_PICTURE]]);
                    remove(info.picturePath);
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                
                id = egsSummaryGetIDByRefId(info.refId);
                if (!id)
                {
                    memset(info.picturePath, 0, sizeof(info.picturePath));
                    snprintf(info.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_PICTURE]]);
                    remove(info.picturePath);
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, info.refId);
                    continue;
                }
                
                memset(&info,0,sizeof(egsSummaryInfo_t));
                egsSummaryInfoGetById(id, &info);
                moveItemArrayToSummaryInfo(itemArray,&itemPos,&info,result);
                
                egsSummaryInfoSetById(&info, id);
            }
            else if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_CMD]], "d") == 0)
            {
                memset(&info,0,sizeof(egsSummaryInfo_t));
                if (strlen(itemArray[itemPos[EGS_ITEM_POS_REF_ID]]) == 0)
                {
                    memset(info.picturePath, 0, sizeof(info.picturePath));
                    snprintf(info.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_PICTURE]]);
                    remove(info.picturePath);
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                
                id = egsSummaryGetIDByRefId(itemArray[itemPos[EGS_ITEM_POS_REF_ID]]);
                if (!id)
                {
                    memset(info.picturePath, 0, sizeof(info.picturePath));
                    snprintf(info.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_PICTURE]]);
                    remove(info.picturePath);
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, itemArray[itemPos[EGS_ITEM_POS_REF_ID]]);
                    continue;
                }
                egsSummaryInfoDelById(id);
                egsCurrentNums--;
                tableFull = 0;
            }
            else
            {
                memset(&info,0,sizeof(egsSummaryInfo_t));
                moveCardAndPwdItemArrayToSummaryInfo(itemArray,&itemPos,&info,listType);
                uStrToLower(info.cardId); //统一转小写存储，方便大写的卡号做数据迁移
                id = egsPersonUpdateFindExistingId(&info);
                if (id > 0)
                {
                    ret = egsSummaryInfoSetById(&info, id);
                    if (IM_TABLE_SUCCESS != ret)
                    {
                        logError(egsUpdateLogName, "%s upsert setById fail id=%d.", __FUNCTION__, id);
                    }
                }
                else if (egsMaxNums > egsCurrentNums)
                {
                    if (IM_TABLE_SUCCESS != egsSummaryInfoIsNotExist(&info, -1))
                    {
                        logInfo(egsUpdateLogName, "%s: this egs list is exiting.\n", __FUNCTION__);
                        continue;
                    }
                    
                    ret = egsSummaryUpdateInsertProcess(stmt, &info);
                    if (IM_TABLE_SUCCESS == ret)
                    {
                        egsCurrentNums++;
                    }
                }
                else
                {
                    tableFull = 1;
                }
            }
        }
        else
        {
            memset(&info,0,sizeof(egsSummaryInfo_t));
            moveCardAndPwdItemArrayToSummaryInfo(itemArray,&itemPos,&info,listType);
            uStrToLower(info.cardId); //统一转小写存储，方便大写的卡号做数据迁移
            id = egsPersonUpdateFindExistingId(&info);
            if (id > 0)
            {
                ret = egsSummaryInfoSetById(&info, id);
                if (IM_TABLE_SUCCESS != ret)
                {
                    logError(egsUpdateLogName, "%s upsert setById fail id=%d.", __FUNCTION__, id);
                }
            }
            else if (egsMaxNums > egsCurrentNums)
            {
                if (IM_TABLE_SUCCESS != egsSummaryInfoIsNotExist(&info, -1))
                {
                    logInfo(egsUpdateLogName, "%s: this egs list is exiting.\n", __FUNCTION__);
                    continue;
                }
                ret = egsSummaryUpdateInsertProcess(stmt, &info);
                if (IM_TABLE_SUCCESS == ret)
                {
                    egsCurrentNums++;
                }
            }
            else
            {
                tableFull = 1;
                break;
            }
        }
    }
    egsSummaryUpdateInsertDestroy(stmt);
    sDbEndTransaction(sDbPtr);

    fclose(file);
    remove(filePath);

    if (tableFull)
    {
        logInfo(egsUpdateLogName, "%s table full !\n.", __FUNCTION__);
        return MT_UPDATE_RESULT_USER_LIST_FULL;
    }

    logInfo(egsUpdateLogName, "%s finish !\n.", __FUNCTION__);
    //egsCurFaceInfoPrint();
    return MT_UPDATE_RESULT_OK;
}
void egsUpdateRegister()
{
    mtUpdateFuncRegister(MT_FILE_UPDATE_CARDLIST, ".csv", personsCsvDataUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_PSWDLIST, ".csv", personsCsvDataUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_USERLIST, ".csv", personsCsvDataUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_PROFILELIST, ".csv", profileUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_FACELIST, ".tar.gz", personUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_FACELIST, ".tar", personUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_USERLIST, ".tar", personUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_USERLIST, ".tar.gz", personUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_USERLIST, ".zip", personUpdate);
}

