#ifndef HEADER_RECORD_ADAPTOR
#define HEADER_RECORD_ADAPTOR

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 录音适配模块初始化接口
 * @param 无
 * @return 无
 */
void recordAdaptorInit();

/**
 * @brief 录音适配模块卸载接口
 * @param 无
 * @return 无
 */
void recordAdaptorUninit();

#ifdef __cplusplus
}
#endif

#endif

