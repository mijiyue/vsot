/**
 * @file outputConfig.h
 * @brief output 配置模块提供的API
 * @author Candy 2018-12-05
 */
#ifndef _OUTPUT_CONFIG_H_
#define _OUTPUT_CONFIG_H_

#include "coreBaseTypes.h"
#include "outputApi.h"
#include "imDeviceApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief output config 初始化
 * @param nums 输出口的个数
 * @param OK/ERROR
 */
status_t outputConfigModuleInit(int32_t nums);

/**
 * @brief output config 取消初始化
 * @param void
 * @param OK/ERROR
 */
status_t outputConfigModuleUnInit();

/** -- 以下为output config 的获取函数 -- **/
int32_t outputConfigGetOutputNums();
int32_t outputConfigGetOutputEnable(int32_t index);
imOutputStatus_e outputConfigGetOutputDefaultState(int32_t index);
imOutputPowerMode_e outputConfigGetOutputDefaultPowerMode(int32_t index);
int32_t outputConfigGetOutputDuration(int32_t index);
int32_t outputConfigGetOutputHangupEnable(int32_t index);
int32_t outputConfigGetOutputHangupDelay(int32_t index);
int32_t outputConfigGetOutputCallEnable(int32_t index);
bool_t outputConfigCheckOutputCallState(int32_t index, char *state);
char *outputConfigGetOutputCallState(int32_t index, char *state, int32_t maxLen);
int32_t outputConfigGetOutputByInputEnable(int32_t index);
bool_t outputConfigCheckOutputByInput(int32_t index, char *input);
int32_t outputConfigGetOutputSmsEnable(int32_t index);
bool_t outputConfigCheckOutputSmsCode(int32_t index, char *code);
bool_t outputConfigCheckOutputSmsReset(int32_t index, char *code);
int32_t outputConfigGetOutputUriEnable(int32_t index);
bool_t outputConfigCheckOutputUriCode(int32_t index, char *code);
bool_t outputConfigCheckOutputUriReset(int32_t index, char *code);
int32_t outputConfigGetOutputDtmfEnable(int32_t index);
bool_t outputConfigCheckOutputDtmfCode(int32_t index, char *code);
bool_t outputConfigCheckOutputDtmfReset(int32_t index, char *code);
outputDtmfResetBy_e outputConfigGetOutputDtmfResetMode(int32_t index);
bool_t outputConfigCheckOutputByDsskey(int32_t index, char *dsskeyStr);
int32_t outputConfigGetOutputSmartHomeEnable(int32_t index);
char *outputConfigGetOutputSmartHomeName(int32_t index, char *name, int32_t maxLen);
int32_t outputConfigGetOutputSmartHomeType(int32_t index);
char *outputConfigGetOutputSmartCustomName(int32_t index, char *name, int32_t maxLen);

#ifdef __cplusplus
}
#endif

#endif

