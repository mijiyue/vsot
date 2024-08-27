/**
 * @file imDeviceMain.h
 * @brief vSot相关的设备提供的API
 * @author Candy 2018-12-03
 */
 
#ifndef _IMDEVICE_MAIN_H_
#define _IMDEVICE_MAIN_H_

#include "coreBaseTypes.h"
#include "imDeviceApi.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 输入口状态获取的回调函数注册接口
 */
status_t imDeviceInputRegister(imInputDeviceInfo_t *param);

/**
 * @brief 输出口状态获取和设置的回调函数注册接口
 */
status_t imDeviceOutputRegister(imOutputDeviceInfo_t *param);

/**
 * @brief 防拆状态获取的回调函数注册接口
 */
status_t imDeviceTamperRegister(imTamperDeviceInfo_t *param);

/*
 * @brief 关键字识别设置的回调函数注册接口
 */
status_t imDeviceKeywordRegister(imKeywordDeviceInfo_t *param);

#ifdef __cplusplus
}
#endif

#endif
