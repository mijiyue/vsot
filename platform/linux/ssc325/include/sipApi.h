/**
 * @file sipConfig.h
 * @brief SIP配置模块相关参数

 *
 * @author Tony 创建于 2015年4月27日14:28:37
 */

#ifndef _SIP_API_H
#define _SIP_API_H

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif


typedef enum
{
    SIP_NUM_ALIAS_NORMAL = 0,
    SIP_NUM_ALIAS_GB28181,
    
}sipNumAliasType_e;


status_t sipModuleInit();
void sipModuleUninit();

/**
* @brief sip模块提供应用针对某条线路进行别名设置接口.
* @param line  注册配置发生变化的线路 [0~N], 注意!!!  0表示dialpeer, 1表示线路1, 以此类推.
* @param type  别名的类型
* @param alias  线路的别名（号码）
* @return 无. 
*/
void sipLineRequestAddNumAlias(int32_t line, sipNumAliasType_e type, char *number);

/**
* @brief sip模块提供应用针对某条线路删除别名设置接口.
* @param line  注册配置发生变化的线路 [0~N], 注意!!!  0表示dialpeer, 1表示线路1, 以此类推.
* @param type  别名的类型
* @param alias  线路的别名（号码）
* @return 无. 
*/
void sipLineRequestDelNumAlias(int32_t line, sipNumAliasType_e type, char *number);


#ifdef __cplusplus
}
#endif

#endif
 
