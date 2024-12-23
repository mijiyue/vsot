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

#ifdef __cplusplus
}
#endif

#endif
