/**
 * @file mqttApi.h
 *
 * @brief mqtt 模块提供给外界的接口
 *
 * @author ying.chen 2023-3-13
 */

#ifndef _MQTT_API_H
#define _MQTT_API_H

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 自定义topic 收到的消息后上报此 event，参数是 mqttLogsInfo_t
 */
#define MQTT_EVENT_NORMAL_MESSAGE    "MQTT_EVENT_NORMAL_MESSAGE"
#define MQTT_EVENT_ALARM_MESSAGE     "MQTT_EVENT_ALARM_MESSAGE"
#define MQTT_EVENT_RESET_MESSAGE     "MQTT_EVENT_RESET_MESSAGE"


/**
* @brief 获取当前mqtt 是否启用报警铃声
* @param 
* @return TRUE or FALSE
*/
bool_t mqttAlarmRingStateGet();

/**
* @brief 停止报警铃声
* @param 
* @return OK or ERROR
*/
status_t mqttAlarmRingStop();

/**
* @brief 发送 public 到服务器
* @param 
* @return OK or ERROR
*/
status_t mqttTopicSend(int32_t qos, char *topicFilter, char *payload);

/**
* @brief 模块初始化
* @param 
* @return OK or ERROR
*/
status_t mqttMoudleInit();

status_t mqttMoudleUninit();

#ifdef __cplusplus
}
#endif

#endif

