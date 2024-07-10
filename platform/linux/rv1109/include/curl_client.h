/**
 *@file curl_client.h
 *@brief 封装curl库
 *@author diablo
 *@date 2015-10-22
 */
#ifndef _CURL_CLIENT_H_
#define _CURL_CLIENT_H_

#include "curl/curl.h"
#include "coreBaseTypes.h"
#include "curlService.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif

#if 0
int32_t getCurlUsed();
void setCurlUsed(int32_t value);
int32_t waitCurlReady();
#endif

/**
 * @brief curl请求方法类型
 */
typedef enum
{
    CURL_METHOD_READ = 0,
    CURL_METHOD_WIRTE,
    CURL_METHOD_DELETE,
    CURL_METHOD_POST,
    CURL_METHOD_PUT,
}curlMethod_e;


typedef size_t (*userReadFromCurlCb)(void *buf, size_t size, size_t itemLen, void* userp);
typedef size_t (*userWriteToCurlCb)(void *buf, size_t size, size_t itemLen, void* userp);

typedef enum
{
    CURL_DATA_OPERATION_BY_FD = 0,
    CURL_DATA_OPERATION_BY_CALLBACK,
    CURL_DATA_OPERATION_BY_BUFFER,
    CURL_DATA_OPERATION_NOTHING,
}curlDataOperation_e;


typedef struct
{
    userReadFromCurlCb userReadCb;
    userWriteToCurlCb userWriteCb;
    void *userReadHandle;
    void *userWriteHandle;
}curlCallBackInfo_t;

typedef struct
{
    char *name; /**<mime名字*/
    char *data; /**<mime数据*/
}curlClientMime_t;

typedef struct
{
    char *url;
    long respondCode;
    int32_t connectTimeout;
    int32_t lifeTime;
    char *user;
    char *password;
    char *userAgent;
    int32_t method;
    char *contentType;

    bool_t mutipartPost;    /**< Content-Type采用multipart/form-data类型上传数据 */
    char *postName;         /**< multipartPost下Content-Disposition字段中name属性的值 */
    char *postFileName;     /**< multipartPost下Content-Disposition字段中filename属性的值 */
    char *postData;         /**< 上传的数据 */
    int32_t postDataLen;    /**< 上传的数据长度 */
    
    bool_t waitRes;
    int32_t *progress;
    void *handle;
    char *authString;
    curlClientUserCb resultNotify;
    curlDataOperation_e operation;
    union
    {
        int32_t socketFd;
        curlCallBackInfo_t callBackInfo;
        int32_t bufferSize;     /* 缓存数据的最大字节数 */
    }u;

    ulist_t *mimeList; /**<curlClientMime_t列表*/
    curlClientGetNetInfoCb getNetInfoCb; /**<获取数据传输使用的ip端口*/
}curlClientParam_t;

CURLcode curlClientErrorCode();


/**
 * @brief 打开一个 fd, 可以 利用 curl 下载
 * @param url 要打开的curl
 * @param timeout 超时时间
 * @param user 用户名，与password参数一起使用，不要与authString参数同时存在
 * @param password 密码，与user参数一起使用，不要与authString参数同时存在
 * @param authString 用户名和密码，格式 [user name]:[password]  此项参数不要与user和password参数同时存在。
 * @param userAgent 用户代理名称，定制请在调用处传参，不要修改curl模块
 * @param progress 进度百分比 0~100，不需要获取传NULL
 * @return 正确返回fd，错误返回-1
 */
int32_t  curlClientReadOpen(const char *url, int32_t timeout, const char *user, 
    const char *password, const char *authString, const char *userAgent, int32_t *progress);
int32_t curlClientReadOpenWithParam(const char *url,int32_t timeout, const char *user, 
    const char *password, const char *authString, const char *userAgent, int32_t *progress, curlClientUserParam_t *userParam);


/**
 * @brief 打开一个 fd, 可以 利用 curl 上传
 * @param url 要打开的curl
 * @param timeout 超时时间
 * @param user 用户名
 * @param password 密码
 * @param authString 用户名和密码，格式 [user name]:[password]
 * @param userAgent 用户代理名称，定制请在调用处传参，不要修改curl模块
 * @param progress 进度百分比 0~100，不需要获取传NULL
 * @return 正确返回fd，错误返回curl的error number
 */
int32_t curlClientWriteOpen(const char *url, int32_t timeout, const char *user, 
    const char *password, const char *authString, const char *userAgent, int32_t *progress, curlClientUserParam_t *userParam);

int32_t curlClientPostOpen(const char *url,int32_t timeout, const char *user, 
    const char *password, const char *authString, const char *userAgent, int32_t *progress, char *body);


/**
 * @brief 获得远端文件的时间
 * @param url 要打开的curl
 * @param user 用户名
 * @param password 密码
 * @param pFiletime 回填unix时间戳
 * @return curl的error number
 */
int32_t  curlClientRemoteFileTimestamp(const char *url, const char *user, const char *password, long *pFiletime);

/**
 * @brief 利用curl向服务器发送一个请求，达到通知的目的，而对获取的数据不关心。
 * 该接口不关心服务器的返回值，如果需要异步等结果可以使用 curlActionInformWithCb
 * @param url 要打开的curl
 * @param connectTimeout 建立连接的超时时间，单位:秒
 * @param lifeTime 从开始建立连接起至传输结束所用最长时间，超时后会主动断开；0:表示永不超时；单位:秒
 * @param user 用户名
 * @param password 密码
 * @param userAgent 用户代理
 * @return 成功返回OK, 失败返回ERROR
 */
status_t curlActionInform(const char *url, int32_t connectTimeout, int32_t lifeTime, const char *user, const char *password, const char *userAgent);

/**
 * @brief 利用curl向服务器发送一个post请求，达到通知的目的，而对获取的数据不关心。
 * 该接口不关心服务器的返回值，如果需要异步等结果可以使用 curlActionPostWithCb
 * @param url 要打开的curl
 * @param connectTimeout 建立连接的超时时间，单位:秒
 * @param user 用户名
 * @param password 密码
 * @param userAgent 用户代理
 * @param post 携带的数据 
 * @return 成功返回OK, 失败返回ERROR
 */
status_t curlActionPost(const char *url, int32_t connectTimeout, const char *user, const char *password, const char *userAgent, char *postData);

/**
 * @brief 函数功能同curlActionInform, 只是可以传参获取服务器返回值
 * @param resultNotify 获取服务器返回值之后的回调
 * @param handle resultNotify回调的传参
 * @return OK/ERROR
 */
status_t curlActionInformWithCb(const char *url, int32_t connectTimeout, int32_t lifeTime, const char *user, const char *password, 
    const char *userAgent, curlClientUserCb resultNotify, void *handle);


/**
 * @brief 函数功能同curlActionPost, 只是可以传参获取服务器返回值
 * @param resultNotify 获取服务器返回值之后的回调
 * @param handle resultNotify回调的传参
 * @return OK/ERROR
 */
status_t curlActionPostWithCb(const char *url, int32_t connectTimeout, int32_t lifeTime, const char *user, const char *password, 
    const char *userAgent, char *postData, curlClientUserCb resultNotify, void *handle, const char *contentType);


/*废弃这个函数*/
#if 0
/**
 * @brief 直接利用curl下载文件到本地
 * @param url 要打开的curl
 * @param user 用户名
 * @param password 密码
 * @param fname 保存到本地的文件名
 * @param progress 进度百分比 0~100，不需要获取传NULL
 * @return curl的error number
 */
int32_t curlDownloadFile(const char *url, int32_t timeout, const char *user, const char *password, const char *fname, int32_t *progress);
#endif

/**
 * @brief 利用curl获取远端文件的大小
 * @param url 要打开的curl
 * @param user 用户名
 * @param password 密码
 * @return curl的error number
 */
int32_t curlGetRemoteFileSize(char *url, char * user, char * password,long *pFileSize);

/**
 * @brief 利用curl获取远端文件的大小,超时直接返回
 * @param url 要打开的curl
 * @param user 用户名
 * @param password 密码
 * @param timeout CURLOPT_TIMEOUT设置cURL允许执行的最长秒数 
 * @return curl的error number
 */
int32_t curlGetRemoteFileSizeWithTimeout(char * url, char * user, char * password, long *pFileSize, int32_t timeout);

/**
* @brief 利用curl向服务器发送请求，可设置参数获取服务器返回值和返回信息
* @param curlClientParam curl参数结构体指针
* @return OK/ERROR
*/
status_t curlClientProcess(curlClientParam_t *curlClientParam);

/**
* @brief 设置curl信任证书和设备证书
* @param curl CURL handle
* @return OK/ERROR
*/
status_t curlClientSetCert(CURL *curl);

#ifdef __cplusplus
}
#endif

#endif /* _CURL_CLIENT_H */
