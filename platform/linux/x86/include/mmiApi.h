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

#ifdef __cplusplus
}
#endif

#endif
