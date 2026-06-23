#ifndef _SERIAL_UTILS_H_
#define _SERIAL_UTILS_H_

#include "coreBaseTypes.h"
#include "serialApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 初始化串口工具模块。
 *
 * 此函数用于初始化串口工具模块，清空波特率设置函数指针表。
 *
 * @return 返回操作状态，成功时返回 OK。
 */
status_t serialUtilsInit();

/**
 * @brief 从串口读取数据并等待数据到达。
 *
 * 此函数用于从串口读取数据，并在数据未到达时等待，直到数据到达或超时。
 *
 * @param data 指向数据缓冲区的指针的指针，用于存储读取到的数据。
 * @param len 指向数据长度的指针，用于返回读取到的数据长度。
 * @return status_t 返回操作状态，成功返回 SUCCESS，失败返回 ERROR。
 */
status_t serialReadDataWithWait(char** data, int32_t *len);

/**
 * @brief 释放通过串口读取的数据缓冲区。
 *
 * @param data 指向数据缓冲区的指针的指针，将被释放并置为NULL。
 * @return status_t 返回操作状态，成功返回SUCCESS，失败返回ERROR。
 */
status_t serialReadDataRelease(char** data);

/**
 * @brief 通过串口发送数据。
 *
 * @param data 指向数据缓冲区的指针，用于发送的数据。
 * @param len 数据长度。
 * @return status_t 返回操作状态，成功返回SUCCESS，失败返回ERROR。
 */
status_t serialWriteDataByLen(char *data, int32_t len);

/**
 * @brief 解析串行通信的URL并提取相关信息
 *
 * 该函数用于解析包含通信模式（HTTP/TCP/UDP）、IP地址和端口的URL字符串，
 * 并将解析结果存储在提供的结构体中。
 *
 * @param info 指向imSerialSendInfo_t结构体的指针，用于存储解析结果
 * @param url 待解析的URL字符串
 * @return status_t 返回解析状态，OK表示成功，ERROR表示失败
 * @throws 无显式抛出异常，但内部可能因无效URL导致返回ERROR
 */
imSerialSendMode_e imSerialUrlParse(imSerialSendInfo_t * info, char *url);

/**
 * @brief 比较socket对端ip和端口号是否与目标ip和端口匹配
 * @param ipStr 目标ip
 * @param port 目标端口
 * @param socket
 */
bool_t imSerialIpAndPortMatches(const char *ipStr, int32_t port, int32_t socket);

#ifdef __cplusplus
}
#endif

#endif
