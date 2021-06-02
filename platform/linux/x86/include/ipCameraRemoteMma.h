/**
 * @file ipCameraRemoteMma.h
 * @brief 将本机管理的远程IP Camera作为一个DSP，注册到MM模块，该模块支持动态添加
 *        删除所管理的IP camera。
 */ 
#ifndef _IP_CAMERA_REMOTE_MMA_H_
#define _IP_CAMERA_REMOTE_MMA_H_

#include "mmIpCamera.h"

#include "mmApi.h"
#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief 添加一个需要管理的远程IP Camera
 * @param ipCameraConfig 要创建的IP camera的配置参数
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraRemoteNew(const ipCameraConfig_t *ipCameraConfig);

/**
 * @brief 删除一个需要管理的远程IP Camera
 * @param name 要删除的IP camera的名字
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraRemoteDestroy(const char *name);

/**
 * @brief 初始化远程IP camera管理模块
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraRemoteMmaInit();

/**
 * @brief 卸载远程IP camera管理模块
 * @return 成功返回OK,失败返回ERROR
 */
status_t ipCameraRemoteMmaUnInit();


#ifdef __cplusplus
}
#endif

#endif
