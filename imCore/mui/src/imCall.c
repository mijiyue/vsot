/**
 * @file imCall.c
 * @brief 负责处理通话相关的事件
 * @author Candy 2018-12-03
 */

#include "imCall.h"
#include "cfmApi.h"
#include "caApi.h"
#include "dmApi.h"
#include "coreKeyDefs.h"
#include "vSotBaseDefs.h"
#include "ulist.h"
#include "uString.h"
#include "uMem.h"
#include "osaMsg.h"
#include "osaTask.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * @brief 注册到CFM模块的名字
 */
#define IMCALL_REGISTER_CFM_NAME    "vsot"

#define IMCALL_TASK_NAME            "imCallTask"
#define IMCALL_TASK_PRIORITY        104
#define IMCALL_TASK_STACK_SIZE      8*1024
#define IMCALL_MSG_NUM_MAX          64

/**
 * @brief imCall维护的每一路通话的信息
 */
typedef struct
{
    int32_t chan;           /*通话ID*/
    cfmCallState_e state;   /* 通话的状态 */
    int32_t cursor;         /*通话的光标位置,UI显示会用*/
    char dialedNumber[E164_LEN_MAX];     /*通话的号码*/
}imCallAttr_t;

/**
 * @brief imCall维护的当前通话的相关信息
 */
typedef struct
{
    int32_t currentChan;    /**< 当前通话chan */
    cfmCallState_e state;   /**< 当前通话的状态 */
    ulist_t *callList;      /**< 按通话建立的前后顺序排列的所有通话Info信息 */
}imCallCallInfo_t;


/*------CFM上报的事件相关定义------*/
/**
 * @brief imCall收到的事件类型
 */
typedef enum
{
    IMCALL_EVENT_KEY = 0,         /*收到按键*/
    IMCALL_NUMBER_UPDATE,         /*收到需要更新号码*/
    IMCALL_EVENT_CALL_CHANGED,    /*call info changed*/
    IMCALL_EVENT_CURRENT_CHANGED, /*当前通话变了*/
    IMCALL_EVENT_DTMF_RECEIVED,   /*收到DTMF事件*/
    
}imCallEventType_e;

/**
 * @brief 收到按键事件的参数结构
 */
typedef struct
{
    vCoreKey_e key;  /*按键类型*/
    vCoreKeyStatus_e status;  /*按键的状态*/
}imCallKeyEvent_t;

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
 * @brief 收到DTMF事件
 */
typedef struct
{
    int32_t chan;
    vCoreKey_e dtmf;
}imCallDtmfRecv_t;

/**
 * @brief imCall接收事件的参数定义 
 */
typedef struct
{
    imCallEventType_e event;   /*imCall收到的事件类型*/

    union
    {
        imCallKeyEvent_t keyEvent;              /*按键事件的参数*/
        imCallNumUpdateEvent_t numberUpdate;    /*号码更新事件的参数*/
        imCallChangedEvent_t callInfo;          /*call info changed 事件的参数*/
        imCallCurChangedEvent_t currentChanged; /*当前通话变了的事件参数*/
        imCallDtmfRecv_t dtmfRecv;              /*收到DTMF事件*/
    }u;
    
}imCallMsg_t;

STATIC imCallCallInfo_t gImCallInfo;
STATIC MSG_Q_ID gImCallMsgQ = NULL;
STATIC char *imCallLogName = "vsot.imCore.Call";


/**
 * @brief 获取指定call在caInfo中的位置
 * @param chan 查找的call对应的chan信息
 * @return 返回查找的call在callInfo中的位置, 从0开始
 */
STATIC int32_t imCallCallInfoGetCallPos(int32_t chan)
{
    int32_t pos = 0;
    imCallAttr_t *call = NULL;

    pos = 0;
    while (!uListEol(gImCallInfo.callList, pos))
    {
        call = (imCallAttr_t *)uListGet(gImCallInfo.callList, pos);
        if (call && call->chan == chan)
        {
            break;
        }

        pos++;
    }

    if (pos >= uListSize(gImCallInfo.callList))
    {
        return -1;
    }
    else
    {
        return pos;
    }
}

/**
 * @brief 获得当前路通话对应的chan
 * @param 无
 * @return 当前通话的chan信息
 */
int32_t imCallCallInfoGetCurrentChan()
{
    return gImCallInfo.currentChan;
}

/**
 * @brief 设置指定通话为当前路
 * @param chan 要设置为当前路的通话对应的chan
 * @return 无
 */
STATIC void imCallCallInfoSetCurrentChan(int32_t chan)
{
    gImCallInfo.currentChan = chan;
}

/**
 * @brief 获得指定通话chan当前状态
 * @param chan 通话的chan信息
 * @return 对应chan通话的当前状态
 */
cfmCallState_e imCallCallInfoGetCallState(int32_t chan)
{
    int32_t pos = 0;
    imCallAttr_t *call = NULL;

    pos = imCallCallInfoGetCallPos(chan);
    if (pos < 0)
    {
        vSotDebug(imCallLogName, "the call %d is not in the list\n", chan);
        return CALL_STATE_IDLE;
    }

    call = (imCallAttr_t *)uListGet(gImCallInfo.callList, pos);
    if (call)
    {
        return call->state;
    }
    else
    {
        vSotInfo(imCallLogName, " call is null \n"); 
        return CALL_STATE_IDLE;
    }
    
}

/**
 * @brief 设置指定通话的状态
 * @param chan 通话的chan信息
 * @param state 通话的状态
 * @return OK/ERROR
 */
STATIC status_t imCallCallInfoSetCallState(int32_t chan, cfmCallState_e state)
{
    int32_t pos = 0;
    imCallAttr_t *call = NULL;
    
    pos = imCallCallInfoGetCallPos(chan);
    if (pos < 0)
    {
        vSotInfo(imCallLogName, " call get error \n"); 
        return ERROR;
    }

    call = (imCallAttr_t *)uListGet(gImCallInfo.callList, pos);
    if (call)
    {
        call->state = state;
        return OK;
    }
    else
    {
        vSotInfo(imCallLogName, " call is null \n"); 
        return ERROR;
    }
    
}

/**
* @brief callInfo删除已有的call信息
* @param chan 要删除的通话的chan信息
* @return OK/ERROR
*/
STATIC status_t imCallCallInfoDelCallByChan(int32_t chan)
{
    imCallAttr_t *delCall = NULL;
    int32_t pos = 0;
       
    pos = imCallCallInfoGetCallPos(chan);
    if (pos < 0)
    {
        return ERROR;
    }
    
    delCall = (imCallAttr_t *)uListRemove(gImCallInfo.callList, pos);
    uFree(delCall);
    
    return OK;
}

/**
* @brief 获取非Idle的通话数量
* @param 无
* @return active的通话个数
*/
STATIC int32_t imCallCallInfoGetActiveCallNum()
{
    int32_t pos = 0;
    imCallAttr_t *call = NULL;
    int32_t activeCalls = 0;

    pos = 0;
    while (!uListEol(gImCallInfo.callList, pos))
    {
        call = (imCallAttr_t *)uListGet(gImCallInfo.callList, pos);
        if (call && CALL_STATE_IDLE != call->state)
        {
            activeCalls++;
        }

        pos++;
    }

    return activeCalls;
}

/**
 * @brief 获取指定通话的方向，来去电或者未接等
 * @param chan 通话的chan
 * @return 返回指定通话的方向
 */
STATIC cfmCallDirection_e imCallCallInfoGetDirection(int32_t chan)
{
    cfmCallInfo_t *cfmInfo = NULL;

    getCallInfo(chan, &cfmInfo);
    if (NULL == cfmInfo)
    {
        vSotInfo(imCallLogName, "get cfm callInfo error\n");
        return CALL_DIR_OUTGOING;
    }

    return cfmInfo->callDirection;
}

/**
 * @brief 获取指定通话的通话号码
 * @param chan 通话的chan
 * @return 返回指定通话的号码，获取失败返回NULL
 */
STATIC char *imCallCallInfoGetRemoteNumber(int32_t chan)
{
    cfmCallInfo_t *cfmInfo = NULL;

    getCallInfo(chan, &cfmInfo);
    if (NULL == cfmInfo)
    {
        vSotInfo(imCallLogName, "get cfm callInfo error\n");
        return NULL;
    }

    return cfmInfo->remoteNumber;
}

/**
 * @brief 通知其他模块通话状态发生变化
 * @param chan 通话的chan
 * @param state 通话状态
 * @return OK/ERROR
 */
STATIC status_t imCallInfoChangedInform(int32_t chan, cfmCallState_e state)
{
    imCallInfo_t changedCall;
    int32_t curChan = 0;

    curChan = imCallCallInfoGetCurrentChan();
    
    memset(&changedCall, 0, sizeof(imCallInfo_t));
    changedCall.changedChan = chan;
    changedCall.changedState = state;
    changedCall.currentChan = curChan;
    changedCall.currentState = imCallCallInfoGetCallState(curChan);

    uEventRaise(IM_EVENT_CALL_CHANGED, changedCall, sizeof(imCallInfo_t));

    return OK;
}

/**
 * @brief 收到CallInfo变化的处理
 * @param chan 变化的chan
 * @param state 通话状态
 */
STATIC status_t imCallInfoChangedProcess(int32_t chan, cfmCallState_e state)
{
    int32_t pos = 0;
    imCallAttr_t *call = NULL;

    if (chan <= 0)
    {
        return ERROR;
    }
    
    pos = imCallCallInfoGetCallPos(chan);
    if (pos < 0)
    {
        call = (imCallAttr_t *)uMalloc(sizeof(imCallAttr_t));
        if (call)
        {
            call->chan = chan;
            call->state = state;

            uListAppend(gImCallInfo.callList, (addr_t)call);
        }
    }
    else
    {
        call = (imCallAttr_t *)uListGet(gImCallInfo.callList, pos);
        if (call)
        {
            call->state = state;
        }
    }

    imCallInfoChangedInform(chan, state);
    
    if (CALL_STATE_IDLE == state)
    {
        imCallCallInfoDelCallByChan(chan);

        if (0 == imCallCallInfoGetActiveCallNum())
        {
            imCallCallInfoSetCurrentChan(-1);
        }
        
        releaseCall(chan, IMCALL_REGISTER_CFM_NAME);
    }
    
}

/**
 * @brief 设置当前通话的chan，待机设为-1
 * @param chan 要设置的chan
 * @return OK/ERROR
 */
STATIC status_t imCallCurrentChanChangedProcess(int32_t chan)
{
    cfmCallState_e state = 0;
    int32_t curChan = 0;

    curChan = imCallCallInfoGetCurrentChan();
    if (chan == curChan)
    {
        return OK;
    }

    imCallCallInfoSetCurrentChan(chan);

    state = imCallCallInfoGetCallState(curChan);
    imCallInfoChangedInform(curChan, state);
    
    
    
    return OK;
}

/**
 * @brief 收到DTMF后的处理
 * @param chan 通话的chan
 * @param dtmf 收到的 DTMF key
 */
STATIC status_t imCallDtmfReceivedProcess(int32_t chan, vCoreKey_e dtmf)
{
    imDtmfInfo_t dtmfInfo;

    memset(&dtmfInfo, 0, sizeof(imDtmfInfo_t));
    dtmfInfo.dtmf = dmKeyToChar(dtmf);
    dtmfInfo.chan = chan;
    dtmfInfo.direction = imCallCallInfoGetDirection(chan);
    dtmfInfo.state = imCallCallInfoGetCallState(chan);
    dtmfInfo.curChan = imCallCallInfoGetCurrentChan();
    uStrSafeCopy(dtmfInfo.number, sizeof(dtmfInfo.number), imCallCallInfoGetRemoteNumber(chan));

    uEventRaise(IM_EVENT_DTMF_RECEIVED, dtmfInfo, sizeof(imDtmfInfo_t));

    return OK;
}

/**
 * @brief 通话中按键的处理
 * @param keyType 按键类型
 * @param status 按键状态
 * @return OK/ERROR
 */
status_t imCoreCallKeyPrcocess(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    char keyValue = 0;
    
    keyValue = dmKeyToChar(keyType);
    caKeyRequest(keyType, status, keyValue);

    return OK;
}


/**
 * @brief imCall收到事件的字符串显示
 * @param event imCall收到的字符串类型
 * @return 返回事件类型的字符串
 */
STATIC char *imCallEventToString(imCallEventType_e event)
{
    STATIC char* str = "";
    
    switch(event)
    {
        case IMCALL_EVENT_KEY:
        {
            return "key event ";
        }
        case IMCALL_EVENT_CALL_CHANGED:
        {
            return "call info changed ";
        }
        case IMCALL_EVENT_CURRENT_CHANGED:
        {
            return "current changed ";
        }
        case IMCALL_NUMBER_UPDATE:
        {
            return "number update";
        }
        case IMCALL_EVENT_DTMF_RECEIVED:
        {
            return "dtmf received";
        }
        default:
        {
            return "Invalid event ";
        }
    }
    
    return "Invalid event ";
    
}


STATIC void imCallTaskCenter()
{
    cfmCallState_e state = CALL_STATE_IDLE;
    int32_t curChan = 0;
    imCallMsg_t msg;

    while (TRUE)
    {
        memset(&msg, 0, sizeof(imCallMsg_t));
        
        msgQReceive(gImCallMsgQ, (char *)&msg, sizeof(imCallMsg_t), WAIT_FOREVER);

        vSotDebug(imCallLogName, "receive msg type= %s;\n", imCallEventToString(msg.event));
        
        if (IMCALL_EVENT_KEY == msg.event)
        {
            imCoreKeyPrcocess(msg.u.keyEvent.key, msg.u.keyEvent.status);
        }
        else if (IMCALL_EVENT_CURRENT_CHANGED == msg.event)
        {
            imCallCurrentChanChangedProcess(msg.u.currentChanged.chan);
        }
        else if (IMCALL_EVENT_CALL_CHANGED == msg.event)
        {
            imCallInfoChangedProcess(msg.u.callInfo.chan, msg.u.callInfo.state);
        }
        else if (IMCALL_NUMBER_UPDATE == msg.event)
        {
            
        }
        else if (IMCALL_EVENT_DTMF_RECEIVED == msg.event)
        {
            imCallDtmfReceivedProcess(msg.u.dtmfRecv.chan, msg.u.dtmfRecv.dtmf);
        }
        else
        {
            vSotInfo(imCallLogName, "event error");
        }
        
    }
}

/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
STATIC status_t imCallMsgSend(imCallMsg_t *msg)
{
    if (!gImCallMsgQ)
    {
        vSotWarn(imCallLogName, "msgQ is Null.\n");
        return ERROR;
    }

    return msgQSend(gImCallMsgQ, (char *)msg, sizeof(imCallMsg_t), NO_WAIT, MSG_PRI_NORMAL);
}


/*
 * @brief 监听cfm通话callInfo变化
 * @param chan 通话的chan
 * @param callInfo cfm保存通话信息的结构体
 * @return OK/ERROR
 */
STATIC status_t imCallInfoChangedCb(int32_t chan, cfmCallInfo_t *cfmCallInfo)
{
    imCallMsg_t msg;

    if (NULL == cfmCallInfo)
    {
        return ERROR;
    }

    memset(&msg, 0, sizeof(imCallMsg_t));
    msg.event = IMCALL_EVENT_CALL_CHANGED;
    msg.u.callInfo.chan = chan;
    msg.u.callInfo.state =  cfmCallInfo->callState;

    return imCallMsgSend(&msg);
}

/**
 * @brief 监听cfm按键,并将结果发给主处理任务
 * @param keyType 按键值
 * @param isDown 是按下或者抬起
 * @return OK/ERROR
 */
int32_t imCallKeyEventNotifyCb(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    imCallMsg_t msg;
    
    memset(&msg, 0, sizeof(imCallMsg_t));
    msg.event = IMCALL_EVENT_KEY;
    msg.u.keyEvent.key = keyType;
    msg.u.keyEvent.status = status;

    return imCallMsgSend(&msg);
}

/*
 * @brief 监听cfm当前通话路变化
 * @param chan 通话的chan
 * @return OK/ERROR
 */
STATIC status_t imCallCurrentCallChangedCb(int32_t chan)
{
    imCallMsg_t msg;

    memset(&msg, 0, sizeof(imCallMsg_t));
    msg.event = IMCALL_EVENT_CURRENT_CHANGED;
    msg.u.currentChanged.chan= chan;

    return imCallMsgSend(&msg);
}

/*
 * @brief 监听cfm上报的DTMF事件
 * @param chan 通话的chan
 * @param 收到的DTMF key
 * @return OK/ERROR
 */
STATIC status_t imCallDtmfReceivedCb(int32_t chan, vCoreKey_e dtmf)
{
    imCallMsg_t msg;

    memset(&msg, 0, sizeof(imCallMsg_t));
    msg.event = IMCALL_EVENT_DTMF_RECEIVED;
    msg.u.dtmfRecv.chan = chan;
    msg.u.dtmfRecv.dtmf = dtmf;

    return imCallMsgSend(&msg);
}

/**
 * @brief imCall向cfm注册自己的回调接口
 * @param 无
 * @return OK/ERROR
 */
STATIC status_t imCallRegisterToCfm()
{
    cfmUiCbRegistry_t imRegistry;

    memset(&imRegistry, 0, sizeof(imRegistry));
    strcpy(imRegistry.moduleName, IMCALL_REGISTER_CFM_NAME);
    imRegistry.onCallInfoChanged = imCallInfoChangedCb;
    imRegistry.onKeyEventNotify = imCallKeyEventNotifyCb;
    imRegistry.onCurrentCallChanged = imCallCurrentCallChangedCb;

    imRegistry.onAudioDeviceModeChanged = NULL;
    imRegistry.onVideoDeviceModeChanged = NULL;
    imRegistry.onCallNotify = NULL;
    imRegistry.onCallreceived = NULL;
    imRegistry.onDTMFReceived = imCallDtmfReceivedCb;
    imRegistry.onConfInfoChanged = NULL;
    
    return cfmUiCbRegister(&imRegistry);
}

/**
 * @brief imCall取消注册到CFM
 * @param 无
 * @return OK/ERROR
 */
STATIC status_t imCallUnRegisterToCfm()
{
    return cfmUiCbUnRegister(IMCALL_REGISTER_CFM_NAME);
}


/**
 * @brief imCall模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleInit()
{
    memset(&gImCallInfo, 0, sizeof(imCallCallInfo_t));
    gImCallInfo.callList = uListInit(0);
    
    imCallRegisterToCfm();

    gImCallMsgQ = msgQCreate(IMCALL_MSG_NUM_MAX, sizeof(imCallMsg_t), MSG_Q_FIFO);

    taskSpawn(IMCALL_TASK_NAME, IMCALL_TASK_PRIORITY, 0, IMCALL_TASK_STACK_SIZE, (FUNCPTR)imCallTaskCenter, 
              0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    vSotDebug(imCallLogName, "imCall init finished!\n");
    
    return OK;
}

/**
 * @brief imCall模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imCallModuleUnInit()
{
    imCallUnRegisterToCfm();

    vSotDebug(imCallLogName, "imCall Uninit finished!\n");
    
    return OK;
}
