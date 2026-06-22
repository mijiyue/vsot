#include "serialApi.h"
#include "serialUtils.h"
#include "vSotBaseDefs.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>


STATIC char *imSerialUtilsLogName = "vsot.serial.utils";

STATIC serialRegiseter_t gSerialSetFuncPtr;

imSerialSendMode_e imSerialUrlParse(imSerialSendInfo_t * info, char *url)
{
    char* startStr = NULL;
    char* ipStart = NULL;
    char* ipEnd = NULL;
    char* portStart = NULL;
    char* portEnd = NULL;
    char port[10] = {0};
    imSerialSendMode_e mode = IM_SERIAL_SEND_BY_INVALID;

    if (0 == strncmp(IM_SERIAL_MODE_HTTP, url, strlen(IM_SERIAL_MODE_HTTP)))
    {
        mode = IM_SERIAL_SEND_BY_HTTP;
    }
    else if (0 == strncmp(IM_SERIAL_MODE_TCP, url, strlen(IM_SERIAL_MODE_TCP)))
    {   
        mode = IM_SERIAL_SEND_BY_TCP;
        startStr = IM_SERIAL_MODE_TCP;
    }
    else if (0 == strncmp(IM_SERIAL_MODE_UDP, url, strlen(IM_SERIAL_MODE_UDP)))
    {
        mode = IM_SERIAL_SEND_BY_UDP;
        startStr = IM_SERIAL_MODE_UDP;
    }

    if (startStr)
    {
        /*解析ip地址*/
        ipStart = url + strlen(startStr);
        ipEnd = strchr(ipStart, ':');
        uStrSafeCopy(info->ipStr, ipEnd-ipStart+1, ipStart);

        /*解析端口*/
        portStart = ipEnd + 1;
        portEnd = strchr(ipEnd,'/');
        if (portEnd)
        {
            uStrSafeCopy(port, portEnd-portStart+1, portStart);
            info->port = atoi(port);
        }   
        else
        {
            info->port = atoi(portStart);
        }
    }

    return mode;
}

void serialSetFuncRegister(serialRegiseter_t *func)
{
    if (NULL == func)
    {
        vSotError(imSerialUtilsLogName, "func is null\n");
        return;
    }

    memcpy(&gSerialSetFuncPtr, func, sizeof(serialRegiseter_t));
}


status_t serialBaudRateSet(int32_t baudRate)
{
    status_t ret = ERROR;

    if (gSerialSetFuncPtr.baudRateSetFunc)
    {
        ret = gSerialSetFuncPtr.baudRateSetFunc(baudRate); 
    }

    return ret;
}

status_t serialEnableSet(vSotSerialType_e enable)
{
    status_t ret = ERROR;
    
    if (gSerialSetFuncPtr.enableFunc)
    {
        ret = gSerialSetFuncPtr.enableFunc(enable); 
    }
    
    return ret;
}

status_t serialReadDataWithWait(char** data, int32_t *len)
{
    status_t ret = ERROR;
    
    if (gSerialSetFuncPtr.getReadDataWithWaitFunc) 
    {
        ret = gSerialSetFuncPtr.getReadDataWithWaitFunc(data, len); 
    }
    
    return ret;
}

status_t serialReadDataRelease(char **data)
{
    status_t ret = ERROR;
    
    if (gSerialSetFuncPtr.readDataFreeFunc) 
    {
        ret = gSerialSetFuncPtr.readDataFreeFunc(data); 
    }
    
    return ret;
}

status_t serialWriteDataByLen(char *data, int32_t len)
{
    status_t ret = ERROR;
    
    if (gSerialSetFuncPtr.writeDataFunc) 
    {
        ret = gSerialSetFuncPtr.writeDataFunc(data, len); 
    }
    
    return ret;
}

bool_t imSerialIpAndPortMatches(const char *ipStr, int32_t port, int32_t socket)
{
    uint32_t targetIp = 0;
    struct sockaddr_in peerAddr;
    socklen_t len = sizeof(peerAddr);

    if (ipStr == NULL || port <= 0 || port > 65535)
    {
        vSotDebug(imSerialUtilsLogName, "%s Invalid params: ip=%p, port=%d\n", __FUNCTION__, ipStr, port);
        return FALSE;
    }

    targetIp = inet_addr(ipStr);
    if (targetIp == INADDR_NONE || targetIp == INADDR_BROADCAST)
    {
        vSotDebug(imSerialUtilsLogName, "%s Invalid IP: %s\n", __FUNCTION__, ipStr);
        return FALSE;
    }

    vSotDebug(imSerialUtilsLogName, "%s Checking: target=%s:%d, socket=%d\n", __FUNCTION__, ipStr, port, socket);

    if(socket >= 0)
    {
        if(0 == getpeername(socket, (struct sockaddr *)&peerAddr, &len))
        {
            if(peerAddr.sin_port == htons(port)
                && peerAddr.sin_addr.s_addr == targetIp)
            {
                vSotInfo(imSerialUtilsLogName, "%s MATCH FOUND!\n", __FUNCTION__);
                return TRUE;
            }
        }
        else
        {
            vSotError(imSerialUtilsLogName, "%s getpeername failed: %s\n", __FUNCTION__, strerror(errno));
        }
    }
    else
    {
        vSotDebug(imSerialUtilsLogName, "%s Socket invalid: %d\n", __FUNCTION__, socket);
    }
    return FALSE;
}

status_t serialUtilsInit()
{
    memset(&gSerialSetFuncPtr, 0, sizeof(serialRegiseter_t));
    return OK;
}