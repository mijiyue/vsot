#ifndef _ATE_API_H
#define _ATE_API_H
/**
 * @file  ateApi.h
 * @brief ATE模块对外的api接口
 *
 *
 * @author Tony 创建于 2016年5月3日14:29:03
*
*/

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "ulist.h"
#include "coreKeyDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ATE_REASON_LEN_MAX  64
#define ATE_MAC_MAX_LEN  24
#define ATE_SERVER_ADDR_MAX_LEN  32
#define ATE_DIGEST_HEX_STR 40
#define ATE_TIME_STR_MAX_LEN  24
#define ATE_BATTERY_VALUE_MAX_LEN 8
#define ATE_TEMPERATURE_MAX_LEN 8
#define ATE_ID_VALUE_MAX_LEN 24
#define ATE_QR_CODE_VALUE_MAX_LEN 240
#define ATE_DISTANCE_VALUE_MAX_LEN 8
#define ATE_CPU_ID_VALUE_MAX_LEN 128
#define ATE_EMMC_ID_VALUE_MAX_LEN 128
#define ATE_FREQUENCY_MAX_LEN 64
#define ATE_RSSI_MAX_LEN 32


/*
* @brief ATE 模块名称，用于log，或者向其它模块注册是携带的标识符
*/
#define ATE_MODULE_NAME  "ate"

/*
* @brief ATE模块对外发出的广播事件
*/
#define ATE_BROADCAST_EVENT_ATE_START  "ate.broadcast.event.ate.start"
#define ATE_BROADCAST_EVENT_ATE_EXIT  "ate.broadcast.event.ate.exit"

/*
* @brief ate对外上报的ui相关的事件
* ui根据需要针对指定的消息处理
*/
typedef enum
{
    AUI_NONE = 0,
    AUI_ATE_CONNECT_OK,         //ate连接成功,开始测试
    AUI_ATE_CONNECT_REJECT,     //ate连接被拒绝
    AUI_ATE_CONNECTING,         //ate连接中
    AUI_ATE_DISCONNECTED,       //ate已经断开，测试结束
    AUI_GET_ATE_ID,             //正在获取ate id
    AUI_GET_ATE_ID_OK,          //获取id成功
    AUI_GET_ATE_ID_FAILED,        //获取id异常
    AUI_GET_MAC,                //正在获取mac地址
    AUI_GET_MAC_OK,             //mac保存成功
    AUI_GET_MAC_FAILED,         //mac获取失败
    AUI_REBOOT,                 //正在重启
    AUI_REBOOT_OK,              //重启成功
    AUI_REBOOT_FAILED,          //重启失败
    AUI_FACTORYRESET,           //正在恢复出厂设置
    AUI_FACTORYRESET_OK,        //恢复出厂设置成功
    AUI_FACTORYRESET_FAILED,    //恢复出厂设置失败
    AUI_UPDATE,                 //正在升级
    AUI_UPDATE_OK,              //升级完成
    AUI_UPDATE_FAILED,          //升级失败
    AUI_HOOK_TEST,              //插簧检测开始
    AUI_HOOK_TEST_FINISHED,     //插簧检测结束
    AUI_HOOK_TEST_OK,           //插簧检测正常
    AUI_HOOK_TEST_FAILED,       //插簧检测失败
    AUI_KEYPAD_TEST,            //按键测试开始
    AUI_KEYPAD_TEST_FINISHED,   //按键测试结束
    AUI_KEYPAD_TEST_OK,         //按键测试正常
    AUI_KEYPAD_TEST_FAILED,     //按键测试失败
    AUI_LED_TEST,               //led测试开始
    AUI_LED_TEST_FINISHED,      //led测试结束
    AUI_LED_TEST_OK,            //led测试正常
    AUI_LED_TEST_FAILED,        //led测试失败
    AUI_LCD_TEST,               //lcd测试开始
    AUI_LCD_TEST_FINISHED,      //lcd测试结束
    AUI_LCD_TEST_OK,            //lcd测试正常
    AUI_LCD_TEST_FAILED,        //lcd测试失败
    AUI_IPCALL_TEST,            //呼叫测试开始
    AUI_IPCALL_TEST_FINISHED,   //呼叫测试结束
    AUI_IPCALL_TEST_OK,         //呼叫测试正常
    AUI_IPCALL_TEST_FAILED,     //呼叫测试失败
    AUI_VOICEECHO_TEST,         //回环测试开始
    AUI_VOICEECHO_TEST_FINISHED,     //回环测试结束
    AUI_VOICEECHO_TEST_OK,      //回环测试正常
    AUI_VOICEECHO_TEST_FAILED,  //回环测试失败
    AUI_USB_TEST,               //usb测试开始
    AUI_USB_TEST_FINISHED,      //usb测试结束
    AUI_USB_TEST_OK,            //usb测试正常
    AUI_USB_TEST_FAILED,        //usb测试失败
    AUI_CARD_TEST,              //刷卡测试开始
    AUI_CARD_TEST_FINISHED,      //刷卡测试结束
    AUI_CARD_TEST_OK,            //刷卡测试正常 
    AUI_CARD_TEST_FAILED,        //刷卡测试失败
    AUI_LOCK_TEST,              //电锁测试开始
    AUI_LOCK_TEST_FINISHED,     //电锁测试结束
    AUI_LOCK_TEST_OK,           //电锁测试正常 
    AUI_LOCK_TEST_FAILED,       //电锁测试失败
    AUI_SWITCH_TEST,              //开关测试开始
    AUI_SWITCH_TEST_FINISHED,     //开关测试结束
    AUI_SWITCH_TEST_OK,           //开关测试正常 
    AUI_SWITCH_TEST_FAILED,       //开关测试失败
    AUI_EHS_TEST,              //EHS耳机开关测试开始
    AUI_EHS_TEST_FINISHED,     //EHS耳机开关测试结束
    AUI_EHS_TEST_OK,           //EHS耳机开关测试正常 
    AUI_EHS_TEST_FAILED,       //EHS耳机开关测试失败
    AUI_RING_TEST,              //铃声测试开始
    AUI_RING_TEST_FINISHED,     //铃声测试结束
    AUI_RING_TEST_OK,           //铃声测试正常 
    AUI_RING_TEST_FAILED,       //铃声测试失败
    AUI_TONE_TEST,              //Tone音测试开始
    AUI_TONE_TEST_FINISHED,     //Tone音测试结束
    AUI_TONE_TEST_OK,           //Tone音测试正常(70)
    AUI_TONE_TEST_FAILED,       //Tone音测试失败
    AUI_TOUCH_SCREEN_TEST,          //Touch screen测试开始
    AUI_TOUCH_SCREEN_TEST_FINISHED, //Touch screen测试结束
    AUI_BLUE_TOOTH_TEST,            //Bluetooth测试开始
    AUI_BLUE_TOOTH_TEST_FINISHED,   //Bluetooth测试结束
    AUI_EXPANSION_TEST,             //扩展板测试开始
    AUI_EXPANSION_TEST_FINISHED,    //扩展板测试结束
    AUI_KEY_INFO_INFORM_START = 0x1000,  //按键测试时发送的按键信息最小值
    AUI_KEY_INFO_INFORM_END = 0x2000,    //按键测试时发送的按键信息最大值
    AUI_WIFI_TEST_START,            //wifi测试开始
    AUI_WIFI_TEST_FINISHED,         //wifi测试结束
    AUI_SD_TEST_START,            //SD测试开始
    AUI_SD_TEST_FINISHED,         //SD测试结束
    AUI_RS485_TEST_START,            //RS485测试开始
    AUI_RS485_TEST_FINISHED,         //RS485测试结束
    AUI_AST_TEST_START,              //ast测试开始
    AUI_AST_TEST_FINISHED,           //ast测试结束
    AUI_VIDEO_PREVIEW_TEST_START,    //video preview测试开始
    AUI_VIDEO_PREVIEW_TEST_FINISHED, //video preview测试结束
    AUI_WIFI_TX_TEST_START,          //WIFI耦合发射测试开始
    AUI_WIFI_TX_TEST_FINISHED,       //WIFI耦合发射测试结束
    AUI_WIFI_RX_TEST_START,          //WIFI耦合接收开始
    AUI_WIFI_RX_TEST_FINISHED,       //WIFI耦合接收结束
    AUI_RS232_TEST_START,            //RS232测试开始
    AUI_RS232_TEST_FINISHED,         //RS232测试结束
    AUI_RTC_TEST_START,              //RTC测试开始
    AUI_RTC_TEST_FINISHED,           //RTC测试结束
    AUI_4G_TEST_START,               //4g模块测试开始
    AUI_4G_TEST_FINISHED,            //4g模块测试结束
    AUI_BATTERY_TEST_START,          //battery测试开始
    AUI_BATTERY_TEST_FINISHED,       //battery测试结束
    AUI_AGING_TEST,                  //老化测试开始
    AUI_AGING_TEST_FINISHED,         //老化测试结束
    AUI_EXP_LCD_TEST_START,
    AUI_EXP_LCD_TEST_FINISHED,
    AUI_EXP_LED_TEST_START,
    AUI_EXP_LED_TEST_FINISHED,
    AUI_EXP_USB_TEST_START,
    AUI_EXP_USB_TEST_FINISHED,
    AUI_EXP_KEY_TEST_START,
    AUI_EXP_KEY_TEST_FINISHED,
    AUI_FACE_RECOGNITION_TEST_START,          //人脸识别测试开始
    AUI_FACE_RECOGNITION_TEST_FINISHED,       //人脸识别测试结束
    AUI_ID_CARD_TEST_START,            //身份证测试开始
    AUI_ID_CARD_TEST_FINISHED,         //身份证测试结束
    AUI_QR_CODE_TEST_START,            //二维码测试开始
    AUI_QR_CODE_TEST_FINISHED,         //二维码测试结束
    AUI_DISTANCE_TEST_START,            //距离测试开始
    AUI_DISTANCE_TEST_FINISHED,         //距离测试结束
    AUI_HEAT_TEST_START,            //加热测试开始
    AUI_HEAT_TEST_FINISHED,         //加热测试结束
    AUI_TEMPERATURE_TEST_START,            //温度测试开始
    AUI_TEMPERATURE_TEST_FINISHED,         //温度测试结束
    AUI_HARDWARE_INFO_TEST_START,           //硬件参数测试开始
    AUI_HARDWARE_INFO_TEST_FINISHED,        //硬件参数测试结束    
    AUI_FACE_TEMPERATURE_TEST_START,           //人脸温度测试开始
    AUI_FACE_TEMPERATURE_TEST_FINISHED,        //人脸温度测试结束   
    AUI_WIEGAND_OUT_TEST_START,           //韦根out测试开始
    AUI_WIEGAND_OUT_TEST_FINISHED,        //韦根out测试结束     
    AUI_SDK_CHECK_TEST_START,           //可信模块测试开始
    AUI_SDK_CHECK_TEST_FINISHED,        //可信模块测试结束    
    AUI_RF_POWER_TEST_START,                /**< @brief 射频功率测试开始*/
    AUI_RF_POWER_TEST_FINISHED,             /**< @brief 射频功率测试结束*/
    AUI_433_TEST_START,                  /* 433测试开始 */
    AUI_433_TEST_FINISHED,               /* 433测试结束 */
    AUI_MOTOR_TEST_START,                /**< @brief 马达测试开始*/
    AUI_MOTOR_TEST_FINISHED,             /**< @brief 马达测试结束*/
    AUI_TEST_GST_START,     /**< 三轴传感器防拆测试开始 */
    AUI_TEST_GST_FINISHED,  /**< 三轴传感器防拆测试完成 */
    AUI_TEST_BLE_START,     /**< 蓝牙ble测试开始*/
    AUI_TEST_BLE_FINISHED,  /**< 蓝牙ble测试开始*/

    AUI_TEST_ITEM_MAX,
}ateUiInfo_e;

typedef enum
{
    ATE_SYNC_RESPONSE = 0,  //平台同步等待测试运行结果返回，平台上报测试结果。
    ATE_ASYNC_RESPONSE      //产品异步运行测试并上报测试结果。

}ateResponseType_e;

/*按键测试时需要在话机端显示键值。处理时将键值和按键状态保存在了uiInfo中
  (keyStatus左移11位保存在了AUI_KEY_VALUE_INFORM_START最高位的下一位),上报给产品*/
#define KEY_STATUS_SAVE_OFFSET 11 

typedef enum
{
    ATE_ADEV_NONE = 0,
    ATE_ADEV_HANDFREE, 
    ATE_ADEV_HEADSET,
    ATE_ADEV_HANDSET,
    ATE_ADEV_BLUETOOTH,
    ATE_ADEV_IVR,
    ATE_ADEV_LINE_OUT,
    ATE_ADEV_MAX,
}ateAudioDev_e;

typedef enum
{
    ATE_PORT_SPEED_INVALID = 0,
    ATE_PORT_SPEED_10FD = 10,        /*十兆*/
    ATE_PORT_SPEED_100FD = 100,   /*百兆*/
    ATE_PORT_SPEED_1000FD = 1000,       /*千兆*/
}atePortSpeed_e;

typedef enum
{
    ATE_WAN_PORT = 0,
    ATE_LAN_PORT,
}atePortType_e;

/* 触摸屏按键的坐标值 */
typedef struct
{
    int32_t x;  /* 横向坐标 */
    int32_t y;  /* 纵向坐标 */
}ateKeyCoordinate_t;

/* ATE测试类型定义 */
typedef enum
{
    ATE_NONE_TEST,
    ATE_HOOK_TEST_MODULE,
    ATE_KEYPAD_TEST_MODULE,
    ATE_LCD_TEST_MODULE,
    ATE_LED_TEST_MODULE,
    ATE_VOICE_TEST_MODULE,
    ATE_IPCALL_TEST_MODULE,
    ATE_USB_TEST_MODULE,
    ATE_CARD_TEST_MODULE,
    ATE_LOCK_TEST_MODULE,
    ATE_SWITCH_TEST_MODULE,
    ATE_EHS_TEST_MODULE,
    ATE_RING_TEST_MODULE,
    ATE_TONE_TEST_MODULE,
    ATE_TOUCH_SCREEN_TEST_MODULE,
    ATE_BLUE_TOOTH_TEST_MODULE,
    ATE_EXPANSION_TEST_MODULE,      /* 扩展板测试 */
    ATE_WIFI_TEST_MODULE,
    ATE_SD_TEST_MODULE,
    ATE_RS485_TEST_MODULE,
    ATE_AST_TEST_MODULE,
    ATE_WRTTE_CERT_MODULE,
    ATE_CHECK_CERT_MODULE,
    ATE_VIDEO_PREVIEW_TEST_MODULE,
    ATE_WIFI_TX_TEST_MODULE,
    ATE_WIFI_RX_TEST_MODULE,
    ATE_RS232_TEST_MODULE,
    ATE_RTC_TEST_MODULE,
    ATE_4G_TEST_MODULE,
    ATE_BATTERY_TEST_MODULE,
    ATE_EXP_LCD_TEST_MODULE,
    ATE_EXP_LED_TEST_MODULE,
    ATE_EXP_USB_TEST_MODULE,
    ATE_EXP_KEY_TEST_MODULE, 
    ATE_FACE_RECOGNITION_TEST_MODULE,    /*人脸识别测试*/
    ATE_DOWNLOAD_PICTURE_MODULE,    /*下载人脸图片*/
    ATE_ID_CARD_TEST_MODULE,    /*身份证测试*/
    ATE_QR_CODE_TEST_MODULE,    /*二维码测试*/
    ATE_DISTANCE_TEST_MODULE,    /*距离测试*/
    ATE_HEAT_TEST_MODULE,    /*加热测试*/
    ATE_TEMPERATURE_TEST_MODULE,    /*温度测试*/
    ATE_HARDWARE_INFO_TEST_MOUDLE,
    ATE_FACE_TEMPERATURE_TEST_MOUDLE,    /**< @brief 人脸温度测试*/
    ATE_WIEGAND_OUT_TEST_MOUDLE,
    ATE_TEST_RESULT_DOWNLOAD,    /**< @brief 单机ate测试结果上报*/
    ATE_SDK_CHECK_TEST_MOUDLE,    /**< @brief 可信模块测试*/
    ATE_RF_POWER_TEST_MODULE,   /**< @brief 射频(radio-frequency)功率测试*/
    ATE_433_TEST_MODULE,     /* 433功能测试 */
    ATE_MOTOR_TEST_MODULE,   /**< @brief 马达振动测试*/
    ATE_CMD_DOWNLOAD_FACE_LICENSE_MODULE,   /**< 人脸授权通行证下载 */
    ATE_TEST_GST_MODULE,            /**< 三轴传感器测试 */
    ATE_TEST_BLE_MODULE,            /**< 蓝牙ble测试 */
}ateTestType_e;

/* @brief 产品上报ate特定类型测试结果 */
typedef struct
{
    ateTestType_e type;     /* ate测试类型 */
    bool_t success;         /* 测试结果 TRUE/FALSE */
    char reason[ATE_REASON_LEN_MAX];    /* 测试失败时的原因(可选) */
    union 
    {
        struct
        {
            char rssi[ATE_RSSI_MAX_LEN];   /* 测试结果信号强度值 */
        }test433;
    }data;
    
}ateTestResult_t;

/* @brief ate请求产品执行特定的命令定义，包含通用的也包括特定类型用到的特殊命令 */
typedef enum
{
    ATE_TEST_CMD_START = 0,     /* 通用，特定测试开始命令 */
    ATE_TEST_CMD_STOP,          /* 通用，特定测试结束命令 */
    
    /* 特定的命令在下面扩展定义 */
    
}ateTestCmd_e;

/* @brief ate 语音测试项目 */
typedef enum
{
    ATE_AST_NONE,            /* 没有指定测试项目 */           
    ATE_AST_SPK_TEST,        /* 测试spk */
    ATE_AST_MAIN_MIC_TEST,   /* 测试mic */
    ATE_AST_ECHO_TEST,       /* 测试耦合 */
    
}ateAstTestItem_e;

/* @brief 物理层头部前倒码 */
typedef enum
{
    GREED_FIELD_ERROR = -1, 
    GREED_FIELD_MF,
    GREED_FIELD_GF,   
}ateGreedField_e;

/* @brief 抓图通过复用视频预览实现 */
typedef enum
{
    ATE_VIDEO_PREVIEW,
    ATE_SNAP_SHORT,
}ateVideoPreviewMode_e;    

typedef enum
{
    ATE_EXPANSION_LCD_TEST = 0,
    ATE_EXPANSION_LED_TEST,
    ATE_EXPANSION_KEY_TEST,
    ATE_EXPANSION_USB_TEST,
}ateExpansionTestType_e;

/* 扩展板测试 */
typedef struct
{
    int32_t expId;  /* 要测试的扩展板ID，按照连接顺序定义ID */
    ateExpansionTestType_e testType;   /* 扩展板测试类型 */
    
}ateExpansionTestParam_t; 

/* @brief ate请求产品执行特定的命令所需传递/返回的参数 值-结果类型参数 */
/*        注意有些结构体中含有申请的内存，由平台负责释放。如果回调中传入了该参数，请先拷贝一份使用，避免在异步处理时被平台释放出错。 */
typedef union
{
    /* 根据需要添加特定参数类型定义 struct类型 */
    struct
    {
        char *peerBTMac;                        /* 辅助测试蓝牙mac地址 */
        char ipAddr[ATE_SERVER_ADDR_MAX_LEN];   /* 辅助测试话机的ip地址 */
        char *rssi;   /* ate测试中接受的Rssi参数 */
        int16_t responseRssi;   /* 蓝牙测试所返回的信号强度，如果需要平台同步上报结果，则需要产品赋值 */
        ateResponseType_e responseType;   /* 蓝牙测试中的结果上报的模式，为0，平台同步等待并上报结果，默认值为1 为产品上报 */
    }bluetooth;
    struct
    {
        char ssid[USERNAME_LEN_MAX];
        char password[PASSWORD_LEN_MAX];
    }wifi;

    struct
    {
        char deviceId[MAC_LEN_MAX];           /* 默认是设备的MAC地址 */
        char callIp[ATE_SERVER_ADDR_MAX_LEN]; /* ip呼叫号码 */
        ateAudioDev_e audioDev;               /* 目前固定值为ATE_ADEV_HANDFREE */
        ateAstTestItem_e testItem;            /* 值为Spk/Main_Mic/Echo */
    }ast;

    struct
    {
        char mac[MAC_LEN_MAX];                  /* MAC地址 */
        char url[URL_LEN_MAX];                  /* 文件下载地址 */
        char digest[ATE_DIGEST_HEX_STR];        /* digest校验 */            
        int32_t len;                            /* 文件长度 */
    }cert;

    struct
    {
        char url[URL_LEN_MAX]; 
        ateVideoPreviewMode_e mode;
        bool_t isFct;
    }videoPreview;

    struct
    {
        uint32_t channel;               /* 信道 */
        double rate;                    /* 速率 */
        uint32_t len;                   /* 发送包大小 */
        uint32_t bandWidth;             /* 信道带宽 */
        ateGreedField_e greedField;     /* 物理层头部前导码 */
        char *mode;
    }wifiCoupling;

    struct
    {
        bool_t isFct;           /* 测试类型是否为fct */
    }led;

    struct
    {
        bool_t isFct;           /* 测试类型是否为fct */
    }ipcall;

    struct
    {
        bool_t isFct;           /* 测试类型是否为fct */        
        ulist_t *keyPointList;  
    }touchScreen;

    struct
    {
        bool_t isFct;                       /* 测试类型是否为fct */      
        char datetime[ATE_TIME_STR_MAX_LEN];    /* 实时时钟(值结果参数) */    
    }rtc;

    struct
    {   
        char reason[ATE_REASON_LEN_MAX];
        char rssi[ATE_RSSI_MAX_LEN];   /* 信号强度 */ 
    }test4G;

    struct
    {   
        char value[ATE_BATTERY_VALUE_MAX_LEN];   
    }battery;
    
    ateExpansionTestParam_t expansion;

    struct
    {
        char url[URL_LEN_MAX];          /* 图片下载地址 */     
    }downloadPicture;

    struct
    {   
        char temperature[ATE_TEMPERATURE_MAX_LEN];
        char reason[ATE_REASON_LEN_MAX];
    }faceRecognition;

    struct
    {   
        char id[ATE_ID_VALUE_MAX_LEN];
        char name[NAME_LEN_MAX];
    }idCard;

    struct
    {   
        char text[ATE_QR_CODE_VALUE_MAX_LEN];         /* 二维码信息 */   
    }QRCode;

    struct
    {   
        char value[ATE_DISTANCE_VALUE_MAX_LEN];   
    }distance;

    struct
    {   
        char reason[ATE_REASON_LEN_MAX];          
    }heat;

    struct
    {   
        char value[ATE_TEMPERATURE_MAX_LEN];        
    }temperature;

    struct
    {   
        char frequency[ATE_FREQUENCY_MAX_LEN];        
    }hardwareInfo;

    struct
    {   
        char value[ATE_TEMPERATURE_MAX_LEN];        
    }faceTemperature;

    struct
    {
        char reason[ATE_REASON_LEN_MAX];
        ateResponseType_e responseType;   /* 韦根out测试中的结果上报的模式，为0，平台同步等待并上报结果，默认值为1 为产品上报 */
    }wiegandOut;

    struct
    {   
        char reason[ATE_REASON_LEN_MAX];
    }sdkCheck;

    struct
    {
        char reason[ATE_REASON_LEN_MAX];
        char frequency[ATE_FREQUENCY_MAX_LEN];  /**< @brief 对讲频率*/
    }RfPower;

    struct
    {
        char id[ATE_ID_VALUE_MAX_LEN];   /* 设备的唯一id */
        char rssi[ATE_RSSI_MAX_LEN];   /* 设备信号强度 */
    }key433;

    struct
    {
        char id[ORDER_ID_LEN_MAX];         /* 订单号 */
    }faceLicenseInfo;

    struct
    {
        int32_t x;  /* x轴坐标 */
        int32_t y;  /* y轴坐标 */
        int32_t z;  /* ｚ轴坐标 */
    }gSensorTamper;

    struct
    {
        char mac[MAC_LEN_MAX];
        char name[NAME_LEN_MAX];
    }testBle; 
 }ateTestParam_u;

/*
* @brief ate模块初始化接口
*
* @return OK/ERROR, 返回ERROR时，表示初始化失败，ate模块会释放资源，自动退出。
*/
status_t ateInit();
/*
* @brief ate模块退出接口
* 结束线程，释放资源，恢复数据结构
* 
* @return OK/ERROR, 返回ERROR时，表示清退失败，可能会影响下次初始化。
*/
status_t ateUninit();

typedef status_t (*ateVoidParamCb)();
typedef status_t (*ateIntParamCb)(int32_t);
typedef status_t (*ateGeneralParamCb)(ateTestParam_u *);

/********** ate ui inform ************/
typedef status_t (*ateUiInfoCb)(ateUiInfo_e type);

/******** led test ******************/
typedef status_t (*ledToggleCb)(bool_t controlAll, int32_t keyValue);

/******** lcd test *****************/
typedef status_t (*lcdPixelToggleCb)();
typedef status_t (*lcdBacklightToggleCb)();
typedef status_t (*lcdBrightnessCb)(int32_t dir);
typedef status_t (*lcdContrastCb)(int32_t dir);
typedef status_t (*lcdResetCb)();

/********* ip call *******************/
typedef status_t (*ipCallStartCb)(const char *ipAddr, const char *frequency);
typedef status_t (*ipCallStopCb)();
typedef status_t (*ipCallADevSetCb)(ateAudioDev_e dev);
typedef status_t (*ipCallVolumeSetCb)(int32_t dir);

/********* voice echo ****************/
typedef status_t (*voiceEchoStartCb)();
typedef status_t (*voiceEchoStopCb)();
typedef status_t (*voiceEchoADevSetCb)(ateAudioDev_e dev);
typedef status_t (*voiceEchoVolumeSetCb)(int32_t dir);

/********* ring ****************/
typedef status_t (*ringStartCb)();
typedef status_t (*ringStopCb)();
typedef status_t (*ringADevSetCb)(ateAudioDev_e dev);
typedef status_t (*ringVolumeSetCb)(int32_t dir);

/********* tone ****************/
typedef status_t (*toneStartCb)();
typedef status_t (*toneStopCb)();
typedef status_t (*toneADevSetCb)(ateAudioDev_e dev);
typedef status_t (*toneVolumeSetCb)(int32_t dir);

/********** usb func ****************/
typedef status_t (*usbReadCb)();
typedef status_t (*usbWriteCb)();

/********** prop func ***************/
typedef status_t (*getDevModelCb)(char *valueBuf, int32_t maxLen);
typedef status_t (*getPidCb)(char *valueBuf, int32_t maxLen);
typedef status_t (*getAppVersionCb)(char *valueBuf, int32_t maxLen);
typedef status_t (*getSysVersionCb)(char *valueBuf, int32_t maxLen);
typedef atePortSpeed_e (*getPortSpeedCb)(atePortType_e type);
/*
typedef status_t (*getWanSpeedCb)(char *valueBuf, int32_t maxLen);
typedef status_t (*getLanSpeedCb)(char *valueBuf, int32_t maxLen);*/
typedef status_t (*getScreenResolutionCb)(int32_t *width, int32_t *height);
typedef status_t (*getNetConnectedTypeCb)(char *value, int32_t maxLen);
typedef status_t (*getUpdateResultCb)();
typedef status_t (*getTouchScreenSensorIdCb)(char *value, int32_t maxLen);
typedef status_t (*getExpandVersionCb)(char *value, int32_t maxLen);

/************ sys func **************/
typedef status_t (*getDevMacCb)(char *valueBuf, int32_t maxLen);
typedef status_t (*setDevMacCb)(const char *mac, const char *macCode, const char *macTime, const char *sn, const char *key, char *macNum);
typedef status_t (*factoryResetCb)();
typedef status_t (*sysRebootCb)();

/*********** ate config ******************/
typedef status_t (*configIdGetCb)(char *value, int32_t maxLen);
typedef status_t (*configIdSetCb)(const char *value);

/********** update ******************/
typedef status_t (*updateCb)(const char *type, const char *url, const char *user, const char *pwd, const char *file);
typedef bool_t (*updateNeedDisconnectCb)(const char *type);

/******** door phone lock test *****************/
typedef status_t (*lockToggleCb)();

/*****************translate softkey to mapkey************/
typedef status_t (*transSoftkeyCb)(int32_t *key,int32_t keyState);

/***************** Touch screen Test **************/
/* 触摸屏测试开始回调函数定义, testPointList是ate下发按键坐标列表, 成员是ateKeyCoordinate_t */
typedef status_t (*touchScreenTestStartCb)(ulist_t *testPointList);
typedef status_t (*touchScreenTestStopCb)();

/* 触摸屏测试结束需要产品将按键的实际坐标返回给ate, 
   testPointList是实际按下的按键坐标列表, 成员是ateKeyCoordinate_t */
typedef status_t (*touchScreenTestPointGetCb)(ulist_t *testPointList);

/****************** Common Ate test start func definition *********************/
/**
 * @brief ate定义通用回调函数，此回调可以支持各类测试的各种请求，避免了每增加一个测试都需要产品注册N个回调的问题
 * @param type ate请求针对的测试类型
 * @param cmd ate请求的指令类型
 * @param param cmd对应的参数信息, 注意! 可以为NULL
 * @return OK/ERROR 请求执行成功/失败
 */
typedef status_t (*ateTestRequestCb)(ateTestType_e type, ateTestCmd_e cmd, ateTestParam_u *param);

/*****************key process************/
typedef status_t (*ateKeyProcessCb)(ateTestType_e type, vCoreKeyRaiseInfo_t *keyInfo);

typedef status_t (*ateInfoGetCb)(char *valueBuf, int32_t maxLen);

/************ callback register *******************/
status_t ateUiInfoCbRegister(ateUiInfoCb);

status_t ateLedToggleCbRegister(ledToggleCb);

status_t ateLcdPixelToggleCbRegister(lcdPixelToggleCb);
status_t ateLcdBacklightToggleCbRegister(lcdBacklightToggleCb);
status_t ateLcdBrightnessCbRegister(lcdBrightnessCb);
status_t ateLcdContrastCbRegister(lcdContrastCb);
status_t ateLcdResetCbRegister(lcdResetCb);

status_t ateIpCallStartCbRegister(ipCallStartCb);
status_t ateIpCallStopCbRegister(ipCallStopCb);
status_t ateIpCallADevSetCbRegister(ipCallADevSetCb);
status_t ateIpCallVolumeSetCbRegister(ipCallVolumeSetCb);

status_t atevoiceEchoStartCbRegister(voiceEchoStartCb);
status_t ateVoiceEchoStopCbRegister(voiceEchoStopCb);
status_t ateVoiceEchoADevSetCbRegister(voiceEchoADevSetCb);
status_t ateVoiceEchoVolumeSetCbRegister(voiceEchoVolumeSetCb);

status_t ateRingStartCbRegister(ringStartCb);
status_t ateRingStopCbRegister(ringStopCb);
status_t ateRingADevSetCbRegister(ringADevSetCb);
status_t ateRingVolumeSetCbRegister(ringVolumeSetCb);

status_t ateToneStartCbRegister(toneStartCb);
status_t ateToneStopCbRegister(toneStopCb);
status_t ateToneADevSetCbRegister(toneADevSetCb);
status_t ateToneVolumeSetCbRegister(toneVolumeSetCb);

status_t ateUsbReadCbRegister(usbReadCb);
status_t ateUsbWriteCbRegister(usbWriteCb);

status_t ateGetDevModelCbRegister(getDevModelCb);
status_t ateGetPidCbRegister(getPidCb);
status_t ateGetAppVersionCbRegister(getAppVersionCb);
status_t ateGetSysVersionCbRegister(getSysVersionCb);
status_t ateGetPortSpeedCbRegister(getPortSpeedCb);/*获取网速*/
void ateGetScreenResolutionCbRegister(getScreenResolutionCb);
void ateGetNetConnectedTypeCbRegister(getNetConnectedTypeCb); 
void ateGetUpdateResultCbRegister(getUpdateResultCb);
void ateGetTouchScreenSensorIdCbRegister(getTouchScreenSensorIdCb func);

status_t ateGetDevMacCbRegister(getDevMacCb);
status_t ateSetDevMacCbRegister(setDevMacCb);
status_t ateFactoryResetCbRegister(factoryResetCb);
status_t ateSysRebootCbRegister(sysRebootCb);

status_t ateConfigIdGetCbRegister(configIdGetCb);
status_t ateConfigIdSetCbRegister(configIdSetCb);

status_t ateUpdateCbRegister(updateCb);
status_t ateUpdateNeedDisconnectCbRegister(updateNeedDisconnectCb func);

status_t ateLockToggleCbRegister(lockToggleCb);

status_t ateTransSoftkeyCbRegister(transSoftkeyCb);

void ateTouchScreenStartCbRegister(touchScreenTestStartCb cb);
void ateTouchScreenStopCbRegister(touchScreenTestStopCb cb);
void ateTouchScreenTestPointGetCbRegister(touchScreenTestPointGetCb cb);

void ateBlueToothTestStartCbRegister(ateGeneralParamCb cb);
void ateBlueToothTestStopCbRegister(ateVoidParamCb cb);
/**
 * @brief 产品注册回调给ate，ate后续的请求通过此回调通知产品执行特定指令
 *        后续添加新的测试类型时，都通过此接口的参数扩展来支持，不再要求产品注册更多回调
 * @param cb 产品处理ate指令的回调函数
 * @return OK/ERROR 成功/失败
 */
status_t ateTestRequestCbRegister(ateTestRequestCb cb);

/**
 * @brief 获取扩展板版本号的回调函数注册
 * @param cb 获取扩展板版本号的回调函数
 * @return OK/ERROR 成功/失败
 */
status_t ateGetExpandVersionCbRegister(getExpandVersionCb func);


/**
 * @brief 用于产品上报特定类型ate测试结果
 * @param result 测试结果信息
 * @return OK/ERROR ate处理成功/失败
 */
status_t ateTestResultReport(ateTestResult_t *result);

/**
 * @brief ast测试时，结果上报的接口
 * @param isBuild 是否建立通话
 * @return OK/ERROR 
 */
status_t ateAstTestResultSend(bool_t isBuild, char *reason);

/**
 * @brief WIFI耦合接收时，结果上报的接口
 * @param rx   收到数据包的个数
 * @param fcsErr  帧校验错误包的个数
 * @param plcpErr 物理层错误包的个数
 * @return OK/ERROR 
 */
status_t wifiRxResultMsgSend(int32_t rx, int32_t fcsErr, int32_t plcpErr);

/**
 * @brief WIFI耦合测试时，结果上报的接口
 * @param testType 测试类型 ATE_WIFI_TX_TEST_MODULE或者ATE_WIFI_RX_TEST_MODULE
 * @param cmd 执行命令
 * @param sucess 执行结果
 * @param reason 原因
 * @return OK/ERROR 
 */
status_t wifiCouplingResultSend(ateTestType_e testType, ateTestCmd_e cmd, bool_t sucess, char *reason);

/**
 * @brief 内置蓝牙测试时，结果上报的接口，如果产品通过异步上报结果，需要自己调用该接口上报，否则平台同步上报。
 * @param sucess TRUE/FALSE 执行结果
 * @param responseRssi 通过扫描获取到的信号强度,合法值为负数，如果测试中不带Rssi请传0。
 * @param reason 测试失败原因，可选，如果没有就传NULL。
 * @return OK/ERROR 
 */
status_t ateBlueToothResultSend(bool_t success, int16_t responseRssi, char *reason);

/* 扩展板ate测试结果上报接口 */
status_t expansionTestResultSend(ateExpansionTestType_e type, bool_t sucess, char *reason);

/**
 * @brief 注册按键处理函数
 * @param 回调函数
 * @return OK/ERROR
 */
status_t ateKeyProcessCbRegister(ateKeyProcessCb cb);

/**
 * @brief 停止循环测试线程
 * @param 无
 * @return 无
 */
void ateLoopTestThreadStop();

/**
 * @brief 发送抓拍图片信息
 * @param snapShotInfo 抓拍的图片信息
 * @param infoLen 信息长度
 * @return OK/ERROR
 */
status_t ateSnapShotInfoSend(char *snapShotInfo, int32_t infoLen);

/**
 * @brief 发送人体感应距离值
 * @param distanceValue 距离值
 * @return 成功返回OK，失败返回ERROR
 */
status_t distanceValueSend(char *distanceValue);

/**
 * @brief 注册获取cupid回调函数
 * @param 回调函数
 * @return 无
 */
void ateCpuIdGetCbRegister(ateInfoGetCb cb);

/**
 * @brief 注册获取emmcid回调函数
 * @param 回调函数
 * @return 无
 */
void ateEmmcIdGetCbRegister(ateInfoGetCb cb);

/**
 * @brief 注册获取Wifi Mac回调函数
 * @param 回调函数
 * @return 无
 */
void ateWifiMacGetCbRegister(ateInfoGetCb cb);

/**
 * @brief 注册获取BlueTooth Mac回调函数
 * @param 回调函数
 * @return 无
 */
void ateBlueToothMacGetCbRegister(ateInfoGetCb cb);

/**
 * @brief 将ate测试类型的枚举转化为对应的字符串
 * @param testType ateate测试类型的枚举
 * @return 字符串
 */
const char* ateCmdNameGetFromTestType(ateTestType_e testType);

/**
 * @brief 发送单机ate测试测试结果
 * @param ateTestResult ate测试结果
 * @return OK/ERROR
 */
status_t ateTestResultSend(char *ateTestResult);


/** 
 * @brief 提供人脸授权测试结果上报   
 * @param success 成功:TRUE 失败:FALSE 
 * @param reason 失败原因,成功则传NULL
 * @return status_t OK/ERROR 
 */
status_t ateCmdDownFaceLicenseResultSend(bool_t success, char *reason);


#ifdef __cplusplus
}
#endif
#endif
