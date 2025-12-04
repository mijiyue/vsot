/**
 * @file  imCtiActionUrl.h
 * @brief imCti action url提供的API
 * @author Shawn 2019-01-16
 */

#ifndef _IMCTI_ACTIONURL_H_
#define _IMCTI_ACTIONURL_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "curlService.h"
#include "ctiApi.h"
#include "tamperApi.h"
#include "imCtiApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IMCTI_ACTION_URL_TASK_NAME            "imCtiActionUrlTask"
#define IMCTI_ACTION_URL_TASK_PRIORITY        104
#define IMCTI_ACTION_URL_TASK_STACK_SIZE      64*1024
#define IMCTI_ACTION_URL_RELAY_LOG_NUMS       10


typedef enum
{
    VSOT_ACTION_URL_NONE = -1,
    VSOT_ACTION_URL_INPUT1 = 0,
    VSOT_ACTION_URL_INPUT2,
    VSOT_ACTION_URL_INPUT3,
    VSOT_ACTION_URL_RST_INPUT1,
    VSOT_ACTION_URL_RST_INPUT2,
    VSOT_ACTION_URL_RST_INPUT3,
    VSOT_ACTION_URL_OUTPUT1,
    VSOT_ACTION_URL_OUTPUT2,
    VSOT_ACTION_URL_RST_OUTPUT1,
    VSOT_ACTION_URL_RST_OUTPUT2,
    VSOT_ACTION_URL_TAMPER,
    VSOT_ACTION_URL_RST_TAMPER,
    VSOT_ACTION_URL_SENSOR1,
    VSOT_ACTION_URL_SENSOR2,
    VSOT_ACTION_URL_FORCE_OPEN_SENSOR1,     //sensor检测到非法开门
    VSOT_ACTION_URL_FORCE_OPEN_SENSOR2, 
    VSOT_ACTION_URL_RST_SENSOR1,
    VSOT_ACTION_URL_RST_SENSOR2,
    VSOT_ACTION_URL_UART,
    VSOT_ACTION_URL_NOISE,
    VSOT_ACTION_URL_VMD,
    VSOT_ACTION_URL_PERSON_DETECT,
    VSOT_ACTION_URL_KEYWORD,
    VSOT_ACTION_URL_ECHO,
    VSOT_ACTION_URL_MAX,
    
}imCtiActionUrlType_e;

typedef enum
{
    ACTION_URL_INPUT_1 = 1,
    ACTION_URL_INPUT_2 = 2,
    ACTION_URL_INPUT_3 = 3,
}imCtiInputId_e;

typedef enum
{
    ACTION_URL_OUTPUT_1 = 1,
    ACTION_URL_OUTPUT_2 = 2,
        
}imCtiOutputId_e;

typedef enum
{
    ACTION_URL_DOORSENSOR_1 = 1,
    ACTION_URL_DOORSENSOR_2 = 2,
        
}imCtiDoorsensorId_e;

typedef enum
{
    RELAY_STATUS_INVALID = 0,
    RELAY_STATUS_OPEN,
    RELAY_STATUS_CLOSE,
    RELAY_STATUS_NOT_CLOSE,
}imCtiRelayStatus_e;

typedef enum
{
    EGS_SELF_CHECK_INVALID = 0,
    EGS_SELF_CHECK_SUCCESS,
    EGS_SELF_CHECK_FAIL,
    EGS_SELF_CHECK_FORCE_DISMANTLE,
    EGS_SELF_CHECK_NORMAL,
}imCtiEgsRunningStatus_e;


typedef struct
{
    ctiActionUrlCommonEvent_e eventType;
    char url[URL_LEN_MAX];
    char *data;
    int32_t dataLen;
    curlClientUserCb resultNotify;
    char *contentType;
    int32_t index;
}imCtiAlarmReportMsg_t;

typedef struct
{
    imCtiOutputId_e index;
    imCtiRelayStatus_e relayStatus;
}imCtiRelayStatusReportMsg_t;


/*
* @brief 负责将action 事件发送给cti线程
* @param type action url的类型
* @return 无
*/
void imCtiActionUrlMsgSendByType(imCtiActionUrlType_e type, int32_t outputMode);

/*
* @brief 查找列表中指定类型的数目
* @param eventType : 事件类型
* @param maxNum : 最大数目
* @return 若查找结果大于等于最大数目，返回列表中第一次出现该类型的节点指针并将改节点从列表中删除，否则返回NULL
*/
imCtiAlarmReportMsg_t *imCtiActionUrlFindItemMaxNumInList(ctiActionUrlCommonEvent_e eventType, int32_t maxNum);

/*
* @brief 匹配列表中指定类型的指定条目
* @param eventType : 指定类型
* @param maxNum : 指定条目
* @return 若匹配成功，返回列表中该类型的节点指针并将改节点从列表中删除，否则返回NULL
*/
imCtiAlarmReportMsg_t *imCtiActionUrlMatchMsgInList(ctiActionUrlCommonEvent_e eventType, int32_t index);

status_t imCtiActionUrlAlarmEventListAdd(imCtiAlarmReportMsg_t *alarmReportMsg);

void imCtiActionUrlAlarmReport(imCtiActionUrlType_e type, ctiActionUrlCommonEvent_e event, void * data);

void imCtiActionUrlAlarmMsgFree(imCtiAlarmReportMsg_t *alarmMsg);

char *imCtiActionUrlAlarmMsgJsonGet(ctiActionUrlCommonEvent_e type, void * data);

void imCtiActionUrlAlarmMsgReport(void);

status_t imCtiActionUrlInit();

status_t imCtiActionUrlUninit();

void imCtiActionUrlUartAlarmReport(imCtiActionUrlType_e type, ctiActionUrlCommonEvent_e event, void * data, int32_t dataLen);

#ifdef __cplusplus
}
#endif

#endif

