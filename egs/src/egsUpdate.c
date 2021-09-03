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

        i = 0;
        memset(&info, 0, sizeof(egsCardInfo_t));
        while (i < num)
        {
            if (strcmp(nameArray[i], "Name") == 0)
            {
                uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Type") == 0)
            {
                info.type = egsCardTypeValueGet(itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Mode") == 0)
            {
                info.status = egsTableStatusValueGet(itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Times") == 0)
            {
                info.times = atoi(itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Relay") == 0)
            {
                info.relay = atoi(itemArray[i])-1;
            }
            else if (strcmp(nameArray[i], "Period") == 0)
            {
                uStrSafeCopy(info.profile, EGS_PROFILE_ARRAY_LEN, itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Card Number") == 0)
            {
                uStrSafeCopy(info.cardId, EGS_CARD_NUMBER_MAX_LEN, itemArray[i]);
            }
            i++;
        }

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

        i = 0;
        memset(&info, 0, sizeof(egsPwdInfo_t));
        while (i < num)
        {
            if (strcmp(nameArray[i], "Name") == 0)
            {
                uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Type") == 0)
            {
                info.type = egsPwdTypeValueGet(itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Mode") == 0)
            {
                info.status = egsTableStatusValueGet(itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Times") == 0)
            {
                info.times = atoi(itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Relay") == 0)
            {
                info.relay = atoi(itemArray[i])-1;
            }
            else if (strcmp(nameArray[i], "Period") == 0)
            {
                uStrSafeCopy(info.profile, EGS_PROFILE_ARRAY_LEN, itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Number") == 0)
            {
                uStrSafeCopy(info.number, EGS_NUMBER_MAX_LEN, itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Password") == 0)
            {
                uStrSafeCopy(info.pwd, EGS_LOCAL_PWD_MAX_LEN, itemArray[i]);
            }
            i++;
        }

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

        i = 0;
        memset(&info, 0, sizeof(egsProfileInfo_t));
        while (i < num)
        {
            if (strcmp(nameArray[i], "Name") == 0)
            {
                uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Type") == 0)
            {
                info.type = egsProfileTypeValueGet(itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Period") == 0)
            {
                uStrSafeCopy(info.date, IM_EXTRA_DATA_LEN, itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Start Time") == 0)
            {
                uStrSafeCopy(info.sTime, EGS_TIME_MAX_LEN, itemArray[i]);
            }
            else if (strcmp(nameArray[i], "End Time") == 0)
            {
                uStrSafeCopy(info.eTime, EGS_TIME_MAX_LEN, itemArray[i]);
            }
            i++;
        }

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
    int32_t readLen=0, writeLen=0;
    int32_t num,i,ret,offset=0;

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

    readLen = uSocketReadWithoutSize(updateInfo->fd, &buf);
    if (readLen <= 0)
    {
       fclose(file);
       remove(filePath);
       logInfo(egsUpdateLogName, "%s Read error !", __FUNCTION__);
       return MT_UPDATE_RESULT_ERROR;
    }
    else
    {
        if ((NULL != updateInfo->boundary) && strlen(updateInfo->boundary))
        {
            /*boundary前面和后面各有0d0a, 所以要减掉4*/
            char *pStart = buf + readLen - strlen(updateInfo->boundary) - 2;

            if (0 == strncmp(pStart, updateInfo->boundary, strlen(updateInfo->boundary)))
            {
                readLen -= (strlen(updateInfo->boundary)+4);
            }
        }
    }

    logDebug(egsUpdateLogName, "%s: fileSize=%d.", __FUNCTION__, readLen);
    
    while(readLen > 0)
    {
        writeLen = (readLen>128?128:readLen);
        readLen -= writeLen;
        ret = fwrite(buf+offset, 1, writeLen, file);
        offset += writeLen;
        if (ret != writeLen)
        {
            fclose(file);
            remove(filePath);
            logInfo(egsUpdateLogName, "%s write error !", __FUNCTION__);
            return MT_UPDATE_RESULT_ERROR;
        }
    }
    uFree(buf);
    fclose(file);

    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "tar -xzf %s -C %s", filePath, EGS_PICTURE_FACE_PATH);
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
    memset(&nameArray, 0, EGS_FACE_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, nameArray, EGS_FACE_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',');
    if (num < 2)
    {
        fclose(file);
        remove(filePath);
        logError(egsUpdateLogName, "%s head [%s] error ! \n.", __FUNCTION__, nameArray);
        return MT_UPDATE_RESULT_ERROR;
    }

    while (fgets(readBuf, sizeof(readBuf), file))
    {
        memset(&itemArray, 0, EGS_FACE_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_FACE_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',') < 2)
        {
            logError(egsUpdateLogName, "%s: [%s] Parse error !!!.", __FUNCTION__, readBuf);
            break;
        }

        i = 0;
        memset(&info, 0, sizeof(egsFaceInfo_t));
        while (i < num)
        {
            if (strcmp(nameArray[i], "Name") == 0)
            {
                uStrSafeCopy(info.name, NAME_LEN_MAX, itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Mode") == 0)
            {
                info.status = egsTableStatusValueGet(itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Times") == 0)
            {
                info.times = atoi(itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Relay") == 0)
            {
                info.relay = atoi(itemArray[i])-1;
            }
            else if (strcmp(nameArray[i], "Period") == 0)
            {
                uStrSafeCopy(info.profile, EGS_PROFILE_ARRAY_LEN, itemArray[i]);
            }
            else if (strcmp(nameArray[i], "Picture") == 0)
            {
                snprintf(info.picturePath, FILE_PATH_LEN_MAX, "%s/%s",EGS_PICTURE_FACE_PATH, itemArray[i]);
            }
            i++;
        }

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
    mtUpdateFuncRegister(MT_FILE_UPDATE_CTT, "cardList.csv", cardUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_CTT, "passwordList.csv", pwdUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_CTT, "timeProfileList.csv", profileUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_CTT, "faceList.tar.gz", faceUpdate);
}

