/**
 * @file egsMain.h
 * @brief EGS 主处理模块头文件定义
 * @author Candy 2020-03-30
 */

#ifndef _EGS_MAIN_API_H
#define _EGS_MAIN_API_H

#include "coreBaseTypes.h"
#include "storageApi.h"
#include "egsApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EGS_EVENT_ACTIVE_URI_EVENT  "EGS_EVENT_ACTIVE_URI_EVENT"


#define EGS_CTI_PARAM_KEY        "key"
#define EGS_CTI_PARAM_VALUE_LOCK "F_LOCK"
#define EGS_CTI_PARAM_CODE       "code"

#define EGS_TASK_NAME            "egsTask"
#define EGS_TASK_PRIORITY        104
#define EGS_TASK_STACK_SIZE      64*1024
#define EGS_MSG_NUM_MAX          32
#define EGS_DTMF_INPUT_TIMEOUT  (5)        /*单位秒*/
#define EGS_CARD_TIMEOUT        (180) /*单位秒*/
#define EGS_MULTI_CHECK_TIMEOUT        (10) /*单位秒*/


#define EGS_CARD_EXPORT           "/cgi-bin/egsCard"
#define EGS_PWD_EXPORT            "/cgi-bin/egsPwd"
#define ESG_TIME_PROFILE_EXPORT   "/cgi-bin/egsTimeProfile"
#define ESG_DATA_EXPORT           "/cgi-bin/egsData"
#define ESG_ACCESS_LOGS_EXPORT    "/cgi-bin/egsAccessLogs"

#define EGS_HEALTH_CODE_PERMISSION_MAX      32

#define EGS_EXTRA_ITEM_NUMBER_MAX   8
#define EGS_LOCALPWD_HEADER         "P:"
#define EGS_REMOTEPWD_HEADER        "R:"
#define EGS_CARD_HEADER             "C:"
#define EGS_QR_CODE_HEADER          "Q:"
#define EGS_IDCARD_HEADER           "I:"
#define EGS_TEMPERATURE_HEADER      "T:"
#define EGS_SIP_NUMBER_HEADER       "S:"
#define EGS_FACE_HEADER             "F:"
/**
 * @brief 多重认证类型
 */
typedef enum
{
    EGS_MULTI_CARD,
    EGS_MULTI_PWD,
    EGS_MULTI_FACE,
    EGS_MULTI_QR_CODE,
    EGS_MULTI_ID_CARD,
    EGS_MULTI_TEMP,
    EGS_MULTI_HEALTH_CODE,
    EGS_MULTI_MASK,
    EGS_MULTI_MAX,
}egsMultiCheck_e;

/**
 * @brief egs收到的事件类型
 */
typedef enum
{
    EGS_EVENT_TIMER = 0,      /*定时器超时*/
    EGS_EVENT_DTMF_RECV,      /*收到DTMF*/
    EGS_EVENT_KEYPAD_INPUT,   /*收到键盘输入密码*/
    EGS_EVENT_URI_RECV,       /*收到ActiveUri*/
    EGS_EVENT_CALL_CHANGED,   /*收到通话状态变化的事件*/
    EGS_EVENT_CARD_RECV,      /*收到刷卡事件*/
    EGS_EVENT_RELAY_OPEN,     /*收到开门事件*/
    EGS_EVENT_RELAY_CLOSE,    /*收到关门事件*/
    EGS_EVENT_FACE_RECV,      /*收到刷脸事件*/
    EGS_EVENT_STATUS_UPDATE,  /*收到状态变更事件*/
    EGS_EVENT_ACTIVE_URI,     /*收到active uri事件*/
    EGS_EVENT_IDENTITY_RECV,  /*收到刷身份证事件*/
    EGS_EVENT_PWD_RECV,       /*收到密码*/
    EGS_EVENT_QRCODE_RECV,    /*收到二维码*/
    EGS_EVENT_BLUETOOTH_RECV, /*收到蓝牙开门*/
}egsEventType_e;

/**
 * @brief 定时器的类型
 */
typedef enum
{
    EGS_TIMER_DTMF_LOCAL,
    EGS_TIMER_DTMF_REMOTE,
    EGS_TIMER_RELAY_OPEN1,
    EGS_TIMER_RELAY_OPEN2,
    EGS_TIMER_DOOR_SENSOR1,
    EGS_TIMER_DOOR_SENSOR2,
    EGS_TIMER_CRAD,
    EGS_TIMER_MULTI_CHECK,
    EGS_TIMER_HEALTHCODE_CHECK,
}egsTimerType_e;

/**
 * @brief 健康码类型
 */
typedef enum
{
    EGS_HEALTH_CODE_INVALID,
    EGS_HEALTH_CODE_GREEN,  
    EGS_HEALTH_CODE_YELLOW,  
    EGS_HEALTH_CODE_RED,
    EGS_HEALTH_CODE_GRAY
}egsHealthCodeType_e;

/**
 * @brief 定时器超时
 */
typedef struct
{
    egsTimerType_e type;  /*定时器的类型*/
    
}egsTimerEvent_t;


/**
 * @brief callChanged事件信息
 */
typedef struct
{
    int32_t chan;
    cfmCallState_e state;
    
}egsCallEvent_t;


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
 * @brief 收到本地输入DTMF事件
 */
typedef struct
{
    int32_t key;            /**< 收到的DTMF 1-9,#,* */
}egsKeypadInputEvent_t;


/**
 * @brief 收到刷卡事件
 */
typedef struct
{
    egsCardReaderType_e type;  /*读卡器编号*/
    char cardId[EGS_CARD_NUMBER_MAX_LEN]; /*卡号*/
    char qrCode[EGS_BUFFER_LEN_128_BYTES]; /*卡号*/
    char bluetoothUsrId[EGS_BUFFER_LEN_128_BYTES]; /*卡号*/
}egsCardRecvInfo_t;

/**
 * @brief 刷脸事件
 */
typedef struct
{
    uint64_t faceId;
    char picPath[FILE_PATH_LEN_MAX];
    char scenePicPath[FILE_PATH_LEN_MAX];
    int32_t temperature;
    int32_t masks;
    double faceSimilarity;
    egsFaceRectInfo_t faceRect;
}egsFaceRecvInfo_t;

/**
 * @brief 状态事件
 */
typedef struct
{
    egsStatus_e status;
}egsStatusRecvInfo_t;

/**
 * @brief 状态事件
 */
typedef struct
{
    char *uriString;
}egsUriRecvInfo_t;

/**
 * @brief 状态事件
 */
typedef struct
{
    idCardInfo_t *info;
}egsIdentityRecvInfo_t;

/**
 * @brief 状态事件
 */
typedef struct
{
    char pwd[EGS_DTMF_MAX_LEN];
    bool_t result;
}egspwdRecvInfo_t;

/**
 * @brief 状态事件
 */
typedef struct
{
    egsQrCodeDetectMode_e mode;
    char qrString[EGS_QR_STRING_BUFFER_LEN_BYTES];
}egsQrcodeRecvInfo_t;


/**
 * @brief egs接收事件的参数定义 
 */
typedef struct
{
    egsEventType_e event;   /*egs收到的事件类型*/

    union
    {
        egsTimerEvent_t timerExpire;       /*定时器超时*/
        egsDtmfEvent_t dtmfInfo;           /*收到DTMF事件*/
        egsKeypadInputEvent_t keypadInfo;  /*收到键盘输入事件*/
        egsCallEvent_t callChanged;        /*通话状态发生变化*/
        egsCardRecvInfo_t cardInfo;        /*收到刷卡事件*/
        egsRelayOpenInfo_t openInfo;       /*收到开门事件*/
        egsFaceRecvInfo_t faceInfo;
        egsStatusRecvInfo_t statusInfo;
        egsUriRecvInfo_t uriInfo;
        egsIdentityRecvInfo_t identityInfo;
        egspwdRecvInfo_t pwdInfo;
        egsQrcodeRecvInfo_t qrCodeInfo;
    }u;
    
}egsMsgInfo_t;

typedef struct
{    
    uint32_t multiTimerId;
    int32_t id;
    bool_t multiPass[EGS_MULTI_MAX];
    char facePath[FILE_PATH_LEN_MAX];
    int32_t faceDBId;
    int32_t temperature;
    int32_t masks;
    int32_t multiRuleIndex;
    char multiPassItem[FILE_PATH_LEN_MAX];
    char userName[EGS_BUFFER_LEN_32_BYTES];
    char IDCardNumber[SERIAL_NUMBER_LEN_MAX];   /*身份证号*/
    char healthCodeContent[EGS_BUFFER_LEN_128_BYTES];
    egsXlVector_t faceFeatureResult;
    char idCardPicPath[EGS_BUFFER_LEN_128_BYTES];
    double faceSimilarity;
    egsFaceRectInfo_t faceRect;
    char cardIdName[NAME_LEN_MAX]; /*持卡人名字*/
    char card[NAME_LEN_MAX]; /*卡号*/
    char scenePath[FILE_PATH_LEN_MAX];
    char pwd[NAME_LEN_MAX];/*密码*/
    char pwdName[NAME_LEN_MAX];
    relayIndex_e relay;
}egsMultiInfo_t;

typedef struct
{
    egsStatus_e status;
    int32_t relayOpenedIndex;
    int32_t alwaysOpen;
    int32_t alwaysIndex;
    int32_t callChan;
    uint32_t dtmfTimerId;
    char dtmfBuf[EGS_DTMF_MAX_LEN];
    char number[E164_LEN_MAX];
    uint32_t relayTimerId[RELAY_MAX];
    uint32_t cardTimerId;
    uint32_t doorSensorTimerId[RELAY_MAX];
    uint32_t relay2FollowTimerId;
    uint32_t qrStringTimerId;
    bool_t healtnCodeCheckStatus;
    uint32_t healtnCodeTimerId;
    egsXlVector_t faceFeatureResult;

    egsMultiInfo_t *multiInfo;
    char openExtra[IM_EXTRA_DATA_LEN];
}egsContext_t;


typedef struct
{ 
    uint32_t dataType;
    uint32_t dataSource;
    uint32_t verificationType;
}egsHealthDataInfo_t;

typedef struct
{    
    int32_t returnCode;
    char message[EGS_BUFFER_LEN_128_BYTES];
    int32_t rateLimit;
    egsHealthDataInfo_t data[EGS_HEALTH_CODE_PERMISSION_MAX];
}egsHealthCodePermission_t;

/**
 * @brief 服务器类型(egs日志上报)
 */
typedef enum
{
    EGS_LOG_SERVER_TYPE_UDP = 0,
    EGS_LOG_SERVER_TYPE_HTTP_API,
    EGS_LOG_SERVER_TYPE_FCMS,
}egsLogServerType_e;

typedef enum
{
    EGS_RELAY_LOG_EXPORT_DISABLE = 0,
    EGS_RELAY_LOG_EXPORT_ENABLE = 1,
}egsLogExport_e;

/**
 * @brief 添加人脸信息到人脸处理模块
 * @param faceId 唯一表示
 * @param picPath 图片路径
 * @return OK/ERROR
 */
status_t egsFaceAdd(uint64_t faceId, char *picPath);

/**
 * @brief 删除人脸信息充人脸处理模块
 * @param faceId 唯一表示
 * @return OK/ERROR
 */
status_t egsFaceDel(uint64_t faceId);
/**
 * @brief 加载人脸特征
 * @param faceId 唯一表示 path:特征值路径
 * @return OK/ERROR
 */
status_t egsFaceFeatureLoad(uint64_t faceId, char *path);



/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
status_t egsMsgSend(egsMsgInfo_t *msg);



/**
 *@brief web导出卡信息的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query url参数
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int egsCardHttpExport(int32_t socket, const char *clientIp, char *query);

/**
 *@brief web导出密码信息的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query url参数
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int egsPwdHttpExport(int32_t socket, const char *clientIp, char *query);

int egsSummaryHttpExport(int32_t socket, const char *clientIp, char *query);


/**
 *@brief web导出时间段信息的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query url参数
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int egsProfileHttpExport(int32_t socket, const char *clientIp, char *query);

/**
 *@brief web导出人脸信息的http GET处理函数
 *@param socket 
 *@param clientIp 发起请求的客户端地址
 *@param query url参数
 *@return keepConnection 返回1表示还要有后续操作，返回0表示处理完了，不操作了
 */
int egsFaceHttpExport(int32_t socket, const char *clientIp, char *query);

/**
 * @brief web导出指定的人脸信息的http GET处理函数
 * 
 * @param socket 
 * @param clientIp 发起请求的客户端地址
 * @param query url参数
 * @param selectItem web选中的人脸信息的ID
 * @return int32_t 
 */
int32_t egsFaceHttpSelectExport(int32_t socket, const char *clientIp, char *query,char *selectItem);

void egsUpdateRegister();
uint32_t egsMultiCheckQrStringRecv();

status_t egsCardUploadByUrl(char *url, char *user, char *password);

status_t egsPwdUploadByUrl(char *url, char *user, char *password);

status_t egsFaceUploadByUrl(char *url, char *user, char *password);

status_t egsProfileUploadByUrl(char *url, char *user, char *password);

status_t egsGetDtmfBuf(char *value);

status_t egsReportDtmfResult(relayOpenResult_e result, relayIndex_e relayIndex);


#ifdef __cplusplus
}
#endif

#endif

