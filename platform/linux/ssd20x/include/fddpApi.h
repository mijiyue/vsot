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

typedef status_t (*pFddpGetUrl_f)(char *buf, size_t size);

/**
 * @brief 获取门禁视频URL函数注册
 * @param func 注册函数
 * @return OK/ERROR
 */
extern status_t fddpGetIpCameraStreamUrlFuncRegister(pFddpGetUrl_f func);

extern status_t fddpGetOpenDoorUrlFuncRegister(pFddpGetUrl_f func);

typedef enum
{
    FDDP_IP_CAMERA_KEY = 0,
    FDDP_IP_CAMERA_LIST_KEY,
}fddpIpCameraKeyType_e;

typedef fddpIpCameraKeyType_e (*pFddpGetIpCameraKeyType_f)(void);

extern status_t fddpGetIpCameraKeyTypeFuncRegister(pFddpGetIpCameraKeyType_f func);

#ifdef __cplusplus
}
#endif

#endif

