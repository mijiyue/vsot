#ifndef _SERIAL_SEND_H_
#define _SERIAL_SEND_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 通过TCP发送序列化数据
 *
 * @param info 包含发送数据的结构体，包括数据、数据长度、目标IP和端口
 * @return status_t 返回操作状态，OK表示成功，ERROR表示失败
 * @throws 无显式抛出异常，但可能因socket、malloc或send失败返回ERROR
 */
status_t imSerialTcpSendProcess(imSerialSendInfo_t info);


/**
 * @brief 通过TCP协议发送序列化数据
 *
 * @param info 包含发送数据的结构体，包括数据内容、长度、目标IP和端口等信息
 * @return status_t 返回操作状态，成功返回OK，失败返回ERROR
 * @throws 无显式抛出异常，但内部可能因socket创建、内存分配或发送失败而返回ERROR
 */
status_t imSerialUdpSendProcess(imSerialSendInfo_t info);


#ifdef __cplusplus
}
#endif

#endif
