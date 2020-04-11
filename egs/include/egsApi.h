/**
 * @file egsApi.h
 * @brief EGS 对外开放的头文件
 * @author Candy 2020-03-30
 */

#ifndef _EGS_API_H
#define _EGS_API_H

#include "coreBaseTypes.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EGS_USERNAME_MAX_LEN       40
#define EGS_ACCESSCODE_MAX_LEN     40
#define EGS_CARD_ID_MAX_LEN        40
#define EGS_COMMENT_MAX_LEN        64
#define EGS_DEPARTMENT_MAX_LEN     64
#define EGS_NUMBER_MAX_LEN         40
#define EGS_PROFILE_MAX_LEN        64
#define EGS_LOCAL_PWD_MAX_LEN      12
#define EGS_DTMF_MAX_LEN           (40)

typedef enum
{
    KEYPAD_MODE_DISABLE,
    KEYPAD_MODE_PWD_ONLY,
    KEYPAD_MODE_DIAL_ONLY,
    KEYPAD_MODE_DIAL_PWD,
    KEYPAD_MODE_PWD_DIAL,

}keypadDialMode_e;

typedef enum
{
    DOOR_LOCK_MODE_BISTABLE,
    DOOR_LOCK_MODE_MONOSTABLE,

}doorLockMode_e;

typedef enum
{
    CARD_READER_MODE_NORNAL,
    CARD_READER_MODE_ADD,
    CARD_READER_MODE_DEL,

}cardReaderMode_e;

typedef enum
{
    EGS_CARD_NORMAL,
    EGS_CARD_ADD,
    EGS_CARD_DEL,
    EGS_CARD_SUPER,
    
}egsCardType_e;

typedef enum
{
    EGS_CARD_VALID,
    EGS_CARD_INVALID,
    
}egsCardStatus_e;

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
    
}doorOpenType_e; /*开门方式*/

typedef enum
{
    EGS_ACCESS_SOURCE_MANUAL,
    EGS_ACCESS_SOURCE_WEB,
    EGS_ACCESS_SOURCE_AP,
    
}egsAccessSource_e; /*访问列表添加方式*/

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
    EGS_INFORM_KEY_EVENT,
    EGS_INFORM_CARD_EVENT,
    EGS_INFORM_DOOR_OPEN,
    
}egsInformType_e;

typedef enum
{
    EGS_CARD_DEL_SUCCESS,
    EGS_CARD_DEL_FAIL,
    EGS_CARD_ADD_SUCCESS,
    EGS_CARD_ADD_FAIL, 
    
}egsCardInform_e;

typedef struct
{
    int32_t cardIndex;  /*读卡器索引*/
    egsCardInform_e type;
    
}egsCardInform_t;

typedef struct
{
    int32_t index; /*门索引*/
    doorOpenResult_e result;
    
}egsDoorOpenInform_t;

typedef struct
{
    egsInformType_e eventType;
    
    union
    {
        egsCardInform_t card;
        egsDoorOpenInform_t doorOpen;
    }u;
    
}egsEventInform_t;

/**
 * @brief 收到DTMF事件
 */
typedef struct
{
    char dtmf;        /**< 收到的DTMF 1-9，#,*,a,b,c,d */
    int32_t chan;     /**< 与DTMF对应的通话chan*/
    int32_t curChan;  /**< 当前通话的chan*/
    cfmCallDirection_e direction;  /**< 通话方向*/
    cfmCallState_e state;          /**< 与DTMF对应的通话状态*/
    char number[E164_LEN_MAX];     /**< 与DTMF对应的通话号码*/
    
}egsDtmfRecvInfo_t;

/**
 * @brief 收到刷卡事件
 */
typedef struct
{
    int32_t index; /*读卡器编号*/
    char cardId[E164_LEN_MAX]; /*卡号*/
    
}egsCardRecvInfo_t;

typedef struct
{
    int32_t curChan;
    int32_t newChan;
    int32_t curState;
    int32_t newState;
    char callNumber[E164_LEN_MAX];
    char posNumber[E164_LEN_MAX];
    char secNumber[E164_LEN_MAX];
    int32_t accessUsrId;
    int32_t direction;
    
}egsCallInfo_t;

status_t egsDtmfReceivedInform(egsDtmfRecvInfo_t *info);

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

