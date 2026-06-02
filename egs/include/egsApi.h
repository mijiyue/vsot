/**
 * @file egsApi.h
 * @brief EGS 对外开放的头文件
 * @author Candy 2020-03-30
 */

#ifndef _EGS_API_H
#define _EGS_API_H

#include "coreBaseTypes.h"
#include "cfmApi.h"
#include "securityApi.h"
#include "stdint.h"

#ifdef __cplusplus
extern "C" {
#endif

#define EGS_PICTURE_FACE_PATH          "/userdata/etc/user/picture/face"
#define EGS_FEATURE_PATH               "/userdata/etc/user/feature"
#define EGS_FEATURE_ORIGN_PATH         "/userdata/etc/user/featureOrign"
#define EGS_PICTURE_LOGS_PATH          "/userdata/etc/user/picture/logs"
#define EGS_PICTURE_LOGS_SUCCESS_FACE_PATH          "/userdata/etc/user/picture/logs/success/face"
#define EGS_PICTURE_LOGS_FAIL_FACE_PATH          "/userdata/etc/user/picture/logs/fail/face"
#define EGS_PICTURE_PHOTO_PATH         "/userdata/etc/user/picture/photo"
#define EGS_IDENTITY_PATH              "/userdata/etc/user/identity"
// #define EGS_SCENE_LOGS_PATH            "/userdata/etc/user/picture/logs/scene"
#define EGS_SUCCESS_SCENE_LOGS_PATH            "/userdata/etc/user/picture/logs/success/scene"
#define EGS_FAIL_SCENE_LOGS_PATH            "/userdata/etc/user/picture/logs/fail/scene"
#define EGS_PICTURE_DETECT_PATH          "/userdata/etc/user/picture/detect"
#define EGS_USERLIST_PATH               "/userdata/etc/user/userlist"

#define EGS_PICTURE_FEATURE_EXPORT_PATH          "/userdata/etc/user/picture/face/feature"

#define EGS_DATA_EXPORT_PATH           "/userdata/etc/user/picture/egsLogs"

#define EGS_EVENT_REPORT           "EGS_EVENT_REPORT"
#define EGS_EVENT_RELAY_OPEN_REPORT   "EGS_EVENT_RELAY_OPEN_REPORT"
#define EGS_EVENT_RELAY_CLOSE_REPORT   "EGS_EVENT_RELAY_CLOSE_REPORT"
#define EGS_MQTT_AGENT_EVENT_REPORT           "EGS_MQTT_AGENT_EVENT_REPORT"

#define EGS_TONE_DOOR_SENSOR               "6.wav"
#define EGS_TONE_DOOR_OK                   "8.wav"
#define EGS_TONE_DOOR_ERR                  "9.wav"
#define EGS_TONE_DOOR_ClOSE                "10.wav"
#define EGS_TONE_CARD_OK                   "11.wav"
#define EGS_TONE_CARD_ERR                  "12.wav"
#define EGS_TONE_ENTER_EXIT_CARD           "13.wav"

#define EGS_VOICE_SLOT_CARD                "pleaseSlotCard.wav"
#define EGS_VOICE_ENTER_PWD                "pleaseEnterPwd.wav"
#define EGS_VOICE_DOOR_ClOSE               "closeDoor.mp3"
#define EGS_VOICE_DOOR_OK                  "doorSuccess.mp3"
#define EGS_VOICE_DOOR_ERR                 "doorFailed.mp3"
#define EGS_VOICE_ADD_CARD_OK              "addCardSuccess.mp3"
#define EGS_VOICE_ADD_CARD_ERR             "addCardFailed.mp3"
#define EGS_VOICE_DLE_CARD_OK              "deleteCardSuccess.mp3"
#define EGS_VOICE_DLE_CARD_ERR             "deleteCardFailed.mp3"
#define EGS_VOICE_DOOR_SENSOR              "doorSensor.mp3"
#define EGS_VOICE_TEMP_ANOMALY             "tempAnomaly.mp3"
#define EGS_VOICE_HEALTH_ANOMALY           "healthAnomaly.wav"
#define EGS_VOICE_MASK_ANOMALY             "maskAnomaly.mp3"
#define EGS_VOICE_NO_ENTRY                 "noEntry.wav"
#define EGS_VOICE_NUCLEIC_ACID_ANOMALY     "nucleicAcidAnomaly.wav"
#define EGS_VOICE_PLEASE_PASS              "pleasePass.wav"
#define EGS_VOICE_VERIFICATION_FAIL        "verificationFailure.wav"
#define EGS_VOICE_INQUIRE_FAIL             "inquireFailed.wav"
#define EGS_VOICE_FORCE_ENTRY              "forcedEntry.mp3"

#define EGS_HEALTH_CODE_INFO_EVENT   "EGS_HEALTH_CODE_INFO"
#define EGS_HEALTH_CODE_GET_EVENT    "EGS_HEALTH_CODE_GET"


#define EGS_ACCESSCODE_MAX_LEN     40
#define EGS_CARD_NUMBER_MAX_LEN    40
#define EGS_COMMENT_MAX_LEN        64
#define EGS_DEPARTMENT_MAX_LEN     64
#define EGS_NUMBER_MAX_LEN         64
#define EGS_NUMBER_MAX_NUM         6
#define EGS_ALLNUMBER_MAX_LEN	   EGS_NUMBER_MAX_LEN*EGS_NUMBER_MAX_NUM
#define EGS_TIME_MAX_LEN           64
#define EGS_LOCAL_PWD_MAX_LEN      20
#define EGS_DTMF_MAX_LEN           (40)
#define EGS_PROFILE_ARRAY_NUM      10
#define EGS_PROFILE_ARRAY_LEN      NAME_LEN_MAX*EGS_PROFILE_ARRAY_NUM
#define EGS_GENDER_MAX_LEN         (16)
#define EGS_FLOOR_ACCESS_MAX_LEN   256

#define EGS_BUFFER_LEN_32_BYTES     32
#define EGS_BUFFER_LEN_64_BYTES     64
#define EGS_BUFFER_LEN_128_BYTES    128
#define EGS_BUFFER_LEN_256_BYTES    256
#define EGS_BUFFER_LEN_512_BYTES    512
#define EGS_BUFFER_LEN_1024_BYTES   1024

#define FLOOR_ACCESS_ALL           "-1000"
#define FLOOR_ACCESS_ALL_STR       "all"

#define EGS_QR_STRING_BUFFER_LEN_BYTES   EGS_BUFFER_LEN_1024_BYTES


#define EGS_INVALID_FACE_ID      0


#define ID_CARD_EVENT_READ_INFORM  "ID_CARD_EVENT_READ_INFORM"
//#define QR_CODE_EVENT_READ_INFORM  "QR_CODE_EVENT_READ_INFORM"
#define ID_CARD_INFO_FILE_PATH      "/userdata/etc/user/id_card_info"
/*获取健康码的url*/
#define EGS_HEALTH_CODE_GET_URL                 "http://127.0.0.1:8888/v1/api/health-code/id"
#define EGS_HEALTH_CODE_GET_BY_QRCODE_URL       "http://127.0.0.1:8888/v1/api/health-code/qr"

#define EGS_SUMMARY_REFID_DEFALUT_LOCAL       "defRef_local"
#define EGS_SUMMARY_REFID_DEFALUT_REMOTE      "defRef_remote"
#define EGS_SUMMARY_INFO_DELALL_DB            "EGS_SUMMARY_INFO_DELALL_DB"
#define EGS_SUMMARY_INFO_DEL_DEFAULT_PWD_DB   "EGS_SUMMARY_INFO_DEL_DEFAULT_PWD_DB"
#define EGS_SUMMARY_INFO_DEL_FCMS_SOURCE_DB   "EGS_SUMMARY_INFO_DEL_FCMS_SOURCE_DB"
//#define EGS_SUMMARY_INFO_INIT_DB              "EGS_SUMMARY_INFO_INIT_DB"

typedef struct
{
    char IDCardNumber[SERIAL_NUMBER_LEN_MAX];   /*身份证号*/
    char Name[NAME_LEN_MAX];                    /*名字*/
    char National[LANGUAGE_LEN_MAX];            /*国籍*/
    char Address[URL_LEN_MAX];                  /*地址*/
    char Birthday[EGS_TIME_MAX_LEN];            /*生日*/
    char Gender[EGS_GENDER_MAX_LEN];            /*性别*/
    char Maker[NAME_LEN_MAX];                   /*发证机构*/
    char StartDate[EGS_TIME_MAX_LEN];           /*有效时间开始*/
    char EndDate[EGS_TIME_MAX_LEN];             /*有效时间结束*/
    char PicPath[FILE_PATH_LEN_MAX];            /*照片路径*/   
}idCardInfo_t;

/**
 * @brief egs收到的事件类型
 */
typedef enum
{
    EGS_STATUS_NORMAL = 0,      /*正常状态*/
    EGS_STATUS_KEYPAD_INPUT,    /*键盘输入状态*/
    EGS_STATUS_REMOTE_INPUT,    /*远端密码输入状态*/
    EGS_STATUS_CARD_ADD,        /*加卡状态*/
    EGS_STATUS_CARD_DEL,        /*减卡状态*/
    EGS_STATUS_FACE_ADD,        /*加脸状态*/
    EGS_STATUS_FACE_DEL,        /*减脸状态*/
    EGS_STATUS_CARD_INPUT,      /*录入状态*/
    
    EGS_STATUS_CHECK_START,
    EGS_STATUS_CHECK_FACE = EGS_STATUS_CHECK_START,      /*多重认证，进入检查人脸状态*/
    EGS_STATUS_CHECK_IDENTITY,  /*多重认证,进入检查身份证状态*/
    EGS_STATUS_CHECK_CARD,      /*多重认证,进入检查卡状态*/
    EGS_STATUS_CHECK_PWD,       /*多重认证,进入检查密码状态*/
    EGS_STATUS_CHECK_HEALTHCODE,/*多重认证,进入检查健康码状态*/
    EGS_STATUS_CHECK_QRCODE,    /*多重认证,进入检查二维码状态*/
    EGS_STATUS_CHECK_END = EGS_STATUS_CHECK_QRCODE,
    
}egsStatus_e;

typedef enum
{
    EGS_CARD_READER_RFID,
    EGS_CARD_READER_NFC,
    EGS_CARD_READER_WIEGAND,
    EGS_CARD_READER_QRCODE,
    EGS_CARD_READER_BLUETOOTH,
}egsCardReaderType_e;

typedef enum
{
    EGS_ID_CARD_MODULE_OFF,
    EGS_ID_CARD_MODULE_UART,
    EGS_ID_CARD_MODULE_NFC,
    EGS_ID_CARD_MODULE_UART_NFC,
}egsIdCardModule_e;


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
    CARD_FORMAT_8HR10D,    
    CARD_FORMAT_6H3D5D,
    CARD_FORMAT_6H8D,
    CARD_FORMAT_8HN,
    CARD_FORMAT_8HR,
    CARD_FORMAT_6H3D5DR,
    CARD_FORMAT_14H17D,
    CARD_FORMAT_14HR17D,
    CARD_FORMAT_14HN,
    CARD_FORMAT_14HR,
}cardFormat_e;

typedef enum
{
    WIEGAND_MODE_IN = 0,
    WIEGAND_MODE_OUT,
}wiegandMode_e;

typedef enum
{
    WIEGAND_OUTPUT_DISABLE = 0,
    WIEGAND_OUTPUT_HIK,          /*Hikvision*/
    WIEGAND_OUTPUT_BIN,    
    WIEGAND_OUTPUT_FREUND,       /*Freund*/      
}wiegandOutputDevice_e;


typedef enum
{
    EGS_CARD_NONE = -1,
    EGS_CARD_NORMAL,
    EGS_CARD_ADD,
    EGS_CARD_DEL,
    
}egsCardType_e;

typedef enum
{
    EGS_TABLE_DISABLE = 0,
    EGS_TABLE_ENABLE = 1,
    EGS_TABLE_PERIOD = 2,
}egsTableStatus_e;

typedef enum
{
    EGS_PWD_NONE = -1,
    EGS_PWD_LOCAL = 0,
    EGS_PWD_REMOTE = 1,
    EGS_PWD_LOCAL_AND_REMOTE = 2,
}egsPwdType_e;


typedef enum
{
    EGS_LOCK_STAUS_INVALID = -1,
    EGS_LOCK_STAUS_CLOSED,
    EGS_LOCK_STAUS_OPEN,
}egsLockStatus_e;

/*
 * @ brief 循环类型
 */
typedef enum
{
    EGS_PROFILE_REPAT_NONE = 0,       /* 不循环 */
    EGS_PROFILE_REPAT_DAILY = 1,      /* 每天 */
    EGS_PROFILE_REPAT_WEEKLY = 2,     /* 每周 */
    EGS_PROFILE_REPAT_MONTHLY = 3,    /* 每月 */
    EGS_PROFILE_REPAT_LEASE = 4,        /* 租期类型 */
    EGS_PROFILE_REPAT_TYPE_MAX
}egsProfileRepeatType_e;


typedef enum
{
    EGS_CTRL_SUCCESS = 0,      /*操作成功*/
    EGS_CTRL_FAILED,           /*操作失败*/
}egsCtrlResult_e;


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
    EGS_REPORT_CARD_NUMBER_INPUT,      /*录入成功或失败*/

    EGS_REPORT_MAX,
}egsReportType_e;

typedef enum
{
    EGS_SOURCE_MANUAL_WEB = 0,/*<100  本地添加*/
    EGS_SOURCE_FILE_WEB,
    EGS_SOURCE_MANUAL_HTTPAPI = 100,/*>=100  服务器添加*/
    EGS_SOURCE_FILE_HTTPAPI,
    EGS_SOURCE_MANUAL_WEB_SOCKET,
    EGS_SOURCE_FILE_WEB_SOCKET,
    EGS_SOURCE_MANUAL_FCMS     /* FCMS添加 */
 }egsSource_e;

typedef enum
{
    EGS_UPDATE_MODE_ADD,       /*追加的方式*/
    EGS_UPDATE_MODE_CLEAR,     /*替换的方式*/
}egsUpdateMode_e;

typedef enum
{
    EGS_QRCODE_MODE_HEALTH_CODE = 0,
    EGS_QRCODE_MODE_OPEN_DOOR,
    EGS_QRCODE_MODE_HEALTH_CODE_OCR,
}egsQrCodeDetectMode_e;

typedef enum
{
    EGS_LOW_FREQUENCY_CARD_CLOSE = 0,
    EGS_LOW_FREQUENCY_CARD_OPEN,
}egsLowFrequencyCardMode_e;

/*人脸图片显示模式*/
typedef enum
{
    FACE_PICTURE_NOT_DISPLAY=0,         //不显示
    FACE_PICTURE_DISPLAY,                //显示
    FACE_PICTURE_DISPLAY_MODE_INVALID
}facePictureDisplayValue_e;

/**
 * @brief 上报键盘事件
 */
typedef struct
{
    egsStatus_e preStatus;     /**< 前一个状态*/
    egsStatus_e newStatus;     /**< 新状态*/
}egsStatusReport_t;

typedef struct
{
    int32_t x; /**< 左上角x坐标 */
    int32_t y; /**< 左上角y坐标 */
    int32_t w; /**< 宽度 */
    int32_t h; /**< 高度 */
}egsFaceRectInfo_t;

typedef struct
{
    int32_t isAlways;
    relayOpenResult_e result;
    relayOpenType_e type;
    relayIndex_e relayIndex;
    char userName[NAME_LEN_MAX];
    char extra[IM_EXTRA_DATA_LEN];
    char recordPic[FILE_PATH_LEN_MAX];
    char currentPic[FILE_PATH_LEN_MAX];
    char facePic[FILE_PATH_LEN_MAX];
    relayReason_e reason;
    char refID[IM_EXTRA_DATA_LEN];
    char ownerId[EGS_NUMBER_MAX_LEN];
    char multiCheckItem[DOMAIN_LEN_MAX];
    double faceSimilarity;
    egsFaceRectInfo_t faceRect;
    void *featurePoints;
    void *image;
    egsCardReaderType_e cardType;  /*type为card时生效*/
    char floorAccess[EGS_FLOOR_ACCESS_MAX_LEN];
    char extraSnapshotPicture[FILE_PATH_LEN_MAX]; /* 为了http上报额外抓拍的图片，使用后要及时删除 */
}egsRelayOpenInfo_t;

typedef struct 
{
    char ownerId[EGS_NUMBER_MAX_LEN];
    char floorAccess[EGS_FLOOR_ACCESS_MAX_LEN];
}liftControlOpenDoorMsgInfo_t;

/**
 * @brief Resizable/dynamic vector in C.
 */
typedef struct {
    size_t el_sz;           ///< Size of an element in bytes.
    size_t space;           ///< Number of allocated elements.
    size_t size;            ///< Length/size of vector, i.e. # of elements.
    void* element;          ///< Allocated memory.
    size_t reserved;        ///< not used
    bool_t owned;             ///< the vector owned the memory
}egsXlVector_t;

/**
 * @brief 健康码获取方式
 */
typedef enum
{
    EGS_GET_HEALTH_CODE_BY_IDCARD = 0,
    EGS_GET_HEALTH_CODE_BY_QRCODE,
}egsGetHealthCodeType_e;

/**
 * @brief 上报键盘事件
 */
typedef struct
{
    char dtmf;                          /**< 本次输入的DTMF 1-9,#,* */
    char dtmfBuf[EGS_DTMF_MAX_LEN];     /**< 总共输入的dtmf*/
}egsKeypadReport_t;


/**
 * @brief 上报加减，录入事件
 */
typedef struct
{
    egsCtrlResult_e result;                       /**< 操作结果 */
    egsCardReaderType_e type;                     /**< 读卡器类型 */
    char cardNumber[EGS_CARD_NUMBER_MAX_LEN];     /**< 卡号*/
}egsCardReport_t;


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
        egsCardReport_t cardInfo;            /*加减卡信息, 录入卡号信息*/
    }u;
    
}egsReportInfo_t;

typedef enum
{
    EGS_PASS_SUCCESS = 0,      /*请通行*/
    EGS_PASS_FAILED            /*禁止通行*/
}egsPassState_e;

typedef enum
{
    EGS_GET_HEALTH_CODE_SUCCESS = 0,      /*查询成功*/
    EGS_GET_HEALTH_CODE_ING,              /*查询中*/
    EGS_GET_HEALTH_CODE_FAIL              /*查询失败*/
}egsGetHealthCodeState_e;

typedef enum
{
    EGS_HEALTH_CODE_STATE_NORMAL = 0,/*正常*/
    EGS_HEALTH_CODE_STATE_BAD,       /*异常*/
    EGS_HEALTH_CODE_STATE_GENERAL    /*一般*/
}egsHealthCodeState_e;
    
typedef enum
{
    EGS_HEALTH_CODE_FORMAT_JSON_UCLOUD = 0,    /*ucloud json格式*/
    EGS_HEALTH_CODE_FORMAT_JSON_OCR            /*OCR识别健康码图片信息，不接入健康码平台，json格式*/
}egsHealthCodeInfoFormat_e;

typedef enum 
{
    EGS_HEALTH_CODE_SOURCE_UNKUOWN = 0,
    EGS_HEALTH_CODE_SOURCE_SHANGHAI,            /*上海大数据中心*/
    EGS_HEALTH_CODE_SOURCE_SHANGHAI_SANGTIAN,    /*上海-桑田智能（二兔）*/
    EGS_HEALTH_CODE_SOURCE_YUNNAN,               /*云南*/
    EGS_HEALTH_CODE_SOURCE_SHANDONG,             /*山东*/
    EGS_HEALTH_CODE_SOURCE_SHANGHAI_LIANTONG,    /*上海-联通*/
    EGS_HEALTH_CODE_SOURCE_MAX
}egsHealthCodeSource_e;

typedef enum 
{
    EGS_INTERLOCK_UNLOCK_METHOD_NONE = 0,
    EGS_INTERLOCK_UNLOCK_METHOD_LOCAL,         /*本地刷卡或者密码或者人脸绑定特定的relay开门*/
    EGS_INTERLOCK_UNLOCK_METHOD_WIEGAND_IN,    /*韦根in绑定特定的relay开门 */
    EGS_INTERLOCK_UNLOCK_METHOD_MAX
}egsInterlockUnlockMethod_e;

typedef struct
{
    char name[EGS_BUFFER_LEN_32_BYTES];
    char img[EGS_BUFFER_LEN_128_BYTES];
    char idCardNum[EGS_BUFFER_LEN_32_BYTES];
    char phoneNum[EGS_BUFFER_LEN_32_BYTES];
    int32_t temp;
    uint16_t tempState;
    uint16_t searchResultCode;/*查询结果状态码*/
}egsIdCardInfoTemp_t;

typedef struct
{
    uint16_t qRCodeState;                                /*健康码*/
    uint16_t qRCodeVisible;
    char qRCodeText[EGS_BUFFER_LEN_32_BYTES];            /*如果获取数据的接口没有这一项，则去掉*/
    char qRCodeTime[EGS_BUFFER_LEN_32_BYTES];
}egsQrCodeStateInfo_t;

typedef struct
{
    uint16_t natState;                                   /*核酸检测*/
    uint16_t natVisible;
    char natText[EGS_BUFFER_LEN_32_BYTES];               /*如果获取数据的接口没有这一项，则去掉*/
    char natTime[EGS_BUFFER_LEN_32_BYTES];               /*一定要按格式: 2022-02-12 15:25:01*/
}egsNatStateInfo_t;

typedef struct
{
    uint16_t vaccinationDose;                            /*接种的剂量*/
    uint16_t vaccinationVisible;
    char vaccinationText[EGS_BUFFER_LEN_32_BYTES];       /*如果获取数据的接口没有这一项，则去掉*/
    char vaccinationTime[EGS_BUFFER_LEN_32_BYTES];
}egsVaccinationStateInfo_t;

typedef struct
{
    uint16_t antigenDetectionState;/*抗原检测状态*/
    uint16_t antigenDetectionVisible;
    char antigenDetectionText[EGS_BUFFER_LEN_32_BYTES];
    char antigenDetectionTime[EGS_BUFFER_LEN_32_BYTES];
}egsAntigenDetectionStateInfo_t;

typedef struct
{
    uint16_t tripState;                                  /*行程码*/
    uint16_t tripVisible;
    char tripText[EGS_BUFFER_LEN_32_BYTES];
    char tripTime[EGS_BUFFER_LEN_32_BYTES];
}egsTripStateInfo_t;

typedef struct
{
    egsQrCodeStateInfo_t qRCodeInfo;
    egsNatStateInfo_t natInfo;
    egsVaccinationStateInfo_t vaccinationInfo;
    egsAntigenDetectionStateInfo_t antigenDetectionInfo;
    egsTripStateInfo_t tripInfo;
    egsPassState_e passResult;                           /*通行结果*/
    uint16_t searchResultCode;                           /*查询结果状态码*/
    uint16_t searchResultNums;                           /*查询结果数量*/
}egsHealthStateInfoTemp_t;

typedef struct
{
    uint64_t faceId;
    int32_t temperature;
    int32_t masks;
    void* featurePoints;
    void* image;
    double faceSimilarity;
    egsFaceRectInfo_t faceRect;
}egsFaceValue_t;

typedef struct
{   
    egsGetHealthCodeType_e type;
    char name[EGS_BUFFER_LEN_32_BYTES];
    char IDCardNumber[EGS_BUFFER_LEN_64_BYTES];
    char qrCodeString[EGS_QR_STRING_BUFFER_LEN_BYTES];
}egsHealthCodeInfoGet_t;

typedef struct
{   
    egsGetHealthCodeState_e state;
    egsHealthCodeInfoFormat_e type;
    char *buffer;
}egsHealthCodeInfo_t;

/**
 * @brief 添加人脸信息
 * @param face_id  人脸Id
 * @param picPath 图片路径
 * @return OK/ERROR 成功后会将特征值存在 EGS_FEATURE_PATH 路径下 名字是faceId
 */
typedef status_t (*egsFaceAddCb)(uint64_t face_id, char *picPath);

/**
 * @brief 删除人脸信息
 * @param face Id 
 * @return OK/ERROR
 */
typedef status_t (*egsFaceDelCb)(uint64_t faceId);

/**
 * @brief return the sdk version
 * @details Description
 * @param[inout] version version of sdk
 * @param[in] the lenght of the version buffer
 * @return Description
 */
 typedef status_t (*egsFaceSdkVersionCb)(char* version, int size);

/**
 * @brief 验证两张图片是否是同一个人
 * @param pic1Path  图片1路径
 * @param pic2Path  图片2路径
 * @return OK/ERROR 
 */
typedef status_t (*egsFaceDoubleCheckCb)(char *pic1Path, char *pic2Path, egsXlVector_t *result);

/**
 * @brief 获取人脸温度
 * @return temperature*100 
 */
typedef int32_t (*egsFaceTempGetCb)();

/**
 * @brief 抽取一张图片的特征值
 * @param picPath  图片路径
 * @param result  feature
 * @return OK/ERROR 
 */
typedef status_t (*egsFaceFeatureExtractCb)(char *picPath, egsXlVector_t **result);
/**
 * @brief destroy 抽取的人像特征值
 * @param result  feature
 * @return OK/ERROR 
 */
typedef status_t (*egsFaceFeatureDestroyCb)(egsXlVector_t *result);
/**
 * @brief destroy 加载人像特征值
 * @param result  feature
 * @return OK/ERROR 
 */
typedef status_t (*egsFaceFeatureLoadCb)(uint64_t faceId,char *filePath);
/**
 * @brief destroy 加载人像特征值
 * @param result  feature
 * @return OK/ERROR 
 */
typedef int32_t (*egsFaceNumGetCb)();

/**
 * @brief 保存人脸图片及相关数据的回调函数类型
 *
 * @param image 指向人脸图像数据结构的指针
 * @param featurePoints 指向人脸特征点数据结构的指针
 * @param picPath 保存人脸图片的路径
 * @param screenPath 保存屏幕截图的路径
 * @return status_t 操作状态码
 */
typedef status_t (*egsFacePictureSaveCb)(void *image, void *featurePoints, char* picPath, char* screenPath);

/**
 * @brief 回调函数类型，用于释放人脸图像及其特征点资源。
 *
 * @param image 指向人脸图像数据的指针的指针，释放后会被置为NULL。
 * @param featurePoints 指向人脸特征点数据的指针的指针，释放后会被置为NULL。
 * @return status_t 返回操作状态码，成功返回0，失败返回非0值。
 */
typedef status_t (*egsFaceImageFreeCb)(void **image, void **featurePoints);

typedef struct
{
    egsFaceAddCb faceAdd;
    egsFaceDelCb faceDel;
    egsFaceSdkVersionCb faceSdkVersion;
    egsFaceDoubleCheckCb faceDoubleCheck;
    egsFaceTempGetCb faceTempGet;
    egsFaceFeatureExtractCb faceFeatureExtract;
    egsFaceFeatureDestroyCb faceFeatureDestroy;
    egsFaceFeatureLoadCb faceFeatureLoad;
    egsFaceNumGetCb faceNumGet;
    egsFacePictureSaveCb facePictureSave;
    egsFaceImageFreeCb faceImageFree;
}egsFaceCtrlFunc_t;

/**
 * @brief 设置韦根模式，只针对in和out复用同一个物理接口的需要设置
 * @param mode  0:int 1:out
 * @return OK/ERROR 
 */
typedef status_t (*egsWiegandModeSetCb)(int32_t mode);

/**
 * @brief 通过韦根发送接口
 * @param cardNumber  要发送的卡号
 * @param bits  0:auto 26 or 34
 * @param format  卡格式
 * @return OK/ERROR 
 */
typedef status_t (*egsWiegandOutCb)(char *cardNumber, int32_t bits, int32_t format);

/**
 * @brief 通过韦根发送接口密码
 * @param password  要发送的密码
 * @return OK/ERROR 
 */
typedef status_t (*egsWiegandPwdOutCb)(char *password);

/**
 * @brief ui展示身份证信息接口
 * @return OK/ERROR 
 */
typedef status_t (*egsIdCradInfoDisplayCb)(egsIdCardInfoTemp_t *idCardInfo);

/**
 * @brief ui展示健康码信息
 * @return OK/ERROR 
 */
typedef status_t (*egsHealthCodeInfoDisplayCb)(egsHealthStateInfoTemp_t *healthCodeInfo);

/**
 * @brief 通知读身份证信息接口
 * @return OK/ERROR 
 */
typedef status_t (*egsIdCradInfoNoticeCb)(char *value);

/**
 * @brief 通知蓝牙主机开门结果接口
 * @return OK/ERROR 
 */
typedef status_t (*egsBluetoothOpenDoorCb)(bool_t result);

typedef struct
{
    egsWiegandModeSetCb modeSet;
    egsWiegandOutCb output;
    egsWiegandPwdOutCb pwdOutput;
}egsWiegandCtrlFunc_t;

/**
 *@brief 健康码回调注册的相关信息
 */
typedef struct
{
    egsIdCradInfoDisplayCb idCardInfoDisplayCb;
    egsHealthCodeInfoDisplayCb healthCodeDisplayCb;
    egsIdCradInfoNoticeCb idCardNoticeCb;
}egsHealthCodeInfoFunc_t;



/**
 * @brief egs 模块初始化接口
 * @return OK/ERROR
 */
status_t egsMoudleInit();

/**
 * @brief egs模块的初始化(asr)
 * @param void
 * @param OK/ERROR
 */
status_t egsMoudleInitKeyProcessAsr();

/**
 * @brief 获取门磁门锁状态(asr)
 * @param void
 * @param OK/ERROR
 */
status_t doorStateInitAsr();

/**
 * @brief egs 模块退出接口
 * @return OK/ERROR
 */
status_t egsMoudleUnInit();

status_t egsFaceDeviceRegister(egsFaceCtrlFunc_t *ctrl);

status_t egsWiegandDeviceRegister(egsWiegandCtrlFunc_t *ctrl);

status_t egsHealthCodeDeviceRegister(egsHealthCodeInfoFunc_t *ctrl);

status_t egsBluetoothOpenDoorRegister(egsBluetoothOpenDoorCb ctrl);
/**
 * @brief egs httpApi 模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t egsApiProductHttpInit();

/**
 * @brief egs web 模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t egsWebModuleInit();

/**
 * @brief 关门请求
 * @param 请求相关信息
 * @param OK/ERROR
 */
status_t egsInformRelayClose(egsRelayOpenInfo_t *info);

/**
 * @brief 关门请求
 * @param 请求相关信息
 * @param OK/ERROR
 */
status_t egsInformRelayOpen(egsRelayOpenInfo_t *info);

/**
 * @brief 刷脸请求
 * @param fackeId 刷脸模块匹配到的人脸id，-1表示未在人脸库中查到
 * @param picData 人脸图片数据
 * @param picSize 人脸图片大小
 * @param temperature 温度
 * @param masks 是否戴口罩
 * @param OK/ERROR
 */
status_t egsInformFace(egsFaceValue_t *faceInfo);

/**
 * @brief 刷身份证请求
 * @param info 身份证相关信息
 * @param OK/ERROR
 */
status_t egsInformIdentityCard(idCardInfo_t *info);

/**
 * @brief 刷卡请求
 * @param type 读卡器类型
 * @param cardNumber 卡号
 * @param OK/ERROR
 */
status_t egsInformCard(egsCardReaderType_e type, char *cardNumber);

status_t egsInformQrCodeCard(egsCardReaderType_e type, char *cardNumber,char *qrCodeStr);

/**
 * @brief 按键请求
 * @param key 按键值
 * @param status 按键状态
 * @param OK/ERROR OK表示此按键由egs模块处理，error表示egs模块不处理此按键
 */
status_t egsInformKey(vCoreKey_e key, vCoreKeyStatus_e status);

/**
 * @brief 密码开门请求
 * @param pwd 完整密码
 * @param OK/ERROR
 */
status_t egsInformPwd(char *pwd);
/**
 * @brief 刷二维码请求
 * @param qrCodeString：二维码字符串
  * @param mode：二维码模式
 * @param OK/ERROR
 */
status_t egsInformQrCode(char *qrCodeString, egsQrCodeDetectMode_e mode);
/**
 * @brief 蓝牙开门请求
 * @param type 读卡器类型
 * @param cardNumber 用户ID
 * @param OK/ERROR
 */
status_t egsInformbluetoothUsrId(egsCardReaderType_e type, char *cardNumber);
/**
 * @brief 状态变更请求，一版是变更当前读卡器与刷脸状态
 * @param status 要变更的状态
 * @param OK/ERROR 
 */
status_t egsInformStatusUpdate(egsStatus_e status);


egsLockStatus_e egsRelayStatus(relayIndex_e index);

egsLockStatus_e egsDoorSensorStatus(relayIndex_e index);

/**
 * @brief 加载人脸特征值
 * @param OK/ERROR
 */
status_t egsFaceFeatureLoadBySqlStr();

typedef status_t (*egsSnapshotCallback)(char *imgPath, char *fileName);

status_t egsSnapshotCallbackRegister(egsSnapshotCallback callback);

/**
 * @brief 保存图片到指定
 * @param data  图片内容
 * @param dataSize  图片大小
 * @param fullPath  保存路径
 * @return OK/ERROR 
 */
status_t egsPicSave(char *data, int32_t dataSize, char *fullPath);

#ifdef __cplusplus
}
#endif

#endif

