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

#define MAX_IMCTI_URL_LEN      256 /*action url输入长度增加到256.task:T4843*/ 

#define IM_EVENT_ACTIVE_URI_EVENT      "IM_EVENT_ACTIVE_URI_EVENT"
#define IM_EVENT_UART_ACTION_URI_EVENT "IM_EVENT_UART_ACTION_URI_EVENT"
#define IM_EVENT_SERIAL_UART_HTTP_EVENT "IM_EVENT_SERIAL_UART_HTTP_EVENT"
#define IM_EVENT_SERIAL_UART_HTTP_SEND_EVENT  "IM_EVENT_SERIAL_UART_HTTP_SEND_EVENT"
#define IM_EVENT_UART_URL_CHANGE_EVENT "IM_EVENT_UART_URL_CHANGE_EVENT"
#define IM_EVENT_ECHO_ACTION_URI_EVENT "IM_EVENT_ECHO_ACTION_URI_EVENT"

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

#ifdef __cplusplus
}
#endif

#endif

