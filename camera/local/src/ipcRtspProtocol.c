#include "ipcRtsp.h"
#include "logApi.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <errno.h>


#define MD5_DIGEST_LENGTH   16

STATIC const char *rtspServerLogTag = "ipc.rtsp.protocol";

int32_t tcpListen(uint16_t port)
{
    int32_t socketFd = -1;
    SOCKADDR_IN local;
    int32_t v = 1;

    socketFd = socket(AF_INET, SOCK_STREAM, 0);
    if (socketFd < 0) 
    {
        logError(rtspServerLogTag, "%s socket create fail.", __FUNCTION__);
        return ERROR;
    }

    setsockopt(socketFd, SOL_SOCKET, SO_REUSEADDR, (char *)&v, sizeof(int32_t));

    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(port);
    if (bind(socketFd, (PSOCKADDR)&local, SOCKADDR_LEN)) 
    {
        logError(rtspServerLogTag, "%s port:%d bind fail.", __FUNCTION__, port);
        close(socketFd);
        return ERROR;
    }

    if (fcntl(socketFd, F_SETFL,O_NONBLOCK) < 0) 
    {
        logError(rtspServerLogTag, "%s socket set nonblock fail.", __FUNCTION__);
        close(socketFd);
        return ERROR;
    }

    if (listen(socketFd, 10) < 0) 
    {
        logError(rtspServerLogTag, "%s socket listen fail.", __FUNCTION__);
        close(socketFd);
        return ERROR;
    }

    logDebug(rtspServerLogTag, "%s Success listen socket %d.", __FUNCTION__, socketFd);
    return socketFd;
}

int32_t tcpAccept(int32_t socket, char **remoteAddr)
{
    int32_t newSocket;
    SOCKADDR_IN remote;
    int32_t addrlen = SOCKADDR_LEN;

    addrlen = SOCKADDR_LEN;
    memset(&remote, 0, addrlen);
    
    newSocket = accept(socket, (PSOCKADDR)&remote, &addrlen);
    if (newSocket > 0)
    {
        if (remoteAddr)
        {
            (*remoteAddr) = uMalloc(20);
            sprintf((*remoteAddr), "%s", inet_ntoa(remote.sin_addr));
        }
    }
    
    return newSocket;
}

int32_t tcpConnect(char *addr, uint16_t port)
{
    int32_t socketFd;
	int32_t one = 1;/*used to set SO_KEEPALIVE*/
    SOCKADDR_IN local;
	int32_t v = 1;
    
	if ((socketFd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP))<0) 
    {
        logError(rtspServerLogTag, "%s socket create fail.", __FUNCTION__);
		return ERROR;
	}
    
	setsockopt(socketFd, SOL_SOCKET, SO_REUSEADDR, (char *) &v, sizeof(int32_t));
    
	local.sin_family = AF_INET;
	local.sin_addr.s_addr = inet_addr(addr);//htonl(addr);
	local.sin_port = htons(port);

    #if 0
	if (fcntl(socketFd, F_SETFL,O_NONBLOCK) < 0) 
    {
        logError(rtspServerLogTag, "%s socket set nonblock fail.", __FUNCTION__);
        close(socketFd);
        return ERROR;
    }
	#endif
	if (connect(socketFd,(struct sockaddr*)&local, SOCKADDR_LEN) < 0) 
    {
        logError(rtspServerLogTag, "%s connect fail.", __FUNCTION__);
        close(socketFd);
		return ERROR;
	}   
    #if 0
	if(setsockopt(socket, SOL_SOCKET, SO_KEEPALIVE, &one, sizeof(one))<0)
    {
        logError(rtspServerLogTag, "%s set socket SO_KEEPALIVE fail.", __FUNCTION__);
        close(socket);
		return ERROR;
	}
    #endif
	return socketFd;
}

status_t tcpRead(int32_t socket, char *buffer, int32_t maxSize, int32_t *readLen)
{
    int32_t selectRet;
    int32_t readSize = 0;
    fd_set rset;
    int32_t maxfd = 0;
    struct timeval t;
    
    FD_ZERO(&rset);
    t.tv_sec=0;
    t.tv_usec=20*1000;
    FD_SET(socket,&rset);
    maxfd = socket;
    
    selectRet = select(maxfd+1,&rset,0,0,&t);
    if (selectRet < 0)
    {
        logInfo(rtspServerLogTag, "%s select socket %d failed.", __FUNCTION__, socket);
        return ERROR;
    }
    else if (selectRet > 0)
    {
        if (FD_ISSET(socket,&rset))
        {
            readSize = read(socket, buffer, maxSize);
            if (readSize <= 0)
            {
                logInfo(rtspServerLogTag, "%s read socket %d failed. size=%d", __FUNCTION__, socket, readSize);
                return ERROR;
            }
        }
    }

    if (readLen)
    {
        *readLen = readSize;
    }
    return OK;
}

status_t tcpWrite(int32_t socket, char *buffer, int32_t maxSize)
{
    int32_t selectRet;
    int32_t writeLen = 0;
    int32_t totalLen = 0;
    fd_set wset;
    int32_t maxfd = 0;
    struct timeval t;

    while(totalLen < maxSize)
    {
        FD_ZERO(&wset);
        t.tv_sec=0;
        t.tv_usec=20*1000;
        FD_SET(socket,&wset);
        maxfd = socket;
        
        selectRet = select(maxfd+1, 0, &wset, 0, &t);
        if (selectRet < 0)
        {
            logInfo(rtspServerLogTag, "%s select socket %d failed.", __FUNCTION__, socket);
            return ERROR;
        }
        else if (selectRet > 0)
        {
            if (FD_ISSET(socket,&wset))
            {
                writeLen = write(socket, buffer+totalLen, maxSize-totalLen);
                if (writeLen <= 0)
                {
                    logInfo(rtspServerLogTag, "%s read socket %d failed. size=%d", __FUNCTION__, socket, writeLen);
                    return ERROR;
                }
                else
                {
                    totalLen += writeLen;
                }
            }
        }

    }
    return OK;
}

STATIC void tcpStrHEXDigestGet(char *address,long int length, char *digest)
{
    
    unsigned char md[MD5_DIGEST_LENGTH];
    int i,j;
        
    memset(md, 0, sizeof(md));
  
    Curl_md5_get(md, (unsigned char *)address, length); 
    i = 0;
    j = 0;
    while(i < MD5_DIGEST_LENGTH)
    {
        sprintf(digest+j, "%02x", md[i]);
        i += 1;
        j += 2;
    }
    *(digest+32) = '\0';
}

STATIC void tcpDigestAuthResponseGet(char *out, char *username, char *password, char *realm, char *nonce, char *method, char *url)
{
    char md5Pwd[MD5_DIGEST_LENGTH*2+4];
    char md5Url[MD5_DIGEST_LENGTH*+4];
    char md5Nonce[MD5_DIGEST_LENGTH*2+4];
    char md5Out[MD5_DIGEST_LENGTH*2+4];
    char tmp[512];
    long int length;

    /*md5(public_method:url)*/
    memset(tmp, 0, sizeof(tmp));
    sprintf(tmp, "%s:%s", method, url);
    length = strlen(tmp);
    memset(md5Url, 0, sizeof(md5Url));
    tcpStrHEXDigestGet(tmp, length, md5Url);

    /*md5(username:realm:password)*/
    memset(tmp, 0, sizeof(tmp));
    sprintf(tmp, "%s:%s:%s", username, realm, password);
    length = strlen(tmp);
    memset(md5Pwd, 0, sizeof(md5Pwd));
    tcpStrHEXDigestGet(tmp, length, md5Pwd);
    
    /*md5(md5(username:realm:password):nonce:md5(public_method:url));*/
    memset(tmp, 0, sizeof(tmp));
    length = sprintf(tmp, "%s:%s:%s", md5Pwd,nonce,md5Url);
    tcpStrHEXDigestGet(tmp, length, out);

}

STATIC status_t tcpBufferAuthInfoGet(char *buffer, char *username, char *realm, char *nonce, char *method, char *url, char *response)
{
    char *pointerAuth = NULL;
    char *start = NULL;
    char *end = NULL;

    if (!buffer)
    {
        return ERROR;
    }

    pointerAuth = strstr(buffer, "Authorization: Digest");
    if (pointerAuth)
    {
        if (method)
        {
            sscanf(buffer, " %31s ", method);
        }

        start = strstr(pointerAuth, "username=");
        if (start)
        {
            start += 10;
            end = strchr(start, '\"');
            if (end)
            {
                if (username)
                {
                    strncpy(username, start, end-start);
                }
            }
        }

        start = strstr(pointerAuth, "realm=");
        if (start)
        {
            start += 7;
            end = strchr(start, '\"');
            if (end)
            {
                if (realm)
                {
                    strncpy(realm, start, end-start);
                }
            }
        }

        start = strstr(pointerAuth, "nonce=");
        if (start)
        {
            start += 7;
            end = strchr(start, '\"');
            if (end)
            {
                if (nonce)
                {
                    strncpy(nonce, start, end-start);
                }
            }
        }

        start = strstr(pointerAuth, "uri=");
        if (start)
        {
            start += 5;
            end = strchr(start, '\"');
            if (end)
            {
                if (url)
                {
                    strncpy(url, start, end-start);
                }
            }
        }

        start = strstr(pointerAuth, "response=");
        if (start)
        {
            start += 10;
            end = strchr(start, '\"');
            if (end)
            {
                if (response)
                {
                    strncpy(response, start, end-start);
                }
            }
        }
    }
    else
    {
        return ERROR;
    }
    
    return OK;
}

void ipcClientBufferConvert(rtspServerContext_t *serverContext, rtspSessionInfo_t *sessionInfo)
{
    char *outBuf = sessionInfo->outBuffer;
    
    if (outBuf)
    {
        char *pointerContentLen = NULL;
        char strOldContentLen[40];
        char *pointerServerPort = NULL;
        char *pointerClientPort = NULL;
        char *pointerDestination = NULL;
        char *pKeyIndex = NULL;

        pointerContentLen = strstr(outBuf, "Content-Length: ");
        if (pointerContentLen)
        {
            char *end = NULL;            
            
            end = strstr(pointerContentLen, "\r\n"); 
            if (end)
            {
                memset(strOldContentLen, 0, sizeof(strOldContentLen));
                strncpy(strOldContentLen, pointerContentLen, (end-pointerContentLen));       
            }
        }

        pointerServerPort = strstr(outBuf, "server_port=");
        if (pointerServerPort)
        {
            char strPort[40];
            char strNewPort[40];

            memset(strPort, 0, sizeof(strPort));
            memset(strNewPort, 0, sizeof(strNewPort));
            sprintf(strPort,"server_port=%d-%d", sessionInfo->ipcRtpPort, (sessionInfo->ipcRtpPort+1));
            sprintf(strNewPort,"server_port=%d-%d", sessionInfo->sendtoClientUsingPort, (sessionInfo->sendtoClientUsingPort+1));

            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strPort, strNewPort);
        }

        pointerClientPort = strstr(outBuf, "client_port=");
        if (pointerClientPort)
        {
            char strPort[40];
            char strNewPort[40];

            memset(strPort, 0, sizeof(strPort));
            memset(strNewPort, 0, sizeof(strNewPort));
            sprintf(strPort,"client_port=%d-%d", sessionInfo->sendtoIpcUsingPort, (sessionInfo->sendtoIpcUsingPort+1));
            sprintf(strNewPort,"client_port=%d-%d", sessionInfo->clientRtpPort, (sessionInfo->clientRtpPort+1));

            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strPort, strNewPort);
        }

        pKeyIndex = strstr(outBuf,  serverContext->serverIp);
        if (pKeyIndex)
        {
            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->serverIp, sessionInfo->clientIp);
        }

        pKeyIndex = strstr(outBuf,  serverContext->exIpCameraIp);
        if (pKeyIndex)
        {
            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->exIpCameraIp, serverContext->serverIp); 
        }

        if (!sessionInfo->sameRtspUrl)
        {
            pKeyIndex = strstr(outBuf,  serverContext->exIpCameraMUrl);
            if (pKeyIndex)
            {
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->exIpCameraMUrl, serverContext->serverMUrl); 
            }
            pKeyIndex = strstr(outBuf,  serverContext->exIpCameraMBaseUrl);
            if (pKeyIndex)
            {
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->exIpCameraMBaseUrl, serverContext->serverMBaseUrl); 
            }
            pKeyIndex = strstr(outBuf,  serverContext->exIpCameraSUrl);
            if (pKeyIndex)
            {
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->exIpCameraSUrl, serverContext->serverSUrl); 
            }
            pKeyIndex = strstr(outBuf,  serverContext->exIpCameraSBaseUrl);
            if (pKeyIndex)
            {
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->exIpCameraSBaseUrl, serverContext->serverSBaseUrl); 
            }
        }

        pointerDestination = strstr(outBuf, "destination=");
        if (pointerDestination)
        {
            char strDest[40];
            char *end = NULL;
            char strNewDest[40];

            end = strchr(pointerDestination, ';');            
            if (end)
            {
                memset(strDest, 0, sizeof(strDest));
                strncpy(strDest, pointerDestination, (end-pointerDestination));
            }
            
            memset(strNewDest, 0, sizeof(strNewDest));
            sprintf(strNewDest,"destination=%s", sessionInfo->clientIp);

            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strDest, strNewDest);
        }

        if (pointerContentLen)
        {
            char *pointerNewContentLen = NULL;
            char *end = NULL;
            int32_t newLen;
            char strNewContentLen[40];

            pointerNewContentLen = strstr(outBuf, "Content-Length: ");
            if (pointerNewContentLen)
            {
                end = strstr(pointerNewContentLen, "\r\n\r\n");
                if (end)
                {
                    end += 4;
                    newLen = strlen(end);
                    memset(strNewContentLen, 0, sizeof(strNewContentLen));
                    sprintf(strNewContentLen, "Content-Length: %d", newLen);
                    uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strOldContentLen, strNewContentLen);
                }
            }
        }

        sessionInfo->outSize = strlen(outBuf);
    }
              
}

void ipcServerBufferConvert(rtspServerContext_t *serverContext, rtspSessionInfo_t *sessionInfo)
{
    char *outBuf = sessionInfo->exOutBuffer;
    
    if (outBuf)
    {
        char *pointerAuth = NULL;
        bool_t authCorrect = FALSE;
        char *pointerServerPort = NULL;
        char *pointerClientPort = NULL;
        char *pointerDestination = NULL;
        char *pKeyIndex = NULL;

        pointerAuth = strstr(outBuf, "Authorization: Digest");
        if (pointerAuth)
        {
            char newResponse[40];
            char username[USERNAME_LEN_MAX];
            char realm[200];
            char nonce[200];
            char method[40];
            char response[40];
            char url[URL_LEN_MAX]; 

            memset(username, 0, sizeof(username));
            memset(realm, 0, sizeof(realm));
            memset(nonce, 0, sizeof(nonce));
            memset(method, 0, sizeof(method));
            memset(response, 0, sizeof(response));
            memset(url, 0, sizeof(url));

            if (ERROR == tcpBufferAuthInfoGet(outBuf, username, realm, nonce, method, url, response))
            {
                authCorrect = FALSE;
            }
            else if (strcmp(username, serverContext->serverUser) != 0)
            {
                authCorrect = FALSE;
            }
            else
            {
                memset(newResponse, 0, sizeof(newResponse));
                tcpDigestAuthResponseGet(newResponse, username, serverContext->serverPwd, realm, nonce, method, url);
                if (strncmp(newResponse, response, 32) == 0)
                {                
                    authCorrect = TRUE;
                }
                else
                {
                    logInfo(rtspServerLogTag, "%s response different.", __FUNCTION__);
                    authCorrect = FALSE;
                }
            }
        }

        pointerServerPort = strstr(outBuf, "server_port=");
        if (pointerServerPort)
        {
            char strPort[40];
            char strNewPort[40];

            memset(strPort, 0, sizeof(strPort));
            memset(strNewPort, 0, sizeof(strNewPort));
            sprintf(strPort,"server_port=%d-%d", sessionInfo->sendtoClientUsingPort, (sessionInfo->sendtoClientUsingPort+1));
            sprintf(strNewPort,"server_port=%d-%d", sessionInfo->ipcRtpPort, (sessionInfo->ipcRtpPort+1));

            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strPort, strNewPort);
        }

        pointerClientPort = strstr(outBuf, "client_port=");
        if (pointerClientPort)
        {
            char strPort[40];
            char strNewPort[40];

            memset(strPort, 0, sizeof(strPort));
            memset(strNewPort, 0, sizeof(strNewPort));
            sprintf(strPort,"client_port=%d-%d", sessionInfo->clientRtpPort, (sessionInfo->clientRtpPort+1));
            sprintf(strNewPort,"client_port=%d-%d", sessionInfo->sendtoIpcUsingPort, (sessionInfo->sendtoIpcUsingPort+1));

            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strPort, strNewPort);
        }

        
        pKeyIndex = strstr(outBuf,  serverContext->serverIp);
        if (pKeyIndex)
        {
            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->serverIp, serverContext->exIpCameraIp);  
        }

        pKeyIndex = strstr(outBuf,  sessionInfo->clientIp);
        if (pKeyIndex)
        {
            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, sessionInfo->clientIp, serverContext->serverIp);
        }

        if (!sessionInfo->sameRtspUrl)
        {
            pKeyIndex = strstr(outBuf,  serverContext->serverMUrl);
            if (pKeyIndex)
            {
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->serverMUrl, serverContext->exIpCameraMUrl); 
            }
            pKeyIndex = strstr(outBuf,  serverContext->serverMBaseUrl);
            if (pKeyIndex)
            {
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->serverMBaseUrl, serverContext->exIpCameraMBaseUrl); 
            }
            pKeyIndex = strstr(outBuf,  serverContext->serverSUrl);
            if (pKeyIndex)
            {
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->serverSUrl, serverContext->exIpCameraSUrl); 
            }
            pKeyIndex = strstr(outBuf,  serverContext->serverSBaseUrl);
            if (pKeyIndex)
            {
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->serverSBaseUrl, serverContext->exIpCameraSBaseUrl); 
            }
        }

        pointerDestination = strstr(outBuf, "destination=");
        if (pointerDestination)
        {
            char strDest[40];
            char *end = NULL;
            char strNewDest[40];

            end = strchr(pointerDestination, ';');            
            if (end)
            {
                memset(strDest, 0, sizeof(strDest));
                strncpy(strDest, pointerDestination, (end-pointerDestination));
            }
            
            memset(strNewDest, 0, sizeof(strNewDest));
            sprintf(strNewDest,"destination=%s", serverContext->serverIp);

            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strDest, strNewDest);
        }

        if (pointerAuth && TRUE==authCorrect)
        {
            char newResponse[40];
            char username[USERNAME_LEN_MAX];
            char realm[200];
            char nonce[200];
            char method[40];
            char response[40];
            char url[URL_LEN_MAX]; 

            memset(username, 0, sizeof(username));
            memset(realm, 0, sizeof(realm));
            memset(nonce, 0, sizeof(nonce));
            memset(method, 0, sizeof(method));
            memset(response, 0, sizeof(response));
            memset(url, 0, sizeof(url));

            tcpBufferAuthInfoGet(outBuf, username, realm, nonce, method, url, response);
            memset(newResponse, 0, sizeof(newResponse));
            tcpDigestAuthResponseGet(newResponse, username, serverContext->serverPwd, realm, nonce, method, url);
            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, response, newResponse);
        }

        sessionInfo->exOutSize = strlen(outBuf);
    }
              
}

void tcpBufferReplace(rtspServerContext_t *serverContext, rtspSessionInfo_t *sessionInfo)
{
    char *outBuf = NULL;
    int32_t *outSize;
    bool_t writeToClient = FALSE;
    bool_t sizeChanged = FALSE;
    
    if (sessionInfo->exOutSize > 0)
    {
        outBuf = sessionInfo->exOutBuffer;
        outSize = &(sessionInfo->exOutSize);
        writeToClient = FALSE;
    }
    else if (sessionInfo->outSize > 0)
    {
        outBuf = sessionInfo->outBuffer;
        outSize = &(sessionInfo->outSize);
        writeToClient = TRUE;
    }

    /*write to client*/
    if (outBuf)
    {
        char *pointerAuth = NULL;
        bool_t authCorrect = FALSE;
        char *pointerContentLen = NULL;
        char strOldContentLen[40];
        char *pointerServerPort = NULL;
        char *pointerClientPort = NULL;
        char *pointerDestination = NULL;

        pointerContentLen = strstr(outBuf, "Content-Length: ");
        if (pointerContentLen)
        {
            char *end = NULL;            
            
            end = strstr(pointerContentLen, "\r\n"); 
            if (end)
            {
                memset(strOldContentLen, 0, sizeof(strOldContentLen));
                strncpy(strOldContentLen, pointerContentLen, (end-pointerContentLen));       
            }
        }

        pointerAuth = strstr(outBuf, "Authorization: Digest");
        if (pointerAuth)
        {
            char newResponse[40];
            char username[USERNAME_LEN_MAX];
            char realm[200];
            char nonce[200];
            char method[40];
            char response[40];
            char url[URL_LEN_MAX]; 

            memset(username, 0, sizeof(username));
            memset(realm, 0, sizeof(realm));
            memset(nonce, 0, sizeof(nonce));
            memset(method, 0, sizeof(method));
            memset(response, 0, sizeof(response));
            memset(url, 0, sizeof(url));

            sizeChanged = TRUE;
            if (ERROR == tcpBufferAuthInfoGet(outBuf, username, realm, nonce, method, url, response))
            {
                authCorrect = FALSE;
            }
            else if (strcmp(username, serverContext->serverUser) != 0)
            {
                authCorrect = FALSE;
            }
            else
            {
                memset(newResponse, 0, sizeof(newResponse));
                tcpDigestAuthResponseGet(newResponse, username, serverContext->serverPwd, realm, nonce, method, url);
                if (strncmp(newResponse, response, 32) == 0)
                {                
                    authCorrect = TRUE;
                }
                else
                {
                    logInfo(rtspServerLogTag, "%s response different.", __FUNCTION__);
                    authCorrect = FALSE;
                }
            }
        }

        pointerServerPort = strstr(outBuf, "server_port=");
        if (pointerServerPort)
        {
            char strPort[40];
            char strNewPort[40];

            memset(strPort, 0, sizeof(strPort));
            memset(strNewPort, 0, sizeof(strNewPort));
            if (writeToClient)
            {
                sprintf(strPort,"server_port=%d-%d", sessionInfo->ipcRtpPort, (sessionInfo->ipcRtpPort+1));
                sprintf(strNewPort,"server_port=%d-%d", sessionInfo->sendtoClientUsingPort, (sessionInfo->sendtoClientUsingPort+1));
            }
            else
            {
                sprintf(strPort,"server_port=%d-%d", sessionInfo->sendtoClientUsingPort, (sessionInfo->sendtoClientUsingPort+1));
                sprintf(strNewPort,"server_port=%d-%d", sessionInfo->ipcRtpPort, (sessionInfo->ipcRtpPort+1));
            }

            sizeChanged = TRUE;
            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strPort, strNewPort);
        }

        pointerClientPort = strstr(outBuf, "client_port=");
        if (pointerClientPort)
        {
            char strPort[40];
            char strNewPort[40];

            memset(strPort, 0, sizeof(strPort));
            memset(strNewPort, 0, sizeof(strNewPort));
            if (writeToClient)
            {
                sprintf(strPort,"client_port=%d-%d", sessionInfo->sendtoIpcUsingPort, (sessionInfo->sendtoIpcUsingPort+1));
                sprintf(strNewPort,"client_port=%d-%d", sessionInfo->clientRtpPort, (sessionInfo->clientRtpPort+1));
            }
            else
            {
                sprintf(strPort,"client_port=%d-%d", sessionInfo->clientRtpPort, (sessionInfo->clientRtpPort+1));
                sprintf(strNewPort,"client_port=%d-%d", sessionInfo->sendtoIpcUsingPort, (sessionInfo->sendtoIpcUsingPort+1));
            }

            sizeChanged = TRUE;
            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strPort, strNewPort);
        }

        if (writeToClient)
        {
            char *pKeyIndex = NULL;
            
            pKeyIndex = strstr(outBuf,  serverContext->serverIp);
            if (pKeyIndex)
            {
                sizeChanged = TRUE;
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->serverIp, sessionInfo->clientIp);
            }

            pKeyIndex = strstr(outBuf,  serverContext->exIpCameraIp);
            if (pKeyIndex)
            {
                sizeChanged = TRUE;
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->exIpCameraIp, serverContext->serverIp); 
            }
        }
        else
        {
            char *pKeyIndex = NULL;
            
            pKeyIndex = strstr(outBuf,  serverContext->serverIp);
            if (pKeyIndex)
            {
                sizeChanged = TRUE;
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, serverContext->serverIp, serverContext->exIpCameraIp);  
            }

            pKeyIndex = strstr(outBuf,  serverContext->exIpCameraIp);
            if (pKeyIndex)
            {
                sizeChanged = TRUE;
                uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, sessionInfo->clientIp, serverContext->serverIp);
            }
        }

        pointerDestination = strstr(outBuf, "destination=");
        if (pointerDestination)
        {
            char strDest[40];
            char *end = NULL;
            char strNewDest[40];

            end = strchr(pointerDestination, ';');            
            if (end)
            {
                memset(strDest, 0, sizeof(strDest));
                strncpy(strDest, pointerDestination, (end-pointerDestination));
            }
            
            memset(strNewDest, 0, sizeof(strNewDest));
            if (writeToClient)
            {
                sprintf(strNewDest,"destination=%s", sessionInfo->clientIp);
            }
            else
            {
                sprintf(strNewDest,"destination=%s", serverContext->serverIp);
            }

            sizeChanged = TRUE;
            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strDest, strNewDest);
        }

        if (pointerAuth && TRUE==authCorrect)
        {
            char newResponse[40];
            char username[USERNAME_LEN_MAX];
            char realm[200];
            char nonce[200];
            char method[40];
            char response[40];
            char url[URL_LEN_MAX]; 

            memset(username, 0, sizeof(username));
            memset(realm, 0, sizeof(realm));
            memset(nonce, 0, sizeof(nonce));
            memset(method, 0, sizeof(method));
            memset(response, 0, sizeof(response));
            memset(url, 0, sizeof(url));

            sizeChanged = TRUE;
            tcpBufferAuthInfoGet(outBuf, username, realm, nonce, method, url, response);
            memset(newResponse, 0, sizeof(newResponse));
            tcpDigestAuthResponseGet(newResponse, username, serverContext->serverPwd, realm, nonce, method, url);
            uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, response, newResponse);
        }


        if (pointerContentLen)
        {
            char *pointerNewContentLen = NULL;
            char *end = NULL;
            int32_t newLen;
            char strNewContentLen[40];

            pointerNewContentLen = strstr(outBuf, "Content-Length: ");
            if (pointerNewContentLen)
            {
                end = strstr(pointerNewContentLen, "\r\n\r\n");
                if (end)
                {
                    end += 4;
                    newLen = strlen(end);
                    memset(strNewContentLen, 0, sizeof(strNewContentLen));
                    sprintf(strNewContentLen, "Content-Length: %d", newLen);
                    uStrReplaceKey(outBuf, RTSP_BUFFERSIZE, strOldContentLen, strNewContentLen);
                    sizeChanged = TRUE;
                }
            }
        }

        if (TRUE == sizeChanged)
        {
            *outSize = strlen(outBuf);
        }
    }
              
}

uint16_t tcpGetAvailablePort(void)
{
    struct sockaddr_in sin;
    int32_t sock = -1;
    int32_t ret = 0;
    int32_t opt = 1;
    uint16_t port = 0;

    memset (&sin, 0, sizeof (sin));
    sin.sin_family = AF_INET;
    sin.sin_addr.s_addr = htonl(INADDR_ANY);

    sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock == -1)
    {
        return 0;
    }

    
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, (char *)&opt, sizeof(opt));
    while(1)
    {
        port = 10000+rand()%1000;
        sin.sin_port = htons (port);
        ret = bind (sock, (struct sockaddr *)&sin, sizeof(sin));
        if (ret == 0)
        {
            break;
        }
    }
    
    close(sock);
    
    return port;

}

