#ifndef __IPC_HANDLER_H__
#define __IPC_HANDLER_H__

#define MSG_HEADER_FLAG_LEN         4
#define MEDIA_ENDING_FLAG           0
#define MEDIA_ENDING_FLAG_LEN       4

#define MSG_HEADER_TYPE_LEN     50
#define MAX_DATA_LENGTH         (15*1024*1024)
#define MAX_IPS_RES_LEN         5000


eSockState ipcReqSocketInit(char * ip, int port);
eSockState ipcIPSSendSockInit(char *srcIp, char * dstIp, int port);
eSockState ipcIPSRecvSockInit(int port);
eSockState SocketCanRead(int socket,int msTimeout);
eSockState SocketCanWrite(int socket, int msTimeout);
eSockState WaitForSock(eSockType type, int socket, int msTimeout);
int ipcIPSSend(int fd, struct sockaddr *addr, char *data, int len);

#endif


