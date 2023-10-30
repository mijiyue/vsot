/**
 * @file imCmdApi.h
 * @brief imCmd命令行API
 * @author  LiJi 2023-10-16
 */
#ifndef _IM_CMD_API_H_
#define _IM_CMD_API_H_

#include "coreBaseTypes.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

status_t imCmdIpObtainSuccessProcess();
status_t imCmdWaitingTimeOutProcess();

#ifdef __cplusplus
}
#endif

#endif

