/**
 * @file lcMain.h
 * @brief 梯控主处理模块头文件定义
 * @author lwq 2025-9-13
 */
#ifndef _LC_MAIN_H_
#define _LC_MAIN_H_

#include "coreBaseTypes.h"
#include "stdint.h"
#include "ulist.h"
#include "lcApi.h"
#include "egsApi.h"
#include "lcConfig.h" 

#ifdef __cplusplus
extern "C"
{
#endif

#define URL_BASE "http://"

#define BUFFER_SIZE

typedef enum
{
    LIFT_CONTROL_UNKNOWN_EVENT = -1,
    LIFT_CONTROL_CALL_LIFT,
    LIFT_CONTROL_OPEN_FLOOR_ACCESS,
    LIFT_CONTROL_INDOOR_CALL_LIFT,
    LIFT_CONTROL_AUTO_LIGHT_FLOOR,
}liftControlMsgEvent_e;

typedef struct
{
    int32_t callFloor;
}liftControlCallLiftMsgInfo_t;

typedef struct
{
    char *floorAccess;
    int32_t accessTime;
}liftControlOpenFloorAccessMsgInfo_t;


typedef struct
{
    char ownerId[EGS_NUMBER_MAX_LEN];
    char floorAccess[EGS_FLOOR_ACCESS_MAX_LEN];
}liftControlOutdoorTaskMsg_t;

typedef struct
{
    int32_t index;
}liftControlIndoorTaskMsg_t;

typedef struct 
{   
    liftControlMsgEvent_e event;
    union 
    {
        liftControlOutdoorTaskMsg_t outdoorTaskMsg;
        liftControlIndoorTaskMsg_t indoorTaskMsg;
    }data;
}liftControlTaskCenterMsgInfo_t;

typedef struct
{
    char *server1Ip;
    int32_t server1Port;
    int32_t lift1Enable;
    char *lift1UserName;
    char *lift1Passwd;
    char *server2Ip;
    int32_t server2Port;
    int32_t lift2Enable;
    char *floorNoParameter;
    char *lift2UserName;
    char *lift2Passwd;
    char *url;
    union
    {   
        liftControlCallLiftMsgInfo_t callLift;
        liftControlOpenFloorAccessMsgInfo_t openAccess;
    }data;
}liftControlMsgInfo_t;

typedef int32_t (*liftControlResultNotifyCb)(long rspCode);
status_t liftControlResultNotifyRegisterCb(liftControlResultNotifyCb cb);
#ifdef __cplusplus
}
#endif

#endif
