#ifndef _FNRP_API_H_
#define _FNRP_API_H_

#include "coreBaseTypes.h"
#include "fnrpShareApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 通过号码查找IP
 * @param req 查找IP需要的参数
 * @param callback 查找结果cb
 * @param cbParam 传给callback的参数
 * @return OK/ERROR
 */
extern status_t fnrpGetHostByNum(saFnrpGetHostByNumReq_t *req, saFnrpGetHostByNumRespFuncPtr callback, void *cbParam);

/**
 * @brief fnrp配置与功能初始化
 * @return OK/ERROR
 */
extern status_t fnrpInit(void);

/**
 * @brief fnrp配置与功能取消初始化
 * @return OK/ERROR
 */
extern status_t fnrpUninit(void);

#ifdef __cplusplus
}
#endif

#endif

