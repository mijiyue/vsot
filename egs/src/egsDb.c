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

STATIC status_t egsDbTableInit(const char *fileName);

int32_t egsDeleteDatabase()
{
    if (sDbPtr)
    {
        sDbClose(sDbPtr);
        sDbPtr = NULL;
    }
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
        logError(egsDbLogName, "%s error.", __FUNCTION__);
        sDbEndTransaction(sDbPtr);
        return IM_TABLE_ERROR;
    }   
    sDbEndTransaction(sDbPtr);
    return IM_TABLE_SUCCESS;
}

STATIC status_t egsDbTransfer(egsVersion_e srcVer)
{
    int32_t ret,total,i,j,result=OK;
    sDB *backDbPtr = NULL;
    sDbResult_t *searchResult = NULL;
    int32_t column = 0;
    columnValue_t *columnValueList = NULL;

    logInfo(egsDbLogName, "%s start srcVer=%d.", __FUNCTION__, srcVer);

    ret = egsDbTableInit(SDEV_DB_FILE_EGS_BACK);
    if (ret == ERROR)
    {
        logError(egsDbLogName, "%s %s init error.", __FUNCTION__, SDEV_DB_FILE_EGS_BACK);
        return ERROR;
    }
    backDbPtr = sDbOpen(SDEV_TAB_LOCAL_NAME, SDEV_DB_FILE_EGS_BACK);

    columnValueList = (columnValue_t *)uMalloc(20 * sizeof(columnValue_t));
    if (NULL == columnValueList)
    {
        logError(egsDbLogName, "columnValueList uMalloc error.");
        return ERROR;
    }
    
    if(srcVer == EGS_DB_V1)
    {
        /*card*/
        total = egsCardListTotalGet();
        logDebug(egsDbLogName, "%s card total=%d.", __FUNCTION__, total);
        if (total > 0)
        {
            uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_TYPE);
            uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_STATUS);
            uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_ISSUING);
            uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_TIMES);
            uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_RELAY);
            uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_PROFILE);
            uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_CARDID);
            uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_NAME);
            uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_SOURCE);
            uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_CARD_REF_ID);
            column = EGS_CARD_COLUMN_NUM-1;

            i = 0;
            while(i < total)
            {
                searchResult = egsCardInfoSearch(100, i);
                if (searchResult)
                {
                    logDebug(egsDbLogName, "%s card row=%d,column=%d.", __FUNCTION__, searchResult->row, searchResult->column);
                    if (searchResult->row <= 0)
                    {
                        logError(egsDbLogName, "%s: card search row failed.", __FUNCTION__);
                        egsSearchResultFree(searchResult);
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
                        ret = sDbAddRow(backDbPtr, EGS_CARD_TABLE_NAME_STR, column, columnValueList);
                        if (ret < 0)
                        {
                            logError(egsDbLogName, "%s: card sDbAddRow error.", __FUNCTION__);
                            egsSearchResultFree(searchResult);
                            result = ERROR;
                            goto TRANS_FAIL;
                        }
                    }
                    i+=searchResult->row;
                    egsSearchResultFree(searchResult);
                }
                else
                {
                    logError(egsDbLogName, "%s: card search error.", __FUNCTION__);
                    result = ERROR;
                    goto TRANS_FAIL;
                }
            }
        }

        /*pwd*/
        total = egsPwdListTotalGet();
        logDebug(egsDbLogName, "%s pwd total=%d.", __FUNCTION__, total);
        if (total > 0)
        {
            uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TYPE);
            uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_STATUS);
            uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_ISSUING);
            uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TIMES);
            uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_RELAY);
            uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PROFILE);
            uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NAME);
            uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
            uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
            uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_SOURCE);
            uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_REF_ID);
            uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_LOCATION);
            column = EGS_PWD_COLUMN_NUM-1;
            
            i = 0;
            while(i < total)
            {
                searchResult = egsPwdInfoSearch(100, i);
                if (searchResult)
                {
                    logDebug(egsDbLogName, "%s pwd row=%d,column=%d.", __FUNCTION__, searchResult->row, searchResult->column);
                    if (searchResult->row <= 0)
                    {
                        logError(egsDbLogName, "%s: pwd search row failed.", __FUNCTION__);
                        egsSearchResultFree(searchResult);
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
                        ret = sDbAddRow(backDbPtr, EGS_PWD_TABLE_NAME_STR, column, columnValueList);
                        if (ret < 0)
                        {
                            logError(egsDbLogName, "%s: pwd sDbAddRow failed.", __FUNCTION__);
                            egsSearchResultFree(searchResult);
                            result = ERROR;
                            goto TRANS_FAIL;
                        }
                    }
                    i+=searchResult->row;
                    egsSearchResultFree(searchResult);
                }
                else
                {
                    logError(egsDbLogName, "%s: pwd search error.", __FUNCTION__);
                    result = ERROR;
                    goto TRANS_FAIL;
                }
            }
        }

        /*face*/
        total = egsFaceListTotalGet();
        logDebug(egsDbLogName, "%s face total=%d.", __FUNCTION__, total);
        if (total > 0)
        {
            uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_STATUS);
            uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_ISSUING);
            uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_TIMES);
            uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_RELAY);
            uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_PROFILE);
            uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_FACEID);
            uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_PICTURE);
            uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_FEATURE);
            uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_NAME);
            uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_SOURCE);
            uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_FACE_REF_ID);
            column = EGS_FACE_COLUMN_NUM-1;

            i = 0;
            while(i < total)
            {
                searchResult = egsFaceInfoSearch(100, i);
                if (searchResult)
                {
                    logDebug(egsDbLogName, "%s face row=%d,column=%d.", __FUNCTION__, searchResult->row, searchResult->column);
                    if (searchResult->row <= 0)
                    {
                        logError(egsDbLogName, "%s: face search row failed.", __FUNCTION__);
                        egsSearchResultFree(searchResult);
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
                        ret = sDbAddRow(backDbPtr, EGS_FACE_TABLE_NAME_STR, column, columnValueList);
                        if (ret < 0)
                        {
                            logError(egsDbLogName, "%s: face sDbAddRow failed.", __FUNCTION__);
                            egsSearchResultFree(searchResult);
                            result = ERROR;
                            goto TRANS_FAIL;
                        }
                    }
                    i+=searchResult->row;
                    egsSearchResultFree(searchResult);
                }
                else
                {
                    logError(egsDbLogName, "%s: face search error.", __FUNCTION__);
                    result = ERROR;
                    goto TRANS_FAIL;
                }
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
            column = EGS_PROFILE_COLUMN_NUM-1;

            i = 0;
            while(i < total)
            {
                searchResult = egsProfileInfoSearch(100, i);
                if (searchResult)
                {
                    logDebug(egsDbLogName, "%s profile row=%d,column=%d.", __FUNCTION__, searchResult->row, searchResult->column);
                    if (searchResult->row <= 0)
                    {
                        logError(egsDbLogName, "%s: profile search row failed.", __FUNCTION__);
                        egsSearchResultFree(searchResult);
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
                        ret = sDbAddRow(backDbPtr, EGS_PROFILE_TABLE_NAME_STR, column, columnValueList);
                        if (ret < 0)
                        {
                            logError(egsDbLogName, "%s: profile sDbAddRow failed.", __FUNCTION__);
                            egsSearchResultFree(searchResult);
                            result = ERROR;
                            goto TRANS_FAIL;
                        }
                    }
                    i+=searchResult->row;
                    egsSearchResultFree(searchResult);
                }
                else
                {
                    logError(egsDbLogName, "%s: profile search error.", __FUNCTION__);
                    result = ERROR;
                    goto TRANS_FAIL;
                }
            }
        }

        /*person*/
        total = egsPersonListTotalGet();
        logDebug(egsDbLogName, "%s person total=%d.", __FUNCTION__, total);
        if (total > 0)
        {
            uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_REF_ID);
            uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_NAME);
            uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ISSUING);
            uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PERSON_ADDRESS);
            column = EGS_PERSON_COLUMN_NUM-1;
        
            i = 0;
            while(i < total)
            {
                searchResult = egsPersonInfoSearch(100, i);
                if (searchResult)
                {
                    logDebug(egsDbLogName, "%s person row=%d,column=%d.", __FUNCTION__, searchResult->row, searchResult->column);
                    if (searchResult->row <= 0)
                    {
                        logError(egsDbLogName, "%s: person search row failed.", __FUNCTION__);
                        egsSearchResultFree(searchResult);
                        result = ERROR;
                        goto TRANS_FAIL;
                    }
                    
                    for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                    {
                        uStrSafeCopy(columnValueList[0].columnValue, URL_LEN_MAX, searchResult->result[j+1]);
                        uStrSafeCopy(columnValueList[1].columnValue, URL_LEN_MAX, searchResult->result[j+2]);
                        uStrSafeCopy(columnValueList[2].columnValue, URL_LEN_MAX, searchResult->result[j+3]);
                        uStrSafeCopy(columnValueList[3].columnValue, URL_LEN_MAX, searchResult->result[j+4]);
                        ret = sDbAddRow(backDbPtr, EGS_PERSON_TABLE_NAME_STR, column, columnValueList);
                        if (ret < 0)
                        {
                            logError(egsDbLogName, "%s: person sDbAddRow failed.", __FUNCTION__);
                            egsSearchResultFree(searchResult);
                            result = ERROR;
                            goto TRANS_FAIL;
                        }
                    }
                    i+=searchResult->row;
                    egsSearchResultFree(searchResult);
                }
                else
                {
                    logError(egsDbLogName, "%s: person search error.", __FUNCTION__);
                    result = ERROR;
                    goto TRANS_FAIL;
                }
            }
        }

        /*qrcode*/
        total = egsQrCodeListTotalGet();
        logDebug(egsDbLogName, "%s qrcode total=%d.", __FUNCTION__, total);
        if (total > 0)
        {
            uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_REF_ID);
            uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_CARDNUMBER);
            uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_ISSUING);
            column = EGS_QRCODE_COLUMN_NUM-1;

            i = 0;
            while(i < total)
            {
                searchResult = egsQrCodeInfoSearch(100, i);
                if (searchResult)
                {
                    logDebug(egsDbLogName, "%s qrcode row=%d,column=%d.", __FUNCTION__, searchResult->row, searchResult->column);
                    if (searchResult->row <= 0)
                    {
                        logError(egsDbLogName, "%s: qrcode search row failed.", __FUNCTION__);
                        egsSearchResultFree(searchResult);
                        result = ERROR;
                        goto TRANS_FAIL;
                    }

                    for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                    {
                        uStrSafeCopy(columnValueList[0].columnValue, URL_LEN_MAX, searchResult->result[j+1]);
                        uStrSafeCopy(columnValueList[1].columnValue, URL_LEN_MAX, searchResult->result[j+2]);
                        uStrSafeCopy(columnValueList[2].columnValue, URL_LEN_MAX, searchResult->result[j+3]);
                        ret = sDbAddRow(backDbPtr, EGS_QRCODE_TABLE_NAME_STR, column, columnValueList);
                        if (ret < 0)
                        {
                            logError(egsDbLogName, "%s: qrcode sDbAddRow failed.", __FUNCTION__);
                            egsSearchResultFree(searchResult);
                            result = ERROR;
                            goto TRANS_FAIL;
                        }
                    }
                    i+=searchResult->row;
                    egsSearchResultFree(searchResult);
                }
                else
                {
                    logError(egsDbLogName, "%s: qrcode search error.", __FUNCTION__);
                    result = ERROR;
                    goto TRANS_FAIL;
                }
            }
        }
    }
    else if(srcVer == EGS_DB_V2)
    {
        total = egsPwdListTotalGet();
        logDebug(egsDbLogName, "%s pwd total=%d.", __FUNCTION__, total);
        if (total > 0)
        {
            uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TYPE);
            uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_STATUS);
            uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_ISSUING);
            uStrSafeCopy(columnValueList[3].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_TIMES);
            uStrSafeCopy(columnValueList[4].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_RELAY);
            uStrSafeCopy(columnValueList[5].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PROFILE);
            uStrSafeCopy(columnValueList[6].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NAME);
            uStrSafeCopy(columnValueList[7].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_NUMBER);
            uStrSafeCopy(columnValueList[8].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_PWD);
            uStrSafeCopy(columnValueList[9].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_SOURCE);
            uStrSafeCopy(columnValueList[10].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_REF_ID);
            uStrSafeCopy(columnValueList[11].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_PWD_LOCATION);
            column = EGS_PWD_COLUMN_NUM-1;
            
            i = 0;
            while(i < total)
            {
                searchResult = egsPwdInfoSearch(100, i);
                if (searchResult)
                {
                    logDebug(egsDbLogName, "%s pwd row=%d,column=%d.", __FUNCTION__, searchResult->row, searchResult->column);
                    if (searchResult->row <= 0)
                    {
                        logError(egsDbLogName, "%s: pwd search row failed.", __FUNCTION__);
                        egsSearchResultFree(searchResult);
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
                        uStrSafeCopy(columnValueList[10].columnValue, URL_LEN_MAX, searchResult->result[j+11]);
                        ret = sDbAddRow(backDbPtr, EGS_PWD_TABLE_NAME_STR, column, columnValueList);
                        if (ret < 0)
                        {
                            logError(egsDbLogName, "%s: pwd sDbAddRow failed.", __FUNCTION__);
                            egsSearchResultFree(searchResult);
                            result = ERROR;
                            goto TRANS_FAIL;
                        }
                    }
                    i+=searchResult->row;
                    egsSearchResultFree(searchResult);
                }
                else
                {
                    logError(egsDbLogName, "%s: pwd search error.", __FUNCTION__);
                    result = ERROR;
                    goto TRANS_FAIL;
                }
            }
        }
    }
    else if(srcVer == EGS_DB_V4)
    {
        total = egsQrCodeListTotalGet();
        logDebug(egsDbLogName, "%s qrcode total=%d.", __FUNCTION__, total);
        if (total > 0)
        {
            uStrSafeCopy(columnValueList[0].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_REF_ID);
            uStrSafeCopy(columnValueList[1].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_CARDNUMBER);
            uStrSafeCopy(columnValueList[2].columnName, MAX_DB_ITEM_LEN, EGS_ITEM_QRCODE_ISSUING);
            column = EGS_QRCODE_COLUMN_NUM-1;

            i = 0;
            while(i < total)
            {
                searchResult = egsQrCodeInfoSearch(100, i);
                if (searchResult)
                {
                    logDebug(egsDbLogName, "%s qrcode row=%d,column=%d.", __FUNCTION__, searchResult->row, searchResult->column);
                    if (searchResult->row <= 0)
                    {
                        logError(egsDbLogName, "%s: qrcode search row failed.", __FUNCTION__);
                        egsSearchResultFree(searchResult);
                        result = ERROR;
                        goto TRANS_FAIL;
                    }

                    for (j = searchResult->column; j < (searchResult->row+1)*(searchResult->column); j+=searchResult->column)
                    {
                        uStrSafeCopy(columnValueList[0].columnValue, URL_LEN_MAX, searchResult->result[j+1]);
                        uStrSafeCopy(columnValueList[1].columnValue, URL_LEN_MAX, searchResult->result[j+2]);
                        uStrSafeCopy(columnValueList[2].columnValue, URL_LEN_MAX, searchResult->result[j+3]);
                        ret = sDbAddRow(backDbPtr, EGS_QRCODE_TABLE_NAME_STR, column, columnValueList);
                        if (ret < 0)
                        {
                            logError(egsDbLogName, "%s: qrcode sDbAddRow failed.", __FUNCTION__);
                            egsSearchResultFree(searchResult);
                            result = ERROR;
                            goto TRANS_FAIL;
                        }
                    }
                    i+=searchResult->row;
                    egsSearchResultFree(searchResult);
                }
                else
                {
                    logError(egsDbLogName, "%s: qrcode search error.", __FUNCTION__);
                    result = ERROR;
                    goto TRANS_FAIL;
                }
            }
        }
    }

TRANS_FAIL:
    if (backDbPtr)
    {
        sDbClose(backDbPtr);
    }

    uFree(columnValueList);
    if (result == OK)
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

    return result;
}

STATIC void egsDbCompatibleProcess()
{
    char cmdStr[FILE_NAME_LEN_MAX] = {0};
    status_t status = ERROR;
    sDbResult_t *searchResult = NULL;
    int32_t i = 0;
    int32_t srcVer = EGS_DB_V3;

    logInfo(egsDbLogName, "%s start.", __FUNCTION__);

    searchResult = (sDbResult_t*)uMalloc(sizeof(sDbResult_t));
    if (NULL == searchResult)
    {
        logError(egsDbLogName, "%s: searchResult uMalloc error.", __FUNCTION__);
        return ;
    }

    //sprintf(cmdStr, "select name from sqlite_master where type ='table'");
    sprintf(cmdStr, "SELECT %s FROM %s LIMIT 1", EGS_ITEM_PWD_LOCATION, EGS_PWD_TABLE_NAME_STR);
    status = sDbExec(sDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
        logError(egsDbLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        sDbFreeResult(sDbPtr, (sDbResult_t*)searchResult);

        memset(cmdStr, 0, sizeof(cmdStr));
        sprintf(cmdStr, "SELECT %s FROM %s LIMIT 1", EGS_ITEM_PWD_REF_ID, EGS_PWD_TABLE_NAME_STR);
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

        if (egsDbTransfer(srcVer) != OK)
        {
            logError(egsDbLogName, "%s transfer failed.", __FUNCTION__);
        }
    }

    memset(cmdStr, 0, sizeof(cmdStr));
    sprintf(cmdStr, "SELECT %s FROM %s LIMIT 1", EGS_ITEM_QRCODE_CARDNUMBER, EGS_QRCODE_TABLE_NAME_STR);
    status = sDbExec(sDbPtr, cmdStr, searchResult);
    if (OK != status)
    {
    
        logError(egsDbLogName, "%s: sDbExec cmdStr[%s] error %s.", 
            __FUNCTION__, cmdStr, searchResult->erroMsg?searchResult->erroMsg:"");
        srcVer = EGS_DB_V1;
    }
    else
    {
        srcVer = EGS_DB_V4;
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

    /*face*/
    rc = sqlite3_exec(db, DB_CREATE_ACCESS_FACE_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(egsDbLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }

    /*person*/
    rc = sqlite3_exec(db, DB_CREATE_ACCESS_PERSON_TABLE, NULL, NULL, &errmsg);
    if (rc != SQLITE_OK)
    {
        logInfo(egsDbLogName, "%s: cmdStr[%s] error '%s'.", 
            __FUNCTION__, cmdStr, NULL==errmsg?"":errmsg);
        sqlite3_free(errmsg);
    }

    /*qrcode*/
    rc = sqlite3_exec(db, DB_CREATE_ACCESS_QRCODE_TABLE, NULL, NULL, &errmsg);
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


