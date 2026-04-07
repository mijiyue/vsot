/**
 * @file intelligentVolumeApi.h
 * @brief 智能音量模块对外 API，在dspmodule之后初始化
 */
#ifndef _VSOT_INTELLIGENT_VOLUME_API_H_
#define _VSOT_INTELLIGENT_VOLUME_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

void intelligentVolumeModuleInit(void);
void intelligentVolumeModuleUninit(void);

#ifdef __cplusplus
}
#endif

#endif
