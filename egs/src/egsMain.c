/**
 * @file egsMain.c
 * @brief EGS 主处理模块
 * @author Candy 2020-03-30
 */
 
#include "egsConfig.h"
#include "egsMain.h"
#include "egsDbApi.h"
#include "egsApi.h"

#include "logApi.h"
#include "uString.h"
#include "uEvent.h"
#include "uTimer.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "osaSem.h"
#include "coreKeyDefs.h"
#include "uMem.h"
#include "mtHttp.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define EGS_TASK_NAME            "egsTask"
#define EGS_TASK_PRIORITY        104
#define EGS_TASK_STACK_SIZE      4*1024
#define EGS_MSG_NUM_MAX          32
#define EGS_DTMF_INPUT_TIMEOUT  (1500) /*单位毫秒*/
#define ESG_ACCESS_URI_PREFIX   "/cgi-bin/accessUser"

/**
 * @brief egs收到的事件类型
 */
typedef enum
{
    EGS_EVENT_TIMER = 0,      /*定时器超时*/
    EGS_EVENT_DTMF_RECV,      /*收到DTMF*/
    EGS_EVENT_URI_RECV,       /*收到ActiveUri*/
    EGS_EVENT_CALL_CHANGED,   /*收到通话状态变化的事件*/
    EGS_EVENT_CARD_RECV,      /*收到刷卡事件*/
    
}egsEventType_e;

/**
 * @brief 定时器的类型
 */
typedef enum
{
    EGS_TIMER_DTMF_UPDATE,
    
}egsTimerType_e;

/**
 * @brief callChanged事件信息
 */
typedef struct
{
    int32_t chan;
    cfmCallState_e state;
    
}egsCallEvent_t;

/**
 * @brief 定时器超时
 */
typedef struct
{
    uint32_t timerId;
    egsTimerType_e type;  /*定时器的类型*/
    
}egsTimerEvent_t;

/**
 * @brief 刷卡事件
 */
typedef struct
{
    int32_t index;
    char cardId[EGS_CARD_ID_MAX_LEN];
    
}egsCardEvent_t;

/**
 * @brief egs接收事件的参数定义 
 */
typedef struct
{
    egsEventType_e event;   /*egs收到的事件类型*/

    union
    {
        egsTimerEvent_t timerExpire;       /*定时器超时*/
        egsDtmfRecvInfo_t dtmfReceived;    /*收到DTMF事件*/
        egsCallEvent_t callChanged;        /*通话状态发生变化*/
        egsCardEvent_t cardRecv;           /*收到刷卡事件*/
    }u;
    
}egsMsgInfo_t;

typedef struct
{
    int32_t callChan;
    bool_t useAccessUser;
    uint32_t dtmfUpdateTimerId;
    cfmCallDirection_e direction;
    char dtmfBuf[EGS_DTMF_MAX_LEN];
    accessUsrInfo_t userInfo;
}egsContext_t;

STATIC MSG_Q_ID gEgsMsgQ = NULL;
STATIC bool_t gEgsInitialized = FALSE;
STATIC int32_t gEgsSystemStarted = 0;
STATIC egsContext_t gEgsContext;
STATIC char *egsMainLogName = "egs.main";

STATIC char *egsEventToString(egsEventType_e event)
{    
    switch(event)
    {
        case EGS_EVENT_TIMER:        return "timer";
        case EGS_EVENT_DTMF_RECV:    return "dtmf";
        case EGS_EVENT_CALL_CHANGED: return "call";
        case EGS_EVENT_CARD_RECV:    return "card";
        case EGS_EVENT_URI_RECV:     return "uri recv";
        default:  return "invalid event";
    }
}

/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
STATIC status_t egsMsgSend(egsMsgInfo_t *msg)
{
    if (!gEgsMsgQ)
    {
        logWarn(egsMainLogName, "msgQ is Null.\n");
        return ERROR;
    }

    return msgQSend(gEgsMsgQ, (char *)msg, sizeof(egsMsgInfo_t), NO_WAIT, MSG_PRI_NORMAL);
}

STATIC status_t egsDtmfClearTimeoutProcess()
{
    memset(gEgsContext.dtmfBuf, 0, sizeof(gEgsContext.dtmfBuf));
    if (gEgsContext.dtmfUpdateTimerId > 0)
    {
        uTimerDel(gEgsContext.dtmfUpdateTimerId);
    }
    gEgsContext.dtmfUpdateTimerId = 0;
    
    return OK;
}

STATIC status_t egsDtmfUpdateTimeOutProcess()
{
    bool_t dtmfMatch = FALSE;
    
    if (strncmp(gEgsContext.dtmfBuf, gEgsContext.userInfo.accessCode, strlen(gEgsContext.dtmfBuf)))
    {
        /*开门成功*/
    }
    else
    {
        /*开门失败*/
    }
    
    egsDtmfClearTimeoutProcess();
    
    return OK;
    
}


STATIC status_t egsTimerExpireProcess(egsTimerEvent_t *expire)
{
    egsTimerType_e type = 0;

    if (NULL == expire)
    {
        return ERROR;
    }

    type = expire->type;
    if (EGS_TIMER_DTMF_UPDATE == type)
    {
        egsDtmfUpdateTimeOutProcess();
    }
    else
    {
    }
    
    logInfo(egsMainLogName, "timer type=[%d]\n", expire->type);

    return OK;
}

STATIC status_t egsDtmfUpdateTimeOutInform()
{
    egsMsgInfo_t msg;

    gEgsContext.dtmfUpdateTimerId = 0;
    
    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_TIMER;
    msg.u.timerExpire.type = EGS_TIMER_DTMF_UPDATE;
    
    egsMsgSend(&msg);

    return OK;
}

STATIC status_t egsDtmfReceivedProcess(egsDtmfRecvInfo_t *dtmfInfo)
{
    egsAccessResult_e dbRes = 0;
    int32_t inputLen = 0;
    int32_t codeLen = 0;

    if (CALL_DIR_OUTGOING == dtmfInfo->direction)
    {
        gEgsContext.useAccessUser = FALSE;
    }
    else
    {
    }

    //if (TRUE == gEgsContext.byPass)
    {
        logDebug(egsMainLogName, "dtmf by pass");
        return OK;
    }
    
    if (gEgsContext.userInfo.id <= 0)
    {
        gEgsContext.direction = dtmfInfo->direction;
        if (CALL_DIR_OUTGOING == dtmfInfo->direction)
        {
            egsConfigRemoteDialPwdGet(gEgsContext.userInfo.accessCode, sizeof(gEgsContext.userInfo.accessCode));
            if (strlen(gEgsContext.userInfo.accessCode))
            {
                gEgsContext.userInfo.id = 1;
            }
        }
        else
        {
            dbRes = accessUsrInfoGetByCallNumber(dtmfInfo->number, &gEgsContext.userInfo);
            if (EGS_ACCESS_EXEC_SUCCESS != dbRes)
            {
                egsConfigRemoteCallPwdGet(gEgsContext.userInfo.accessCode, sizeof(gEgsContext.userInfo.accessCode));
                if (0 == strlen(gEgsContext.userInfo.accessCode))
                {
                    //gEgsContext.byPass = TRUE;
                    return OK;
                }
                else
                {
                    gEgsContext.userInfo.id = 1;
                }
            }
        }
    }

    if (gEgsContext.dtmfUpdateTimerId > 0)
    {
        uTimerDel(gEgsContext.dtmfUpdateTimerId);
        gEgsContext.dtmfUpdateTimerId = 0;
    }

    if ('#' == dtmfInfo->dtmf)
    {
        /*收到#立即匹配，并清空dtmfBuf*/
        egsDtmfUpdateTimeOutProcess();
    }
    else
    {
        inputLen = strlen(gEgsContext.dtmfBuf);
        if (inputLen >= (sizeof(gEgsContext.dtmfBuf)-1))
        {
            memset(gEgsContext.dtmfBuf, 0, sizeof(gEgsContext.dtmfBuf));
            inputLen = 0;
        }
        
        gEgsContext.dtmfBuf[inputLen] = dtmfInfo->dtmf;
        gEgsContext.dtmfBuf[inputLen+1] = '\0';

        codeLen = egsConfigFixedPwdLenGet();
        if (codeLen >0 && inputLen+1 >= codeLen)
        {
            /*达到密码固定长度，立即匹配*/
            return egsDtmfUpdateTimeOutProcess();
        }
        else
        {
            if (gEgsContext.dtmfUpdateTimerId <= 0)
            {
                gEgsContext.dtmfUpdateTimerId = uTimerAdd((void*)egsDtmfUpdateTimeOutInform, 
                    NULL, EGS_DTMF_INPUT_TIMEOUT);
            }
            else
            {
                uTimerRefresh(gEgsContext.dtmfUpdateTimerId, EGS_DTMF_INPUT_TIMEOUT);
            }
        }
        
    }
    
    return OK;
}

/**
 * @brief 根据读卡器索引获取门的索引
 */
STATIC int32_t egsDoorIndexGetByCardIndex(int32_t cardReaderIndex)
{
    return cardReaderIndex;
}

STATIC bool_t egsDoorIndexValidCheck(int32_t doorIndex)
{
    if (0 > doorIndex)
    {
        return FALSE;
    }

    return TRUE;
}

doorOpenResult_e egsDoorOpenRequest(int32_t doorIndex, doorOpenType_e type, accessUsrInfo_t *usrInfo)
{
    if (FALSE == egsDoorIndexValidCheck(doorIndex))
    {
        return DOOR_OPEN_FAILED;
    }

    return DOOR_OPEN_SUCCESS;
}

STATIC status_t egsCardSwipeReceivedProcess(int32_t cardReaderIndex, char *cardId)
{
    cardReaderMode_e mode = 0;
    egsAccessResult_e dbRes = 0;
    egsCardInfo_t admininfo;
    accessUsrInfo_t usrInfo;
    egsCardInform_t cardInform;
    int32_t doorIndex = 0;

    memset(&cardInform, 0, sizeof(egsCardInform_t));
    memset(&admininfo, 0, sizeof(admininfo));
    dbRes = egsCardInfoGetByCardId(cardId, &admininfo);

    mode = egsConfigCardReaderStatusGet(cardReaderIndex);
    if (CARD_READER_MODE_DEL == mode)
    {
        if (EGS_ACCESS_EXEC_SUCCESS == dbRes)
        {
            /*管理卡，不能删*/
            cardInform.cardIndex = cardReaderIndex;
            cardInform.type = EGS_CARD_DEL_FAIL;
        }
        else
        {
            memset(&usrInfo, 0, sizeof(usrInfo));
            dbRes = accessUsrInfoGetByCardId(cardId, &usrInfo);
            if (EGS_ACCESS_EXEC_SUCCESS != dbRes)
            {
                /*卡不存在，删除失败*/
                cardInform.cardIndex = cardReaderIndex;
                cardInform.type = EGS_CARD_DEL_FAIL;
            }
            else
            {
                dbRes = accessUsrInfoDelById(usrInfo.id);
                if (EGS_ACCESS_EXEC_SUCCESS == dbRes)
                {
                    /*删除成功*/
                    cardInform.cardIndex = cardReaderIndex;
                    cardInform.type = EGS_CARD_DEL_SUCCESS;
                }
                else
                {
                    /*删除失败*/
                    cardInform.cardIndex = cardReaderIndex;
                    cardInform.type = EGS_CARD_DEL_FAIL;
                }
            }
        }
    }
    else if (CARD_READER_MODE_ADD == mode)
    {
        if (EGS_ACCESS_EXEC_SUCCESS == dbRes)
        {
            /*管理卡，不能加*/
            cardInform.cardIndex = cardReaderIndex;
            cardInform.type = EGS_CARD_ADD_FAIL;
        }
        else
        {
            memset(&usrInfo, 0, sizeof(usrInfo));
            uStrSafeCopy(usrInfo.cardId, sizeof(usrInfo.cardId), cardId);
            time(&(usrInfo.issuingTime));
            usrInfo.source = EGS_ACCESS_SOURCE_MANUAL;
            usrInfo.status = EGS_CARD_VALID;

            dbRes = accessUsrInfoAdd(&usrInfo);
            if (EGS_ACCESS_EXEC_SUCCESS == dbRes)
            {
                /*添加成功*/
                cardInform.cardIndex = cardReaderIndex;
                cardInform.type = EGS_CARD_ADD_SUCCESS;
            }
            else if (EGS_ACCESS_EXISTING == dbRes)
            {
                /*卡重复*/
                cardInform.cardIndex = cardReaderIndex;
                cardInform.type = EGS_CARD_ADD_FAIL;
            }
            else
            {
                /*添加失败*/
                cardInform.cardIndex = cardReaderIndex;
                cardInform.type = EGS_CARD_ADD_FAIL;
            }
        }
    }
    else if (CARD_READER_MODE_NORNAL)
    {
        if (EGS_ACCESS_EXEC_SUCCESS == dbRes)
        {
            /*管理卡，不能开门*/
        }
        else
        {
            doorOpenResult_e openRes = 0;
            
            memset(&usrInfo, 0, sizeof(usrInfo));
            dbRes = accessUsrInfoGetByCardId(cardId, &usrInfo);
            if (EGS_ACCESS_EXEC_SUCCESS != dbRes)
            {
                /*卡不存在，开门失败*/
            }
            else
            {
                doorIndex = egsDoorIndexGetByCardIndex(cardReaderIndex);
                openRes = egsDoorOpenRequest(doorIndex, DOOR_OPEN_TYPE_CARD, &usrInfo);
            }
        }
    }
    else
    {
        logInfo(egsMainLogName, "card reader mode error");
    }
    
    return OK;
}

status_t egsCallCurrentChanChangedProcess()
{
    return OK;
}

STATIC void egsTaskCenter()
{
    cfmCallState_e state = CALL_STATE_IDLE;
    int32_t curChan = 0;
    egsMsgInfo_t msg;

    /*等系统启动之后再执行*/
    while(0==gEgsSystemStarted)
    {
        taskDelay(100);
    }
    
    while (TRUE)
    {
        memset(&msg, 0, sizeof(egsMsgInfo_t));
        msgQReceive(gEgsMsgQ, (char *)&msg, sizeof(egsMsgInfo_t), WAIT_FOREVER);

        logDebug(egsMainLogName, "receive msg type=[%s]\n", egsEventToString(msg.event));

        if (EGS_EVENT_DTMF_RECV == msg.event)
        {
            egsDtmfReceivedProcess(&msg.u.dtmfReceived);
        }
        else if (EGS_EVENT_CALL_CHANGED == msg.event)
        {
            char *strState = NULL;
            cfmCallState_e state = 0;

            state = msg.u.callChanged.state;
            //if (state == gEgsContext.curState)
            //{
                //vSotDebug(egsMainLogName, "curState=[%d] not changed", state);
                //continue;
            //}

            //logInfo(egsMainLogName, "curState=[%d]  new state=[%d]", gEgsContext.curState, state);
        }
        else if (EGS_EVENT_CARD_RECV == msg.event)
        {
            egsCardSwipeReceivedProcess(msg.u.cardRecv.index, msg.u.cardRecv.cardId);
        }
        else if (EGS_EVENT_TIMER == msg.event)
        {
            egsTimerExpireProcess(&msg.u.timerExpire);
        }
        else
        {
            logInfo(egsMainLogName, "event error");
        }
        
    }
}

STATIC status_t egsCardSwipeReceivedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    egsCardRecvInfo_t *info = NULL;
    egsMsgInfo_t msg;

    info = (egsCardRecvInfo_t *)eventParam;
    if (NULL==info)
    {
        logWarn(egsMainLogName, "param invalid\n");
        return ERROR;
    }

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_CARD_RECV;
    msg.u.cardRecv.index = info->index;
    uStrSafeCopy(msg.u.cardRecv.cardId, sizeof(msg.u.cardRecv.cardId), info->cardId);

    egsMsgSend(&msg);

    logDebug(egsMainLogName, "cardNum=[%s]", info->cardId);

    return OK;
}

STATIC int32_t egsSystemStartedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    gEgsSystemStarted = 1;
    logDebug(egsMainLogName, "phone start");

    return 0;
}

status_t egsDtmfReceivedInform(egsDtmfRecvInfo_t *info)
{
    egsMsgInfo_t msg;
    
    if (NULL == info)
    {
        logWarn(egsMainLogName, "param invalid\n");
        return ERROR;
    }

    if (info->curChan != info->chan)
    {
        /*只处理当前路的DTMF*/
        logDebug(egsMainLogName, "curChan[%d]!=dtmfChan[%d]", info->curChan, info->chan);
        return OK;
    }

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_DTMF_RECV;
    msg.u.dtmfReceived.dtmf = info->dtmf;

    egsMsgSend(&msg);

    logDebug(egsMainLogName, "dtmf=[%c]", info->dtmf);

    return OK;
}

status_t egsCallInfoChanged(egsCallInfo_t *callInfo)
{
    egsMsgInfo_t msg;
    
    if (NULL == callInfo)
    {
        logWarn(egsMainLogName, "param invalid\n");
        return ERROR;
    }

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    egsMsgSend(&msg);

    //logDebug(egsMainLogName, "dtmf=[%c]", info->dtmf);
}

/**
 * @brief egs模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t egsMoudleInit()
{
    if (TRUE == gEgsInitialized)
    {
        logInfo(egsMainLogName, "egs already init!\n");
        return OK;
    }

    memset(&gEgsContext, 0, sizeof(egsContext_t));

    egsOpenDatabase();

    gEgsMsgQ = msgQCreate(EGS_MSG_NUM_MAX, sizeof(egsMsgInfo_t), MSG_Q_FIFO);

    taskSpawn(EGS_TASK_NAME, EGS_TASK_PRIORITY, 0, EGS_TASK_STACK_SIZE, (FUNCPTR)egsTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    uEventCare("VCORE_START_EVENT", (EVENTPROCESS)egsSystemStartedCb, NULL);
    uEventCare("EGS_CARD_SWIPE_INFORM", (EVENTPROCESS)egsCardSwipeReceivedCb, NULL);
    
    gEgsInitialized = TRUE;
    mtAddHttpGetFunc(NULL,ESG_ACCESS_URI_PREFIX,(FUNCPTR)HttpGetAccessTableData,MT_HTTP_GET_SYNC_SELF_RSP);
    logInfo(egsMainLogName, "egs init finished.");

    return OK;
}

/**
 * @brief egs模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t egsMoudleUnInit()
{
    if (FALSE == gEgsInitialized)
    {
        logInfo(egsMainLogName, "egs already uninit!\n");
        return OK;
    }

    gEgsInitialized = FALSE;
    logInfo(egsMainLogName, "egs uninit finished!\n");
    
    return OK;
}
