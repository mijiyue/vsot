/**
 * @file  imCtiApi.h
 * @brief imCti提供的API
 * @author Shawn 2019-01-16
 */

#ifndef _IMCTI_API_H_
#define _IMCTI_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "ctiApi.h"
#include "osaSocket.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IM_EVENT_ACTIVE_URI_EVENT      "IM_EVENT_ACTIVE_URI_EVENT"
#define IM_EVENT_UART_ACTION_URI_EVENT "IM_EVENT_UART_ACTION_URI_EVENT"
#define IM_EVENT_SERIAL_UART_HTTP_EVENT "IM_EVENT_SERIAL_UART_HTTP_EVENT"
#define IM_EVENT_SERIAL_UART_HTTP_SEND_EVENT  "IM_EVENT_SERIAL_UART_HTTP_SEND_EVENT"
#define IM_EVENT_UART_URL_CHANGE_EVENT "IM_EVENT_UART_URL_CHANGE_EVENT"

#define IM_CTI_SERIAL_MODE_HTTP "http://"
#define IM_CTI_SERIAL_MODE_TCP "tcp://"
#define IM_CTI_SERIAL_MODE_UDP "udp://"
typedef enum
{
    IM_CTI_SERIAL_INVILD = -1,
    IM_CTI_SERIAL_HTTP = 0,
    IM_CTI_SERIAL_TCP,
    IM_CTI_SERIAL_UDP,
    IM_CTI_SERIAL_MAX,
}imCtiSerialMode_e;

typedef struct 
{
    imCtiSerialMode_e type;
    char url[URL_LEN_MAX];
    char ipStr[SOCK_IP_MAX_LEN];
    int32_t port;
    char *data;
    int32_t dataLen;

}imCtiSerialSendInfo_t;


typedef struct
{
    char *uriString;
}imCtiUriRecvInfo_t;

status_t imCtiInit();
status_t imCtiUninit();

/*egs模块注册函数 */
activeUriErr_e imCtiEgsOpen(imCtiUriRecvInfo_t *recvInfo);

status_t imCtiRelayStatus(int32_t relay);

status_t imCtiEnableDoorSensorGet(int32_t relay);

status_t imCtiDoorSensorStatus(int32_t relay);

typedef activeUriErr_e (*imCtiEgsOpenCb)(imCtiUriRecvInfo_t *recvInfo);

typedef status_t (*imCtiRelayStatusCb)(int32_t relay);

typedef status_t (*imCtiEnableDoorSensorGetCb)(int32_t relay);

typedef status_t (*imCtiDoorSensorStatusCb)(int32_t relay);

typedef struct 
{
    imCtiEgsOpenCb      egsOpenCb;
    imCtiRelayStatusCb  relayStatusCb;
    imCtiEnableDoorSensorGetCb doorSensorGetCb;
    imCtiDoorSensorStatusCb    sensorStatusCb;
    
}imCtiGetCbRegister_t;

status_t propImCtiGetRegisterCb(imCtiGetCbRegister_t *imCtiCbRegister);

/*output 模块注册函数*/
activeUriErr_e imCtiOutputTrigger(char* message);

/**
* @brief 
*/
typedef int32_t (*imCtiOutputTriggerCb)(char* message);

status_t imCtiOutputTriggerRegisterCb(imCtiOutputTriggerCb cb);

typedef status_t (*imCtiSerialSendByModeFuncPtr)(imCtiSerialSendInfo_t* info);

/**
 * @brief 注册串口发送模式回调函数
 * 
 * @param func 串口发送模式回调函数指针
 * @return status_t 返回状态码
 */
status_t imCtiSerialSendByModeFuncRegisterCb(imCtiSerialSendByModeFuncPtr func);

/**
 * @brief 根据串口模式发送数据
 * 
 * @param type 串口模式类型
 * @param data 要发送的数据
 * @return status_t 返回执行状态，成功返回OK，失败返回ERROR
 */
status_t imCtiSerialSendByMode(imCtiSerialSendInfo_t* info);

bool_t imCtiSerialIsRegister();

#ifdef __cplusplus
}
#endif

#endif

