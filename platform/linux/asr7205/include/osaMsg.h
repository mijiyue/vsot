/**
 * @file osaMsg.h
 * @brief message queue library
 */
#ifndef _OSA_MSG_H_
#define _OSA_MSG_H_

#include "coreBaseTypes.h"

#ifdef __VXWORKS_OS__

#include <msgQlib.h>

#else

#ifdef __cplusplus
extern "C" {
#endif


typedef addr_t MSG_Q_ID;

/*
**  Message Queue Option Flags
*/
#define MSG_PRI_NORMAL                  0x00
#define MSG_PRI_URGENT                  0x01
#define MSG_Q_FIFO                      0x00
#define MSG_Q_PRIORITY                  0x01

/**
 * @brief 创建或者初始化消息队列
 * @param max_msgs 最大消息数
 * @param msglen  消息的最大字节数
 * @param opt 消息的属性，MSG_Q_FIFO(0x00)或者MSG_PRI_NORMAL(0x00):任务以FIFO原则排队,
 *  MSG_Q_PRIORITY(0x01)或者MSG_PRI_URGENT(0x01):任务以基于优先级的原则排队
 * @return 消息队列的ID
*/
extern MSG_Q_ID msgQCreate(int32_t max_msgs, int32_t msglen, int32_t opt);

/**
 * @brief 删除消息队列
 * @param queue 要删除的消息队列ID
 * @return
*/
extern status_t msgQDelete(MSG_Q_ID queue);

/**
 * @brief 发送消息
 * @param queue 要发送的消息队列ID
 * @param msg 发送的消息指针
 * @param msglen 消息长度
 * @param wait 当消息队列满时，任务等待的tick数，当为NO_WAIT(0)时，表示立刻返回；
 *   当WAIT_FOREVER(-1)时，则一直等待队列有足够的空间将消息发送出去
 * @param pri 普通模式(MSG_PRI_NORNAL(0))还是紧急模式(MSG_Q_PRI_URGENT(1))
 * @return
*/
extern status_t msgQSend(MSG_Q_ID queue, addr_t msg, uint32_t msglen, int32_t wait, int32_t pri);

/**
 * @brief 从消息队列中收取消息
 * @param queue 接收的消息队列ID
 * @param msgbuf 接收消息的buffer指针，如果消息超过了buffer的最大字节数，则返回错误
 * @param buflen buffer的最大字节数
 * @param max_wait 等待的tick数，即当消息队列为空时，任务的等待时间，
 *  如果设为NO_WAIT表示任务立即返回;
 *  如果设为WAIT_FOREVER表明任务从来不会超时，一直等待消息的到来
 * @return 接收到的消息长度，失败返回-1
*/
extern int32_t msgQReceive(MSG_Q_ID queue, addr_t msgbuf, uint32_t buflen, int32_t max_wait);


/**
 * @brief 得到排队到消息队列中的消息个数
 * @param queue 消息队列的ID
 * @return 返回排队到消息队列的消息数目
*/
extern int msgQNumMsgs(MSG_Q_ID queue);

/**
 * @brief 线程安全的删除消息队列
 * @param queuePtr 要删除的消息队列的指针
 * @return OK:成功，ERROR:失败
*/
extern status_t msgQSafeDelete(MSG_Q_ID *queuePtr);

#ifdef __cplusplus
}
#endif

#endif /*__VXWORKS_OS__*/

#endif /*_OSA_MSG_H_*/
