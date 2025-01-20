/**
 * @file securityConfig.h
 * @brief 安防全局配置提供的API
 * @author Candy 2018-12-05
 */
#ifndef _SECURITY_CONFIG_H_
#define _SECURITY_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define SECURITY_MSG_CONFIG_LEN      (256)

/**
 * @brief security config 初始化
 * @param void
 * @param OK/ERROR
 */
status_t securityConfigModuleInit();

/**
 * @brief security config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t securityConfigModuleUnInit();

char *securityConfigGetServerAddr(char *addr, int32_t addrLen);
int32_t securityConfigGetRingToneDuration();
char *securityConfigGetOutputDtmfRingName(char *ringName, int32_t maxLen);
char *securityConfigGetOutputSmsRingName(char *ringName, int32_t maxLen);
char *securityConfigGetOutputUriRingName(char *ringName, int32_t maxLen);
char *securityConfigGetOutputDsskeyRingName(char *ringName, int32_t maxLen);
int32_t securityConfigRelayLogSeverPortGet();
int32_t securityConfigRelayLogSeverTypeGet();
int32_t securityConfigGetInputEnableLogs();
char* securityConfigRelayLogSeverAddrGet();
char* securityConfigRelayLogSeverInfoGet();
int32_t securityConfigRelayLogExportEnableGet();
int32_t securityConfigGetEnableLogs();
int32_t securityConfigIncludeSnapshotEnableGet(); //获取抓拍模式(第一位上报场景图，第二位上报场景图中的人脸图，第三位上报人脸识别图)
int32_t securityConfigGetInputAlarmRingToneDuration();

#ifdef __cplusplus
}
#endif

#endif

