#ifndef _SERIAL_API_H_
#define _SERIAL_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "osaSocket.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    IM_SERIAL_EVENT_TIMER = 0,    /*定时器超时*/
    IM_SERIAL_EVENT_SEND_BY_UDP,  /*发送udp消息*/
    IM_SERIAL_EVENT_SEND_BY_TCP,  /*发送tcp消息*/
    IM_SERIAL_EVENT_SEND_BY_HTTP,    /*发送Http消息*/
    IM_SERIAL_EVENT_CONFIG_CHANGE, /*配置发生改变*/

}imSerialEventType_e;

typedef struct 
{
    char ipStr[SOCK_IP_MAX_LEN];
    int32_t port;
    char *data;
    int32_t dataLen;

}imSerialSendInfo_t;

typedef struct 
{
    char* data;
    int32_t dataLen;
    char url[URL_LEN_MAX];
}imSerialHttpInfo_t;

typedef enum
{
    IM_SERIAL_MODE_CHANGER = 0,
    IM_SERIAL_URL_CHANGER,

}imSerialConfigChange_e;

typedef struct
{
    imSerialConfigChange_e configMode;
    int32_t enableMode;
}imSerialConfigInfo_t;

/**
 * @brief 定时器的类型
 */
typedef enum
{
    IM_SERIAL_TIMER_UDP = 0,  
    IM_SERIAL_TIMER_TCP,
    IM_SERIAL_TIMER_HTTP, 

}imSerialTimerType_e;

/**
 * @brief 定时器超时
 */
typedef struct
{
    imSerialTimerType_e type;  /*定时器的类型*/
    
}imSerialTimerEvent_t;

typedef struct
{
    imSerialEventType_e event;
    union
    {
        imSerialSendInfo_t info; /*udp或tcp发送信息*/
        imSerialTimerEvent_t timerExpire;
        imSerialHttpInfo_t httpInfo;
        imSerialConfigInfo_t configChange; /*配置文件改变*/
    }u;
}imSerialMsg_t;

typedef status_t (*serialBaudRateSetFuncPtr)(int32_t baudRate);

/**
 * @brief 注册串口波特率设置函数
 * @param func 串口波特率设置函数指针
 */
void serialBaudRateSetFuncRegister(serialBaudRateSetFuncPtr func);

/**
 * @brief 设置串口波特率
 * 
 * @param baudRate 要设置的波特率值
 * @return status_t 返回操作状态，ERROR表示失败
 */
status_t serialBaudRateSet(int32_t baudRate);

/**
 * @brief 初始化串口模块
 * 
 * 该函数用于完成串口模块的初始化工作，初始化完成后会打印日志信息。
 * 
 * @return status_t 返回操作状态，成功返回OK
 */
status_t serialModuleInit();

/**
 * @brief 串口模块反初始化函数
 * 
 * 该函数用于反初始化串口模块，释放相关资源。
 * 
 * @return status_t 返回操作状态，OK表示成功
 */
status_t serialModuleUnInit();

/**
 * @brief 串口开关模式配置发生改变
 * 
 * 该函数串口开关模式配置发生改变，通知线程排序进行处理
 * 
 * @return status_t 返回操作状态，OK表示成功
 */
status_t imSerialModeChange(int32_t enableMode);

#ifdef __cplusplus
}
#endif

#endif
