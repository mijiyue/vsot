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

#define EGS_PICTURE_PATH          "/userdata/etc/default/picture"
#define EGS_FEATURE_PATH          "/userdata/etc/default/feature"

#define EGS_EVENT_REPORT           "EGS_EVENT_REPORT"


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
#define EGS_PATH_LEN               128

#define EGS_INVALID_FACE_ID      -1

/**
 * @brief egs收到的事件类型
 */
typedef enum
{
    EGS_STATUS_NORMAL = 0,      /*正常状态*/
    EGS_STATUS_KEYPAD_INPUT,    /*键盘密码输入状态*/
    EGS_STATUS_REMOTE_INPUT,    /*远端密码输入状态*/
    EGS_STATUS_CARD_ADD,        /*加卡状态*/
    EGS_STATUS_CARD_DEL,        /*减卡状态*/
    EGS_STATUS_FACE_ADD,        /*加脸状态*/
    EGS_STATUS_FACE_DEL,        /*减脸状态*/
}egsStatus_e;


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
    EGS_LOCK_STAUS_INVALID = -1,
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
    RELAY_OPEN_TYPE_FACE,         /*人脸*/
    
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
 * @brief egs上报的事件类型
 */
typedef enum
{
    EGS_REPORT_STATUS_UPDATE = 0,      /*状态更新*/
    EGS_REPORT_KEYPAD_INPUT,           /*键盘密码输入*/
    EGS_REPORT_RELAY_OPEN,             /*开门成功或失败*/
    EGS_REPORT_RELAY_CLOSE,            /*关门*/
    EGS_REPORT_CARD_ADD,               /*加卡成功或失败*/
    EGS_REPORT_CARD_DEL,               /*减卡成功或失败*/
    EGS_REPORT_FACE_ADD,               /*加脸成功或失败*/
    EGS_REPORT_FACE_DEL,               /*减脸成功或失败*/

    EGS_REPORT_MAX,                    /*减脸成功或失败*/
}egsReportType_e;

/**
 * @brief 上报键盘事件
 */
typedef struct
{
    egsStatus_e preStatus;     /**< 前一个状态*/
    egsStatus_e newStatus;     /**< 新状态*/
}egsStatusReport_t;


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
 * @param facedid  人脸Id
 * @param picPath 图片路径
 * @return OK/ERROR 成功后会将特征值存在 EGS_FEATURE_PATH 路径下 名字是faceId
 */
typedef status_t (*egsFaceAddCb)(int32_t facedid, char *picPath);

/**
 * @brief 删除人脸信息
 * @param face Id 
 * @return OK/ERROR
 */
typedef status_t (*egsFaceDelCb)(int32_t faceId);


typedef struct
{
    egsFaceAddCb faceAdd;
    egsFaceDelCb faceDel;
}egsFaceCtrlFunc_t;

typedef struct
{
    int32_t isAlways;
    relayOpenResult_e result;
    relayOpenType_e type;
    egsRelay_e relayIndex;
    char userName[EGS_USERNAME_MAX_LEN];
    char extra[EGS_EXTRA_DATA_LEN];
    char recordPic[EGS_PATH_LEN];
    char currentPic[EGS_PATH_LEN];
}egsRelayOpenInfo_t;

/**
 * @brief 上报键盘事件
 */
typedef struct
{
    char dtmf;                          /**< 本次输入的DTMF 1-9,#,* */
    char dtmfBuf[EGS_DTMF_MAX_LEN];     /**< 总共输入的dtmf*/
}egsKeypadReport_t;


/**
 * @brief egs上报事件的参数定义 
 */
typedef struct
{
    egsReportType_e type;                  /*egs上报的事件类型*/

    union
    {
        egsStatusReport_t statusInfo;        /*状态信息*/
        egsKeypadReport_t keypadInfo;        /*键盘信息*/
        egsRelayOpenInfo_t openInfo;         /*开、关门信息*/
    }u;
    
}egsReportInfo_t;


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

status_t egsRelayDeviceRegister(egsRelayCtrlFunc_t *ctrl);

status_t egsFaceDeviceRegister(egsFaceCtrlFunc_t *ctrl);

/**
 * @brief egs web 模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t egsWebModuleInit();


status_t egsInformRelayClose(egsRelayOpenInfo_t *info);

status_t egsInformRelayOpen(egsRelayOpenInfo_t *info);

status_t egsInformFace(int32_t faceId, char *picPath);

status_t egsInformCard(int32_t cardReaderIndex, char *cardNumber);

status_t egsInformKey(vCoreKey_e key, vCoreKeyStatus_e status);

#ifdef __cplusplus
}
#endif

#endif

