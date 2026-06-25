/**
 * @file networkGroupApi.h
 * @brief 两线产品 PLC 网络分组模块对外接口
 */
#ifndef _NETWORK_GROUP_API_H_
#define _NETWORK_GROUP_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#ifdef __NETWORK_GROUP_SUPPORT__

#include <stddef.h>
#include <stdint.h>
#include "vSotConfigItem.h"

#define NETWORK_GROUP_KEY_MAX_LEN     64
#define NETWORK_GROUP_KEY_LEN         (NETWORK_GROUP_KEY_MAX_LEN + 1)
#define NETWORK_GROUP_KEY_DEFAULT     "HomePlugAV"

/**
 * @brief xapp 注册：将有效秘钥下发至 PLC（libplc 由 xapp 实现）
 * @param password 有效秘钥（非 NULL、非空）
 * @return OK 成功，ERROR 失败
 */
typedef status_t (*networkGroupPlcApplyCb)(const char *password);

void networkGroupModuleInit(void);
void networkGroupModuleUninit(void);

void networkGroupPlcApplyCbRegister(networkGroupPlcApplyCb cb);

#else

static inline void networkGroupModuleInit(void) {}
static inline void networkGroupModuleUninit(void) {}
static inline void networkGroupPlcApplyCbRegister(void *cb) { (void)cb; }

#endif /* __NETWORK_GROUP_SUPPORT__ */

#ifdef __cplusplus
}
#endif

#endif /* _NETWORK_GROUP_API_H_ */
