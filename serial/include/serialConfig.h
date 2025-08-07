#ifndef _SERIAL_CONFIG_H_
#define _SERIAL_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef enum
{
    VSOT_SERIAL_TYPE_INVILD = -1,
    VSOT_SERIAL_TYPE_DISABLE = 0,
    VSOT_SERIAL_TYPE_TRANSPARENT,
    VSOT_SERIAL_TYPE_MAX,

}vSotSerialType_e;

typedef struct
{
    vSotSerialType_e type;
    int32_t baudRate;
    int32_t commandSpace;
}vSotSerialConfig_t;

/**
 * @brief 获取串口配置类型
 * 
 * @return vSotSerialType_e 返回当前配置的串口类型
 */
vSotSerialType_e serialConfigTypeGet();

/**
 * @brief 获取串口配置的波特率
 * 
 * @return int32_t 当前配置的波特率值
 */
int32_t serialConfigBaudRateGet();

/**
 * @brief 获取串口配置命令间隔时间
 * 
 * @return int32_t 返回当前设置的命令间隔时间(单位:毫秒)
 */
int32_t serialConfigCommandIntervalGet();

/**
 * @brief 串口安全配置模块初始化函数
 * 
 * 该函数用于初始化串口安全配置模块，主要完成以下工作：
 * 1. 设置模块别名信息
 * 2. 注册模块配置信息
 * 3. 初始化串口配置相关数据表
 * 
 * @return status_t 返回操作状态，OK表示成功，ERROR表示失败
 */
status_t serialConfigModuleInit();

/**
 * @brief 安全配置模块反初始化函数
 * 
 * 该函数用于注销串口模式的安全配置模块。
 * 
 * @return 返回操作状态码
 */
status_t serialConfigModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif
