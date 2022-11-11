/**
 *@file uSocket.h
 *@brief 读socket的工具函数
 *@author diablo
 *@date 2015-11-20
 */
#ifndef __U_SOCKET_H__
#define __U_SOCKET_H__

#include "osaSem.h"
#include "coreBaseTypes.h"

/*#define URL_NEWLINE_CODE '\n'*/

typedef enum 
{
    SOCKET_RELAY_ADD = 0,
    SOCKET_RELAY_DEL = 1,
    SOCKET_RELAY_FREE,
}uSocketRelayAction_e;

typedef void (*uSocketRelayCb)(int32_t relaySocket, addr_t handle);

typedef struct
{
   int32_t socket;
   uSocketRelayCb process;
   addr_t handle;
}uSocketRelayNode_t;

typedef struct
{
   int32_t cmd;
   uSocketRelayNode_t relay;
   SEM_ID  synSem;
}uSocketRelayMsg_t;

/**
 *@brief 读socket函数，可以传递最大等待时间，超过指定时间未收到数据，则退出
 *@param fd 文件描述符
 *@param recvBuf 数据读到此buffer内
 *@param totalLen recvBuf长度(最大读取数据长度)
 *@param maxWaitSeconds socket不可读时等待的秒数
 *@return 返回实际读取数据长度
 */
int32_t uSocketReadWithTimeout(int32_t fd, char *recvBuf, int32_t totalLen, int32_t maxWaitSeconds);


/**
 *@brief 读socket函数
 *@param fd 文件描述符
 *@param recvBuf 数据读到此buffer内
 *@param totalLen recvBuf长度(最大读取数据长度)
 *@return 返回实际读取数据长度
 */
int32_t uSocketReadNormalData(int32_t fd, char *recvBuf, int32_t totalLen);

/**
 *@brief 写socket函数，可以传递最大等待时间，超过指定时间未能写完，则返回
 *@param fd 文件描述符
 *@param sendBuf 要写入socket的数据
 *@param totalLen 要写入的数据长度
 *@param maxWaitSeconds socket不可写时等待的秒数
 *@return 返回实际写入数据长度
 */
int32_t uSocketWriteWithTimeout(int32_t fd, char *sendBuf, int32_t totalLen, int32_t maxWaitSeconds);


/**
 *@brief 写socket函数
 *@param fd 文件描述符
 *@param sendBuf 要写入socket的数据
 *@param totalLen 要写入的数据长度
 *@return 返回实际写入数据长度
 */
int32_t uSocketSafeWriteData(int32_t fd, char *sendBuf, int32_t totalLen);

/**
 * @brief 通过fd读取不限制大小的文件
 * @param fd 文件描述符
 * @param buffer 存储空间指针
 * @return 读取多少字节
 */
int32_t uSocketReadWithoutSize(int32_t fd,char **buffer);

/**
 * @brief 通过fd读取文件
 * @param fd 文件描述符
 * @param buffer 存储空间指针
 * @param maxSize 限制下载大小，防止下大文件消耗太多内存死机,-1表示不用限制
 * @return 读取多少字节
 */
int32_t uSocketReadLimitWithoutSize(int32_t fd,char **buffer, int32_t maxSize);

/**
 *@brief 读socket函数，读取一行，以\n结尾，\r\n不读入buffer
 *@param fd 文件描述符
 *@param buffer 数据读到此buffer内
 *@param maxsize buffer长度(最大读取数据长度)
 *@return 成功返回实际读取数据长度 错误返回0
 */
int32_t uSocketReadLine(int32_t fd, char *buffer, int32_t maxsize);

/**
 *@brief 封装"创建一对TCP 的server和client socket，并建立连接的操作"。
 *@param peerSocket 用于存放所创建的socket对的数据结构
 
  创建一对SOCKET，这对SOCKET 是已经连接状态的，写数据到socket[0]  ,  socket[1] 会有数据。
写数据到socket[1], socket[0] 会有数据。采用这样的方式，可以方便建立一对socket,
这个可以用 TCP socket  实现就可以，用  connect 互相绑定对方的地址，
就可以直接调用write, read 对socket 操作。 
实现时候，端口动态选择，bind 不上的以后，再随机选择。

 *@return 成功返回OK 错误返回ERROR
*/
status_t uSocketPeer(int32_t peerSocket[2]);
status_t uSocketUdpPeer(int32_t peerSocket[2]);

/**
 *@brief 设置网络套接字的发送缓冲区大小；
 *@param socket 要设置的网络套接字
 *@param size 要设置的发送缓冲区大小；实际生效值为size的2倍；
 *@return OK/ERROR
 */
status_t uSocketSetSendBufferSize(int32_t socket, int32_t size);

/**
 *@brief 设置网络套接字的接收缓冲区大小；
 *@param socket 要设置的网络套接字
 *@param size 要设置的接收缓冲区大小；实际生效值为size的2倍；
 *@return OK/ERROR
 */
status_t uSocketSetRecvBufferSize(int32_t socket, int32_t size);

/**
 *@brief 设置网络套接字的接收超时时间；
 *@param socket 要设置的网络套接字
 *@param waitSeconds 超时时间，单位秒；
 *@return OK/ERROR
 */
status_t uSocketSetRecvTimeout(int32_t socket, int32_t waitSeconds);

/**
 *@brief 设置网络套接字的发送超时时间；
 *@param socket 要设置的网络套接字
 *@param waitSeconds 超时时间，单位秒；
 *@return OK/ERROR
 */
status_t uSocketSetSendTimeout(int32_t socket, int32_t waitSeconds);

#endif /* __U_SOCKET_H__ */

