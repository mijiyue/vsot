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
#include "uMap.h"

#include "storageApi.h"
#include "storageReset.h"
#include "sqlite3.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *egsDbLogName = "egs.db";
STATIC pthread_t gEgsDbTranferThread = 0;

#define EGS_ITEM_TYPE        "type"

sDB *sDbPtr = NULL;

static uMapString_t newWatchMap[] =
{
    { EGS_ITEM_MAP_NAME,                  EGS_ITEM_PERSON_NAME},
    { EGS_ITEM_MAP_STATUS,              EGS_ITEM_PERSON_STATUS},
    { EGS_ITEM_MAP_TIMES,                EGS_ITEM_PERSON_TIMES},
    { EGS_ITEM_MAP_RELAY,                EGS_ITEM_PERSON_RELAY},
    { EGS_ITEM_MAP_PROFILE,            EGS_ITEM_PERSON_PROFILE},
    { EGS_ITEM_MAP_ISSUING,            EGS_ITEM_PERSON_ISSUING},
    { EGS_ITEM_MAP_SOURCE,              EGS_ITEM_PERSON_SOURCE},
    { EGS_ITEM_MAP_REF_ID,              EGS_ITEM_PERSON_REF_ID},
    { EGS_ITEM_MAP_OWNER,                EGS_ITEM_PERSON_OWNER},
    { EGS_ITEM_MAP_CARDTYPE,         EGS_ITEM_PERSON_CARD_TYPE},
    { EGS_ITEM_MAP_CARDID,              EGS_ITEM_PERSON_CARDID},
    { EGS_ITEM_MAP_PWDTYPE,           EGS_ITEM_PERSON_PWD_TYPE},
    { EGS_ITEM_MAP_NUMBER,              EGS_ITEM_PERSON_NUMBER},
    { EGS_ITEM_MAP_SEC_NUMBER,      EGS_ITEM_PERSON_SEC_NUMBER},
    { EGS_ITEM_MAP_PWD,                    EGS_ITEM_PERSON_PWD},
    { EGS_ITEM_MAP_LOCATION,          EGS_ITEM_PERSON_LOCATION},
    { EGS_ITEM_MAP_FACE_ID,             EGS_ITEM_PERSON_FACEID},
    { EGS_ITEM_MAP_PICTURE,            EGS_ITEM_PERSON_PICTURE},
    { EGS_ITEM_MAP_FREATURE,           EGS_ITEM_PERSON_FEATURE},
    { EGS_ITEM_MAP_QRNUMBER,         EGS_ITEM_PERSON_QR_NUMBER},
    { EGS_ITEM_MAP_ADDRESS,            EGS_ITEM_PERSON_ADDRESS},
    { EGS_ITEM_MAP_QRNUMBER,        EGS_ITEM_QRCODE_CARDNUMBER},
    { EGS_ITEM_MAP_BLUETOOTH_USR_ID,  EGS_ITEM_PERSON_BLUETOOTH_USR_ID},
    { EGS_ITEM_MAP_FLOOR_ACCESS,  EGS_ITEM_PERSON_FLOOR_ACCESS},
};

STATIC status_t egsDbTableInit(const char *fileName);

int32_t egsDeleteDatabase()
{

    sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_EGS, STORAGE_IOCTL_DELETE, NULL);

    return 0;
}

STATIC void egsDbTableDrop(char *tableName)
{
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;
    char cmdStr[FILE_NAME_LEN_MAX] = {0};

    if (!tableName || !sDbPtr)
    {
        logError(egsDbLogName, "%s param error.", __FUNCTION__);
        return ;
    }

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logInfo(egsDbLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return;
    }

    sprintf(cmdStr, "DROP TABLE IF EXISTS %s;", tableName);
    status = sDbExec(sDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(egsDbLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        egsSearchResultFree(searchResult);
        return ;
    }
    
    egsSearchResultFree(searchResult);
    return ;
}

imTableExecResult_e egsDbTableClear(char *tableName)
{
    status_t status = ERROR;

    if (NULL == tableName)
    {
        return IM_TABLE_ERROR;
    }
    sDbBeginTransaction(sDbPtr);
    status = sDbClearTable(sDbPtr, tableName);
    if (OK != status)
    {
        sDbEndTransaction(sDbPtr);
        logError(egsDbLogName, "%s error.", __FUNCTION__);
        return IM_TABLE_ERROR;
    }   
    sDbEndTransaction(sDbPtr);
    logInfo(egsDbLogName, "%s OK.(tableName = %s)", __FUNCTION__,tableName);
    return IM_TABLE_SUCCESS;
}

STATIC sDbResult_t * egsDbGetInfoByType(egsItemType_e type, int32_t offset)
{
    switch(type)
    {
        case EGS_ITEM_TYPE_CARD:
            return egsCardInfoSearch(100, offset);
        case EGS_ITEM_TYPE_PWD:
            return egsPwdInfoSearch(100, offset);
        case EGS_ITEM_TYPE_FACE:
            return egsFaceInfoSearch(100, offset);
        case EGS_ITEM_TYPE_PERSON:
            return egsPersonInfoSearch(100, offset);
        case EGS_ITEM_TYPE_QRCODE:
            return egsQrCodeInfoSearch(100, offset);
        case EGS_ITEM_TYPE_PROFILE:
            return egsProfileInfoSearch(100, offset);
        case EGS_ITEM_TYPE_SUMMARY:
            return egsSummaryInfoSearch(100, offset);
    }
    

    return NULL;
}

STATIC status_t egsDbTransferToWholeTable(egsTransferInfo_t* transfer)
{
    int32_t i,j,k,place, ret, num, numberLen, n;
    char allNumber[EGS_ALLNUMBER_MAX_LEN] = { 0 }; 
    char *callForWard;
    sDbResult_t *searchResult = NULL;
    

    if (NULL == transfer->columnValueList || transfer->total <= 0)
    {
        return ERROR;
    }

    i = 0;
    while(i < transfer->total)
    {
        searchResult = egsDbGetInfoByType(transfer->type, i);
        if (searchResult)
        {
           logDebug(egsDbLogName, "%s card row=%d,column=%d.backUpColumn=%d", __FUNCTION__, searchResult->row, searchResult->column, transfer->backUpColumn);
           if (searchResult->row <= 0)
           {
               logError(egsDbLogName, "%s: [ %d ] search row failed.", __FUNCTION__, transfer->type);
               egsSearchResultFree(searchResult);
               return ERROR;
           }

           for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
           {

                for (k = 0; k < transfer->backUpColumn; k++)
                {
                    memset(transfer->columnValueList[k].columnValue, 0, URL_LEN_MAX); //先清空，否则result是空指针的时候，uStrSafeCopy直接return，会保留上次的内容
                }

               for (k = 0; k < transfer->backUpColumn; k++)
               {                    
                    if (transfer->findMap == FALSE)
                    {
                        uStrSafeCopy(transfer->columnValueList[k].columnValue, URL_LEN_MAX, searchResult->result[j+k+1]);
                        continue;
                    }
                    
                    if (NULL == searchResult->result[j+k+1] || strlen(searchResult->result[j+k+1]) == 0)
                    {
                        continue;
                    }

                    if (0 == strcmp(searchResult->result[k+1], EGS_ITEM_TYPE))
                    {
                        if (EGS_ITEM_TYPE_PWD == transfer->type)
                        {
                            place = uMapIdByString(newWatchMap, EGS_ITEM_PERSON_PWD_TYPE);
                        }
                        else if (EGS_ITEM_TYPE_CARD == transfer->type)
                        {
                            place = uMapIdByString(newWatchMap, EGS_ITEM_PERSON_CARD_TYPE);
                        }
                    }
                    else
                    {
                        place = uMapIdByString(newWatchMap, searchResult->result[k+1]);
                    }
                    
                    if (EGS_ITEM_TYPE_PWD != transfer->type || 0 != strncmp(transfer->columnValueList[place].columnName, EGS_ITEM_PERSON_NUMBER, sizeof(EGS_ITEM_PERSON_NUMBER)) || NULL == strstr(searchResult->result[j+k+1], ","))
                    {
                        uStrSafeCopy(transfer->columnValueList[place].columnValue, URL_LEN_MAX, searchResult->result[j+k+1]);
                    }
                    else
                    {
                        uStrSafeCopy(allNumber, URL_LEN_MAX, searchResult->result[j+k+1]);
                        uStrReplaceKey(allNumber, URL_LEN_MAX, ",", ";");
                        callForWard = strstr(allNumber, ";") + 1;
                        numberLen = strlen(allNumber)-strlen(callForWard) - 1;
                        uStrnSafeCopy(transfer->columnValueList[place].columnValue, URL_LEN_MAX, allNumber, numberLen);
                        uStrSafeCopy(transfer->columnValueList[14].columnValue, URL_LEN_MAX, callForWard);
                    }
               }

               ret = sDbAddRow(transfer->backDbPtr, transfer->tableName, transfer->column, transfer->columnValueList);
               if (ret < 0)
               {
                   logError(egsDbLogName, "%s: [ %d ] sDbAddRow error.", __FUNCTION__, transfer->type);
                   egsSearchResultFree(searchResult);
                   
                   return ERROR;
               }
               logInfo(egsDbLogName, "%s: [ %d ] sDbAddRow OK.", __FUNCTION__, transfer->type);
           }
           i += searchResult->row;
           egsSearchResultFree(searchResult);
        }
        else
        {
           logError(egsDbLogName, "%s: card search error.", __FUNCTION__);
           return ERROR;
        }
    }
    
    return OK;
}

STATIC status_t egsDbTransfer(egsVersion_e srcVer)
{
    int32_t ret,total, i;
    sDB *backDbPtr = NULL;
    columnValue_t *columnValueList = NULL;
    egsTransferInfo_t transfer;
    
    if (srcVer > EGS_DB_LATEST_VERSION || srcVer < EGS_DB_V1)
    {
        logInfo(egsDbLogName, "%s start srcVer=%d, egs.db lastest version=%d.", __FUNCTION__, srcVer, EGS_DB_LATEST_VERSION);
        return ERROR;
    }
    
    logInfo(egsDbLogName, "%s start srcVer=%d.", __FUNCTION__, srcVer);
    ret = egsDbTableInit(SDEV_DB_FILE_EGS_BACK);
    if (ret == ERROR)
    {
        logError(egsDbLogName, "%s %s init error.", __FUNCTION__, SDEV_DB_FILE_EGS_BACK);
        return ERROR;
    }
    backDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_EGS_BACK);

    columnValueList = (columnValue_t *)uMalloc(EGS_SUMMARY_COLUMN_NUM * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        sDbClose(backDbPtr);
        backDbPtr = NULL;
        logError(egsDbLogName, "columnValueList uMalloc error.");
        return ERROR;
    }

    memset(&transfer, 0, sizeof(egsTransferInfo_t));

    uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NAME);
    uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_STATUS);
    uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_TIMES);
    uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_RELAY);
    uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PROFILE);
    uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ISSUING);
    uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_SOURCE);
    uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_REF_ID);
    uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_OWNER);
    uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_CARD_TYPE);
    uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_CARDID);
    uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD_TYPE);
    uStrSafeCopy(columnValueList[12].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NUMBER);
    uStrSafeCopy(columnValueList[13].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_SEC_NUMBER);
    uStrSafeCopy(columnValueList[14].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PWD);
    uStrSafeCopy(columnValueList[15].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_LOCATION);
    uStrSafeCopy(columnValueList[16].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_FACEID);
    uStrSafeCopy(columnValueList[17].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_PICTURE);
    uStrSafeCopy(columnValueList[18].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_FEATURE);
    uStrSafeCopy(columnValueList[19].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_QR_NUMBER);
    uStrSafeCopy(columnValueList[20].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_BLUETOOTH_USR_ID);
    uStrSafeCopy(columnValueList[21].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_FLOOR_ACCESS);
    transfer.column = EGS_SUMMARY_COLUMN_NUM - 1;
    transfer.tableName = EGS_TABLE_NAME_STR;
    transfer.findMap = TRUE;
    transfer.columnValueList = columnValueList;
    transfer.backDbPtr = backDbPtr;

    /*card*/
    total = egsCardListTotalGet();
    logDebug(egsDbLogName, "%s card total=%d.", __FUNCTION__, total);
    if (total > 0)
    {
        if(srcVer == EGS_DB_V1)
        {
           transfer.backUpColumn = EGS_CARD_COLUMN_BASE_NUM  - 1;
        }
        else                 //card  EGS_DB_V2版本起增加refid字段
        {
           transfer.backUpColumn = EGS_CARD_COLUMN_NUM  - 1;
        }
        
        transfer.total = total;
        transfer.type = EGS_ITEM_TYPE_CARD;

        ret = egsDbTransferToWholeTable(&transfer);
        if(ret == ERROR)
        {
          goto TRANS_FAIL;
        }
    }

    /*pwd*/
    total = egsPwdListTotalGet();
    logDebug(egsDbLogName, "%s pwd total=%d.", __FUNCTION__, total);
    if (total > 0)
    {
        if(srcVer == EGS_DB_V1)
        {
           transfer.backUpColumn = EGS_PWD_COLUMN_BASE_NUM  - 1;
        }
        else if (srcVer == EGS_DB_V2)  //pwd  EGS_DB_V2版本起增加refid字段
        {
           transfer.backUpColumn = EGS_PWD_COLUMN_BASE_NUM;
        }
        else                           //pwd  EGS_DB_V3版本起增加location字段
        {
           transfer.backUpColumn = EGS_PWD_COLUMN_NUM - 1;
        }
        for (i = 0; i < EGS_SUMMARY_COLUMN_NUM; i++)
       {
            memset(transfer.columnValueList[i].columnValue, 0, sizeof(transfer.columnValueList[i].columnValue));
       }
        transfer.total = total;
        transfer.type = EGS_ITEM_TYPE_PWD;

        ret = egsDbTransferToWholeTable(&transfer);
        if(ret == ERROR)
        {
          goto TRANS_FAIL;
        }
    }

    /*face*/
    total = egsFaceListTotalGet();
    logDebug(egsDbLogName, "%s face total=%d.", __FUNCTION__, total);
    if (total > 0)
    {
       if(srcVer == EGS_DB_V1)
       {
           transfer.backUpColumn = EGS_FACE_COLUMN_BASE_NUM  - 1;
       }
       else             //face  EGS_DB_V2版本起增加refid字段
       {
           transfer.backUpColumn = EGS_FACE_COLUMN_NUM  - 1;
       }

       transfer.total = total;
       transfer.type = EGS_ITEM_TYPE_FACE;

        for (i = 0; i < EGS_SUMMARY_COLUMN_NUM; i++)
        {
            memset(transfer.columnValueList[i].columnValue, 0, sizeof(transfer.columnValueList[i].columnValue));
        }
        
       
       ret = egsDbTransferToWholeTable(&transfer);
       if(ret == ERROR)
       {
          goto TRANS_FAIL;
       }
    }

    /*person*/
    total = egsPersonListTotalGet();
    logDebug(egsDbLogName, "%s person total=%d.", __FUNCTION__, total);
    if (total > 0)
    {
        transfer.backUpColumn = EGS_PERSON_COLUMN_NUM - 1;    //person  数据库未更新字段
        transfer.total = total;
        transfer.type = EGS_ITEM_TYPE_PERSON;
        
        for (i = 0; i < EGS_SUMMARY_COLUMN_NUM; i++)
        {
            memset( transfer.columnValueList[i].columnValue, 0, sizeof(transfer.columnValueList[i].columnValue));
        }
        
        ret = egsDbTransferToWholeTable(&transfer);
        if(ret == ERROR)
        {
          goto TRANS_FAIL;
        }
    }

    /*qrcode*/
    total = egsQrCodeListTotalGet();
    logDebug(egsDbLogName, "%s qrcode total=%d.", __FUNCTION__, total);
    if (total > 0)
    {
        transfer.backUpColumn  = EGS_QRCODE_COLUMN_NUM  - 1;    //qrcode  数据库未更新字段
        transfer.total = total;
        transfer.type = EGS_ITEM_TYPE_QRCODE;
        
        for (i = 0; i < EGS_SUMMARY_COLUMN_NUM; i++)
        {
            memset( transfer.columnValueList[i].columnValue, 0, sizeof(transfer.columnValueList[i].columnValue));
        }
        
        ret = egsDbTransferToWholeTable(&transfer);
        if(ret == ERROR)
        {
          goto TRANS_FAIL;
        }
    }

    /*egsSummary*/

    total = egsSummaryListTotalGet(); 
    logDebug(egsDbLogName, "%s summary total=%d.", __FUNCTION__, total);
    if (total > 0)
    {

        if(srcVer == EGS_DB_V5)
        {
            transfer.backUpColumn = EGS_COLUMN_BASE_NUM - 1; 
        }
        else if(srcVer == EGS_DB_V6)
        {
            transfer.backUpColumn = EGS_SUMMARY_COLUMN_NUM_V6 - 1; 
        }
        else
        {
            transfer.backUpColumn = EGS_SUMMARY_COLUMN_NUM - 1; 
        }

        transfer.total = total;
        transfer.type = EGS_ITEM_TYPE_SUMMARY; 

        for (i = 0; i < transfer.backUpColumn + 1; i++)
        {
            memset( transfer.columnValueList[i].columnValue, 0, sizeof(transfer.columnValueList[i].columnValue));
        }

        ret = egsDbTransferToWholeTable(&transfer);
        if(ret == ERROR)
        {
            goto TRANS_FAIL;
        }
    }

    /*profile*/
    total = egsProfileListTotalGet();
    logDebug(egsDbLogName, "%s profile total=%d.", __FUNCTION__, total);
    if (total > 0)
    {        
        uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_TYPE);
        uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ISSUING);
        uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_NAME);
        uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_DATE);
        uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_STIME);
        uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_ETIME);
        uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_SOURCE);
        uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PROFILE_REF_ID);
        transfer.column = EGS_PROFILE_COLUMN_NUM-1;
        transfer.tableName = EGS_PROFILE_TABLE_NAME_STR;

        if(srcVer == EGS_DB_V1)
        {
           transfer.backUpColumn = EGS_PROFILE_COLUMN_BASE_NUM  - 1;
        }
        else                 //profile EGS_DB_V2版本起增加refid字段
        {
           transfer.backUpColumn = EGS_PROFILE_COLUMN_NUM  - 1;
        }

         for (i = 0; i < EGS_SUMMARY_COLUMN_NUM; i++)
        {
            memset(transfer.columnValueList[i].columnValue, 0, sizeof(transfer.columnValueList[i].columnValue));
        }
        
        transfer.total = total;
        transfer.findMap = FALSE;
        transfer.type = EGS_ITEM_TYPE_PROFILE;
        
        ret = egsDbTransferToWholeTable(&transfer);
        if(ret == ERROR)
        {
          goto TRANS_FAIL;
        }

    }



TRANS_FAIL:
    if (backDbPtr)
    {
        sDbClose(backDbPtr);
    }

    uFree(columnValueList);
    if (ret == OK)
    {
        char filePath[FILE_PATH_LEN_MAX];
        char cmd[FILE_PATH_LEN_MAX*2];

        sDbClose(sDbPtr);
        sDbPtr = NULL;
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_EGS, STORAGE_IOCTL_DELETE, NULL);
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_EGS_BACK, STORAGE_IOCTL_FILE_PATH_GET, filePath);
        sprintf(cmd, "mv %s/%s %s/%s", filePath, SDEV_DB_FILE_EGS_BACK, filePath, SDEV_DB_FILE_EGS);
        vSystem(cmd);
        sDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_EGS);
        logInfo(egsDbLogName, "%s: success.", __FUNCTION__);
    }
    else 
    {
        sIoctl(SDEV_ETC_DEFALUT_DATA_NAME, SDEV_DB_FILE_EGS_BACK, STORAGE_IOCTL_DELETE, NULL);
        logError(egsDbLogName, "%s: failed.", __FUNCTION__);
    }

    return ret;
}

STATIC void *egsDbTransferProcess(void* args)
{
    int32_t srcVer = 0;

    if (!args)
    {
        return ;
    }
    srcVer =  *(int32_t *)args;
    logDebug(egsDbLogName, "%s transfer start srcVer:%d", __FUNCTION__, srcVer);
    if (egsDbTransfer(srcVer) != OK)
    {
        logError(egsDbLogName, "%s transfer failed.", __FUNCTION__);
    }
    pthread_exit(NULL);
    return ;
}

STATIC void egsDbCompatibleProcess()
{
    char cmdStr[FILE_NAME_LEN_MAX] = {0};
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;
    int32_t i = 0;
    static int32_t srcVer = EGS_DB_LATEST_VERSION;

    logInfo(egsDbLogName, "%s start.", __FUNCTION__);

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logError(egsDbLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return ;
    }

    sprintf(cmdStr, "SELECT * FROM %s where 1=0", EGS_TABLE_NAME_STR);
    status = sDbExec(sDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        //sprintf(cmdStr, "select name from sqlite_master where type ='table'");
        sprintf(cmdStr, "SELECT %s FROM %s LIMIT 1", EGS_ITEM_PERSON_LOCATION, EGS_PWD_TABLE_NAME_STR);
        status = sDbExec(sDbPtr, cmdStr, searchResult);
        if (OK != status)
        {
            logError(egsDbLogName, "%s: sDbExec cmdStr[%s] error %s.", 
                __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
            sDbFreeResult(sDbPtr, (sDbResult_t*)searchResult);

            memset(cmdStr, 0, sizeof(cmdStr));
            sprintf(cmdStr, "SELECT %s FROM %s LIMIT 1", EGS_ITEM_PERSON_REF_ID, EGS_PWD_TABLE_NAME_STR);
            status = sDbExec(sDbPtr, cmdStr, searchResult);
            if (OK != status)
            {

                logError(egsDbLogName, "%s: sDbExec cmdStr[%s] error %s.", 
                    __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
                srcVer = EGS_DB_V1;
            }
            else
            {
                srcVer = EGS_DB_V2;
            }
        }
        else
        {
            sDbFreeResult(sDbPtr, (sDbResult_t*)searchResult);
            memset(cmdStr, 0, sizeof(cmdStr));
            sprintf(cmdStr, "SELECT %s FROM %s LIMIT 1", EGS_ITEM_QRCODE_CARDNUMBER, EGS_QRCODE_TABLE_NAME_STR);
            status = sDbExec(sDbPtr, cmdStr, searchResult);
            if (OK != status)
            {
            
                logError(egsDbLogName, "%s: sDbExec cmdStr[%s] error %s.", 
                    __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
                srcVer = EGS_DB_V3;
            }
            else
            {
                srcVer = EGS_DB_V4;
            }
        }
    }
    else
    {
        sDbFreeResult(sDbPtr, (sDbResult_t*)searchResult);
        memset(cmdStr, 0, sizeof(cmdStr));
        sprintf(cmdStr, "SELECT %s FROM %s LIMIT 1", EGS_ITEM_PERSON_BLUETOOTH_USR_ID, EGS_TABLE_NAME_STR);
        status = sDbExec(sDbPtr, cmdStr, searchResult);
        if (OK != status)
        {
        
            logError(egsDbLogName, "%s: sDbExec cmdStr[%s] error %s.", 
                __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
            srcVer = EGS_DB_V5;
        }
        else
        {
            sDbFreeResult(sDbPtr, (sDbResult_t*)searchResult);
            // 蓝牙字段存在，再检测楼层权限字段
            memset(cmdStr, 0, sizeof(cmdStr));
            sprintf(cmdStr, "SELECT %s FROM %s LIMIT 1", EGS_ITEM_PERSON_FLOOR_ACCESS, EGS_TABLE_NAME_STR);
            status = sDbExec(sDbPtr, cmdStr, searchResult);
            if (OK != status)
            {
                logError(egsDbLogName, "%s: sDbExec cmdStr[%s] error %s.", 
                    __FUNCTION__, cmdStr, searchResult->erroMsg ? searchResult->erroMsg : "");
                srcVer = EGS_DB_V6;  // 楼层权限字段不存在 → V6
            }
            else
            {
                srcVer = EGS_DB_V7;  // 楼层权限字段存在 → V7
            }
        }
    }

    if (EGS_DB_LATEST_VERSION != srcVer)
    {
        logDebug(egsDbLogName, "%s: egs.db need transfer, srcVer:%d, latest version:%d\n", __FUNCTION__, srcVer, EGS_DB_LATEST_VERSION);
        pthread_create(&gEgsDbTranferThread, NULL, egsDbTransferProcess, (void *)&srcVer);
        pthread_detach(gEgsDbTranferThread); 
    }

    egsSearchResultFree(searchResult);

    return ;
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

    /**/
    rc = sqlite3_exec(db, DB_CREATE_ACCESS_TABLE, NULL, NULL, &errmsg);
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
        egsSummaryInfoInit();
        egsProfileListInit();
    }
    else
    {
        sDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_EGS);
        if (sDbPtr)
        {
            egsDbCompatibleProcess();
        }
    }
    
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

sDbResult_t *egsDbInfoGet(char *searchType, char *searchValue)
{
    searchInfo_t searchInfo;
    sDbResult_t *searchResult = NULL;
    status_t status = ERROR;
    uint64_t value = 0;

    if(NULL == searchType || NULL == searchValue)
    {
        logError(egsDbLogName, "%s: Invalid searchType or searchValue", __FUNCTION__);
        return NULL;
    }

    logInfo(egsDbLogName, "%s: start search %s='%s'", __FUNCTION__, searchType, searchValue);

    memset(&searchInfo, 0, sizeof(searchInfo_t));
    searchInfo.type = TYPE_EQUAL;
    uStrSafeCopy(searchInfo.targetColumn, MAX_DB_ITEM_LEN, "*");
    uStrSafeCopy(searchInfo.column, MAX_DB_ITEM_LEN, searchType);
    snprintf(searchInfo.columnValue, URL_LEN_MAX, "%s", searchValue);
    searchResult = (sDbResult_t *)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logError(egsDbLogName, "%s: Failed to allocate memory for searchResult", __FUNCTION__);
        return NULL;
    }

    status = sDbSearch(sDbPtr, EGS_TABLE_NAME_STR, &searchInfo, searchResult);
    if (OK != status)
    {
        logError(egsDbLogName, "%s: sDbSearch error '%s'.", __FUNCTION__, 
            searchResult->erroMsg ? searchResult->erroMsg : "param invalid");
        egsSearchResultFree(searchResult);
        return NULL;
    }

    if (0 == searchResult->row)
    {
        logInfo(egsDbLogName, "%s: No results found for %s='%s'", __FUNCTION__, searchType, searchValue);
        egsSearchResultFree(searchResult);
        return NULL;
    }

    return searchResult;
}