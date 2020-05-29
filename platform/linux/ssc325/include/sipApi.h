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


status_t sipModuleInit();
void sipModuleUninit();


#ifdef __cplusplus
}
#endif

#endif
 
