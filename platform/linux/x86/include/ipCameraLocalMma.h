/**
 * @file ipCameraLocalMma.h
 * @brief 将IP camera作为本地的前置摄像头，作为一个DSP，注册到MM模块的适配层
 */
#ifndef _IP_CAMERA_LOCAL_MMA_H_
#define _IP_CAMERA_LOCAL_MMA_H_

//#include "mmRtpRelay.h"
//#include "rtspClient.h"
#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief 初始化本地IP camera模块
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraLocalMmaInit();

/**
 * @brief 卸载本地IP camera模块
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraLocalMmaUnInit();

status_t ipCameraLocalMmaGetIpCameraName(int32_t index, char *buf, int32_t size);

#ifdef __cplusplus
}
#endif

#endif
