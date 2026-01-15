#ifndef _SERIAL_API_H_
#define _SERIAL_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "osaSocket.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define IM_SERIAL_MODE_HTTP "http://"
#define IM_SERIAL_MODE_TCP "tcp://"
#define IM_SERIAL_MODE_UDP "udp://"

typedef enum
{
    IM_SERIAL_EVENT_TIMER = 0,    /*定时器超时*/
    IM_SERIAL_EVENT_SEND_BY_UDP,  /*发送udp消息*/
    IM_SERIAL_EVENT_SEND_BY_TCP,  /*发送tcp消息*/
    IM_SERIAL_EVENT_SEND_BY_HTTP,    /*发送Http消息*/
    IM_SERIAL_EVENT_CONFIG_CHANGE, /*配置发生改变*/

}imSerialEventType_e;

typedef enum
{
    IM_SERIAL_SEND_BY_INVALID = -1,
    IM_SERIAL_SEND_BY_UDP = 0,
    IM_SERIAL_SEND_BY_TCP,
    IM_SERIAL_SEND_BY_HTTP,
}imSerialSendMode_e;

typedef struct 
{
    char ipStr[SOCK_IP_MAX_LEN];
    int32_t port;
    char *data;
    int32_t dataLen;

}imSerialSendInfo_t;

typedef enum
{
    VSOT_SERIAL_TYPE_INVILD = -1,
    VSOT_SERIAL_TYPE_DISABLE = 0,
    VSOT_SERIAL_TYPE_TRANSPARENT,
    VSOT_SERIAL_TYPE_REVERSE_TRANSPARENT,
    VSOT_SERIAL_TYPE_REVERSE_TRAN_AND_TRAN,
    VSOT_SERIAL_TYPE_MAX,

}vSotSerialType_e;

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
    IM_SERIAL_WRITE_URL_CHANGED,

}imSerialConfigChange_e;

typedef struct
{
    imSerialConfigChange_e configMode;
    vSotSerialType_e enableMode;
}imSerialConfigInfo_t;

typedef struct
{
    imSerialEventType_e event;
    union
    {
        imSerialSendInfo_t info; /*udp或tcp发送信息*/
        imSerialHttpInfo_t httpInfo;
        imSerialConfigInfo_t configChange; /*配置文件改变*/
    }u;
}imSerialMsg_t;

typedef status_t (*serialBaudRateSetFuncPtr)(int32_t baudRate);
typedef status_t (*serialEnableFuncPtr)(int32_t enable);
typedef status_t (*serialGetReadDataWithWaitFuncPtr)(char **data, int32_t *dataLen);
typedef status_t (*serialReadDataFreeFuncPtr)(char **data);
typedef status_t (*serialWriteDataFuncPtr)(char *data, int32_t len);

typedef struct
{   
    serialBaudRateSetFuncPtr baudRateSetFunc;
    serialEnableFuncPtr enableFunc;
    serialGetReadDataWithWaitFuncPtr getReadDataWithWaitFunc;
    serialReadDataFreeFuncPtr readDataFreeFunc;
    serialWriteDataFuncPtr writeDataFunc;

}serialRegiseter_t;

/**
 * @brief 注册串口波特率设置函数
 * @param func 串口波特率设置函数指针
 */
void serialSetFuncRegister(serialRegiseter_t *func);

/**
 * @brief 设置串口波特率
 * 
 * @param baudRate 要设置的波特率值
 * @return status_t 返回操作状态，ERROR表示失败
 */
status_t serialBaudRateSet(vSotSerialType_e baudRate);

/**
 * @brief 设置串口使能状态
 *
 * 通过调用全局函数指针 `gSerialBaudRateSetFuncPtr` 中的 `enableSet` 方法，设置串口的使能状态。
 *
 * @param enable 使能标志，1 表示启用，0 表示禁用
 * @return status_t 返回操作状态，成功返回 OK，失败返回 ERROR
 */
status_t serialEnableSet(int32_t enable);

/**
 * @brief 初始化串口模块
 * 
 * 该函数用于完成串口模块的初始化工作，初始化完成后会打印日志信息。
 * 
 * @return status_t 返回操作状态，成功返回OK
 */
status_t serialModuleInit();

/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
status_t imSerialMsgSend(imSerialMsg_t *msg);

/**
 * @brief 串口模块反初始化函数
 * 
 * 该函数用于反初始化串口模块，释放相关资源。
 * 
 * @return status_t 返回操作状态，OK表示成功
 */
status_t serialModuleUnInit();

/**
 * @brief 更改串口模式
 *
 * @param enableMode 串口到服务器通信的启用状态
 * @param serverToSerialEnable 服务器到串口通信的启用状态
 * @return status_t 返回操作状态，成功返回OK，失败返回错误码
 */
status_t imSerialModeChange(int32_t enableMode, int32_t serverToSerialEnable);

/**
 * @brief 串口写入URL变更
 *
 * @return status_t 返回操作状态，成功返回OK，失败返回错误码
 */
status_t imSerialWriteUrlChange();

/**
 * @brief 处理串口读取数据的函数
 * 
 * 该函数用于处理从串口读取的数据，并进行相应的处理逻辑。
 * 
 * @return status_t 返回操作状态，OK表示成功，ERROR表示失败
 */
status_t imSerialReadProcess();

/**
 * @brief 停止串行任务
 *
 * 该函数用于停止当前运行的串行读取任务。如果任务正在运行（gSerialReadTaskId > 0），
 * 则会删除任务并将任务ID重置为-1。
 *
 * @return status_t 返回操作状态，成功时返回OK。
 */
status_t imSerialTaskStop();

/**
 * @brief 停止串口写入任务
 *
 * 该函数用于停止当前运行的串口写入任务。如果任务正在运行（gSerialWriteTaskId > 0），
 * 则会删除任务并将任务ID重置为-1。
 *
 * @return status_t 返回操作状态，成功时返回OK。
 */
status_t imSerialWriteTaskStop();

/**
 * @brief 处理串口发送信息
 *
 * 该函数用于处理串口发送的数据，包括内存分配、数据拷贝和定时器设置。
 *
 * @param data 指向待发送数据的指针
 * @param dataLen 待发送数据的长度
 * @return status_t 返回操作状态，OK表示成功，ERROR表示失败
 * @throws 无显式抛出异常，但可能因内存分配失败返回ERROR
 */
status_t imSerialSendInfoProcess(char *data, int32_t dataLen);

#ifdef __cplusplus
}
#endif

#endif
