/**
 * @file securityApi.h
 * @brief 安防模块对外提供的API
 * @author Candy 2018-12-05
 */
#ifndef _VSOT_SECURITY_API_H_
#define _VSOT_SECURITY_API_H_

#include "coreBaseTypes.h"
#include "pfmEvent.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define SECURITY_SERVER_ADDR_LEN  128
#define INPUT_DEVICE_NAME_LEN 128
#define IM_EXTRA_DATA_LEN         128
#define IM_TEMP_VALUE_LEN         12
#define IM_SECURITY_NUMBER_LEN           40
#define IM_SECURITY_SMS_LEN             (512)

#define IM_SECURITY_MODE_NUM           3

#define IM_SECURITY_INPUT_TRIGGER    "IM_SECURITY_INPUT_TRIGGER"
#define IM_SECURITY_OUTPUT_TRIGGER   "IM_SECURITY_OUTPUT_TRIGGER"
#define IM_SECURITY_TAMPER_TRIGGER   "IM_SECURITY_TAMPER_TRIGGER"
#define IM_SECURITY_VMD_TRIGGER      "IM_SECURITY_VMD_TRIGGER"
#define IM_SECURITY_DOOR_SENSOR_TRIGGER       "IM_SECURITY_DOOR_SENSOR_TRIGGER"
#define IM_SECURITY_RECEIVE_CARD_TRIGGER      "IM_SECURITY_RECEIVE_CARD_TRIGGER"
#define IM_SECURITY_PERSON_DETECT_TRIGGER     "IM_SECURITY_PERSON_DETECT_TRIGGER"
#define IM_SECURITY_PERSON_DETECT_EXIT        "IM_SECURITY_PERSON_DETECT_EXIT"

#define IM_EVENT_RELAY_OPEN    "IM_EVENT_RELAY_OPEN"
#define IM_EVENT_RELAY_CLOSE   "IM_EVENT_RELAY_CLOSE"
#define IM_EVENT_SMART_HOME_RELAY_TRIGGER "IM_EVENT_SMART_HOME_RELAY_TRIGGER"

typedef enum
{
    IM_SMART_HOME_RELAY_CLOSE = 0,
    IM_SMART_HOME_RELAY_OPEN,
} imSmartHomeRelayAction_e;

typedef struct
{
    int32_t relayNo;
    int32_t action;
} imSmartHomeRelayInfo_t;


typedef enum {
    SECURITY_CONFIG_SNAPSHOT_NONE             = 0,
    SECURITY_CONFIG_SNAPSHOT_SCENE_BIT        = (1 << 0),  // 场景图（第1位）
    SECURITY_CONFIG_SNAPSHOT_FACE_BIT         = (1 << 1),  // 场景图中的人脸图（第2位）
    SECURITY_CONFIG_SNAPSHOT_FACE_RECOGNITION_BIT = (1 << 2),  // 用于人脸识别的图 (第3位)
    SECURITY_CONFIG_SNAPSHOT_ALL_BITS = SECURITY_CONFIG_SNAPSHOT_SCENE_BIT | SECURITY_CONFIG_SNAPSHOT_FACE_BIT | SECURITY_CONFIG_SNAPSHOT_FACE_RECOGNITION_BIT,
} SecurityConfigSnapshotMode_e;

typedef enum
{
    IM_TABLE_SUCCESS = 0,
    IM_TABLE_ERROR = -1,
    IM_TABLE_EXISTING = -2,
    IM_TABLE_FULL = -3,
    IM_TABLE_NO_EXISTING = -4,
    IM_TABLE_INVALID_INFO = -5,
    IM_TABLE_PWD_EMPTY = -6,
    IM_TABLE_PWD_EXIST = -7,
    IM_TABLE_NUMBER_EMPTY = -8,
    IM_TABLE_CARD_EMPTY = -9,
    IM_TABLE_CARD_EXIST = -10,
    IM_TABLE_NAME_EMPTY = -11,
    IM_TABLE_NAME_EXIST = -12,
    IM_TABLE_INVALID_FACE = -13,
    IM_TABLE_REFID_EXIST = -14,
    IM_TABLE_FACEID_EXIST = -15,
    IM_TABLE_SAME_PERSON_CHECK = -16,
    IM_TABLE_BLUETOOTHUSRID_EXIST = -17,
}imTableExecResult_e;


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

    /*output*/
    RELAY_OPEN_TYPE_INPUT,        /*输入口*/
    RELAY_OPEN_TYPE_SMS,          /*短消息*/
    
    RELAY_OPEN_TYPE_CALL_STATE,   /*通话状态*/
    RELAY_OPEN_TYPE_DSS,          /*dss key*/
    RELAY_OPEN_TYPE_HTTP_API,     /*push xml*/
    RELAY_OPEN_TYPE_TIME_PLAN,    /*定时*/
    
    RELAY_OPEN_TYPE_QR_CODE,      /*二维码*/
    RELAY_OPEN_TYPE_ONVIF,        /*onvif*/
    RELAY_OPEN_TYPE_MQTT,         /*mqtt*/
    RELAY_OPEN_TYPE_BLUETOOTH,    /*蓝牙*/
    RELAY_OPEN_TYPE_LINE_REG_FAIL,     /*line线注册失败*/
    RELAY_OPEN_TYPE_SMART_HOME,        /*智能家居*/

    /*多重认证*/
    RELAY_OPEN_TYPE_CARD_AND_PWD = 30,  /*卡与本地密码*/
    RELAY_OPEN_TYPE_FACE_AND_CARD, /*人脸与卡*/
    RELAY_OPEN_TYPE_FACE_AND_PWD,  /*人脸与本地密码*/

    RELAY_OPEN_TYPE_MAX,
    
}relayOpenType_e; /*打开方式*/

typedef enum
{
    RELAY_OPEN_SUCCESS,  /*开门成功*/
    RELAY_OPEN_FAILED,   /*开门失败*/
}relayOpenResult_e;


typedef enum
{
    RELAY_INVALID = -1,
    RELAY_1,          /*继电器1*/
    RELAY_2,          /*继电器2*/
    RELAY_ALL,        /*所有继电器*/
    RELAY_MAX = RELAY_ALL,
}relayIndex_e;

/**
 * @brief relay 控制失败的原因
 */
typedef enum
{
    RELAY_REASON_NONE = 0,
    RELAY_REASON_PWD_ERROR,      /*密码错误*/
    RELAY_REASON_CARD_ERROR,     /*卡号错误*/
    RELAY_REASON_FACE_ERROR,     /*人脸错误*/
    RELAY_REASON_IDENTIFY_ERROR, /*身份证错误*/
    RELAY_REASON_TIME_FAIL,      /*时间段错误*/
    RELAY_REASON_TEMP_FAIL,      /*温度错误*/
    RELAY_REASON_DISABLE,        /*条目被关闭*/
    RELAY_REASON_QR_CODE_FAIL,   /*二维码错误*/
    RELAY_REASON_HEALTH_CODE_YELLOW, /*健康码异常(黄码)*/
    RELAY_REASON_HEALTH_CODE_RED,    /*健康码异常(红码)*/
    RELAY_REASON_HEALTH_CODE_GRAY,   /*健康码异常(灰码)*/
    RELAY_REASON_MASK_FAIL,          /*未带口罩*/
    RELAY_REASON_NUCLEIC_ACID_POSITIVE,   /*核酸异常(阳性)*/
    RELAY_REASON_NUCLEIC_ACID_INVALID,    /*核酸无效*/
    RELAY_REASON_ANTIGEN_POSITIVE,        /*抗原异常(阳性)*/
    RELAY_REASON_ANTIGEN_INVALID,         /*抗原结果未知*/
    RELAY_REASON_VERIFICATION_FAIL,       /*核验异常*/
    RELAY_REASON_CHECK_IDCARD_TIMEOUT,    /*人证核验超时*/
    RELAY_REASON_CHECK_HEALTH_CODE_TIMEOUT,    /*健康码超时*/
    RELAY_REASON_HEALTH_CODE_INQUIRE_FAIL,    /*健康码查询失败*/
                                            //reason 21 网页显示门锁无效 暂时跳过21
    RELAY_REASON_CARD_TIMEOUT = 22,                /*刷卡超时*/
    RELAY_REASON_FACE_TIMEOUT,                /*刷脸超时*/
    RELAY_REASON_PWD_TIMEOUT,                 /*输入密码超时*/
    RELAY_REASON_BLUETOOTH_ID_ERROR,          /*蓝牙用户id错误*/
    RELAY_REASON_INTERLOCK_RULE_ERROR,        /*互锁规则检查错误*/

    RELAY_REASON_PWD_NOT_SUPPORT,            /*密码不支持*/
    RELAY_REASON_CARD_NOT_SUPPORT,           /*卡不支持*/
    RELAY_REASON_FACE_NOT_SUPPORT,           /*人脸不支持*/
    RELAY_REASON_IDENTIFY_NOT_SUPPORT,       /*身份证不支持*/
    RELAY_REASON_QR_CODE_NOT_SUPPORT,        /*二维码不支持*/
    RELAY_REASON_BLUETOOTH_NOT_SUPPORT,      /*蓝牙不支持*/
    RELAY_REASON_TEMP_NOT_SUPPORT,           /*温度不支持*/
    RELAY_REASON_HEALTH_CODE_NOT_SUPPORT,    /*健康码不支持*/
    RELAY_REASON_MASK_NOT_SUPPORT,           /*口罩不支持*/
}relayReason_e;

/**
 * @brief onvif事件信息
 */
typedef struct
{
    int32_t relayIndex;
    bool_t relayStatus;
}imSecurityOnvifEvent_t;

typedef struct 
{
    int32_t line;
    pfmLineState_e state;

}imSecurityLineRegState_t;

/**
 *@brief 传感器类型的定义
 */
typedef enum
{
    ZONE_TYPE_SMOKE = 0,    /**< 烟雾报警*/
    ZONE_TYPE_INFRARED = 1, /**< 红外报警*/
    ZONE_TYPE_GAS,          /**< 天然气报警*/
    ZONE_TYPE_DOOR,         /**< 门禁报警*/
}imInputZoneType_e;

/**
 * @brief 报警模式选择
 */
typedef enum
{
    IM_ALARM_MODE_NONE = -2,  /**< 不支持布防*/
    IM_ALARM_MODE_DISARMED,  /**< 撤防*/
    IM_ALARM_MODE_HOME,      /**< 在家*/
    IM_ALARM_MODE_AWAY,      /**< 离家*/
    IM_ALARM_MODE_NIGHT,     /**< 夜间*/
    IM_ALARM_MODE_MAX,
}imAlarmMode_e;

/**
 * @brief 报警设置的定义
 */
typedef enum
{
    IM_ALARM_UNAVAILABLE = -1,
    IM_ALARM_DISABLE = 0,    /**< 关闭，关闭后不报警*/
    IM_ALARM_BY_MODE,        /**< 根据模式设置生效*/
    IM_ALARM_ENABLE,         /**< 启用，24小时都生效，触发后报警*/
    IM_ALARM_MAX_SET,
}imAlarmStatus_e;

/**
 * @brief 输入口触发/复位事件通知其他模块
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
    char deviceName[INPUT_DEVICE_NAME_LEN]; /*设备名字*/
    imInputZoneType_e inputZoneType;  /*传感器类型*/
}imInputRaiseInfo_t;

/**
 * @brief 输出口触发/复位事件通知其他模块
 */
typedef struct
{
    int32_t index; /**< 输出口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
    int32_t mode;    /*输出口的模式*/
}imOutputRaiseInfo_t;

/**
 * @brief 短消息事件信息
 */
typedef struct
{
    int32_t line;
    char number[IM_SECURITY_NUMBER_LEN];
    char content[IM_SECURITY_SMS_LEN];
    
}imSecuritySmsEvent_t;

typedef struct
{
    int32_t index;
    bool_t enableSipLineChanged;
    bool_t sipLineChanged;
    bool_t waitingTimeChanged;
    bool_t resetCodeChanged;
}imOutputLineRegConfigEvent_t;

typedef enum {
    IM_SENSOR_EVENT_NONE,
    IM_SENSOR_EVENT_DOOR_CLOSED,     //开门后检测到门超时关了
    IM_SENSOR_EVENT_DOOR_NOT_CLOSED,  //开门后检测到门超时没关
    IM_SENSOR_EVENT_FORCED_OPEN,     //门磁检测到非法开门   
} imSensorEventType_e;

/**
 * @brief sensor触发/复位事件通知其他模块
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    int32_t trigger;  /*0是复位，1是触发*/
    imSensorEventType_e eventType;
}imSensorRaiseInfo_t;


/**
 * @brief 检查铃声名字是否合法
 */
bool_t imSecurityCheckRingNameIsValid(char *ringName);

/**
 * @brief 发送短消息的接口
 */
status_t imSecuritySmsSendRequest(char *prefix, int32_t line, char *number, char *portStr);

/**
 * @brief 发送短消息的接口
 */
status_t imSecurityInputResetSendMqtt(imInputRaiseInfo_t *info);

/**
 * @brief 停止播放输入口触发铃声的接口
 */
status_t imSecurityInputRingToneTimeOutProcess(int32_t index);

/**
 * @brief Vdm是否开启
 * @param int32_t
 * @param 开启为1.关闭为0
 */
int32_t securityConfigGetEnableVdm();

/**
 * @brief 布防模式改变处理函数
 * @param mode　布防模式
 * @param OK/ERROR
 */
status_t securityAlarmZoneChangeProcess(imAlarmMode_e mode);


int32_t imSecurityInputStateGet(int32_t index);
int32_t imSecurityOutputStateGet(int32_t index);

/**
 * @brief 判断输出口是否处于触发(打开)状态
 * @param relayNo 输出口编号，从1开始
 * @return 1=打开 0=关闭或无效
 */
int32_t imSecurityOutputIsActive(int32_t relayNo);

/**
 * @brief 获取当前互锁规则是否正常生效(需要至少两个输出口开启互锁)

 */
int32_t imSecurityOutputInterlockRuleEnableCheck();

/**
 * @brief 检查当前的输出口索引是否通过互锁检查

 */
int32_t imSecurityOutputCheckInterlock(int32_t doorIndex);


/**
 * @brief security模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleInit();

/**
 * @brief security输入输出等口的状态获取
 * @param void
 * @param OK/ERROR
 */
status_t securityStateInit();

/**
 * @brief security模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t securityModuleUnInit();

/**
 * @brief security模块的布防延迟处理函数
 */
status_t imSecurityArmedDelayHdl(imAlarmMode_e mode, int32_t index);

/**
 * @brief security模块的布防模式改变后触发url处理函数
 */
status_t securityActionUrlTriggerProcess(imAlarmMode_e mode);

#ifdef __cplusplus
}
#endif

#endif

