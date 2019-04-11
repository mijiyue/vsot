/**
 * @file  sysInfoStatus.c
 * @brief system status info
 * @author Shawn 2019-03-26
 */

#include "sysInfoApi.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include "configApi.h"
#include "configItemDefine.h"
#include "uString.h"
#include "propApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/sysinfo.h>
#include <sys/vfs.h>
#include <mntent.h>

#define SYSINFO_MTD_PATH     "/proc/mounts"   /*文件系统描述文件*/
#define SYSINFO_ROM_DIR_SYS  "/"              /*ROM 下的系统分区*/ 
#define SYSINFO_ROM_DIR_USER "/mnt/userdata"  /*ROM 下的用户分区，一般存放用户数据*/
#define SYSINFO_ROM_SIZE_MAX 16

STATIC char *sysInfoStatusLogName = "vsot.sysInfo.status";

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

STATIC unsigned long sysMemLeft()
{
    unsigned long leftMem = 0;
    struct sysinfo info;

    memset(&info, 0, sizeof(sysinfo));
    if (0 == sysinfo(&info))
    {
        leftMem = info.freeram;
    }

    return leftMem;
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
        *total = sysMemorySizeInfo();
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
        mount_entry = getmntent(mount_table);

        while(mount_entry)
        {
            /*only the types of ubifs and jffs2 are stored the disk*/
            if(strcmp(mount_entry->mnt_type, "ubifs")==0 || 0==strcmp(mount_entry->mnt_type, "jffs2"))
            {
                if (0 == statfs(mount_entry->mnt_dir, &s))/* 查询文件系统相关信息 */
                {
                    if (s.f_blocks > 0)
                    {
                        freeSize += (int)(s.f_bavail * s.f_bsize); /* 非root用户的剩余空间 */
                    }
                }
                else
                {
                    vSotDebug(sysInfoStatusLogName, "statfs %s failed!\n", mount_entry->mnt_dir);
                }
                
            }
            mount_entry = getmntent(mount_table);
        }
        endmntent(mount_table);
    }
    return freeSize;
}


STATIC status_t sysInfoRomInfoGet(unsigned long *total, unsigned long *memfree, sysRomPartition_e partition)
{
    struct statfs buf;
    int result = 0;

    if (NULL==total && NULL==memfree)
    {
        vSotDebug(sysInfoStatusLogName, "params error!");
        return ERROR;
    }
        
    memset(&buf, 0, sizeof(statfs));
    switch(partition)
    {
        case SYS_ROM_DIR_DISK:
        {
            if (total)
            {
                *total = (unsigned long)(SYSINFO_ROM_SIZE_MAX * 1024 * 1024);
            }

            if (memfree)
            {
                *memfree = getFreeDiskSizes();
            }
            break;
        }
        case SYS_ROM_DIR_SYS:
        {
            result = statfs(SYSINFO_ROM_DIR_SYS,&buf);
            if(result >= 0)
            {
                if (total)
                {
                    *total = (unsigned long)(buf.f_blocks * buf.f_frsize);
                }

                if (memfree)
                {
                    *memfree = (unsigned long)(buf.f_bfree * buf.f_frsize);
                }
            }
            break;
        }
        case SYS_ROM_DIR_USER:
            result = statfs(SYSINFO_ROM_DIR_USER,&buf);
            if(result >= 0)
            {
                if (total)
                {
                    *total = (unsigned long)(buf.f_blocks * buf.f_frsize);
                }

                if (memfree)
                {
                    *memfree = (unsigned long)(buf.f_bfree * buf.f_frsize);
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

    ret = propSysInfoGetCbRegister(&sysCbRegistry);
    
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

