/**
 * @file egsDb.c
 * @brief EGS 数据库相关处理
 * @author Candy 2020-03-30
 */

#include "egsApi.h"
#include "egsDbApi.h"

#include "logApi.h"
#include "uString.h"
#include "uMem.h"

#include "storageApi.h"
#include "storageReset.h"
#include "sqlite3.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *egsDbLogName = "egs.db";

sDB *sDbPtr = NULL;

STATIC int32_t egsDbEventResetPhoneProcess(const char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    storageResetType_e resetType;

    resetType = (storageResetType_e)eventParam;
    
    logInfo(egsDbLogName, "%s: resetType=%d.", __FUNCTION__, resetType);
    
    if (resetType == STORAGE_RESET_ALL)
    {
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_EGS, STORAGE_IOCTL_DELETE, NULL);
    }
    return 0;
}


/**
 * @brief 系统启动时初始化数据表
 */
STATIC status_t egsDbTableInit(const char *fileName)
{
    int32_t i = 0;
    int32_t rc = SQLITE_OK;
    sqlite3 *db = NULL;
    char* errmsg = NULL;
    char targetPath[FILE_PATH_LEN_MAX];
    char cmdStr[1024];
    
    if (NULL == fileName)
    {
        logError(egsDbLogName, "sdevDbEmbInitTable: param fileName is NULL.");
        return ERROR;
    }

    logDebug(egsDbLogName, "%s: fileName=%s create.\n", __FUNCTION__, fileName);

    memset(targetPath, 0, sizeof(targetPath));
    sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, targetPath);
    
    rc = sqlite3_open(targetPath, &db);
    if (rc != SQLITE_OK)
    {
        logError(egsDbLogName, "could not open the dbfile %s.", fileName);
        return ERROR;
    }

    /*card*/
    rc = sqlite3_exec(db, DB_CREATE_ACCESS_CARD_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(egsDbLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    /*pwd*/
    rc = sqlite3_exec(db, DB_CREATE_ACCESS_PWD_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(egsDbLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    /*time profile*/
    rc = sqlite3_exec(db, DB_CREATE_ACCESS_PROFILES_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(egsDbLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    /*logs*/
    rc = sqlite3_exec(db, DB_CREATE_ACCESS_LOGS_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(egsDbLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }

    /*face*/
    rc = sqlite3_exec(db, DB_CREATE_ACCESS_FACE_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(egsDbLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }
    
    sqlite3_close(db);

    return OK;
    
}


/**
 * @brief 打开数据库
 * @param void
 * @return OK/ERROR
 */
status_t egsOpenDatabase()
{
    if (ERROR == sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_EGS, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        /*第一次启动，没有db文件*/
        egsDbTableInit(SDEV_DB_FILE_EGS);
        sDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_EGS);
        egsPwdInfoInit();
    }
    else
    {
        sDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_EGS);
    }

    uEventCare(STORAGE_RESET_EVENT_NAME, egsDbEventResetPhoneProcess, NULL);
    
    if (!sDbPtr)
    {
        logError(egsDbLogName, "%s: sDbOpen error.", __FUNCTION__);
        return ERROR;
    }
    
    return OK;
}

status_t egsSubSearchInfoFree(subSearchInfo_t *subSearch)
{
    subSearchInfo_t *subSearchInfo = NULL;
    subSearchInfo_t *tmp = NULL;

    if (NULL == subSearch)
    {
        logWarn(egsDbLogName, "%s: param error\n", __FUNCTION__);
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


void egsSearchResultFree(sDbResult_t *searchResult)
{
    if (NULL == searchResult)
    {
        logWarn(egsDbLogName, "%s: param error\n", __FUNCTION__);
        return;
    }
    
    sDbFreeResult(sDbPtr, (sDbResult_t*)searchResult);
    uFree(searchResult);
    searchResult = NULL;
}


