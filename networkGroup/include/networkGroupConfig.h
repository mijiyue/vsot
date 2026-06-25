/**
 * @file networkGroupConfig.h
 * @brief 两线产品网络分组配置模块
 */
#ifndef _NETWORK_GROUP_CONFIG_H_
#define _NETWORK_GROUP_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __NETWORK_GROUP_SUPPORT__

status_t networkGroupConfigModuleInit(void);
status_t networkGroupConfigModuleUninit(void);

#endif /* __NETWORK_GROUP_SUPPORT__ */

#ifdef __cplusplus
}
#endif

#endif /* _NETWORK_GROUP_CONFIG_H_ */
