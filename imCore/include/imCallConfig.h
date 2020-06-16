/**
 * @file  imCallConfig.h
 * @brief imCall 配置提供的API
 * @author Tom 2019-06-12
 */

#ifndef _IMCALL_CONFIG_H_
#define _IMCALL_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IM_TALK_DURATION_VALUE_DEFAULT 120/*单位秒*/
#define IM_TALK_DURATION_VALUE_MAX     600 
#define IM_TALK_DURATION_VALUE_MIN     20

typedef enum
{
    IMCALL_TAMPER_NONE = 0,
    IMCALL_TAMPER_TAMPER = 1,
    IMCALL_TAMPER_HANDSET = 2,
    
}imCallTamperReuse_e;

/*
* @brief imCall配置模块数据结构
*/
typedef struct 
{
    int32_t limitTalkDuration; /*是否开启通话超时挂断*/
    int32_t talkDuration;      /*通话时间*/
    imCallTamperReuse_e enableTamperAlarm; /*防拆检测和手柄检测开关*/

}imCallConfig_t;

/*
* @brief imCallConfig模块初始化
* @param none
* @return OK/ERROR
*/
status_t imCallConfigModuleInit();

/*
* @brief 模块释放资源，取消初始化
* @param none
* @return OK/ERROR
*/
status_t imCallConfigModuleUninit();

int32_t imCallConfigGetLimitTalkingEnable();
int32_t imCallConfigGetTalkDurationValue();

#ifdef __cplusplus
}
#endif

#endif

