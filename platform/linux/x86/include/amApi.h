/**
 * @file amApi.h
 * @brief AM 对外提供的接口函数
 * @author candy 2015-07-03
 */
 
#ifndef _AM_API_H_
#define _AM_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif


typedef int32_t (*amSmsRecvFunc)(int32_t line, char *number, char *name, char *message);


/**
 * @brief Blf对外提供的发送请求接口
 * @param line 线路
 * @param number 号码
 * @return OK/ERROR
 */
status_t amRequestBlf(int32_t line, char *number);

/**
 * @brief Blf对外提供的发送取消请求接口
 * @param line 线路
 * @param number 号码
 * @return 无
 */
void amRequestBlfCancel(int32_t line, char *number);

/**
 * @brief 清除blf缓存的dialog信息，当线路注册失败时
 * @param line 线路
 * @return 无
 */
void amBlfDialogInfoClearByLine(int32_t line);

/**
 * @brief presence对外提供的发送请求接口
 * @param line 线路
 * @param number 号码
 * @return OK/ERROR
 */
status_t amRequestPresence(int32_t line, char *number);

/**
 * @brief presence对外提供的发送取消请求接口
 * @param line 线路
 * @param number 号码
 * @return 无
 */
void amRequestPresenceCancel(int32_t line, char *number);



/**
 * @brief 发送普通短消息的调用接口
 * @param line 线路
 * @param number 远端号码
 * @param content 消息内容
 * @param id 消息的索引
 * @return 如果可以发送，发消息并返回OK， 如果不可以发送，返回ERROR
 */
status_t amSendSms(int32_t line, char *number, char *content, int32_t id);

/**
 * @brief 发送XML短消息的调用接口
 * @param line 线路
 * @param number 远端号码
 * @param pushMsg 消息内容
 * @param id 消息的索引
 * @return 如果可以发送，发消息并返回OK， 如果不可以发送，返回ERROR
 */
status_t amSendMessagePushXml(int32_t line, char *number, char *pushMsg, int32_t id);


/**
 * @brief 收普通消息的回调函数注册
 * @param CallBack 回调函数
 * @return 无
 */
void amSmsPlainRecvCallBackRegister(const char *name, amSmsRecvFunc CallBack);

/**
 * @brief 收XML格式的消息的回调函数注册
 * @param CallBack 回调函数
 * @return 无
 */
void amSmsXmlRecvCallBackRegister(const char *name, amSmsRecvFunc CallBack);

/**
 * @brief 收到普通消息的回调函数取消注册
 * @param CallBack 回调函数
 * @return 无
 */
void amSmsPlainRecvCallBackUnRegister(const char *name);


/**
 * @brief 收XML格式消息的回调函数取消注册
 * @param CallBack 回调函数
 * @return 无
 */
void amSmsXmlRecvCallBackUnRegister(const char *name);


/**
 * @brief AM回调PM收到notify的处理函数   这个函数参数太多， 应该封装一下
 * @param line 线路
 * @param number 号码
 * @param event 事件
 * @param subscription_state subscribe类型
 * @param content accept 类型
 * @param body 数据包body
 * @return OK/ERROR
 */
status_t amRecvNotify(int32_t line, char *number, char *event, char *subscription_state, char *accept, char *body);

/**
 * @brief 收到短消息的调用接口
 * @param line 线路
 * @param number 远端号码
 * @param name 远端名字
 * @param contentType 类型，分为普通消息和XML格式的消息
 * @param body 消息内容
 */
void amRecvMessage(int32_t line, char *number, char *name, char *contentType, char *body);

/**
 * @brief PM 通知AM收到了Sip注册包带的时间，am 处理后设置时间
 * @param date 时间字符串
 * @return 无
 */
void amRecvRegisterDate(char *date);

/**
 * @brief PM 通知AM收到了SIP停止使用时间同步，通知tm模块处理
 * @param 无
 * @return 无
 */
void amRecvSyncTimeStop();


/**
 * @brief 收到refer消息，click to talk 的处理, AM不处理，只负责解析上报
 * @param line 线路
 * @param peerNumber 号码
 * @param referBy
 * @return 无
 */
void amRecvRefer(int32_t line, char *peerNumber, int32_t referBy);

/**
 * @brief subscribe的结果，检查是否发送成功
 * @param line 线路
 * @param number  号码
 * @param event 发送的subscribe对应应用的event值
 * @param accept 发送的subscribe对应应用的accept值
 * @param state 发送结果, 0表示失败，1表示成功
 * @param body 虽然命名为body，其实是一些特殊应用的额外信息
 * @return OK/ERROR
 */
status_t amRecvSubscribeResult(int32_t line, char *number, char *event, char *accept, int32_t state, char *body);

/**
 * @brief unsubscribe的结果，检查是否发送成功
 * @param line 线路
 * @param number  号码
 * @param event 发送的subscribe对应应用的event值
 * @param accept 发送的subscribe对应应用的accept值
 * @param state 发送结果, 0表示失败，1表示成功
 * @return OK/ERROR
 */
status_t amRecvUnsubscribeResult(int32_t line, char *number, char*event, char*accept, int32_t state);

/**
 * @brief 短消息发出后的反馈信息
 * @param line 线路
 * @param number  号码
 * @param event event字段
 * @param id  消息索引 
 * @param result 发送结果
 * @return 无
 */
void amRecvMessageResult(int32_t line, char *number, char *event, int32_t id, int32_t result);


/**
 * @brief Hotel对外提供的发送请求接口
 * @param line 线路
 * @param number 号码
 * @return OK/ERROR
 */
status_t amRequestHotelEvent(int32_t line, char *number);

/**
 * @brief Hotel对外提供的发送取消请求接口
 * @param line 线路
 * @return OK/ERROR
 */
status_t amRequestHotelCancel(int32_t line);


/**
 * @brief 获取某个索引的SCA状态
 * @param line 线路
 * @param index 索引
 * @return 返回获取到的状态
 */
int32_t amScaStatusGet(int32_t line, int32_t index);

/**
 * @brief 选一条可用的AppearanceIndex
 * @param line 线路
 * @return 返回空闲的AppearanceIndex, 从1开始
 */
int32_t amScaAvailableAppearanceIndexGet(int32_t line);

/**
 * @brief LineSeize对外提供的发送请求接口
 * @param line 线路 
 * @param appearanceId 线路索引
 * @param dialingCallId 通话索引
 * @return OK/ERROR
 */
status_t amRequestLineSeize(int32_t line, int32_t appearanceId, int32_t dialingCallId);

/**
 * @brief LineSeize对外提供的发送取消请求接口
 * @param line 线路
 * @param appearanceId appearanceIndex值
 * @return 无
 */
void amRequestLineSeizeCancel(int32_t line, int32_t appearanceId);


/**
 * @brief AM初始化函数
 * @param 无
 * @return 无
 */
void amModuleInit();

/**
 * @brief AM模块取消初始化
 * @param void
 * @return void
 */
void amModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif
