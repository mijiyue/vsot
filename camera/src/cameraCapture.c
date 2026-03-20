/**
 * @file CameraCapture.c
 * @brief vSot的图像抓拍模块处理函数
 * @author duanxu 2020-05-07
 */

#include "curl_client.h"
#include "cfmApi.h"
#include "coreBaseDefs.h"
#include "vSotConfigItem.h"
#include "uMap.h"
#include "vSotBaseDefs.h"

#include "cameraMain.h"
#include "cameraConfig.h"
#include "cameraApi.h"
#include "securityApi.h"
#include "egsApi.h"
#include "relayLogs.h"
#include "sysInfoApi.h"
#include "nmApi.h"
#include "uMem.h"
#include "uSocket.h"
#include "cJSON.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <time.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/statvfs.h>
#include <sys/stat.h>
#include <unistd.h>

#define RELAY_PICTURE_USED_SIZE_RATIO       0.8

#define VMD_LOG_JSON_KEY_MAC           "mac"
#define VMD_LOG_JSON_KEY_INDEX         "index"
#define VMD_LOG_JSON_KEY_TYPE          "type"
#define VMD_LOG_JSON_KEY_DESC          "desc"
#define VMD_LOG_JSON_KEY_ALARM_TIME    "alarmTime"

typedef struct
{
    char numer[64];

}captureCallInfo_t;

typedef struct
{
    char input[64];

}captureInputInfo_t;

typedef struct
{
    char relay[128];
}captureRelayInfo_t;

typedef struct
{
    captureTriggerMode_e mode;   /*camera capture 触发类型*/

    union
    {
        captureInputInfo_t inputInfo;
        captureCallInfo_t callInfo;        
        captureRelayInfo_t openInfo;
    }u;

}cameraCaptureInfo_t;

STATIC char *cameraCaptureName = "vsot.cameraCapture";

STATIC uMapString_t cameraCaptureCallStateMap2String[] =
{
    {CALL_STATE_IDLE,         "IDLE"},
    {CALL_STATE_INCOMING,     "INCOMING"},
    {CALL_STATE_PREDIAL,      "DIALING"},
    {CALL_STATE_DIALING,      "DIALING"},
    {CALL_STATE_TRYING,       "TRYING"},
    {CALL_STATE_ALERTING,     "ALERTING"},
    {CALL_STATE_RING,         "RINGING"},
    {CALL_STATE_TALKING,      "TALKING"},
    {CALL_STATE_HOLDING,      "HOLDING"},
    {CALL_STATE_HELD,         "HELD"},
    {CALL_STATE_TRANSFERRING, "TRANSFERRING"},
    {CALL_STATE_ENDING,       "ENDING"},
    {-1, ""},
};

STATIC uMapString_t cameraCaptureModeMap2String[] =
{
    {CAPTURE_TRIGGER_BY_INPUT,    "input"},
    {CAPTURE_TRIGGER_BY_CALL,     "call"},
    {CAPTURE_TRIGGER_BY_HTTPAPI,  "httpApi"},
    {CAPTURE_TRIGGER_BY_VMD,      "vmd"},    
    {CAPTURE_TRIGGER_BY_RELAY,    "relay"},
    {-1, ""}, 
};

STATIC int cameraCaptureSystemPartitionSizeGet(char *path, uint64_t *totalSize, uint64_t *freeSize)
{
    struct statvfs diskInfo;
    uint64_t blocksize = 0;
    int ret = ERROR;
    
    if (NULL == totalSize || NULL == freeSize || NULL == path)
    {
        return ERROR;
    }

    if (0 == access(path, F_OK))
    {
        ret = statvfs(path, &diskInfo);
        if (ret < 0)
        {
            logDebug(cameraCaptureName, "%s  statvfs ret error.", __FUNCTION__);
            return ret;
        }
        
        blocksize = diskInfo.f_bsize;                  //每个block里面包含的字节数
        
        *totalSize = blocksize * diskInfo.f_blocks;    //总的字节数
        *freeSize = blocksize * diskInfo.f_bfree;      //剩余的空间大小
    }
    else
    {
        logDebug(cameraCaptureName, "%s error, %s not exit.", __FUNCTION__, path);

    }

    return ret;
}

STATIC void cameraPhotoTask(int32_t socket)
{
    FILE *file = NULL;
    char filePath[FILE_PATH_LEN_MAX];
    char cmd[FILE_PATH_LEN_MAX];
    char capturePath[64] = {0};
    int Len = 0;
    char extraHeaderInfo[1024] = {0};

    int32_t nums = 0;
    
    nums = sIoctl(CAMERA_CAPTURE_PATH, "*", STORAGE_IOCTL_FILE_TOTAL_GET, NULL);
    if (nums == 0)
    {
        vSotError(cameraCaptureName, "%s:sdcard has no picture.\n",__FUNCTION__);
        HTTP11_RESP_SendMsgHdr(socket, "200 OK", "text/plain", NULL, NULL);
        mtHttpSendMsgBody(socket, "NULL", strlen("NULL")); //返回NULL给前端去处理
        mtHttpSendMsgBody(socket, "0", strlen("0"));
        taskDelay(10);
        appRequestCloseSocket(socket);
        return ;
    }

    sprintf(extraHeaderInfo, "Content-Disposition: attachment; filename=cameraPhoto.tar.gz");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, extraHeaderInfo);

    sIoctl(CAMERA_CAPTURE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, capturePath);
    memset(filePath, 0, sizeof(filePath));
    sprintf(filePath, "%s/cameraPhoto.tar.gz", capturePath);


    memset(cmd, 0, sizeof(cmd));
    sprintf(cmd, "tar -czf %s -C %s .", filePath, capturePath);
    osaSystem(cmd);

    file = fopen(filePath, "r");
    if (file == NULL)
    {
        vSotError(cameraCaptureName, "tar file [ %s ] open error.", filePath);

        mtHttpSendMsgBody(socket, "0", strlen("0"));
        taskDelay(10);

        remove(filePath);
        appRequestCloseSocket(socket);
        return ;
    }

    Len = fread(extraHeaderInfo, 1, 256, file);
    while (Len > 0)
    {
        mtHttpSendMsgBody(socket, extraHeaderInfo, Len);
        Len = fread(extraHeaderInfo, 1, 256, file);
    }

    mtHttpSendMsgBody(socket, "0", strlen("0"));
    taskDelay(10);

    remove(filePath);
    appRequestCloseSocket(socket);
}

status_t cameraPhotoHttpExport(int32_t socket, const char *clientIp, char *query)
{  
    int32_t nums = 0;
    logDebug(cameraCaptureName, "%s photo Export start.", __FUNCTION__);

    if (0 == strcasecmp(query, "type=check"))
    {
        nums = sIoctl(CAMERA_CAPTURE_PATH, "*", STORAGE_IOCTL_FILE_TOTAL_GET, NULL);
        if (nums == 0)
        {
            vSotError(cameraCaptureName, "%s:sdcard has no picture.\n",__FUNCTION__);
            HTTP11_RESP_SendMsgHdr(socket, "200 OK", "text/plain", NULL, NULL);
            mtHttpSendMsgBody(socket, "NULL", strlen("NULL")); //返回NULL给前端去处理
        }
        else
        {
            HTTP11_RESP_SendMsgHdr(socket, "200 OK", "text/plain", NULL, NULL);
            mtHttpSendMsgBody(socket, "OK", strlen("OK")); 
        }
        mtHttpSendMsgBody(socket, "0", strlen("0"));
        taskDelay(10);
        appRequestCloseSocket(socket);
        return OK;
    }
    else
    {
        taskSpawn("tCameraPhoto", 51, 0, 4096, (FUNCPTR)cameraPhotoTask, socket,0,0,0,0,0,0,0,0,0);
    }

    return OK;    
}

STATIC status_t cameraCaptureDataSaveSdProcess(char *devicePath, char *mountPath, char *buffer, int32_t totalLen, char *fileName)
{
    FILE *file = NULL;
    int32_t size = 0;
    char fullPath[128];
    char cmd[128];
    uint64_t total = 0;
    uint64_t memfree = 0;
    capturePhotoInfo_t photoInfo[11];
    int cnt=0,i=0;
    char capturePath[64] = {0};

    sysGetSDCardInfo(devicePath, mountPath, &total, &memfree);

    if (total == 0 || memfree == 0)
    {
        vSotError(cameraCaptureName, "%s:sdcard info error, total=%llu, memfree=%llu.", __FUNCTION__, (unsigned long long)total, (unsigned long long)memfree);
        return ERROR;
    }

    sIoctl(CAMERA_CAPTURE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, capturePath);

    while((int)total - (int)memfree + totalLen + 2048 >  (int)(total/1.8))
    {
        memset(photoInfo, 0, sizeof(photoInfo));
        memset(cmd, 0, sizeof(cmd));

        cnt=sysGetDirOldFileProcess(capturePath, photoInfo);
        if(cnt <= 0)
        {
            vSotError(cameraCaptureName, "%s:sdcard has no picture.", __FUNCTION__);
            return ERROR;
        }

        int filesToDelete = (cnt > 10) ? 10 : 1;

        for (i = 0; i < filesToDelete; i++)
        {
            sprintf(cmd, "rm -f %s", photoInfo[i].name);
            osaSystem(cmd);
            vSotInfo(cameraCaptureName, "Deleted: %s", photoInfo[i].name);
        }

        sysGetSDCardInfo(devicePath, mountPath, &total, &memfree);
        vSotInfo(cameraCaptureName, "rm the oldest photo.");

        //检查SD卡是否存在
        if (total == 0)
        {
             vSotError(cameraCaptureName, "%s: SD Card lost during cleanup.", __FUNCTION__);
             return ERROR;
        }
    }

    if (0 != access(capturePath, 0))
    {
        vSotInfo(cameraCaptureName, "%s: creat capture path.", __FUNCTION__);
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mkdir %s", capturePath);
        osaSystem(cmd);
    }

    memset(fullPath, 0, sizeof(fullPath));
    sprintf(fullPath, "%s/%s", capturePath, fileName);
    file = fopen(fullPath, "w+");
    if (file == NULL)
    {
        vSotError(cameraCaptureName, "%s: file[%s] open error.", __FUNCTION__, fullPath);
        return ERROR;
    }

    size = fwrite(buffer, 1, totalLen, file);
    if (size != totalLen)
    {
        vSotError(cameraCaptureName, "%s: write file size error.", __FUNCTION__);
        fclose(file);
        return ERROR;
    }

    fclose(file);
    return OK;
}


STATIC status_t cameraCaptureDataUploadProcess(char *buffer, int32_t totalLen, char *fileName)
{
    char url[128];
    char *serverUrl = NULL;
    char *username = NULL;
    char *password = NULL;
    int32_t serverFd = 0;
    int32_t len = 0;
    int32_t saveMode = cameraConfigGetCaptureSaveMode();

    if (saveMode!=CAPTURE_SAVE_SERVER && saveMode!=CAPTURE_SAVE_BOTH)
    {
        vSotInfo(cameraCaptureName, "do nothing.");
        return OK;
    }
    
    serverUrl = cameraConfigGetSnapshotUrl(NULL, 0);
    password = cameraConfigGetSnapshotPassword(NULL, 0);
    username = cameraConfigGetSnapshotUsername(NULL, 0);

    if (NULL == serverUrl || strlen(serverUrl) == 0)
    {
        vSotWarn(cameraCaptureName, "serverUrl error.");
        return OK;
    }

    memset(url, 0, sizeof(url));
    snprintf(url, sizeof(url), "%s/%s", serverUrl, fileName);

    #if 1
    serverFd = curlClientWriteOpen(url, 20, username, password, NULL, NULL, NULL, NULL);
    if (serverFd < 0)
    {
        vSotInfo(cameraCaptureName, "%s: serverFd error.", __FUNCTION__);
        return ERROR;
    }

    len = uSocketSafeWriteData(serverFd, buffer, totalLen);
    close(serverFd);
    #else
    serverFd = curlClientPostOpen(url, 20, username, password, NULL, NULL, NULL, buffer);
    if (serverFd < 0)
    {
        vSotInfo(cameraCaptureName, "%s: serverFd error.", __FUNCTION__);
        return ERROR;
    }
    else
    {
        close(serverFd);
    }
    #endif

    vSotInfo(cameraCaptureName, "%s: need len=[%d], sendlen=[%d].", __FUNCTION__, totalLen, len);

    return OK;
    
}

STATIC status_t cameraCaptureDataSaveToLocalProcess(char *buffer, int32_t totalLen, char* fileName, char* picPath)
{
    char localPath[FILE_PATH_LEN_MAX] = {0};
    char cmd[128] = {0};
    FILE *file = NULL;
    uint64_t totalSize = 0, freeSize = 0;

    if (0 != access(picPath, 0))
    {
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "mkdir -p %s", picPath);
        osaSystem(cmd);
        logError(cameraCaptureName, "%s:create dir %s ", __FUNCTION__, picPath);
    }

    if (cameraCaptureSystemPartitionSizeGet(picPath, &totalSize, &freeSize) < 0)
    {
        logError(cameraCaptureName, "%s: Failed to get local partition size.", __FUNCTION__);
        return ERROR;
    }
    if(freeSize < totalSize * (1.0 - RELAY_PICTURE_USED_SIZE_RATIO))
    {
        logError(cameraCaptureName, "%s: No  enough free space.", __FUNCTION__);
        return ERROR;
    }

    snprintf(localPath, sizeof(localPath), "%s/%s", picPath, fileName);
    file = fopen(localPath, "wb");
    if (!file)
    {
        logError(cameraCaptureName, "%s: failed to open file %s for writing", __FUNCTION__, localPath);
        return ERROR;
    }
    
    if (fwrite(buffer, 1, totalLen, file) != totalLen)
    {
        logError(cameraCaptureName, "%s: failed to write data to file", __FUNCTION__);
        fclose(file);
        remove(localPath);
        return ERROR;
    }

    fsync(fileno(file));

    fclose(file);


    
    return OK;
}

status_t cameraCaptureSnapshotProcess(char *imgPath, char *fileName)
{

    status_t ret = ERROR;
    cameraH264StreamInfo_t stream;
    int32_t maxChan = 0, chan = 0;
    int32_t handle = 0;
    char *captureData = NULL;
    uint32_t captureDataLen = 0;
    if(imgPath == NULL || fileName == NULL)
    {
        return ERROR;
    }

    logError(cameraCaptureName, "%s start.\n", __FUNCTION__);

    if ((maxChan = cameraMaxChannelGet(0)) == 0)
    {
        logError(cameraCaptureName, "%s: get maxChan error.", __FUNCTION__);
        return ERROR;
    }
    chan = maxChan - 1;

    if ((handle = cameraVideoStart(0, chan, NULL, IM_VIDEO_SOURCE_CAPTURE)) <= 0)
    {
        logError(cameraCaptureName, "%s: video start error.", __FUNCTION__);
        return ERROR;
    }
    ret = cameraMjpegStreamGetWithBlock(0, NULL, &stream, handle);
    if (ret != OK)
    {
        logError(cameraCaptureName, "%s: video get error.", __FUNCTION__);
        cameraVideoStreamRelease(0, chan, stream.chan);
        cameraVideoStop(0, chan, handle);
        return ERROR;
    }
    captureDataLen = stream.length;
    captureData = uMalloc(captureDataLen);
    if (captureData)
    {
        memcpy(captureData, stream.start, captureDataLen);
        cameraVideoStreamRelease(0, chan, stream.chan);
        cameraVideoStop(0, chan, handle);
    }
    else
    {
        logError(cameraCaptureName, "%s: malloc fail.", __FUNCTION__);
        cameraVideoStreamRelease(0, chan, stream.chan);
        cameraVideoStop(0, chan, handle);
        return ERROR;
    }

    if(cameraCaptureDataSaveToLocalProcess(captureData, captureDataLen, fileName, imgPath) == OK)
    {
        ret = OK;
    }
    else
    {
        ret = ERROR;
    }

    uFree(captureData);
    captureData = NULL;

    return ret;
}

STATIC status_t cameraCaptureTriggerProcess(captureTriggerMode_e mode, cameraCaptureInfo_t *info)
{
    char number[64];
    int32_t ret = 0;
    cameraH264StreamInfo_t stream;
    char fileName[64];
    char timeStr[64];
    time_t now;
    struct tm tmNow;
    int32_t maxChan = 0, chan = 0;
    int32_t handle = 0;
    char fullPath[128];
    aiDetectLogsInfo_t saveInfo = {0};
    char devicePath[64] = {0};
    char mountPath[64] = {0};
    char capturePath[64] = {0};
    captureSaveMode_e saveMode = cameraConfigGetCaptureSaveMode();
    char *captureData = NULL;
    uint32_t captureDataLen = 0;
    vSotInfo(cameraCaptureName, "%s start.\n", __FUNCTION__);

    if ((maxChan = cameraMaxChannelGet(0)) == 0)
    {
        vSotInfo(cameraCaptureName, "%s: get maxChan error.", __FUNCTION__);
        return ERROR;
    }
    chan = maxChan - 1;

    if ((handle = cameraVideoStart(0, chan, NULL, IM_VIDEO_SOURCE_CAPTURE)) <= 0)
    {
        vSotInfo(cameraCaptureName, "%s: video start error.", __FUNCTION__);
        return ERROR;
    }
    
    ret = cameraMjpegStreamGetWithBlock(0, NULL, &stream, handle);
    if (ret != OK)
    {
        cameraVideoStreamRelease(0, chan, stream.chan);
        cameraVideoStop(0, chan, handle);
        vSotInfo(cameraCaptureName, "%s: video get error.", __FUNCTION__);
        return ERROR;
    }
    captureDataLen = stream.length;
    captureData = uMalloc(captureDataLen);
    if (captureData)
    {
        memcpy(captureData, stream.start, captureDataLen);
        cameraVideoStreamRelease(0, chan, stream.chan);
        cameraVideoStop(0, chan, handle);
    }
    else
    {
        cameraVideoStreamRelease(0, chan, stream.chan);
        cameraVideoStop(0, chan, handle);
        logError(cameraCaptureName, "%s: malloc fail.", __FUNCTION__);
        return ERROR;
    }

    memset(number, 0, sizeof(number));
    switch(mode)
    {
        case CAPTURE_TRIGGER_BY_INPUT:
        {
            if (info)
            {
                uStrSafeCopy(number, sizeof(number), info->u.inputInfo.input);
                sscanf(info->u.inputInfo.input, "%*[input]%s", saveInfo.extra);
            }

            break;
        }
        case CAPTURE_TRIGGER_BY_CALL:
        {
            if (info)
            {
                uStrSafeCopy(saveInfo.extra, IM_EXTRA_DATA_LEN, info->u.callInfo.numer);

                if (NULL != strstr(info->u.callInfo.numer, ":"))
                {
                    uStrReplaceKey(info->u.callInfo.numer, sizeof(info->u.callInfo.numer), ":", "_");
                }
                uStrSafeCopy(number, sizeof(number), info->u.callInfo.numer);
            }

            break;
        }
        case CAPTURE_TRIGGER_BY_RELAY:
        {
            if (info)
            {
                if (NULL != strstr(info->u.openInfo.relay, ":"))
                {
                    uStrReplaceKey(info->u.openInfo.relay, sizeof(info->u.openInfo.relay), ":", "_");
                }
                uStrSafeCopy(number, sizeof(number), info->u.openInfo.relay);

                sscanf(info->u.openInfo.relay, "%*[relay]%[^_]", saveInfo.extra);
            }

            break;
        }
        default:
        {
            break;
        }
    }

    time(&now);
    localtime_r(&now, &tmNow);
    memset(&fileName, 0, sizeof(fileName));
    memset(&timeStr, 0, sizeof(timeStr));
    strftime(timeStr, sizeof(timeStr), "%Y%m%d%H%M%S", &tmNow);
    if (number != NULL && strlen(number) != 0)
    {
        snprintf(fileName, sizeof(fileName), "%s_%s_%s.jpeg", uMapStringById(cameraCaptureModeMap2String, mode),timeStr, number);
    }
    else
    {
        snprintf(fileName, sizeof(fileName), "%s_%s.jpeg", uMapStringById(cameraCaptureModeMap2String, mode),timeStr);
    }
    cameraCaptureDataUploadProcess(captureData , captureDataLen, fileName);
    if (saveMode == CAPTURE_SAVE_SD || saveMode == CAPTURE_SAVE_BOTH)
    {
        sIoctl(SYSINFO_SD_DEVICE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, devicePath);
        sIoctl(SYSINFO_SD_MOUNT_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, mountPath);

        if (0 != access(devicePath, 0))
        {
            vSotWarn(cameraCaptureName, "%s: sdcard not exist, will try to save locally.", __FUNCTION__);

            memset(fullPath, 0, sizeof(fullPath));
            sprintf(fullPath, "%s/%s", EGS_PICTURE_DETECT_PATH, fileName);
            cameraCaptureDataSaveLocalProcess(0, captureData , captureDataLen, fileName);
        }
        else
        {
            sIoctl(CAMERA_CAPTURE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, capturePath);
            memset(fullPath, 0, sizeof(fullPath));
            sprintf(fullPath, "%s/%s", capturePath, fileName);
            cameraCaptureDataSaveSdProcess(devicePath, mountPath, captureData , captureDataLen, fileName);
        }
    }

    saveInfo.type = mode;
    saveInfo.issuingTime = time(NULL);
    if (saveMode == CAPTURE_SAVE_SERVER)
    {
        uStrSafeCopy(saveInfo.picturePath, FILE_PATH_LEN_MAX, fileName);
        aiDetectLogsInfoAdd(&saveInfo);
    }
    else
    {
        uStrSafeCopy(saveInfo.picturePath, FILE_PATH_LEN_MAX, fullPath);
        aiDetectLogsInfoAdd(&saveInfo);
    }

    if (captureData)
    {
        uFree(captureData);
    }
    return OK;
}

STATIC char *vmdAlarmReportMsgCreate(char *mac)
{
    time_t alarmTime = {0};
    struct tm *tm = NULL;
    cJSON *root = NULL;
    char *msg = NULL;
    char timeStr[64] = {0};

    root = cJSON_CreateObject();
    if (NULL == root)
    {
        return NULL;
    }

    cJSON_AddStringToObject(root, VMD_LOG_JSON_KEY_MAC, mac);
    cJSON_AddNumberToObject(root, VMD_LOG_JSON_KEY_TYPE, 2); //MQTT_AlARM_REPORT_TYPE_MOTION_DETECTION
    cJSON_AddNumberToObject(root, VMD_LOG_JSON_KEY_INDEX, 0);
    cJSON_AddStringToObject(root, VMD_LOG_JSON_KEY_DESC, "");
    alarmTime = time(NULL);
    tm = localtime(&alarmTime);
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d %H:%M:%S", tm);
    cJSON_AddStringToObject(root, VMD_LOG_JSON_KEY_ALARM_TIME, timeStr);

    msg = cJSON_PrintUnformatted(root);

    cJSON_Delete(root);

    return msg;
}

STATIC status_t cameraCaptureLogReportServer(unsigned char* picData,int32_t totalLen,char *name)
{
    curlClientMime_t *mime = NULL;
    ulist_t *mimeList = NULL;
    curlClientParam_t param = {0};
    status_t ret = ERROR;
    int32_t curlProgress = 0;
    int32_t len = 0;
    char *serverUrl = NULL;
    char *username = NULL;
    char *password = NULL;
    char mac[MAC_LEN_MAX] = {0};
    char *dataJson = NULL;

    serverUrl = cameraConfigGetSnapshotUrl(NULL, 0);
    password = cameraConfigGetSnapshotPassword(NULL, 0);
    username = cameraConfigGetSnapshotUsername(NULL, 0);

    if (NULL == serverUrl || strlen(serverUrl) == 0)
    {
        logError(cameraCaptureName, "[%s][%d]serverUrl error.", __FUNCTION__,__LINE__);
        return ERROR;
    }

    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    dataJson = vmdAlarmReportMsgCreate(mac);
    if(NULL == dataJson)
    {
        logError(cameraCaptureName, "[%s][%d]json data get error.", __FUNCTION__,__LINE__);
        return ERROR;
    }

    mimeList = uListInit(FALSE);
    if(NULL == mimeList)
    {
        free(dataJson);
        dataJson = NULL;
        logError(cameraCaptureName, "[%s][%d]list init error.", __FUNCTION__,__LINE__);
        return ERROR;
    }

    param.url = (char *)serverUrl;
    param.connectTimeout = 10;
    param.lifeTime = 20;
    param.user = (char *)username;
    param.password = (char *)password;
    param.method = CURL_METHOD_POST;
    param.mutipartPost = TRUE;
    param.postName = "file";
    param.postFileName = name;
    param.postDataLen = -1;
    param.progress = &curlProgress;
    param.operation = CURL_DATA_OPERATION_BY_FD;
    param.mimeList = mimeList;
    param.contentType = "image/jpeg";

    mime = (curlClientMime_t *)uMalloc(sizeof(curlClientMime_t));
    if (NULL != mime)
    {
        mime->name = "mac";
        mime->data = mac;
        uListAppend(mimeList, (addr_t)mime);
    }   

    mime = (curlClientMime_t *)uMalloc(sizeof(curlClientMime_t));
    if (NULL != mime)
    {
        mime->name = "eventType";//1 移动侦测 2 开门日志
        mime->data = "1";
        uListAppend(mimeList, (addr_t)mime);
    }

    mime = (curlClientMime_t *)uMalloc(sizeof(curlClientMime_t));
    if (NULL != mime)
    {
        mime->name = "data";
        mime->data = dataJson;
        uListAppend(mimeList, (addr_t)mime);
    }

    ret = curlClientProcess(&param);
    if(OK != ret)
    {
        logError(cameraCaptureName, "[%s][%d]curlClientProcess error[%d].", __FUNCTION__,__LINE__,ret);
    }

    len = uSocketSafeWriteData(param.u.socketFd, picData, totalLen);
    if(len != totalLen)
    {
        logError(cameraCaptureName, "[%s][%d]send error! send len = [%d] total len = [%s].", __FUNCTION__,__LINE__,len,totalLen);
    }

    close(param.u.socketFd);

    free(dataJson);
    dataJson = NULL;

    param.mimeList = NULL;

    uListSpecialClear(mimeList, NULL);
    uListUninit(mimeList);
    mimeList = NULL;

    return ret;
}

STATIC status_t cameraCaptureTriggerProcessWithVmd(captureTriggerMode_e mode)
{
    char number[64] = {0};
    int32_t ret = 0;
    cameraH264StreamInfo_t stream;
    char fileName[64] = {0};
    char timeStr[64] = {0};
    time_t now;
    struct tm tmNow;
    int32_t maxChan = 0, chan = 0;
    int32_t handle = 0;
    char fullPath[128] = {0};
    aiDetectLogsInfo_t saveInfo = {0};
    char devicePath[64] = {0};
    char mountPath[64] = {0};
    char capturePath[64] = {0};
    captureSaveMode_e saveMode = cameraConfigGetCaptureSaveMode();
    unsigned char *captureData = NULL;
    int32_t captureDataLen = 0;

    vSotInfo(cameraCaptureName, "%s start.\n", __FUNCTION__);

    memset(&stream,0,sizeof(cameraH264StreamInfo_t));

    if (TRUE != cameraConfigGetCaptureByVmdEnable())
    {
        if(CAPTURE_SERVER_FCMS == cameraConfigGetSnapshotServerType())
        {
            cameraCaptureLogReportServer(stream.start,stream.length,"");
        }
        else
        {
            //do nothing
        }
    }
    else
    {
        if ((maxChan = cameraMaxChannelGet(0)) == 0)
        {
            vSotInfo(cameraCaptureName, "%s: get maxChan error.", __FUNCTION__);
            return ERROR;
        }
        chan = maxChan - 1;

        if ((handle = cameraVideoStart(0, chan, NULL, IM_VIDEO_SOURCE_CAPTURE)) <= 0)
        {
            vSotInfo(cameraCaptureName, "%s: video start error.", __FUNCTION__);
            return ERROR;
        }
        
        ret = cameraMjpegStreamGetWithBlock(0, NULL, &stream, handle);
        if (ret != OK)
        {
            cameraVideoStreamRelease(0, chan, stream.chan);
            cameraVideoStop(0, chan, handle);
            vSotInfo(cameraCaptureName, "%s: video get error.", __FUNCTION__);
            return ERROR;
        }

        captureDataLen = stream.length;
        captureData = (unsigned char *)uMalloc(captureDataLen);
        if (captureData)
        {
            memcpy(captureData, stream.start, captureDataLen);
            cameraVideoStreamRelease(0, chan, stream.chan);
            cameraVideoStop(0, chan, handle);
        }
        else
        {
            cameraVideoStreamRelease(0, chan, stream.chan);
            cameraVideoStop(0, chan, handle);
            logError(cameraCaptureName, "%s: malloc fail.", __FUNCTION__);
            return ERROR;
        }

        time(&now);
        localtime_r(&now, &tmNow);

        strftime(timeStr, sizeof(timeStr), "%Y%m%d%H%M%S", &tmNow);
        snprintf(fileName, sizeof(fileName), "%s_%s.jpeg", uMapStringById(cameraCaptureModeMap2String, mode),timeStr);

        if(CAPTURE_SERVER_FCMS == cameraConfigGetSnapshotServerType())
        {
            cameraCaptureLogReportServer(captureData,captureDataLen,fileName);
        }
        else
        {
            cameraCaptureDataUploadProcess(captureData, captureDataLen, fileName);
        }

        if (saveMode == CAPTURE_SAVE_SD || saveMode == CAPTURE_SAVE_BOTH)
        {
            sIoctl(SYSINFO_SD_DEVICE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, devicePath);
            sIoctl(SYSINFO_SD_MOUNT_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, mountPath);

            if (0 != access(devicePath, 0))
            {
                vSotWarn(cameraCaptureName, "%s: sdcard not exist, will try to save locally.", __FUNCTION__);

                sprintf(fullPath, "%s/%s", EGS_PICTURE_DETECT_PATH, fileName);
                cameraCaptureDataSaveLocalProcess(0, captureData, captureDataLen, fileName);
            }
            else
            {
                sIoctl(CAMERA_CAPTURE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, capturePath);

                sprintf(fullPath, "%s/%s", capturePath, fileName);
                cameraCaptureDataSaveSdProcess(devicePath, mountPath, captureData, captureDataLen, fileName);
            }
        }

        saveInfo.type = mode;
        saveInfo.issuingTime = time(NULL);
        if (saveMode == CAPTURE_SAVE_SERVER)
        {
            uStrSafeCopy(saveInfo.picturePath, FILE_PATH_LEN_MAX, fileName);
            aiDetectLogsInfoAdd(&saveInfo);
        }
        else
        {
            uStrSafeCopy(saveInfo.picturePath, FILE_PATH_LEN_MAX, fullPath);
            aiDetectLogsInfoAdd(&saveInfo);
        }
        uFree(captureData);
        captureData = NULL;
    }

    return OK;
}

status_t cameraCaptureTriggerWithData(captureTriggerMode_e mode, int32_t chan, char **captureData)
{
    int32_t ret = 0;
    cameraH264StreamInfo_t stream;
    char *tempPtr = NULL;
    int32_t handle = 0;
    int32_t maxChan;

    if ((maxChan = cameraMaxChannelGet(0)) == 0)
    {
        vSotInfo(cameraCaptureName, "%s: get maxChan error.", __FUNCTION__);
        return ERROR;
    }
    chan = maxChan - 1;

    vSotInfo(cameraCaptureName, "%s start chan = %d.\n", __FUNCTION__, chan);
    
    if ((handle = cameraVideoStart(0, chan, NULL, IM_VIDEO_SOURCE_CAPTURE)) <= 0)
    {
        vSotInfo(cameraCaptureName, "%s: video start error.", __FUNCTION__);
        return ERROR;
    }

    ret = cameraMjpegStreamGetWithBlock(0, NULL, &stream, handle);
    if (ret != OK)
    {
        cameraVideoStreamRelease(0, chan, stream.chan);
        cameraVideoStop(0, chan, handle);
        vSotInfo(cameraCaptureName, "%s: video get error.", __FUNCTION__);
        return ERROR;
    }

    tempPtr = uMalloc(stream.length);
    if (tempPtr)
    {
        memcpy(tempPtr, stream.start, stream.length);
        *captureData = tempPtr;
    }

    cameraVideoStreamRelease(0, chan, stream.chan);
    cameraVideoStop(0, chan, handle);

    return OK;
}

status_t cameraCaptureTriggerByRelayProcess(relayIndex_e relayIndex, char* userName)
{
    relayIndex_e i = RELAY_2;
    int32_t offset = 0;
    char relayStr[32];
    cameraCaptureInfo_t info;    
    
    memset(&relayStr, 0, sizeof(relayStr));
    snprintf(relayStr, sizeof(relayStr), "relay%d", relayIndex);

    if (TRUE == cameraConfigCheckCaptureByRelay(relayStr))
    {
        memset(&info, 0, sizeof(cameraCaptureInfo_t));
        info.mode = CAPTURE_TRIGGER_BY_RELAY;
        uStrSafeCopy(info.u.openInfo.relay, sizeof(info.u.openInfo.relay), userName);
        return cameraCaptureTriggerProcess(CAPTURE_TRIGGER_BY_RELAY, &info);
    }
}

status_t cameraCaptureTriggerByInputProcess(int32_t inputIndex)
{
    char inputStr[16];
    cameraCaptureInfo_t info;

    memset(&inputStr, 0, sizeof(inputStr));
    snprintf(inputStr, sizeof(inputStr), "input%d", inputIndex);

    if (TRUE==cameraConfigCheckCaptureByInput(inputStr))
    {
        memset(&info, 0, sizeof(cameraCaptureInfo_t));
        info.mode = CAPTURE_TRIGGER_BY_INPUT;
        uStrSafeCopy(info.u.inputInfo.input, sizeof(info.u.inputInfo.input), inputStr);
        return cameraCaptureTriggerProcess(CAPTURE_TRIGGER_BY_INPUT, &info);
    }
    
    return OK;
}

status_t cameraCaptureTriggerByCallProcess(cfmCallState_e state, int32_t chan)
{
    char *strState = NULL;
    cfmCallInfo_t *cfmInfo = NULL;
    cameraCaptureInfo_t info;

    strState = uMapStringById(cameraCaptureCallStateMap2String, state);
    if (TRUE==cameraConfigCheckCaptureCallState(strState))
    {
        memset(&info, 0, sizeof(cameraCaptureInfo_t));
        getCallInfo(chan, &cfmInfo);
        if (cfmInfo)
        {
            uStrSafeCopy(info.u.callInfo.numer , sizeof(info.u.callInfo.numer), cfmInfo->remoteNumber);
        }
        info.mode = CAPTURE_TRIGGER_BY_CALL;
        return cameraCaptureTriggerProcess(CAPTURE_TRIGGER_BY_CALL, &info);
    }
    
    return OK;
}

status_t cameraCaptureTriggerByVmdProcess()
{
    return cameraCaptureTriggerProcessWithVmd(CAPTURE_TRIGGER_BY_VMD);
}

status_t cameraCaptureTriggerByKeywordProcess()
{
    cameraCaptureInfo_t info;

    memset(&info, 0, sizeof(cameraCaptureInfo_t));
    info.mode = CAPTURE_TRIGGER_BY_KEYWORD;
    return cameraCaptureTriggerProcess(CAPTURE_TRIGGER_BY_KEYWORD, &info);
}

status_t cameraCaptureTriggerByHumanoidProcess()
{
    cameraCaptureInfo_t info;

    memset(&info, 0, sizeof(cameraCaptureInfo_t));
    info.mode = CAPTURE_TRIGGER_BY_HUMANOID;
    return cameraCaptureTriggerProcess(CAPTURE_TRIGGER_BY_HUMANOID, &info);
}
