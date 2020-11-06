#ifndef __IPC_PLATFORM_H__
#define __IPC_PLATFORM_H__

#define MISECS_PER_TICK     10

#define ASSISTANT_CHANNEL_IP        "123.135.147.254"
#define ASSISTANT_CHANNEL_PORT      8091
#define ASSISTANT_CHANNEL_PORT_XM   34567
#define IPC_SEARCH_ADDR             "255.255.255.255"
#define IPC_SEARCH_REQ_PORT         3001
#define IPC_SEARCH_RES_PORT         3005
#define IPC_SEARCH_REQ_PORT_XM      34569
#define IPC_SEARCH_RES_PORT_XM      34569
#define IPC_SEARCH_REQ_PORT_FANVIL  45679
#define IPC_SEARCH_RES_PORT_FANVIL  45679

void msTaskDelay(int time);
int udpEntireBroadcastSend(int socket, struct sockaddr * sockAddr,char * pData, int len);
#endif

