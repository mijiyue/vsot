/**
 * @file imAppMain.c
 * @brief 负责处理非通话相关的事件
 * @author Candy 2018-12-04
 */

#include "imCoreMain.h"
#include "imAppApi.h"
#include "imApi.h"

#include "vSotBaseDefs.h"
#include "pfmEvent.h"
#include "uEvent.h"
#include "ufsm.h"
#include "tr069Api.h"
#include "tr069Manager.h"
#include "configItemDefine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define IM_APP_OUTPUT_MAX 10
#define IM_APP_INPUT_MAX  10

typedef enum
{
    IM_APP_CARD_IDLE = 0,
    IM_APP_CARD_ADD,     /*加卡状态*/
    IM_APP_CARD_DELETE,  /*删卡状态*/
    
}imAppCardState_e;

/**
 * @brief 网络相关的信息
 */
typedef struct
{
    bool_t netConnected;
    bool_t isIpConflict;
    
}imAppNetInfo_t;

/**
 * @brief SIP相关的信息
 */
typedef struct
{
    bool_t sipRegister;
    
}imAppSipInfo_t;

/**
 * @brief 输入口相关的信息
 */
typedef struct
{
    bool_t inputTrigger;
    bool_t input[IM_APP_INPUT_MAX];
    
}imAppInputInfo_t;

/**
 * @brief 输出口相关的信息
 */
typedef struct
{
    bool_t outputTrigger;
    bool_t output[IM_APP_OUTPUT_MAX];
    
}imAppOutputInfo_t;

/**
 * @brief 读卡器相关的信息
 */
typedef struct
{
    imAppCardState_e cardState; /*读卡器的状态*/
    
}imAppCardInfo_t;

/**
 * @brief 网络相关的信息
 */
typedef struct
{
    imAppNetInfo_t netInfo;
    imAppSipInfo_t sipInfo;
    imAppInputInfo_t inputInfo;
    imAppOutputInfo_t outputInfo;
    imAppCardInfo_t cardInfo;
    bool_t tamperTrigger;
    bool_t cmdState;
    bool_t ateState;
    
}imAppEventInfo_t;

STATIC char *imAppLogName = "vsot.imCore.appMain";
STATIC imAppEventInfo_t gAppEventInfo;
STATIC uStatemachine_t *gAppStateMachine = NULL;


imCoreAppState_e imAppGetCurrentState()
{
    if (TRUE == gAppEventInfo.ateState)
    {
        return IMCORE_APP_STATE_ATE;
    }
    else if (TRUE == gAppEventInfo.cmdState)
    {
        return IMCORE_APP_STATE_CMD;
    }
    
    return IMCORE_APP_STATE_IDLE;
}

void imAppSetCmdState(bool_t value)
{
    gAppEventInfo.cmdState = value;
}


status_t imAppKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    imCoreKeyEvent_t keyEvent;
    imCoreAppState_e curAppState = imAppGetCurrentState();

    keyEvent.key = keyType;
    keyEvent.status = status;

    return uFsmExecute(gAppStateMachine, IMCALL_EVENT_KEY, curAppState, &keyEvent); 
}

/**
 * @brief 系统启动完成需要处理的事情
 */
status_t imAppSystemStartedProcess()
{
    imRingTonePlayWithoutStop(IM_TONE_BOOT);
    
    return OK;
}

/*
 * @brief 监听cfm上报的DTMF事件
 * @param chan 通话的chan
 * @param 收到的DTMF key
 * @return OK/ERROR
 */
STATIC status_t imAppSystemStartedCb()
{
    imCoreMsg_t msg;

    memset(&msg, 0, sizeof(imCoreMsg_t));
    msg.event = IMAPP_EVENT_SYSTEM_STARTED;

    return imCoreMsgSend(&msg);
}

STATIC int32_t imAppPfmEventProcessCb(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    pfmEventChanged_t *pfmEvent = NULL;
    
    pfmEvent = (pfmEventChanged_t*)eventParam;
    if (NULL == pfmEvent)
    {
        vSotDebug(imAppLogName, "param invalid\n");
        return -1;
    }

    vSotInfo(imAppLogName, "pfmEvent=[%d]\n", pfmEvent->type);

    switch (pfmEvent->type)
    {
        case PFM_LINE_REG_STATE:
        {
            if (TRUE==pfmEvent->u.lineReg.allLineError)
            {
                /*所有的线路都注册失败了，通知点灯或者播Tone*/
            }
            
            break;
        }
        case PFM_NEW_UNREAD_MESSAGE:
        case PFM_NEW_UNREAD_MWI:
        case PFM_NEW_UNREAD_CALL:
        case PFM_MUTE_CONFIG_CHANGED:
        case PFM_PHONE_LOCK_CHANGED:
        case PFM_DND_MODE_CHANGED:
        case PFM_LINE_DND_CHANGED:
        case PFM_SPACE_DND_CHANGED:
        case PFM_FWD_CONFIG_CHANGED:
        case PFM_ALWAYS_FWD_CHANGED:
        case PFM_BUSY_FWD_CHANGED:
        case PFM_NOANSWER_FWD_CHANGED:
        case PFM_AUTO_ANSWER_CHANGED:
        {
            break;
        }
        case PFM_IP_CONFLICT:
        {
            /*do nothing*/
            vSotInfo(imAppLogName, "ip \n");
            break;
        }
        case PFM_MSG_SEND_RESULT:
        {
            /*do nothing*/
            vSotInfo(imAppLogName, "send sms result\n");
            break;
        }
        case PFM_BACKLIGHT_CHANGED:
        {
            break;
        }
        case PFM_NET_CONNECTED:
        case PFM_NET_DISCONNECTED:
        case PFM_NET_IP_CHANGED:
        case PFM_IP_OBTAIN_SUCCESS:
        case PFM_IP_OBTAIN_FAILED:
        {
            break;
        }
        case PFM_SYS_REBOOT:
        {
            break;
        }
        case PFM_SYS_STARTED:
        {
            imAppSystemStartedCb();
            break;
        }
        case PFM_STUN_NAT_CHANGED:
        case PFM_AGENT_STATE_CHANGED:
        case PFM_WALLPAPER_CHANGED:
        case PFM_CLICK_TO_TALK_EVENT:
        case PFM_AUTOHEADSET_CONFIG_CHANGED:
        case PFM_MAC_CHECK_RESULT:
        case PFM_PHONE_LOCKDOWN:
        case PFM_MAC_SET_RESULT:
        case PFM_AGENT_SYNC_CHANGED:
        case PFM_DSSICON_CHANGED:
        case PFM_NOTIFY_PUSH_XML:
        case PFM_SSL_CONFIG_CHANGED:
        case PFM_CALL_FORWARDED:
        case PFM_USB_STATUS:
        {
            break;
        }
        default:
        {
            vSotInfo(imAppLogName, "unknown type=[%d]\n", pfmEvent->type);
            break;
        }
    }
    
    return 0;
}

STATIC int32_t imAppTr069EventProcessCb(char *eventName, void *handle,int32_t *eventParam, size_t  paramSize)
{
    int32_t curCallChan = 0;
    cfmCallState_e curCallState = CALL_STATE_IDLE;
    imCoreAppState_e curAppState = IMCORE_APP_STATE_IDLE;
    tr069Msg_t *tr069Event = NULL;
    
    tr069Event = (tr069Msg_t*)eventParam;
    if (NULL == tr069Event)
    {
        vSotDebug(imAppLogName, "param invalid\n");
        return -1;
    }

    vSotInfo(imAppLogName, "tr069Event=[%d]\n", tr069Event->type);
    curCallChan = imCallCallInfoGetCurrentChan();
    curCallState = imCallCallInfoGetCallState(curCallChan);
    curAppState = imAppGetCurrentState();
    
    switch (tr069Event->type)
    {
        case TR069_ACS_CONNECT_SUCCESS:
        {
            if (CALL_STATE_IDLE==curCallState && IMCORE_APP_STATE_IDLE==curAppState && !getPhoneSilentState())
            {
                char value[20];

                memset(value, 0, sizeof(value));
                configItemValueGet(TR069_CONF_TABLE_HEAD, "", TR069_TONE, value);
                if (atoi(value) > 0)
                {
                    imRingTonePlayWithoutStop(IM_TONE_TR069_CONN_SUCCESS);
                }
            }
            break;
        }
        default:
        {
            vSotInfo(imAppLogName, "tr069 event type=[%d]\n", tr069Event->type);
            break;
        }
    }

    return 0;
}

/**
 * @brief imApp模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleInit()
{
    memset(&gAppEventInfo, 0, sizeof(imAppEventInfo_t));
    uEventCare(PFM_EVENT_REPORT_NAME, imAppPfmEventProcessCb, NULL);
    uEventCare(TR069_MSG_EVENT, imAppTr069EventProcessCb, NULL);
    gAppStateMachine = uFsmCreate();

    imAppCmd(gAppStateMachine);
    //imAppAte(gAppStateMachine);
    //imAppIdle(gAppStateMachine);

    vSotDebug(imAppLogName, "imApp init finished!\n");
    return OK;
}

/**
 * @brief imApp模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleUnInit()
{
    if (gAppStateMachine)
    {
        uFsmDestroy(gAppStateMachine);
        gAppStateMachine = NULL;
    }
        
    vSotDebug(imAppLogName, "imApp Uninit finished!\n");
    
    return OK;
}
