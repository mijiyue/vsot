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
#include "sqlite3.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define SDEV_DB_FILE_EGS  "egs.db"
#define DB_ACCESS_USER_TABLE_NAME    "accessUser"
#define DB_ACCESS_CARD_TABLE_NAME    "accessCard"
#define DB_ACCESS_LOGS_TABLE_NAME    "accesslogs"
#define DB_ACCESS_PROFILE_TABLE_NAME "accessProfile"

#define DB_CREATE_ACCESS_USER_TABLE \
"CREATE TABLE IF NOT EXISTS "DB_ACCESS_USER_TABLE_NAME" (\
    ID          INTEGER PRIMARY KEY AUTOINCREMENT,\
    profile     INTEGER,\
    source      INTEGER,\
    doubleAuth  INTEGER,\
    issuing     INTEGER,\
    status      INTEGER,\
    userName    text,\
    department  text,\
    number      text,\
    secNumber   text,\
    subNumber   text,\
    password    text,\
    cardId      text,\
    other       text\
);"

#define DB_CREATE_ACCESS_CARD_TABLE \
"CREATE TABLE IF NOT EXISTS "DB_ACCESS_CARD_TABLE_NAME" (\
    ID       INTEGER PRIMARY KEY AUTOINCREMENT,\
    type     INTEGER,\
    status   INTEGER,\
    issuing  INTEGER,\
    owner    text,\
    cardId   text,\
    other    text\
);"

#define DB_CREATE_ACCESS_LOGS_TABLE \
"CREATE TABLE IF NOT EXISTS "DB_ACCESS_LOGS_TABLE_NAME" (\
    ID         INTEGER PRIMARY KEY AUTOINCREMENT,\
    no         INTEGER,\
    openType   INTEGER,\
    openResult INTEGER,\
    openTime   INTEGER,\
    failReason INTEGER,\
    userName   text,\
    accessCode text\
);"

#define DB_CREATE_ACCESS_PROFILES_TABLE \
"CREATE TABLE IF NOT EXISTS "DB_ACCESS_PROFILE_TABLE_NAME" (\
    ID          INTEGER PRIMARY KEY AUTOINCREMENT,\
    active      INTEGER,\
    name        text,\
    date        text,\
    endTime     text,\
    startTime   text\
);"

#define DB_CREATE_EGS_TABLE_0  DB_CREATE_ACCESS_USER_TABLE
#define DB_CREATE_EGS_TABLE_1  DB_CREATE_ACCESS_CARD_TABLE
#define DB_CREATE_EGS_TABLE_2  DB_CREATE_ACCESS_LOGS_TABLE
#define DB_CREATE_EGS_TABLE_3  DB_CREATE_ACCESS_PROFILES_TABLE
#define MAX_CREATE_EGS_TABLE_CMD 4

#define DB_CREATE_EGS_TABLE(index) DB_CREATE_EGS_TABLE_##index

STATIC char *egsDbLogName = "egs.db";

sDB *sDbPtr = NULL;


STATIC status_t egsDbCmdStringGet(int32_t index, char* cmdStr, int32_t cmdLen)
{
    switch(index)
    {
        case 0:
            snprintf(cmdStr, cmdLen, "%s", DB_CREATE_EGS_TABLE(0));
            break;
        case 1:
            snprintf(cmdStr, cmdLen, "%s", DB_CREATE_EGS_TABLE(1));
            break;
        case 2:
            snprintf(cmdStr, cmdLen, "%s", DB_CREATE_EGS_TABLE(2));
            break;
        case 3:
            snprintf(cmdStr, cmdLen, "%s", DB_CREATE_EGS_TABLE(3));
            break;
        default:
            break;
    }

    return OK;
    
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
    
    for (i = 0; i < MAX_CREATE_EGS_TABLE_CMD; i++)
    {        
        memset(cmdStr, 0, sizeof(cmdStr));
        egsDbCmdStringGet(i, cmdStr, sizeof(cmdStr));
        rc = sqlite3_exec(db, cmdStr, NULL, NULL, &errmsg);
        if (rc != SQLITE_OK)
        {
            logInfo(egsDbLogName, "%s: cmdStr[%s] error '%s'.", 
                __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
            sqlite3_free(errmsg);
        }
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
        egsProfileDbInit();
    }
    
    sDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_EGS);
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


