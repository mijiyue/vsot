/**
 * @file toneMain.c
 * @brief 负责Tone的处理
 * @author Candy 2018-12-12
 */

#include "imApi.h"
#include "cfmApi.h"
#include "coreKeyDefs.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "ulist.h"
#include "uString.h"
#include "uMem.h"
#include "uTimer.h"
#include "uMap.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "storageApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IM_TONE_LANG_LEN          64
#define IM_TONE_DEFAULT_LANG_DIR  "en" /* 默认语言目录 */
#define IM_TONE_FILE_STAR         "star.wav"
#define IM_TONE_FILE_POUND        "pound.wav"
#define IM_TONE_FILE_DOT          "dot.wav"
#define IM_TONE_FILE_ERROR        (SDEV_ETC_DEFALUT_RING_NAME"/en/error.wav")

STATIC int32_t gRingToneFlag = 0;
STATIC char *imToneLogName = "vsot.imCore.toneMain";
STATIC uMapString_t toneTypeMap2RingName[] =
{
    { IM_TONE_BOOT,      "boot.wav" },
    { IM_TONE_CMD_INPUT, "cmdInput.wav" },
        
    { ERROR,             "error.wav"},
};
 
/**
 * @brief imTone模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imToneModuleInit()
{
    vSotDebug(imToneLogName, "imTone init finished!\n");
    
    return OK;
}

/**
 * @brief imTone模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imToneModuleUnInit()
{
    vSotDebug(imToneLogName, "imTone Uninit finished!\n");
    
    return OK;
}

STATIC status_t imToneGetRingPathByCurrentLang(char *fileName, char *fullPath, size_t size)
{
    char tmpPath[FILE_PATH_LEN_MAX];
    char language[IM_TONE_LANG_LEN];
    
    if (NULL==fileName || 0==strlen(fileName) || NULL==fullPath)
    {
        return ERROR;
    }
    
    memset(language, 0, sizeof(language));
    memset(tmpPath, 0, sizeof(tmpPath));
    memset(fullPath, 0, size);
    
    configItemValueGetWithLen(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_DEFAULTLLANGUAGE, language, sizeof(language));
    if (0 == strlen(language))
    {
        strcpy(language, IM_TONE_DEFAULT_LANG_DIR);
    }

    snprintf(tmpPath, size, "%s/%s", SDEV_ETC_DEFALUT_RING_NAME, language);
    if (OK == sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        /* case: /etc/default/ring/en/1.wav */
        return sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, fullPath);
    }
    else
    {
        /*如果从当前语言对应目录下找不到，找英文的默认文件*/   
        if (0 == strcmp(language, IM_TONE_DEFAULT_LANG_DIR))
        {
            return ERROR;
        }
        
        memset(tmpPath, 0, sizeof(tmpPath));
        
        snprintf(tmpPath, size, "%s/%s", SDEV_ETC_DEFALUT_RING_NAME, IM_TONE_DEFAULT_LANG_DIR);
        if (OK == sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_CHECK, NULL))
        {
            return sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, fullPath);
        }
        else
        {
            memset(fullPath, 0, size);
        }
    }
    
    return ERROR;
}

/**
 * @brief 获取数字字符完整铃声文件路径的API
 * @param alphanum IP/字母数
 * @param fullPath 获取铃声文件完整路径的存储区
 * @param size 文件完整路径buf的大小
 * @return OK/ERROR
 */ 
status_t imToneAlphanumRingPathGet(char alphanum, char *fullPath, int32_t size)
{  
    char fileName[FILE_NAME_LEN_MAX];

    if (NULL == fullPath)
    {
        return ERROR;
    }
    
    memset(fileName, 0, sizeof(fileName));
      
    switch (alphanum)
    {
        case '*':
            snprintf(fileName, sizeof(fileName), "%s", IM_TONE_FILE_STAR);
            break;
        case '#':
            snprintf(fileName, sizeof(fileName), "%s", IM_TONE_FILE_POUND);
            break;
        case '.':
            snprintf(fileName, sizeof(fileName), "%s", IM_TONE_FILE_DOT);
            break;
        default:
            if (isdigit(alphanum))
            {
                strcpy(fileName, "_.wav");
                fileName[0] = alphanum;
            }
            break;
    }
    
    if (strlen(fileName) <= 0)
    {
        return ERROR;
    }
    else
    {
        return imToneGetRingPathByCurrentLang(fileName, fullPath, size);
    }
}
    
char *imToneRingNameGetByType(imToneType_e type)
{
    return uMapStringById(toneTypeMap2RingName, type);
}

status_t imRingTonePlay(char *ringName, bool_t isFullPath)
{  
    status_t ret = ERROR;
    char fullPath[FILE_PATH_LEN_MAX];
    
    if (NULL==ringName || 0==strlen(ringName))
    {
        return ERROR;    
    }
    
    vSotDebug(imToneLogName, "ringName=[%s]\n", ringName);
    gRingToneFlag = 1;
    
    if (TRUE == isFullPath)
    {
        cfmStopRing();
        return cfmPlayRing(ringName);
    }

    memset(fullPath, 0, sizeof(fullPath));
    
    if (ERROR == (ret=pfmRingNameCheck(ringName, fullPath)))
    {
        ret = imToneGetRingPathByCurrentLang(ringName, fullPath, sizeof(fullPath));
    }

    if (ERROR == ret)
    {
        uStrSafeCopy(fullPath, sizeof(fullPath), IM_TONE_FILE_ERROR);
    }

    cfmStopRing();  
    return cfmPlayRing(fullPath);   
}

status_t imRingToneStop()
{
    if (1 == gRingToneFlag)
    {
        cfmStopRing();
        cfmStopTone();
    }
    gRingToneFlag = 0;
    return OK;
}

