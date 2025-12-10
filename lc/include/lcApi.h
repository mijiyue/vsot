/**
 * @file lcApi.h
 * @brief 梯控 模块对外提供的API
 * @author lwq 2025-9-13
 */
#ifndef _LC_API_H_
#define _LC_API_H_

#include "coreBaseTypes.h"
#include "stdint.h"
#include "ulist.h"
#include "egsApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define LIFT_CONTROL_PREFIX   "Lift"

#define LIFT_DIR_UP     0
#define LIFT_DIR_DOWN   1
#define LIFT_DIR_BOTH   2

#define LIFT_CONTROL_OPEN_DOOR_EVENT   "LIFT_CONTROL_OPEN_DOOR_EVENT"
#define LIFT_CONTROL_FCMS_CFG_EVENT    "LIFT_CONTROL_FCMS_CFG_EVENT"

#define LIFT_CONTROL_FLOOR_NO_PARAMETER_DEFAULT          "$floor"
#define LIFT_CONTROL_URL_TRIGER_SPECIFIC_FLOOR_DEFAULT   "/cgi-ec?floor=$floor&cmd=obp"
#define LIFT_CONTROL_URL_TRIGER_ALL_FLOORS_DEFAULT       "/cgi-ec?floor=ALL&cmd=obp"
#define LIFT_CONTROL_URL_CLOSE_ALL_FLOORS_DEFAULT        "/cgi-ec?floor=None&cmd=obp"
#define LIFT_CONTROL_USERNAME_DEFAULT           "admin"
#define LIFT_CONTROL_PASSWD_DEFAULT             "admin"
#define LIFT_CONTROL_SERVER_IP_DEFAULT          "192.168.0.1"

#define LIFT_CONTROL_SERVER_PORT_DEFAULT          80
#define LIFT_CONTROL_LIFT_ENABLE_DEFAULT          0
#define LIFT_CONTROL_BEGIN_FLOOR_DEFAULT          1
#define LIFT_CONTROL_DEVICE_LOCATION_DEFAULT      1
#define LIFT_CONTROL_OPEN_ACCESS_TIME_DEFAULT     60
#define LIFT_CONTROL_INDOOR_LIFT_ENABLE_DEFAULT   0
#define LIFT_CONTROL_POSITION_DEFAULT             0
#define LIFT_CONTROL_INDOOR_LIFT1_URL_DEFAULT     "http://admin:admin@192.168.0.1:80/cgi-ec?floor=1&cmd=ce&role=123456"
#define LIFT_CONTROL_INDOOR_LIFT2_URL_DEFAULT     "http://admin:admin@192.168.0.1:80/cgi-ec?floor=1&cmd=ce&role=123456"

status_t callLift(int32_t index);
status_t lcWebModuleInit();
status_t liftControlMoudleInit();

#ifdef __cplusplus
}
#endif

#endif
