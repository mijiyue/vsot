/**
 * @file  onvifConfig.h
 * @brief onvif 配置提供的API
 * @author ZhangLei 2024-12-11
 */

#ifndef _ONVIF_CONFIG_H_
#define _ONVIF_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

int32_t imOnvifEnableOnvif();
int32_t imOnvifEnableOnvifAuth();
int32_t imOnvifEnableOnvifRotaion();
int32_t imOnvifEnableOnvifSetTime();

status_t onvifConfigModuleInit();
status_t onvifConfigModuleUninit();

/**
 * @brief 获取 ONVIF 服务器用户名
 * @return 返回 ONVIF 服务器用户名字符串
 * 
 * 该函数返回全局变量 gOnvifGlobal 中存储的 ONVIF 服务器用户名。
 * 返回值为只读字符串指针，调用者不应修改其内容。
 */
const char *imOnvifServerUser();

/**
 * @brief 获取 ONVIF 服务器密码
 * @return 返回 ONVIF 服务器密码字符串
 * 
 * 该函数返回全局变量 gOnvifGlobal 中存储的 ONVIF 服务器密码。
 * 返回值为只读字符串指针。
 */
const char *imOnvifServerPasswd();

#ifdef __cplusplus
}
#endif

#endif
