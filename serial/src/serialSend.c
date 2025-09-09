#include "serialApi.h"
#include "imCtiApi.h"
#include "serialSend.h"
#include "vSotBaseDefs.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

STATIC char *imSerialSendLogName = "vsot.serial.send";

status_t imSerialTcpSendProcess(imSerialSendInfo_t info)
{
    ssize_t total_sent = 0;    // 已发送字节数
    ssize_t bytes_left = info.dataLen; // 剩余字节数
    ssize_t bytes_sent;        // 单次发送字节数
    int32_t len = info.dataLen;
    char *data = NULL;  

    vSotDebug(imSerialSendLogName, "[TCP] send data len %d\n", len);

    int32_t sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) 
    {
        vSotError(imSerialSendLogName, "[TCP] socket failed\n");
        return ERROR;
    }

    data = (char *)malloc(len);
    if (data == NULL) 
    {
        vSotError(imSerialSendLogName, "[TCP] malloc failed\n");
        close(sockfd);
        sockfd = -1;
        return ERROR;
    }
    memcpy(data, info.data, len);

    struct sockaddr_in server_addr = 
    {
        .sin_family = AF_INET,
        .sin_port = htons(info.port),              // 目标端口
        .sin_addr.s_addr = inet_addr(info.ipStr) // 目标IP
    };

    connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr));

     while (total_sent < len) 
     {
        // 循环发送确保数据完整传输
        bytes_sent = send(sockfd, data + total_sent, bytes_left, 0);
        
        if (bytes_sent == -1) {
            vSotError(imSerialSendLogName, "[TCP] send failed\n");
            uFree(data);
            data = NULL;
            close(sockfd);
            sockfd = -1;
            return ERROR;  // 发送出错
        } 
        if (bytes_sent == 0) {
            break;      // 连接已关闭
        }
        
        total_sent += bytes_sent;
        bytes_left -= bytes_sent;
    }

    uFree(data);
    data = NULL;
    close(sockfd);
    sockfd = -1;
    return OK;
}

status_t imSerialUdpSendProcess(imSerialSendInfo_t info)
{
    int32_t bytes_sent = 0;
    int32_t len = info.dataLen;
    char *data = NULL;  

    vSotDebug(imSerialSendLogName, "[UDP] send data len %d\n", len);

    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) 
    {
        vSotError(imSerialSendLogName, "[UDP] socket failed\n");
        return ERROR;
    }

    data = (char *)malloc(len);
    if (data == NULL) 
    {
        vSotError(imSerialSendLogName, "[UDP] malloc failed\n");
        close(sockfd);
        sockfd = -1;
        return ERROR;
    }
    memcpy(data, info.data, len);

    struct sockaddr_in server_addr = 
    {
        .sin_family = AF_INET,
        .sin_port = htons(info.port),              // 目标端口
        .sin_addr.s_addr = inet_addr(info.ipStr) // 目标IP
    };

    bytes_sent = sendto(sockfd, data, len, 0, (struct sockaddr*)&server_addr, sizeof(server_addr));

    if (bytes_sent <= 0) 
    {
        vSotError(imSerialSendLogName, "[UDP] sendto failed\n");
        uFree(data);
        data = NULL;
        close(sockfd);
        sockfd = -1;
        return ERROR;
    }
    
    uFree(data);
    data = NULL;
    close(sockfd);
    sockfd = -1;

    return OK;
}
