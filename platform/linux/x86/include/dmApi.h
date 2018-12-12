/**
 * @file  dmApi.h
 * @brief device manager 模块对外的接口
 *
 * @author chenying 2015-12-14
*/

#ifndef _DM_API_H_
#define _DM_API_H_

#include "ulist.h"
#include "uTimer.h" 
#include "coreKeyDefs.h"
#include "coreBaseTypes.h"
 
#define MAX_KEY_CODE       1024
#define KEY_CODE_INVALID    -1

#define DM_EVENT_SYSKEY             "DM_EVENT_SYSKEY"
#define DM_EVENT_NAME_KEY           "DM_EVENT_KEY"
#define DM_EVENT_ETH_UP             "DM_EVENT_ETH_UP"
#define DM_EVENT_ETH_DOWN           "DM_EVENT_ETH_DOWN"
#define DM_EVENT_LAN_ETH_UP         "DM_EVENT_LAN_ETH_UP"
#define DM_EVENT_LAN_ETH_DOWN       "DM_EVENT_LAN_ETH_DOWN"
#define DM_EVENT_WIFI_LINK_UP       "DM_EVENT_WIFI_LINK_UP"
#define DM_EVENT_WIFI_LINK_DOWN     "DM_EVENT_WIFI_LINK_DOWN"
#define DM_EVENT_WIFI_DONGLE_UP     "DM_EVENT_WIFI_DONGLE_UP"
#define DM_EVENT_WIFI_DONGLE_DOWN   "DM_EVENT_WIFI_DONGLE_DOWN"
#define DM_EVENT_HEADSET_PLUG_IN    "DM_EVENT_HEADSET_PLUG_IN"
#define DM_EVENT_HEADSET_POLL_OUT   "DM_EVENT_HEADSET_POLL_OUT"
#define DM_EVENT_BLUETOOTH_ON       "DM_EVENT_BLUETOOTH_ON"
#define DM_EVENT_BLUETOOTH_OFF      "DM_EVENT_BLUETOOTH_OFF"
#define DM_EVENT_USB_STATUS         "DM_EVENT_USB_STATUS"
/*#define DM_EVENT_ETH_UP             "EthUp"
#define DM_EVENT_ETH_DOWN           "EthDown"
#define DM_EVENT_HEADSET_PLUG_IN    "HeadsetPlugIn"
#define DM_EVENT_HEADSET_POLL_OUT   "HeadsetPollOut"*/

/**
 * @brief DM模块支持的device类型
 */
typedef enum
{
    DM_DEVICE_NONE = 0,
    DM_DEVICE_KEY,
    DM_DEVICE_HANDSET,
    DM_DEVICE_HEADSET,
    DM_DEVICE_ETH,
    DM_DEVICE_LAN_ETH,
    DM_DEVICE_WIFI,
    DM_DEVICE_LED,
    
    DM_DEVICE_BLUETOOTH,
    DM_DEVICE_USB,
    DM_DEVICE_EXTENDBOARD,
    //DM_DEVICE_CHANNEL,
    DM_DEVICE_TOUCH_SCREEN,
    DM_DEVICE_DOORLOCK,
    DM_DEVICE_ALERTIN,
    DM_DEVICE_ALERTOUT,
    DM_DEVICE_CARDRX,

    DM_DEVICE_MAX
}dmDeviceType_e;

/**
 * @brief 手柄的摘挂状态
 */
typedef enum
{
    DM_HANDSET_STATUS_OFF_HOOK,
    DM_HANDSET_STATUS_ON_HOOK,    
}dmHandsetHookStatus_e;

/**
 * @brief 耳机的插拔状态
 */
typedef enum
{
    DM_HEADSET_STATUS_NOT_AVAILABLE = -1,
    DM_HEADSET_STATUS_PLUG_IN,
    DM_HEADSET_STATUS_POLL_OUT,    
}dmHeadsetInsertionStatus_e;

/**
 * @brief 网线的连接状态
 */
typedef enum
{
    DM_ETH_LINK_NOT_AVAILABLE = -1,
    DM_ETH_LINK_CONNECTED,
    DM_ETH_LINK_DISCONNECTED,    
}dmEthLinkStatus_e;

/**
 * @brief 无线dongle的连接状态
 */
typedef enum
{
    DM_WIFI_DONGLE_NOT_AVAILABLE = -1,
    DM_WIFI_DONGLE_PLUG,
    DM_WIFI_DONGLE_PULL,
}dmWifiPlugAndPullStatus_e;

/**
 * @brief 无线的连接状态
 */
typedef enum
{
    DM_WIFI_LINK_NOT_AVAILABLE = -1,
    DM_WIFI_LINK_CONNECTED,
    DM_WIFI_LINK_DISCONNECTED,
}dmWifiLinkStatus_e;

typedef enum
{
    DM_BLUETOOTH_STATUS_NOT_AVAILABLE = -1,
    DM_BLUETOOTH_STATUS_ON,
    DM_BLUETOOTH_STATUS_OFF,
    
}dmBluetoothStatue_e;
	
typedef enum
{
    DM_USB_STATUS_NOT_AVAILABLE = -1,
    DM_USB_OVERLOAD,
    DM_USB_NOT_OVERLOAD,
    DM_USB_CONNECTED,
    DM_USB_DISCONNECTED,

    DM_USB_STATUS_MAX,
}dmUsbStatus_e;

#if 0
typedef struct _dmHandsetInfo_t
{
    
}dmHandsetInfo_t;

typedef struct _dmHeadsetInfo_t
{
    
}dmHeadsetInfo_t;

typedef struct _dmBluetoothInfo_t
{
    
}dmBluetoothInfo_t;

typedef enum
{
    DM_TOUCH_STATUS_PRESSED,        /*按下*/
    DM_TOUCH_STATUS_RELEASED,       /*抬起*/
    DM_TOUCH_STATUS_LONG_CLICKED,   /*长按*/
    DM_TOUCH_STATUS_SLIDING,        /*滑动*/
}dmTouchStatus_e;
#endif

/**
 * @brief 定义DM支持的LED灯的类型（有可能需要像按键一样，到base目录下定义）
 */
typedef enum
{
    DM_LED_NONE,
    DM_LED_SYSTEM,
    DM_LED_POWER,
    DM_LED_MWI,
    DM_LED_RINGING,
    DM_LED_TALKING,
    DM_LED_ETH_STATUS,
    DM_LED_MUTE,
    DM_LED_HANDFREE,
    DM_LED_HEADSET,

    DM_LED_LINE_START,
    DM_LED_LINE1 = DM_LED_LINE_START,
    DM_LED_LINE2,
    DM_LED_LINE3,
    DM_LED_LINE4,
    DM_LED_LINE_END,

    
    DM_LED_DSSKEY_START,
    DM_LED_DSSKEY1 = DM_LED_DSSKEY_START,
    DM_LED_DSSKEY2,
    DM_LED_DSSKEY3,
    DM_LED_DSSKEY4,
    DM_LED_DSSKEY5,
    DM_LED_DSSKEY6,
    DM_LED_DSSKEY7,
    DM_LED_DSSKEY8,
    DM_LED_DSSKEY9,
    DM_LED_DSSKEY10,
    DM_LED_DSSKEY11,
    DM_LED_DSSKEY12,
    DM_LED_DSSKEY_END = DM_LED_DSSKEY_START + 100,
    
    DM_LED_EXTERN_START,
    DM_LED_EXTERN_1 = DM_LED_EXTERN_START,
    DM_LED_EXTERN_2,
    
    DM_LED_EXTERN_END = DM_LED_EXTERN_START + 100,
    
    DM_LED_MAX,
    
}dmLedType_e;

typedef enum
{
    DM_LED_CTL_INVALID = -1,
    DM_LED_CTL_OFF = 0,
    DM_LED_CTL_ON,
    DM_LED_CTL_BLINK_SLOW,      /* 3s on/off dmLed.c里有宏定义*/
    DM_LED_CTL_BLINK_FAST,      /* 1s on/off dmLed.c里有宏定义 */
    DM_LED_CTL_BLINK_NORMAL,    /* 2s on/off dmLed.c里有宏定义*/
    DM_LED_CTL_BLINK_CUSTOMIZED,
    
    DM_LED_CTL_MAX,
}dmLedCtl_e;

typedef enum
{    
    DM_LED_COLOR_INVALID = -1,

    DM_LED_COLOR_GREEN = 0,
    DM_LED_COLOR_RED,
    DM_LED_COLOR_ORANGE,
    DM_LED_COLOR_BLUE,
    DM_LED_COLOR_YELLOW,    /* Green+Red */

    DM_LED_COLOR_MAX,
}dmLedColor_e;

/**
 * @brief 设备通知DM模块按键的事件信息
 */
typedef struct _dmNotifyKeyInfo_t
{
    int32_t keyCode;            /*扫描码*/
    vCoreKeyStatus_e keyStatus; /*按键状态 按下/抬起*/
}dmKeyNotifyInfo_t;

/**
 * @brief 用于设备初始化DM模块的按键映射表结构
 */
typedef struct _dmKeyMapInfo_t
{
    int32_t keyCode;
    vCoreKey_e key;
}dmKeyMapInfo_t;

/**
 * @brief 用于设备初始化DM模块的LED灯映射表结构
 */
typedef struct _dmLedMapInfo_t
{
    dmLedType_e led;
    int32_t ledCode;
}dmLedMapInfo_t;

/* @brief 定义不同硬件的灯的能力，包括支持的颜色种类和控制类型 */
typedef struct
{
    dmLedType_e type;
    bool_t supportedColor[DM_LED_COLOR_MAX];
    bool_t supportedCtl[DM_LED_CTL_MAX];
}dmLedCapability_t;

#if 0
typedef struct _dmETHInfo_t
{
    
}dmETHInfo_t;

typedef struct _dmUSBInfo_t
{
    
}dmUSBInfo_t;

typedef struct _dmExtendBoardInfo_t
{
    
}dmExtendBoardInfo_t;

typedef struct _dmChannelInfo_t
{
    
}dmChannelInfo_t;

typedef struct _dmLedInfo_t
{
    
}dmLedInfo_t;

typedef struct _dmTouchInfo_t
{
    int32_t pressedAxisX;           /*按下的x轴*/            
    int32_t pressedAxisY;           /*按下的y轴*/            
    int32_t releasedAxisX;          /*抬起的x轴*/            
    int32_t releasedAxisY;          /*抬起的y轴*/
    dmTouchStatus_e touchStatus;
}dmTouchInfo_t;
#endif

/**
 * @brief 需要设备提供的控制LED等状态的接口（未定）
 */
typedef status_t (*dmLedCtrlCb)(int32_t ledCode, bool_t on, dmLedColor_e color);

/**
 * @brief 需要设备提供的查询手柄摘挂状态的回调函数
 */
typedef dmHandsetHookStatus_e (*dmHandsetHookStatusGetCb)();

/**
 * @brief 需要设备提供的查询网线连接状态的回调函数
 */
typedef dmEthLinkStatus_e (*dmEthLinkStatusGetCb)();

/**
 * @brief 需要设备提供的查询无线连接状态的回调函数
 */
typedef dmWifiLinkStatus_e (*dmWifiLinkStatusGetCb)();

/**
 * @brief 需要设备提供的查询耳机插拔状态的回调函数
 */
typedef dmHeadsetInsertionStatus_e (*dmHeadsetInsertionStatusGetCb)();

/**
 * @brief 需要设备提供的查询蓝牙连接状态的回调函数
 */
typedef dmBluetoothStatue_e (*dmBluetoothConnectStatusGetCb)();

/**
 * @brief 需要设备提供的查询USB状态的回调函数
 */
typedef dmUsbStatus_e (*dmUsbStatusGetCb)();

/**
 * @brief 
 */
typedef status_t (*dmDoorLockFuncptr)(int32_t lockNum, int32_t cmd);

/**
 * @brief 
 */
typedef status_t (*dmAlertCtlFuncptr)(int32_t portNum, int32_t cmd);

/*typedef status_t (*dmEthFuncptr)(void *param, int32_t cmd);
typedef status_t (*dmUsbFuncptr)(void *param, int32_t cmd);
typedef status_t (*dmKeypadFuncptr)(void *param, int32_t cmd);
typedef status_t (*dmTouchpadFuncptr)(void *param, int32_t cmd);
typedef status_t (*dmExBoardFuncptr)(void *param, int32_t cmd);
typedef status_t (*dmChannelFuncptr)(void *param, int32_t cmd);
typedef status_t (*dmBluetoothFuncptr)(void *param, int32_t cmd);
typedef status_t (*dmAlertInFuncptr)(void *param, int32_t cmd);
typedef status_t (*dmCardRxFuncptr)(void *param, int32_t cmd);*/

/**
 * @brief 用于设备初始化DM模块的LED灯映射表结构
 */
typedef struct dmNotifyParam_t{
    dmDeviceType_e type;
    union{
        dmKeyNotifyInfo_t key;
        dmHandsetHookStatus_e handset;
        dmHeadsetInsertionStatus_e headset;
        dmEthLinkStatus_e ethLink;
        dmEthLinkStatus_e ethLanLink;
        dmWifiLinkStatus_e wifiLink;
        dmBluetoothStatue_e bluetooth;
        dmUsbStatus_e usb;
    }param;
}dmNotifyParam_t;

/**
 * @brief 用于设备初始化DM模块的LED灯映射表结构
 */
typedef struct dmDeviceParam_t{
    dmDeviceType_e type;
    union{
        dmLedCtrlCb led;
        dmHandsetHookStatusGetCb handsetHook;
        dmEthLinkStatusGetCb ethLink;
        dmEthLinkStatusGetCb ethLanLink;
        dmWifiLinkStatusGetCb wifiLink;
        dmHeadsetInsertionStatusGetCb headsetStatus;
        dmDoorLockFuncptr doorLock;
        dmAlertCtlFuncptr alert;
        dmBluetoothConnectStatusGetCb bluetooth;
        dmUsbStatusGetCb usbStatus;
    }cb;
}dmDeviceParam_t;

/**
 * @brief 提供给应用层模拟产生一个按键的接口
 * @param key 按键
 * @param keyStatus 按键的状态
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmKeyGenerateProcess(vCoreKey_e key, vCoreKeyStatus_e keyStatus);

/**
 * @param 模拟按键按下和抬起事件
 * @param key 需要模拟的按键
 * @return OK/ERROR
 */
status_t dmKeyGenerateJob(vCoreKey_e key);

/**
 * @brief 将收到的按键转化为字符
 * @param key 收到的按键
 * @return 返回转化后的字符
 */
char dmKeyToChar(vCoreKey_e key);

/**
 * @brief 将数字字符转为按键
 * @param number 数字字符
 * @return 返回转化后的按键
 */
vCoreKey_e dmCharToKey(char number);

/**
 * @brief 提供给应用层控制LED灯状态的接口（此接口未定）
 * @param devType 设备的名字，可以为空
 * @param ledType 设备事件的参数
 * @param cmd 设备事件的参数
 * @param color 设备事件的参数 
 * @return 成功返回OK，否则返回ERROR 
 */
//status_t dmDeviceDoorLockCtl(dmDeviceType_e devType, int32_t lockNum, int32_t cmd);
//status_t dmDeviceAlertOutputCtl(dmDeviceType_e devType, int32_t portNum, int32_t cmd);

status_t dmLedCtl(dmLedType_e ledType, dmLedCtl_e cmd, dmLedColor_e color, int32_t on, int32_t off);

/**
 * @brief 提供给应用层查询手柄摘挂状态的接口
 * @return 返回手柄的摘挂状态 
 */
dmHandsetHookStatus_e dmHandSetHookStatusGet();

/**
 * @brief 提供给应用层查询耳机插拔状态的接口
 * @return 返回耳机的插拔状态
 */
dmHeadsetInsertionStatus_e dmHeadsetInsertionStatusGet();

/**
 * @brief 蓝牙连接状态的查询接口
 * @param void
 * @return 返回蓝牙连接状态
 */
dmBluetoothStatue_e dmBluetoothConnectStatusGet();

/**
 * @brief 提供给应用层查询网线的连接状态的接口
 * @return 返回网线的连接状态
 */
dmEthLinkStatus_e dmEthLinkStatusGet();

/**
 * @brief 提供给应用层查询网线的连接状态的接口
 * @return 返回无线网络的连接状态
 */
dmWifiLinkStatus_e dmWifiLinkStatusGet();

/**
 * @brief 提供给应用层查询网线的连接状态的接口
 * @return 返回dongle的连接状态
 */
dmWifiPlugAndPullStatus_e dmWifiDongleLinkStatusGet();

/**
 * @brief 提供给应用层查询USB状态的接口
 * @return 返回USB的连接状态
 */
dmUsbStatus_e dmUsbStatusGet();

/**
 * @brief 用于设备通知DM模块设备事件的通用接口
 * @param devName 设备的名字，可以为空
 * @param notify 设备事件的参数
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmCoreNotifyProcess(char *devName, dmNotifyParam_t *notify);

/**
 * @brief 设备通知DM模块按键事件的接口，可以由dmCoreNotifyProcess来代替
 * @param keyCode 按键的扫描码
 * @param keyStatus 按键的按下、抬起状态
 * @return 成功返回OK，否则返回ERROR
 */
status_t dmKeyNotifyProcess(int32_t keyCode, vCoreKeyStatus_e keyStatus);

/**
 * @brief 设备通知DM模块手柄摘挂事件的接口，可以由dmCoreNotifyProcess来代替
 * @param hookStatus 手柄摘挂的状态
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmHandsetHookNotifyProcess(dmHandsetHookStatus_e hookStatus);

/**
 * @brief 设备通知DM模块网线插拔事件的接口，可以由dmCoreNotifyProcess来代替
 * @param ethLink 网线连接的状态
 * @return 成功返回OK，否则返回ERROR
 */
status_t dmEthLinkNotifyProcess(dmEthLinkStatus_e ethLink);

/**
 * @brief 设备通知DM模块无线插拔事件的接口，可以由dmCoreNotifyProcess来代替
 * @param wifiLink dongle插拔的状态
 * @return 成功返回OK，否则返回ERROR
 */
 status_t dmWifiPlugAndPullNotifyProcess(dmWifiPlugAndPullStatus_e dongleStatus);


/**
 * @brief 设备通知DM模块无线是否连接的接口，可以由dmCoreNotifyProcess来代替
 * @param wifiLink 无线连接的状态
 * @return 成功返回OK，否则返回ERROR
 */
status_t dmWifiLinkNotifyProcess(dmWifiLinkStatus_e wifiLink);

/**
 * @brief 设备通知DM模块耳机插拔事件的接口，可以由dmCoreNotifyProcess来代替
 * @param insertionStatus  耳机插拔的状态
 * @return 成功返回OK，否则返回ERROR
 */
status_t dmHeadsetInsertionNotifyProcess(dmHeadsetInsertionStatus_e insertionStatus);

/**
 * @brief 设备通知DM模块蓝牙连接事件的接口，可以由dmCoreNotifyProcess来代替
 * @param insertionStatus  蓝牙连接的状态
 * @return 成功返回OK，否则返回ERROR
 */
status_t dmBluetoothConnectNotifyProcess(dmBluetoothStatue_e insertionStatus);

/**
 * @brief 设备通知DM模块USB状态事件的接口，可以由dmCoreNotifyProcess来代替
 * @param usbStatus  蓝牙连接的状态
 * @return 成功返回OK，否则返回ERROR
 */
status_t dmUsbStatusNotifyProcess(dmUsbStatus_e usbStatus);

/**
 * @brief 初始化DM模块的LED灯映射表
 * @param ledMapInfo LED映射表
 * @param number 需要映射的LED的数量
 * @return 成功返回OK，否则返回ERROR
 */
status_t dmLedMapInit(dmLedMapInfo_t *ledMapInfo, int32_t number);

/**
 * @brief 产品led能力的注册，产品根据自身硬件条件，注册led的能力到dm模块
 * @param ledCapability 特定类型led的能力集
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmLedCapabilityRegister(dmLedCapability_t *ledCapability);

/**
 * @brief 产品取消注册特定类型led的能力
 * @param ledType 取消的led类型
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmLedCapabilityUnregister(dmLedType_e ledType);

/**
 * @brief 获取特定类型led支持的颜色数量
 * @param ledType 要查询的led类型
 * @return led支持的颜色数量
 */
int32_t dmLedSupportedColorNumGet(dmLedType_e ledType);

/**
 * @brief 获取特定类型led支持的指定index的颜色值
 * @param ledType 要查询的led类型
 * @param index 支持的颜色的索引值
 * @return 返回DM定义的颜色值, DM_LED_COLOR_INVALID表示查询失败 
 */
dmLedColor_e dmLedSupportedColorGetByIndex(dmLedType_e ledType, int32_t index);

/**
 * @brief 检查特定led类型是否支持特定颜色
 * @param ledType 要检查的led类型
 * @param ledColor 要检查确认的颜色值
 * @return TRUE/FALSE
 */
bool_t dmLedSupportedColorCheck(dmLedType_e ledType, dmLedColor_e ledColor);

/**
 * @brief 获取特定类型led支持的控制信令数量
 * @param ledType 要查询的led类型
 * @return led支持的控制信令数量
 */
int32_t dmLedSupportedCtlNumGet(dmLedType_e ledType);

/**
 * @brief 获取特定类型led支持的指定index的控制信令
 * @param ledType 要查询的led类型
 * @param index 支持的控制信令的索引值
 * @return 返回DM定义的控制信令, DM_LED_CTL_INVALID表示查询失败 
 */
dmLedCtl_e dmLedSupportedCtlGetByIndex(dmLedType_e ledType, int32_t index);

/**
 * @brief 检查特定类型的led是否支持特定控制信令
 * @param ledType 要检查的led类型
 * @param ledCtl 要检查的控制信令
 * @return TRUE/FALSE
 */
bool_t dmLedSupportedCtlCheck(dmLedType_e ledType, dmLedCtl_e ledCtl);


/**
 * @brief 初始化DM模块的系统按键的映射表
 * @param key 要设置为系统按键的键的列表
 * @param number 要设置为系统按键的按键的数量
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmSysKeyValueInit(vCoreKey_e *key, int32_t number);

/**
 * @brief 初始化DM模块的按键映射表
 * @param keyMapInfo 按键映射表
 * @param number 需要映射的按键的数量
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmKeyMapInit(dmKeyMapInfo_t *keyMapInfo, int32_t number);

/**
* @brief 通过扫描码获取按键值
* @param keyCode 扫描码
* @return 返回扫描码对应的keyValue
*/
vCoreKey_e dmKeyValueGet(int32_t keyCode);

/**
* @brief 按键值是否是系统按键检查
* @param key 按键值
* @return TRUE/FALSE
*/
bool_t dmKeyValueIsSys(vCoreKey_e key);

/**
 * @brief 向DM模块注册设备
 * @param param 设备的参数信息
 * @param devName 设备的名字，可以为空
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmDeviceRegister(const dmDeviceParam_t *param, const char *devName);

/**
 * @brief 取消已经注册到DM模块的设备
 * @param devType 设备的类型
 * @param devName 设备的名字，可以为空
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmDeviceUnRegister(dmDeviceType_e devType, const char *devName);

/**
 * @brief DM模块加载入口
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmModuleInit();

/**
 * @brief DM模块的卸载
 * @return 成功返回OK，否则返回ERROR 
 */
status_t dmModuleUnInit();


/**输入口，输出口，安防 对应用层提供的接口定义**/

/**
 * @brief 输入口，输出口，安防状态变化上报给应用层的event名字定义
 */
#define DM_EVENT_INPUT_STATE   "DM_EVENT_INPUT_STATE"
#define DM_EVENT_OUTPUT_STATE  "DM_EVENT_OUTPUT_STATE"
#define DM_EVENT_TAMPER_STATE  "DM_EVENT_TAMPER_STATE"

/**
 * @brief 输入口的状态定义
 */
typedef enum
{
    DM_INPUT_STATE_UNAVAILABLE = -1, /**< 状态获取失败*/
    DM_INPUT_STATE_LOW = 0,    /**< 低电平*/
    DM_INPUT_STATE_HIGH = 1,   /**< 高电平*/
    
}dmInputStatus_e;

/**
 * @brief 输出口的状态定义
 */
typedef enum
{
    DM_OUTPUT_STATE_UNAVAILABLE = -1,  /**< 状态获取失败*/
    DM_OUTPUT_STATE_LOW = 0,    /**< 低电平*/
    DM_OUTPUT_STATE_HIGH = 1,   /**< 高电平*/
    
}dmOutputStatus_e;

/**
 * @brief 防拆的状态定义
 */
typedef enum
{
    DM_TAMPER_STATE_UNAVAILABLE = -1, /**< 状态获取失败*/
    DM_TAMPER_STATE_OFF = 0,  /**< 防拆口未触发*/
    DM_TAMPER_STATE_ON = 1,   /**< 防拆口触发*/
    
}dmTamperStatus_e;

/**
 * @brief 输入口状态变化上报给应用层的数据定义
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    dmInputStatus_e inputStatus;    /**< 输入口的状态，高低电平*/
}dmInputRaiseInfo_t;

/**
 * @brief 输出口状态变化上报给应用层的数据定义
 */
typedef struct
{
    int32_t index; /**< 输入口编号，从1开始*/
    dmOutputStatus_e outputStatus;    /**< 输出口的状态，高低电平*/
}dmOutputRaiseInfo_t;





/**
 * @brief 防拆状态变化上报给应用层的数据定义
 */
typedef struct
{
    dmTamperStatus_e tamperStatus;    /**< 防拆的状态*/
}dmTamperRaiseInfo_t;

/**
 * @brief 获取输入口的状态
 * @param index 输入口编号，从1开始
 * @return 返回获取到的输入口的状态，获取失败返回-1
 */
dmInputStatus_e dmInputStatusGet(int32_t index);

/**
 * @brief 获取输出口的状态
 * @param index 输出口编号，从1开始
 * @return 返回获取到的输出口的状态，获取失败返回-1
 */
dmOutputStatus_e dmOutputStatusGet(int32_t index);

/**
 * @brief 设置输出口的状态
 * @param index 输出口的编号，从1开始
 * @param status 要设置的输出口的状态
 * @return OK/ERROR
 */
status_t dmOutputStatusSet(int32_t index, dmOutputStatus_e status);

/**
 * @brief 获取防拆口的状态
 * @param void
 * @return 返回获取到的防拆口的状态，获取失败返回-1
 */
dmTamperStatus_e dmTamperStatusGet();

/**
 * @brief 设置防拆口的状态
 * @param 要设置的防拆口的状态
 * @return 返回OK/ERROR
 */
status_t dmTamperStatusSet(dmTamperStatus_e status);


/*cti active Uri 的修改*/

/**
 * @brief activeUri回调函数定义
 * @param queryString activeUri需要解析的字符串
 */
typedef status_t (*ctiActiveUriProcessCb)(char *queryString);

/**
 * @brief active Uri提供事件解析的注册接口，供产品自己解析activeUri事件
 * 例如:http://话机ip/cgi-bin/ConfigManApp.com?egs&output1=xxxx
 * @param cb 回调函数
 * @return OK/ERROR
 */
status_t ctiActiveUriProcessFuncRegister(ctiActiveUriProcessCb cb);

#endif

