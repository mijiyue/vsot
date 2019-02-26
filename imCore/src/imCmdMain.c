/**
 * @file imCmdMain.c
 * @brief 负责命令行模式的处理
 * @author Candy 2018-12-04
 */

#include "imCoreMain.h"
#include "imAppApi.h"
#include "imApi.h"

#include "vSotBaseDefs.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "nmApi.h"
#include "mmApi.h"
#include "mmRtpRelay.h"
#include "uTimer.h"
#include "uMap.h"
#include "ufsm.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#ifdef __LINUX_OS__
#include <sys/sysinfo.h>
#endif

#define IM_CMD_EXIT_TIMEOUT   5     /*单位秒，进入命令行模式超时没有动作就退出命令行模式*/
#define IM_CMD_KEY_TIMEOUT    1000  /*单位毫秒，指定时间内没有收到新的按键，按键计数器结束计数*/
#define IM_CMD_DEFAULT_IP     "192.168.1.179"
#define IM_CMD_IP_LEN_MAX     32
/**
 * @brief 命令行模式下可以处理的命令类型
 */
typedef enum
{
    IM_CMD_TYPE_EXIT = 0,        /*退出命令行模式*/
    IM_CMD_TYPE_READ_IP,         /*报IP*/
    IM_CMD_TYPE_CHANGE_IP,       /*切换网络模式，不需要管理员密码*/
    IM_CMD_TYPE_VOICE_ECHO,      /*语音回环*/
    IM_CMD_TYPE_CLEAR_CONFIG,    /*清配置*/
    IM_CMD_TYPE_FACTORY_RESET,   /*恢复出厂设置*/
    IM_CMD_TYPE_REBOOT,          /*重启*/
    IM_CMD_TYPE_CHANGE_NETMODE,  /*切换网络模式，需要管理员密码*/  
    
    IM_CMD_TYPE_MAX,
    
}imCmdType_e;

/**
 * @brief 命令行模式的状态
 */
typedef enum
{
    IM_CMD_STATE_NONE = 0,   /*非命令行模式*/
    IM_CMD_STATE_INPUT,      /*等待命令输入状态*/
    IM_CMD_STATE_READIP,     /*报IP状态*/
    IM_CMD_STATE_ECHO,       /*语音回环状态*/
    
    IM_CMD_STATE_MAX,
    
}imCmdSubState_e;

/**
 * @brief 命令行模式的相关信息
 */
typedef struct
{
    imCmdSubState_e state;  /*状态*/
    int32_t counter;   /*收到了几次按键*/
    uint32_t timerId;
    
}imCmdInfo_t;

STATIC char *imCmdLogName = "vsot.imCore.cmdMain";
STATIC mmStreamId_t gStreamId = 0;
STATIC cfmAudioDev_e gDevId = AUDIO_DEV_NONE;
STATIC char gCmdStrIp[IM_CMD_IP_LEN_MAX];
STATIC uint32_t gCmdReadNumTimerId = 0;
STATIC imCmdInfo_t gCmdInfo;
STATIC uMapValue_t imCmdCounterMapCmd[] =
{
    { 0,       IM_CMD_TYPE_EXIT},
    { 1,       IM_CMD_TYPE_READ_IP},
    { 2,       IM_CMD_TYPE_CHANGE_IP},
    { 3,       IM_CMD_TYPE_VOICE_ECHO},
    { ERROR,   IM_CMD_TYPE_EXIT},
};

STATIC void imCmdReadIpTimerProcess()
{
    char *tmpIpStr = NULL;
    char fullPath[FILE_PATH_LEN_MAX];

    if (0 == strlen(gCmdStrIp))
    {
        imCmdEndProcess();
        return;
    }
    
    memset(fullPath, 0, sizeof(fullPath));
    imToneAlphanumRingPathGet(gCmdStrIp[0], fullPath, sizeof(fullPath));
    
    if (OK == imRingTonePlay(fullPath, TRUE))
    {
        tmpIpStr = gCmdStrIp;
        memcpy(gCmdStrIp, tmpIpStr+1, strlen(tmpIpStr));
        gCmdStrIp[strlen(tmpIpStr)] = '\0';
        gCmdReadNumTimerId = uTimerAdd(imCmdReadIpTimerProcess, NULL, 700);
    }
}

STATIC status_t imCmdReadIpProcess(bool_t on)
{
    struct in_addr addr;
    
    if (TRUE==on)
    {
        if (IM_CMD_STATE_INPUT==gCmdInfo.state)
        {
            gCmdInfo.state = IM_CMD_STATE_READIP;
            /*报IP*/
            memset(gCmdStrIp, 0, sizeof(gCmdStrIp));
            memset(&addr, 0, sizeof(struct in_addr));
            addr.s_addr = nmGetActiveIp(NULL);
            inet_ntoa_b(addr, gCmdStrIp);
            vSotInfo(imCmdLogName, "ip=[%s]\n", gCmdStrIp);
            imCmdReadIpTimerProcess();
        }
    }
    else
    {
        /*停止报IP*/
        imCmdEndProcess();
    }
    
    return OK;
}

/**
 * @brief 命令行状态的初始化函数
 * @param imAppStateMachine 状态机
 * @return 无
 */
void imAppCmd(uStatemachine_t *imAppStateMachine)
{
    if (NULL == imAppStateMachine)
    {
        vSotDebug(imCmdLogName, "imAppCmd imAppStateMachine get error\n");
        return;
    }
    
    uFsmAdd(imAppStateMachine, IMCALL_EVENT_KEY, IMCORE_APP_STATE_CMD, (ufsmMethodCb)imCmdKeyProcess); 
}

STATIC status_t imCmdVoiceEchoStart()
{
    mmStreamParam_t param;

    memset(&param, 0, sizeof(mmStreamParam_t));
    param.type = MM_STREAM_AUDIO;
    param.codec = MM_CODEC_G729;
    param.codecInfo.codecNum = 1;
    param.codecInfo.codecParam[0].codec = MM_CODEC_G729;
    param.codecInfo.codecParam[0].ingressPt = 18;
    param.codecInfo.codecParam[0].egressPt = 18;
    param.media.audio.ptime = 20;
    param.rtp.ver = MM_IPV4;
    param.rtp.localRtpPort = 40000;
    param.rtp.localRtcpPort = 40000 + 1;
    param.ingressPt = 18;
    param.rtp.remoteAddr.v4 = htonl(inet_addr("127.0.0.1"));
    param.rtp.remoteRtpPort = 40000;
    param.rtp.remoteRtcpPort = 40000 + 1;
    param.egressPt = 18;
    param.direction = MM_DIR_SENDRECV;
    
    gStreamId = mmStreamCreate(&param);
    gDevId = AUDIO_DEV_HANDFREE;
    
    if (OK == setPhoneAudioDevMode(gDevId))
    {
        return mmDeviceAttach(MM_DEV_AUDIO_HANDSFREE, gStreamId);
    }

    return ERROR;
}

STATIC status_t imCmdVoiceEchoStop()
{
    mmDeviceDetach(gStreamId);
    mmStreamDestroy(gStreamId);
    gDevId = AUDIO_DEV_NONE;
    return setPhoneAudioDevMode(gDevId);
}

STATIC status_t imCmdVoiceEchoProcess(bool_t on)
{
    if (TRUE==on)
    {
        if (IM_CMD_STATE_INPUT==gCmdInfo.state)
        {
            gCmdInfo.state = IM_CMD_STATE_ECHO;
            /*语音回环*/
            imCmdVoiceEchoStart();
        }
    }
    else
    {
        /*结束语音回环*/
        imCmdVoiceEchoStop();
        imCmdEndProcess();
    }
    
    return OK;
}

STATIC status_t imCmdChangeNetModeWithoutPwdProcess()
{
    uint32_t ip = 0;
    
    ip = nmGetActiveNonVirtualIp(NULL);
    if (0==ip)
    {
        /*没有获取到IP，切静态IP*/
        configItemValueSet(NET_MODULE_HEAD, "", NET_DHCP_ENABLED, "0");
        configItemValueSet(NET_MODULE_HEAD, "", NET_PPPOE_ENABLE, "0");
        configApplySave();
    }
    else if (ip==inet_addr(IM_CMD_DEFAULT_IP))
    {
        /*默认静态IP，切为动态IP*/
        configItemValueSet(NET_MODULE_HEAD, "", NET_DHCP_ENABLED, "1");
        configApplySave();
    }
    else
    {
        struct in_addr addr;
        
        memset(&addr, 0, sizeof(struct in_addr));
        addr.s_addr = ip;

        /*报IP*/
        imCmdReadIpProcess(TRUE);
        vSotInfo(imCmdLogName, "ip=[%s]\n", inet_ntoa(addr));
    }
    
    return OK;
}

status_t imCmdTimeOutProcess()
{
    imCmdType_e cmdType = 0;
    
    cmdType = uMapValueById(imCmdCounterMapCmd, gCmdInfo.counter);
    
    gCmdInfo.counter = 0;
    gCmdInfo.timerId = 0;

    switch(cmdType)
    {
        case IM_CMD_TYPE_READ_IP:
        {
            imCmdReadIpProcess(TRUE);
            break;
        }
        case IM_CMD_TYPE_VOICE_ECHO:
        {
            imCmdVoiceEchoProcess(TRUE);
            break;
        }
        case IM_CMD_TYPE_CHANGE_IP:
        {
            imCmdChangeNetModeWithoutPwdProcess();
            if (IM_CMD_STATE_READIP != gCmdInfo.state)
            {
                imCmdEndProcess();
            }
            
            break;
        }
        case IM_CMD_TYPE_EXIT:
        default:
        {
            imCmdEndProcess();
            break;
        }
    }
    
    return OK;
    
}
/* 参数 */
status_t imCmdKeyProcess(imCoreKeyEvent_t *keyEvent)
{
    if (NULL==keyEvent || KEY_STATUS_RELEASED!=keyEvent->status)
    {
        return ERROR;     
    }
    
    switch(gCmdInfo.state)
    {
        case IM_CMD_STATE_INPUT:
        {
            if (gCmdInfo.timerId > 0)
            {
                gCmdInfo.counter++;
                uTimerRefresh(gCmdInfo.timerId, IM_CMD_KEY_TIMEOUT);

                if (gCmdReadNumTimerId > 0)
                {
                    uTimerDel(gCmdReadNumTimerId);
                    gCmdReadNumTimerId = 0;
                }
                imRingToneStop();
            }
            else
            {
                imCmdEndProcess();
                vSotInfo(imCmdLogName, "timer error, check...\n");
            }
            
            break;
        }
        case IM_CMD_STATE_READIP:
        {
            /*停止报IP*/
            imCmdReadIpProcess(FALSE);
            break;
        }
        case IM_CMD_STATE_ECHO:
        {
            /*停止语音回环*/
            imCmdVoiceEchoProcess(FALSE);
            break;
        }
        case IM_CMD_STATE_NONE:
        default:
        {
            imCmdEndProcess();
            vSotInfo(imCmdLogName, "state=[%d] do not process keyType=[%d]", gCmdInfo.state, keyEvent->key);
            break;
        }
    }

    return OK;
    
}

STATIC status_t imCmdTimeOutCb()
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCMD_EVENT_TIMEOUT;

    return imCoreMsgSend(&msg);
}

status_t imCmdStartProcess()
{   
    vSotInfo(imCmdLogName, "imCmd start!\n");

    if (IM_CMD_STATE_NONE != gCmdInfo.state)
    {
        vSotInfo(imCmdLogName, "imCmd already started!\n");
        return ERROR;
    }

    /*播Tone*/ 
    imRingTonePlay(imToneRingNameGetByType(IM_TONE_CMD_INPUT), FALSE);
    gCmdInfo.state = IM_CMD_STATE_INPUT;
    gCmdInfo.counter = 0;
    gCmdInfo.timerId = uTimerAddSec((void *)imCmdTimeOutCb, NULL, IM_CMD_EXIT_TIMEOUT);
    imAppSetCmdState(TRUE);
   
    return OK;
}

status_t imCmdEndProcess()
{
    vSotInfo(imCmdLogName, "imCmd exit!\n");
    
    if (gCmdInfo.timerId > 0)
    {
        uTimerDel(gCmdInfo.timerId);
        gCmdInfo.timerId = 0;
    }

    gCmdInfo.state = IM_CMD_STATE_NONE;
    gCmdInfo.counter = 0;

    /*停止播Tone*/
    if (gCmdReadNumTimerId > 0)
    {
        uTimerDel(gCmdReadNumTimerId);
        gCmdReadNumTimerId = 0;
    }
    imRingToneStop();
    imAppSetCmdState(FALSE);


    return OK;
}


/**
 * @brief imCmd模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCmdModuleInit()
{
    memset(&gCmdInfo, 0, sizeof(imCmdInfo_t));
    vSotDebug(imCmdLogName, "imCmd init finished!\n");
    
    return OK;
}

/**
 * @brief imCmd模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCmdModuleUnInit()
{
    vSotDebug(imCmdLogName, "imCmd Uninit finished!\n");
    
    return OK;
}
