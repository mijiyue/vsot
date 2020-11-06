#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "ipcPlatform.h"
#include "ipcConfig.h"


/*****************************************************************************
*  FUNCTION:   msTaskDelay
*  PURPOSE:    task delay. 
*  PARAMETERS: Num of delay time(in milliseconds).         
*  RETURNS:    None
*****************************************************************************/
void msTaskDelay(int time)
{
    usleep(time*1000);
}

int udpEntireBroadcastSend(int socket, struct sockaddr * sockAddr,char * pData, int len)
{
    int ret = -1;
    int dPort;
    int addrLen;
    struct sockaddr_in addr;

    addrLen = sizeof(addr);
    if(!pData || len <= 0) return -1;
    
    ret = sendto (socket, pData, len, 0,  (struct sockaddr*) sockAddr, addrLen);
    
    return ret;
}


