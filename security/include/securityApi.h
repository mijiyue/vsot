/**
 * @file securityApi.h
 * @brief 安防模块对外提供的API
 * @author Candy 2018-12-05
 */
#ifndef _VSOT_SECURITY_API_H_
#define _VSOT_SECURITY_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define SECURITY_SERVER_ADDR_LEN  128

#define IM_SECURITY_INPUT_TRIGGER    "IM_SECURITY_INPUT_TRIGGER"
#define IM_SECURITY_OUTPUT_TRIGGER   "IM_SECURITY_OUTPUT_TRIGGER"
#define IM_SECURITY_TAMPER_TRIGGER   "IM_SECURITY_TAMPER_TRIGGER"

/**
 * @brief 输入口触发/复位事件通知其他模块
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
}imInputRaiseInfo_t;

/**
 * @brief 输出口触发/复位事件通知其他模块
 */
typedef struct
{
    int32_t index; /**< 输出口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
}imOutputRaiseInfo_t;


/**
 * @brief security模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleInit();

/**
 * @brief security模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleUnInit();

/**输入口，输出口，安防 对应用层提供的接口定义**/

/**
 * @brief 输入口，输出口，安防状态变化上报给应用层的event名字定义
 */
#define DM_EVENT_INPUT_STATE   "DM_EVENT_INPUT_STATE"
#define DM_EVENT_OUTPUT_STATE  "DM_EVENT_OUTPUT_STATE"
#define DM_EVENT_TAMPER_STATE  "DM_EVENT_TAMPER_STATE"

/**
 * @brief 输入口的状态定义
 */
typedef enum
{
    DM_INPUT_STATE_UNAVAILABLE = -1, /**< 状态获取失败*/
    DM_INPUT_STATE_LOW = 0,    /**< 低电平*/
    DM_INPUT_STATE_HIGH = 1,   /**< 高电平*/
    
}dmInputStatus_e;

/**
 * @brief 输出口的状态定义
 */
typedef enum
{
    DM_OUTPUT_STATE_UNAVAILABLE = -1,  /**< 状态获取失败*/
    DM_OUTPUT_STATE_LOW = 0,    /**< 低电平*/
    DM_OUTPUT_STATE_HIGH = 1,   /**< 高电平*/
    
}dmOutputStatus_e;

/**
 * @brief 防拆的状态定义
 */
typedef enum
{
    DM_TAMPER_STATE_UNAVAILABLE = -1, /**< 状态获取失败*/
    DM_TAMPER_STATE_OFF = 0,  /**< 防拆口未触发*/
    DM_TAMPER_STATE_ON = 1,   /**< 防拆口触发*/
    
}dmTamperStatus_e;

/**
 * @brief 输入口状态变化上报给应用层的数据定义
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    dmInputStatus_e inputStatus;    /**< 输入口的状态，高低电平*/
}dmInputRaiseInfo_t;

/**
 * @brief 输出口状态变化上报给应用层的数据定义
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    dmOutputStatus_e outputStatus;    /**< 输出口的状态，高低电平*/
}dmOutputRaiseInfo_t;

/**
 * @brief 防拆状态变化上报给应用层的数据定义
 */
typedef struct
{
    dmTamperStatus_e tamperStatus;    /**< 防拆的状态*/
}dmTamperRaiseInfo_t;

/**
 * @brief 获取输入口的状态
 * @param index 输入口编号，从1开始
 * @return 返回获取到的输入口的状态，获取失败返回-1
 */
dmInputStatus_e dmInputStatusGet(int32_t index);

/**
 * @brief 获取输出口的状态
 * @param index 输出口编号，从1开始
 * @return 返回获取到的输出口的状态，获取失败返回-1
 */
dmOutputStatus_e dmOutputStatusGet(int32_t index);

/**
 * @brief 设置输出口的状态
 * @param index 输出口的编号，从1开始
 * @param status 要设置的输出口的状态
 * @return OK/ERROR
 */
status_t dmOutputStatusSet(int32_t index, dmOutputStatus_e status);

/**
 * @brief 获取防拆口的状态
 * @param void
 * @return 返回获取到的防拆口的状态，获取失败返回-1
 */
dmTamperStatus_e dmTamperStatusGet();

/**
 * @brief 设置防拆口的状态
 * @param 要设置的防拆口的状态
 * @return 返回OK/ERROR
 */
status_t dmTamperStatusSet(dmTamperStatus_e status);


/*cti active Uri 的修改*/

/**
 * @brief activeUri回调函数定义
 * @param queryString activeUri需要解析的字符串
 */
typedef status_t (*ctiActiveUriProcessCb)(char *queryString);

/**
 * @brief active Uri提供事件解析的注册接口，供产品自己解析activeUri事件
 * 例如:http://话机ip/cgi-bin/ConfigManApp.com?egs&output1=xxxx
 * @param cb 回调函数
 * @return OK/ERROR
 */
status_t ctiActiveUriProcessFuncRegister(ctiActiveUriProcessCb cb);

#ifdef __cplusplus
}
#endif

#endif

