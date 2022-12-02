#ifndef H_DSS_MANAGER_ATE
#define H_DSS_MANAGER_ATE

#include "coreBaseTypes.h"
#include "ateApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief dss manager ate扩展板测试结果通知回调的接口定义
 */
typedef status_t (*dssManagerAteTestResultFuncPtr)(ateExpansionTestType_e testType, bool_t success, char *reason);

/**
 * @brief dss manager ate提供给外部应用注册扩展板测试结果通知回调的接口
 * @param cb 应用提供接收扩展板ate测试结果的回调函数
 * @return OK/ERROR
 */
status_t dssManagerAteTestResultCbRegister(dssManagerAteTestResultFuncPtr cb);
/**
 * @brief dss manager ate处理扩展板测试的接口
 * @param cmd ate测试指令
 * @param param 扩展板测试指令传递的参数
 * @return OK/ERROR
 */
status_t dssManagerAteTestProcess(ateTestCmd_e cmd, ateExpansionTestParam_t *param);

/**
 * @brief dss manager ate功能初始化
 */
void dssManagerAteInit();

/**
 * @brief dss manager ate功能卸载
 */
void dssManagerAteUninit();
#ifdef __cplusplus
}
#endif

#endif

