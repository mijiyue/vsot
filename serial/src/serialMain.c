#include "serialConfig.h"
#include "serialApi.h"
#include "coreBaseDefs.h"
#include "vSotBaseDefs.h"
#include "imCtiApi.h"
#include "uTimer.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "serialSend.h"
#include "serialRecv.h"
#include "serialEventLister.h"
#include "serialUtils.h"
#include "vSotConfigItem.h"
#include "configItemDefine.h"


#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

typedef struct
{
    char *data;
    int32_t dataLen;
    int32_t timerId;
}imSerialInfo_t;

STATIC char *imSerialLogName = "vsot.serial.main";


STATIC MSG_Q_ID gImSerialMsgQ = NULL;
STATIC bool_t gSerialInitialized = FALSE;
STATIC imSerialInfo_t gSerialInfo;
STATIC SEM_ID gLockSem = NULL;
STATIC int32_t gSystemIsStarted = 0;

STATIC void imSerialLock()
{
    if (gLockSem)
    {
        semTake(gLockSem, WAIT_FOREVER);
    }
}

STATIC void imSerialUnLock()
{
    if (gLockSem)
    {
        semGive(gLockSem);
    }
}

status_t imSerialSystemStart(int32_t enableMode)
{
    gSystemIsStarted = enableMode;
    return OK;
}

status_t imSerialModeChange(int32_t enableMode, int32_t serverToSerialEnable)
{
    imSerialMsg_t msg;

    memset(&msg, 0, sizeof(imSerialMsg_t));
    msg.event = IM_SERIAL_EVENT_CONFIG_CHANGE;
    msg.u.configChange.configMode = IM_SERIAL_MODE_CHANGER;

    if (serverToSerialEnable && enableMode == VSOT_SERIAL_TYPE_TRANSPARENT)
    {
        msg.u.configChange.enableMode = VSOT_SERIAL_TYPE_REVERSE_TRAN_AND_TRAN;
    }
    else if (serverToSerialEnable && enableMode == VSOT_SERIAL_TYPE_DISABLE)
    {
        msg.u.configChange.enableMode = VSOT_SERIAL_TYPE_REVERSE_TRANSPARENT;
    }
    else if (!serverToSerialEnable && enableMode == VSOT_SERIAL_TYPE_TRANSPARENT)
    {
        msg.u.configChange.enableMode = VSOT_SERIAL_TYPE_TRANSPARENT;
    }
    else
    {
        msg.u.configChange.enableMode = VSOT_SERIAL_TYPE_DISABLE;
    }
    imSerialMsgSend(&msg);

    return OK;
}

status_t imSerialWriteUrlChange()
{
    imSerialMsg_t msg;
    memset(&msg, 0, sizeof(imSerialMsg_t));
    msg.event = IM_SERIAL_EVENT_CONFIG_CHANGE;
    msg.u.configChange.configMode = IM_SERIAL_WRITE_URL_CHANGED;
    imSerialMsgSend(&msg);
    return OK;
}

status_t imSerialTimeOutInform()
{
    imSerialMsg_t msg;

    memset(&msg, 0, sizeof(imSerialMsg_t));

    msg.event = IM_SERIAL_EVENT_TIMER;
    imSerialMsgSend(&msg);   
    return OK;
}

status_t imSerialSendInfoProcess(char *data, int32_t dataLen)
{
    int32_t time = 0;
    int32_t offset = 0;
    char* newStr = NULL;
    
    if (0 >= dataLen || NULL == data)
    {
        return ERROR;
    }

    imSerialLock();
    if (0 >= gSerialInfo.timerId)
    {
        gSerialInfo.data = uMalloc(dataLen);
        if (NULL == gSerialInfo.data)
        {
            vSotError(imSerialLogName, "malloc error\n");
            imSerialUnLock();
            return ERROR;
        }

        gSerialInfo.dataLen = dataLen;
        memcpy(gSerialInfo.data, data, dataLen);
        time = serialConfigCommandIntervalGet();
        gSerialInfo.timerId = uTimerAdd(imSerialTimeOutInform, NULL, time);
    }
    else
    {
        newStr = realloc(gSerialInfo.data, gSerialInfo.dataLen + dataLen);
        if (NULL == newStr)
        {
            vSotError(imSerialLogName, "malloc error\n");
            imSerialUnLock();
            return ERROR;
        }
        
        offset = gSerialInfo.dataLen;
        gSerialInfo.data = newStr;
        memcpy(gSerialInfo.data+offset, data, dataLen);
        gSerialInfo.dataLen += dataLen;
    }

    imSerialUnLock();
    return OK;
}

void imSerialInfoCleanProcess()
{
    if (gSerialInfo.data)
    {
        uFree(gSerialInfo.data);
        gSerialInfo.data = NULL;
    }

    memset(&gSerialInfo, 0, sizeof(imSerialInfo_t));
}

status_t imSerialTimerOutProcess()
{
    imSerialSendInfo_t info;
    imSerialSendMode_e mode = IM_SERIAL_SEND_BY_INVALID;
    char url[URL_LEN_MAX] = {0};

    imSerialLock();
    gSerialInfo.timerId = 0;

    memset(&info, 0, sizeof(imSerialSendInfo_t));
    info.data = gSerialInfo.data;
    info.dataLen = gSerialInfo.dataLen;

    if((OK != configItemValueGetWithLen(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_UART_URL, url, sizeof(url)-1)) || 0 >= strlen(url))
    {
        imSerialInfoCleanProcess();
        imSerialUnLock();
        return ERROR;
    }

    mode = imSerialUrlParse(&info, url);
    if (IM_SERIAL_SEND_BY_TCP == mode)
    {
        int recvClientSocket = imSerialGetRecvClientSocket();
        vSotDebug(imSerialLogName, "target=%s:%d, clientSock=%d\n",
                  info.ipStr, info.port, recvClientSocket);
        if (TRUE == serialConfigServerToSerialEnableGet()
            && IM_SERIAL_SEND_BY_TCP == serialConfigServerToSerialProtocolGet()
            && imSerialIpAndPortMatches(info.ipStr, info.port, recvClientSocket))
        {
            vSotInfo(imSerialLogName, "Reuse existing TCP connection\n");
            imSerialTcpSendOnClientSocket(info);
        }
        else
        {
            imSerialTcpSendProcess(info);
        }
    }
    else if (IM_SERIAL_SEND_BY_UDP == mode)
    {
        imSerialUdpSendProcess(info);
    }
    else 
    {
        uEventRaise(IM_EVENT_UART_ACTION_URI_EVENT, (int *)info.data, info.dataLen);
    }

    imSerialInfoCleanProcess();
    imSerialUnLock();

    return OK;
}

status_t imSerialConfigChangeProcess(imSerialConfigInfo_t info)
{   
    imSerialLock();
    if (IM_SERIAL_MODE_CHANGER == info.configMode)
    {
        if ((VSOT_SERIAL_TYPE_TRANSPARENT != info.enableMode && VSOT_SERIAL_TYPE_REVERSE_TRAN_AND_TRAN != info.enableMode) 
               && gSerialInfo.timerId > 0)
        {
            uTimerDel(gSerialInfo.timerId);
            imSerialInfoCleanProcess();
        }
        serialEnableSet(info.enableMode);
    }
    else if (IM_SERIAL_URL_CHANGER == info.configMode)
    {
        if (gSerialInfo.timerId > 0)
        {
            uTimerDel(gSerialInfo.timerId);
            imSerialTimeOutInform();
        }
    }
    else if (IM_SERIAL_WRITE_URL_CHANGED == info.configMode)
    {
        imSerialWriteTaskStop();
        imSerialWriteProcess();
    }
    imSerialUnLock();
}

STATIC char *imSerialEventToString(imSerialEventType_e event)
{    
    switch(event)
    {
        case IM_SERIAL_EVENT_SEND_BY_UDP:   return "udp";
        case IM_SERIAL_EVENT_SEND_BY_TCP:   return "tcp";
        case IM_SERIAL_EVENT_SEND_BY_HTTP:  return "http";
        case IM_SERIAL_EVENT_CONFIG_CHANGE: return "config change";
        case IM_SERIAL_EVENT_TIMER:         return "timer";
        default:  return "invalid event";
    }
}

STATIC void imSerialTaskCenter()
{
    imSerialMsg_t msg;
    
    /*等系统启动之后再执行*/
    while(0==gSystemIsStarted)
    {
        taskDelay(100);
    }

    /*等系统启动完全*/
    taskDelay(300);
    
    while (TRUE)
    {
        memset(&msg, 0, sizeof(imSerialMsg_t));
        
        msgQReceive(gImSerialMsgQ, (char *)&msg, sizeof(imSerialMsg_t), WAIT_FOREVER);

        vSotDebug(imSerialLogName, "receive msg type=[%s]\n", imSerialEventToString(msg.event));

        if (VSOT_SERIAL_TYPE_DISABLE == serialConfigTypeGet())
        {
            /*do nothing*/
            continue;
        }
        
        if (IM_SERIAL_EVENT_CONFIG_CHANGE == msg.event)
        {
            imSerialConfigChangeProcess(msg.u.configChange);
        }
        else if (IM_SERIAL_EVENT_TIMER == msg.event)
        {
            imSerialTimerOutProcess();
        }
        else
        {
            vSotInfo(imSerialLogName, "event error");
        }
        
    }
}

/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
status_t imSerialMsgSend(imSerialMsg_t *msg)
{
    if (!gImSerialMsgQ)
    {
        vSotWarn(imSerialLogName, "msgQ is Null.\n");
        return ERROR;
    }

    return msgQSend(gImSerialMsgQ, (char *)msg, sizeof(imSerialMsg_t), NO_WAIT, MSG_PRI_NORMAL);
}

status_t serialSendByInfo(imCtiSerialSendInfo_t* info)
{
    imSerialMsg_t msg;

    vSotWarn(imSerialLogName, "type is [%d], dataLen is [%d] port is [%d], ipStr is [%s]\n", info->type, info->dataLen, info->port, info->ipStr);

    memset(&msg, 0, sizeof(imSerialMsg_t));
    if (IM_CTI_SERIAL_TCP == info->type)
    {
        msg.event = IM_SERIAL_EVENT_SEND_BY_TCP;
    }
    else if (IM_CTI_SERIAL_UDP == info->type)
    {
        msg.event = IM_SERIAL_EVENT_SEND_BY_UDP;
    }
    msg.u.info.port = info->port;
    msg.u.info.data = info->data;
    msg.u.info.dataLen = info->dataLen;
    uStrSafeCopy(msg.u.info.ipStr, sizeof(msg.u.info.ipStr), info->ipStr);
    imSerialMsgSend(&msg);

    return OK;
}

status_t serialModuleInit()
{
    if (TRUE == gSerialInitialized)
    {
        vSotInfo(imSerialLogName, "serial already init!\n");
        return OK;
    }

    gLockSem = semMCreate(SEM_Q_FIFO);
    gImSerialMsgQ = msgQCreate(32, sizeof(imSerialMsg_t), MSG_Q_FIFO);

    taskSpawn("imSerialTask", 104, 0, 4*1024, (FUNCPTR)imSerialTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    
    serialConfigModuleInit();
    serialEventListerInit();

    memset(&gSerialInfo, 0, sizeof(imSerialInfo_t));

    gSerialInitialized = TRUE;
    vSotDebug(imSerialLogName, "serial init finished!\n");
    return OK;
}


status_t serialModuleUnInit()
{
    if (gLockSem)
    {
        semDelete(gLockSem);
    }

    serialEventListerUnInit();
    serialConfigModuleUnInit();

    return OK;
}