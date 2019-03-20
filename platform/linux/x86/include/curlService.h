/**
 *@file  curlService.h
 *
 *@brief 实现curl多实例服务
 *
 *@author chenying 2016-4-22
 */
#ifndef _MT_API_H_
#define _MT_API_H_

#include "osaSem.h"
#include "coreBaseTypes.h"
/*#include "coreBaseDefs.h"*/
#include <curl/curl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum curlCmdType
{
    CURL_PREFORM,       /*执行*/
    CURL_DELETE,        /*删除*/
    CURL_EXIT,          /*退出*/
}curlCmdTypeType_e;

typedef enum
{
    CURL_URL_SET_ERROR = -1, 
    CURL_URL_SET_OK = 0,
    CURL_URL_SET_USER = 1, /*解析出用户名和密码*/
    
}curlUrlSetResult_e;

typedef struct curlClient curlClient_t;
    
typedef void (*CURLFINISHFUNC)(curlClient_t *curlClient, CURLcode curlCode);
typedef void (*curlClientUserCb)(void *handle, CURLcode result);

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
  
};


typedef struct
{
    int32_t cmd;    /*perform/delete/exit */
    curlClient_t *client;  
    SEM_ID  synSem;
} curlMsg_t;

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


