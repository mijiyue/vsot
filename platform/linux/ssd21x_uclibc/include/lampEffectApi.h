#ifndef _LAMP_EFFECT_API_H_
#define _LAMP_EFFECT_API_H_

#include "coreBaseTypes.h"
#include "configApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define LAMP_EFFECT_TYPE_LEN_MAX 16

#define CONFIG_LAMP_EFFECT_MODULE              "<LAMP EFFECT MODULE>"
#define CONFIG_LAMP_EFFECT_ALIAS               "lampEffect"
#define CONFIG_RINGING_LAMP_EFFECT_TYPE        "Ringing Lamp Effect Type    :"
#define CONFIG_HOLD_LAMP_EFFECT_TYPE           "Hold Lamp Effect Type       :"
#define CONFIG_MUTE_LAMP_EFFECT_TYPE           "Mute Lamp Effect Type       :"
#define CONFIG_DIAL_LAMP_EFFECT_TYPE           "Dial Lamp Effect Type       :"
#define CONFIG_TALK_LAMP_EFFECT_TYPE           "Talk Lamp Effect Type       :"
#define CONFIG_MISSED_CALL_LAMP_EFFECT_TYPE    "Missed Call Lamp Effect Type:"
#define CONFIG_SMS_LAMP_EFFECT_TYPE            "SMS Lamp Effect Type        :"
#define CONFIG_COMMON_LAMP_EFFECT_TYPE         "Common Lamp Effect Type     :"
#define CONFIG_LAMP_EFFECT_PLAY_TIME           "Lamp Effect Play Time       :"
#define CONFIG_LAMP_EFFECT_CUSTOM_TIME         "Custom Lamp Effect Time     :"

typedef enum
{
    LAMP_EFFECT_TYPE_DISABLE = 0,
    LAMP_EFFECT_TYPE_OK_BREATHING,
    LAMP_EFFECT_TYPE_OK_ON,
    LAMP_EFFECT_TYPE_LAMP_STRIP,
    LAMP_EFFECT_TYPE_SOLID_COLOR,
    LAMP_EFFECT_TYPE_WAVE,
    LAMP_EFFECT_TYPE_BREATHING,
    LAMP_EFFECT_TYPE_GO_AROUND,
    LAMP_EFFECT_TYPE_GRADIENT,
    LAMP_EFFECT_TYPE_SNAKE,
    LAMP_EFFECT_TYPE_MAX,
}lampEffectType_e;

typedef enum
{
    LAMP_EFFECT_PLAY_TIME_ALWAYS = 0,
    LAMP_EFFECT_PLAY_TIME_CUSTOM = 1,
    LAMP_EFFECT_PLAY_TIME_VALUE_MAX,
}lampEffectPlayTime_e;

/**
 * @brief 灯效模块初始化，向web注册读写配置函数
 * @return OK/ERROR
 */
extern status_t lampEffectInit(void);

/**
 * @brief 灯效模块去初始化
 * @return OK/ERROR
 */
extern status_t lampEffectUninit(void);

/**
 * @brief 灯效模块配置冲突检查、配置改变函数注册
 * @return OK/ERROR
 */
extern status_t lampEffectCfgChangedCbRegister(configGroupModifyCb modifyCb, configGroupPreModifyCb preModifyCb, configGroupPostModifyCb postModifyCb);

#ifdef __cplusplus
}
#endif

#endif

