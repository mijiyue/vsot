#ifndef _IMAGE_IOCTL_API_H
#define _IMAGE_IOCTL_API_H

#include "coreBaseTypes.h"

/*
* @file imageIoctlApi.h
* @brief 图片控制
*
* @author summer 2022-2-9
*/

/**
 * @brief imageIoctl模块裁剪后提供的初始化接口,后续新加接口参考现有实现不在imageIoctlApi.h中对外开放
 *          后续其他模块需要使用imageIoctl接口通过使用shareApi模块内imageIoctlShareApi.h内提供的API
 * @return void
 */
void imageIoctlModuleInit();

#endif


