#include "ipcInternal.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <fcntl.h>
#include "logApi.h"
#include "vSotBaseDefs.h"

static char *ipcReqLogTag = "ipc.req";

static int  gAssSocket = 0;
static int  gIPSSendSocket = 0;
static int  gIPSRecvSocket = 0;    

static struct sockaddr_in gAssSockAddr;
static struct sockaddr_in gIPSSendSockAddr;
static struct sockaddr_in gIPSRecvSockAddr;

void ipcSearchSocketClose()
{
    if (gIPSSendSocket)
    {
        close(gIPSSendSocket);
        gIPSSendSocket = 0;
    }
    if (gIPSRecvSocket)
    {
        close(gIPSRecvSocket);
        gIPSRecvSocket = 0;
    }
}

eSockState ipcReqSocketInit(char * ip, int port)
{        
    int addr_len;
    int ret = -1;
    char * tmpIp = ASSISTANT_CHANNEL_IP;
    int tmpPort = ASSISTANT_CHANNEL_PORT;
    
    addr_len = sizeof(struct sockaddr_in);
    if(gAssSocket) {
        close(gAssSocket);
        gAssSocket = 0;
    }
    if((gAssSocket = socket(AF_INET,SOCK_STREAM,0)) == -1)
    { 
        logInfo(ipcReqLogTag, "%s :%d Socket create error",__FUNCTION__,__LINE__);
        return SOCK_ERROR; 
    } 
    fcntl(gAssSocket, F_SETFL, O_NONBLOCK);
    memset(&gAssSockAddr,0,addr_len); 	    
    if(ip) tmpIp = ip;
    
    gAssSockAddr.sin_family = AF_INET; 	
    gAssSockAddr.sin_addr.s_addr = inet_addr(tmpIp); 	
    if(port) tmpPort = port;
    gAssSockAddr.sin_port = htons(tmpPort);
    connect(gAssSocket, (struct sockaddr*)&gAssSockAddr, addr_len);
    return SOCK_OK;
}

eSockState ipcReqSocketClose()
{
    if(gAssSocket) {
        close(gAssSocket);
        gAssSocket = 0;
    }
    return SOCK_OK;
}

eSockState ipcIPSSendSockInit(char *srcIp, char * dstIp, int port)
{        
    int addr_len = sizeof(struct sockaddr_in);    
    int flag = 1;
    static struct sockaddr_in sendSockAddr;
    
    if(gIPSSendSocket) {
        close(gIPSSendSocket);
        gIPSSendSocket = 0;
    }
    if((gIPSSendSocket = socket(AF_INET,SOCK_DGRAM,0)) == -1)
    { 
        logInfo(ipcReqLogTag, "%s :%d Socket create error",__FUNCTION__,__LINE__);
        gIPSSendSocket = 0;
        return SOCK_ERROR; 
    } 	

    memset(&sendSockAddr,0,addr_len);
    sendSockAddr.sin_family = AF_INET;
    sendSockAddr.sin_addr.s_addr = inet_addr(srcIp);
    sendSockAddr.sin_port = htons(port-1);
    setsockopt(gIPSSendSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&flag, sizeof(int));
    if(bind(gIPSSendSocket,(struct sockaddr *)(&sendSockAddr),addr_len) == -1){
        logInfo(ipcReqLogTag, "%s :%d Bind error",__FUNCTION__,__LINE__);
        return SOCK_ERROR;
    }  
        
    setsockopt(gIPSSendSocket, SOL_SOCKET, SO_BROADCAST, (const char*)&flag, sizeof(int));
    memset(&gIPSSendSockAddr,0,addr_len);
    gIPSSendSockAddr.sin_family = AF_INET;
    gIPSSendSockAddr.sin_addr.s_addr = inet_addr(dstIp);
    gIPSSendSockAddr.sin_port = htons(port);

    return SOCK_OK;
}

eSockState ipcIPSRecvSockInit(int port)
{
    int addr_len = sizeof(struct sockaddr_in);
    int flag = 1;
    
    if(gIPSRecvSocket) {
		close(gIPSRecvSocket);
		gIPSRecvSocket = 0;
    }
    if((gIPSRecvSocket = socket(AF_INET,SOCK_DGRAM,0)) == -1)
    {       
        logInfo(ipcReqLogTag, "%s :%d Socket create error",__FUNCTION__,__LINE__);
        gIPSRecvSocket = 0;
        return SOCK_ERROR; 
    }
    memset(&gIPSRecvSockAddr,0,addr_len);

    gIPSRecvSockAddr.sin_family = AF_INET;
    gIPSRecvSockAddr.sin_addr.s_addr = htonl(INADDR_ANY);   
    gIPSRecvSockAddr.sin_port = htons(port);
    setsockopt(gIPSRecvSocket, SOL_SOCKET, SO_REUSEADDR, (const char*)&flag, sizeof(int));
    if(bind(gIPSRecvSocket,(struct sockaddr *)(&gIPSRecvSockAddr),addr_len) == -1){
        logInfo(ipcReqLogTag, "%s :%d Bind error",__FUNCTION__,__LINE__);
        return SOCK_ERROR;
    }  

    return SOCK_OK;
}


eSockState SocketCanRead(int socket,int msTimeout)
{
	fd_set fdReadSocks;
	fd_set fdWriteSocks;
	fd_set fdErrorSocks;  
	int recvcount = 0;
	struct timeval timeout;
		
	timeout.tv_sec = 0;
	timeout.tv_usec = 1000*msTimeout;
	FD_ZERO(&fdErrorSocks);
	FD_ZERO(&fdReadSocks);
	FD_SET(socket,&fdReadSocks);
	FD_SET(socket,&fdErrorSocks);
	recvcount = select(socket+1,&fdReadSocks,NULL,&fdErrorSocks,&timeout);
	if(recvcount){
		if(FD_ISSET(socket,&fdReadSocks)) 
		    return SOCK_OK;	
		else 
		    return SOCK_ERROR; 
	}
	else if(recvcount < 0)
	    return SOCK_ERROR;
	
	return SOCK_TIMEOUT;
}

eSockState SocketCanWrite(int socket, int msTimeout)
{
	fd_set fdReadSocks;
	fd_set fdWriteSocks;
	fd_set fdErrorSocks; 
	int recvcount = 0;
	struct timeval timeout;
	
	timeout.tv_sec = 0;
	timeout.tv_usec = 1000*msTimeout;
	FD_ZERO(&fdErrorSocks);
	FD_ZERO(&fdWriteSocks);
	FD_ZERO(&fdReadSocks);
	FD_SET(socket,&fdWriteSocks);
	FD_SET(socket,&fdErrorSocks);
	recvcount = select(socket+1,NULL,&fdWriteSocks,&fdErrorSocks,&timeout);
	
	if(recvcount){
		if(FD_ISSET(socket,&fdWriteSocks))
            return SOCK_OK; 
        else 
            return SOCK_ERROR; 
    }   
    else if(recvcount < 0)
        return SOCK_ERROR;
    
    return SOCK_TIMEOUT;
}

eSockState WaitForSock(eSockType type, int socket, int msTimeout)
{
    eSockState sockState = SOCK_TIMEOUT;   
    
	while(msTimeout > 0 || msTimeout == -1)
	{		
		if(type == SOCK_WRITE)
			sockState = SocketCanWrite(socket,300);
		else
			sockState = SocketCanRead(socket,300);
		
		if(sockState != SOCK_TIMEOUT)	return sockState;
		
        msTaskDelay(10);
		msTimeout -= 10;
	}
	
	return sockState;
}

int send_msg(int fd, tMsg *reqMsg,int msTimeout)
{
    tMsg msg = *reqMsg;
	int sockState,retVal;
	int offset=0;
	int dataLen;
    char *tmpBuff;
    
    dataLen = msg.msgHead.dataLen;
	tmpBuff = (char*)malloc(sizeof(tMsgHead) + dataLen);
    if (NULL == tmpBuff)
    {
        vSotDebug(ipcReqLogTag, "malloc error.");
        return 0;
    }
    
    memcpy(tmpBuff, (char*)(&(msg.msgHead)), sizeof(tMsgHead));
    memcpy(tmpBuff + sizeof(tMsgHead), msg.data, dataLen);
	
	dataLen += sizeof(tMsgHead);
    while(dataLen > 0)
	{
		sockState = WaitForSock(SOCK_WRITE,fd,msTimeout);
		if(sockState <= SOCK_TIMEOUT)
		{
			free(tmpBuff);
			return sockState;
		}
		retVal = send(fd, tmpBuff + offset, dataLen, 0);
		if(retVal <= 0)
		{
			logInfo(ipcReqLogTag, "%s :%d send data error, retVal=%d",__FUNCTION__,__LINE__, retVal);
            free(tmpBuff);
			return SOCK_ERROR;
		}
		dataLen -= retVal;
		offset += retVal;
		if(dataLen > 0) msTaskDelay(100);
	}
    free(tmpBuff);
	return offset;
}

int recv_msg(int fd, tMsg **resMsg,int msTimeout)
{
	int sockState;
	int retVal;
	int len;
	int offset=0;
	char * tmpBuf = NULL;
    tMsg *msg;
    
    *resMsg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == *resMsg)
    {
        vSotDebug(ipcReqLogTag, "malloc error.");
        return 0;
    }
    
	memset(*resMsg, 0, sizeof(tMsg));
    msg = *resMsg;
    
	while(1)
	{
		sockState = WaitForSock(SOCK_READ,fd,msTimeout);
		if(sockState <= SOCK_TIMEOUT)
		{
			return sockState;
		}
		retVal = recv(fd,&(msg->msgHead),sizeof(tMsgHead),0);
		if(retVal <= 0)
		{
			logInfo(ipcReqLogTag, "%s :%d recv flag failed, retVal=%d",__FUNCTION__,__LINE__, retVal);
			return SOCK_ERROR;
		}
		if((msg->msgHead.flg) == 0xff)
		{
			break;
		}
	}
	
	len = msg->msgHead.dataLen;
	if(len <= 0)
	{
		logInfo(ipcReqLogTag, "%s :%d recv bad len=%d",__FUNCTION__,__LINE__, len);
		return SOCK_DERROR;
	}
	else if(len > MAX_DATA_LENGTH)
	{
		logInfo(ipcReqLogTag, "%s :%d recv bad len=%d",__FUNCTION__,__LINE__, len);
		return SOCK_DERROR;
	}  
    
    tmpBuf = (char*)malloc(len +20);
	if(tmpBuf == NULL) return -1;
    memset(tmpBuf,0,len +20);
	while(len > 0)
	{
		sockState = WaitForSock(SOCK_READ,fd,msTimeout);
		if(sockState <= SOCK_TIMEOUT)
		{
			free(tmpBuf);
			return sockState;
		}
		retVal = recv(fd,tmpBuf + offset,len,0);
		if(retVal <= 0)
		{
			logInfo(ipcReqLogTag, "%s :%d recv data error, ret=%d",__FUNCTION__,__LINE__, retVal);
			free(tmpBuf);
			return SOCK_ERROR;
		}
		else
		{
			offset += retVal;
			len -= retVal;
		}
	}
	msg->data = tmpBuf;
	return offset+sizeof(tMsgHead);	
}

int ipcIPSSendMsg(int fd, struct sockaddr *addr, tMsg *reqMsg)
{
    int ret = -1;
    tMsg msg = *reqMsg;
    char *tmpBuff;
    int dataLen;
    
    dataLen = msg.msgHead.dataLen;
    tmpBuff = (char*)malloc(sizeof(tMsgHead) + dataLen);
    if (tmpBuff)
    {
        memcpy(tmpBuff, (char*)(&(msg.msgHead)), sizeof(tMsgHead));
        memcpy(tmpBuff + sizeof(tMsgHead), msg.data, dataLen);
        ret = udpEntireBroadcastSend(fd, addr, tmpBuff, sizeof(tMsgHead) + dataLen);
        free(tmpBuff);
        tmpBuff = NULL;
    }
    else
    {
        vSotDebug(ipcReqLogTag, "malloc error.");
    }
    
    return ret;
}

int ipcIPSReceiveMsg(int fd, tMsg **resMsg)
{
    struct sockaddr_in anyServerAddr;
    int addrLen = sizeof(struct sockaddr_in);
	int sockState;
	int retVal;
	int len;
	char * tmpBuf = NULL;
    tMsg *msg;
    char buffer[MAX_IPS_RES_LEN] = {0};
    
    *resMsg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == *resMsg)
    {
        vSotDebug(ipcReqLogTag, "malloc error.");
        return 0;
    }
     
	memset(*resMsg, 0, sizeof(tMsg));
    msg = *resMsg;

    while (1)
    {
    	sockState = WaitForSock(SOCK_READ,fd,50);
        if(sockState <= SOCK_TIMEOUT)
        {
    	    return sockState;
        }
        memset(&anyServerAddr, 0, addrLen);
        retVal = recvfrom(fd,buffer,MAX_IPS_RES_LEN,MSG_DONTWAIT,(struct sockaddr *)&anyServerAddr, &addrLen);
        if(retVal <= 0)
        {
    	    logInfo(ipcReqLogTag, "%s :%d recv head failed, retVal=%d",__FUNCTION__,__LINE__, retVal);
    	    return SOCK_ERROR;
        }
        else
        {
            if (anyServerAddr.sin_addr.s_addr==nmGetActiveNonVirtualIp(NULL) || anyServerAddr.sin_addr.s_addr==ipcLanGet(NULL))
            {
                continue;
            }
            
            break;
        }
    }   
    memcpy(msg, buffer, sizeof(tMsgHead));
	len = msg->msgHead.dataLen;
	if(len <= 0)
	{
		logInfo(ipcReqLogTag, "%s :%d recv bad len=%d",__FUNCTION__,__LINE__, len);
		return SOCK_DERROR;
	}
	else if(len > MAX_IPS_RES_LEN)
	{
		logInfo(ipcReqLogTag, "%s :%d recv bad len=%d",__FUNCTION__,__LINE__, len);
		return SOCK_DERROR;
	}  
    
    tmpBuf = (char*)malloc(len +1);
	if(tmpBuf == NULL) 
	{
        logInfo(ipcReqLogTag, "%s :%d malloc error",__FUNCTION__,__LINE__);
        return -1;
	}
    memset(tmpBuf,0,len+1);
	memcpy(tmpBuf, buffer+sizeof(tMsgHead), len);
	msg->data = tmpBuf;
    
	return (len+sizeof(tMsgHead));	
}

int ipcIPSSend(int fd, struct sockaddr *addr, char *data, int len)
{
    int ret = -1;
    ret = udpEntireBroadcastSend(fd,addr,data, len);    

    return ret;
}

int ipcMsgRequestHdler(tMsg *reqMsg, tMsg **resMsg, int msTimeout)
{
    int ret = -1;
    ret = send_msg(gAssSocket, reqMsg, msTimeout);
    if(ret <= 0) 
        return CA_ERROR;
    ret = recv_msg(gAssSocket, resMsg, msTimeout);
    return ret;
}
int ipcMsgIPSearchHdler(tMsg *reqMsg, tMsg **resMsg)
{
    int ret = -1;
    ret = ipcIPSSendMsg(gIPSSendSocket,(struct sockaddr *)&gIPSSendSockAddr,reqMsg);
    if(ret <= 0) {
        logInfo(ipcReqLogTag, "%s :%d send error",__FUNCTION__,__LINE__);
        return CA_ERROR;
    }
    ret = ipcIPSReceiveMsg(gIPSRecvSocket,resMsg);
    return ret;
}

int send_msg_fanvil(int fd, char *reqMsg, int msgSize, int msTimeout)
{
	int sockState,retVal;
	int offset=0;

    while(offset < msgSize)
    {
		sockState = WaitForSock(SOCK_WRITE,fd,msTimeout);
		if(sockState <= SOCK_TIMEOUT)
		{
			return sockState;
		}
		retVal = send(fd, reqMsg+offset, msgSize-offset, 0);
		if(retVal <= 0)
		{
			logInfo(ipcReqLogTag, "%s :%d send data error, retVal=%d",__FUNCTION__,__LINE__, retVal);
			return SOCK_ERROR;
		}
		offset += retVal;
		if(offset < msgSize) 
		{
            msTaskDelay(100);
		}
    }

	return offset;
}

int recv_msg_fanvil(int fd, char **resMsg,int msTimeout)
{
	int sockState;
	int retVal;
    int offset=0;
    
    *resMsg = uMalloc(MSG_MAX_LENGTH);
    if (NULL == *resMsg)
    {
        vSotDebug(ipcReqLogTag, "*resMsg uMalloc error \n");
        return offset;
    }

    while(offset < MSG_MAX_LENGTH)
    {
        sockState = WaitForSock(SOCK_READ,fd,msTimeout);
        if(sockState <= SOCK_TIMEOUT)
        {
            return sockState;
        }
        retVal = recv(fd,*resMsg,MSG_MAX_LENGTH-offset,0);
        if(retVal < 0)
        {
    	    logInfo(ipcReqLogTag, "%s :%d recv data error, ret=%d",__FUNCTION__,__LINE__, retVal);
    	    return SOCK_ERROR;
        }
        else if (retVal==0)
        {
            break;
        }
        else
        {
            offset += retVal;
        }
    }
    return offset;
    	
}


int ipcMsgRequestHdler_Fanvil(char *reqMsg, int msgSize, char **resMsg, int msTimeout)
{
    int ret = -1;
    ret = send_msg_fanvil(gAssSocket, reqMsg, msgSize, msTimeout);
    if(ret <= 0) 
    {
        printf("ipc request send msg error");
        return CA_ERROR;
    }
    ret = recv_msg_fanvil(gAssSocket, resMsg, msTimeout);
    return ret;
}

