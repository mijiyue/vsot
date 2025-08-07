#include "serialConfig.h"
#include "serialApi.h"
#include "coreBaseDefs.h"
#include "vSotBaseDefs.h"
#include "imCtiApi.h"
#include "uTimer.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "uEvent.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

typedef struct
{
    imCtiSerialSendInfo_t info;
    int32_t sockfd;
    int32_t timerId;
}imSerialInfo_t;

STATIC char *imSerialLogName = "vsot.serial.main";

STATIC serialBaudRateSetFuncPtr gSerialBaudRateSetFuncPtr = NULL;
STATIC MSG_Q_ID gImSerialMsgQ = NULL;
STATIC bool_t gIsCommandInterval = FALSE;
STATIC bool_t gSerialInitialized = FALSE;
STATIC imSerialInfo_t gSerialInfo;
STATIC SEM_ID gLockSem = NULL;
STATIC int32_t gSystemIsStarted = 0;

STATIC status_t imSerialMsgSend(imSerialMsg_t *msg);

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

void serialBaudRateSetFuncRegister(serialBaudRateSetFuncPtr func)
{
    gSerialBaudRateSetFuncPtr = func;
}

status_t serialBaudRateSet(int32_t baudRate)
{
    status_t ret = ERROR;

    if (gSerialBaudRateSetFuncPtr)
    {
        ret = gSerialBaudRateSetFuncPtr(baudRate); 
    }

    return ret;
}

status_t imSerialModeChange(int32_t enableMode)
{
    imSerialMsg_t msg;

    memset(&msg, 0, sizeof(imSerialMsg_t));
    msg.event = IM_SERIAL_EVENT_CONFIG_CHANGE;
    msg.u.configChange.configMode = IM_SERIAL_MODE_CHANGER;
    msg.u.configChange.enableMode = enableMode;
    imSerialMsgSend(&msg);

    return OK;
}

status_t imSerialUdpTimeOutInform()
{
    imSerialMsg_t msg;
    
    memset(&msg, 0, sizeof(imSerialMsg_t));
    msg.event = IM_SERIAL_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SERIAL_TIMER_UDP;

    imSerialMsgSend(&msg);

    return OK;
}

STATIC status_t imSerialSendUdpInfoProcess(imSerialSendInfo_t *info)
{
    int32_t time = 0;
    int32_t offset = 0;
    char* newStr = NULL;

    imSerialLock();

    if (0 >= gSerialInfo.timerId)
    {
        gSerialInfo.info.data = uMalloc(info->dataLen);
        if (NULL == gSerialInfo.info.data)
        {
            vSotError(imSerialLogName, "malloc error\n");
            free(info->data);
            info->data = NULL;
            imSerialUnLock();
            return ERROR;
        }
        // 创建UDP套接字
        gSerialInfo.sockfd = socket(AF_INET, SOCK_DGRAM, 0);
        gSerialInfo.info.dataLen = info->dataLen;
        gSerialInfo.info.type = IM_CTI_SERIAL_UDP;
        memcpy(gSerialInfo.info.data, info->data, info->dataLen);
        gSerialInfo.info.port = info->port;
        uStrSafeCopy(gSerialInfo.info.ipStr, sizeof(gSerialInfo.info.ipStr), info->ipStr);
        time = serialConfigCommandIntervalGet();
        gSerialInfo.timerId = uTimerAdd(imSerialUdpTimeOutInform, NULL, time);
    }
    else
    {
        newStr = realloc(gSerialInfo.info.data, info->dataLen);
        if (NULL == newStr)
        {
            vSotError(imSerialLogName, "malloc error\n");
            free(info->data);
            info->data = NULL;
            imSerialUnLock();
            return ERROR;
        }

        offset = gSerialInfo.info.dataLen;
        gSerialInfo.info.data = newStr;
        memcpy(gSerialInfo.info.data+offset, info->data, info->dataLen);
        gSerialInfo.info.dataLen += info->dataLen;
    }
    imSerialUnLock();

    free(info->data);
    info->data = NULL;
    return OK;
}

status_t imSerialTcpTimeOutInform()
{
    imSerialMsg_t msg;
    
    memset(&msg, 0, sizeof(imSerialMsg_t));
    msg.event = IM_SERIAL_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SERIAL_TIMER_TCP;

    imSerialMsgSend(&msg);

    return OK;
}

STATIC status_t imSerialSendTcpInfoProcess(imSerialSendInfo_t *info)
{
    int32_t time = 0;
    int32_t offset = 0;
    char* newStr = NULL;

    imSerialLock();
    if (0 >= gSerialInfo.timerId)
    {
        gSerialInfo.info.data = uMalloc(info->dataLen);
        if (NULL == gSerialInfo.info.data)
        {
            vSotError(imSerialLogName, "malloc error\n");
            free(info->data);
            info->data = NULL;
            imSerialUnLock();
            return ERROR;
        }
        // 创建UDP套接字
        gSerialInfo.sockfd = socket(AF_INET, SOCK_STREAM, 0);
        gSerialInfo.info.dataLen = info->dataLen;
        gSerialInfo.info.type = IM_CTI_SERIAL_TCP;
        memcpy(gSerialInfo.info.data, info->data, info->dataLen);
        gSerialInfo.info.port = info->port;
        uStrSafeCopy(gSerialInfo.info.ipStr, sizeof(gSerialInfo.info.ipStr), info->ipStr);
        time = serialConfigCommandIntervalGet();
        gSerialInfo.timerId = uTimerAdd(imSerialTcpTimeOutInform, NULL, time);
    }
    else
    {
        newStr = realloc(gSerialInfo.info.data, info->dataLen);
        if (NULL == newStr)
        {
            vSotError(imSerialLogName, "malloc error\n");
            free(info->data);
            info->data = NULL;
            imSerialUnLock();
            return ERROR;
        }

        offset = gSerialInfo.info.dataLen;
        gSerialInfo.info.data = newStr;
        memcpy(gSerialInfo.info.data+offset, info->data, info->dataLen);
        gSerialInfo.info.dataLen += info->dataLen;
    }
    imSerialUnLock();

    free(info->data);
    info->data = NULL;
    return OK;
}

status_t imSerialHttpTimeOutInform()
{
    imSerialMsg_t msg;
    
    memset(&msg, 0, sizeof(imSerialMsg_t));
    msg.event = IM_SERIAL_EVENT_TIMER;
    msg.u.timerExpire.type = IM_SERIAL_TIMER_HTTP;

    imSerialMsgSend(&msg);

    return OK;
}

STATIC status_t imSerialSendHttpInfoProcess(imSerialHttpInfo_t *info)
{
    int32_t time = 0;
    int32_t offset = 0;
    char* newStr = NULL;

    imSerialLock();
    if (0 >= gSerialInfo.timerId)
    {
        gSerialInfo.info.data = uMalloc(info->dataLen);
        if (NULL == gSerialInfo.info.data)
        {
            vSotError(imSerialLogName, "malloc error\n");
            free(info->data);
            info->data = NULL;
            imSerialUnLock();
            return ERROR;
        }
        gSerialInfo.info.dataLen = info->dataLen;
        gSerialInfo.info.type = IM_CTI_SERIAL_HTTP;
        memcpy(gSerialInfo.info.data, info->data, info->dataLen);
        uStrSafeCopy(gSerialInfo.info.url, sizeof(gSerialInfo.info.url), info->url);
        time = serialConfigCommandIntervalGet();
        gSerialInfo.timerId = uTimerAdd(imSerialHttpTimeOutInform, NULL, time);
    }
    else
    {
        newStr = realloc(gSerialInfo.info.data, info->dataLen);
        if (NULL == newStr)
        {
            vSotError(imSerialLogName, "malloc error\n");
            free(info->data);
            info->data = NULL;
            imSerialUnLock();
            return ERROR;
        }

        offset = gSerialInfo.info.dataLen;
        gSerialInfo.info.data = newStr;
        memcpy(gSerialInfo.info.data+offset, info->data, info->dataLen);
        gSerialInfo.info.dataLen += info->dataLen;
    }
    imSerialUnLock();

    free(info->data);
    info->data = NULL;
    return OK;
}

status_t imSerialTcpSendProcess(imCtiSerialSendInfo_t info, int32_t sockfd)
{
    ssize_t total_sent = 0;    // 已发送字节数
    ssize_t bytes_left = info.dataLen; // 剩余字节数
    ssize_t bytes_sent;        // 单次发送字节数

    struct sockaddr_in server_addr = 
    {
        .sin_family = AF_INET,
        .sin_port = htons(info.port),              // 目标端口
        .sin_addr.s_addr = inet_addr(info.ipStr) // 目标IP
    };

    connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr));

     while (total_sent < info.dataLen) 
     {
        // 循环发送确保数据完整传输
        bytes_sent = send(sockfd, info.data + total_sent, bytes_left, 0);
        
        if (bytes_sent == -1) {
            vSotError(imSerialLogName, "[TCP] send failed\n");
            return ERROR;  // 发送出错
        } 
        if (bytes_sent == 0) {
            break;      // 连接已关闭
        }
        
        total_sent += bytes_sent;
        bytes_left -= bytes_sent;
    }

    return OK;
}

status_t imSerialUdpSendProcess(imCtiSerialSendInfo_t info, int32_t sockfd)
{
    int32_t bytes_sent = 0;

    struct sockaddr_in server_addr = 
    {
        .sin_family = AF_INET,
        .sin_port = htons(info.port),              // 目标端口
        .sin_addr.s_addr = inet_addr(info.ipStr) // 目标IP
    };

    bytes_sent = sendto(sockfd, info.data, info.dataLen, 0, (struct sockaddr*)&server_addr, sizeof(server_addr));

    if (bytes_sent <= 0) 
    {
        vSotError(imSerialLogName, "[UDP] sendto failed\n");
        return ERROR;
    }

    return OK;
}

void imSerialInfoCleanProcess()
{
    if (gSerialInfo.info.data)
    {
        uFree(gSerialInfo.info.data);
        gSerialInfo.info.data = NULL;
    }

    memset(&gSerialInfo, 0, sizeof(imSerialInfo_t));
}

status_t imSerialTimerOutProcess(imSerialTimerEvent_t timer)
{
    imCtiSerialSendInfo_t info;

    imSerialLock();
    if (IM_SERIAL_TIMER_UDP == timer.type)
    {
        imSerialUdpSendProcess(gSerialInfo.info, gSerialInfo.sockfd);
    }
    else if (IM_SERIAL_TIMER_TCP == timer.type)
    {
        imSerialTcpSendProcess(gSerialInfo.info, gSerialInfo.sockfd);
    }
    else if (IM_SERIAL_TIMER_HTTP == timer.type)
    {
        memset(&info, 0, sizeof(imCtiSerialSendInfo_t));
        info.data = uMalloc(gSerialInfo.info.dataLen);
        if (NULL == info.data)
        {
            vSotError(imSerialLogName, "malloc fail\n");
        }
        else
        {
            memcpy(info.data, gSerialInfo.info.data, gSerialInfo.info.dataLen);
            info.dataLen = gSerialInfo.info.dataLen;
            uStrSafeCopy(info.url, sizeof(info.url), gSerialInfo.info.url);
            uEventRaise(IM_EVENT_SERIAL_UART_HTTP_SEND_EVENT, (int32_t *)&info, sizeof(imCtiSerialSendInfo_t));
        }
    }
    imSerialInfoCleanProcess();
    imSerialUnLock();

    return OK;
}

status_t imSerialConfigChangeProcess(imSerialConfigInfo_t info)
{   
    imSerialLock();
    if (IM_SERIAL_MODE_CHANGER == info.configMode && VSOT_SERIAL_TYPE_DISABLE == info.enableMode)
    {
        if (gSerialInfo.timerId > 0)
        {
            uTimerDel(gSerialInfo.timerId);
            imSerialInfoCleanProcess();
        }
    }
    else if (IM_SERIAL_URL_CHANGER == info.configMode)
    {
        if (gSerialInfo.timerId > 0)
        {
            uTimerDel(gSerialInfo.timerId);
            if (IM_CTI_SERIAL_HTTP == gSerialInfo.info.type)
            {
                imSerialHttpTimeOutInform();
            }
            else if(IM_CTI_SERIAL_TCP == gSerialInfo.info.type)
            {
                imSerialTcpTimeOutInform();
            }
            else if(IM_CTI_SERIAL_UDP == gSerialInfo.info.type)
            {
                imSerialUdpTimeOutInform();
            }
        }
    }
    imSerialUnLock();
}


STATIC int32_t imSerialHttpEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    imCtiSerialSendInfo_t *info = NULL;
    imSerialMsg_t msg;

    info = (imCtiSerialSendInfo_t *)eventParam;

    if (NULL == info)
    {
        vSotWarn(imSerialLogName, "param invalid\n");
        return -1;
    }

    memset(&msg, 0, sizeof(imSerialMsg_t));
    msg.event = IM_SERIAL_EVENT_SEND_BY_HTTP;
    msg.u.httpInfo.dataLen = info->dataLen;
    msg.u.httpInfo.data = info->data;
    uStrSafeCopy(msg.u.httpInfo.url, sizeof(msg.u.httpInfo.url), info->url);
    
    imSerialMsgSend(&msg);
    return OK;
}

STATIC int32_t imSerialSysStartProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{   
    gSystemIsStarted = 1;
    vSotDebug(imSerialLogName, "phone start");

    return 0;
}

STATIC int32_t imSerialUrlChangeEventProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{   
    imSerialMsg_t msg;

    memset(&msg, 0, sizeof(imSerialMsg_t));
    msg.event = IM_SERIAL_EVENT_CONFIG_CHANGE;
    msg.u.configChange.configMode = IM_SERIAL_URL_CHANGER;

    imSerialMsgSend(&msg);  
    return 0;
}

STATIC char *imSerialEventToString(imSerialEventType_e event)
{    
    switch(event)
    {
        case IM_SERIAL_EVENT_SEND_BY_UDP:   return "udp";
        case IM_SERIAL_EVENT_SEND_BY_TCP:   return "tcp";
        case IM_SERIAL_EVENT_SEND_BY_HTTP:  return "http";
        case IM_SERIAL_EVENT_CONFIG_CHANGE: return "config change";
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
            return;
        }
        
        if (IM_SERIAL_EVENT_SEND_BY_UDP == msg.event)
        {
            imSerialSendUdpInfoProcess(&msg.u.info);
        }
        else if (IM_SERIAL_EVENT_SEND_BY_TCP == msg.event)
        {
            imSerialSendTcpInfoProcess(&msg.u.info);
        }
        else if (IM_SERIAL_EVENT_SEND_BY_HTTP == msg.event)
        {
            imSerialSendHttpInfoProcess(&msg.u.httpInfo);
        }
        else if (IM_SERIAL_EVENT_CONFIG_CHANGE == msg.event)
        {
            imSerialConfigChangeProcess(msg.u.configChange);
        }
        else if (IM_SERIAL_EVENT_TIMER == msg.event)
        {
            imSerialTimerOutProcess(msg.u.timerExpire);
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
STATIC status_t imSerialMsgSend(imSerialMsg_t *msg)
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

    memset(&gSerialInfo, 0, sizeof(imSerialInfo_t));
    uEventCare(IM_EVENT_SERIAL_UART_HTTP_EVENT, (EVENTPROCESS)imSerialHttpEventProcess, NULL);
    uEventCare("VCORE_START_EVENT", (EVENTPROCESS)imSerialSysStartProcess, NULL);
    uEventCare(IM_EVENT_UART_URL_CHANGE_EVENT, (EVENTPROCESS)imSerialUrlChangeEventProcess, NULL);
    imCtiSerialSendByModeFuncRegisterCb(serialSendByInfo);
    gIsCommandInterval = FALSE;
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

    uEventClear(IM_EVENT_SERIAL_UART_HTTP_EVENT, (EVENTPROCESS)imSerialHttpEventProcess, NULL);
    uEventClear("VCORE_START_EVENT", (EVENTPROCESS)imSerialSysStartProcess, NULL);
    uEventClear(IM_EVENT_UART_URL_CHANGE_EVENT, (EVENTPROCESS)imSerialUrlChangeEventProcess, NULL);
    return OK;
}