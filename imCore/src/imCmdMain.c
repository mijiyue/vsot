/**
 * @file imCmdMain.c
 * @brief 负责命令行模式的处理
 * @author Candy 2018-12-04
 */

#include "imCoreMain.h"

#include "vSotBaseDefs.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "nmApi.h"
#include "uTimer.h"
#include "uMap.h"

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
STATIC imCmdInfo_t gCmdInfo;
STATIC uMapValue_t imCmdCounterMapCmd[] =
{
    { 0,       IM_CMD_TYPE_EXIT},
    { 1,       IM_CMD_TYPE_READ_IP},
    { 2,       IM_CMD_TYPE_VOICE_ECHO},
    { 3,       IM_CMD_TYPE_CHANGE_IP},
    { ERROR,   IM_CMD_TYPE_EXIT},
};

STATIC status_t imCmdReadIpProcess(bool_t on)
{
    if (TRUE==on)
    {
        if (IM_CMD_STATE_INPUT==gCmdInfo.state)
        {
            gCmdInfo.state = IM_CMD_STATE_READIP;
            /*报IP*/
        }

        imCmdEndProcess();
    }
    else
    {
        /*停止报IP*/
        imCmdEndProcess();
    }
    
    return OK;
}

STATIC status_t imCmdVoiceEchoProcess(bool_t on)
{
    if (TRUE==on)
    {
        if (IM_CMD_STATE_INPUT==gCmdInfo.state)
        {
            gCmdInfo.state = IM_CMD_STATE_ECHO;
            /*语音回环*/
        }

        imCmdEndProcess();
    }
    else
    {
        /*结束语音回环*/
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
        //imCmdReadIpProcess();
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
            break;
        }
        case IM_CMD_TYPE_VOICE_ECHO:
        {
            break;
        }
        case IM_CMD_TYPE_CHANGE_IP:
        {
            imCmdChangeNetModeWithoutPwdProcess();
            imCmdEndProcess();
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

status_t imCmdKeyProcess(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    switch(gCmdInfo.state)
    {
        case IM_CMD_STATE_INPUT:
        {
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
            imCmdEndProcess();
            break;
        }
        case IM_CMD_STATE_ECHO:
        {
            /*停止语音回环*/
            imCmdEndProcess();
            break;
        }
        case IM_CMD_STATE_NONE:
        default:
        {
            imCmdEndProcess();
            vSotInfo(imCmdLogName, "state=[%d] do not process keyType=[%d]", gCmdInfo.state, keyType);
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
    
    gCmdInfo.state = IM_CMD_STATE_INPUT;
    gCmdInfo.counter = 0;
    gCmdInfo.timerId = uTimerAddSec((void *)imCmdTimeOutCb, NULL, IM_CMD_EXIT_TIMEOUT);
    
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
    //imStopRing();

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
