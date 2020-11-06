#ifndef __IPC_MSG_CENTER_H__
#define __IPC_MSG_CENTER_H__

#include "ipcMsgHandler_XM.h"
#include "ipcMsgHandler_Fanvil.h"


typedef enum {    
    SOCK_DERROR = -3,     //send data failed
    SOCK_ERROR,           //socket error,need reconnect
    SOCK_TIMEOUT,         //timeout
    SOCK_OK               //some socket can write and read 
}eSockState;

typedef enum {
    SOCK_READ = 0,
    SOCK_WRITE,  
    SOCK_TYPE_INVALID
}eSockType;

typedef enum{
	CA_ERROR = -1,
	CA_OK,
}eIpcRetCode;

typedef unsigned long   DWORD;
typedef int             SOCKET;

eUsrRetCode ipcUsrAssChanInitHdler(void *paramIn_);
eUsrRetCode ipcUsrSearChanInitHdler(void *paramIn_);

#endif

