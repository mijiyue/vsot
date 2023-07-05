#ifndef PUSH_XML_API_H
#define PUSH_XML_API_H

#include "expat.h"  /* XML */
#include "osaSem.h"

#ifdef  __cplusplus
extern "C" {
#endif
/* push xml http服务路径 */
#define PUSH_XML_URL_PATH       "/xmlService"

/* push xml产生的事件名称 */
#define PUSH_XML_EVENT           "PUSH_XML_EVENT"

/* xml来源 */
typedef enum
{
    PUSH_XML_SOURCE_NONE = 0,
    PUSH_XML_SOURCE_HTTP,     /* http post */
    PUSH_XML_SOURCE_SIP,      /* sip 消息 */
}pushXmlSource_e;

/**
 * @brief http的操作类型
 */
typedef enum {
     XML_HTTP_POST = 0, //默认post
     XML_HTTP_GET, 
     XML_HTTP_PUT,
}xmlHttpType_e;

typedef union
{
    struct
    {
        int32_t socket;  /* 套接字  */
        char *urlPath;   /* url地址 */
    }http;

    struct
    {
        int32_t line;    /* SIP消息所用线路（外线值） */
        char *number;    /* 远端号码 */
    }sip;

}pushXmlSourceInfo_t;

/**
 * @brief xml来源信息
 */
typedef struct
{
    pushXmlSource_e source;    /* xml来源(http/sip) */
    pushXmlSourceInfo_t info;  /* 来源信息 */
    char *data;                /* xml数据内容(待解析的内容) */
    SEM_ID syncSem;            /* 同步信号量；如果应用需要等待pushxml处理完毕，则需要创建；否则不需要创建(默认不需要) */
}pushXmlHttpPost_t;

/* 事件类型 */
typedef enum {
     PUSH_XML_BEEP = 0, /* 播放提示音 */
     PUSH_XML_KEY,      /* 按键 */
}pushXmlEventType_e;

/* pushXml上报事件结构体 */
typedef struct{
     pushXmlEventType_e pushXmlEventType; /* 事件类型 */
     char keyName[24];                    /* 按键名称(事件类型为key时可能才需要使用) */
}pushXmlEvent_t;

/* pushxml支持的execute命令参数集 */
typedef struct xmlExecuteCmd
{
    char *cmd;                   /* 支持的command名字 */
    VOIDFUNCPTR executeFunc;     /* 完成cmd对应功能的函数接口 */
    bool_t needReboot;           /* 是否需要重启 */
}xmlExecuteCmd_t;

typedef struct 
{
    pushXmlSource_e source;     /* xml来源,sip+http */
    pushXmlSourceInfo_t info;   /* 来源信息 */
    char *id;                   /* xml消息的id属性值, 用于在回复结果时返回给客户端, 以便客户端匹配请求 */
    char *cmd;                  /* 回复消息时内容值 */
    bool_t noResponse;          /* xml模块不需要回复响应数据, 一般是应用自己已经回复了响应情况 */
    char *result;               /* execute命令的执行结果 */
    bool_t isBeep;              /* 是否是提示音 */
}pushXmlCbInfo_t;

/* 发送http头的回调函数 */
typedef status_t (*pushXmlHttpSendMsgHeaderCb)(int socket, char *pResponseLine,  char *pContentType, char *pContentLength, char *pExtra);
/* 发送http的body的回调函数 */
typedef status_t (*pushXmlHttpSendMsgBodyCb)(int socket, char *pBody, int pBodyLen);
/* 处理ExecuteItem的回调函数 */
typedef status_t (*pushXmlExecuteProcessPtr)(char *item, char **retBuf, pushXmlCbInfo_t *info);

/* pushxml用于关闭http socket的接口 */
typedef status_t (*pushXmlHttpCloseSocketCb)(int32_t socket);

/* 向服务器发送post消息的回调函数 */
typedef status_t (*pushXmlSendHTTPPostCb)(const char *url, int32_t connectTimeout, const char *user, const char *password, const char *userAgent, char *postData);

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
  *@param httpCloseSocketFunc 向httpd发送关闭socket消息
  *@param sendHttpPost    发送回应消息的函数
  *@return 无
  */
void pushXmlCbRegister(pushXmlHttpSendMsgHeaderCb httpSendMsgHeader, pushXmlHttpSendMsgBodyCb httpSendMsgBody, pushXmlHttpCloseSocketCb httpCloseSocketFunc, pushXmlSendHTTPPostCb sendHttpPost);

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

/**
 * @brief push xml模块初始化
 * @return 无
 */
void pushXmlInit();

/**
 * @brief push xml模块卸载
 * @return 无
 */
void pushXmlUninit();

#ifdef  __cplusplus
}
#endif

#endif /* PUSH_XML_API_H */

