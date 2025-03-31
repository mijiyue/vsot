#include "rtspServerApi.h"
#include "logApi.h"
#include "uMem.h"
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
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>



#define MD5_DIGEST_LENGTH   16
int udpOpen(uint16_t port, struct sockaddr *s_addr, int16_t *fd)
{
    struct sockaddr_in s = {0};
    int on = 1;//,v=1;
    struct in_addr addr = {0};
    char ip[32] = {0};

    if (!*fd)
    {
        if ((*fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
        {
            return ERROR;
        }
        // set to non-blocking
        if (ioctl(*fd, FIONBIO, &on) < 0) 
        {
            close(*fd);
            return ERROR;
        }
    }


    addr.s_addr = nmGetActiveIp(NULL);
    inet_ntop(AF_INET, &addr, ip, sizeof(ip));

    s.sin_family = AF_INET;
    s.sin_addr.s_addr = inet_addr(ip);
    s.sin_port = htons(port);
    if (bind(*fd, (struct sockaddr *) &s, sizeof(s)))
    {
        close(*fd);
        return ERROR;
    }
    *s_addr = *((struct sockaddr *) &s);

    return OK;
}

int udpConnect(unsigned short to_port, struct sockaddr *s_addr, int addr, int16_t *fd)
{
    struct sockaddr_in s;
    int on = 1;//,v=1;
    if (!*fd)
    {
        if ((*fd = socket(AF_INET, SOCK_DGRAM, 0)) < 0)
        {
            return ERROR;
        }
        // set to non-blocking
        if (ioctl(*fd, FIONBIO, &on) < 0)
        {
            close(*fd);
            return ERROR;
        }
    }
    s.sin_family = AF_INET;
    s.sin_addr.s_addr = addr;
    s.sin_port = htons(to_port);
    if (connect(*fd, (struct sockaddr *) &s, sizeof(s)) < 0)
    {
        close(*fd);
        return ERROR;
    }
    
    *s_addr = *((struct sockaddr *) &s);

    return OK;
}

int udpClose(int16_t fd)
{
    return close(fd);
}

STATIC const char *rtspServerLogTag = "vcore.rtsp.Server";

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

    if (listen(socketFd, 20) < 0) 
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
            #ifdef __VXWORKS_OS__
            (*remoteAddr) = inet_ntoa(remote.sin_addr);
            logDebug(rtspServerLogTag, "%s remote ip=%s.", __FUNCTION__, *remoteAddr);
            #else
            (*remoteAddr) = uMalloc(20);
            sprintf((*remoteAddr), "%s", inet_ntoa(remote.sin_addr));
            logDebug(rtspServerLogTag, "%s remote ip=%s.", __FUNCTION__, *remoteAddr);
            #endif
        }
        
        logDebug(rtspServerLogTag, "%s newSocket=%d.", __FUNCTION__, newSocket);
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
    logInfo(rtspServerLogTag, "%s Success socket=%d.", __FUNCTION__, socketFd);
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
    t.tv_usec=100000;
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
                logError(rtspServerLogTag, "%s read socket %d failed. size=%d errno:%d", __FUNCTION__, socket, readSize, errno);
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
        t.tv_usec=100000;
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
                    logInfo(rtspServerLogTag, "%s write socket %d failed. size=%d", __FUNCTION__, socket, writeLen);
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


void tcpDigestAuthResponseGet(char *out, char *username, char *password, char *realm, char *nonce, char *method, char *url)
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

status_t tcpBufferAuthInfoGet(char *buffer, char *username, char *realm, char *nonce, char *method, char *url, char *response)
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

