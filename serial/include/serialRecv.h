#ifndef _SERIAL_RECV_H_
#define _SERIAL_RECV_H_

#include "coreBaseTypes.h"
#include "serialApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 获取反透传时，对端设备（客户端）使用的socket
 * @return 反透传客户端使用的socket
 */
int imSerialGetRecvClientSocket();

/**
 * @brief 初始化TCP/UDP接收模块
 * 
 * 根据配置创建TCP或UDP套接字并绑定到指定端口
 * 
 * @return int32_t 成功返回套接字文件描述符，失败返回-1
 */
int32_t imSerialRecvInit();

/**
 * @brief TCP/UDP统一接收数据接口
 * 
 * 根据初始化时的协议类型，自动选择TCP或UDP方式接收数据
 * 
 * @param buffer 接收数据的缓冲区
 * @param bufferSize 缓冲区大小
 * @param recvLen 实际接收的数据长度
 * @return status_t 成功返回OK，失败返回ERROR
 */
status_t imSerialRecv(char *buffer, int32_t bufferSize, int32_t *recvLen);

/**
 * @brief 反初始化接收模块
 * 
 * 关闭套接字并释放资源
 * 
 * @return status_t 成功返回OK，失败返回ERROR
 */
status_t imSerialRecvUnInit();

#ifdef __cplusplus
}
#endif

#endif

