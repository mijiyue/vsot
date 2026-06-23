#include "serialApi.h"
#include "serialRecv.h"
#include "serialConfig.h"
#include "vSotBaseDefs.h"
#include "osaSocket.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <errno.h>

/* 反透传接收信息结构体类型 */
typedef struct
{
    int32_t socket;
    int32_t clientSocket;
    int32_t protocol;
}imSerialRecvInfo_t;

STATIC char *imSerialRecvLogName = "vsot.serial.recv";
STATIC imSerialRecvInfo_t gSerialRecvInfo = {-1, -1, IM_SERIAL_SEND_BY_INVALID};

int32_t imSerialGetRecvClientSocket()
{
    int32_t socket = -1;
    socket = gSerialRecvInfo.clientSocket;
    return socket;
}

int32_t imSerialRecvInit()
{
    int32_t port = serialConfigServerToSerialPortGet();
    int32_t protocol = serialConfigServerToSerialProtocolGet();
    struct sockaddr_in server_addr;
    int32_t opt = 1;
    int32_t ret;

    gSerialRecvInfo.clientSocket = -1;

    if (port <= 0 || port > 65535)
    {
        vSotError(imSerialRecvLogName, "Invalid port: %d\n", port);
        return -1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    if (protocol == IM_SERIAL_SEND_BY_TCP)
    {
        /* 创建TCP套接字 */
        gSerialRecvInfo.socket = socket(AF_INET, SOCK_STREAM, 0);
        if (gSerialRecvInfo.socket < 0)
        {
            vSotError(imSerialRecvLogName, "[TCP] socket create failed: %s\n", strerror(errno));
            return -1;
        }

        /* 设置套接字选项，允许地址重用 */
        if (setsockopt(gSerialRecvInfo.socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        {
            vSotWarn(imSerialRecvLogName, "[TCP] setsockopt SO_REUSEADDR failed: %s\n", strerror(errno));
        }

        /* 绑定地址 */
        server_addr.sin_addr.s_addr = INADDR_ANY;  /* 监听所有网络接口,后续有需求，优化*/

        ret = bind(gSerialRecvInfo.socket, (struct sockaddr*)&server_addr, sizeof(server_addr));
        if(ret < 0)
        {
            vSotError(imSerialRecvLogName, "[TCP] bind failed: %s\n", strerror(errno));
            close(gSerialRecvInfo.socket);
            gSerialRecvInfo.socket = -1;
            gSerialRecvInfo.clientSocket = -1;
            return -1;
        }

        /* 开始监听 */
        ret = listen(gSerialRecvInfo.socket, 5);
        if (ret < 0)
        {
            vSotError(imSerialRecvLogName, "[TCP] listen failed: %s\n", strerror(errno));
            close(gSerialRecvInfo.socket);
            gSerialRecvInfo.socket = -1;
            gSerialRecvInfo.clientSocket = -1;
            return -1;
        }

        gSerialRecvInfo.protocol = IM_SERIAL_SEND_BY_TCP;
        vSotInfo(imSerialRecvLogName, "[TCP] Server listening on port %d\n", port);
    }
    else if (protocol == IM_SERIAL_SEND_BY_UDP)
    {
        /* 创建UDP套接字 */
        gSerialRecvInfo.socket = socket(AF_INET, SOCK_DGRAM, 0);
        if (gSerialRecvInfo.socket < 0)
        {
            vSotError(imSerialRecvLogName, "[UDP] socket create failed: %s\n", strerror(errno));
            return -1;
        }

        /* 设置套接字选项，允许地址重用 */
        if (setsockopt(gSerialRecvInfo.socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        {
            vSotWarn(imSerialRecvLogName, "[UDP] setsockopt SO_REUSEADDR failed: %s\n", strerror(errno));
        }

        /* 绑定地址 */
        server_addr.sin_addr.s_addr = INADDR_ANY;   /* 监听所有网络接口,后续有需求，优化*/

        ret = bind(gSerialRecvInfo.socket, (struct sockaddr*)&server_addr, sizeof(server_addr));
        if (ret < 0)
        {
            vSotError(imSerialRecvLogName, "[UDP] bind failed: %s\n", strerror(errno));
            close(gSerialRecvInfo.socket);
            gSerialRecvInfo.socket = -1;
            gSerialRecvInfo.clientSocket = -1;
            return -1;
        }

        gSerialRecvInfo.protocol = IM_SERIAL_SEND_BY_UDP;
        vSotInfo(imSerialRecvLogName, "[UDP] Server listening on port %d\n", port);
    }
    else
    {
        vSotError(imSerialRecvLogName, "Unsupported protocol: %d\n", protocol);
        return -1;
    }

    return OK;
}

int32_t imSerialRecv(char *buffer, int32_t bufferSize, int32_t *recvLen)
{
    int32_t activeSocket;
    ssize_t bytesReceived = 0;
    fd_set readfds;
    struct timeval timeout;
    int32_t selectRet;
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    if (buffer == NULL || bufferSize <= 0 || recvLen == NULL)
    {
        vSotError(imSerialRecvLogName, "Invalid parameters\n");
        return ERROR;
    }

    if (gSerialRecvInfo.socket < 0)
    {
        vSotError(imSerialRecvLogName, "Socket not initialized\n");
        return ERROR;
    }

    activeSocket = gSerialRecvInfo.socket;
    if (gSerialRecvInfo.protocol == IM_SERIAL_SEND_BY_TCP && gSerialRecvInfo.clientSocket >= 0)
    {
        activeSocket = gSerialRecvInfo.clientSocket;
    }

    /* 使用select检查是否有数据可读 */
    FD_ZERO(&readfds);
    FD_SET(activeSocket, &readfds);
    timeout.tv_sec = 0;
    timeout.tv_usec = 100000;  /* 100ms超时 */

    selectRet = select(activeSocket + 1, &readfds, NULL, NULL, &timeout);
    if (selectRet < 0)
    {
        vSotError(imSerialRecvLogName, "select failed: %s\n", strerror(errno));
        return ERROR;
    }
    else if (selectRet == 0)
    {
        /* 超时，没有数据可读 */
        *recvLen = 0;
        return OK;
    }

    if (FD_ISSET(activeSocket, &readfds))
    {
        if (gSerialRecvInfo.protocol == IM_SERIAL_SEND_BY_TCP)
        {
            if (gSerialRecvInfo.clientSocket < 0)
            {
                gSerialRecvInfo.clientSocket = accept(gSerialRecvInfo.socket, (struct sockaddr*)&client_addr, &addr_len);
                if (gSerialRecvInfo.clientSocket < 0)
                {
                    if (errno != EAGAIN && errno != EWOULDBLOCK)
                    {
                        vSotError(imSerialRecvLogName, "[TCP] accept failed: %s\n", strerror(errno));
                        return ERROR;
                    }

                    *recvLen = 0;
                    return OK;
                }

                vSotInfo(imSerialRecvLogName, "[TCP] Client connected from %s:%d\n",
                         inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));

                /* 重新使用select检查客户端套接字是否有数据 */
                FD_ZERO(&readfds);
                FD_SET(gSerialRecvInfo.clientSocket, &readfds);
                timeout.tv_sec = 0;
                timeout.tv_usec = 100000;

                selectRet = select(gSerialRecvInfo.clientSocket + 1, &readfds, NULL, NULL, &timeout);
                if (selectRet <= 0 || !FD_ISSET(gSerialRecvInfo.clientSocket, &readfds))
                {
                    *recvLen = 0;
                    return OK;
                }
            }

            /* 从已连接的套接字接收数据 */
            bytesReceived = recv(gSerialRecvInfo.clientSocket, buffer, bufferSize, 0);
            if (bytesReceived < 0)
            {
                vSotError(imSerialRecvLogName, "[TCP] recv failed: %s\n", strerror(errno));
                close(gSerialRecvInfo.clientSocket);
                gSerialRecvInfo.clientSocket = -1;
                return ERROR;
            }
            else if (bytesReceived == 0)
            {
                /* 连接已关闭 */
                vSotInfo(imSerialRecvLogName, "[TCP] Client disconnected\n");
                close(gSerialRecvInfo.clientSocket);
                gSerialRecvInfo.clientSocket = -1;
                *recvLen = 0;
                return OK;
            }
            else
            {
                *recvLen = bytesReceived;
                vSotDebug(imSerialRecvLogName, "[TCP] Received %d bytes\n", bytesReceived);
                return OK;
            }
        }
        else if (gSerialRecvInfo.protocol == IM_SERIAL_SEND_BY_UDP)
        {
            /* UDP模式：使用recvfrom接收数据 */
            memset(&client_addr, 0, sizeof(client_addr));
            addr_len = sizeof(client_addr);

            bytesReceived = recvfrom(gSerialRecvInfo.socket, buffer, bufferSize, 0, 
                                     (struct sockaddr*)&client_addr, &addr_len);
            if (bytesReceived < 0)
            {
                vSotError(imSerialRecvLogName, "[UDP] recvfrom failed: %s\n", strerror(errno));
                return ERROR;
            }
            else
            {
                *recvLen = bytesReceived;
                return OK;
            }
        }
        else
        {
            vSotError(imSerialRecvLogName, "Unsupported protocol: %d\n", gSerialRecvInfo.protocol);
            return ERROR;
        }
    }

    *recvLen = 0;
    return OK;
}

status_t imSerialRecvUnInit()
{
    if (gSerialRecvInfo.clientSocket >= 0)
    {
        close(gSerialRecvInfo.clientSocket);
        gSerialRecvInfo.clientSocket = -1;
    }

    if (gSerialRecvInfo.socket >= 0)
    {
        close(gSerialRecvInfo.socket);
        gSerialRecvInfo.socket = -1;
        vSotInfo(imSerialRecvLogName, "Socket closed\n");
    }

    gSerialRecvInfo.protocol = IM_SERIAL_SEND_BY_INVALID;
    return OK;
}