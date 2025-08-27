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
#include "mtApi.h"
#include "sockLib.h"

#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>

#ifdef __LINUX_OS__
#include <sys/sysinfo.h>
#endif

#define IM_CMD_EXIT_TIMEOUT   5     /*单位秒，进入命令行模式超时没有动作就退出命令行模式*/
#define IM_CMD_KEY_TIMEOUT    1000  /*单位毫秒，指定时间内没有收到新的按键，按键计数器结束计数*/
#define IM_CMD_DEFAULT_IP     "192.168.1.128"
#define IM_CMD_IP_LEN_MAX     64
#define IM_CMD_VOICE_MOBILE_NETWORK_CONNECTED  "mobileNetworkConnected.wav"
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
    IM_CMD_TYPE_UPDATE,          /*U盘升级*/  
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
    IM_CMD_STATE_WAIT,       /*等待获取IP*/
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
STATIC mmStreamId_t gStreamId = -1;
STATIC char gCmdStrIp[IM_CMD_IP_LEN_MAX];
STATIC uint32_t gCmdReadNumTimerId = 0;
STATIC uint32_t gCmdWaitingTimerId = 0;
STATIC imCmdInfo_t gCmdInfo;
STATIC char voipStr[8] = "voip";
STATIC uMapValue_t imCmdCounterMapCmd[] =
{
    { 0,       IM_CMD_TYPE_EXIT},
    { 1,       IM_CMD_TYPE_READ_IP},
    { 2,       IM_CMD_TYPE_VOICE_ECHO},
    { 3,       IM_CMD_TYPE_CHANGE_IP},
    { 5,       IM_CMD_TYPE_UPDATE},    
    { ERROR,   IM_CMD_TYPE_EXIT},
};

STATIC void imCmdKeyProcess(imCoreKeyEvent_t *keyEvent);
STATIC status_t imCmdUpdateRequest();

STATIC status_t imCmdReadIpTimerOutCb()
{
    imCoreMsg_t msg;

    gCmdReadNumTimerId = 0;
    
    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCMD_EVENT_TIMEOUT;
    msg.u.timerEvent.type = IMCORE_TIMER_READIP;

    return imCoreMsgSend(&msg);
}

STATIC int32_t imCmdNetStateNums(nmNetworkState_e state)
{
    nmNetType_e i;
    int32_t num = 0;
    nmNetworkInfo_t* network;

    for(i = 0; i < NM_NET_TYPE_MAX; i++)
    {
        network = nmGetNetworkInfo(i);
        if(network == NULL)
        {
            continue;
        }
        if(network->mState == state)
        {
            num++;
        }
    }
    return num;
}

void imCmdReadIpTimerProcess()
{
    char *tmpIpStr = NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    int32_t len = 0;

    gCmdReadNumTimerId = 0;
    imRingToneStop(IM_TONE_READ_IP);
    
    if (0 == strlen(gCmdStrIp))
    {
        if(imCmdNetStateNums(NM_STATE_CONNECTED) == 1 && nmGetNetworkState(NM_NET_TYPE_MOBILE) == NM_STATE_CONNECTED)
        {
            memset(fullPath, 0, sizeof(fullPath));
            imToneGetRingPathByCurrentLang(IM_CMD_VOICE_MOBILE_NETWORK_CONNECTED, fullPath, sizeof(fullPath));
            if (strlen(fullPath) == 0 || OK != imRingTonePlayWithReason(IM_TONE_RING, IM_CMD_VOICE_MOBILE_NETWORK_CONNECTED, fullPath, 1, CFM_RING_REASON_MAX))
            {
                vSotInfo(imCmdLogName, "playing mobile error.\n");
            }
        }
        if (imCmdNetStateNums(NM_STATE_CONNECTED) == 0)
        {
            memset(fullPath, 0, sizeof(fullPath));
            imToneGetRingPathByCurrentLang(imToneRingNameGetByType(IM_TONE_NET_DISCONN), fullPath, sizeof(fullPath));
            if (strlen(fullPath) == 0 || OK != imRingTonePlayWithReason(IM_TONE_RING, imToneRingNameGetByType(IM_TONE_NET_DISCONN), fullPath, 1, CFM_RING_REASON_MAX))
            {
                vSotInfo(imCmdLogName, "playing network error.\n");
            }
        }
        imCmdEndProcess();
        
        vSotInfo(imCmdLogName, "readIp complete.\n");
        
        return;
    }
    
    memset(fullPath, 0, sizeof(fullPath));
    imToneAlphanumRingPathGet(gCmdStrIp[0], fullPath, sizeof(fullPath));
    if (OK == imRingTonePlay(IM_TONE_READ_IP, NULL, fullPath))
    {
        len = strlen(gCmdStrIp)-1;
        memmove(gCmdStrIp, gCmdStrIp+1, len);
        gCmdStrIp[len] = '\0';
        gCmdReadNumTimerId = uTimerAdd(imCmdReadIpTimerOutCb, NULL, 1000);
        
    }
    else
    {
        vSotInfo(imCmdLogName, "readIp error.\n");
    }
    
}

STATIC status_t imCmdReadIpStopProcess()
{
    if (IM_CMD_STATE_READIP != gCmdInfo.state)
    {
        vSotInfo(imCmdLogName, "not in readIp state.\n");

        return OK;
    }
    
    /*停止播Tone*/
    if (gCmdReadNumTimerId > 0)
    {
        uTimerDel(gCmdReadNumTimerId);
        gCmdReadNumTimerId = 0;
    }

    memset(gCmdStrIp, 0, sizeof(gCmdStrIp));
    imRingToneStop(IM_TONE_READ_IP);

    imCmdEndProcess();

    return OK;
    
}

STATIC status_t imCmdUpdateCurrentIpString()
{   
    memset(gCmdStrIp, 0, sizeof(gCmdStrIp));
    
    if (NM_IPV6_ONLY != configItemValueGetInteger(NET_MODULE_HEAD, "", NET_WAN_TYPE))
    {
        int enableDHCP = configItemValueGetInteger(NET_MODULE_HEAD, "", NET_DHCP_ENABLED); 
        int enablePPPOE =  configItemValueGetInteger(NET_MODULE_HEAD, "", NET_PPPOE_ENABLE); 
	
        nmLinkProperties_t * property = NULL;
        nmNetType_e nmType = NM_NET_TYPE_ETHERNET;
        struct in_addr addr;
        memset(&addr, 0, sizeof(struct in_addr));
        for(;nmType < NM_NET_TYPE_MAX; nmType++)
        {
            if(nmType != NM_NET_TYPE_MOBILE)
            {
                property = nmGetNonVirtualLinkProperties(nmType);
                if(property && property->mLinkAddress.address.addr.s_addr)
                {
                    addr.s_addr = property->mLinkAddress.address.addr.s_addr;
                    inet_ntoa_b(addr, gCmdStrIp);
                    break;
                }
            }
            else
            {
                break;
            }
        }

        if (imCmdNetStateNums(NM_STATE_CONNECTED) == 0)
        {
            if(!enableDHCP && !enablePPPOE)
            {
                memset(gCmdStrIp, 0, sizeof(gCmdStrIp));
                configItemValueGet(NET_MODULE_HEAD, "", NET_WAN_IP, gCmdStrIp);
            }
            else
            {
                inet_ntoa_b(addr, gCmdStrIp);
            }
        }
    }
    else
    {
        sockIpAddr_t sockIpAddr;
        sockInAddr_t *sockInAddr;
	    
        sockInAddr = nmGetActiveNonVirtualIpv6(NULL);
        if (sockInAddr)
        {
            sockIpAddr.ver = IPVER_IPV6;
            memcpy(&(sockIpAddr.addr), sockInAddr, sizeof(sockInAddr_t));
            sockIpAddrNtop(&sockIpAddr, gCmdStrIp, sizeof(gCmdStrIp));
        }
    
        if (nmGetNetworkState(NM_NET_TYPE_ETHERNET) != NM_STATE_CONNECTED)
        {
            if(!configItemValueGetInteger(NET_MODULE_HEAD, "", NET_IPV6_DHCP_ENABLED))
            {
                configItemValueGet(NET_MODULE_HEAD, "", NET_IPV6_WAN_IP, gCmdStrIp);
            }
        }
    }

    vSotInfo(imCmdLogName, "ip=[%s]\n", gCmdStrIp);

    return OK;
    
}

STATIC status_t imCmdReadIpStartProcess()
{
    if (IM_CMD_STATE_INPUT==gCmdInfo.state || IM_CMD_STATE_WAIT==gCmdInfo.state)
    {
        gCmdInfo.state = IM_CMD_STATE_READIP;

        /*报IP*/
        imCmdUpdateCurrentIpString();

        if (strlen(gCmdStrIp) || (imCmdNetStateNums(NM_STATE_CONNECTED) == 1 && nmGetNetworkState(NM_NET_TYPE_MOBILE) == NM_STATE_CONNECTED))
        {
            imCmdReadIpTimerProcess();
        }
        else
        {
            imRingTonePlayWithoutStop(IM_TONE_RING_ERROR);
            imCmdEndProcess();
        }
    }
    else
    {
        imRingTonePlayWithoutStop(IM_TONE_RING_ERROR);
        imCmdEndProcess();
    }

    return OK;
}

status_t imCmdIpObtainSuccessProcess()
{
    if (IM_CMD_STATE_WAIT == gCmdInfo.state)
    {
        if (gCmdWaitingTimerId > 0)
        {
            uTimerDel(gCmdWaitingTimerId);
            gCmdWaitingTimerId = 0;
        }
        
        imCmdReadIpStartProcess();
    }
    else
    {
        /* do nothing */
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
    char value[20];
    int32_t type = -1;
    vSotDebug(imCmdLogName, "echo start");
    
    if (gStreamId >= 0)
    {
        vSotInfo(imCmdLogName, "already echo.\n");
        return ERROR;
    }

    memset(&param, 0, sizeof(mmStreamParam_t));
    param.type = MM_STREAM_AUDIO;
    param.codec = MM_CODEC_OPUS;
    param.codecInfo.codecNum = 1;
    param.codecInfo.codecParam[0].codec = MM_CODEC_OPUS;
    param.codecInfo.codecParam[0].ingressPt = 107;
    param.codecInfo.codecParam[0].egressPt = 107;
    param.media.audio.ptime = 20;
    param.rtp.ver = MM_IPV4;
    param.rtp.localRtpPort = 40000;
    param.rtp.localRtcpPort = 40000 + 1;
    param.ingressPt = 107;
    param.rtp.remoteAddr.v4 = htonl(inet_addr("127.0.0.1"));
    param.rtp.remoteRtpPort = 40000;
    param.rtp.remoteRtcpPort = 40000 + 1;
    param.egressPt = 107;
    param.direction = MM_DIR_SENDRECV;
    param.media.audio.dtmf.mode = MM_DTMF_2833;
    param.media.audio.dtmf.ingressPt = 101;
    param.media.audio.dtmf.egressPt = 101;
    
    if(param.codec = MM_CODEC_OPUS)
    {
        memset(value, 0, sizeof(value));
        configItemValueGet(MM_CONF_TABLE_HEAD, "", CONFIG_MM_OPUS_SAMPLE_RATE, value);
        type = atoi(value);
        param.media.audio.codec.opus.sampleRate = type;
    }

    gStreamId = mmStreamCreate(&param);
    if (OK == setPhoneAudioDevMode(AUDIO_DEV_HANDFREE))
    {
        return mmDeviceAttach(MM_DEV_AUDIO_HANDSFREE, gStreamId);
    }

    vSotInfo(imCmdLogName, "echo stream create error.\n");
    
    return ERROR;
}

STATIC status_t imCmdVoiceEchoStop()
{
    if (gStreamId < 0)
    {
        vSotInfo(imCmdLogName, "not in echo state.\n");
        
        return ERROR;
    }
    
    mmDeviceDetach(gStreamId);
    mmStreamDestroy(gStreamId);
    setPhoneAudioDevMode(AUDIO_DEV_NONE);
    gStreamId = -1;

    vSotInfo(imCmdLogName, "echo stop success.\n");
    
    return OK;
}

status_t imLineInVoiceEcho(bool_t on)
{
    if (on == TRUE)
    {
        return imCmdVoiceEchoStart();
    }
    else
    {
        return imCmdVoiceEchoStop();
    }
}

STATIC status_t imCmdVoiceEchoProcess(bool_t on)
{
    if (TRUE==on)
    {
        if (IM_CMD_STATE_ECHO == gCmdInfo.state)
        {
            vSotInfo(imCmdLogName, "already echo state.\n");
            
            return ERROR;
        }
        else if (IM_CMD_STATE_INPUT==gCmdInfo.state)
        {
            gCmdInfo.state = IM_CMD_STATE_ECHO;
            /*语音回环*/
            imCmdVoiceEchoStart();
        }
        else
        {
            imRingTonePlayWithoutStop(IM_TONE_RING_ERROR);
            imCmdEndProcess();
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

status_t imCmdExtVoiceEchoProcess(bool_t on)
{
    if (TRUE==on)
    {
        gCmdInfo.state = IM_CMD_STATE_ECHO; 
        imCmdVoiceEchoStart();
    }
    else
    {
        /*结束语音回环*/
        imCmdVoiceEchoStop();
        imCmdEndProcess();
    }
    
    return OK;
}
status_t imCmdWaitingTimeOutProcess()
{

    return imCmdEndProcess();
}

STATIC status_t imCmdWaitingTimeOutCb()
{
    imCoreMsg_t msg;

    gCmdWaitingTimerId = 0;
    
    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCMD_EVENT_TIMEOUT;
    msg.u.timerEvent.type = IMCORE_TIMER_CMDWAITING;

    return imCoreMsgSend(&msg);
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
        gCmdInfo.state = IM_CMD_STATE_WAIT;
        configItemValueSet(NET_MODULE_HEAD, "", NET_DHCP_ENABLED, "1");
        configApplySave();
        gCmdWaitingTimerId = uTimerAddSec((void *)imCmdWaitingTimeOutCb, NULL, IM_CMD_EXIT_TIMEOUT);

        return OK;
    }
    //else
    {
        struct in_addr addr;
        
        memset(&addr, 0, sizeof(struct in_addr));
        addr.s_addr = ip;

        /*报IP*/
        imCmdReadIpStartProcess();
        vSotInfo(imCmdLogName, "ip=[%s]\n", inet_ntoa(addr));
    }
    
    return OK;
}

status_t imCmdTimeOutProcess()
{
    imCmdType_e cmdType = 0;
    
    cmdType = uMapValueById(imCmdCounterMapCmd, gCmdInfo.counter);

    imRingToneStop(IM_TONE_CMD_INPUT);
    gCmdInfo.counter = 0;
    gCmdInfo.timerId = 0;

    switch(cmdType)
    {
        case IM_CMD_TYPE_READ_IP:
        {
            imCmdReadIpStartProcess();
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
            if (IM_CMD_STATE_READIP!=gCmdInfo.state && IM_CMD_STATE_WAIT!=gCmdInfo.state)
            {
                imCmdEndProcess();
            }
            
            break;
        }
        case IM_CMD_TYPE_UPDATE:
        {
            imCmdEndProcess();
            imCmdUpdateRequest();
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

STATIC status_t imCmdUpgradeFileNameGet(char *cmd, int32_t len)
{
    DIR *dir = NULL;
    struct dirent *ptr = NULL;
    int32_t length = 0;

    dir = opendir("/mnt/udisk");
    if (dir)
    {
        while((ptr = readdir(dir)) != NULL)
        {
            if (0==strncmp(voipStr, ptr->d_name, strlen(voipStr)))
            {
                length = strlen(ptr->d_name);
                if (*(ptr->d_name + length-1) == 'z' && *(ptr->d_name + length-2) == '.')
                {
                    snprintf(cmd, len, "/mnt/udisk/%s", ptr->d_name);
                    break;
                }
            }
        }
        
        closedir(dir);
    }

    dir = opendir("/mnt/sd");
    if (dir)
    {
        while((ptr = readdir(dir)) != NULL)
        {
            if (0==strncmp(voipStr, ptr->d_name, strlen(voipStr)))
            {
                length = strlen(ptr->d_name);
                if (*(ptr->d_name + length-1) == 'z' && *(ptr->d_name + length-2) == '.')
                {
                    snprintf(cmd, len, "/mnt/sd/%s", ptr->d_name);
                    break;
                }
            }
        }
        
        closedir(dir);
    }

    dir = opendir("/mnt/sdcard");
    if (dir)
    {
        while((ptr = readdir(dir)) != NULL)
        {
            if (0==strncmp(voipStr, ptr->d_name, strlen(voipStr)))
            {
                length = strlen(ptr->d_name);
                if (*(ptr->d_name + length-1) == 'z' && *(ptr->d_name + length-2) == '.')
                {
                    snprintf(cmd, len, "/mnt/sdcard/%s", ptr->d_name);
                    break;
                }
            }
        }
        closedir(dir);
    }

    return OK;
}

STATIC status_t imCmdUpdateRequest()
{
    mtUpdateResult_e ret = MT_UPDATE_RESULT_NONE;
    mtRequestInfo_t requestInfo;
    char fileName[128];
    int32_t fd = 0;
    
    memset(fileName, 0, sizeof(fileName));
    imCmdUpgradeFileNameGet(fileName, sizeof(fileName));
    if (strlen(fileName) && -1 != access(fileName, F_OK))
    {
        fd = open(fileName, O_RDONLY);
        if (fd >= 0)
        {
            memset(&requestInfo, 0, sizeof(mtRequestInfo_t));
            requestInfo.mode = MT_FILE_UPDATE_BLOCKING;
            requestInfo.infc = MT_UPDATE_INTERFACE_WEB;
            requestInfo.from = MT_UPDATE_FROM_FD;
            requestInfo.fileType = MT_FILE_UPDATE_SYS;
            requestInfo.fileName = fileName;
            requestInfo.digest = NULL;
            requestInfo.key = NULL;
            requestInfo.requestParam.fromFd.fd = fd;
            requestInfo.requestParam.fromFd.boundary = NULL;
            ret = mtUpdateRequest(&requestInfo);
            if (ret != MT_UPDATE_RESULT_OK)
            {
                vSotDebug(imCmdLogName, "file[%s] mtUpdateRequest error!\n", fileName);
                return ERROR;
            }
            else
            {
                return OK;
            }
            
        }
        else
        {
            vSotDebug(imCmdLogName, "file[%s] open error!\n", fileName);
            return ERROR;
        }
    }
    else
    {
        vSotDebug(imCmdLogName, "file[%s] is not exist!\n", fileName);
        return ERROR;
    }
    
    return ERROR;
    
}

/* 参数 */
STATIC void imCmdKeyProcess(imCoreKeyEvent_t *keyEvent)
{
    if (NULL==keyEvent || KEY_STATUS_RELEASED!=keyEvent->status)
    {
        vSotDebug(imCmdLogName, "param error!\n");
        return;     
    }
    
    vSotInfo(imCmdLogName, "current state=[%d]\n", gCmdInfo.state);
    switch(gCmdInfo.state)
    {
        case IM_CMD_STATE_INPUT:
        {
            imRingToneStop(IM_TONE_CMD_INPUT);

            if (gCmdInfo.timerId > 0)
            {
                gCmdInfo.counter++;
                uTimerRefresh(gCmdInfo.timerId, IM_CMD_KEY_TIMEOUT);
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
            imCmdReadIpStopProcess();
            break;
        }
        case IM_CMD_STATE_ECHO:
        {
            /*停止语音回环*/
            imCmdVoiceEchoProcess(FALSE);
            break;
        }
        case IM_CMD_STATE_WAIT:
        {
            if (gCmdWaitingTimerId > 0)
            {
                uTimerDel(gCmdWaitingTimerId);
                gCmdWaitingTimerId = 0;
            }
            /* 不用加 break; */
        }
        case IM_CMD_STATE_NONE:
        default:
        {
            imCmdEndProcess();
            vSotInfo(imCmdLogName, "state=[%d] do not process keyType=[%d]", gCmdInfo.state, keyEvent->key);
            break;
        }
    }
   
}

STATIC status_t imCmdTimeOutCb()
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMCMD_EVENT_TIMEOUT;
    msg.u.timerEvent.type = IMCORE_TIMER_CMDEXIT;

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
    imRingTonePlay(IM_TONE_CMD_INPUT, imToneRingNameGetByType(IM_TONE_CMD_INPUT), NULL);
    gCmdInfo.state = IM_CMD_STATE_INPUT;
    gCmdInfo.counter = 0;
    gCmdInfo.timerId = uTimerAddSec((void *)imCmdTimeOutCb, NULL, IM_CMD_EXIT_TIMEOUT);
    imAppSetCmdState(TRUE);
   
    return OK;
}

status_t imReadIPStartProcess()
{   
    vSotInfo(imCmdLogName, "readip start!\n");

    if (IM_CMD_STATE_NONE != gCmdInfo.state)
    {
        vSotInfo(imCmdLogName, "imCmd already started!\n");
        return ERROR;
    }

    gCmdInfo.counter = 0;
    gCmdInfo.timerId = 0;
    imAppSetCmdState(TRUE);
    gCmdInfo.state = IM_CMD_STATE_INPUT;
    imCmdReadIpStartProcess();
    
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
    imAppSetCmdState(FALSE);
    
    return OK;
}

status_t imCmdInterruptedProcess()
{
    switch(gCmdInfo.state)
    {
        case IM_CMD_STATE_INPUT:
        {
            imRingToneStop(IM_TONE_CMD_INPUT);
            imCmdEndProcess();
            break;
        }
        case IM_CMD_STATE_READIP:
        {
            /*停止报IP*/
            imCmdReadIpStopProcess();
            break;
        }
        case IM_CMD_STATE_ECHO:
        {
            /*停止语音回环*/
            imCmdVoiceEchoProcess(FALSE);
            break;
        }
        case IM_CMD_STATE_WAIT:
        case IM_CMD_STATE_NONE:
        default:
        {
            imCmdEndProcess();
            vSotInfo(imCmdLogName, "state=[%d] do not process");
            break;
        }
    }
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
    memset(&gCmdInfo, 0, sizeof(imCmdInfo_t));
    
    vSotDebug(imCmdLogName, "imCmd Uninit finished!\n");
    
    return OK;
}
