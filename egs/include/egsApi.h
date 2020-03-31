/**
 * @file egsApi.h
 * @brief EGS 对外开放的头文件
 * @author Candy 2020-03-30
 */

#ifndef _EGS_API_H
#define _EGS_API_H

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    EGS_LOCK_STAUS_UNAVAILABLE = -1,
    EGS_LOCK_STAUS_CLOSED,
    EGS_LOCK_STAUS_OPEN,
    EGS_LOCK_STAUS_IN_AUTH,
    
}egsLockStatus_e;

typedef enum
{
    DOOR_OPEN_TYPE_LOCALPWD = 0, /*本地密码*/
    DOOR_OPEN_TYPE_REMOTEPWD,    /*远程密码*/
    DOOR_OPEN_TYPE_CARD,         /*读卡器*/
    DOOR_OPEN_TYPE_ACCESSCODE,   /*访问码*/
    DOOR_OPEN_TYPE_ACTIVE_URI,   /*active URI*/
    DOOR_OPEN_TYPE_TR069,        /*tr069*/
    DOOR_OPEN_TYPE_WEB,          /*web*/

    DOOR_OPEN_TYPE_MAX,
    
}doorOpenType_e;

typedef enum
{
    DOOR_OPEN_SUCCESS,  /*开门成功*/
    DOOR_OPEN_FAILED,   /*开门失败*/
    DOOR_AUTH_SUCCESS,  /*双重认证的情况*/
    DOOR_AUTH_FAILED,   /*双重认证的情况*/

}doorOpenResult_e;

typedef enum
{
    FAIL_REASON_DOUBLE_AUTH, 

}doorFailReason_e;

typedef enum
{
    DOOR_STATE_OPEN,  /*门打开*/
    DOOR_STATE_AUTH,
    DOOR_STATE_CLOSE, /*门关闭*/
    
}doorState_e;


/**
 * @brief egs 模块初始化接口
 * @return OK/ERROR
 */
status_t egsMoudleInit();

/**
 * @brief egs 模块退出接口
 * @return OK/ERROR
 */
status_t egsMoudleUnInit();

#ifdef __cplusplus
}
#endif

#endif

