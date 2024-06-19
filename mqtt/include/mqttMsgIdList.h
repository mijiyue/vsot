/**
 * @file mqttMsgIdList.h
 *
 * @brief mqtt msgId 去重
 *
 * @author Lyx 2023-5-30
 */

#ifndef _MQTT_MSG_ID_LIST_H
#define _MQTT_MSG_ID_LIST_H

#include "mqttApi.h"

typedef struct
{
    char msgId[MQTT_MSG_ID_LEN];
}mqttMsgIdList_t;

status_t mqttMsgIdListInit();
status_t mqttMsgIdListUninit();
int32_t mqttMsgIdListTotalGet();
status_t mqttMsgIdAdd(char *msgId);
bool_t mqttMsgIdHaveSearch(char *msgId);
bool_t mqttMsgIdHaveCheck(char *msgId);

#endif