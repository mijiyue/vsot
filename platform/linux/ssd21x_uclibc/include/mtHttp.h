/**
 * @file mtHttp.h
 * @brief 关于http的POST/GET请求 和 对POST/GET请求处理 的相关定义
 *
 * @Author diablo
 * @Date 2015-08-28
 */

#ifndef __MT_HTTP_H
#define __MT_HTTP_H

#ifdef  __cplusplus
extern "C" {
#endif


#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "osaSocket.h"

typedef enum
{
    MT_HTTP_GET_SYNC_AUTO_RSP = 0,
    MT_HTTP_GET_SYNC_SELF_RSP,
    MT_HTTP_GET_ASYNC,
}mtHttpGetType_e;

typedef enum
{
    MT_HTTP_POST_SYNC_AUTO_RSP = 0,   /* 0 同步自动关闭,产品不用发post回复 */
    MT_HTTP_POST_SYNC_SELF_RSP,       /* 1 同步不关闭,需要产品发post回复 */
    MT_HTTP_POST_ASYNC,               /* 2 异步通知关闭,产品需要调用平台api mtHttpCloseSocket关闭socket*/
}mtHttpPostType_e;

/**
 *@brief type0类型的http GET处理函数
 *@param url "http://IP:Port" IP为请求发起者的IP，若获取对方IP失败，IP为本机的IP。Port若为80则url为"http://IP"
 *@param queryString example: 若发起的activeURL为 http://172.16.0.10/cgi-bin/ConfigManApp?key=SPEAKER;000;ENTER queryString为"key=SPEAKER;000;ENTER"
 *@param messageType "text/html"
 *@param messageBody 向此地址回填内容
 *@param bodyBufferLen messageBody长度
 *@return messageLen 回填到messageBody的内容的长度
 */
typedef int (*httpGetFuncType0)(char *url,char *queryString, char *messageType, char *messageBody, int bodyBufferLen);
/**
 *@brief type1类型的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query example: 若发起的activeURL为 http://172.16.0.10/cgi-bin/ConfigManApp?key=SPEAKER;000;ENTER query为"key=SPEAKER;000;ENTER"
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
typedef int (*httpGetFuncType1)(int socket, int clientIp, char *query);

/**
 *@brief mtAddHttpGetFuncWithAuth需要认证的回调函数，支持注册自定义认证方式
 *@param userName 用户名
 *@param password 密码
 *@return 认证结果 OK:认证通过，ERROR:认证失败
 */
typedef status_t (*cgiHttpAuthCb)(const char *userName, const char *password);

/**
 *@brief 添加http协议Get请求的处理函数
 *@param clientIp 有效IP值只接受某个IP发来的GET请求 IP为null表示全部接受 IP为""表示不接受任何IP的
 *@param cgiName 指定cgiName
 *@param cgiProcessFunc 对应cgiName的GET处理函数
 *@param type type为0，cgiProcessFunc函数类型为httpGetFuncType0；type为1，cgiProcessFunc函数类型为httpGetFuncType1
 *@return OK/ERROR
 */
status_t mtAddHttpGetFunc(const char *clientIp, const char *cgiName, FUNCPTR cgiProcessFunc, mtHttpGetType_e type);

/**
 *@brief 添加http协议Get请求的处理函数,并指定认证方式是否需要独立认证
 *@param clientIp 有效IP值只接受某个IP发来的GET请求 IP为null表示全部接受 IP为""表示不接受任何IP的
 *@param cgiName 指定cgiName
 *@param cgiProcessFunc 对应cgiName的GET处理函数
 *@param type type为0，cgiProcessFunc函数类型为httpGetFuncType0；type为1，cgiProcessFunc函数类型为httpGetFuncType1
 *@param customAuth 是否需要独立认证
 *@param cgiHttpAuthFunc 认证的回调函数，支持注册自定义认证方式
 *@return OK/ERROR
 */
status_t mtAddHttpGetFuncWithAuth(const char *clientIp, const char *cgiName, FUNCPTR cgiProcessFunc, mtHttpGetType_e type, bool_t customAuth, cgiHttpAuthCb cgiHttpAuthFunc);

/**
 *@brief 对特定cgiName的请求，判断其是否需要独立认证，结果回填参数customAuth，并进行认证，返回认证结果
 *@param cgiName 指定cgiName
 *@param userName 用户名
 *@param password 密码
 *@param customAuth 判断其是否需要独立认证
 *@return OK/ERROR 认证结果
 */
status_t mtHttpProcessCustomAuthByRequestMethod(const char *cgiName, const char *userName, const char *password, const char *requestMethod, bool_t *customAuth);

/**
 *@brief 移除http协议Get请求的处理函数，当所有参数全部匹配才会移除成功，否则失败
 *@param clientIp 注册时的clientIp，可以为NULL
 *@param cgiName 注册时的cgiName
 *@param cgiProcessFunc 注册时的GET处理函数
 *@param type 注册时指定的函数类型
 *@return OK/ERROR
 */
status_t mtRemoveHttpGetFunc(const char *clientIp, const char *cgiName, int type);
/**
 *@brief 添加http协议Get请求的处理函数
 *@param clientIp 有效IP值只接受某个IP发来的GET请求 IP为NULL表示全部接受 IP为""表示不接受任何IP的请求
 *@param cgiName 指定cgiName
 *@param cgiProcessFunc 对应cgiName的GET处理函数 函数类型为type0
 *@return OK/ERROR
 */
status_t mtHttpGetCgiRegister(const char *clientIp, const char *cgiName, FUNCPTR processFunc);
/**
 *@brief 移除http协议Get请求的处理函数，当所有参数全部匹配才会移除成功，否则失败
 *@param clientIp 注册时的clientIp，可以为NULL
 *@param cgiName 注册时的cgiName
 *@param cgiProcessFunc 注册时的GET处理函数
 *@return OK/ERROR
 */
 
status_t mtHttpGetCgiUnRegister(const char *clientIp, const char *cgiName);

/**
 *@brief 初始化GET请求处理列表
 */
status_t mtHttpGetListInit();
/**
 *@brief 销毁GET请求处理列表
 */
status_t mtHttpGetListUninit();

typedef struct
{
    int32_t sock;       /* http收发数据的socket */
    char *data;         /* http post数据内容 */
    char *urlPath;      /* http url除去协议前缀和ip+port一直到参数为止中间的数据 */
}mtHttpPostParam_t;

typedef status_t (*HttpPostFunc)(char *fileName, char *buf, int len);
typedef status_t (*HttpPostSockFunc)(mtHttpPostParam_t *postWithSock);

/**
 *@brief 添加http协议Post请求的处理函数，该注册只处理pushxml应用，对应的url路径为/xmlService
 *@param clientIp 有效IP值只接受某个IP发来的POST请求 IP为null表示全部接受 IP为""表示不接受任何IP的
 *@param cgiProcessFunc POST处理函数
 *@return OK/ERROR
 */
status_t mtAddHttpPostFunc(char *clientIp, HttpPostFunc func);

 
 /**
  *@brief 带连接控制的添加http协议Post请求的处理函数。注册时使用connectType来说明api的连接类型。
  *@param clientIp 有效IP值只接受某个IP发来的POST请求 IP为null表示全部接受 IP为""表示不接受任何IP的
  *@param cgiProcessFunc POST处理函数
  *@param type 表示该连接的类型，0 同步自动关闭（产品不用发post回复），1 同步不关闭（需要产品发post回复） ，2 异步通知关闭（产品需要调用平台api mtHttpCloseSocket关闭socket）
  *@return OK/ERROR
  */
 status_t mtAddHttpPostFuncWithType(char *clientIp, HttpPostFunc func, mtHttpPostType_e type);
 
 /**
  *@brief 添加http协议Post请求的处理函数
  *@param clientIp 有效IP值只接受某个IP发来的POST请求 IP为null表示全部接受 IP为""表示不接受任何IP的
  *@param cgiProcessFunc 带有socket的POST处理函数
  *@param postUrlPath 处理post请求的特定url path，只有符合url path的post才交给cgiProcessFunc处理
  *@param type 表示该连接的类型，0 同步自动关闭，1 同步不关闭 ，2 异步通知关闭
  *@return OK/ERROR
  */
status_t mtAddHttpPostSockFunc(char *clientIp, FUNCPTR cgiProcessFunc, const char *postUrlPrefix, mtHttpPostType_e connectType);

/**
 *@brief 添加http协议Post请求的处理函数,并指定认证方式是否需要独立认证
 *@param clientIp 有效IP值只接受某个IP发来的POST请求 IP为null表示全部接受 IP为""表示不接受任何IP的
 *@param cgiProcessFunc 带有socket的POST处理函数
 *@param postUrlPrefix 处理post请求的特定url path，只有符合url path的post才交给cgiProcessFunc处理
 *@param customAuth 是否需要独立认证
 *@param cgiHttpAuthFunc 认证的回调函数，支持注册自定义认证方式
 *@return OK/ERROR
 */
status_t mtAddHttpPostSockFuncWithAuth(char *clientIp, FUNCPTR cgiProcessFunc, const char *postUrlPrefix, bool_t customAuth, cgiHttpAuthCb cgiHttpAuthFunc);

/**
 *@brief 删除http协议Post请求的处理函数
 *@param func 已经添加的POST处理函数
 *@return OK/ERROR
 */
status_t mtDelHttpPostFunc(FUNCPTR func);
status_t mtDelHttpPostSockFunc(FUNCPTR func);


/**
 *@brief 添加http协议Post请求的处理函数
 *@param cgiProcessFunc POST处理函数
 *@return OK/ERROR
 */
status_t mtSetHttpPostFunc(HttpPostFunc func);
/**
 *@brief 初始化POST请求处理列表
 */
status_t mtHttpPostListInit();
/**
 *@brief 销毁POST请求处理列表
 */
status_t mtHttpPostListUninit();


typedef void (*mtHttpRespone200Func_Ptr)(int socket);
typedef void (*mtHttpResponeSendMsgHeaderFunc_Ptr)(int socket, char *pResponseLine,  char *pContentType, char *pContentLength, char *pExtra);
typedef void (*mtHttpResponeSendMsgBodyFunc_Ptr)(int socket, char *data, int dataLen);
typedef void (*mtHttpResponeNoResourceMessageFunc_Ptr)(int socket);
typedef status_t (*mtHttpGetProessHook_Ptr)(sockIpAddr_t *clientIp, int sock, char *cgiName, char *query, int *keepConnection);
typedef int (*mtHttpPostProcessHook_Ptr)(sockIpAddr_t *clientIp, char *fileName, char *data, int dataLen);
typedef int (*mtHttpPostProcessSockHook_Ptr)(sockIpAddr_t *clientIp, mtHttpPostParam_t *post, int32_t *keepConnection);
typedef void (*mtHttpCloseSocketHook_Ptr)(int sock);
typedef void (*mtHttpSendMsgBodyRequestCb)(int sock);
typedef void (*mtSendDataRequestCb)(int32_t sock, char *data);
typedef int32_t (*mtGetCttDataByFileName_ptr)(int32_t sock, mtSendDataRequestCb mtSendDataCb, char *data, int32_t len, char* name);
typedef int32_t (*mtGetCallListDataByFileName_ptr)(int32_t sock, mtSendDataRequestCb mtSendDataCb, char *callListType, char *fileExten);


/**
  *@brief mtHttp模块依赖于web的回调，需要在mtHttp初始化完成后，web初始化时注册所需回调
  *@param res200Func 回复200 OK的函数
  *@param resMsgHdrFunc 回复http头的函数
  *@param resMsgBodyFunc 回复httpBody的函数
  *@param resNoMsgFunc 出现错误时回复信息的函数
  *@return 无
  */
void mtHttpWebCbRegister(mtHttpRespone200Func_Ptr res200Func, \
                                  mtHttpResponeSendMsgHeaderFunc_Ptr resMsgHdrFunc, \
                                  mtHttpResponeSendMsgBodyFunc_Ptr resMsgBodyFunc, \
                                  mtHttpResponeNoResourceMessageFunc_Ptr resNoMsgFunc, \
                                  mtHttpCloseSocketHook_Ptr closeSockFunc);


/**
 *@brief web模块向platform注册的时候，需要调用此函数，用来获取http的get请求的处理函数
 *      用法可能像下面这样：
 *      mtHttpGetProessHook_Ptr mtHttpGetProessHook = NULL;
 *      ... GET(...)
 *      {
 *          if (NULL == mtHttpGetProessHook)
 *          {
 *              mtHttpGetProcessRegister(&mtHttpGetProessHook, \
 *                (mtHttpRespone200Func_Ptr)HTTP11_RESP_200Message, \
 *                (mtHttpResponeSendMsgHeaderFunc_Ptr)HTTP11_RESP_SendMsgHdr, \
 *                (mtHttpResponeSendMsgBodyFunc_Ptr)HTTP11_RESP_SendMsgBody, \
 *                (mtHttpResponeNoResourceMessageFunc_Ptr)HTTP11_RESP_NoResourceMessage);
 *          }
 *          if (mtHttpGetProessHook)
 *          {
 *              status_t ret = ERROR;
 *              ret = mtHttpGetProessHook(OS_SPECIFIC_GET_ADDR(p_envVar), sock, Resource, ENVIRONMENT_GetEnvironment(p_envVar, kenv_QUERY_STRING),&(p_envVar->isPersistent ))
 *              if (ret == OK)
 *                  return;
 *          }
 *          ...
 *      }
 *@param mtHttpGetProessHook 二级函数指针，回填get请求的处理函数
 *@return OK/ERROR
 */
status_t mtHttpGetProcessRegister(mtHttpGetProessHook_Ptr *mtHttpGetProessHook);

/**
 *@brief web模块向platform注册的时候，需要调用此函数，用来获取http的post请求的处理函数
 *      用法可能像下面这样：
 *      mtHttpPostProcessHook_Ptr mtHttpPostProcessHook = NULL;
 *      ... POST(...)
 *      {
 *          if (NULL == mtHttpPostProcessHook)
 *          {
 *              mtHttpPostProcessRegister(&mtHttpPostProcessHook);
 *          }
 *          if (mtHttpPostProcessHook)
 *          {
 *              int ret = -1;
 *              ret = mtHttpPostProcessHook(p_envVar->IpAddr,fileName,pDataStream,dataStreamLen);
 *              if (ret > 0)
 *              {
 *                  HTTP11_RESP_200Message(p_envVar->sock);
 *                  return;
 *              }
 *          }
 *          ...
 *      }
 *@param mtHttpPostProcessHook 二级函数指针，回填post请求的处理函数
 *@return OK/ERROR
 */
status_t mtHttpPostProcessRegister(mtHttpPostProcessHook_Ptr *mtHttpPostProcessHook);
/**
  *@brief web模块向platform注册且需要socket参数的时候，需要调用此函数，用来获取http的post请求的处理函数
  *@param mtHttpPostProcessSockHook 二级函数指针，回填post请求的处理函数
  *@return OK/ERROR
  */
status_t mtHttpPostProcessRegisterWithSock(mtHttpPostProcessSockHook_Ptr *mtHttpPostProcessSockHook);


/**
 * @brief 发起http GET请求，打开一个fd
 * @param url 发起http GET请求的url
 * @param timeout 超时时间(此函数内会阻塞timeout秒以等待服务器回复)
 * @param user 用户名
 * @param password 密码
 * @param userAgent 用户代理名称，定制请在调用处传参，不要修改curl模块
 * @return 正确返回fd，错误返回-1
 */
int mtHttpGetRequest(char *url, int connectTimeout, int totalTime, char *user, char *password, char *userAgent);

void *mtContactRetrieveFile(int *pFileLen, char *fileName);

void *mtConatctReleaseFile(void *pFile);

#define HTTP_GET_SYS_LOG_NAME "/cgi-bin/syslog"

#define HTTP_GET_CTT_CGI_NAME "/cgi-bin/phonebook"

#define HTTP_IPCT_GET_REQUEST "/cgi-bin/ipct/terminal"

#define HTTP_IPCT_LINEACCOUNT_GET_REQUEST "/cgi-bin/ipct/lineAccount"

#define HTTP_GET_CALL_LIST_CGI_NAME "/cgi-bin/callList"
/**
 *@brief web导出ctt的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query example: 若发起的activeURL为 http://172.16.0.10/cgi-bin/phonebook?type=xml query为"type=xml"
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int mtHttpGetCttData(int32_t socket, const char *clientIp, char *query);

/**
 *@brief web导出syslog的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query example: 若发起的activeURL为 http://172.16.0.10/cgi-bin/syslog?type=syslog
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int mtHttpGetSyslogData(int32_t socket, const char *clientIp, char *query);

/**
 * @brief 发送http头
 * @pram sock
 * @param pResponseLine
 * @param pContentType content信息
 * @param pContentLength content的长度
 * @param pExtra 额外信息
 */
status_t mtHttpSendMsgHeader(int32_t sock, char *pResponseLine, char *pContentType, char *pContentLength, char *pExtra);

/**
 * @brief 发送http的body
 * @param sock
 * @param pBody 要发送的数据
 * @param len 发送长度
 * @return OK/ERROR
 */
status_t mtHttpSendMsgBody(int32_t sock, char *pBody, int32_t len);

/**
 * @brief 发送http的body的回调函数
 */
status_t mtHttpSendMsgBodyCb(mtHttpSendMsgBodyRequestCb cb);


/**
 * @brief 关闭socket
 * @param sock
 * @return void
 */
void mtHttpCloseSocket(int32_t sock);

/*
 * @brief 注册生成contact CSV、VCF、XML格式的数据的函数 
 * @param func 生成contact CSV、VCF、XML格式的数据的函数 
 * @return 无
 */

void mtGetCttDataByFileNameCbRegister(mtGetCttDataByFileName_ptr func);

/*
 * @brief 通话名单的数据生成接口注册函数
 * @param func 生成通话名单数据的函数 
 * @return 无
 */
void mtRegisterGetCallListDataByFileNameCb(mtGetCallListDataByFileName_ptr func);

status_t mtHttpProcessWillCloseSocket(int32_t sock);

status_t mtHttpSendMsgDefault2xx(int32_t sock);
#ifdef  __cplusplus
}
#endif

#endif /* __MT_HTTP_H */
