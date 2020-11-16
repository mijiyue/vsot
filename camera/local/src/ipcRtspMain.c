#include "ipcConfig.h"
#include "ipcMain.h"
#include "ipcRtsp.h"
#include "logApi.h"
#include "ulist.h"
#include "uMem.h"
#include "uIdManager.h"
#include "uString.h"
#include "osaSem.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <netinet/in.h>

STATIC const char *rtspServerLogTag = "ipc.rtsp.main";

const char *rtspSessionStateString(int32_t state)
{
    switch(state)
    {
        case RTSP_STATE_INIT:           return "Init";
        case RTSP_STATE_PRE_READY:      return "Pre Reday";
        case RTSP_STATE_READY:          return "Ready";
        case RTSP_STATE_PRE_PLAY:       return "Pre Play";
        case RTSP_STATE_PLAY:           return "Play";
        case RTSP_STATE_PRE_TEARDOWN:   return "Pre Teardown";
        case RTSP_STATE_TEARDOWN:       return "Teardown";
        default:                        return "Session State Unknown";
    }
}

const char *rtspMethodString(int32_t state)
{
    switch(state)
    {
        case RTSP_ERROR:                return "Error";
        case RTSP_METHOD_DESCRIBE:      return "DESCRIBE";
        case RTSP_METHOD_ANNOUNCE:      return "ANNOUNCE";
        case RTSP_METHOD_OPTIONS:       return "OPTIONS";
        case RTSP_METHOD_PAUSE:         return "PAUSE";
        case RTSP_METHOD_PLAY:          return "PLAY";
        case RTSP_METHOD_RECORD:        return "RECORD";
        case RTSP_METHOD_REDIRECT:      return "REDIRECT";
        case RTSP_METHOD_SETUP:         return "SETUP";
        case RTSP_REPLY_200:            return "200";
        case RTSP_REPLY_OTHER:          return "OTHER";
        case RTSP_CODE_MAX:             return "MAX";
        default:                        return "Rtsp Method Unknown";
    }
}


STATIC uint16_t rtspServerRtpPortGet(void *handle)
{
    rtspSessionInfo_t *sessionInfo = NULL;

    if (handle)
    {
        sessionInfo = (rtspSessionInfo_t *)handle;
        return sessionInfo->sendtoIpcUsingPort;
    }
    else
    {
        return 0;
    }
}

STATIC mmRtpRelay_t *rtspServerRtpRelayGet(rtspServerContext_t *serverContext, rtspSessionInfo_t *sessionInfo)
{
    mmRtpRelayParam_t relay;

    memset(&relay, 0, sizeof(relay));
    relay.portGetCb = (mmRtpRelayPortGetCb)rtspServerRtpPortGet;
    relay.portGetHandle = (void *)sessionInfo;
    relay.isDscpActive = 0;
    relay.dscpValue = 0;
    relay.sendtoLocal = FALSE;
    relay.sendtoRemotePt = 0;
    relay.sendtoRemoteType = MM_RTP_RELAY_SEND2REMOTE_BY_PORT;
    relay.sendtoRemoteUsingPort = sessionInfo->sendtoClientUsingPort;
    relay.sendtoRemoteAddrVer = MM_IPV4;
    relay.sendtoRemoteAddr.v4 = ntohl(inet_addr(sessionInfo->clientIp));
    relay.sendtoRemotePort = sessionInfo->clientRtpPort;  
    
    relay.sourcePort = sessionInfo->ipcRtpPort;
    relay.sourceAddr.v4 = ntohl(inet_addr(serverContext->exIpCameraIp));
    
    relay.recvSourceBindLocalAddr.v4 = INADDR_ANY;
    relay.sendtoRemoteBindLocalAddr.v4 = INADDR_ANY;

    return mmRtpRelayNew(&relay);
}

STATIC bool_t rtspServerSessionExistBySocket(ulist_t *sessionList, int32_t socket)
{
    int32_t pos;
    rtspSessionInfo_t *sessionInfo = NULL;
        
    pos = 0;
    while (!uListEol(sessionList, pos))
    {
        sessionInfo = (rtspSessionInfo_t *)uListGet(sessionList, pos);
        if (sessionInfo && sessionInfo->clientSocket==socket)
        {
            return TRUE;
        }
        pos++;
    }
    return FALSE;
}

STATIC void rtspServerSessionStateUpdate(rtspSessionInfo_t *sessionInfo, rtspCode_e code)
{  
    if (code<=RTSP_ERROR || code>=RTSP_CODE_MAX)
    {
        return;
    }

    if (RTSP_METHOD_TEARDOWN == code)
    {
        sessionInfo->curState = RTSP_STATE_PRE_TEARDOWN;
        return;
    }
    
    switch (sessionInfo->curState) 
    {
        case RTSP_STATE_INIT:
        {
            switch (code)
            {
                case RTSP_METHOD_SETUP:
                {
                    sessionInfo->curState = RTSP_STATE_PRE_READY;
                    break;  
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        case RTSP_STATE_PRE_READY:
        {
            switch (code)
            {
                case RTSP_REPLY_200:
                {
                    sessionInfo->curState = RTSP_STATE_READY;
                    break;
                }                
                default:
                {
                    break;
                }
            }
            break;
        }                   
        case RTSP_STATE_READY:
        {
            switch (code) 
            {
                case RTSP_METHOD_PLAY:
                {
                    sessionInfo->curState = RTSP_STATE_PRE_PLAY;
                    break;                        
                }
                case RTSP_METHOD_SETUP:                                         
                {
                    sessionInfo->curState = RTSP_STATE_PRE_READY;
                    break;
                }
                default:
                    break;
            }
            break;
        }
        case RTSP_STATE_PRE_PLAY:
        {
            switch (code)
            {
                case RTSP_REPLY_200:
                {
                    sessionInfo->curState = RTSP_STATE_PLAY;
                    break;
                }    
                case RTSP_METHOD_SETUP:                                         
                {
                    sessionInfo->curState = RTSP_STATE_PRE_READY;
                    break;
                }
                default:
                {
                    break;
                }
            }
            break;
        }
        case RTSP_STATE_PLAY:
        {
            switch (code)
            {
                case RTSP_METHOD_PLAY:
                {
                    sessionInfo->curState = RTSP_STATE_PRE_PLAY;
                    break;                        
                }
                case RTSP_METHOD_SETUP:                                         
                {
                    sessionInfo->curState = RTSP_STATE_PRE_READY;
                    break;
                }
                default:
                    break;
            }
            
            break;
        }
        case RTSP_STATE_PRE_TEARDOWN:
        {
            switch (code)
            {
                case RTSP_REPLY_200:
                {
                    sessionInfo->curState = RTSP_STATE_TEARDOWN;
                    break;
                }                
                default:
                {
                    break;
                }
            }
        }
        default:
        {        
           break;
        }
    }
    
}

STATIC void rtspServerSessionDestroy(rtspServerContext_t *serverContext, int32_t sessionId)
{
    int32_t pos;
    rtspSessionInfo_t *sessionInfo = NULL;

    pos = 0;
    while (!uListEol(serverContext->sessionList, pos))
    {
        sessionInfo = (rtspSessionInfo_t *)uListGet(serverContext->sessionList, pos);
        if (sessionInfo && sessionInfo->sessionId==sessionId)
        {
            uListRemove(serverContext->sessionList, pos);
            uIdReleaseModuleUniqueId(serverContext->name, sessionId);
            if (sessionInfo->relay)
            {
                mmRtpRelayDelete(sessionInfo->relay);
            }
            close(sessionInfo->clientSocket);
            close(sessionInfo->exSocket);
            uFree(sessionInfo);
            sessionInfo = NULL;
            
            logInfo(rtspServerLogTag, "%s Success . sessionId=%d", __FUNCTION__, sessionId);
            return;
        }
        pos++;
    }

    logInfo(rtspServerLogTag, "%s Fail . sessionId=%d not exist", __FUNCTION__, sessionId);
    
    return;
}

STATIC rtspSessionInfo_t *rtspServerSessionCreate(rtspServerContext_t *serverContext, int32_t clientSocket, char *clientIp)
{
    rtspSessionInfo_t *sessionInfo = NULL;

    sessionInfo = uMalloc(sizeof(rtspSessionInfo_t));
    if (NULL == sessionInfo)
    {
        logError(rtspServerLogTag, "%s malloc fail .", __FUNCTION__);
        return NULL;
    }
    
    if (serverContext->serverType == SERVER_TYPE_EX_IPCAMERA)
    {
        int32_t exSocket;
        
        exSocket = tcpConnect(serverContext->exIpCameraIp, serverContext->exIpCameraPort);
        if (exSocket < 0)
        {
            logError(rtspServerLogTag, "%s tcp connect error .", __FUNCTION__);
            uFree(sessionInfo);
            return NULL;
        }
        sessionInfo->exSocket = exSocket;
    }

    sessionInfo->sessionId = uIdGetModuleAvailableUniqueId(serverContext->name);
    sessionInfo->clientSocket = clientSocket;
    uStrSafeCopy(sessionInfo->clientIp, SERVER_IP_LEN, clientIp);
    if (strcmp(serverContext->serverMUrl, serverContext->exIpCameraMUrl) == 0)
    {
        sessionInfo->sameRtspUrl = 1;
    }
    logDebug(rtspServerLogTag, "%s Success sessionId=%d.", __FUNCTION__, sessionInfo->sessionId);
    
    return sessionInfo;
}

STATIC int32_t rtspServerMsgParse(rtspServerContext_t *serverContext, rtspSessionInfo_t *sessionInfo, 
    char *buffer, int32_t size, rtspReadMsgType_e msgType)
{  
    int32_t statusChange = 0;
    rtspCode_e code = RTSP_ERROR;
    rtspSessionState_e oldState;
    char uri[URL_LEN_MAX];

    if (READ_MSG_CLIENT == msgType)
    {
        char method[32];
        char ver[32];

        memset(method, 0, sizeof(method));
        memset(uri, 0, sizeof(uri));
        memset(ver, 0, sizeof(ver));

        if ((sscanf(buffer, " %31s %511s %31s\r\n", method, uri, ver)) == 3)
        {
            if (strcmp(method, RTSP_METHOD_STR_OPTIONS) == 0)
            {
                code = RTSP_METHOD_OPTIONS;
            }
            else if (strcmp(method, RTSP_METHOD_STR_DESCRIBE) == 0)
            {
                code = RTSP_METHOD_DESCRIBE;
            }
            else if (strcmp(method, RTSP_METHOD_STR_SETUP) == 0) 
            {
                code = RTSP_METHOD_SETUP;
            }
            else if (strcmp(method, RTSP_METHOD_STR_PLAY) == 0) 
            {
                code = RTSP_METHOD_PLAY;
            }
            else if (strcmp(method, RTSP_METHOD_STR_TEARDOWN) == 0) 
            {
                code = RTSP_METHOD_TEARDOWN;
            }
            else if (strcmp(method, RTSP_METHOD_STR_ANNOUNCE) == 0)
            {
                code = RTSP_METHOD_ANNOUNCE;
            }
            else if (strcmp(method, RTSP_METHOD_STR_GET_PARAMETER) == 0)
            {
                code = RTSP_METHOD_GET_PARAMETERS;
            }    
            else if (strcmp(method, RTSP_METHOD_STR_PAUSE) == 0) 
            {
                code = RTSP_METHOD_PAUSE;
            }    
            else if (strcmp(method, RTSP_METHOD_STR_RECORD) == 0) 
            {
                code = RTSP_METHOD_RECORD;
            }
            else if (strcmp(method, RTSP_METHOD_STR_REDIRECT) == 0) 
            {
                code = RTSP_METHOD_REDIRECT;
            }
            else if (strcmp(method, RTSP_METHOD_STR_SET_PARAMETER) == 0) 
            {
                code = RTSP_METHOD_SET_PARAMETER;
            }

            if (NULL==strstr(uri, serverContext->serverMUrl) && NULL==strstr(uri, serverContext->serverSUrl))
            {
                logInfo(rtspServerLogTag, "%s session%d url[%s] error", __FUNCTION__, sessionInfo->sessionId, uri);
                return statusChange;
            }
        }
        if (code == RTSP_ERROR)
        {
            if (sessionInfo->rtpOverRtsp)
            {
                memcpy(sessionInfo->exOutBuffer, buffer, size);
                sessionInfo->exOutSize=size;
                return statusChange;
            }
            else
            {
                logInfo(rtspServerLogTag, "%s session %d error client msg", __FUNCTION__, sessionInfo->sessionId);
                return statusChange;
            }
        }
    }
    else if (READ_MSG_IPCAMERA == msgType)
    {
        char status[8];
        char ver[32];
        char describe[32];

        memset(status, 0, sizeof(status));
        memset(ver, 0, sizeof(ver));
        memset(describe, 0, sizeof(describe));
        if (strncmp(buffer, "RTSP", 4) != 0)
        {            
            if (sessionInfo->rtpOverRtsp)
            {
                memcpy(sessionInfo->outBuffer, buffer, size);
                sessionInfo->outSize=size;
                return statusChange;
            }
            else
            {
                logInfo(rtspServerLogTag, "%s session %d error camera msg", __FUNCTION__, sessionInfo->sessionId);
                return statusChange;
            }
        }
        else if (sscanf(buffer, " %31s %7s %31s\r\n", ver, status, describe) == 3)
        {
            if (strcmp(status, RTSP_REPLY_STR_200) == 0)
            {
                code = RTSP_REPLY_200;
            }
            else
            {
                code = RTSP_REPLY_OTHER;
            }
        }
    }

    oldState = sessionInfo->curState;
    rtspServerSessionStateUpdate(sessionInfo, code);
    if (oldState != sessionInfo->curState)
    {
        statusChange = 1;
        if (RTSP_STATE_PRE_READY == sessionInfo->curState)
        {
            char *start = NULL;
            char *end = NULL;
            char port[6];
            
            start = strstr(buffer, "client_port=");
            if (start)
            {
                start += 12;
                end = strchr(start, '-');
                if (end)
                {
                    memset(port, 0, sizeof(port));
                    strncpy(port, start, (end-start));
                    sessionInfo->clientRtpPort = atoi(port);
                }
            }

            start = strstr(buffer, "Transport: ");
            if (start)
            {
                start += strlen("Transport: ");
                if (strncmp(start, "RTP/AVP/TCP", strlen("RTP/AVP/TCP")) == 0)
                {
                    sessionInfo->rtpOverRtsp = 1;
                }
                else
                {
                    sessionInfo->rtpOverRtsp = 0;
                }
            }
            if (!sessionInfo->rtpOverRtsp)
            {
                sessionInfo->sendtoIpcUsingPort = tcpGetAvailablePort();
            }
        }
        else if (RTSP_STATE_READY == sessionInfo->curState)
        {
            char *start = NULL;
            char *end = NULL;
            char port[6];

            start = strstr(buffer, "server_port=");
            if (start)
            {
                start += 12;
                end = strchr(start, '-');
                if (end)
                {
                    memset(port, 0, sizeof(port));
                    strncpy(port, start, (end-start));
                    sessionInfo->ipcRtpPort = atoi(port);
                }
            }
            if (!sessionInfo->rtpOverRtsp)
            {
                sessionInfo->sendtoClientUsingPort = tcpGetAvailablePort();
            }
        }
    }

    if (SERVER_TYPE_EX_IPCAMERA == serverContext->serverType)
    {
        if (READ_MSG_IPCAMERA == msgType)
        {
            memset(sessionInfo->outBuffer, 0, RTSP_BUFFERSIZE);
            memcpy(sessionInfo->outBuffer, buffer, size);
            sessionInfo->outSize = size;
            ipcClientBufferConvert(serverContext, sessionInfo);
        }
        else
        {
            memset(sessionInfo->exOutBuffer, 0, RTSP_BUFFERSIZE);
            memcpy(sessionInfo->exOutBuffer, buffer, size);
            sessionInfo->exOutSize = size;
            ipcServerBufferConvert(serverContext, sessionInfo);
        }
    }

    logDebug(rtspServerLogTag, "%s sessionId=%d,method=%s,oldState=%s,curState=%s", 
        __FUNCTION__, sessionInfo->sessionId, rtspMethodString(code), rtspSessionStateString(oldState), rtspSessionStateString(sessionInfo->curState));

    return statusChange;
}

STATIC void rtspSesseionProcess(rtspServerContext_t *serverContext, rtspSessionInfo_t *sessionInfo)
{
    char buffer[RTSP_BUFFERSIZE+1];
    int32_t size;
    int32_t ret;
    int32_t statusChange = 0;

    if (!serverContext || !sessionInfo)
    {
        return ;
    }

    sessionInfo->valid = 1;
    while(serverContext->valid)
    {
        statusChange = 0;
            
        /*read ipCamera*/
        if (serverContext->serverType == SERVER_TYPE_EX_IPCAMERA)
        {
            size = 0;
            ret = tcpRead(sessionInfo->exSocket, buffer, RTSP_BUFFERSIZE, &size);
            if (ret == OK)
            {
                if (size > 0)
                {
                    /*printf(">>>>>>> read ipc %d:\n%s\n", size, buffer);*/
                    buffer[size] = '\0';
                    statusChange = rtspServerMsgParse(serverContext, sessionInfo, buffer, size, READ_MSG_IPCAMERA);
                }
            }
            else
            {
                logInfo(rtspServerLogTag, "%s session=%d ipCamera read error.", __FUNCTION__, sessionInfo->sessionId);
                goto DISCONNECT;
            }
        }

        /*read client*/
        size = 0;
        ret = tcpRead(sessionInfo->clientSocket, buffer, RTSP_BUFFERSIZE, &size);
        if (ret == OK)
        {   
            if (size > 0)
            {
                /*printf(">>>>>>> read client %d:\n%s\n", size, buffer);*/
                buffer[size] = '\0';
                statusChange = rtspServerMsgParse(serverContext, sessionInfo, buffer, size, READ_MSG_CLIENT);
            }
        }
        else
        {
            logInfo(rtspServerLogTag, "%s session=%d client read error.", 
                __FUNCTION__, sessionInfo->sessionId);
            goto DISCONNECT;
        }

        /*write client*/
        if (sessionInfo->outSize > 0)
        {
            /*printf(">>>>>>> write client %d:\n%s\n",sessionInfo->outSize, sessionInfo->outBuffer);*/
            ret = tcpWrite(sessionInfo->clientSocket, sessionInfo->outBuffer, sessionInfo->outSize);
            if (ret == OK)
            {
                sessionInfo->outSize = 0;
            }
            else
            {
                logInfo(rtspServerLogTag, "%s session %d client write error.", 
                    __FUNCTION__, sessionInfo->sessionId);
                goto DISCONNECT;
            }
        }

        /*write ipCamera*/
        if (sessionInfo->exOutSize > 0)
        {                
            /*printf(">>>>>>> write ipc %d:\n%s\n",sessionInfo->exOutSize, sessionInfo->exOutBuffer);*/
            ret = tcpWrite(sessionInfo->exSocket, sessionInfo->exOutBuffer, sessionInfo->exOutSize);
            if (ret == OK)
            {
                sessionInfo->exOutSize = 0;
            }
            else
            {
                logInfo(rtspServerLogTag, "%s session %d ipCamera write error.", 
                    __FUNCTION__, sessionInfo->sessionId);
                goto DISCONNECT;
            }
        }

        
        if (statusChange)
        {
            logInfo(rtspServerLogTag, "%s session %d curState=%s .", 
                    __FUNCTION__, sessionInfo->sessionId, rtspSessionStateString(sessionInfo->curState));
            if (RTSP_STATE_TEARDOWN == sessionInfo->curState)
            {
                logInfo(rtspServerLogTag, "%s session %d teardown.", 
                    __FUNCTION__, sessionInfo->sessionId);
                goto DISCONNECT;
            }
            else if (RTSP_STATE_READY == sessionInfo->curState)
            {
                if (sessionInfo->relay)
                {
                    mmRtpRelayDelete(sessionInfo->relay);
                    sessionInfo->relay = NULL;
                }
                if (!sessionInfo->rtpOverRtsp)
                {
                    sessionInfo->relay = rtspServerRtpRelayGet(serverContext, sessionInfo);
                    if (NULL == sessionInfo->relay)
                    {
                        logInfo(rtspServerLogTag, "%s session %d rtp relay get error.", 
                            __FUNCTION__, sessionInfo->sessionId);
                        goto DISCONNECT;
                    }
                }
            }
        }
    }
    
    logInfo(rtspServerLogTag, "%s session %d exit.", __FUNCTION__, sessionInfo->sessionId);
    sessionInfo->valid = 0;
    return;

    DISCONNECT:
    logInfo(rtspServerLogTag, "%s session %d Destroy.", __FUNCTION__, sessionInfo->sessionId);
    rtspServerSessionDestroy(serverContext, sessionInfo->sessionId);
}

STATIC void rtspServerTask(rtspServerContext_t *serverContext)
{
    int32_t acceptSocket;
    char *clientIp = NULL;
    char sessionName[64];
    rtspSessionInfo_t *sessionInfo = NULL;
    
    if (NULL == serverContext)
    {
        logError(rtspServerLogTag, "%s serverContext is NULL !", __FUNCTION__);
        return ;
    }
    
    logInfo(rtspServerLogTag, "%s server name %s.", __FUNCTION__, serverContext->name);
    
    serverContext->state = RTSP_SERVER_STATE_RUNNING;
    while (serverContext->valid)
    {               
        acceptSocket = tcpAccept(serverContext->listenSocket, &clientIp);
        if (acceptSocket > 0)
        {        
            logDebug(rtspServerLogTag, "%s have new client(%s) connection.", __FUNCTION__, clientIp?clientIp:"");
            if (rtspServerSessionExistBySocket(serverContext->sessionList, acceptSocket))
            {
                logInfo(rtspServerLogTag, "%s socket %d existing.", __FUNCTION__, acceptSocket);
            }
            else if (uListSize(serverContext->sessionList) >= serverContext->maxSessionNum)
            {
                close(acceptSocket);
                logInfo(rtspServerLogTag, "%s session full.", __FUNCTION__);
            }
            else
            {
                sessionInfo = rtspServerSessionCreate(serverContext, acceptSocket, clientIp);
                if (NULL == sessionInfo)
                {
                    close(acceptSocket);
                    logInfo(rtspServerLogTag, "%s session create fail.", __FUNCTION__);
                }
                else
                {
                    logInfo(rtspServerLogTag, "%s session create Success. sessoinId=%d", 
                        __FUNCTION__, sessionInfo->sessionId);
                    uListAppend(serverContext->sessionList, (addr_t)sessionInfo);
                    sprintf(sessionName, "rtspSesssion%d", sessionInfo->sessionId);
                    taskSpawn(sessionName, 210, 0, 16*1024, (FUNCPTR)rtspSesseionProcess, (int)serverContext,(int)sessionInfo,2,3,4,5,6,7,8,9);
                }
            }
        }
        
        if (clientIp)
        {
            uFree(clientIp);
            clientIp = NULL;
        }

        usleep(5*1000);
    } 

    while(!uListEol(serverContext->sessionList, 0))
    {
        sessionInfo = (rtspSessionInfo_t *)uListGet(serverContext->sessionList, 0);
        if (sessionInfo)
        {
            if (sessionInfo->valid==0)
            {
                rtspServerSessionDestroy(serverContext, sessionInfo->sessionId);
            }
        }
        else
        {
            uListRemove(serverContext->sessionList, 0);
        }
    }
    logInfo(rtspServerLogTag, "%s Stop .", __FUNCTION__);
    
    serverContext->state = RTSP_SERVER_STATE_IDLE;
}

rtspServerContext_t *rtspServerContextNew(char *name, char *serverIp, 
    uint32_t serverPort, char *user, char *password, rtspServerType_e serverType, 
    char *exIpCameraIp, uint16_t exIpCameraPort)
{
    rtspServerContext_t *serverContext = NULL;

    if ((NULL == name) ||(strlen(name) <= 0))
    {
        logError(rtspServerLogTag, "%s name is NULL.", __FUNCTION__);
        return NULL;
    }

    serverContext = (rtspServerContext_t *)uMalloc(sizeof(rtspServerContext_t));
    if (NULL == serverContext)
    {
        logError(rtspServerLogTag, "%s context malloc failed !", __FUNCTION__);
        return NULL;
    }

    serverContext->valid = 1;
    serverContext->state = RTSP_SERVER_STATE_IDLE;
    uStrSafeCopy(serverContext->name, SERVER_NAME_LEN, name);
    serverContext->maxSessionNum = 10;
    uStrSafeCopy(serverContext->serverIp, SERVER_IP_LEN, serverIp);
    serverContext->serverPort = serverPort;
    uStrSafeCopy(serverContext->serverUser, USERNAME_LEN_MAX, user);
    uStrSafeCopy(serverContext->serverPwd, PASSWORD_LEN_MAX, password);
    uStrSafeCopy(serverContext->serverMUrl, RTSP_URL_LEN, FANVIL_RTSP_M_URL);
    uStrSafeCopy(serverContext->serverMBaseUrl, RTSP_URL_LEN, FANVIL_RTSP_M_BASE_URL);
    uStrSafeCopy(serverContext->serverSUrl, RTSP_URL_LEN, FANVIL_RTSP_S_URL);
    uStrSafeCopy(serverContext->serverSBaseUrl, RTSP_URL_LEN, FANVIL_RTSP_S_BASE_URL);
    serverContext->serverType = serverType;
    uStrSafeCopy(serverContext->exIpCameraIp, SERVER_IP_LEN, exIpCameraIp);
    serverContext->exIpCameraPort = exIpCameraPort;
    if (IPC_XM == ipcCurBrandGet())
    {
        uStrSafeCopy(serverContext->exIpCameraMUrl, RTSP_URL_LEN, XM_RTSP_M_URL);
        uStrSafeCopy(serverContext->exIpCameraMBaseUrl, RTSP_URL_LEN, XM_RTSP_M_BASE_URL);
        uStrSafeCopy(serverContext->exIpCameraSUrl, RTSP_URL_LEN, XM_RTSP_S_URL);
        uStrSafeCopy(serverContext->exIpCameraSBaseUrl, RTSP_URL_LEN, XM_RTSP_S_BASE_URL);
    }
    else
    {
        uStrSafeCopy(serverContext->exIpCameraMUrl, RTSP_URL_LEN, FANVIL_RTSP_M_URL);
        uStrSafeCopy(serverContext->serverMBaseUrl, RTSP_URL_LEN, FANVIL_RTSP_M_BASE_URL);
        uStrSafeCopy(serverContext->exIpCameraSUrl, RTSP_URL_LEN, FANVIL_RTSP_S_URL);
        uStrSafeCopy(serverContext->serverSBaseUrl, RTSP_URL_LEN, FANVIL_RTSP_S_BASE_URL);
    }
    serverContext->sessionList = uListInit(TRUE);
    uIdRegisterUniqueIdModule(name, 0, serverContext->maxSessionNum+1);
    logInfo(rtspServerLogTag, "%s Success ! name=%s. ", __FUNCTION__, name);    
    return serverContext;
}

status_t rtspServerExecute(rtspServerContext_t *serverContext)
{
    int32_t socket;

    if (NULL == serverContext)
    {
        logError(rtspServerLogTag, "%s serverContext is NULL !", __FUNCTION__);
        return ERROR;
    }

    logDebug(rtspServerLogTag, "%s Start ! name=%s", __FUNCTION__, serverContext->name);

    if (serverContext->valid==0 || RTSP_SERVER_STATE_IDLE!=serverContext->state)
    {
        logInfo(rtspServerLogTag, "%s rtsp server already running !", __FUNCTION__);
        return OK;
    }

    socket = tcpListen(serverContext->serverPort);
    if (socket < 0)
    {
        logError(rtspServerLogTag, "%s tcpListen fail !", __FUNCTION__);
        return ERROR;
    }
    serverContext->listenSocket = socket;

    taskSpawn(serverContext->name, 210, 0, 16*1024, (FUNCPTR)rtspServerTask, (int)serverContext,1,2,3,4,5,6,7,8,9);

    logInfo(rtspServerLogTag, "%s Success ! name=%s", __FUNCTION__, serverContext->name);
    return OK;
}

status_t rtspServerDestroy(rtspServerContext_t *serverContext)
{
    if (NULL == serverContext)
    {
        logError(rtspServerLogTag, "%s serverContext is NULL !", __FUNCTION__);
        return ERROR;
    }

    logInfo(rtspServerLogTag, "%s Start ! name=%s", __FUNCTION__, serverContext->name);
    
    serverContext->valid = 0;
    while(serverContext->state != RTSP_SERVER_STATE_IDLE)
    {
        usleep(20*1000);
    }

    uListUninit(serverContext->sessionList);
    
    uIdUnregisterUniqueIdModule(serverContext->name);

    close(serverContext->listenSocket);

    uFree(serverContext);

    logInfo(rtspServerLogTag, "%s Success !", __FUNCTION__);
    return OK;

}

void rtspServerShow(rtspServerContext_t *serverContext)
{
    if (NULL == serverContext)
    {
        logInfo(rtspServerLogTag, "%s NULL !", __FUNCTION__);
        return ;
    }

    logInfo(rtspServerLogTag, "valid=%d", serverContext->valid);
    logInfo(rtspServerLogTag, "name=%s", serverContext->name);
    logInfo(rtspServerLogTag, "state=%d", serverContext->state);
    logInfo(rtspServerLogTag, "maxSessionNum=%d", serverContext->maxSessionNum);
    logInfo(rtspServerLogTag, "serverIp=%s", serverContext->serverIp);
    logInfo(rtspServerLogTag, "serverPort=%d", serverContext->serverPort);
    logInfo(rtspServerLogTag, "serverUser=%s", serverContext->serverUser);
    logInfo(rtspServerLogTag, "serverPwd=%s", serverContext->serverPwd);
    logInfo(rtspServerLogTag, "serverMUrl=%s", serverContext->serverMUrl);
    logInfo(rtspServerLogTag, "serverMBaseUrl=%s", serverContext->serverMBaseUrl);
    logInfo(rtspServerLogTag, "serverSUrl=%s", serverContext->serverSUrl);
    logInfo(rtspServerLogTag, "serverSBaseUrl=%s", serverContext->serverSBaseUrl);
    logInfo(rtspServerLogTag, "listenSocket=%d", serverContext->listenSocket);
    logInfo(rtspServerLogTag, "serverType=%d", serverContext->serverType);
    logInfo(rtspServerLogTag, "exIpCameraIp=%s", serverContext->exIpCameraIp);
    logInfo(rtspServerLogTag, "exIpCameraPort=%d", serverContext->exIpCameraPort);
    logInfo(rtspServerLogTag, "exIpCameraMUrl=%s", serverContext->exIpCameraMUrl);
    logInfo(rtspServerLogTag, "exIpCameraMBaseUrl=%s", serverContext->exIpCameraMBaseUrl);
    logInfo(rtspServerLogTag, "exIpCameraSUrl=%s", serverContext->exIpCameraSUrl);
    logInfo(rtspServerLogTag, "exIpCameraSBaseUrl=%s", serverContext->exIpCameraSBaseUrl);
}

