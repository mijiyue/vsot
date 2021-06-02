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
#define EGS_CARD_NUMBER_MAX_LEN    40
#define EGS_COMMENT_MAX_LEN        64
#define EGS_DEPARTMENT_MAX_LEN     64
#define EGS_NUMBER_MAX_LEN         40
#define EGS_TIME_MAX_LEN           64
#define EGS_LOCAL_PWD_MAX_LEN      12
#define EGS_DTMF_MAX_LEN           (40)
#define EGS_EXTRA_DATA_LEN         100
#define EGS_PROFILE_ARRAY_NUM      10
#define EGS_PROFILE_ARRAY_LEN      EGS_USERNAME_MAX_LEN*EGS_PROFILE_ARRAY_NUM
#define EGS_PICTURE_PATH_LEN       64

#define EGS_CHAN_LOCAL_INPUT     -1

typedef enum
{
    KEYPAD_MODE_INVALID = -1,
    KEYPAD_MODE_DISABLE,
    KEYPAD_MODE_PWD_ONLY,
    KEYPAD_MODE_DIAL_ONLY,
    KEYPAD_MODE_DIAL_PWD,
    KEYPAD_MODE_PWD_DIAL,

}keypadDialMode_e;

typedef enum
{
    RELAY_SWITCH_MODE_MONOSTABLE,
    RELAY_SWITCH_MODE_BISTABLE,
}relaySwitchMode_e;

typedef enum
{
    RELAY_FOLLOW_MODE_INDEP = 0,
    RELAY_FOLLOW_MODE_SYNC,
    RELAY_FOLLOW_MODE_ASYNC,
}relayFollowMode_e;

typedef enum
{
    CARD_FORMAT_8H10D = 0,
    CARD_FORMAT_6H3D5D,
    CARD_FORMAT_6H8D,
    CARD_FORMAT_8HN,
    CARD_FORMAT_8HR,
    CARD_FORMAT_6H3D5DR,
}cardFormat_e;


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
    
}egsCardType_e;

typedef enum
{
    EGS_TABLE_DISABLE,
    EGS_TABLE_ENABLE,
    EGS_TABLE_PERIOD,
}egsTableStatus_e;

typedef enum
{
    EGS_PWD_NONE = -1,
    EGS_PWD_LOCAL,
    EGS_PWD_REMOTE,
    EGS_PWD_LOCAL_AND_REMOTE,
}egsPwdType_e;


typedef enum
{
    EGS_LOCK_STAUS_UNAVAILABLE = -1,
    EGS_LOCK_STAUS_CLOSED,
    EGS_LOCK_STAUS_OPEN,
}egsLockStatus_e;

typedef enum
{
    RELAY_OPEN_TYPE_LOCALPWD = 0, /*本地密码*/
    RELAY_OPEN_TYPE_REMOTEPWD,    /*远程密码*/
    RELAY_OPEN_TYPE_CARD,         /*读卡器*/
    RELAY_OPEN_TYPE_ACTIVE_URI,   /*active URI*/
    RELAY_OPEN_TYPE_TR069,        /*tr069*/
    RELAY_OPEN_TYPE_WEB,          /*web*/
    RELAY_OPEN_TYPE_INDOOR,       /*室内开门*/
    RELAY_OPEN_TYPE_TIMEOUT,      /*超时*/
    RELAY_OPEN_TYPE_FACE,      /*超时*/
    
    RELAY_OPEN_TYPE_MAX,
    
}relayOpenType_e; /*开门方式*/

typedef enum
{
    EGS_ACCESS_SOURCE_MANUAL,
    EGS_ACCESS_SOURCE_WEB,
    EGS_ACCESS_SOURCE_AP,
    
}egsAccessSource_e; /*访问列表添加方式*/

typedef enum
{
    RELAY_OPEN_SUCCESS,  /*开门成功*/
    RELAY_OPEN_FAILED,   /*开门失败*/
}relayOpenResult_e;

typedef enum
{
    EGS_RELAY_INVALID = -1,
    EGS_RELAY_1,          /*门1*/
    EGS_RELAY_2,          /*门2*/
    EGS_RELAY_ALL,        /*所有门*/
    EGS_RELAY_MAX,
}egsRelay_e;


/*
 * @ brief 循环类型
 */
typedef enum
{
    EGS_PROFILE_REPAT_NONE,       /* 不循环 */
    EGS_PROFILE_REPAT_DAILY,      /* 每天 */
    EGS_PROFILE_REPAT_WEEKLY,     /* 每周 */
    EGS_PROFILE_REPAT_MONTHLY,    /* 每月 */
    EGS_PROFILE_REPAT_TYPE_MAX
}egsProfileRepeatType_e;

/**
 * @brief 控制门锁设备回调函数类型
 */
typedef status_t (*egsRelayCtrCb)(int32_t relayIndex, int32_t cmd);

/**
 * @brief 获取门锁设备状态回调函数类型
 */
typedef int32_t (*egsRelayStatusGetCb)(int32_t relayIndex);


typedef struct
{
    egsRelayCtrCb relayCtrl;
    egsRelayStatusGetCb relayStatusGet;
    egsRelayStatusGetCb sensorStatusGet;
}egsRelayCtrlFunc_t;

/**
 * @brief 添加人脸信息
 * @param picturePath 图片路径，为空表示通过摄像头自己取
 * @return face Id
 */

typedef int32_t (*egsFaceAddCb)(char *picturePath);

/**
 * @brief 添加人脸信息
 * @param face Id 
 * @return OK/ERROR
 */
typedef status_t (*egsFaceDelCb)(int32_t faceId);

/**
 * @brief 设置刷脸工作模式 
 * @param mode  0:normal  1:add   
 * @return OK/ERROR
 */
typedef status_t (*egsFaceModeSetCb)(int32_t mode);

typedef struct
{
    egsFaceAddCb faceAdd;
    egsFaceDelCb faceDel;
    egsFaceModeSetCb faceModeSet;
}egsFaceCtrlFunc_t;


/**
 * @brief 收到DTMF事件
 */
typedef struct
{
    char dtmf;            /**< 收到的DTMF 1-9,#,* */
    int32_t chan;         /**< 与DTMF对应的通话chan*/
    char number[E164_LEN_MAX];     /**< 与DTMF对应的通话号码*/
}egsDtmfEvent_t;

/**
 * @brief 收到刷卡事件
 */
typedef struct
{
    int32_t index; /*读卡器编号*/
    char cardId[E164_LEN_MAX]; /*卡号*/
    
}egsCardRecvInfo_t;

/**
 * @brief 刷脸事件
 */
typedef struct
{
    int32_t faceId;
    char path[EGS_PICTURE_PATH_LEN];
}egsFaceRecvInfo_t;

/**
 * @brief callChanged事件信息
 */
typedef struct
{
    int32_t chan;
    cfmCallState_e state;
    
}egsCallEvent_t;


typedef struct
{
    int32_t isAlways;
    relayOpenResult_e result;
    relayOpenType_e type;
    egsRelay_e relayIndex;
    char userName[EGS_USERNAME_MAX_LEN];
    char extra[EGS_EXTRA_DATA_LEN];
    char recordPic[EGS_PICTURE_PATH_LEN];
    char currentPic[EGS_PICTURE_PATH_LEN];
}egsRelayOpenInfo_t;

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

/**
 * @brief egs web 模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t egsWebModuleInit();


status_t egsInformRelayClose(egsRelayOpenInfo_t *info);

status_t egsInformRelayOpen(egsRelayOpenInfo_t *info);

status_t egsInformFace(int32_t faceId, char *picturePath);

status_t egsInformCard(int32_t cardReaderIndex, char *cardNumber);

status_t egsInformLocalDtmf(vCoreKey_e key, vCoreKeyStatus_e status);

#ifdef __cplusplus
}
#endif

#endif

