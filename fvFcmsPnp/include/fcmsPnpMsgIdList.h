/**
 * @file fcmsPnpMsgIdList.h
 * @brief FCMS PnP 消息ID去重管理
 * 
 * @author 王世昕 2024-01-16
 */

#ifndef _FCMS_PNP_MSG_ID_LIST_H
#define _FCMS_PNP_MSG_ID_LIST_H

#include "fcmsPnpApi.h"

#define FCMS_PNP_MSG_ID_LEN 64

typedef struct
{
    char msgId[FCMS_PNP_MSG_ID_LEN];
}fcmsPnpMsgIdList_t;

status_t fcmsPnpMsgIdListInit();
status_t fcmsPnpMsgIdListUninit();
int32_t fcmsPnpMsgIdListTotalGet();
status_t fcmsPnpMsgIdAdd(char *msgId);
bool_t fcmsPnpMsgIdHaveSearch(char *msgId);
bool_t fcmsPnpMsgIdHaveCheck(char *msgId);

#endif