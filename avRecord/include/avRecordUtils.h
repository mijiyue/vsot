 /**
 * @file avRecodeApi.h
 * @brief AVRECODE 模块的API
 * @author Zhanglei 2025/08/26
 */

#ifndef _AV_RECORD_UTILS_H_
#define _AV_RECORD_UTILS_H_

#include "coreBaseTypes.h"
#include <stdio.h>

#ifdef __cplusplus
extern "C" {    
#endif

/**
 * 将关键字告警类型枚举转换为对应的字符串表示。
 *
 * @param keyword 关键字告警类型枚举值。
 * @return 返回对应的字符串表示。
 */
char *avRecordKeywordAlertTypeToString(avRecordKeywordAlertType_e keyword);

/**
 * 将通话状态枚举转换为对应的字符串表示。
 *
 * @param state 通话状态枚举值。
 * @return 返回对应的字符串表示。
 */
char *avRecordCallInfoToString(cfmCallState_e state);

/**
 * @brief 将avRecordOutputMode_e枚举值转换为对应的字符串表示
 *
 * @param mode 输出模式枚举值
 * @return char* 返回模式对应的字符串表示
 */
char *avRecordOutputInfoToString(avRecordOutputMode_e mode);

/**
 * @brief 将视频录制格式枚举转换为字符串表示
 * 
 * @param format 视频录制格式枚举值
 * @return char* 返回格式对应的字符串表示
 */
char *avRecordFormatInfoToString(cfmRecordType_e format);

#ifdef __cplusplus
}  
#endif 

#endif