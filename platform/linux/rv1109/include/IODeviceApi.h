/**
 * @file securityApi.h
 * @brief 安防模块对外提供的API
 * @author Candy 2018-12-05
 */
#ifndef _IO_DEVICE_API_H_
#define _IO_DEVICE_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define SECURITY_SERVER_ADDR_LEN      128
#define OUTPUT_CONFIG_RING_NAME_LEN   40
#define INPUT_DEVICE_NAME_LEN         128
#define INPUT_TRIGGER_VALUE_MAX       104
#define INPUT_DEVICE_RESETCODE_LEN    40

#define INPUT_DEVICE_TRIGGER    "INPUT_DEVICE_TRIGGER"
#define OUTPUT_DEVICE_TRIGGER   "OUTPUT_DEVICE_TRIGGER"
#define TAMPER_DEVICE_TRIGGER   "TAMPER_DEVICE_TRIGGER"
#define INPUT_SEND_SMS          "sms"
#define INPUT_DSSKEY            "dsskey"

/**
 * @brief 电平状态的定义
 */
typedef enum
{
    LEVEL_STATE_UNAVAILABLE = -1,
    LEVEL_STATE_LOW = 0,    /**< 低电平*/
    LEVEL_STATE_HIGH = 1,   /**< 高电平*/
    
}levelStatus_e;

/**
 * @brief 报警设置的定义
 */
typedef enum
{
    ALARM_UNAVAILABLE = -1,
    ALARM_DISABLE = 0,    /**< 关闭，关闭后不报警*/
    ALARM_ENABLE,         /**< 启用，24小时都生效，触发后报警*/
    ALARM_BY_MODE,        /**< 根据模式设置生效*/
    ALARM_MAX_SET,
}alarmStatus_e;

/**
 * @brief 报警模式选择
 */
typedef enum
{
    ALARM_MODE_DISARMED = 0,  /**< 撤防*/
    ALARM_MODE_HOME = 1,      /**< 在家*/
    ALARM_MODE_AWAY = 2,      /**< 离家*/
    ALARM_MODE_NIGHT = 3,     /**< 夜间*/
    ALARM_MODE_MAX,
}alarmMode_e;

/**
 * @brief 设备类型的定义
 */
typedef enum
{
    IO_DEVICE_INPUT = 1,
    IO_DEVICE_OUTPUT,
    IO_DEVICE_TAMPER,
    IO_DEVICE_NOISE,
    
}IODeviceType_e;


/**
 * @brief 输入口触发/复位事件通知其他模块
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
    char deviceName[INPUT_DEVICE_NAME_LEN];
}inputRaiseInfo_t;

/**
 * @brief 输出口触发/复位事件通知其他模块
 */
typedef struct
{
    int32_t index; /**< 输出口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
}outputRaiseInfo_t;

typedef enum
{
    IO_TONE_NONE = 0,
    IO_TONE_INPUT_TRIGGER, /* 输入口触发 */
    IO_TONE_OUTPUT_TRIGGER,/* 输出口触发 */
    IO_TONE_TAMPER_TRIGGER,/* 防拆触发 */
    IO_TONE_NOISE_TRIGGER, /* 噪音触发 */
}IOToneType_e;

/**
 * @brief 获取电平状态的回调函数定义
 */
typedef levelStatus_e (*IODeviceStatusGetPtr)(IODeviceType_e device, int32_t index);

/**
 * @brief 设置电平状态的回调函数定义
 */
typedef status_t (*IODeviceStatusSetPtr)(IODeviceType_e device, int32_t index, levelStatus_e state);

/**
 * @brief tone音停止的回调函数定义
 */
typedef status_t (*IODeviceToneStopPtr)(IOToneType_e type);

/**
 * @brief tone音播放的回调函数定义
 */
typedef status_t (*IODeviceTonePlayPtr)(IOToneType_e type, char *name, char *path);

/**
 * @brief 检查铃声名字是否合法
 */
bool_t IODeviceCheckRingNameIsValid(char *ringName);

/**
 * @brief 发送短消息的接口
 */
status_t IODeviceSmsSendRequest(IODeviceType_e deviceType, int32_t index, char *prefix, int32_t line, char *number, char *portStr);

/**
 * @brief 输入口状态改变
 */
int32_t IODeviceInputStateChanged(int32_t index, levelStatus_e inputStatus);

/**
 * @brief 输出口状态改变
 */
int32_t IODeviceOutputStateChanged (int32_t index, levelStatus_e outputStatus);

/**
 * @brief 防拆设备状态改变
 */
int32_t IODeviceTamperStateChanged (levelStatus_e tamperStatus);

/**
 * @brief 获取电平状态的回调函数
 */
void IODeviceOutputStatusGetCbReg (IODeviceStatusGetPtr func);

/**
 * @brief 设置电平状态的回调函数
 */
void IODeviceOutputStatusSetCbReg (IODeviceStatusSetPtr func);

/**
 * @brief tone音停止的回调函数
 */
void IODeviceToneStopCbReg (IODeviceToneStopPtr func);

/**
 * @brief tone音播放的回调函数
 */
void IODeviceTonePlayCbReg (IODeviceTonePlayPtr func);

/**
 * @brief 收到ActiveUri的处理
 */
status_t IODeviceActiveUriReceived(char *uri);

/**
 * @brief security模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t IODeviceModuleInit();

/**
 * @brief security模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t IODeviceModuleUnInit();

/**
 * @brief 网页解析部分
 */
void IODeviceWebInit();

/**
 * @brief 防拆状态获取
 */
bool_t IODeviceTamperDeviceStateGet();



#ifdef __cplusplus
}
#endif

#endif

