/**
 * @file imCoreMain.h
 * @brief imCore模块对外提供的接口
 * @author  Candy 2018-12-03
 */
#ifndef _IM_CORE_MAIN_H_
#define _IM_CORE_MAIN_H_

#include "coreBaseTypes.h"
#include "coreKeyDefs.h"
#include "coreBaseDefs.h"
#include "cfmApi.h"
#include "ufsm.h"
#include "dsskeyApi.h"
#include "imAppApi.h"
#include "dmApi.h"

#ifdef __cplusplus
extern "C"
{
#endif


/**
 * @brief 收到按键事件的参数结构
 */
typedef struct
{
    vCoreKey_e key;  /*按键类型*/
    vCoreKeyStatus_e status;  /*按键的状态*/
}imCoreKeyEvent_t;

/**
 * @brief 收到号码更新事件的参数结构
 */
typedef struct
{
    char number[E164_LEN_MAX];
    bool_t update;
    int32_t line;
    
}imCallNumUpdateEvent_t;

/**
 * @brief 存储收到call info changed 事件信息
 */
typedef struct
{
    int32_t chan;  /*通话ID*/       
    cfmCallState_e state;  /*通话状态*/
}imCallChangedEvent_t;

/**
 * @brief 当前通话变了事件参数
 */
typedef struct
{
    int32_t chan;  /*变为当前路的通话标示*/
}imCallCurChangedEvent_t;

/**
 * @brief 存储收到call notify事件信息
 */
typedef struct
{
    int32_t chan;  /*通话ID*/       
    cfmNotifyType_e type;  /*cfm上报notify的类型*/
}imCallNotifyEvent_t;

/**
 * @brief 收到DTMF事件
 */
typedef struct
{
    int32_t chan;
    vCoreKey_e dtmf;
}imCallDtmfRecv_t;

/**
 * @brief imCore收到的事件类型
 */
typedef enum
{
    IMCALL_EVENT_KEY = 0,         /*收到按键*/
    IMCALL_NUMBER_UPDATE,         /*收到需要更新号码*/
    IMCALL_EVENT_CALL_CHANGED,    /*call info changed*/
    IMCALL_EVENT_CALL_NOTIFY,     /*收到call notify*/
    IMCALL_EVENT_CURRENT_CHANGED, /*当前通话变了*/
    IMCALL_EVENT_DTMF_RECEIVED,   /*收到DTMF事件*/
    IMCALL_EVENT_CONFIG_CHANGED,  /*imCallConfig changed*/

    IMAPP_EVENT_SYSTEM_STARTED,   /*收到系统启动完成的消息*/
    IMAPP_EVENT_ATE_START,        /*start ATE*/
    IMAPP_EVENT_ATE_EXIT,         /*exit ATE*/
    IMAPP_EVENT_NET_CONNETED,     /*网络连接*/
    IMAPP_EVENT_NET_DISCONNETCED, /*网络断开*/
    IMAPP_EVENT_IP_OBTAIN_SUCCESS,/*收到系统上报的获取IP成功事件*/
    IMAPP_EVENT_COMEBACK_IDLE,    /*状态机回到IDLE状态*/
    IMCMD_EVENT_TIMEOUT,          /*所有定时器超时处理*/
    IMLED_EVENT_DSSKEY,           /*收到dsskey的led变化事件*/
    IMLED_EVENT_STATE_UPDATE,     /*LED更新事件*/
    IMLCD_EVENT_WAKEUP,           /*唤醒屏幕，重置熄屏计时器*/
    IMLED_EVENT_SAVE_POWER,       /*节能模式更新事件*/
}imCoreEventType_e;

/**
 * @brief 定时器的类型
 */
typedef enum
{
    IMCORE_TIMER_CMDEXIT = 0, /*命令行模式*/
    IMCORE_TIMER_CMDWAITING,  /*命令行模式下等待获取动态IP*/
    IMCORE_TIMER_READIP, /*报IP*/
    IMCORE_TIMER_TALKINGOUT,/*通话定时*/
    IMCORE_TIMER_LED,    /*点灯*/
    
}imCoreTimerType_e;

/**
 * @brief 定时器超时
 */
typedef struct
{
    uint32_t timerId;
    imCoreTimerType_e type;  /*定时器的类型*/
    
}imCoreTimerEvent_t;

/**
 * @brief dsskey的led变化事件类型
 */
typedef enum
{
    IMCORE_LED_CALL_CHANGED,
    IMCORE_LED_KEY_STATE_CHANGED,    
    
}imLedDsskeyEventType_e;

/**
 * @brief 应用状态发生变化时上报的结构体类型
 */
typedef struct 
{
    dsskeyAppType_e type;
    dsskeyMcastListenStatus_e mcastListenState;      /*上报MCAST Listerning的状态*/
    
}imLedDsskeyAppChangedEvent_t;

/**
 * @brief dsskey的led变化事件
 */
typedef struct
{
    int32_t keyIndex;
    imLedDsskeyEventType_e type;
    dsskeyCallStatus_e status;
    imLedDsskeyAppChangedEvent_t dssAppChangedEvent;
    
}imLedDsskeyEvent_t;

typedef struct
{
    imLedType_e index;
    dmLedCtl_e action;
    dmLedColor_e color;
    
}imLedUpdateEvent_t;

/**
 * @brief 节能模式更新事件
 */
typedef struct
{
    bool_t mode;                    /*节能模式的状态*/
}imLedSavePowerEvent_t;

/**
 * @brief imCore接收事件的参数定义 
 */
typedef struct
{
    imCoreEventType_e event;   /*imCore收到的事件类型*/

    union
    {
        imCoreKeyEvent_t keyEvent;              /*按键事件的参数*/
        imCallNumUpdateEvent_t numberUpdate;    /*号码更新事件的参数*/
        imCallChangedEvent_t callInfo;          /*call info changed 事件的参数*/
        imCallCurChangedEvent_t currentChanged; /*当前通话变了的事件参数*/
        imCallNotifyEvent_t callNotifyInfo;     /*call notify事件参数*/
        imCallDtmfRecv_t dtmfRecv;              /*收到DTMF事件*/
        imCoreTimerEvent_t timerEvent;          /*定时器超时*/
        imLedDsskeyEvent_t ledKeyEvent;         /*dsskey点灯事件*/
        imLedUpdateEvent_t ledUpdateEvent;      /*更新灯状态的事件*/
        imLedSavePowerEvent_t ledSavePowerEvent;     /*节能模式更新事件*/
    }u;
    
}imCoreMsg_t;

typedef enum
{
    IMAPP_LINEIN_DISABLE = 0,                   /*禁止*/
    IMAPP_LINEIN_TALKING,                       /*仅通话开启line in*/
    IMAPP_LINEIN_LOCAL_PLAYBACK,                /*仅语音回环开启line in*/
    IMAPP_LINEIN_ALL,                           /*通话与语音回环都开启line in*/
}imAppLineInState_e;

/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
status_t imCoreMsgSend(imCoreMsg_t *msg);


/*------------------- 通话相关内部API  ----------------------*/

/**
 * @brief 收到CallInfo变化的处理
 * @param chan 变化的chan
 * @param state 通话状态
 */
status_t imCallInfoChangedProcess(int32_t chan, cfmCallState_e state);

/*
 * @brief 处理音量加减键
 * @param on TRUE:音量键,FALSE:音量减
 * @return OK/ERROR
 */
status_t imCallVolumeKeyProcess(bool_t on);

/*
 * @brief 处理Ring和Talking音量循环键
 * @return OK/ERROR
 */
status_t imCallVolumeCircleKeyProcess();
status_t imCallVolumeCircleLongKeyProcess();


/**
 * @brief 通话中按键的处理
 * @param keyType 按键类型
 * @param status 按键状态
 * @return OK/ERROR
 */
status_t imCallKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status);

/**
 * @brief 收到DTMF后的处理
 * @param chan 通话的chan
 * @param dtmf 收到的 DTMF key
 */
status_t imCallDtmfReceivedProcess(int32_t chan, vCoreKey_e dtmf);

/**
 * @brief 设置当前通话的chan，待机设为-1
 * @param chan 要设置的chan
 * @return OK/ERROR
 */
status_t imCallCurrentChanChangedProcess(int32_t chan);


/**
 * @brief imCall模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleInit();

/**
 * @brief xgui进行imCore模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleExtInit();

/**
 * @brief imCall模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleUnInit();


/*--------------- 应用相关的内部接口 -------------------*/

status_t imAppKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status);

status_t imAppLineInEchoProcess(imCoreMsg_t msg);

/**
 * @brief 系统启动完成需要处理的事情
 */
status_t imAppSystemStartedProcess();

/**
 * @brief 命令行状态的初始化函数
 * @param imAppStateMachine 状态机
 * @return 无
 */
void imAppCmd(uStatemachine_t *imAppStateMachine);

/**
* @brief 状态机回到IDLE状态
* @param 无
* @return 无
**/
status_t imAppStateComeBackIdle();

/**
 * @brief 是否开启line in语音回环
 * @param TRUE/FALSE
 * @param 无
 **/
status_t imLineInVoiceEcho(bool_t on);

/**
 * @brief imApp模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleInit();

/**
 * @brief imApp模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imAppModuleUnInit();


/*------------------- LED相关内部API   -------------*/

/**
 * @brief imLed模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imLedModuleInit();

/**
 * @brief imLed模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imLedModuleUnInit();

/*-------------------- 命令行模式内部API ---------------*/
/**
 * @brief 命令行模式定时器超时的处理
 */
status_t imCmdTimeOutProcess();

/**
 * @brief 进入命令行模式的处理
 */
status_t imCmdStartProcess();

/**
 * @brief 不进命令行，报IP
 */
status_t imReadIPStartProcess();

/**
 * @brief 进入语音回环模式
 */
status_t imCmdExtVoiceEchoProcess(bool_t on);

/**
 * @brief 报IP结束
 */
void imCmdReadIpTimerProcess();

/**
 * @brief 退出命令行模式
 */
status_t imCmdEndProcess();

/**
 * @brief imCmd模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t imCmdModuleInit();

/**
 * @brief imCmd模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCmdModuleUnInit();

int32_t imCoreKeyEventInformCb(vCoreKey_e keyType, vCoreKeyStatus_e status);

/*-------------------- ring -------------------*/

status_t imRingModuleInit();
status_t imRingModuleUninit();
status_t imRingStopWithEvent(char *name);

#ifdef __cplusplus
}
#endif

#endif
