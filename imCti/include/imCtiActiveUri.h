/**
 * @file  imCtiActiveUri.h
 * @brief imCti收到外部请求的处理模块
 * @author Shawn 2019-01-16
 */

#ifndef _IMCTI_ACTIVEURI_H_
#define _IMCTI_ACTIVEURI_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IM_CTI_PARAM_KEY        "key"
#define IM_CTI_PARAM_VALUE_LOCK "F_LOCK"

#define IM_CTI_PARAM_code       "code"
#define IM_CTI_PARAM_EGS        "egs&"
#define IM_CTI_PARAM_DOOR_OPEN  "doorOpen="
#define IM_CTI_PARAM_IRCUT_ON   "IRCUTON"
#define IM_CTI_PARAM_IRCUT_OFF  "IRCUTOFF"

/*
* @brief imCti active uri模块初始化
* @param none
* @return OK/ERROR
*/
status_t imCtiActiveUriInit();

status_t imCtiActiveUriUnInit();

#ifdef __cplusplus
}
#endif

#endif

