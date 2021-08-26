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
    char nameArray[EGS_FACE_COLUMN_NUM][EGS_PROFILE_ARRAY_LEN];
    char itemArray[EGS_FACE_COLUMN_NUM][EGS_PROFILE_ARRAY_LEN];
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
    memset(&nameArray, 0, EGS_FACE_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
    num = uStrListGet(readBuf, nameArray, EGS_FACE_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',');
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
        memset(&itemArray, 0, EGS_FACE_COLUMN_NUM*EGS_PROFILE_ARRAY_LEN);
        if (uStrListGet(readBuf, itemArray, EGS_FACE_COLUMN_NUM, EGS_PROFILE_ARRAY_LEN, ',') < 2)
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


void egsUpdateRegister()
{
    mtUpdateFuncRegister(MT_FILE_UPDATE_CTT, "cardList.csv", cardUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_CTT, "passwordList.csv", pwdUpdate);
    mtUpdateFuncRegister(MT_FILE_UPDATE_CTT, "timeProfileList.csv", profileUpdate);
}

