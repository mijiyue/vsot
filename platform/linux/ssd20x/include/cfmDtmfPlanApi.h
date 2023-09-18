#ifndef _CFM_DTMF_PLAN_API_H_
#define _CFM_DTMF_PLAN_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
* @brief dtmf plan配置注册，注册CallInfoChanged函数
* @return OK/ERROR。
*/
extern status_t cfmDtmfPlanInit(void);

/**
* @brief 取消注册CallInfoChanged函数，dtmf plan配置取消注册
* @return OK/ERROR。
*/
extern status_t cfmDtmfPlanUninit(void);

#ifdef __cplusplus
}
#endif

#endif

