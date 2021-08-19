/**
 * @file imUtils.h
 * @brief vSot的工具函数
 * @author Candy 2018-12-07
 */

#ifndef _VSOT_IM_UTILS_H_
#define _VSOT_IM_UTILS_H_

#include "coreBaseTypes.h"
#include <time.h>

#ifdef __cplusplus
extern "C"
{
#endif

int32_t imValidateIpFormat(char *string);
int32_t imNumberIsIp(char *number);
void imChangeStarToDotFormat(char *number);

/**
 * @brief 解析172*16*5*33**5060格式的字符串为172.16.5.33:5060
 */
status_t imParseStarToIpFormat(char *string);

/**
 * @brief 将字符串中的时间，解析成time_t值(从1970开始，到现在的秒数)
 * @param timeStr 需要解析的字符串时间，格式固定为: 时分，比如1530
 * 解析的时间单位是时分，秒数按0计算，即按15:30:00计算
 * @return 从1970开始，到现在的秒数
 */
time_t imParseTimeFromString(const char *timeStr);

time_t imGetTimeFromString(const char *timeStr);

/**
* @brief 获取当前系统运行的tick数
* @return 时间单位是秒，
*/
unsigned long imTickGet();

/**
* @brief 将时间转换成字符格式
* @return null
*/
void imTimetoStr(char *pOutputBuf, time_t date, int size);

#ifdef __cplusplus
}
#endif

#endif

