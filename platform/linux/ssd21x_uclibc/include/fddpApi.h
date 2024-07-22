#ifndef H_FDDP_API
#define H_FDDP_API

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief fddp初始化
 * @param ifName 网络接口名称
 * @return OK/ERROR
 */
extern status_t fddpInit(const char *ifName);

/**
 * @brief fddp去初始化
 */
extern void fddpUninit(void);

typedef status_t (*pFddpGetIpCameraStreamUrl_f)(char *buf, size_t size);

/**
 * @brief 获取门禁视频URL函数注册
 * @param func 注册函数
 * @return OK/ERROR
 */
extern status_t fddpGetIpCameraStreamUrlFuncRegister(pFddpGetIpCameraStreamUrl_f func);

#ifdef __cplusplus
}
#endif

#endif

