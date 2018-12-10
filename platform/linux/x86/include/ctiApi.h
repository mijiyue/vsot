/**
 * @file  ctiApi.h
 * @brief CTI模块对外的api接口和回调注册模块头文件
 *
 *
 * @author Tony 创建于 2015年10月19日12:05:12
*
*/

#ifndef _CTI_API_H_
#define _CTI_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif


#define CTI_MODULE_NAME  "CTI"

#define CTI_ACTIVE_URI_PREFIX "/cgi-bin/ConfigManApp.com"

/*
* @brief cti模块初始化
* @return OK
*/
status_t ctiInit();

/*
* @brief cti模块取消初始化
* @return OK
*/
status_t ctiUninit();

#ifdef __cplusplus
}
#endif

#endif


