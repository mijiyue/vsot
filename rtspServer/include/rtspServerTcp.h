/*
 * @Author: lipeng lucas.li@fanvil.com
 * @Date: 2025-03-26 11:06:49
 * @LastEditors: lipeng lucas.li@fanvil.com
 * @LastEditTime: 2025-03-26 14:00:44
 * @FilePath: /vsot/rtspServer/include/rtspServerTcp.h
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
/**
 * @file rtspServerTcp.h
 * @brief rtsp Server通信相关结构定义
 * @author zongpeng,li 2024-11-12
 */

 #ifndef _RTSP_SERVER_TCP_H_
 #define _RTSP_SERVER_TCP_H_
 
 
 #ifdef __cplusplus
 extern "C" {
 #endif

 int udpOpen(uint16_t port, struct sockaddr *s_addr, int16_t *fd);
 int udpConnect(unsigned short to_port, struct sockaddr *s_addr, int addr, int16_t *fd);
 int udpClose(int16_t fd);
 /**
 * @brief 创建并初始化一个TCP监听套接字
 * 
 * @param port 监听的端口号
 * @return int32_t 成功返回套接字文件描述符，失败返回ERROR
 */
 int32_t tcpListen(uint16_t port);
 /**
 * @brief TCP 连接接受处理函数
 * @param socket 监听的 socket 文件描述符
 * @param remoteAddr 输出参数,用于存储远程客户端的 IP 地址字符串
 * @return 成功返回新的 socket 文件描述符,失败返回小于等于 0 的错误码
 */
 int32_t tcpAccept(int32_t socket, char **remoteAddr);
 /**
 * @brief 建立TCP连接
 * 
 * @param addr 目标服务器IP地址
 * @param port 目标服务器端口号
 * 
 * @return 成功返回socket文件描述符，失败返回ERROR
 */
 int32_t tcpConnect(char *addr, uint16_t port);
 /**
 * @brief 从TCP套接字读取数据
 * 
 * @param socket   TCP套接字文件描述符
 * @param buffer   接收数据的缓冲区
 * @param maxSize  缓冲区最大长度
 * @param readLen  实际读取的数据长度
 * 
 * @return status_t 
 *         - OK     读取成功
 *         - ERROR  读取失败
 */
 status_t tcpRead(int32_t socket, char *buffer, int32_t maxSize, int32_t *readLen);
 /**
 * @brief 通过TCP socket发送数据
 * 
 * @param socket   目标socket文件描述符
 * @param buffer   待发送数据的缓冲区
 * @param maxSize  要发送的最大字节数
 * 
 * @return status_t 返回发送状态
 *         - OK     发送成功
 *         - ERROR  发送失败
 */
 status_t tcpWrite(int32_t socket, char *buffer, int32_t maxSize);
 /**
 * @brief 计算字符串的 MD5 摘要值并转换为十六进制字符串
 * 
 * @param address 输入字符串的地址
 * @param length  输入字符串的长度
 * @param digest  输出缓冲区,用于存储MD5摘要字符串
 *
 */
 STATIC void tcpStrHEXDigestGet(char *address,long int length, char *digest);
/**
 * @brief 计算 RTSP 摘要认证的 MD5 哈希值
 * @param[in] method RTSP 方法名
 * @param[in] url RTSP URL
 * @param[in] username 用户名
 * @param[in] realm 认证域
 * @param[in] password 密码
 * @param[in] nonce 服务器提供的随机数
 * @param[out] out 输出的 MD5 哈希值
 */
 void tcpDigestAuthResponseGet(char *out, char *username, char *password, char *realm, char *nonce, char *method, char *url);
/**
 * @brief 从 RTSP 认证信息缓冲区中解析认证相关字段
 * @param buffer    包含认证信息的缓冲区
 * @param username  用于存储解析出的用户名
 * @param realm    用于存储解析出的 realm 值
 * @param nonce    用于存储解析出的 nonce 值
 * @param method   用于存储解析出的请求方法
 * @param url      用于存储解析出的 URI
 * @param response 用于存储解析出的认证响应值
 *
 * @return status_t 返回解析结果
 *         - OK     解析成功
 *         - ERROR  解析失败
 *
 */
 status_t tcpBufferAuthInfoGet(char *buffer, char *username, char *realm, char *nonce, char *method, char *url, char *response);
/**
 * @brief 获取一个可用的 TCP 端口号

 * @return 返回获取到的可用端口号，如果失败返回 0
 *         - 0: 创建 socket 失败
 *         - >0: 获取到的可用端口号
 */
 uint16_t tcpGetAvailablePort(void);




#ifdef __cplusplus
}
#endif

#endif