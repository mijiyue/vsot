#ifndef PUSH_XML_API_H
#define PUSH_XML_API_H

#include "expat.h"  /* XML */

#ifdef  __cplusplus
extern "C" {
#endif
#define PUSH_XML_URL_PATH       "/xmlService"
#define PUSH_XML_EVENT           "PUSH_XML_EVENT"

typedef enum
{
    PUSH_XML_SOURCE_NONE = 0,
    PUSH_XML_SOURCE_HTTP,
    PUSH_XML_SOURCE_SIP,
}pushXmlSource_e;

typedef enum {
     XML_HTTP_POST = 0, //榛樿post
     XML_HTTP_GET, 
     XML_HTTP_PUT,
}xmlHttpType_e;

typedef union
{
    struct
    {
        int32_t socket;
        char *urlPath;
    }http;

    struct
    {
        int32_t line;
        char *number;
    }sip;

}pushXmlSourceInfo_t;

typedef struct
{
    pushXmlSource_e source;
    pushXmlSourceInfo_t info;
    char *data;         /* http post数据内容 */
}pushXmlHttpPost_t;

typedef enum {
     PUSH_XML_BEEP = 0, 
     PUSH_XML_KEY,
}pushXmlEventType_e;

/* pushXml上报事件结构体 */
typedef struct{
     pushXmlEventType_e pushXmlEventType; /* 事件类型 */
     char keyName[24];                    /* 按键名称 */
}pushXmlEvent_t;

typedef struct xmlExecuteCmd
{
    char *cmd;
    VOIDFUNCPTR executeFunc;
    bool_t needReboot;
}xmlExecuteCmd_t;

typedef struct 
{
    pushXmlSource_e source;
    pushXmlSourceInfo_t info;
    char *id;
    char *cmd;
    bool_t noResponse;
    char *result;
}pushXmlCbInfo_t;

/* 发送http头的回调函数 */
typedef status_t (*pushXmlHttpSendMsgHeaderCb)(int socket, char *pResponseLine,  char *pContentType, char *pContentLength, char *pExtra);
/* 发送http的body的回调函数 */
typedef status_t (*pushXmlHttpSendMsgBodyCb)(int socket, char *pBody, int pBodyLen);
/* 处理ExecuteItem的回调函数 */
typedef status_t (*pushXmlExecuteProcessPtr)(char *item, char **retBuf, pushXmlCbInfo_t *info);

/**
 * @brief pushXml对httpPost进行处理并响应处理结果
 * @param postWithSock 需要处理的数据
 * @return OK/ERROR 
 */
status_t pushXmlConfigProcess(pushXmlHttpPost_t *postWithSock);

/**
 * @brief 设置pushXml下系统信息标识符
 * @param ncName 系统信息标识符
 * @return void
 */
void pushXmlInfoNcNameSet(char *ncName);

/**
 * @brief 设置pushXml下的配置的名字
 * @param sysNcName 配置的名字
 * @return void
 */
void pushXmlSysNcNameSet(char *sysNcName);

/**
  *@brief 向pushXml注册回调函数
  *@param httpSendMsgHeader 发送http头的函数
  *@param httpSendMsgBody   发送http的body的函数
  *@return 无
  */
void pushXmlCbRegister(pushXmlHttpSendMsgHeaderCb httpSendMsgHeader, pushXmlHttpSendMsgBodyCb httpSendMsgBody);

/** 
 * @brief 注册处理execute的回调函数
 * @param func 回调函数
 */
void pushXmlExecuteProcessCbRegister(pushXmlExecuteProcessPtr func);

void pushXmlExecuteProcessCbUnregister(pushXmlExecuteProcessPtr func);

/**
 * @brief 回调数据拷贝
 * @param cbInfo 回调数据
 * @return 拷贝后的数据
 */
pushXmlCbInfo_t *pushXmlCbInfoCopy(pushXmlCbInfo_t *cbInfo);

/**
 * @brief 回调数据释放
 * @param cbInfo 回调数据
 * @return 无
 */
void pushXmlCbInfoDestroy(pushXmlCbInfo_t *cbInfo);

/**
 * @brief execute消息回复 （目前只支持sip message）
 * @param info 回调数据 
 * @return OK/ERROR
 */
status_t pushXmlExecuteResponse(pushXmlCbInfo_t *info);

#ifdef  __cplusplus
}
#endif

#endif /* PUSH_XML_API_H */

