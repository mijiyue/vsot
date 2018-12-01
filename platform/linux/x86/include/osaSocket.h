/*******************************************************************************

*******************************************************************************/
#ifndef _OSA_SOCKET_H
#define _OSA_SOCKET_H

#include <sys/socket.h>

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SOCK_IP_MAX_LEN     48  /* 字符形式IP地址长度 */   

#define SOCK_IPV4_SIZE  4   /* IPv4地址大小，单位:字节 */
#define SOCK_IPV6_SIZE  16  /* IPv6地址大小，单位:字节 */

typedef enum
{
    IPVER_UNSPEC = 0, 
    IPVER_IPV4, 
    IPVER_IPV6, 
}sockIpVer_e;

typedef struct
{
    union
    {
        uint32_t v4;
        uint32_t v6[4];
    }ip;

    #define ipv4 ip.v4
    #define ipv6 ip.v6
}sockInAddr_t;

typedef struct
{
    sockIpVer_e  ver;
    sockInAddr_t addr;
}sockIpAddr_t;

typedef enum
{
    SEC_OK = 0, 
    SEC_INVALID_ADDR, 
    SEC_INVALID_PARAM, 
    SEC_UNSPEC, 
}sockErrCode_e;

typedef enum
{
    SOCK_IPTYPE_UNSPEC = 0, 
    SOCK_IPTYPE_ANY, 
    SOCK_IPTYPE_LOOPBACK, 
    SOCK_IPTYPE_OTHER, 
}sockIpType_e;

typedef enum
{
    IPCMP_UNSPEC = 0, 
    IPCMP_GREATER, 
    IPCMP_EQUAL, 
    IPCMP_LESS, 
}sockIpCmp_e;

#ifdef __VXWORKS_OS__
typedef struct sockaddr sockAddrStorage_t;
typedef ushort_t sa_family_t;
#else
typedef struct sockaddr_storage sockAddrStorage_t;
#endif

/**
 *@brief 获取网络地址的协议族信息
 *@param ss 网络地址信息
 *@return AF_INET / AF_INET6
 */
extern sa_family_t sockGetStorageFamily(sockAddrStorage_t *ss);

/**
 *@brief 获取网络地址的端口信息
 *@param ss 网络地址信息
 *@param port 获取的端口（主机序）
 *@return sockErrCode_e
 */
extern sockErrCode_e sockGetStoragePort(sockAddrStorage_t *ss, uint16_t *port);


/**
 *@brief 设置网络地址的端口信息
 *@param ss 网络地址信息
 *@param port 新的端口（主机序）
 *@return sockErrCode_e
 */
sockErrCode_e sockSetStoragePort(sockAddrStorage_t *ss, uint16_t port);

/**
 *@brief 获取网络地址IP信息
 *@param ss 网络地址信息
 *@param buf 存放IP地址的空间
 *@param bufSize 存放IP地址的空间大小
 *@return sockErrCode_e
 */
extern sockErrCode_e sockGetStorageStringAddr(sockAddrStorage_t *ss, char *buf, size_t bufSize);

/**
 *@brief 设置网络地址信息
 *@param ipStr IP地址
 *@param port 端口（主机序）
 *@param ss 网络地址信息
 *@return sockErrCode_e
 */
extern sockErrCode_e sockSetStorageByStringAddr(const char *ipStr, uint16_t port, sockAddrStorage_t *ss);

/**
 *@brief 从网络地址信息结构中获取二进制整数IP
 *@param ss 网络地址信息
 *@param ipAddr IP地址信息（网络序）
 *@return sockErrCode_e
 */
extern sockErrCode_e sockGetStorageBinaryAddr(sockAddrStorage_t *ss, sockIpAddr_t *ipAddr);

/**
 *@brief 使用二进制整数IP设置网络地址信息结构
 *@param type sockIpType_e
 *@param ver sockIpVer_e
 *@param binaryAddr 二进制整数IP（网络序）
 *@param port 端口号（主机序）
 *@param ss 网络地址信息
 *@return sockErrCode_e
 */
extern sockErrCode_e sockSetStorageByBinaryAddr(sockIpType_e type, sockIpVer_e ver, void *binaryAddr, uint16_t port, sockAddrStorage_t *ss);

/**
 *@brief 获取与socket关联的地址
 *@param sockFd socket
 *@param dest 存放协议族和地址的结构（网络序）
 *@return sockErrCode_e
 */
sockErrCode_e sockGetPeerName(int32_t sockFd, sockAddrStorage_t *dest);

/**
 *@brief 获取与socket关联的地址
 *@param sockFd socket
 *@param dest 存放地址的结构（网络序）
 *@return sockErrCode_e
 */
sockErrCode_e sockGetPeerAddr(int32_t sockFd, sockIpAddr_t *dest);

/**
 *@brief 获取IP地址类型
 *@param ipAddr 网络地址信息
 *@return sockIpType_e
 */
extern sockIpType_e sockGetIpAddrType(sockIpAddr_t *ipAddr);

/**
 *@brief 将IP由二进制整数转换为点分十进制
 *@param ipAddr 网络地址信息
 *@param buf 存放IP地址的空间
 *@param bufSize 存放IP地址的空间大小
 *@return sockIpType_e
 */
extern sockErrCode_e sockIpAddrNtop(sockIpAddr_t *ipAddr, char *buf, size_t bufSize);

/**
 *@brief 将IP由点分十进制转换为二进制整数
 *@param ip IP地址
 *@param ipAddr 存放IP地址的结构
 *@return sockIpType_e
 */
extern sockErrCode_e sockIpAddrPton(const char *ip, sockIpAddr_t *ipAddr);

/**
 *@brief 比较IP地址
 *@param dest 网络地址信息
 *@param src 网络地址信息
 *@return dest > src IPCMP_GREATER / dest = src IPCMP_EQUAL / dest < src IPCMP_LESS / IPCMP_UNSPEC
 */
extern sockIpCmp_e sockCompareIpAddr(sockIpAddr_t *dest, sockIpAddr_t *src);

/**
 *@brief 检查IP地址是否合法
 *@param ipStr IP地址, 支持IPv4 点分法/IPv6 [冒分发]和冒分发
 *@return TRUE / FALSE
 */
extern bool_t sockIsValidAddr(const char *ipStr);

/**
 *@brief 获取IP地址的协议版本类型(IPv4/IPv6)
 *@param ip 合法的IPv4/IPv6地址
 *@return sockIpVer_e
 */
sockIpVer_e sockGetIpVer(char *ip);

#ifdef __cplusplus
}
#endif

#endif

