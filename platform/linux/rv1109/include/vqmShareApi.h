#ifndef _VQM_SHARE_API_H_
#define _VQM_SHARE_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/** vqm模块信息获取及注册接口 */
typedef int32_t (*saVqmDisplayMapSizeGetFuncPtr)();
typedef int32_t (*saVqmOrderMapIndexGetFuncPtr)(char *display);
typedef char *(*saVqmOrderMapDisplayGetFuncPtr)(int32_t index);
typedef char *(*saVqmMetricsGetFuncPtr)(int32_t streamId, int32_t requester);


typedef struct {
    saVqmDisplayMapSizeGetFuncPtr getMapSizeCb;
    saVqmOrderMapIndexGetFuncPtr getIndexCb;
    saVqmOrderMapDisplayGetFuncPtr getDisplayCb;
    saVqmMetricsGetFuncPtr getMetricsCb;
}saVqmCbParam_t;

/**
 *@brief Vqm相关信息获取的回调函数注册接口
 *@param param vqm相关回调
 *@return OK/ERROR
 */
status_t saVqmCbRegister(saVqmCbParam_t *param);

/**
 *@brief 获取vqm支持的参数列表大小
 */
int32_t saVqmOrderMapSizeGet();

/**
 *@brief 获取vqm支持的参数在列表中索引
 */
int32_t saVqmOrderMapIndexGet(char *display);

/**
 *@brief 获取vqm支持的参数显示名称
 */
char *saVqmOrderMapDisplayGet(int32_t index);

/**
 *@brief 获取语音质量信息
 */
char *saVqmMetricsGet(int32_t streamId, int32_t requester);

#ifdef __cplusplus
}
#endif

#endif

