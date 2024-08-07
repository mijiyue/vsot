#ifndef H_DNS_CACHE_API
#define H_DNS_CACHE_API

#include "coreBaseTypes.h"
#include "osaResolv.h"
#include "ulist.h"
#ifdef __cplusplus
extern "C" {
#endif


typedef void (*dnsCacheChangedFuncPtr)(const char *name, queryType_e type, queryIPMode_e ipMode, void *handle);

/**
 @brief 添加一个域名缓存并关注此域名映射地址的改变
 @param name 域名，type为srv时，此域名需要包含协议和传输类型，例如: _sip._udp.example.org
 @param type 域名解析类型；例如: naptr/srv/address
 @param ipMode 应用关注域名特定ip类型的改变；例如: IPv4/IPv6/Both
 @param cb 域名映射改变后，通知应用的回调函数
 @param handle 应用提供的回调参数，当域名映射改变时，通知应用时，回调函数传递的参数
 @param answer 域名name在type和ipMode模式下解析获得的所有结果
 @return 成功返回一个唯一ID (application care id)（应用可以保存此id，在删除时可以通过此ID删除关注）; >0:成功 -1:失败
*/
int32_t dnsCacheAdd(const char *name, queryType_e type, queryIPMode_e ipMode, dnsCacheChangedFuncPtr cb, void *handle, resolvInfo_t *resolvInfo);

/**
 @brief 删除一个域名缓存并取消关注
 @param name 域名，type为srv时，此域名需要包含协议和传输类型，例如: _sip._udp.example.org
 @param type 域名解析类型；例如: naptr/srv/address
 @param ipMode 应用关注域名特定ip类型的改变；例如: IPv4/IPv6/Both
 @param cb 域名映射改变后，通知应用的回调函数
 @param handle 应用提供的回调参数，当域名映射改变时，通知应用时，回调函数传递的参数
 @return OK/ERROR
*/
status_t dnsCacheDel(const char *name, queryType_e type, queryIPMode_e ipMode, dnsCacheChangedFuncPtr cb, void *handle);

/**
 @brief 使用dnsCacheAdd返回的唯一ID删除一个域名缓存并取消关注
 @param uniqueId 应用关注域名时，缓存模块返回给应用的那个唯一Id
 @return OK/ERROR
*/
status_t dnsCacheDelById(int32_t uniqueId);


/**
 @brief 从缓存dns中解析域名对应地址信息；
 @param name 域名，type为srv时，此域名需要包含协议和传输类型，例如: _sip._udp.example.org
 @param type 域名解析类型；例如: naptr/srv/address
 @param ipMode 应用关注域名特定ip类型的改变；例如: IPv4/IPv6/Both
 @return 结果以hostInfo_t *列表返回，和osaGetHostByName返回结果一样；需要调用者用手动释放链表
*/
ulist_t *dnsCacheResolve(const char *name, queryType_e type, queryIPMode_e ipMode);

/* dnsCache自己解析域名返回结果后只做更新 */
status_t dnsCacheUpdate(const char *name, queryType_e type, ulist_t *resAnswerList);
int32_t dnsCacheAddWithAnswerList(const char *name, queryType_e type, queryIPMode_e ipMode, dnsCacheChangedFuncPtr cb, void *handle, ulist_t *answerList);

void dnsCacheInit();
void dnsCacheUninit();

#ifdef __cplusplus
}
#endif

#endif
