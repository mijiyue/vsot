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

STATIC char *egsUpdateLogName = "egs.update";
extern const MD5_params Curl_DIGEST_MD5[1];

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
    egsCardMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_CARD_NUMS);
    egsCardCurrentNums = egsCardListTotalGet();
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

STATIC status_t moveItemArrayToPwdInfo(char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos,egsPwdInfo_t *info)
{
    if(NULL == itemArray || NULL == itemPos || NULL == info)
    {
        return ERROR;
    }
    if (itemPos[EGS_ITEM_POS_PWD_REF_ID])
    {
        uStrSafeCopy(info->refId, EGS_COMMENT_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PWD_REF_ID]]);
    }
    uStrSafeCopy(info->name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_PWD_NAME]]);
    uStrSafeCopy(info->location, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_PWD_LOCATION]]);
    info->type = egsPwdTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_PWD_TYPE]]);
    info->status = egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_PWD_STATUS]]);
    info->times = atoi(itemArray[itemPos[EGS_ITEM_POS_PWD_TIMES]]);
    info->relay = atoi(itemArray[itemPos[EGS_ITEM_POS_PWD_RELAY]])-1;
    if (RELAY_INVALID == info->relay || info->relay > RELAY_MAX)
    {
        logDebug(egsUpdateLogName, "%s pwd %s relay is invalid, use default relay1!\n.", __FUNCTION__, info->pwd);
        info->relay = RELAY_1;
    }
    uStrSafeCopy(info->profile, EGS_PROFILE_ARRAY_LEN, itemArray[itemPos[EGS_ITEM_POS_PWD_PROFILE]]);
    uStrSafeCopy(info->number, EGS_NUMBER_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PWD_NUMBER]]);
    uStrSafeCopy(info->pwd, EGS_LOCAL_PWD_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PWD_PWD]]);
    info->source = EGS_SOURCE_FILE_WEB;
    return OK;
}
STATIC mtUpdateResult_e pwdUpdate(mtUpadateTaskContext_t *updateInfo)
{
    sqlite3_stmt* stmt = NULL;
    egsPwdInfo_t pwdInfo;
    int32_t itemPos[EGS_ITEM_POS_PWD_MAX];
    int32_t readLen = 0, totalLen=0;
    int32_t num,i,ret,result;
    int32_t offset=0,totalOff=0;
    egsUpdateMode_e egsPwdMode = EGS_UPDATE_MODE_ADD;
    int id,tableFull=0;
    int32_t egsPwdMaxNums = 0;
    int32_t egsPwdCurrentNums = 0;
    char readBuf[1024];
    char *data=NULL,*temp=NULL;
    char localDigest[DIGEST_HEX_STR];
    char itemArray[EGS_ITEM_POS_PWD_MAX][EGS_PROFILE_ARRAY_LEN];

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
    memset(&itemArray, 0, EGS_ITEM_POS_PWD_MAX*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, itemArray, EGS_ITEM_POS_PWD_MAX, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, readBuf);
        uFree(data);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(itemPos, 0, EGS_ITEM_POS_PWD_MAX*sizeof(int));
    i = 0;
    while (i < num)
    {
        if (strcmp(itemArray[i], "Name") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_NAME] = i;
        }
        else if (strcmp(itemArray[i], "Type") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_TYPE] = i;
        }
        else if (strcmp(itemArray[i], "Mode") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_STATUS] = i;
        }
        else if (strcmp(itemArray[i], "Times") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_TIMES] = i;
        }
        else if (strcmp(itemArray[i], "Relay") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_RELAY] = i;
        }
        else if (strcmp(itemArray[i], "Period") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_PROFILE] = i;
        }
        else if (strcmp(itemArray[i], "Number") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_NUMBER] = i;
        }
        else if (strcmp(itemArray[i], "Password") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_PWD] = i;
        }
        else if (strcasecmp(itemArray[i], "Location") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_LOCATION] = i;
        }
        else if (strcasecmp(itemArray[i], "ref_id") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_REF_ID] = i;
        }
        else if (strcasecmp(itemArray[i], "cmd") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_CMD] = i;
        }

        i++;
    }

    egsPwdMode = configItemValueGetInteger(CONFIG_MODULE_MT, NULL, CONFIG_MT_CONTACT_UPDATE_MODE);
    if (egsPwdMode == EGS_UPDATE_MODE_CLEAR)
    {
        egsPwdInfoDelAll();
    }
    sDbBeginTransaction(sDbPtr);
    ret = egsPwdUpdateInsertInit(&stmt);
    if(IM_TABLE_SUCCESS != ret)
    {
        uFree(data);
        logError(egsUpdateLogName, "%s egsPwdUpdateInsertInit fail.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    egsPwdMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_PASSWORD_NUMS);
    egsPwdCurrentNums = egsPwdListTotalGet();
    logDebug(egsUpdateLogName, "%s egsPwdMaxNums = %d egsPwdCurrentNums = %d.", __FUNCTION__,egsPwdMaxNums,egsPwdCurrentNums);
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
        
        memset(&itemArray, 0, EGS_ITEM_POS_PWD_MAX*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_ITEM_POS_PWD_MAX, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }
        if(egsPwdMaxNums <= egsPwdCurrentNums)
        {
            tableFull = 1;
        }
        else
        {
            tableFull = 0;
        }
        if (itemPos[EGS_ITEM_POS_PWD_CMD])
        {
            if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_PWD_CMD]], "u") == 0 && egsPwdMode != EGS_UPDATE_MODE_CLEAR)
            {
                memset(&pwdInfo,0,sizeof(egsPwdInfo_t));
                moveItemArrayToPwdInfo(itemArray,&itemPos,&pwdInfo);
                if (strlen(pwdInfo.refId) == 0)
                {
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                
                id = egsPwdGetIDByRefId(pwdInfo.refId);
                if (!id)
                {
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, pwdInfo.refId);
                    continue;
                }
                egsPwdInfoSetById(&pwdInfo, id);
            }
            else if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_PWD_CMD]], "d") == 0)
            {
                if (egsPwdMode == EGS_UPDATE_MODE_CLEAR)
                {
                    continue;
                }
                
                if (strlen(itemArray[itemPos[EGS_ITEM_POS_PWD_REF_ID]]) == 0)
                {
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                
                id = egsPwdGetIDByRefId(itemArray[itemPos[EGS_ITEM_POS_PWD_REF_ID]]);
                if (!id)
                {
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, itemArray[itemPos[EGS_ITEM_POS_PWD_REF_ID]]);
                    continue;
                }
                egsPwdInfoDelById(id);
                egsPwdCurrentNums--;
            }
            else
            {
                if (egsPwdMode == EGS_UPDATE_MODE_ADD)
                {
                    memset(&pwdInfo,0,sizeof(egsPwdInfo_t));
                    moveItemArrayToPwdInfo(itemArray,&itemPos,&pwdInfo);
                    if (pwdInfo.type==EGS_PWD_LOCAL || pwdInfo.type==EGS_PWD_LOCAL_AND_REMOTE)
                    {
                        result = egsLocalPwdInfoGet(pwdInfo.pwd, NULL, -1);
                        if (result == IM_TABLE_SUCCESS)
                        {
                            logInfo(egsUpdateLogName, "%s: local pwd exiting.\n", __FUNCTION__);
                            continue;
                        }
                    }

                    if (pwdInfo.type==EGS_PWD_REMOTE || pwdInfo.type==EGS_PWD_LOCAL_AND_REMOTE)
                    {
                        result = egsRemotePwdInfoGet(pwdInfo.pwd, pwdInfo.number, NULL, -1);
                        if (result == IM_TABLE_SUCCESS)
                        {
                            logInfo(egsUpdateLogName, "%s: remote pwd exiting.\n", __FUNCTION__);
                            continue;
                        }
                    }
                }
                
                if(1 != tableFull)
                {
                    ret = egsPwdUpdateInsertProcess(stmt,itemArray,&itemPos);
                    if (IM_TABLE_SUCCESS == ret)
                    {
                        egsPwdCurrentNums++;
                    }
                }
            }
        }
        else
        {
            if(1 != tableFull)
            {
                if (egsPwdMode == EGS_UPDATE_MODE_ADD)
                {
                    memset(&pwdInfo,0,sizeof(egsPwdInfo_t));
                    moveItemArrayToPwdInfo(itemArray,&itemPos,&pwdInfo);
                    if (pwdInfo.type==EGS_PWD_LOCAL || pwdInfo.type==EGS_PWD_LOCAL_AND_REMOTE)
                    {
                        result = egsLocalPwdInfoGet(pwdInfo.pwd, NULL, -1);
                        if (result == IM_TABLE_SUCCESS)
                        {
                            logInfo(egsUpdateLogName, "%s: local pwd exiting.\n", __FUNCTION__);
                            continue;
                        }
                    }

                    if (pwdInfo.type==EGS_PWD_REMOTE || pwdInfo.type==EGS_PWD_LOCAL_AND_REMOTE)
                    {
                        result = egsRemotePwdInfoGet(pwdInfo.pwd, pwdInfo.number, NULL, -1);
                        if (result == IM_TABLE_SUCCESS)
                        {
                            logInfo(egsUpdateLogName, "%s: remote pwd exiting.\n", __FUNCTION__);
                            continue;
                        }
                    }
                }
                
                ret = egsPwdUpdateInsertProcess(stmt,itemArray,&itemPos);
                if (IM_TABLE_SUCCESS == ret)
                {
                    egsPwdCurrentNums++;
                }
            }
        }
    }
    egsPwdUpdateInsertDestroy(stmt);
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


STATIC mtUpdateResult_e profileUpdate(mtUpadateTaskContext_t *updateInfo)
{
    egsProfileInfo_t info;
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
        i++;
    }
    
    if (configItemValueGetInteger(CONFIG_MODULE_MT, NULL, CONFIG_MT_CONTACT_UPDATE_MODE) == EGS_UPDATE_MODE_CLEAR)
    {
        egsProfileInfoDelAll();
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

        updateCmd = 0;
        if (itemPos[EGS_ITEM_POS_PROFILE_CMD])
        {
            if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_PROFILE_CMD]], "u") == 0)
            {
                updateCmd = 1;
            }
            else if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_PROFILE_CMD]], "d") == 0)
            {
                updateCmd = 2;
            }
        }

        if (tableFull && updateCmd==0)
        {
            logError(egsUpdateLogName, "%s: table full continue !!!.", __FUNCTION__);
            continue;
        }

        memset(&info, 0, sizeof(egsProfileInfo_t));
        if (itemPos[EGS_ITEM_POS_PROFILE_REF_ID])
        {
            uStrSafeCopy(info.refId, EGS_COMMENT_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_REF_ID]]);
        }

        if (updateCmd != 0)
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

            if (updateCmd == 2)/*delete*/
            {
                egsProfileInfoDelById(id);
                continue;
            }
        }
        uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_PROFILE_NAME]]);
        info.type = egsProfileTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_PROFILE_TYPE]]);
        uStrSafeCopy(info.date, IM_EXTRA_DATA_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_DATE]]);
        uStrSafeCopy(info.sTime, EGS_TIME_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_STIME]]);
        uStrSafeCopy(info.eTime, EGS_TIME_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_ETIME]]);
        info.source = EGS_SOURCE_FILE_WEB;
        if (updateCmd == 1)
        {
            ret = egsProfileInfoSetById(&info, id);
        }
        else
        {
            ret = egsProfileInfoAdd(&info);
        }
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
        return MT_UPDATE_RESULT_ERROR_CONTACT_FULL;
    }
    logInfo(egsUpdateLogName, "%s finish !\n.", __FUNCTION__);
    return MT_UPDATE_RESULT_OK;
}

STATIC status_t moveItemArrayToFaceInfo(char (*itemArray)[EGS_PROFILE_ARRAY_LEN],int32_t *itemPos,egsFaceInfo_t *info)
{
    if(NULL == itemArray || NULL == itemPos || NULL == info)
    {
        return ERROR;
    }
    if (itemPos[EGS_ITEM_POS_FACE_REF_ID])
    {
        uStrSafeCopy(info->refId, EGS_COMMENT_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_FACE_REF_ID]]);
    }
    uStrSafeCopy(info->name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_FACE_NAME]]);
    info->status = egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_FACE_STATUS]]);
    info->times = atoi(itemArray[itemPos[EGS_ITEM_POS_FACE_TIMES]]);
    info->relay = atoi(itemArray[itemPos[EGS_ITEM_POS_FACE_RELAY]])-1;
    if (RELAY_INVALID == info->relay || info->relay > RELAY_MAX)
    {
        logInfo(egsUpdateLogName, "%s face id %llu relay is invalid, use default relay1!\n.", __FUNCTION__, info->faceId);
        info->relay = RELAY_1;
    }

    uStrSafeCopy(info->profile, EGS_PROFILE_ARRAY_LEN, itemArray[itemPos[EGS_ITEM_POS_FACE_PROFILE]]);
    snprintf(info->picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_FACE_PICTURE]]);
    info->source = EGS_SOURCE_FILE_WEB;
    return OK;
}
STATIC mtUpdateResult_e faceUpdate(mtUpadateTaskContext_t *updateInfo)
{
    sqlite3_stmt* stmt = NULL;
    egsFaceInfo_t faceInfo;
    int id,tableFull=0;
    int32_t itemPos[EGS_ITEM_POS_FACE_MAX];
    int32_t readLen=0, writeLen=0;
    int32_t num,i,ret,offset=0;
    int32_t maxFileSingleOptSize = 2 * 1024 * 1024;
    int32_t egsFaceMaxNums = 0;
    int32_t egsFaceCurrentNums = 0;
    FILE *file = NULL;
    MD5_context *ctxt = NULL;
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    char *buf = NULL;
    char readBuf[1024];
    char nameArray[EGS_ITEM_POS_FACE_MAX][EGS_PROFILE_ARRAY_LEN];
    char itemArray[EGS_ITEM_POS_FACE_MAX][EGS_PROFILE_ARRAY_LEN];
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
        vSystem(cmd);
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
        memset(buf,0,sizeof(buf));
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
    vSystem(cmd);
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
    memset(&nameArray, 0, EGS_ITEM_POS_FACE_MAX*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, nameArray, EGS_ITEM_POS_FACE_MAX, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        fclose(file);
        remove(filePath);
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, nameArray);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(itemPos, 0, EGS_ITEM_POS_FACE_MAX*sizeof(int));
    i = 0;
    while (i < num)
    {
        if (strcmp(nameArray[i], "Name") == 0)
        {
            itemPos[EGS_ITEM_POS_FACE_NAME] = i;
        }
        else if (strcmp(nameArray[i], "Mode") == 0)
        {
            itemPos[EGS_ITEM_POS_FACE_STATUS] = i;
        }
        else if (strcmp(nameArray[i], "Times") == 0)
        {
            itemPos[EGS_ITEM_POS_FACE_TIMES] = i;
        }
        else if (strcmp(nameArray[i], "Relay") == 0)
        {
            itemPos[EGS_ITEM_POS_FACE_RELAY] = i;
        }
        else if (strcmp(nameArray[i], "Period") == 0)
        {
           itemPos[EGS_ITEM_POS_FACE_PROFILE] = i;
        }
        else if (strcmp(nameArray[i], "Picture") == 0)
        {
            itemPos[EGS_ITEM_POS_FACE_PICTURE] = i;
        }
        else if (strcasecmp(itemArray[i], "ref_id") == 0)
        {
            itemPos[EGS_ITEM_POS_FACE_REF_ID] = i;
        }
        else if (strcasecmp(itemArray[i], "cmd") == 0)
        {
            itemPos[EGS_ITEM_POS_FACE_CMD] = i;
        }
        i++;
    }
    
    if (configItemValueGetInteger(CONFIG_MODULE_MT, NULL, CONFIG_MT_CONTACT_UPDATE_MODE) == EGS_UPDATE_MODE_CLEAR)
    {
        egsFaceInfoDelAll();
    }
    sDbBeginTransaction(sDbPtr);
    ret = egsFaceUpdateInsertInit(&stmt);
    if(IM_TABLE_SUCCESS != ret)
    {
        logError(egsUpdateLogName, "%s egsFaceUpdateInsertInit fail.", __FUNCTION__);
        fclose(file);
        return MT_UPDATE_RESULT_ERROR;
    }
    egsFaceMaxNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_FACE_NUMS);
    egsFaceCurrentNums = egsFaceListTotalGet();
    logDebug(egsUpdateLogName, "%s egsPwdMaxNums = %d egsPwdCurrentNums = %d.", __FUNCTION__,egsFaceMaxNums,egsFaceCurrentNums);
    while (fgets(readBuf, sizeof(readBuf), file))
    {
        memset(&itemArray, 0, EGS_ITEM_POS_FACE_MAX*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_ITEM_POS_FACE_MAX, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }

        if (0==strlen(itemArray[itemPos[EGS_ITEM_POS_FACE_PICTURE]]))
        {
            logError(egsUpdateLogName, "%s: face picture empty !!!.", __FUNCTION__, readBuf);
            continue;
        }
        if(egsFaceMaxNums <= egsFaceCurrentNums)
        {
            tableFull = 1;
        }
        else
        {
            tableFull = 0;
        }
        if (itemPos[EGS_ITEM_POS_FACE_CMD])
        {
            if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_FACE_CMD]], "u") == 0)
            {
                memset(&faceInfo,0,sizeof(egsFaceInfo_t));
                moveItemArrayToFaceInfo(itemArray,&itemPos,&faceInfo);
                if (strlen(faceInfo.refId) == 0)
                {
                    memset(faceInfo.picturePath, 0, sizeof(faceInfo.picturePath));
                    snprintf(faceInfo.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_FACE_PICTURE]]);
                    remove(faceInfo.picturePath);
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                
                id = egsFaceGetIDByRefId(faceInfo.refId);
                if (!id)
                {
                    memset(faceInfo.picturePath, 0, sizeof(faceInfo.picturePath));
                    snprintf(faceInfo.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_FACE_PICTURE]]);
                    remove(faceInfo.picturePath);
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, faceInfo.refId);
                    continue;
                }
                egsFaceInfoSetById(&faceInfo, id);
            }
            else if (strcasecmp(itemArray[itemPos[EGS_ITEM_POS_FACE_CMD]], "d") == 0)
            {
                memset(&faceInfo,0,sizeof(egsFaceInfo_t));
                if (strlen(itemArray[itemPos[EGS_ITEM_POS_FACE_REF_ID]]) == 0)
                {
                    memset(faceInfo.picturePath, 0, sizeof(faceInfo.picturePath));
                    snprintf(faceInfo.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_FACE_PICTURE]]);
                    remove(faceInfo.picturePath);
                    logError(egsUpdateLogName, "%s: refId empty !!!.", __FUNCTION__);
                    continue;
                }
                
                id = egsFaceGetIDByRefId(itemArray[itemPos[EGS_ITEM_POS_FACE_REF_ID]]);
                if (!id)
                {
                    memset(faceInfo.picturePath, 0, sizeof(faceInfo.picturePath));
                    snprintf(faceInfo.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_FACE_PICTURE]]);
                    remove(faceInfo.picturePath);
                    logError(egsUpdateLogName, "%s: refId=[%s] not exist !!!.", __FUNCTION__, itemArray[itemPos[EGS_ITEM_POS_FACE_REF_ID]]);
                    continue;
                }
                egsFaceInfoDelById(id);
                egsFaceCurrentNums--;
            }
            else
            {
                if(1 != tableFull)
                {
                    ret = egsFaceUpdateInsertProcess(stmt,itemArray,&itemPos);
                    if (IM_TABLE_SUCCESS == ret)
                    {
                        egsFaceCurrentNums++;
                    }
                }
            }
        }
        else
        {
            if(1 != tableFull)
            {
                ret = egsFaceUpdateInsertProcess(stmt,itemArray,&itemPos);
                if (IM_TABLE_SUCCESS == ret)
                {
                    egsFaceCurrentNums++;
                }
            }
        }
    }
    egsFaceUpdateInsertDestroy(stmt);
    sDbEndTransaction(sDbPtr);

    fclose(file);
    remove(filePath);

    if (tableFull)
    {
        logInfo(egsUpdateLogName, "%s table full !\n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR_CONTACT_FULL;
    }

    logInfo(egsUpdateLogName, "%s finish !\n.", __FUNCTION__);
    //egsCurFaceInfoPrint();
    return MT_UPDATE_RESULT_OK;
}

void egsUpdateRegister()
{
    mtUpdateFuncRegister(MT_FILE_UPDATE_CARDLIST, ".csv", cardUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_PSWDLIST, ".csv", pwdUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_PROFILELIST, ".csv", profileUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_FACELIST, ".tar.gz", faceUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_FACELIST, ".tar", faceUpdate);
}

