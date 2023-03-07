#ifndef H_FDDP_API
#define H_FDDP_API

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief fddp服务初始化
 * @param ifName 网络接口名称
 * @return OK/ERROR
 */
extern status_t fddpServerInit(const char *ifName);

/**
 * @brief fddp服务去初始化
 */
extern void fddpServerUninit(void);

#ifdef __cplusplus
}
#endif

#endif

