/**
 * @file cameraMain.h
 * @brief camera内部处理接口
 * @author duanxu 2020-05-08
 */
#ifndef _CAMERA_MAIN_H_
#define _CAMERA_MAIN_H_

#include "coreBaseTypes.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C"
{
#endif


status_t cameraCaptureTriggerByCallProcess(cfmCallState_e state, int32_t chan);
status_t cameraCaptureTriggerByInputProcess(int32_t inputIndex);
status_t cameraVideoCatchStart();
status_t cameraVideoCatchStop();


#ifdef __cplusplus
}
#endif

#endif

