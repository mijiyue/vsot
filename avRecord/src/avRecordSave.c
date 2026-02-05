/*.c主要用来处理异步查大小，删除，检查创建文件等操作*/
#include "avRecordMain.h"
#include "avRecordConfig.h"
#include "coreBaseDefs.h"
#include "sysInfoApi.h"
#include "storageApi.h"
#include "avRecordUtils.h"
#include "uMem.h"
#include "vSotBaseDefs.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/vfs.h>
#include <stdint.h>
#include <time.h>
#include <limits.h>

STATIC char* avRecordSaveLogName = "vsot.avRecord.save";

typedef struct 
{
    char path[PATH_MAX];
    time_t mtime; 
}avRecordDirInfo;

#define AV_RECORD_INODES_USED_RATIO     0.8

STATIC int systemPartitionSizeGet(char *path, uint64_t *totalSize, uint64_t *freeSize, double *inodesUsedRatio)
{
    struct statfs diskInfo;
    uint64_t blocksize = 0;
    int ret = ERROR;
    
    if (NULL == totalSize || NULL == freeSize || NULL == path)
    {
        return ERROR;
    }

    if (-1 != access(path, F_OK))
    {
        ret = statfs(path, &diskInfo);
        if (ret < 0)
        {
            return ret;
        }
        
        blocksize = diskInfo.f_bsize;                  //每个block里面包含的字节数
        
        *totalSize = blocksize * diskInfo.f_blocks;    //总的字节数
        *freeSize = blocksize * diskInfo.f_bfree;      //剩余的空间大小
        *inodesUsedRatio = 1.0 - ((double)*freeSize / (double)*totalSize);
    }
    else
    {
        logDebug(avRecordSaveLogName, "%s error, %s not exit.", __FUNCTION__, path);

    }

    return ret;
}

status_t avRecordLocalPathGet(avRecordInfo_t *info)
{
    time_t now = time(NULL);
    struct tm *tm = localtime(&now);
    char devicePath[64] = {0};
    char mountPath[64] = {0};
    char dataStr[16] = {0};
    char timeStr[20] = {0};
    char hourStr[2] = {0};
    char cmdBuf[256] = {0};
    DIR * dir = NULL;
    struct dirent * ptr = NULL;
    unsigned char defaultsdName[16] = "sdcard";
    unsigned char defaultUsbName[16] = "sd";
    unsigned char udiskName[32] = {0};
    char *suffix = NULL;
    char *path = NULL;
    int32_t fileNameLen = 0;
    int32_t localPathLen = 0;
    avRecordSaveType_e type = avRecordConfigSaveTypeGet();

    strftime(dataStr, sizeof(dataStr), "%Y%m%d", tm);
    strftime(hourStr, sizeof(hourStr), "%H", tm);
    strftime(timeStr, sizeof(timeStr), "%Y%m%d%H%M%S", tm);

    if (AV_RECDRD_SAVE_TYPE_SDCARD == type || AV_RECORD_SAVE_TYPE_USB == type)
    {
        if (AV_RECDRD_SAVE_TYPE_SDCARD == type)
        {
            dir = opendir("/dev");
            while ((ptr = readdir(dir)) != NULL)
            {
                if (0 == strcmp(defaultsdName, ptr->d_name))
                {
                    path = AV_RECORD_SD_PATH;
                    break;
                }
            }
            closedir(dir);
        }
        else if (AV_RECORD_SAVE_TYPE_USB == type)
        {
            dir = opendir("/dev");
            while ((ptr = readdir(dir)) != NULL)
            {
                if (0 == strncmp(ptr->d_name, defaultUsbName, 2) && 0 != strcmp(defaultsdName, ptr->d_name))
                {
                    snprintf(udiskName, sizeof(udiskName), "/dev/%s", ptr->d_name);
                    if (0 == access(udiskName, 0))
                    {
                        path = AV_RECORD_USB_PATH;
                        break;
                    }
                }
            }
            closedir(dir);
        }

        if(path == NULL)
        {
            vSotError(avRecordSaveLogName, "path is NULL");
            return ERROR;
        }

        memset(cmdBuf, 0, sizeof(cmdBuf));
        snprintf(cmdBuf, sizeof(cmdBuf), "%s/%s/%s/", path, dataStr, hourStr);
        suffix = avRecordFileTypeInfoToString(info->recordFileType);
        fileNameLen = strlen(info->extra) + strlen(timeStr) + strlen(suffix) +5;
        localPathLen = strlen(path) + strlen(dataStr) + strlen(hourStr) + fileNameLen;
        info->fileName = uMalloc(fileNameLen);
        info->localPath = uMalloc(localPathLen);
        if (NULL == info->fileName || NULL == info->localPath)
        {
            vSotError(avRecordSaveLogName, "malloc error");
            return ERROR;
        }

        snprintf(info->fileName, fileNameLen, "%s_%s.%s", timeStr, info->extra, suffix);
        sIoctl(cmdBuf, info->fileName, STORAGE_IOCTL_FILE_PATH_CREAT, NULL);
        sIoctl(cmdBuf, info->fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, info->localPath);
    }
    else if (AV_RECORD_SAVE_TYPE_LOCAL == type)
    {
        memset(cmdBuf, 0, sizeof(cmdBuf));
        snprintf(cmdBuf, sizeof(cmdBuf), "%s/%s/%s/", AV_RECORD_LOCAL_PATH, dataStr, hourStr);
        suffix = avRecordFileTypeInfoToString(info->recordFileType);

        fileNameLen = strlen(info->extra) + strlen(timeStr) + strlen(suffix) +5;
        localPathLen = strlen(AV_RECORD_LOCAL_PATH) + strlen(dataStr) + strlen(hourStr) + fileNameLen;
        info->fileName = uMalloc(fileNameLen);
        info->localPath = uMalloc(localPathLen);
        if (NULL == info->fileName || NULL == info->localPath)
        {
            vSotError(avRecordSaveLogName, "malloc error");
            return ERROR;
        }

        snprintf(info->fileName, fileNameLen, "%s_%s.%s", timeStr, info->extra, suffix);
        sIoctl(cmdBuf, info->fileName, STORAGE_IOCTL_FILE_PATH_CREAT, NULL);
        sIoctl(cmdBuf, info->fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, info->localPath);
    }
    else if (AV_RECORD_SAVE_TYPE_BOTH == type || AV_RECORD_SAVE_TYPE_SERVER == type)
    {
        path = AV_RECORD_LOCAL_PATH;

        dir = opendir("/dev");
        while ((ptr = readdir(dir)) != NULL)
        {
            if (0 == strcmp(defaultsdName, ptr->d_name))
            {
                path = AV_RECORD_SD_PATH;
                break;
            }
            else if (0 == strncmp(ptr->d_name, defaultUsbName, 2) && 0 != strcmp(defaultsdName, ptr->d_name))
            {
                snprintf(udiskName, sizeof(udiskName), "/dev/%s", ptr->d_name);
                if (0 == access(udiskName, 0))
                {
                    path = AV_RECORD_USB_PATH;
                    break;
                }
            }
        }
        closedir(dir);

        memset(cmdBuf, 0, sizeof(cmdBuf));
        snprintf(cmdBuf, sizeof(cmdBuf), "%s/%s/%s/", path, dataStr, hourStr);
        suffix = avRecordFileTypeInfoToString(info->recordFileType);
        fileNameLen = strlen(info->extra) + strlen(timeStr) + strlen(suffix) +5;
        localPathLen = strlen(path) + strlen(dataStr) + strlen(hourStr) + fileNameLen;
        info->fileName = uMalloc(fileNameLen);
        info->localPath = uMalloc(localPathLen);
        if (NULL == info->fileName || NULL == info->localPath)
        {
            vSotError(avRecordSaveLogName, "malloc error");
            return ERROR;
        }

        snprintf(info->fileName, fileNameLen, "%s_%s.%s", timeStr, info->extra, suffix);
        sIoctl(cmdBuf, info->fileName, STORAGE_IOCTL_FILE_PATH_CREAT, NULL);
        sIoctl(cmdBuf, info->fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, info->localPath);
    }

    return OK;
}

int avRecordIsDirEmpty(const char *path) 
{
    DIR *dp = opendir(path);
    if (!dp) 
    {
        vSotError(avRecordSaveLogName, "opendir failed in avRecordIsDirEmpty");
        return ERROR; 
    }

    int count = 0;
    struct dirent *entry;
    while ((entry = readdir(dp)) != NULL) 
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
        {
            continue;
        }
        count++; 
        break;
    }
    closedir(dp);
    return (count == 0) ? 1 : 0; 
}

int compare_dirs(const void *a, const void *b) 
{
    avRecordDirInfo *dir_a = (avRecordDirInfo *)a;
    avRecordDirInfo *dir_b = (avRecordDirInfo *)b;
    return (dir_a->mtime > dir_b->mtime) ? 1 : -1;
}

int avRecordGetSubdirs(const char *parent, avRecordDirInfo **dirs, int *count) 
{
    DIR *dp = opendir(parent);
    if (!dp) 
    {
        vSotError(avRecordSaveLogName, "opendir failed in avRecordGetSubdirs");
        return ERROR;
    }

    struct dirent *entry;
    *count = 0;
    *dirs = NULL;
    struct stat st;
    char fullpath[PATH_MAX];

    while ((entry = readdir(dp)) != NULL) 
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
        {
            continue;
        }

        snprintf(fullpath, sizeof(fullpath), "%s/%s", parent, entry->d_name);
        if (stat(fullpath, &st) != 0)
        {
            vSotError(avRecordSaveLogName, "stat failed in avRecordGetSubdirs");
            continue;
        }

        // 只处理目录
        if (S_ISDIR(st.st_mode)) 
        {
            (*count)++;
            *dirs = realloc(*dirs, *count * sizeof(avRecordDirInfo));
            strncpy((*dirs)[*count - 1].path, fullpath, PATH_MAX - 1);
            (*dirs)[*count - 1].mtime = st.st_mtime; 
        }
    }
    closedir(dp);
    return OK;
}

status_t avRecordDeleteDir(const char *path) 
{
    DIR *dp = opendir(path);
    if (!dp) 
    {
        vSotError(avRecordSaveLogName, "opendir failed");
        return ERROR;
    }

    struct dirent *entry;
    char fullpath[PATH_MAX];
    struct stat st;

    while ((entry = readdir(dp)) != NULL) 
    {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
        {
            continue;
        }

        snprintf(fullpath, sizeof(fullpath), "%s/%s", path, entry->d_name);
        if (stat(fullpath, &st) != 0) 
        {
            vSotError(avRecordSaveLogName, "stat failed");
            continue;
        }

        if (S_ISDIR(st.st_mode)) 
        {
            avRecordDeleteDir(fullpath); 
        } 
        else 
        {
            if (unlink(fullpath) != 0) 
            {
                vSotError(avRecordSaveLogName, "unlink failed");
            }
        }
    }
    closedir(dp);
    if (rmdir(path) != 0) 
    { 
        vSotError(avRecordSaveLogName, "rmdir failed");
        return ERROR;
    }

    vSotDebug(avRecordSaveLogName, "delete dir: %s\n", path);
    return OK;
}

status_t avRecordCleanOldestDirs(char* path)
{
    avRecordDirInfo *year_dirs = NULL;
    int32_t year_count = 0;

    if (avRecordGetSubdirs(path, &year_dirs, &year_count) != 0)
    {
        vSotDebug(avRecordSaveLogName, "avRecordGetSubdirs error");
        return ERROR;
    }

    if(0 == year_count)
    {
        vSotDebug(avRecordSaveLogName, "year_count is 0");
        uFree(year_dirs);
        return ERROR;
    }

    qsort(year_dirs, year_count, sizeof(avRecordDirInfo), compare_dirs);

    if (year_count > 1) 
    {
        vSotDebug(avRecordSaveLogName, "delete the earliest one: %s\n", year_dirs[0].path);
        avRecordDeleteDir(year_dirs[0].path);
    } 
    else 
    {
        avRecordDirInfo *time_dirs = NULL;
        int time_count = 0;
        char year_path[PATH_MAX];
        strncpy(year_path, year_dirs[0].path, PATH_MAX - 1);

        if (avRecordGetSubdirs(year_path, &time_dirs, &time_count) != 0) 
        {
            uFree(year_dirs);
            return ERROR;
        }

        if (time_count == 0) 
        {
            vSotDebug(avRecordSaveLogName, "delete the year-month-day directory: %s\n", year_path);
            uFree(time_dirs);
            uFree(year_dirs);
            return OK;
        }

        qsort(time_dirs, time_count, sizeof(avRecordDirInfo), compare_dirs);
        vSotDebug(avRecordSaveLogName, "time_count=%d, time_dirs[0].path=%s\n", time_count, time_dirs[0].path);
        avRecordDeleteDir(time_dirs[0].path);

        int empty = avRecordIsDirEmpty(year_path);
        if (empty == 1) 
        {
            vSotDebug(avRecordSaveLogName, "delete the year-month-day directory: %s\n", year_path);
            avRecordDeleteDir(year_path);
        } 
        else if (empty == -1) 
        {
            vSotDebug(avRecordSaveLogName, "the year-month-day directory is empty.\n");
        }

        uFree(time_dirs);
    }

    uFree(year_dirs);
    return OK;
}

status_t avRecordDeleteFile(char *path)
{
    uint64_t totalSize = 0, freeSize = 0;
    double inodesUsedRatio = 0.0;
    char *p = NULL;
    char *dir = NULL;
    int ret = ERROR;

    if(NULL == path)
    {
        vSotError(avRecordSaveLogName, "path is null");
        return ERROR;
    }

    vSotDebug(avRecordSaveLogName, "path=%s", path);

    if (strstr(path, SYSINFO_SD_MOUNT_PATH))
    {
        p = SYSINFO_SD_MOUNT_PATH;
        dir = AV_RECORD_SD_PATH;
    }
    else if (strstr(path, SYSINFO_USB_MOUNT_PATH))
    {
        p = SYSINFO_USB_MOUNT_PATH;
        dir = AV_RECORD_USB_PATH;
    }
    else if (strstr(path, AV_RECORD_LOCAL_PATH))
    {
        p = "/userdata";
        dir = AV_RECORD_LOCAL_PATH  ;
    }
    else
    {
        vSotError(avRecordSaveLogName, "path is invalid");
        return ERROR;
    }

    ret = systemPartitionSizeGet(p, &totalSize, &freeSize, &inodesUsedRatio);
    vSotDebug(avRecordSaveLogName, "totalSize=%llu, freeSize=%llu, inodesUsedRatio=%lf", totalSize, freeSize, inodesUsedRatio);
    if (ret >= 0 && inodesUsedRatio > AV_RECORD_INODES_USED_RATIO)
    {
        avRecordCleanOldestDirs(dir);
    }
}