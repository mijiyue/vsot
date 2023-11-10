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
#include "imCoreMain.h"
#include "ulist.h"
#include "uString.h"
#include "uMem.h"
#include "uTimer.h"
#include "uMap.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "storageApi.h"
#include "pfmEvent.h"
#include "pfmRing.h"
#include "configApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IM_CORE_ERROR_TIMEOUT       3   /*单位秒，播放错误提示音的超时时间*/
#define IM_TONE_LANG_LEN          64
#define IM_TONE_DEFAULT_LANG_DIR  "en" /* 默认语言目录 */
#define IM_TONE_DEFAULT_HIDE_DIR  "hide" /*默认隐藏音乐目录*/
#define IM_TONE_FILE_STAR         "star.wav"
#define IM_TONE_FILE_POUND        "pound.wav"
#define IM_TONE_FILE_DOT          "dot.wav"
#define IM_TONE_FILE_COLON        "colon.wav"
#define IM_TONE_SMS               "3.wav"
#define IM_RING_NAME_DEFAULT      "4.wav"
#define IM_TONE_FILE_BOOT         "5.wav"
#define IM_TONE_FILE_CMD_INPUT    "6.wav"
#define IM_TONE_FILE_END          "7.wav"
#define IM_TONE_NET_CONNECTED     "netConnected.wav"
#define IM_TONE_NET_DISCONNECT    "netDisconnect.wav"
#define IM_RING_NAME_1KHZ_0DB     "1khz_0db.wav"

STATIC char gRingName[128];
STATIC imToneType_e gRingToneType = IM_TONE_NONE;
STATIC char *imToneLogName = "vsot.imCore.toneMain";
STATIC uMapString_t toneTypeMap2RingName[] =
{
    { IM_TONE_BOOT,               IM_TONE_FILE_BOOT},
    { IM_TONE_CMD_INPUT,          IM_TONE_FILE_CMD_INPUT},
    { IM_TONE_RING_ERROR,         IM_RING_NAME_DEFAULT},
    { IM_TONE_TR069_CONN_SUCCESS, IM_TONE_SMS},
    { IM_TONE_CALL_END,           IM_TONE_FILE_END},
    { IM_TONE_RING_1KHZ_0DB,      IM_RING_NAME_1KHZ_0DB},
    { IM_TONE_NET_CONN,           IM_TONE_NET_CONNECTED},
    { IM_TONE_NET_DISCONN,        IM_TONE_NET_DISCONNECT},
        
    { ERROR,                      IM_RING_NAME_DEFAULT},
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

STATIC char* imCoreRingType2String(imToneType_e type)
{
    switch(type)
    {
        case IM_TONE_NONE:           return "none";
        case IM_TONE_BOOT:           return "welcome";
        case IM_TONE_CMD_INPUT:      return "cmd input";
        case IM_TONE_INPUT_TRIGGER:  return "input trigger";
        case IM_TONE_OUTPUT_TRIGGER: return "output trigger";
        case IM_TONE_TAMPER_TRIGGER: return "tamper trigger";
        case IM_TONE_TONE:           return "tone";
        case IM_TONE_READ_IP:        return "read ip";
        case IM_TONE_RING_ERROR:     return "error.wav";
        case IM_TONE_RING_1KHZ_0DB:  return "1khz_0db.wav";
        case IM_TONE_VMD_TRIGGER:    return "vmd trigger";
        case IM_TONE_PSWD_OK:        return "pswd ok";
        case IM_TONE_PSWD_ERROR:     return "pswd error";
        case IM_TONE_CARD_ISSUE:     return "card issue";
        case IM_TONE_CARD_REVOKE:    return "card revoke";
        case IM_TONE_CARD_OK:        return "card ok";
        case IM_TONE_CARD_ERROR:     return "card error";
        case IM_TONE_DOOR_LOCK:      return "door lock";
        case IM_TONE_DUAL_AUTH:      return "dual auth";  
        case IM_TONE_KEY_TEST_OK:    return "key test ok";        /* 按键测试通过 */
        case IM_TONE_TR069_CONN_SUCCESS:    return "tr069 conn success";
        case IM_TONE_CALL_END:              return "call end";
        case IM_TONE_RING:                  return "ring";
        case IM_TONE_DOOR_OPEN_OK:          return "door open ok";
        case IM_TONE_DOOR_OPEN_ERROR:       return "door open error";
        case IM_TONE_DOOR_CLOSE:            return "door close";
        case IM_TONE_DOOR_SENSON:           return "door sensor";
        case IM_TONE_NO_ENTRY:              return "door no entry";
        default: return "unknown";
    }

    return "";
}

status_t imToneGetRingPathByCurrentLang(char *fileName, char *fullPath, size_t size)
{
    char tmpPath[FILE_PATH_LEN_MAX];
    char language[IM_TONE_LANG_LEN];
    
    if (NULL==fileName || 0==strlen(fileName) || NULL==fullPath)
    {
        return ERROR;
    }
    
    memset(language, 0, sizeof(language));
    configItemValueGetWithLen(CONFIG_PFM_MODULE, CONFIG_PFM_DISPLAYINPUT, CONFIG_PFM_DEFAULTLLANGUAGE, language, sizeof(language));
    if (0 == strlen(language))
    {
        uStrSafeCopy(language, sizeof(language), IM_TONE_DEFAULT_LANG_DIR);
    }

    /*先检查用户自定义的铃声*/
    memset(tmpPath, 0, sizeof(tmpPath));
    snprintf(tmpPath, sizeof(tmpPath), "%s/%s", SDEV_ETC_DEFALUT_RING_NAME, language);
    if (OK == sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        return sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, fullPath);
    }

    /*检查系统自带的铃声*/
    memset(tmpPath, 0, sizeof(tmpPath));
    snprintf(tmpPath, sizeof(tmpPath), "%s/%s", SDEV_ETC_USER_RING_NAME, language);
    if (OK == sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        return sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, fullPath);
    }
    

    /*如果从当前语言对应目录下找不到，找英文的默认文件*/   
    if (0 != strcmp(language, IM_TONE_DEFAULT_LANG_DIR))
    {
        /*先检查用户自定义的铃声*/
        memset(tmpPath, 0, sizeof(tmpPath));
        snprintf(tmpPath, sizeof(tmpPath), "%s/%s", SDEV_ETC_DEFALUT_RING_NAME, IM_TONE_DEFAULT_LANG_DIR);
        if (OK == sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_CHECK, NULL))
        {
            return sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, fullPath);
        }

        /*检查系统自带的铃声*/
        memset(tmpPath, 0, sizeof(tmpPath));
        snprintf(tmpPath, sizeof(tmpPath), "%s/%s", SDEV_ETC_USER_RING_NAME, IM_TONE_DEFAULT_LANG_DIR);
        if (OK == sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_CHECK, NULL))
        {
            return sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, fullPath);
        }
    }
    
    return ERROR;
}

status_t imToneGetRingPathByHide(char *fileName, char *fullPath, int32_t size)
{
    char tmpPath[FILE_PATH_LEN_MAX];
    
    if (NULL==fileName || 0==strlen(fileName) || NULL==fullPath)
    {
        return ERROR;
    }

    memset(tmpPath, 0, sizeof(tmpPath));
    snprintf(tmpPath, sizeof(tmpPath), "%s/%s", SDEV_ETC_DEFALUT_RING_NAME, IM_TONE_DEFAULT_HIDE_DIR);
    if (OK == sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_CHECK, NULL))
    {
        return sIoctl(tmpPath, fileName, STORAGE_IOCTL_FILE_FULL_PATH_GET, fullPath);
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
        case ':':
            snprintf(fileName, sizeof(fileName), "%s", IM_TONE_FILE_COLON);
            break;
        default:
            if (isdigit(alphanum))
            {
                snprintf(fileName, sizeof(fileName), "%c.wav", alphanum);
            }
            else
            {
                snprintf(fileName, sizeof(fileName), "%c.wav", alphanum);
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

/*停止tone音和ring*/
status_t imToneAndRingStop()
{
    if (IM_TONE_NONE != gRingToneType)
    {
        /*停止播放*/
        if (IM_TONE_TONE == gRingToneType)
        {
            cfmStopTone();
        }
        else
        {
            cfmStopRing();
        }
    }

    return OK;
}

/*播放tone 音*/
status_t imTonePlay(cfmToneType_e toneType)
{
    imToneAndRingStop();

    gRingToneType = IM_TONE_TONE;
    
    cfmPlayTone(toneType);
}

status_t imRingTonePlay(imToneType_e type, char *name, char *path)
{
    return imRingTonePlayWithTimes(type, name, path, 0);
}

status_t imRingTonePlayWithReason(imToneType_e type, char *name, char *path, int32_t times, cfmRingReason_e reason)
{  
    status_t ret = ERROR;
    char fullPath[FILE_PATH_LEN_MAX];
    char ringName[FILE_NAME_LEN_MAX];
    char *pathStr = NULL;
    char *nameStr = NULL;

    vSotDebug(imToneLogName, "curRingType=[%s], newRingType=[%s], newRing=[%s], path=[%s], times=[%d]\n",
        imCoreRingType2String(gRingToneType), imCoreRingType2String(type), NULL==name?"":name, NULL==path?"":path, times);
    
    if (IM_TONE_NONE != gRingToneType)
    {
        /*停止播放*/
        if (IM_TONE_TONE == gRingToneType)
        {
            cfmStopTone();
        }
        else
        {
            if(0 <= imRingCheckPriorityByReason(reason))
            {
                cfmStopRingWithReason(reason);//相同优先级Ring需要播放新的 T56959
            }
            else
            {
                vSotWarn(imToneLogName, "High priority ring is playing.\n");
                return ERROR;
            }
        }
    }
    
    if (NULL!=path && 0!=strlen(path))
    {
        pathStr = path;
    }
    else
    {
        if (NULL!=name && 0!=strlen(name))
        {
            nameStr = name;
        }
        else
        {
            memset(ringName, 0, sizeof(ringName));
            uStrSafeCopy(ringName, sizeof(ringName), IM_RING_NAME_DEFAULT);
            nameStr = ringName;
        }
        
        memset(fullPath, 0, sizeof(fullPath));
        pfmRingNameCheck(nameStr, fullPath);
        pathStr = fullPath; 
    }

    if (NULL==pathStr || 0==strlen(pathStr))
    {
        gRingToneType = IM_TONE_TONE;

        cfmPlayTone(TONE_ERROR_KEY);
        vSotDebug(imToneLogName, "no ring file found, play error tone\n");
        taskDelay(20);
        cfmStopTone();
        return ERROR;
    }
    else
    {
        //cfmStopRingWithReason(reason);
        cfmPlayRingWithReason(pathStr, times, reason);

        if (IM_TONE_DOOR_OPEN_OK == type || IM_TONE_DOOR_OPEN_ERROR == type || IM_TONE_DOOR_CLOSE == type)
        {
            cfmCallState_e callState = CALL_STATE_IDLE;
            int32_t curChan = 0;

            curChan = currentCallGet();
            callState = cfmCallStateGet(curChan);

            if (CALL_STATE_TALKING == callState)
            {
                vSotDebug(imToneLogName, " play ring to remote, curChan=[%d] callState=[%d]\n", curChan, callState);
                cfmPlayRingToRemote(curChan, pathStr);
            }
        }

        gRingToneType = type;

        uStrSafeCopy(gRingName, sizeof(gRingName), pathStr);

        vSotDebug(imToneLogName, "play ring ringName=[%s], times=[%d]\n", pathStr, times);
    }
    
    return OK;
    
}

status_t imRingTonePlayWithTimes(imToneType_e type, char *name, char *path, int32_t times)
{
    return imRingTonePlayWithReason(type, name, path, times, CFM_RING_REASON_DEFAULT);
}

status_t imRingToneStopWithReason(imToneType_e type, cfmRingReason_e reason)
{
    vSotDebug(imToneLogName, "current ring type=[%s], stop ring [%s]!\n", 
            imCoreRingType2String(gRingToneType), imCoreRingType2String(type));
    
    if (IM_TONE_NONE==gRingToneType)
    {
        /*do nothing*/
    }
    else if (IM_TONE_TONE == gRingToneType)
    {
        cfmStopTone();
        gRingToneType = IM_TONE_NONE;
    }
    else if (type !=gRingToneType)
    {
        /*高优先级在播，低优先级发起停止，需要将待恢复的音乐删除*/
        imRingRestoreRingDelByReason(reason);
    }
    else
    {
        cfmStopRingWithReason(reason);
        gRingToneType = IM_TONE_NONE;
    }

    return OK;
}

status_t imRingToneStop(imToneType_e type)
{
    return imRingToneStopWithReason(type, CFM_RING_REASON_DEFAULT);
}


status_t imRingTonePlayWithoutStop(imToneType_e type)
{
    char fullPath[FILE_PATH_LEN_MAX] = {0};
    
    imToneGetRingPathByHide(imToneRingNameGetByType(type), NULL, sizeof(fullPath));
    imRingTonePlay(type, NULL, fullPath);
    
    uTimerAddSec((void *)imRingToneStop, (void*)type, IM_CORE_ERROR_TIMEOUT);

    return OK;
}

status_t imRingToneEndNotify(pfmEventChanged_t *pfmEvent)
{
    if (NULL==pfmEvent || NULL==pfmEvent->u.ringResult.ringPath)
    {
        return ERROR;
    }
    
    vSotInfo(imToneLogName, "receive ring stop event.\n");
    
    if (0==strcmp(gRingName, pfmEvent->u.ringResult.ringPath))
    {
        gRingToneType = IM_TONE_NONE;
    }
    
    imRingStopWithEvent(pfmEvent->u.ringResult.ringPath);
    
    return OK;
}

