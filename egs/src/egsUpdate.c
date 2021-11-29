#include "egsConfig.h"
#include "egsMain.h"
#include "egsDbApi.h"
#include "egsApi.h"

#include "logApi.h"
#include "uString.h"
#include "coreKeyDefs.h"
#include "uMem.h"
#include "mtApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

STATIC char *egsUpdateLogName = "egs.update";

STATIC mtUpdateResult_e cardUpdate(mtUpadateTaskContext_t *updateInfo)
{
    egsCardInfo_t info;
    char readBuf[1024];
    char nameArray[EGS_CARD_COLUMN_NUM][EGS_PROFILE_ARRAY_LEN];
    char itemArray[EGS_CARD_COLUMN_NUM][EGS_PROFILE_ARRAY_LEN];
    int32_t itemPos[EGS_CARD_COLUMN_NUM];
    int32_t readLen = 0;
    int32_t num,i,ret;

    logInfo(egsUpdateLogName, "%s start !\n.", __FUNCTION__);
    if (NULL == updateInfo)
    {
        logError(egsUpdateLogName, "%s param error ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    
    memset(readBuf, 0, sizeof(readBuf));
    readLen = uSocketReadLine(updateInfo->fd, readBuf, sizeof(readBuf));
    if(0 == readLen)
    {
        logError(egsUpdateLogName, "%s head read fail ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    uStrBomCheckAndDelete(readBuf);
    memset(&nameArray, 0, EGS_CARD_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, nameArray, EGS_CARD_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, nameArray);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(itemPos, 0, EGS_CARD_COLUMN_NUM*sizeof(int));
    i = 0;
    while (i < num)
    {
        if (strcmp(nameArray[i], "Name") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_NAME] = i;
        }
        else if (strcmp(nameArray[i], "Type") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_TYPE] = i;
        }
        else if (strcmp(nameArray[i], "Mode") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_STATUS] = i;
        }
        else if (strcmp(nameArray[i], "Times") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_TIMES] = i;
        }
        else if (strcmp(nameArray[i], "Relay") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_RELAY] = i;
        }
        else if (strcmp(nameArray[i], "Period") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_PROFILE] = i;
        }
        else if (strcmp(nameArray[i], "Card Number") == 0)
        {
            itemPos[EGS_ITEM_POS_CARD_CARDID] = i;
        }
        i++;
    }
    
    while (1)
    {
        memset(readBuf, 0, sizeof(readBuf));
        readLen = uSocketReadLine(updateInfo->fd, readBuf, sizeof(readBuf));
        if (readLen == 0)
        {
            logInfo(egsUpdateLogName, "%s: read finish !.", __FUNCTION__);
            break;
        }
        if (updateInfo->boundary && strlen(updateInfo->boundary))
        {
            char *pEnd = readBuf + readLen - strlen(updateInfo->boundary);

            if (0 == strncmp(pEnd, updateInfo->boundary, strlen(updateInfo->boundary)))
            {
                readLen = pEnd - readBuf;
                logInfo(egsUpdateLogName, "read boundary End !\n.");
                break;
            }
        }
        logDebug(egsUpdateLogName, "%s: readLen:%d !!!.", __FUNCTION__,readLen);
        memset(&itemArray, 0, EGS_CARD_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_CARD_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }

        memset(&info, 0, sizeof(egsCardInfo_t));
        uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_CARD_NAME]]);
        info.type = egsCardTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_CARD_TYPE]]);
        info.status = egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_CARD_STATUS]]);
        info.times = atoi(itemArray[itemPos[EGS_ITEM_POS_CARD_TIMES]]);
        info.relay = atoi(itemArray[itemPos[EGS_ITEM_POS_CARD_RELAY]])-1;
        uStrSafeCopy(info.profile, EGS_PROFILE_ARRAY_LEN, itemArray[itemPos[EGS_ITEM_POS_CARD_PROFILE]]);
        uStrSafeCopy(info.cardId, EGS_CARD_NUMBER_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_CARD_CARDID]]);

        ret = egsCardInfoAdd(&info);
        if (ret == IM_TABLE_FULL)
        {
            break;
        }
    }

    if (ret == IM_TABLE_FULL)
    {
        logInfo(egsUpdateLogName, "%s table full !\n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR_CONTACT_FULL;
    }

    logInfo(egsUpdateLogName, "%s finish !\n.", __FUNCTION__);
    return MT_UPDATE_RESULT_OK;
}


STATIC mtUpdateResult_e pwdUpdate(mtUpadateTaskContext_t *updateInfo)
{
    egsPwdInfo_t info;
    char readBuf[1024];
    char nameArray[EGS_PWD_COLUMN_NUM][EGS_PROFILE_ARRAY_LEN];
    char itemArray[EGS_PWD_COLUMN_NUM][EGS_PROFILE_ARRAY_LEN];
    int32_t itemPos[EGS_PWD_COLUMN_NUM];
    int32_t readLen = 0;
    int32_t num,i,ret;

    logInfo(egsUpdateLogName, "%s start !\n.", __FUNCTION__);
    if (NULL == updateInfo)
    {
        logError(egsUpdateLogName, "%s param error ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    
    memset(readBuf, 0, sizeof(readBuf));
    readLen = uSocketReadLine(updateInfo->fd, readBuf, sizeof(readBuf));
    if(0 == readLen)
    {
        logError(egsUpdateLogName, "%s head read fail ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    uStrBomCheckAndDelete(readBuf);
    memset(&nameArray, 0, EGS_PWD_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, nameArray, EGS_PWD_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, nameArray);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(itemPos, 0, EGS_PWD_COLUMN_NUM*sizeof(int));
    i = 0;
    while (i < num)
    {
        if (strcmp(nameArray[i], "Name") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_NAME] = i;
        }
        else if (strcmp(nameArray[i], "Type") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_TYPE] = i;
        }
        else if (strcmp(nameArray[i], "Mode") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_STATUS] = i;
        }
        else if (strcmp(nameArray[i], "Times") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_TIMES] = i;
        }
        else if (strcmp(nameArray[i], "Relay") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_RELAY] = i;
        }
        else if (strcmp(nameArray[i], "Period") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_PROFILE] = i;
        }
        else if (strcmp(nameArray[i], "Number") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_NUMBER] = i;
        }
        else if (strcmp(nameArray[i], "Password") == 0)
        {
            itemPos[EGS_ITEM_POS_PWD_PWD] = i;
        }

        i++;
    }
    
    while (1)
    {
        memset(readBuf, 0, sizeof(readBuf));
        readLen = uSocketReadLine(updateInfo->fd, readBuf, sizeof(readBuf));
        if (readLen == 0)
        {
            logInfo(egsUpdateLogName, "%s: read finish !.", __FUNCTION__);
            break;
        }
        if (updateInfo->boundary && strlen(updateInfo->boundary))
        {
            char *pEnd = readBuf + readLen - strlen(updateInfo->boundary);

            if (0 == strncmp(pEnd, updateInfo->boundary, strlen(updateInfo->boundary)))
            {
                readLen = pEnd - readBuf;
                logInfo(egsUpdateLogName, "read boundary End !\n.");
                break;
            }
        }
        logDebug(egsUpdateLogName, "%s: readLen:%d !!!.", __FUNCTION__,readLen);
        memset(&itemArray, 0, EGS_PWD_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_PWD_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }

        memset(&info, 0, sizeof(egsPwdInfo_t));
        uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_PWD_NAME]]);
        info.type = egsPwdTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_PWD_TYPE]]);
        info.status = egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_PWD_STATUS]]);
        info.times = atoi(itemArray[itemPos[EGS_ITEM_POS_PWD_TIMES]]);
        info.relay = atoi(itemArray[itemPos[EGS_ITEM_POS_PWD_RELAY]])-1;
        uStrSafeCopy(info.profile, EGS_PROFILE_ARRAY_LEN, itemArray[itemPos[EGS_ITEM_POS_PWD_PROFILE]]);
        uStrSafeCopy(info.number, EGS_NUMBER_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PWD_NUMBER]]);
        uStrSafeCopy(info.pwd, EGS_LOCAL_PWD_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PWD_PWD]]);

        ret = egsPwdInfoAdd(&info);
        if (ret == IM_TABLE_FULL)
        {
            break;
        }
    }

    if (ret == IM_TABLE_FULL)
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
    char nameArray[EGS_PROFILE_COLUMN_NUM][EGS_PROFILE_ARRAY_LEN];
    char itemArray[EGS_PROFILE_COLUMN_NUM][EGS_PROFILE_ARRAY_LEN];
    int32_t itemPos[EGS_PROFILE_COLUMN_NUM];
    int32_t readLen = 0;
    int32_t num,i,ret;

    logInfo(egsUpdateLogName, "%s start !\n.", __FUNCTION__);
    if (NULL == updateInfo)
    {
        logError(egsUpdateLogName, "%s param error ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    
    memset(readBuf, 0, sizeof(readBuf));
    readLen = uSocketReadLine(updateInfo->fd, readBuf, sizeof(readBuf));
    if(0 == readLen)
    {
        logError(egsUpdateLogName, "%s head read fail ! \n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }
    uStrBomCheckAndDelete(readBuf);
    memset(&nameArray, 0, EGS_PROFILE_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, nameArray, EGS_PROFILE_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, nameArray);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(itemPos, 0, EGS_PROFILE_COLUMN_NUM*sizeof(int));
    i = 0;
    while (i < num)
    {
        if (strcmp(nameArray[i], "Name") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_NAME] = i;
        }
        else if (strcmp(nameArray[i], "Type") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_TYPE] = i;
        }
        else if (strcmp(nameArray[i], "Period") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_DATE] = i;
        }
        else if (strcmp(nameArray[i], "Start Time") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_STIME] = i;
        }
        else if (strcmp(nameArray[i], "End Time") == 0)
        {
            itemPos[EGS_ITEM_POS_PROFILE_ETIME] = i;
        }
        i++;
    }
    
    while (1)
    {
        memset(readBuf, 0, sizeof(readBuf));
        readLen = uSocketReadLine(updateInfo->fd, readBuf, sizeof(readBuf));
        if (readLen == 0)
        {
            logInfo(egsUpdateLogName, "%s: read finish !.", __FUNCTION__);
            break;
        }
        if (updateInfo->boundary && strlen(updateInfo->boundary))
        {
            char *pEnd = readBuf + readLen - strlen(updateInfo->boundary);

            if (0 == strncmp(pEnd, updateInfo->boundary, strlen(updateInfo->boundary)))
            {
                readLen = pEnd - readBuf;
                logInfo(egsUpdateLogName, "read boundary End !\n.");
                break;
            }
        }
        logDebug(egsUpdateLogName, "%s: readLen:%d !!!.", __FUNCTION__,readLen);
        memset(&itemArray, 0, EGS_PROFILE_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_PROFILE_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }

        memset(&info, 0, sizeof(egsProfileInfo_t));
        uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_PROFILE_NAME]]);
        info.type = egsProfileTypeValueGet(itemArray[itemPos[EGS_ITEM_POS_PROFILE_TYPE]]);
        uStrSafeCopy(info.date, IM_EXTRA_DATA_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_DATE]]);
        uStrSafeCopy(info.sTime, EGS_TIME_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_STIME]]);
        uStrSafeCopy(info.eTime, EGS_TIME_MAX_LEN, itemArray[itemPos[EGS_ITEM_POS_PROFILE_ETIME]]);

        ret = egsProfileInfoAdd(&info);
        if (ret == IM_TABLE_FULL)
        {
            break;
        }
    }

    if (ret == IM_TABLE_FULL)
    {
        logInfo(egsUpdateLogName, "%s table full !\n.", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR_CONTACT_FULL;
    }

    logInfo(egsUpdateLogName, "%s finish !\n.", __FUNCTION__);
    return MT_UPDATE_RESULT_OK;
}

STATIC mtUpdateResult_e faceUpdate(mtUpadateTaskContext_t *updateInfo)
{
    FILE *file = NULL;
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    egsFaceInfo_t info;
    char *buf = NULL;
    char readBuf[1024];
    char nameArray[EGS_FACE_COLUMN_NUM][EGS_PROFILE_ARRAY_LEN];
    char itemArray[EGS_FACE_COLUMN_NUM][EGS_PROFILE_ARRAY_LEN];
    int32_t itemPos[EGS_FACE_COLUMN_NUM];
    int32_t readLen=0, writeLen=0;
    int32_t num,i,ret,offset=0;
    int32_t maxFileSingleOptSize = 2 * 1024 * 1024;
    int32_t cnt = 0;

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
    sprintf(filePath, "%s/face.tar.gz", EGS_PICTURE_FACE_PATH);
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
                logInfo(egsUpdateLogName, "%s write error !", __FUNCTION__);
                return MT_UPDATE_RESULT_ERROR;
            }
        }
    }
    
    uFree(buf);
    fclose(file);
    file = NULL;
    if (offset <= 0)
    {
        remove(filePath);
        logInfo(egsUpdateLogName, "%s read error !", __FUNCTION__);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "tar -xzf %s -C %s", filePath, EGS_PICTURE_FACE_PATH);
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
    memset(&nameArray, 0, EGS_FACE_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, nameArray, EGS_FACE_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        fclose(file);
        remove(filePath);
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, nameArray);
        return MT_UPDATE_RESULT_ERROR;
    }

    memset(itemPos, 0, EGS_FACE_COLUMN_NUM*sizeof(int));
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
        i++;
    }

    sDbBeginTransaction(sDbPtr);

    while (fgets(readBuf, sizeof(readBuf), file))
    {
        memset(&itemArray, 0, EGS_FACE_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_FACE_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }

        if (0==strlen(itemArray[itemPos[EGS_ITEM_POS_FACE_PICTURE]]))
        {
            continue;
        }

        memset(&info, 0, sizeof(egsFaceInfo_t));
        uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[itemPos[EGS_ITEM_POS_FACE_NAME]]);
        info.status = egsTableStatusValueGet(itemArray[itemPos[EGS_ITEM_POS_FACE_STATUS]]);
        info.times = atoi(itemArray[itemPos[EGS_ITEM_POS_FACE_TIMES]]);
        info.relay = atoi(itemArray[itemPos[EGS_ITEM_POS_FACE_RELAY]])-1;
        uStrSafeCopy(info.profile, EGS_PROFILE_ARRAY_LEN, itemArray[itemPos[EGS_ITEM_POS_FACE_PROFILE]]);
        snprintf(info.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[itemPos[EGS_ITEM_POS_FACE_PICTURE]]);

        ret = egsFaceInfoAdd(&info);
        if (ret == IM_TABLE_FULL)
        {
            break;
        }
        else if (ret != IM_TABLE_SUCCESS)
        {
            remove(info.picturePath);
            logWarn(egsUpdateLogName, "%s: add faile error=%d.", __FUNCTION__, ret);
        }
        
    }
    sDbEndTransaction(sDbPtr);
    
    fclose(file);
    remove(filePath);

    if (ret == IM_TABLE_FULL)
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
}

