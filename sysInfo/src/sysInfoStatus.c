/**
 * @file  sysInfoStatus.c
 * @brief system status info
 * @author Shawn 2019-03-26
 */

#include "sysInfoApi.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "osaSystem.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "uString.h"
#include "osa.h"
#include "storageApi.h"
#include "vcoreReboot.h"
#include "nmApi.h"
#include "appApi.h"
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/sysinfo.h>
#include <sys/vfs.h>
#include <mntent.h>
#include <sys/statvfs.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

#define KB 1024.0
#define MB 1048576.0
#define GB 1073741824.0
#define SYSINFO_AVAILABLE   "MemAvailable:"
#define SYSINFO_FREE        "MemFree:"
#define SYSINFO_BUFFER      "Buffers:"
#define SYSINFO_CACHED      "Cached:"
#define SYSINFO_MTD_PATH     "/proc/mounts"   /*文件系统描述文件*/
#define SYSINFO_ROM_DIR_SYS  "/"              /*ROM 下的系统分区*/ 
#define SYSINFO_ROM_DIR_USER "/mnt/userdata"  /*ROM 下的用户分区，一般存放用户数据*/
#define SYSINFO_PA3_ROM_DIR_USER "/userdata"  /*ROM For PA3 userdata*/
#define SYSINFO_ROM_SIZE_MAX 16
#define SYSINFO_REBOOT_INFO_FILE_NAME "sys_reboot_info.txt" /*记录设备上次运行时间等重启信息*/
#define SYSINFO_UPTIME_SIZE_MAX  64
#define SYSINFO_UPTIME_VALUE_DEFAULT "0x00"
#define SYSINFO_REBOOT_INFO_SIZE_MAX  256
#define SYS_NET_SPEED_PATH "/sys/class/net/eth0"
#define SYS_NET_1_SPEED_PATH "/sys/class/net/eth1"
#define SYS_WIFI_SPEED_PATH "/sys/class/net/wlan0"

char gSysInfoLastUptime[SYSINFO_UPTIME_SIZE_MAX] = {'\0'};

STATIC char *sysInfoStatusLogName = "vsot.sysInfo.status";
STATIC sysInfoSnGetCb gSnGetCb = NULL;


/*查找指定目录下文件创建时间最早的文件和个数*/
int sysGetDirOldFileProcess(char *dirPath, capturePhotoInfo_t *fileName)
{
    DIR *pDir = NULL;
    struct dirent * pEnt = NULL;
    unsigned int cnt = 0;
    char filePath[128] = {0};
    time_t timep;
    time_t oldestTime;
    int tempTime = 0;
    int oldTime =0;
    int maxTimeIndex =0;
    int i = 0;
    int flag = 0;
    struct tm *p;
    struct stat ob;

    pDir = opendir(dirPath);
    if (NULL == pDir || NULL == fileName)
    {
        return -1;
    }

    time(&timep);
    p = localtime(&timep);
    oldestTime = timep;

    while (1) 
    {
        pEnt = readdir(pDir);
        if(pEnt != NULL) 
        {
            if (pEnt->d_type == DT_REG) 
            {
            } 
            else if ((strcmp(pEnt->d_name, ".") == 0) || (strcmp(pEnt->d_name, "..") == 0)) 
            {
                continue;
            }
            else
            {
            }
            cnt++;
        } 
        else 
        {
            break;
        }

        memset(filePath,0,sizeof(filePath));
        
        sprintf(filePath, "%s/%s", dirPath, pEnt->d_name);
        if (stat(filePath, &ob) == -1) 
        {
            continue;
        }

        if(cnt <= 10)
        {
            (fileName + cnt-1)->creatTime = ob.st_mtime;
            uStrSafeCopy((fileName + cnt-1)->name, sizeof(filePath), filePath);
            continue;
        }
        else
        {
            tempTime = ob.st_mtime;
            flag = FALSE;
            for(i = 0; i < 10; i++)
            {
                if(ob.st_mtime < (fileName + i)->creatTime)
                {
                    if(tempTime < (fileName + i)->creatTime)
                    {
                        tempTime = (fileName + i)->creatTime;
                        maxTimeIndex = i ;
                    }
                    flag = TRUE;
                }
            }
            if(flag == TRUE)
            {
                memset((fileName + maxTimeIndex),0,sizeof(capturePhotoInfo_t));
                (fileName + i)->creatTime = ob.st_mtime;
                uStrSafeCopy((fileName + maxTimeIndex)->name, sizeof(filePath), filePath);
            }
        }

        if (oldestTime > ob.st_mtime) 
        {
            memset((fileName + 10),0,sizeof(capturePhotoInfo_t));

            oldestTime = ob.st_mtime;
            uStrSafeCopy((fileName + 10)->name, sizeof(filePath), filePath);
        } 
    }

    closedir(pDir);
    return cnt;
}

status_t sysGetSDCardInfo(char *devicePath, char *mountPath, uint64_t *total, uint64_t *memfree)
{
    int result = 0;
    uint64_t blocksize = 0;
    uint64_t totalsize = 0;
    uint64_t availableDisk = 0;
    struct statfs diskInfo;

    if (NULL == devicePath || NULL == mountPath || NULL == total || NULL == memfree)
    {
        return ERROR;
    }

    if ('\0' == devicePath[0] || '\0' == mountPath[0])
    {
        return ERROR;
    }

    if (0 != access(devicePath, F_OK) || 0 != access(mountPath, F_OK))
    {
        return ERROR;
    }

    memset(&diskInfo, 0, sizeof(diskInfo));

    result = statfs(mountPath, &diskInfo);
    if (result >= 0)
    {
        blocksize = diskInfo.f_bsize;
        totalsize = blocksize * diskInfo.f_blocks;

        availableDisk = diskInfo.f_bavail * blocksize;

        *total = totalsize;
        *memfree = availableDisk;
        result = OK;
    }
    else
    {
        result = ERROR;
    }

    return result;
}

STATIC unsigned long sysMemorySizeInfo()
{
    unsigned long totalMem = 0;
    struct sysinfo info;

    memset(&info, 0, sizeof(sysinfo));
    if (0 == sysinfo(&info))
    {
        totalMem = info.totalram;
    }

    return totalMem;   
}

STATIC unsigned long sysMemFree()
{
    FILE *fp;
    char path[] = "grep MemFree /proc/meminfo | awk '{print $2}'";
    char buffer[128];
    unsigned long memFree = 0;

    fp = popen(path, "r");
    if (fp == NULL) {
        return EXIT_FAILURE;
    }

    if (fgets(buffer, sizeof(buffer), fp) != NULL) {
        buffer[strcspn(buffer, "\n")] = 0;
        memFree = strtoul(buffer, NULL, 10);
    } 

    pclose(fp);

    return memFree;
}

STATIC unsigned long sysMemLeft()
{
    unsigned long leftMem = 0;
    char line[256];
    char buf[32];

    FILE *fp = fopen("/proc/meminfo", "r");
    if (fp == NULL) {
        perror("fopen");
        return 1;
    }

    while (fgets(line, sizeof(line), fp)) 
    {
        memset(buf, 0, sizeof(buf));
        if(!strncmp(line, SYSINFO_AVAILABLE, strlen(SYSINFO_AVAILABLE)))
        {
            sprintf(buf, "%s", line+sizeof(SYSINFO_AVAILABLE));
            leftMem = atoi(buf);
            break;
        }
        else if (!strncmp(line, SYSINFO_FREE, strlen(SYSINFO_FREE)))
        {
            sprintf(buf, "%s", line+sizeof(SYSINFO_FREE));
            leftMem += atoi(buf);
            continue;
        }
        else if (!strncmp(line, SYSINFO_BUFFER, strlen(SYSINFO_BUFFER)))
        {
            sprintf(buf, "%s", line+sizeof(SYSINFO_BUFFER));
            leftMem += atoi(buf);
            continue;
        }
        else if (!strncmp(line, SYSINFO_CACHED, strlen(SYSINFO_CACHED)))
        {
            sprintf(buf, "%s", line+sizeof(SYSINFO_CACHED));
            leftMem += atoi(buf);
            continue;
        }
    }

    fclose(fp);
    return leftMem;
}

STATIC status_t sysInfoLogHeadInfoFree(char **logInfo)
{
    if (NULL == *logInfo)
    {
        return ERROR;
    }

    uFree(*logInfo);
    *logInfo = NULL;

    return OK;
}

STATIC status_t sysInfoLogHeadInfoGet(char **memInfo)
{
    char buf[1024] = {0};
    char mac[32] = {0};
    char itemValue[VSOT_VALUE_MAX_LEN] = {0};
    int32_t offset = 0;
    unsigned long total = 0;
    unsigned long memfree = 0;

    /*model*/
    memset(itemValue, 0, sizeof(itemValue));
    configItemValueGet(CONFIG_MODULE_PROP, "", CONFIG_PROP_MODEL_INFO, itemValue);
    offset += snprintf(buf+offset, sizeof(buf)-offset, "Model: %s\r\n", itemValue);

    /*PID*/
    memset(itemValue, 0, sizeof(itemValue));
    configItemValueGet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_PRODUCT_ID, itemValue);
    offset += snprintf(buf+offset, sizeof(buf)-offset, "PID: %s\r\n", itemValue);

    /*Version*/
    offset += snprintf(buf+offset, sizeof(buf)-offset, "Version: %s\r\n", propGetSoftwareVersion());

    /*Hardware*/
    offset += snprintf(buf+offset, sizeof(buf)-offset, "Hardware: %s\r\n", propGetHardwareVersion());

    /*MAC*/
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITH_COLON);
    offset += snprintf(buf+offset, sizeof(buf)-offset, "MAC: %s\r\n", mac);

    /*ROM*/
    sysInfoRomInfoGet(&total, &memfree, SYS_ROM_DIR_DISK);
    offset += snprintf(buf+offset, sizeof(buf)-offset, "ROM: memTotal: %lu KB / memFree: %lu KB \r\n", total, memfree);

    /*RAM*/
    offset += snprintf(buf+offset, sizeof(buf)-offset, "RAM: memTotal: %lu KB / memAvail: %lu KB / memFree:%lu KB \r\n", (sysMemorySizeInfo() >> 10), sysMemLeft(), sysMemFree());

    *memInfo = uStrGetCopy(buf);
    return OK;
}

STATIC status_t sysInfoRamInfoGet(unsigned long *total, unsigned long *memfree)
{
    if (NULL==total && NULL==memfree)
    {
        vSotDebug(sysInfoStatusLogName, "params error!");
        return ERROR;
    }
    
    if (total)
    {
        *total = (sysMemorySizeInfo() >> 10);
    }

    if (memfree)
    {
        *memfree = sysMemLeft();
    }

    return OK;

}

STATIC unsigned long getFreeDiskSizes()
{
    unsigned long freeSize = 0;
    FILE* mount_table = NULL;
    struct mntent *mount_entry = NULL;
    struct statfs s;

    memset(&s, 0, sizeof(statfs));
    mount_table = setmntent(SYSINFO_MTD_PATH, "r");

    if (mount_table)
    {
        while ((mount_entry = getmntent(mount_table)))
        {   
            if(strcmp(mount_entry->mnt_type, "ubifs")==0 || 0==strcmp(mount_entry->mnt_type, "jffs2") || strcmp(mount_entry->mnt_type, "ext4") == 0)
            {
                if (0 == statfs(mount_entry->mnt_dir, &s))/* 查询文件系统相关信息 */
                {
                    if (s.f_blocks > 0)
                    {
                        freeSize += (unsigned long)((s.f_bfree >> 1) * s.f_bsize); /* 非root用户的剩余空间 */
                    }
                }
                else
                {
                    vSotWarn(sysInfoStatusLogName, "statfs %s failed!\n", mount_entry->mnt_dir);
                }
                
            }
        }
        endmntent(mount_table);
    }
    else
    {
        vSotWarn(sysInfoStatusLogName, "setmntent %s failed!\n", SYSINFO_MTD_PATH);
    }
    if(freeSize)
    {
        freeSize /= 512;
    }
    vSotInfo(sysInfoStatusLogName, "freeSize = %lu.\n", freeSize);
    return freeSize;
}

/**
* @brief 将time_t值解析成格式化字符串
* @param buf 用于保存解析后的值
* @param bufSize buf的大小
* @return OK/ERROR
*/
STATIC status_t sysInfoGetTimeStr(time_t time, char *buf, int32_t bufSize)
{
    time_t now;
    struct tm *tm = NULL;

    if (NULL == buf)
    {
        vSotWarn(sysInfoStatusLogName, "param error!\n");
        return ERROR;
    }

    tm = localtime(&time);

    if (tm)
    {
        snprintf(buf, bufSize, "%d-%02d-%02d %02d:%02d", tm->tm_year + 1900, tm->tm_mon + 1, tm->tm_mday, 
            tm->tm_hour, tm->tm_min);

        return OK;
    }

    return ERROR;
}

STATIC char *sysInfoGetRebootReasonByType(vcoreRebootType_e type)
{
    switch (type)
    {
        case VCORE_REBOOT_SYS: return "vcore sys";
        case VCORE_REBOOT_PROCESS: return "vcore process";
        case VCORE_REBOOT_DEVICE: return "vcore device";
        default: return "invalid type";
    }
}

status_t sysInfoUpdateRebootInfo(vcoreRebootType_e type)
{
    int32_t sd = 0;
    time_t startTime;
    time_t endTime;
    char startTimeStr[VSOT_VALUE_MAX_LEN] = {'\0'};
    char endTimeStr[VSOT_VALUE_MAX_LEN] = {'\0'};
    char inputInfo[SYSINFO_REBOOT_INFO_SIZE_MAX] = {'\0'};
    char filePath[FILE_PATH_LEN_MAX] = {'\0'};
    struct sysinfo info;
    
    sd = sOpen(SDEV_ETC_USER_NAME, SYSINFO_REBOOT_INFO_FILE_NAME);
    if (ERROR == sd)
    {
        vSotInfo(sysInfoStatusLogName, "Can not creat or open %s.\n", SYSINFO_REBOOT_INFO_FILE_NAME);
        return ERROR;
    }

    memset(&info, 0, sizeof(sysinfo));
    memset(&startTime, 0, sizeof(startTime));
    memset(&endTime, 0, sizeof(endTime));

    if (-1 == sysinfo(&info))
    {
        vSotWarn(sysInfoStatusLogName, "get uptime error!\n");
        return ERROR;
    }
        
    /* 上次运行时间加在第一行，重启时间、重启原因插在第二行  */  
    snprintf(inputInfo, sizeof(inputInfo), "0x%x\r\n", info.uptime);
    sWrite(sd, 0, inputInfo, strlen(inputInfo));    
    sClose(sd);
    sd = 0;

    sIoctl(SDEV_ETC_USER_NAME, SYSINFO_REBOOT_INFO_FILE_NAME, STORAGE_IOCTL_FILE_FULL_PATH_GET, filePath);

    time(&endTime);
    startTime = endTime - info.uptime;

    memset(inputInfo, 0, sizeof(inputInfo));
    if (endTime<0 || startTime<0)
    {
        snprintf(inputInfo, sizeof(inputInfo), "sed -i \"1a[error] [error] [%s]\" %s", startTimeStr, endTimeStr, sysInfoGetRebootReasonByType(type), filePath);
    }
    else
    {
        sysInfoGetTimeStr(startTime, startTimeStr, sizeof(startTimeStr));
        sysInfoGetTimeStr(endTime, endTimeStr, sizeof(endTimeStr));
        snprintf(inputInfo, sizeof(inputInfo), "sed -i \"1a[%s] [%s] [%s]\" %s", startTimeStr, endTimeStr, sysInfoGetRebootReasonByType(type), filePath);
    }

    if (vSystem(inputInfo) < 0)
    {
        vSotWarn(sysInfoStatusLogName, "sed command execute failed!\n");
        return ERROR;
    }
    
    //此处需要同步一下，防止重启后，重启信息没有写入flash，导致未更新
    vSystem("sync");
    return OK;
}

STATIC status_t sysInfoLastUptimeGet(char *lastUptime, int32_t bufLen)
{
    int32_t sd = 0;
    int32_t len = 0;
    char *endPtr = NULL;
    
    if (NULL==lastUptime || bufLen<=0)
    {
        vSotWarn(sysInfoStatusLogName, "params error!");
        return ERROR;
    }
    
    if (strlen(gSysInfoLastUptime) > 0)
    {
        snprintf(lastUptime, bufLen, "%s", gSysInfoLastUptime);
        return OK;
    }
    
    sd = sOpen(SDEV_ETC_USER_NAME, SYSINFO_REBOOT_INFO_FILE_NAME);
    if (ERROR == sd)
    {
         vSotInfo(sysInfoStatusLogName, "Can not creat or open %s.\n", SYSINFO_REBOOT_INFO_FILE_NAME);
         return ERROR;
    }

    memset(lastUptime, 0, bufLen);
    memset(gSysInfoLastUptime, 0, sizeof(gSysInfoLastUptime));
    
    if (sReadLine(sd, gSysInfoLastUptime, sizeof(gSysInfoLastUptime)) > 0)
    {
        if (NULL==(endPtr=strchr(gSysInfoLastUptime, '\r')) && NULL==(endPtr=strchr(gSysInfoLastUptime, '\n')))
        {
            vSotDebug(sysInfoStatusLogName, "parsing info failed!");
            uStrSafeCopy(gSysInfoLastUptime, sizeof(gSysInfoLastUptime), SYSINFO_UPTIME_VALUE_DEFAULT);
        }
        else
        {
            *endPtr = '\0'; 
        }
               
    }
    else
    {
        uStrSafeCopy(gSysInfoLastUptime, sizeof(gSysInfoLastUptime), SYSINFO_UPTIME_VALUE_DEFAULT);
        vSotDebug(sysInfoStatusLogName, "get last uptime error!");
    }
    
    snprintf(lastUptime, bufLen, "%s", gSysInfoLastUptime);
    
    sClose(sd);
    sd = 0;
    return OK;
}

status_t sysInfoRomInfoGet(unsigned long *total, unsigned long *memfree, sysRomPartition_e partition)
{
    int result = 0;
    unsigned long tmpSize = 0;
    struct statvfs buf;
    int romSize = 0;

    if (NULL==total && NULL==memfree)
    {
        vSotDebug(sysInfoStatusLogName, "params error!");
        return ERROR;
    }
        
    memset(&buf, 0, sizeof(statvfs));
    switch(partition)
    {
        case SYS_ROM_DIR_DISK:
        {
            if (total)
            {
                romSize = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_ROM_SIZE);
                if (romSize >= 0)
                {
                    *total = (unsigned long)(romSize * 1024);
                }
                else
                {
                    vSotDebug(sysInfoStatusLogName, "get romsize error!");
                }
            }

            if (memfree)
            {
                *memfree = getFreeDiskSizes();
            }
            break;
        }
        case SYS_ROM_DIR_SYS:
        {
            result = statvfs(SYSINFO_ROM_DIR_SYS,&buf);
            if(result >= 0)
            {
                if (total)
                {
                    tmpSize = (unsigned long)((buf.f_blocks * buf.f_frsize) >> 10);
                    *total = tmpSize;
                }

                if (memfree)
                {
                    tmpSize = (unsigned long)((buf.f_bavail * buf.f_frsize) >> 10);
                    *memfree = tmpSize;
                }
            }
            break;
        }
        case SYS_ROM_DIR_USER:
            result = statvfs(SYSINFO_PA3_ROM_DIR_USER,&buf);
            if(result >= 0)
            {
                if (total)
                {
                    tmpSize = (unsigned long)((buf.f_blocks * buf.f_frsize) >> 10);
                    *total = tmpSize;
                }

                if (memfree)
                {
                    tmpSize = (unsigned long)((buf.f_bavail * buf.f_frsize) >> 10) ;
                    *memfree = tmpSize;
                }
            }
            else
            {
                result = statvfs(SYSINFO_ROM_DIR_USER,&buf);
                if(result >= 0)
                {
                    if (total)
                    {
                        tmpSize = (unsigned long)((buf.f_blocks * buf.f_frsize) >> 10);
                        *total = tmpSize;
                    }

                    if (memfree)
                    {
                        tmpSize = (unsigned long)((buf.f_bavail * buf.f_frsize) >> 10);
                        *memfree = tmpSize;
                    }
                }
            }
            break;
        case SYS_ROM_DIR_MAX:
            break;
        default:
            break;

    }

    return OK;
}

STATIC status_t sysInfoCarrierGet(char *netPath, int32_t *carrierStatus)
{
    int32_t sd = 0;
    char buff[32] = {0};
    int32_t readSize = 0;

    if (NULL == netPath || NULL == carrierStatus)
    {
        return ERROR;
    }

    *carrierStatus = 0;
    sd = sOpen(netPath, "carrier");
    if (0 >= sd)
    {
        vSotDebug(sysInfoStatusLogName, "Cannot open the file %s/carrier!\n", netPath);
        return ERROR;
    }
    
    readSize = sRead(sd, 0, buff, sizeof(buff));
    if (0 < sd)
    {
        sClose(sd);
    }
    if (0 >= readSize)
    {
        vSotDebug(sysInfoStatusLogName, "Cannot read the file %s/carrier!\n", netPath);
        return ERROR;
    }

    *carrierStatus = atoi(buff);
    if (0 != *carrierStatus && 1 != *carrierStatus)
    {
        vSotDebug(sysInfoStatusLogName, "Invalid carrier status %d from %s/carrier!\n", *carrierStatus, netPath);
        return ERROR;
    }

    return OK;
}

/* Get each Ethernet port's physical link state: 0 is down and 1 is up. */
STATIC status_t sysInfoCarrierStatusGet(int32_t *eth0CarrierStatus, int32_t *eth1CarrierStatus)
{
    if (NULL == eth0CarrierStatus || NULL == eth1CarrierStatus)
    {
        return ERROR;
    }

    if (OK != sysInfoCarrierGet(SYS_NET_SPEED_PATH, eth0CarrierStatus))
    {
        return ERROR;
    }

    if (OK != sysInfoCarrierGet(SYS_NET_1_SPEED_PATH, eth1CarrierStatus))
    {
        return ERROR;
    }

    return OK;
}

STATIC status_t sysInfoVlanSpeedGet(unsigned long *vlanSpeed)
{
    unsigned long temp = 0;
    int32_t sd = 0;
    int32_t eth0CarrierStatus = 0;
    int32_t eth1CarrierStatus = 0;
    char buff[32] = {0};
    int32_t readSize = 0;
    nmNetType_e netType = NM_NET_TYPE_NONE;
    char *netSpeedPath = NULL;
    
    if (NULL == vlanSpeed)
    {
        vSotDebug(sysInfoStatusLogName, "params error!\n");
        return ERROR;
    }

    netType = nmGetActiveNetworkType();
    switch (netType)
    {
        //wifi模式下也会显示以太网的速率
        case NM_NET_TYPE_ETHERNET:
        
        case NM_NET_TYPE_WIFI:
#ifdef __DUAL_ETHERNET_SUPPORT__
            if (OK != sysInfoCarrierStatusGet(&eth0CarrierStatus, &eth1CarrierStatus))
            {
                *vlanSpeed = temp;
                return ERROR;
            }

            if (1 == eth0CarrierStatus)
            {
                netSpeedPath = SYS_NET_SPEED_PATH;
            }
            else if (1 == eth1CarrierStatus)
            {
                netSpeedPath = SYS_NET_1_SPEED_PATH;
            }
            else
            {
                *vlanSpeed = temp;
                vSotDebug(sysInfoStatusLogName, "Both Ethernet ports have no carrier.\n");
                return OK;
            }
#else
            netSpeedPath = SYS_NET_SPEED_PATH;
#endif
            break;

        case NM_NET_TYPE_MOBILE:
            break;
        default:
            break;
    }

    if (NULL == netSpeedPath)
    {
        *vlanSpeed = temp;
        vSotDebug(sysInfoStatusLogName, "Cannot get network type!\n");
        return ERROR;
    }
    
    sd = sOpen(netSpeedPath, "speed");
    if (0 >= sd)
    {
        *vlanSpeed = temp;
        vSotDebug(sysInfoStatusLogName, "Cannot open the file %s/speed!\n", netSpeedPath);
        return ERROR;
    }
    
    readSize = sRead(sd, 0, buff, sizeof(buff));
    if (0 < sd)
    {
        sClose(sd);
    }
    if (0 >= readSize)
    {
        *vlanSpeed = temp;
        vSotDebug(sysInfoStatusLogName, "Cannot read the file %s/speed!\n", netSpeedPath);
        return ERROR;
    }

    temp = (unsigned long)strtol(buff, NULL, 10);
    *vlanSpeed = temp;
    vSotDebug(sysInfoStatusLogName, "get vlan speed=[%lu]!", *vlanSpeed);
    
    return OK;
}

status_t sysInfoSnGet(char* snBuf, int32_t bufLen)
{
	if (gSnGetCb != NULL)
	{
		gSnGetCb(snBuf, bufLen);
		return OK;
	}
	
	return ERROR;
}

void sysInfoSnGetCbRegister(sysInfoSnGetCb cb)
{
	gSnGetCb = cb;
}

STATIC status_t sysInfoSDcardInfoGet(unsigned long *total, unsigned long *useFree)
{
    uint64_t totalSize = 0;
    uint64_t freeSize = 0;

    char devicePath[FILE_PATH_LEN_MAX] = {0};
    char mountPath[FILE_PATH_LEN_MAX] = {0};

    if (NULL == total && NULL == useFree)
    {
        vSotDebug(sysInfoStatusLogName, "params error!");
        return ERROR;
    }

    sIoctl(SYSINFO_SD_DEVICE_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, devicePath);
    sIoctl(SYSINFO_SD_MOUNT_PATH, "*", STORAGE_IOCTL_FILE_PATH_GET, mountPath);

    if (OK != sysGetSDCardInfo(devicePath, mountPath, &totalSize, &freeSize))
    {
        vSotDebug(sysInfoStatusLogName, "get sdcard info failed.");
        return ERROR;
    }

    if (total)
    {
        *total = (unsigned long)((totalSize/MB));
    }

    if (useFree)
    {
        *useFree = (unsigned long)((totalSize/MB - freeSize/MB));
    }

    return OK;
}

status_t sysInfoDemsgGetProcess(char* pathName) 
{
    unsigned long total = 0, memfree = 0;
    unsigned long max_log_size = 0;
    unsigned long total_bytes = 0;
    unsigned long skip_bytes = 0;
    unsigned long chunk = 0;
    unsigned long read_cnt = 0;
    FILE *dmesgpipe = NULL;
    FILE *size_pipe = NULL;
    FILE *output_file = NULL;
    char read_buf[4096]; 

    // 1. 计算最大日志大小（userdata的10%，最小1KB）
    sysInfoRomInfoGet(&total, &memfree, SYS_ROM_DIR_USER);
    max_log_size = (memfree > 1) ? (memfree * 0.1) * 1024 : 1024;

    // 2. 获取dmesg总字节数（避免申请内存）
    size_pipe = popen("dmesg | wc -c", "r");
    if (size_pipe) 
    {
        if (fscanf(size_pipe, "%lu", &total_bytes) != 1) 
        {
            total_bytes = 0;
        }

        pclose(size_pipe);
        size_pipe = NULL;
    }

    // 3. 计算需跳过的字节数
    skip_bytes = (total_bytes > max_log_size) ? total_bytes - max_log_size : 0;

    // 4. 打开dmesg输出流
    dmesgpipe = popen("dmesg", "r");
    if (!dmesgpipe) 
    {
        vSotError(sysInfoStatusLogName, "popen(dmesg)失败");
        return ERROR;
    }

    // 5. 创建输出文件
    output_file = fopen(pathName, "w");
    if (!output_file) 
    {
        vSotError(sysInfoStatusLogName, "文件创建失败: %s", pathName);
        pclose(dmesgpipe);
        return ERROR;
    }

    // 6. 流式处理：跳过旧日志 + 写入新日志
    // === 阶段1：跳过超限字节 ===
    while (skip_bytes > 0) 
    {
        chunk = (skip_bytes > sizeof(read_buf)) ? sizeof(read_buf) : skip_bytes;
        read_cnt = fread(read_buf, 1, chunk, dmesgpipe);

        skip_bytes -= read_cnt;
    }

    // === 阶段2：写入剩余日志 ===
    while (0 != (read_cnt = fread(read_buf, 1, sizeof(read_buf), dmesgpipe))) 
    {
        fwrite(read_buf, 1, read_cnt, output_file);
    }

    // 7. 资源清理
    pclose(dmesgpipe);
    fclose(output_file);

    vSotDebug(sysInfoStatusLogName, "日志导出成功: %s", pathName);
    return OK;
}

/*使用的同步不关闭机制，不可传输过大的数据，会导致阻塞*/
status_t webExportFileProcess(int32_t sock, appExportFileType_e fileType)
{
    char cmd[FILE_PATH_LEN_MAX] = {'\0'};
    char filePath[FILE_PATH_LEN_MAX]={'\0'};
    char tmpPath[FILE_PATH_LEN_MAX]={'\0'};
    char tarPath[FILE_NAME_LEN_MAX]={'\0'};
    char tarCfgPath[FILE_NAME_LEN_MAX]={'\0'};
    char extra[EXPORT_FILE_BUF_MAX_SIZE] = {'\0'};
    int64_t fdLocal = 0;
    char fileBuffer[EXPORT_FILE_MAX_FD_READ_SIZE] = {'\0'};
    int64_t readLen = 0;
    int64_t totalLen = 0;
    int32_t ret = 0;
    time_t tloc;
    struct tm tm;
    status_t status = OK;

    if (sock <= 0)
    {
        vSotDebug(sysInfoStatusLogName,"socket error");
        return ERROR;
    }

    vSotDebug(sysInfoStatusLogName,"file type = %d",fileType);

    if (APP_EXPORT_DEBUGINFO == fileType)
    {
        sIoctl(SDEV_EXPORT_INFO_NAME, "export_info", STORAGE_IOCTL_FILE_FULL_PATH_GET, tarPath);
        if(0 == access(tarPath,F_OK))
        {
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "rm -rf %s",tarPath);
            vSystem(cmd);
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "mkdir %s",tarPath);
            vSystem(cmd);
        }
        else
        {
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "mkdir %s",tarPath);
            vSystem(cmd);
        }

        /*4g卡日志*/
        memset(filePath, 0, sizeof(filePath));
        sIoctl(SDEV_4G_LOG_FILE_PATH, SDEV_4G_LOG_FILE_NAME, STORAGE_IOCTL_FILE_FULL_PATH_GET, filePath);
        if(0 == access(filePath,F_OK))
        {
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd,sizeof(cmd), "cp %s %s",filePath,tarPath);
            vSystem(cmd);
        }

        /*kernel log*/
        memset(filePath, 0, sizeof(filePath));
        sIoctl(SDEV_VAR_KERNEL_LOG_NAME, WEB_KERNEL_LOG_NAME, STORAGE_IOCTL_FILE_FULL_PATH_GET, filePath);
        if(0 == access(filePath,F_OK))
        {
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd,sizeof(cmd), "cp %s %s",filePath,tarPath);
            vSystem(cmd);
        }
        else
        {
            memset(filePath, 0, sizeof(filePath));
            sIoctl(SDEV_ETC_USER_SYSLOG_NAME, SDEV_DEMSG_LOG_FILE_NAME, STORAGE_IOCTL_FILE_FULL_PATH_GET, filePath);
            if(0 == access(filePath,F_OK))
            {
                memset(cmd, 0, sizeof(cmd));
                snprintf(cmd,sizeof(cmd), "rm -rf %s",filePath);
                vSystem(cmd);
            }
            sysInfoDemsgGetProcess(filePath);
        }

        /*syslog打包*/
        memset(filePath, 0, sizeof(filePath));
        sIoctl(SDEV_ETC_USER_SYSLOG_NAME, "*", STORAGE_IOCTL_FILE_PATH_GET, filePath);
        if(0 == access(filePath,F_OK))
        {
            memset(tmpPath, 0, sizeof(tmpPath));
            snprintf(tmpPath,sizeof(tmpPath), "%s/syslog.tar.gz", tarPath);
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "tar -czf %s -C %s .", tmpPath, filePath);
            vSystem(cmd);
        }

        /*记录重启的文件*/
        memset(filePath, 0, sizeof(filePath));
        sIoctl(SDEV_ETC_USR_SYS_REBOOT_LOG_NAME, WEB_SYS_REBOOT_LOG_NAME, STORAGE_IOCTL_FILE_FULL_PATH_GET, filePath);
        if(0 == access(filePath,F_OK))
        {
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd,sizeof(cmd), "cp %s %s",filePath, tarPath);
            vSystem(cmd);
        }

        /*cfg 文件*/
        snprintf(tarCfgPath,sizeof(tarCfgPath), "%s/cfg",tarPath);
        if(0 == access(tarCfgPath,F_OK))
        {
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "rm -rf %s",tarCfgPath);
            vSystem(cmd);
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "mkdir %s",tarCfgPath);
            vSystem(cmd);
        }
        else
        {
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "mkdir %s",tarCfgPath);
            vSystem(cmd);
        }
        memset(filePath, 0, sizeof(filePath));
        sIoctl(SDEV_CFG_NAME, WEB_DEFAULT_CONFIG_NAME, STORAGE_IOCTL_FILE_FULL_PATH_GET, filePath);
        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd,sizeof(cmd), "cp %s %s",filePath,tarCfgPath);
        vSystem(cmd);

        /*wlan log*/
        memset(filePath, 0, sizeof(filePath));
        sIoctl(SDEV_WLAN_LOG_FILE_PATH, SDEV_WLAN_LOG_FILE_NAME, STORAGE_IOCTL_FILE_FULL_PATH_GET, filePath);
        if(0 == access(filePath,F_OK))
        {
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd,sizeof(cmd), "cp %s %s",filePath,tarCfgPath);
            vSystem(cmd);
        }

        /*vdsp 配置文件*/
        memset(filePath, 0, sizeof(filePath));
        sIoctl(SDEV_USR_VDSP_INFO_NAME, "*", STORAGE_IOCTL_FILE_PATH_GET, filePath);
        if(0 == access(filePath,F_OK))
        {
            memset(tmpPath, 0, sizeof(tmpPath));
            snprintf(tmpPath, sizeof(tmpPath), "%s/vdsp.tar.gz", tarPath);
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd,sizeof(cmd), "tar -czf %s -C %s .", tmpPath, filePath);
            vSystem(cmd);
        }

        /*breakpad 死机文件*/
        memset(filePath, 0, sizeof(filePath));
        sIoctl(SDEV_BREAKPAD_FILE_NAME, "*", STORAGE_IOCTL_FILE_PATH_GET, filePath);
        if(0 == access(filePath,F_OK))
        {
            memset(tmpPath, 0, sizeof(tmpPath));
            snprintf(tmpPath, sizeof(tmpPath), "%s/breakpad.tar.gz", tarPath);
            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd,sizeof(cmd), "tar -czf %s -C %s .", tmpPath, filePath);
            vSystem(cmd);
        }
        
        /*文件打包*/
        memset(filePath, 0, sizeof(filePath));
        sIoctl(SDEV_EXPORT_INFO_NAME, "", STORAGE_IOCTL_FILE_PATH_GET, filePath);
        memset(tmpPath, 0, sizeof(tmpPath));
        snprintf(tmpPath, sizeof(tmpPath), "%s/Export_Debug_Info.tar.gz", filePath);
        memset(cmd, 0, sizeof(cmd));
        snprintf(cmd, sizeof(cmd), "tar -czf %s -C %s .", tmpPath, tarPath);
        vSystem(cmd);
        
        memset(extra, 0, sizeof(extra));
        snprintf(extra, sizeof(extra), "Content-Disposition: attachment; filename=Export_Debug_Info.tar.gz");
        appSendHttpHeaderData(sock, NULL, "application/octet-stream", NULL, extra);
        fdLocal = open(tmpPath, O_RDONLY);
        if (fdLocal < 0)
        {
            vSotError(sysInfoStatusLogName, "open localFile '%s' error.", tmpPath);
            goto finish;
        }
        
        while (1)
        {
            memset(fileBuffer, 0, EXPORT_FILE_MAX_FD_READ_SIZE);
            readLen = read(fdLocal, fileBuffer, EXPORT_FILE_MAX_FD_READ_SIZE);
            if (readLen == 0)
            {
                break;
            }
            if (readLen < 0)
            {
                goto finish;
            }
            totalLen += readLen;
            appSendHttpBodyData(sock, fileBuffer, readLen);
        }

        finish:
            close(fdLocal);
            status = appSendHttpBodyData(sock, "0", 0);

            memset(cmd, 0, sizeof(cmd));
            snprintf(cmd, sizeof(cmd), "rm -rf %s",tmpPath);
            vSystem(cmd);
    }
    else if (APP_EXPORT_WLAN_LOG == fileType)
    {
        ret = configItemValueGetInteger(CONFIG_MODULE_PROP,"",CONFIG_PROP_SUPPORT_WIFI);
        if (0 == ret)
        {
            vSotError(sysInfoStatusLogName, "wifi is not Support!");
            return status;
        }

        memset(filePath, 0, sizeof(filePath));
        sIoctl(SDEV_WLAN_LOG_FILE_PATH, SDEV_WLAN_LOG_FILE_NAME, STORAGE_IOCTL_FILE_FULL_PATH_GET, filePath);
        time(&tloc);
        localtime_r(&tloc, &tm);
        strftime(extra, sizeof(extra), "%Y%m%d%H%M%S", &tm);
        snprintf(tmpPath, sizeof(tmpPath), "Content-Disposition: attachment; filename=%sWlan.log", extra);
        appSendHttpHeaderData(sock, NULL, "application/octet-stream", NULL, tmpPath);
        if(0 == access(filePath,F_OK))
        {
            fdLocal = open(filePath, O_RDONLY);
            if (fdLocal < 0)
            {
                vSotError(sysInfoStatusLogName, "Failed to open wlan log file\n");
            }
            else
            {
                while((readLen = read(fdLocal, fileBuffer, sizeof(fileBuffer))) > 0) 
                {
                    appSendHttpBodyData(sock, fileBuffer, readLen);
                }
            }
        }
        else
        {
            vSotDebug(sysInfoStatusLogName, "wlan log file not exist!");
        }

        close(fdLocal);
        status = appSendHttpBodyData(sock, "0", strlen("0"));

    }
    // else if (APP_EXPORT_SBC_LOG == fileType)
    // {

    // }
    else
    {
        /*do nothing*/
    }

    return status;
}

/**
 * @brief 设备状态信息初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoStatusInit()
{
    int32_t ret = ERROR;
    sysInfoGetCbRegistry_t sysCbRegistry;

    memset(&sysCbRegistry, 0, sizeof(sysInfoGetCbRegistry_t));
    sysCbRegistry.ramCb = sysInfoRamInfoGet;
    sysCbRegistry.romCb = sysInfoRomInfoGet;
    sysCbRegistry.logHeadInfoCb = sysInfoLogHeadInfoGet;
    sysCbRegistry.logHeadInfoFreeCb = sysInfoLogHeadInfoFree;
    sysCbRegistry.lastUpTimeCb = sysInfoLastUptimeGet;
    sysCbRegistry.vlanSpeedCb = sysInfoVlanSpeedGet;
    sysCbRegistry.snInfoCb = sysInfoSnGet;
#ifdef __PLATFORM_MASTER_V4__
    sysCbRegistry.sdCardCb = sysInfoSDcardInfoGet;
#endif
    ret = propSysInfoGetCbRegister(&sysCbRegistry);
    appRegisterExportFile(webExportFileProcess);
    vSotDebug(sysInfoStatusLogName, "system status info init finished!");
    
    return ret;
}

/**
 * @brief 设备状态信息取消初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoStatusUnInit()
{
    vSotDebug(sysInfoStatusLogName, "system status info Uninit finished!");

    return OK;
}
