/**
 * @file  imPushXmlApi.h
 * @brief imPushXml提供的API
 * @author Shawn 2020-01-12
 */

#ifndef _IM_PUSHXML_API_H_
#define _IM_PUSHXML_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IM_PUSHXML_EVENT_RELAY_OPEN   "IM_PUSHXML_EVENT_RELAY_OPEN"
#define IM_PUSHXML_EVENT_RELAY_CLOSE   "IM_PUSHXML_EVENT_RELAY_CLOSE"

typedef status_t (*pushXmlUpdateCb)(char *url);

typedef status_t (*mjpegGetFuncPtr)(int32_t mode, int32_t chan, char **mjpegData);

/**
 * @brief push xml版本升级的注册函数
 * @param func 产品注册的升级函数
 * @return OK/ERROR
 */ 
status_t imPushXmlUpdateRegister(pushXmlUpdateCb func);

status_t imPushXmlModuleInit();
status_t imPushXmlModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif

