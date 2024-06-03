/**
 *@file  curlService.h
 *
 *@brief 实现curl多实例服务
 *
 *@author chenying 2016-4-22
 */
#ifndef _CURL_SERVICE_H_
#define _CURL_SERVICE_H_

#include "coreBaseTypes.h"
/*#include "coreBaseDefs.h"*/
#include "curl/curl.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    CURL_URL_SET_ERROR = -1, 
    CURL_URL_SET_OK = 0,
    CURL_URL_SET_USER = 1, /*解析出用户名和密码*/
    
}curlUrlSetResult_e;

typedef struct curlClient curlClient_t;
    
typedef void (*CURLFINISHFUNC)(curlClient_t *curlClient, CURLcode curlCode);
typedef void (*curlClientUserCb)(void *handle, long rspCode, curlClient_t *curlClient);

typedef void (*curlClientGetNetInfoCb)(const char *srcIp, const char *dstIp, uint16_t srcPort, uint16_t dstPort);
typedef bool_t (*curlClientCheckPauseCb)(bool_t currentstate);

typedef struct
{
    CURLFINISHFUNC userFinishCb;
    curlClientCheckPauseCb checkPauseCb;
}curlClientUserParam_t;

struct curlClient
{
  CURL *curl;
  CURLFINISHFUNC resultCb;
  int32_t socketFd;
  CURLcode curlCode;
  int32_t *progress;
  curlClientUserCb userCb;
  void *userHandle;
  struct curl_slist *headerList;
  struct curl_slist *resolveList;
  curl_mime *mimeForm;
  bool_t connected;
  bool_t pausing;
  curlClientGetNetInfoCb getNetInfoCb; /**<获取数据传输使用的ip端口*/
  curlClientCheckPauseCb checkPauseCb;
  char *data;     /**< 缓存的数据 */
  int32_t dataLen;    /**< 缓存数据的实际字节数 */
  int32_t dataSize;   /**< 缓存数据的最大字节数 */
};

void curlSerivceInit();
void curlSerivceUninit();
curlClient_t *curlClientNew();
void curlClientSetFinishFunc(curlClient_t *curlClient, CURLFINISHFUNC finishFunc, int32_t userData);

/**
 * @brief 设置用户定义的回调函数给curlClient
 * @param curlClient 要设置的 curlClient对象
 * @param userCb 用户定义的回调
 * @parma handle userCb回调的handle，以便于传参
 * @return OK/ERROR
 */
status_t curlClientSetUserCb(curlClient_t *curlClient, curlClientUserCb userCb, void *handle);

void curlClientSetProgress(curlClient_t *curlClient, int32_t *progress);
void curlClientPerform(curlClient_t *curlClient);
void curlClientDelete(curlClient_t *curlClient);
void curlClientFree(curlClient_t *curlClient);

/**
 * @brief 设置url，先做dns解析，再交给curl，因为curl库在解析dns的过程中，
          有可能阻塞，导致其它需要利用curl的操作也被阻塞. 
 * @param curlClient 需要设置url的client
 * @param url 要打开的curl
 * @return 解析成功，失败或者成功并带用户名
 */
curlUrlSetResult_e curlClientUrlSet(curlClient_t *curlClient, const char *url);


#ifdef __cplusplus
}
#endif

#endif 


