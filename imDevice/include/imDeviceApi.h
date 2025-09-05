/**
 * @file imDeviceApi.h
 * @brief vSot设备管理模块对外提供的接口函数
 * @author Candy 2018-12-03
 */
 
#ifndef _IMDEVICE_API_H_
#define _IMDEVICE_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 输入口的状态定义
 */
typedef enum
{
    IM_INPUT_STATE_UNAVAILABLE = -1, /**< 状态获取失败*/
    IM_INPUT_STATE_LOW = 0,    /**< 低电平*/
    IM_INPUT_STATE_HIGH = 1,   /**< 高电平*/
    
}imInputStatus_e;

/**
 * @brief 输出口的状态定义
 */
typedef enum
{
    IM_OUTPUT_STATE_UNAVAILABLE = -1,  /**< 状态获取失败*/
    IM_OUTPUT_STATE_LOW = 0,    /**< 低电平*/
    IM_OUTPUT_STATE_HIGH = 1,   /**< 高电平*/
    
}imOutputStatus_e;

/**
 * @brief 输出口的供电模式定义
 */
typedef enum
{
    IM_OUTPUT_EXTERNAL_MODE  = 0,    /**< 外部供电*/
    IM_OUTPUT_INTERNAL_MODE  = 1,   /**< 内部供电*/
}imOutputPowerMode_e;

/**
 * @brief 防拆的状态定义
 */
typedef enum
{
    IM_TAMPER_STATE_UNAVAILABLE = -1, /**< 状态获取失败*/
    IM_TAMPER_STATE_OFF = 0,  /**< 防拆口未触发*/
    IM_TAMPER_STATE_ON = 1,   /**< 防拆口触发*/
    
}imTamperStatus_e;

/**
 * @brief nosieAlarm的状态定义
 */
typedef enum
{
    NOISE_STATE_START            = 0,  //喧哗报警检测状态
    NOISE_STATE_STOP,                  //喧哗报警停止检测状态
    NOISE_STATE_MAX
}noiseStatusType_e;

/**
 * @brief 关键字识别的状态定义
 */
typedef enum
{
    IM_KEYWORD_STATE_START = 0,  //关键字识别开始状态
    IM_KEYWORD_STATE_STOP,       //关键字识别停止状态
    IM_KEYWORD_STATE_MAX
}imKeywordStatus_e;

typedef enum
{
    IM_KEYWORD_ALERT_NONE = -1,
    IM_KEYWORD_ALERT_REPORT,       // 报警
    IM_KEYWORD_ALERT_HELP,         // 救命
    IM_KEYWORD_ALERT_FIRE,         // 着火
    IM_KEYWORD_ALERT_DONT_HIT_ME,  // 别打我
    IM_KEYWORD_ALERT_FIGHT,        // 打架
    IM_KEYWORD_ALERT_ATTACK,       // 打人
    IM_KEYWORD_ALERT_ROBBERY,      // 抢劫
    IM_KEYWORD_ALERT_MAX
}imKeywordAlertType_e;


typedef enum
{
    OUTPUT_LOCK_STAUS_INVALID = -1,
    OUTPUT_LOCK_STAUS_CLOSED,
    OUTPUT_LOCK_STAUS_OPEN,
}imOutputLockStatus_e;

typedef enum
{
    OUTPUT_TRIGGER_FAIL = -1,
    OUTPUT_TRIGGER_OK,
    OUTPUT_TRIGGER_INTERLOCK_ERROR,
}imOutputTriggerResult_e;

/**
 * @brief 获取输入口状态的回调函数定义
 */
typedef imInputStatus_e (*imDeviceInputStatusGetCb)(int32_t index);

/**
 * @brief 获取输出口状态的回调函数定义
 */
typedef imOutputStatus_e (*imDeviceOutputStatusGetCb)(int32_t index);

/**
 * @brief 设置输出口状态的回调函数定义
 */
typedef status_t (*imDeviceOutputStatusSetCb)(int32_t index, imOutputStatus_e state);

/**
 * @brief 设置输出口供电模式的回调函数定义
 */
typedef status_t (*imDeviceOutputPowerModeSetCb)(int32_t index, imOutputPowerMode_e state);

/**
 * @brief 获取防拆状态的回调函数定义
 */
typedef imTamperStatus_e (*imDeviceTamperStatusGetCb)();

/*
 * @brief 噪音检测回调函数
 */
typedef status_t (*imDeviceNoiseDecibelEnable)(int32_t enable);

/*
 * @brief 噪音检测回调函数
 */
typedef float (*imDeviceNoiseDecibelGet)();

/*
 * @brief 关键字识别开关回调函数
 */
typedef status_t (*imDeviceKeywordEnable)(int32_t enable, char* keywordList, int32_t size);

/*
 * @brief 关键字识别参数设置回调函数
 */
typedef status_t (*imDeviceKeywordParamSet)(int32_t keywordLevel);

/**
 * @brief vSot设备管理模块支持的device类型
 */
typedef enum
{
    IM_DEVICE_NONE = 0,
    IM_DEVICE_INPUT,
    IM_DEVICE_OUTPUT,
    IM_DEVICE_TAMPER,
    IM_DEVICE_DOORLOCK,
    IM_DEVICE_CARDREADER,
    IM_DEVICE_NOISE_ALARM,
    IM_DEVICE_KEYWORD,
    IM_DEVICE_MAX
}imDeviceType_e;

/**
 *@brief 输入口回调注册的相关信息
 */
typedef struct
{
    imDeviceInputStatusGetCb stateGetCb;  /*输入口状态获取的回调函数*/
    
}imInputDeviceInfo_t;

/**
 *@brief 输出口回调注册的相关信息
 */
typedef struct
{
    imDeviceOutputStatusGetCb stateGetCb;
    imDeviceOutputStatusSetCb stateSetCb;
    imDeviceOutputPowerModeSetCb powerModeSetCb;
}imOutputDeviceInfo_t;

/**
 *@brief 防拆回调注册的相关信息
 */
typedef struct
{
    imDeviceTamperStatusGetCb stateGetCb;
    
}imTamperDeviceInfo_t;

/**
 *@brief 喧哗报警回调开关
 */
typedef struct
{
    imDeviceNoiseDecibelEnable enableCb;
    imDeviceNoiseDecibelGet    decibelGetCb;
}imNoiseDeviceInfo_t;

typedef struct
{
    imDeviceKeywordEnable enableCb;
    imDeviceKeywordParamSet paramSetCb;
}imKeywordDeviceInfo_t;

/**
 * @brief 行业设备注册到vSot设备管理模块的参数定义
 */
typedef struct
{
    imDeviceType_e type;
    
    union{
        imInputDeviceInfo_t inputDevice;
        imOutputDeviceInfo_t outputDevice;
        imTamperDeviceInfo_t tamperDevice;
        imNoiseDeviceInfo_t noiseDevice;
        imKeywordDeviceInfo_t keywordDevice;
    }u;
    
}imDeviceParam_t;

/**
 * @brief 行业设备信息注册到vSot的设备管理模块
 */
status_t imDeviceParamRegister(imDeviceParam_t *param);

/**
 * @brief 产品对输入口状态变化的通知接口
 * @param index 输入口的编号，从1开始
 * @param state 输入口的状态
 * @return OK/ERROR
 */
status_t imDeviceInputStatusNotify(int32_t index, imInputStatus_e state);

/**
 * @brief 产品对输出口状态变化的通知接口
 * @param index 输出口的编号，从1开始
 * @param state 输出口的状态
 * @return OK/ERROR
 */
status_t imDeviceOutputStatusNotify(int32_t index, imOutputStatus_e state);

/**
 * @brief 产品对防拆状态变化的通知接口
 * @param state 防拆的状态
 * @return OK/ERROR
 */
status_t imDeviceTamperStatusNotify(imTamperStatus_e state);


/*-----------------  以下是对应用层提供的接口 -----------*/

/**
 * @brief 输入口，输出口，安防状态变化上报给应用层的event名字定义
 */
#define IM_DEVICE_INPUT_STATE   "IM_DEVICE_INPUT_STATE"
#define IM_DEVICE_OUTPUT_STATE  "IM_DEVICE_OUTPUT_STATE"
#define IM_DEVICE_TAMPER_STATE  "IM_DEVICE_TAMPER_STATE"
#define IM_DEVICE_KEYWORD_STATE "IM_DEVICE_KEYWORD_STATE"
#define IM_EVENT_DURESS_EVENT   "IM_EVENT_DURESS_EVENT"


/**
 * @brief 输入口状态变化上报给应用层的数据定义
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    imInputStatus_e inputStatus;    /**< 输入口的状态，高低电平*/
}dmInputRaiseInfo_t;

/**
 * @brief 输出口状态变化上报给应用层的数据定义
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    imOutputStatus_e outputStatus;    /**< 输出口的状态，高低电平*/
}dmOutputRaiseInfo_t;

/**
 * @brief 防拆状态变化上报给应用层的数据定义
 */
typedef struct
{
    imTamperStatus_e tamperStatus;    /**< 防拆的状态*/
}dmTamperRaiseInfo_t;

/**
 * @brief 关键字识别上报给应用层的数据定义
 */
typedef struct
{
    int32_t keywordAlertType;
}dmKeywordRaiseInfo_t;

/**
 * @brief 获取输入口的状态
 * @param index 输入口编号，从1开始
 * @return 返回获取到的输入口的状态，获取失败返回-1
 */
imInputStatus_e imDeviceInputStatusGet(int32_t index);

/**
 * @brief 获取输出口的状态
 * @param index 输出口编号，从1开始
 * @return 返回获取到的输出口的状态，获取失败返回-1
 */
imOutputStatus_e imDeviceOutputStatusGet(int32_t index);

/**
 * @brief 设置输出口的状态
 * @param index 输出口的编号，从1开始
 * @param status 要设置的输出口的状态
 * @return OK/ERROR
 */
status_t imDeviceOutputStatusSet(int32_t index, imOutputStatus_e status);

/**
 * @brief 设置输出口供电的模式
 * @param index 输出口的编号，从1开始
 * @param mode 要设置的输出口的模式
 * @return OK/ERROR
 */
status_t imDeviceOutputPowerModeSet(int32_t index, imOutputPowerMode_e mode);

/**
 * @brief 获取防拆口的状态
 * @param void
 * @return 返回获取到的防拆口的状态，获取失败返回-1
 */
imTamperStatus_e imDeviceTamperStatusGet();

/**
 * @brief 通知产品进行或者关闭喧哗报警检测
 * @param enable 要设置的开启关闭的状态
 * @return OK/ERROR
 */
status_t imSecurityNoiseAlarmEnableSet(bool_t enable);

/**
 * @brief 获取产品上报的db值
 * @param  void
 * @return 返回获取到的分贝值
 */
float imSecurityNoiseAlarmDbGet();

/*
 *@brief 通知产品的喧哗报警的注册函数 
 *@func 回调函数
 *@return 无
 */
status_t imDeviceNoiseRegister(imNoiseDeviceInfo_t *param);

/**
 * @brief 通知产品开始或者关闭关键字识别
 * @param enable 要设置的开启关闭的状态
 * @return OK/ERROR
 */
status_t imSecurityKeywordEnableSet(bool_t enable, char *keywordList, int32_t size);

/**
 * @brief 通知产品设置关键字识别参数
 * @param keywordLevel   关键字识别准确度等级
 * @return OK/ERROR
 */
status_t imSecurityKeywordParamSet(int32_t keywordLevel);

/**
 * @brief 产品对关键字识别成功的通知接口
 * @param keyword 识别到的关键字
 * @return OK/ERROR
 */
status_t imDeviceKeywordStatusNotify(imKeywordAlertType_e KeywordAlertType);
#ifdef __cplusplus
}
#endif

#endif
