/**
 * @file defaultMacApi.h
 * @brief 默认mac处理模块对外提供的接口
 * @author Candy 2018-02-05
 */
 
#ifndef _DEFAULT_MAC_API_H_
#define _DEFAULT_MAC_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DMAC_EVENT_ATE_CONN   "DMAC_EVENT_ATE_CONN"
#define DMAC_EVENT_MAC_SET    "DMAC_EVENT_MAC_SET"

status_t defaultMacModuleInit();

status_t defaultMacModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif
