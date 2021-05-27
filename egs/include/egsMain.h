/**
 * @file egsMain.h
 * @brief EGS 主处理模块头文件定义
 * @author Candy 2020-03-30
 */

#ifndef _EGS_MAIN_API_H
#define _EGS_MAIN_API_H

#include "coreBaseTypes.h"
#include "storageApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EGS_TASK_NAME            "egsTask"
#define EGS_TASK_PRIORITY        104
#define EGS_TASK_STACK_SIZE      64*1024
#define EGS_MSG_NUM_MAX          32
#define EGS_DTMF_INPUT_TIMEOUT  (5*1000) /*单位毫秒*/
#define EGS_CARD_EXPORT           "/cgi-bin/egsCard"
#define EGS_PWD_EXPORT            "/cgi-bin/egsPwd"
#define ESG_TIME_PROFILE_EXPORT   "/cgi-bin/egsTimeProfile"
#define ESG_LOG_EXPORT            "/cgi-bin/egslog"


#define EGS_CHAN_LOCAL_INPUT     -1
/**
 * @brief egs收到的事件类型
 */
typedef enum
{
    EGS_EVENT_TIMER = 0,      /*定时器超时*/
    EGS_EVENT_DTMF_RECV,      /*收到DTMF*/
    EGS_EVENT_URI_RECV,       /*收到ActiveUri*/
    EGS_EVENT_CALL_CHANGED,   /*收到通话状态变化的事件*/
    EGS_EVENT_CARD_RECV,      /*收到刷卡事件*/
    EGS_EVENT_RELAY_OPEN,     /*收到开门事件*/
    EGS_EVENT_RELAY_CLOSE,    /*收到关门事件*/
    
}egsEventType_e;

/**
 * @brief 定时器的类型
 */
typedef enum
{
    EGS_TIMER_DTMF_LOCAL,
    EGS_TIMER_DTMF_REMOTE,
    EGS_TIMER_RELAY_OPEN1,
    EGS_TIMER_RELAY_OPEN2,
    
}egsTimerType_e;

/**
 * @brief callChanged事件信息
 */
typedef struct
{
    int32_t chan;
    cfmCallState_e state;
    
}egsCallEvent_t;

/**
 * @brief 定时器超时
 */
typedef struct
{
    egsTimerType_e type;  /*定时器的类型*/
    
}egsTimerEvent_t;

/**
 * @brief 刷卡事件
 */
typedef struct
{
    int32_t index;
    char cardId[EGS_CARD_ID_MAX_LEN];
    
}egsCardEvent_t;

/**
 * @brief egs接收事件的参数定义 
 */
typedef struct
{
    egsEventType_e event;   /*egs收到的事件类型*/

    union
    {
        egsTimerEvent_t timerExpire;       /*定时器超时*/
        egsDtmfRecvInfo_t dtmfReceived;    /*收到DTMF事件*/
        egsCallEvent_t callChanged;        /*通话状态发生变化*/
        egsCardEvent_t cardRecv;           /*收到刷卡事件*/
        egsDoorOpenInfo_t openInfo;        /*收到开门事件*/
    }u;
    
}egsMsgInfo_t;

typedef struct
{
    int32_t alwaysOpen;
    int32_t alwaysIndex;
    int32_t callChan;
    uint32_t dtmfTimerId;
    char dtmfBuf[EGS_DTMF_MAX_LEN];
    char number[E164_LEN_MAX];
    uint32_t relayTimerId[EGS_RELAY_MAX];
}egsContext_t;


/**
 *@brief web导出卡信息的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query url参数
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int egsCardHttpExport(int32_t socket, const char *clientIp, char *query);

/**
 *@brief web导出密码信息的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query url参数
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int egsPwdHttpExport(int32_t socket, const char *clientIp, char *query);

/**
 *@brief web导出时间段信息的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query url参数
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int egsProfileHttpExport(int32_t socket, const char *clientIp, char *query);

/**
 *@brief web导出日志信息的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query url参数
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int32_t egsLogsHttpExport(int32_t socket, const char *clientIp, char *query);

#ifdef __cplusplus
}
#endif

#endif

