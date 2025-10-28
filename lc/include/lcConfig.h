/**
 * @file lcConfig.h
 * @brief 梯控模块
 * @author lwq 2025-9-13
 */
#ifndef _LC_CONFIG_H_
#define _LC_CONFIG_H_

#include "coreBaseTypes.h"
#include "stdint.h"
#include "ulist.h"
#include "egsApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define USERNAME_LEN_MAX 64
#define PASSWORD_LEN_MAX 64
#define NAME_LEN_MAX 128
#define VALUE_LEN_MAX 128
#define BRAND_NAME_LEN_MAX 128

#define IP_LEN_MAX 64
#define MAC_LEN_MAX 64

#define LIFT_URL_LEN_MAX 256
#define FLOOR_NO_PARAMETER_LEN_MAX 64

#define LIFT_LABLE_LEN_MAX 128

#define LIFT_HTTP_URL_LEN_MAX 256

#define LIFT_CONTROL_LIFT_MAX 2

typedef struct 
{
    char *server1Ip;
    int32_t server1Port;
    int32_t enableLift1;
    char *lift1UserName;
    char *lift1Passwd;
    char *server2Ip;
    int32_t server2Port;
    int32_t enableLift2;
    char *lift2UserName;
    char *lift2Passwd;

    char *floorNoParameter;
    char *urlToTrigerSpecificFloor;
    char *urlToTrigerAllFloors;
    char *urlToCloseAllFloors;
    int32_t beginFloor;
    int32_t openTime;
}vSotLiftControlConfig_t;

typedef struct 
{
    int32_t liftEnable;
    int32_t liftIcon;
    char *liftLable;
    char *liftHttpUrl;
}vSotLiftControlIndoorConfig_t;

typedef struct 
{
    int32_t deviceLocation;
}vSotLiftControlCommonConfig_t;

addr_t getLiftControlServer1Ip();
addr_t getLiftControlServer2Ip();
int32_t getLiftControlServer1Port();
int32_t getLiftControlServer2Port();
int32_t getLiftControlLift1Enable();
int32_t getLiftControlLift2Enable();
addr_t getLiftControlLift1UserName();
addr_t getLiftControlLift2UserName();
addr_t getLiftControlLift1Passwd();
addr_t getLiftControlLift2Passwd();
addr_t getLiftControlFloorNoParameter();
addr_t getLiftControlUrlToTrigerSpecificFloor();
addr_t getLiftControlUrlToTrigerAllFloors();
addr_t getLiftControlUrlToCloseAllFloors();
int32_t getLiftControlBeginFloor();
int32_t getLiftControlDeviceLocation();
int32_t getLiftControlOpenTime();

int32_t getIndoorLiftControlLiftEnable(int32_t index);
int32_t getIndoorLiftControlLiftIcon(int32_t index);
addr_t getIndoorLiftControlLiftLable(int32_t index);
addr_t getIndoorLiftControlLiftHttpUrl(int32_t index);

status_t liftControlConfigModuleInit();

#ifdef __cplusplus
}
#endif

#endif
