#include "egsDbApi.h"
#include "egsApi.h"
#include "egsMain.h"
#include "logApi.h"
#include "uString.h"
#include "egsUtils.h"
#include "osaSystem.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

STATIC char *egsUtilsLogName = "egs.utils";

/**
 * @brief 保存图片到指定目录，文件名根据时间自动生成
 * @param data  图片内容
 * @param dataSize  图片大小
 * @param savePath  保存路径
 * @param fullName  返回保存的完整路径包括名字
 * @return OK/ERROR 
 */
status_t egsPicSave(char *data, int32_t dataSize, char *savePath, char *fullName)
{
    char fullPath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    FILE *file = NULL;
    char timeStr[64];
    time_t now;
    struct tm tmNow;
    int32_t size = 0;

    if (0 != access(savePath, 0))
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mkdir -p %s", savePath);
        vSystem(cmd);
        logInfo(egsUtilsLogName, "%s creat %s !\n", __FUNCTION__, savePath);
    }
    
    time(&now);
    localtime_r(&now, &tmNow);
    memset(&timeStr, 0, sizeof(timeStr));
    strftime(timeStr, sizeof(timeStr), "%Y%m%d%H%M%S", &tmNow);

    memset(fullPath, 0, sizeof(fullPath));
    sprintf(fullPath, "%s/%s.jpg", savePath, timeStr);
    file = fopen(fullPath, "w+");
    if (file == NULL)
    {
        logError(egsUtilsLogName, "%s: file[%s] open error.", __FUNCTION__, fullPath);
        return ERROR;
    }
    
    size = fwrite(data, 1, dataSize, file);
    if (size != dataSize)
    {
        logError(egsUtilsLogName, "%s: write file size error.", __FUNCTION__);
        fclose(file);
        remove(fullPath);
        return ERROR;
    }

    fsync(fileno(file));

    fclose(file);

    if (fullName)
    {
        strcpy(fullName, fullPath);
    }
    return OK;
}

status_t egsIdentityPictureSave(idCardInfo_t *info)
{
    char fullPath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    
    if (NULL == info)
    {
        logError(egsUtilsLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    logDebug(egsUtilsLogName, "%s ", __FUNCTION__);
    
    if (0 != access(EGS_PICTURE_LOGS_SUCCESS_FACE_PATH, 0))
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mkdir -p %s", EGS_PICTURE_LOGS_SUCCESS_FACE_PATH);
        vSystem(cmd);
        logInfo(egsUtilsLogName, "%s creat %s !\n", __FUNCTION__, EGS_PICTURE_LOGS_SUCCESS_FACE_PATH);
    }

    memset(fullPath, 0, sizeof(fullPath));
    sprintf(fullPath, "%s/%s.jpg", EGS_PICTURE_LOGS_SUCCESS_FACE_PATH, info->IDCardNumber);
    if (0 == access(fullPath, 0))
    {
        remove(info->PicPath);
        logInfo(egsUtilsLogName, "%s: file already exist.", __FUNCTION__);
        return OK;
    }
    
    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "mv %s %s", info->PicPath, EGS_PICTURE_LOGS_SUCCESS_FACE_PATH);
    vSystem(cmd);
    return OK;
}

status_t egsIdentityInfoSave(idCardInfo_t *info)
{
    FILE *file = NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    int32_t offset;
    char data[1024];
    
    if (NULL == info)
    {
        logError(egsUtilsLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }

    logDebug(egsUtilsLogName, "%s ", __FUNCTION__);
    
    memset(fullPath, 0, sizeof(fullPath));
    sprintf(fullPath, "%s/%s_%s", EGS_IDENTITY_PATH, info->Name, info->IDCardNumber);
    if (0 == access(fullPath, 0))
    {
        remove(info->PicPath);
        logInfo(egsUtilsLogName, "%s: file already exist.", __FUNCTION__);
        return OK;
    }

    logDebug(egsUtilsLogName, "%s creat %s !\n", __FUNCTION__, fullPath);
    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "mkdir -p %s", fullPath);
    vSystem(cmd);
    
    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "mv %s %s", info->PicPath, fullPath);
    vSystem(cmd);

    offset = strlen(fullPath);
    sprintf(fullPath+offset, "/%s.txt", info->IDCardNumber);
    printf("->>> %s fullPath=%s\n", __FUNCTION__, fullPath);

    file = fopen(fullPath, "w+");
    if (file == NULL)
    {
        logError(egsUtilsLogName, "%s: file[%s] open error.", __FUNCTION__, fullPath);
        return ERROR;
    }

    offset = sprintf(data, "IDCardNumber:%s\n", info->IDCardNumber);
    fwrite(data, 1, offset, file);
    offset = sprintf(data, "Name:%s\n", info->Name);
    fwrite(data, 1, offset, file);
    offset = sprintf(data, "National:%s\n", info->National);
    fwrite(data, 1, offset, file);
    offset = sprintf(data, "Address:%s\n", info->Address);
    fwrite(data, 1, offset, file);
    offset = sprintf(data, "Birthday:%s\n", info->Birthday);
    fwrite(data, 1, offset, file);
    offset = sprintf(data, "Gender:%s\n", info->Gender);
    fwrite(data, 1, offset, file);
    offset = sprintf(data, "Maker:%s\n", info->Maker);
    fwrite(data, 1, offset, file);
    offset = sprintf(data, "StartDate:%s\n", info->StartDate);
    fwrite(data, 1, offset, file);
    offset = sprintf(data, "EndDate:%s\n", info->EndDate);
    fwrite(data, 1, offset, file);

    fclose(file);
    return OK;
}

const char *egsProfileTypeStrGet(egsProfileRepeatType_e type)
{
    switch(type)
    {
        case EGS_PROFILE_REPAT_NONE:       return "None";
        case EGS_PROFILE_REPAT_DAILY:      return "Daily";
        case EGS_PROFILE_REPAT_WEEKLY:     return "Weekly";
        case EGS_PROFILE_REPAT_MONTHLY:    return "Monthly";
        default:                           return "Repeat Type Unknown";
    }    
}

int32_t egsProfileTypeValueGet(char *type)
{
    if (strcmp(type, "None") == 0)
    {
        return EGS_PROFILE_REPAT_NONE;
    }
    else if (strcmp(type, "Monthly") == 0)
    {
        return EGS_PROFILE_REPAT_MONTHLY;
    }
    else if (strcmp(type, "Weekly") == 0)
    {
        return EGS_PROFILE_REPAT_WEEKLY;
    }
    else
    {
        return EGS_PROFILE_REPAT_DAILY;
    }
}

const char *egsPwdTypeStrGet(egsPwdType_e type)
{
    switch(type)
    {
        case EGS_PWD_NONE:                return "None";
        case EGS_PWD_LOCAL:               return "Local";
        case EGS_PWD_REMOTE:              return "Remote";
        case EGS_PWD_LOCAL_AND_REMOTE:    return "Local & Remote";
        default:                          return "Passowrd Type Unknown";
    }    
}

int32_t egsPwdTypeValueGet(char *type)
{
    if (TRUE == uStrIsDigit(type)) /* FCMS服务器下发的值为 0/1/2 */
    {
        return atoi(type);
    }

    if (strcasecmp(type, "Remote") == 0)
    {
        return EGS_PWD_REMOTE;
    }
    else if (strcasecmp(type, "Local") == 0)
    {
        return EGS_PWD_LOCAL;
    }
    else
    {
        return EGS_PWD_LOCAL_AND_REMOTE;
    }
}


const char *egsCardTypeStrGet(egsCardType_e type)
{
    switch(type)
    {
        case EGS_CARD_NORMAL:           return "Normal";
        case EGS_CARD_ADD:              return "Add";
        case EGS_CARD_DEL:              return "Del";
        default:                        return "Card Type Unknown";
    }    
}

int32_t egsCardTypeValueGet(char *type)
{
    if (strcmp(type, "Add") == 0)
    {
        return EGS_CARD_ADD;
    }
    else if (strcmp(type, "Del") == 0)
    {
        return EGS_CARD_DEL;
    }
    else
    {
        return EGS_CARD_NORMAL;
    }
}

const char *egsTableStatusStrGet(egsTableStatus_e status)
{
    switch(status)
    {
        case EGS_TABLE_DISABLE:             return "Disable";
        case EGS_TABLE_ENABLE:               return "Enable";
        case EGS_TABLE_PERIOD:        return "Period";
        default:                            return "Status Unknown";
    }    
}

int32_t egsTableStatusValueGet(char *status)
{
    if (strcmp(status, "Disable") == 0)
    {
        return EGS_TABLE_DISABLE;
    }
    else if (strcmp(status, "Period") == 0)
    {
        return EGS_TABLE_PERIOD;
    }
    else
    {
        return EGS_TABLE_ENABLE;
    }
}

const char *egsEventToString(egsEventType_e event)
{    
    switch(event)
    {
        case EGS_EVENT_TIMER:        return "timer";
        case EGS_EVENT_DTMF_RECV:    return "dtmf";
        case EGS_EVENT_KEYPAD_INPUT: return "keypad input";
        case EGS_EVENT_CALL_CHANGED: return "call change";
        case EGS_EVENT_CARD_RECV:    return "card";
        case EGS_EVENT_URI_RECV:     return "uri recv";
        case EGS_EVENT_RELAY_OPEN:   return "relay open";
        case EGS_EVENT_RELAY_CLOSE:  return "relay close";
        case EGS_EVENT_FACE_RECV:    return "face";
        case EGS_EVENT_STATUS_UPDATE: return "status update";
        case EGS_EVENT_ACTIVE_URI:    return "Active Uri";
        case EGS_EVENT_IDENTITY_RECV: return "Identity";
        case EGS_EVENT_PWD_RECV:      return "Pwd";
        case EGS_EVENT_QRCODE_RECV:   return "qrCode string";
        case EGS_EVENT_BLUETOOTH_RECV: return "Bluetooth";
        default:  return "invalid event";
    }
}

const char *egsReportToString(egsReportType_e type)
{    
    switch(type)
    {
        case EGS_REPORT_STATUS_UPDATE:        return "status update";
        case EGS_REPORT_KEYPAD_INPUT:         return "keypad input";
        case EGS_REPORT_RELAY_OPEN:           return "relay open";
        case EGS_REPORT_RELAY_CLOSE:          return "relay close";
        case EGS_REPORT_CARD_ADD:             return "card add";
        case EGS_REPORT_CARD_DEL:             return "card del";
        case EGS_REPORT_FACE_ADD:             return "face add";
        case EGS_REPORT_FACE_DEL:             return "face del";
        case EGS_REPORT_CARD_NUMBER_INPUT:    return "cardnumber input";
        default:                              return "invalid report";
    }
}

const char *egsStatusToString(egsStatus_e status)
{    
    switch(status)
    {
        case EGS_STATUS_NORMAL:               return "normal";
        case EGS_STATUS_KEYPAD_INPUT:         return "keypad input";
        case EGS_STATUS_REMOTE_INPUT:         return "remote input";
        case EGS_STATUS_CARD_ADD:             return "card add";
        case EGS_STATUS_CARD_DEL:             return "card del";
        case EGS_STATUS_FACE_ADD:             return "face add";
        case EGS_STATUS_FACE_DEL:             return "face del";
        case EGS_STATUS_CHECK_FACE:           return "check face";
        case EGS_STATUS_CHECK_CARD:           return "check card";
        case EGS_STATUS_CHECK_PWD:            return "check pwd";
        case EGS_STATUS_CHECK_IDENTITY:       return "check identity";
        case EGS_STATUS_CHECK_HEALTHCODE:     return "health code";
        case EGS_STATUS_CARD_INPUT:           return "card number input";
        default:                              return "invalid status";
    }
}

const char *egsTimerTypeToString(egsTimerType_e type)
{    
    switch(type)
    {
        case EGS_TIMER_DTMF_LOCAL:            return "dtmf local";
        case EGS_TIMER_DTMF_REMOTE:           return "dtmf remote";
        case EGS_TIMER_RELAY_OPEN1:           return "relay open1";
        case EGS_TIMER_RELAY_OPEN2:           return "relay open2";
        case EGS_TIMER_DOOR_SENSOR1:          return "door sensor1";
        case EGS_TIMER_DOOR_SENSOR2:          return "door sensor2";
        case EGS_TIMER_CRAD:                  return "card";
        case EGS_TIMER_MULTI_CHECK:           return "multi check";
        default:                              return "invalid type";
    }
}


