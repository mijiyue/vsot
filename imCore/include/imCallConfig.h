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
#define IM_LINEOUT_TRIGGER_SATE_VALUE_MAX    100
#define IM_LINEOUT_TRIGGER_STATE_SET_DEFAULT "Ringing,Talking(Calling),Talking(Called),Talking(Intercom),Talking(Mcast),All,Media,"
#define IM_INTERSPK_TRIGGER_SATE_VALUE_MAX    100
#define IM_INTERSPK_TRIGGER_STATE_SET_DEFAULT "Ringing,Talking(Calling),Talking(Called),Talking(Intercom),Talking(Mcast),"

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
    int32_t enableLinein;         /*外接mic收音的使能开关*/
    int32_t enableLineout;        /*内置和外接喇叭放音的使能开关*/
    int32_t enableInterSpk;        /*3W/5W喇叭放音的使能开关*/
    int32_t disableAEC;          /*AEC回声消除*/
    char lineoutTriggerStateSet[IM_LINEOUT_TRIGGER_SATE_VALUE_MAX]; /*lineout触发状态设置*/
    char interSpkTriggerStateSet[IM_INTERSPK_TRIGGER_SATE_VALUE_MAX]; /*3W喇叭触发状态设置*/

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
int32_t imCallConfigGetEnableLineout();
int32_t imCallConfigGetEnableLinein();
addr_t imCallConfigGetLineoutTriggerStateSet();
int32_t imCallConfigGetEnableInterSpk();
addr_t imCallConfigGetInterSpkTriggerStateSet();
imCallTamperReuse_e imCallConfigGetTamperReuseType();


#ifdef __cplusplus
}
#endif

#endif

