/**
 * @file rtspMainApi.h
 * @brief rtsp Server提供给外界的接口以及结构定义
 * @author zongpeng,li 2024-11-12
 */

#ifndef _RTSP_MAIN_API_H_
#define _RTSP_MAIN_API_H_
#include "mmApi.h"



#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief rtsp server模块初始化处理
 * @param void
 * @return OK/ERROR
 */
status_t rtspServerModuleInit();
void add_time_stamp(char *b);
status_t rtspServerMmaRegister(mmStreamOps_t *streamOps, mmDeviceOps_t *DeviceOps);



#ifdef __cplusplus
}
#endif

#endif


