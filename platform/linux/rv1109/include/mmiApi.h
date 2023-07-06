/**
 * @file mmiApi.h
 * @brief MMI配置模块调用接口
 * @author candy 创建于 2015年5月18日
 */

#ifndef _MMI_API_H
#define _MMI_API_H

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef status_t (*webModuleInitCb)();
typedef void (*mmiGetLdapSearchCmd_ptr)(int32_t ldapIndex, char *cmd, int32_t cmdLen, char *url, int32_t urlLen);

/**
 * @brief web服务获取网页文件数据的回调接口定义；回调接口需要根据注册时的路径+relativePath找到对应文件，
 *        将数据读取填充到一个buffer中，将buffer的地址返回；并将文件大小赋值给dataBytes参数；
 */
typedef void *(*webResourceRetrieveFuncPtr)(int32_t *dataBytes, const char *relativePath);

/**
 * @brief web服务释放网页文件数据的接口；回调函数需要根据retrieve回调中的实现方式，对其返回的数据进行释放处理
 */
typedef void (*webResourceReleaseFuncPtr)(void *data);

/**
 * @brief wp模块设置配对目标的index值
 * 
 * @param index 指定的要配对的目标
 */
typedef void (*mmiWpDstIndexSetFuncPtr)(int32_t index);

/**
 * @brief 设置wp模块的配置模式.开/关
 * 
 * @param mode 要设定的模式
 */
typedef void (*mmiWpMatchModeSetFuncPtr)(int32_t mode);

/**
 * @brief 重设wp模块中对于index的配置
 * 
 * @param index 重设的目标
 */
typedef void (*mmiWpConfigResetFuncPtr)(int32_t index);

/**
 * @brief 获取当期支持的最大数量
 * 
 */
typedef int (*mmiWpGetTotalNumFuncPtr)();

/**
 * @brief 将指定目录下的文件以一定的目录形式注册给web服务，以便可以通过web服务访问；注意！！！注册的文件最终所对应url需要唯一，否则注册失败
 * @param rootPath 文件实际存储的目录；
 * @param relativePath 相对于rootPath的文件目录；要求以/开头；同时也是注册给web服务的url路径；
 *        如果为NULL，则注册给web服务的url为/xxx；如果不为空，则注册给web服务的url为/relativePath/xxx;
 * @param recursiveRegister 是否依据目录层次递归注册所有的目录和文件；
 * @return OK/ERROR 返回ERROR时需要检查注册的文件所对应url是否存在冲突情况；
 */
status_t webResourceRegister(const char *rootPath, const char *relativePath, bool_t recursiveRegister);

/**
 * @brief 将指定目录注册给web服务，以便可以通过web服务访问，此接口用于为网页注册那些存储了大量文件的目录；注意！！！注册的目录最终所对应url需要唯一，否则注册失败
 * @param rootPath 目录实际所在的绝对路径；
 * @param pContentType 注册为目录时，目录下的所有文件读取类型，参数须为http中的Content-Type，为NULL时默认为"text/plain"；
 * @return OK/ERROR 返回ERROR时需要检查注册的文件所对应url是否存在冲突情况；
 */

status_t webDirResourceRegister(const char *rootPath,const char* pContentType);

/**
 * @brief 向网页发送文件内容
 */
 void sendHttpMsgBodyData(int sock,char *data, int len);

/**
 * @brief MMI模块初始化函数
 * @param users WEB登陆用户的数目
 * @param filters WEB filter的数目
 * @return 成功返回OK
 */
status_t mmiModuleInit(int32_t users, int32_t filters);

status_t mmiModuleUninit();
int32_t getMmiEventSysReboot();

/**
 * @brief 通知HTTP任务加上这个socket
 * @param sock 接收HTTP请求的socket
 * @return OK成功/ERROR失败
 */
int rccAcceptWebRequest(int sock);

status_t webModuleInitRegister(webModuleInitCb);

typedef status_t (*mmiAccountSyncAddFuncPtr)(void);
typedef status_t (*mmiAccountSyncDeleteFuncPtr)(int32_t num);
void mmiAccountSyncAddFuncRegister(mmiAccountSyncAddFuncPtr func);
void mmiAccountSyncDeleteFuncRegister(mmiAccountSyncDeleteFuncPtr func);

void mmiWpDstIndexSetFuncRegister(mmiWpDstIndexSetFuncPtr func);
void mmiWpMatchModeSetFuncRegister(mmiWpMatchModeSetFuncPtr func);
void mmiWpConfigResetFuncRegister(mmiWpConfigResetFuncPtr func);
void mmiWpGetTotalNumFuncRegister(mmiWpGetTotalNumFuncPtr func);

#ifdef __cplusplus
}
#endif

#endif
