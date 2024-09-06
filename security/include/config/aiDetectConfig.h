
#ifndef _AI_DETECT_H_
#define _AI_DETECT_H_



#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 获取是否启用了人形识别功能
 */
int32_t  aiDetectConfigGetPersonDetectEnable();
/**
 * @brief 获取人形识别触发时间
 */
int32_t aiDetectConfigGetPersonDetectDuration();
/**
 * @brief 获取人形识别触发间隔
 */
int32_t aiDetectConfigGetTriggerInterval();
/**
 * @brief 获取人形识别触发持续时间
 */
int32_t aiDetectConfigGetTriggerDuration();
/**
 * @brief 获取是否启用了人形识别触发SMS
 */
int32_t aiDetectConfigGetTriggerBySms();

/**
 * @brief 获取是否启用了人形识别触发Dsskey
 */
char *aiDetectConfigGetTriggerByDsskey();
/**
 * @brief 获取报警铃声
 */
status_t aiDetectConfigGetRingName(char *name, int32_t maxLen);

/**
 * @brief 获取报警铃声触发时间
 */
int32_t aiDetectConfigGetRingDuration();


#ifdef __cplusplus
}
#endif

#endif


