/**
 *@file pfmEvent.h
 *@brief pfm给UI提供上报事件的event接口，同时也包括事件的查询接口
 *@author Candy  2015-12-02
 */
 
#ifndef _PFM_EVENT_H_
#define _PFM_EVENT_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "cfmApi.h"
#include "storageReset.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define PFM_EVENT_MODULE_LOGNAME   "pfmEvent"

#ifndef PFM_LINE_MAX
#define PFM_LINE_MAX  201   /* 内部实现线路值从1开始计算而非0, 所以数组定义要多一个, 以避免访问最后一个时越界 */
#endif

/**
 * @brief 上报给UI的事件名称
 */
#define  PFM_EVENT_REPORT_NAME    "PFM_EVENT_REPORT_NAME"
#define  PFM_EVENT_BLF_NAME       "PFM_EVENT_BLF_NAME"
#define  PFM_EVENT_USB_STATUS_NAME "PFM_EVENT_USB_STATUS_NAME"

#define  PFM_MODULE_NAME_LEN_MAX     64       /*配置模块名的长度*/
#define  PFM_NAME_LEN_MAX       E164_LEN_MAX  /*名字的最大长度*/
#define  PFM_NUMBER_LEN_MAX     E164_LEN_MAX  /*号码的最大长度*/
#define  PFM_CONFIG_INVALID          -1    /*获取配置值出错*/
#define  PFM_IP_LEN_MAX             64

/**
 * @brief 通知平台的信息类型
 * UI 查看了未接来电，短信息等时通知平台
 */
typedef enum
{
    PFM_UPDATE_SMS = 0,   /*UI 查看了未读短信息*/
    PFM_UPDATE_CALL = 1,  /*UI 查看了未接来电*/
    
}pfmInfoUpdateType_e;

/**
 * @brief 短消息的发送状态
 */
typedef enum
{
    PFM_MESSAGE_INVALID      = -1,
    PFM_MESSAGE_SEND_SUCESS  = 0,
    PFM_MESSAGE_SEND_FAILED  = 1,
    PFM_MESSAGE_SENDING      = 2,
    
}pfmSmsSendType_e;

typedef enum
{
    PFM_RING_RESULT_SUCCESS = 0,
    PFM_RING_RESULT_FAILED,
}pfmRingResult_e;


/**
 * @brief pfm监听的event类型
 */
typedef enum
{
    PFM_LINE_REG_STATE,       /*线路注册状态发生变化*/
    PFM_NEW_UNREAD_MESSAGE,   /*未读短消息*/
    PFM_NEW_UNREAD_MWI,       /*未读语音留言*/
    PFM_NEW_UNREAD_CALL,      /*未接来电*/
    PFM_MUTE_CONFIG_CHANGED,  /*静音mute*/
    PFM_PHONE_LOCK_CHANGED,   /*话机上锁或者解锁*/
    PFM_DND_MODE_CHANGED,     /*DND模式变化*/
    PFM_LINE_DND_CHANGED,     /*LineDND变化*/
    PFM_SPACE_DND_CHANGED,    /*space DND变化*/
    PFM_FWD_CONFIG_CHANGED,   /*开启前传*/
    PFM_ALWAYS_FWD_CHANGED,   /*无条件前传*/
    PFM_BUSY_FWD_CHANGED,     /*遇忙前传配置变化*/
    PFM_NOANSWER_FWD_CHANGED, /*无应答前传*/
    PFM_AUTO_ANSWER_CHANGED,  /*开启自动应答*/
    PFM_IP_CONFLICT,          /*ip冲突*/
    PFM_MSG_SEND_RESULT,      /*短消息的发送结果*/
    PFM_BACKLIGHT_CHANGED,    /*节能灯(背光灯)的配置发生变化，两个配置，只是上报事件，UI自己读配置*/
    PFM_NET_CONNECTED,        /*网络连接*/
    PFM_NET_DISCONNECTED,     /*网络断开*/
    PFM_NET_IP_CHANGED,       /*IP变化*/
    PFM_IP_OBTAIN_SUCCESS,    /*获取IP成功*/
    PFM_IP_OBTAIN_FAILED,     /*获取IP失败*/
    //PFM_EVENT_ETH_UP,         /*网线插入*/
    //PFM_EVENT_ETH_DOWN,       /*网线拔出*/
    PFM_SYS_REBOOT,           /*系统准备重启*/
    PFM_SYS_STARTED,          /*系统启动完成*/
    PFM_STUN_NAT_CHANGED,     /*协议(SIP)Stun探测到nat状态发生了变化*/
    PFM_AGENT_STATE_CHANGED,  /*agent state变化，0:logoff 1:trying 2:logon*/
    PFM_WALLPAPER_CHANGED,    /*WALLPAPER目录发生变化*/
    PFM_CLICK_TO_TALK_EVENT,  /*click to talk 事件*/
    PFM_AUTOHEADSET_CONFIG_CHANGED,  /*自动耳机接听配置变化*/
    PFM_MAC_CHECK_RESULT,      /* Mac校验结果事件，默认认为mac是合法的 */
    PFM_PHONE_LOCKDOWN,       /* digium 定制，需要锁话机*/
    PFM_MAC_SET_RESULT,       /*获取到新mac地址*/
    PFM_AGENT_SYNC_CHANGED,   /*agent state 与 服务器同步*/
    PFM_DSSICON_CHANGED,      /*DSSICON目录发生变化*/
    PFM_NOTIFY_PUSH_XML,      /* SIP Notify收到的push xml */
    PFM_SSL_CONFIG_CHANGED,   /* SSL关于认证配置项发生了改变(是否认证服务器以及是否检查commonname) */
    PFM_CALL_FORWARDED,       /* 通话被前转给了第三方 */
    PFM_USB_STATUS,           /* USB状态 */
    PFM_NET_STORM,            /* 网络风暴 */
    PFM_AUTOREDIAL_REQUEST,   /* autoredial 弹框倒计时重播 */
    PFM_CALL_COMPLETION_FAILED,  /* callcompletion 监听失败 */      
    PFM_CALL_COMPLETION_IDLE,   /* callcompletion 对方话机是idle状态 */
    PFM_RING_RESULT,        /* 铃声播放结束，结果通知 */
    PFM_RESET_PHONE,
    PFM_INSUFFICIENT_ROM,
    PFM_REMOTE_CONTROL,     /* 远程联动功能状态通知 */
    PFM_DISPLAY_CALL_DURATION_CHANGED,
    PFM_SCREENSAVER_CHANGED,      /*屏保目录发生变化*/
    PFM_SIP_HS_CALL_NUM_CHANGED,    /**< @brief sip热点通话数量改变 */
}pfmEventType_e;


typedef enum
{
    PFM_EVENT_MAC_VALID = 0,    /* MAC地址合法 */
    PFM_EVENT_MAC_INVALID,      /* 非法MAC地址 */
    PFM_EVENT_MAC_DEFAULT,      /* 默认MAC */
}pfmEventMacCheckResult_e;

typedef enum
{
    PFM_EVENT_USB_OVERLOAD = 0,
    PFM_EVENT_USB_NOT_OVERLOAD,
    PFM_EVENT_USB_CONNECTED,
    PFM_EVENT_USB_DISCONNECTED,

    PFM_EVENT_USB_STATUS_MAX,
}pfmEventUsbStatus_e;

/**
 * @brief 线路注册状态
 */
typedef enum
{
    PFM_LINE_REG_FAILED     = -1,  /*注册失败*/
    PFM_LINE_REG_UNREGISTER = 0,   /*未注册*/
    PFM_LINE_REG_SUCESS     = 1,   /*注册成功*/
    PFM_LINE_REG_ONGOING    = 2,   /*正在注册*/
    
}pfmLineState_e;

/**
 * @brief 线路注册子状态
 */
typedef enum   
{
    PFM_LINE_REG_UNAPPLIED     = 0,  /*未注册*/
    PFM_LINE_REG_REGISTERED    = 200,  /*注册成功*/
    PFM_LINE_REG_TRYING        = 100,  /*正在注册*/
    PFM_LINE_REG_BADSERVER     = -1,  /*下面均为失败原因，可添加*/
    PFM_LINE_REG_TIMEOUT       = -60,
    PFM_LINE_REG_SYSTEM_ERROR  = -5,
    PFM_LINE_REG_403           = 403,
    PFM_LINE_REG_WAIT_STUN     = 1,
    PFM_LINE_REG_STARTING      = 2,
    PFM_LINE_REG_PORT_BIND_ERR = -101,
    PFM_LINE_REG_NET_NOT_AVAILABLE = -102,
    
}pfmLineSubState_e;

typedef enum pfmNetType_e{
    PFM_NET_TYPE_NONE = -1,
    PFM_NET_TYPE_ETHERNET,
    PFM_NET_TYPE_WIFI,
    PFM_NET_TYPE_MOBILE,
    PFM_NET_TYPE_MAX,    // = NM_NET_TYPE_MOBILE,
}pfmNetType_e;

typedef enum pfmNetMode_e{
    PFM_NET_MODE_IPV4 = 0,
    PFM_NET_MODE_IPV6,
}pfmNetMode_e;

/**
 * @brief 键盘锁的类型
 */
typedef enum
{
    PFM_KEY_LOCK_NONE,    
    PFM_KEY_LOCK_ALL,   
    PFM_KEY_LOCK_MENU,        
    PFM_KEY_LOCK_DSSKEY,
}pfmKeyLockType_e;

/**
 * @brief 线路注册相关
 */
typedef struct
{
    int32_t line;
    pfmLineState_e state;
    pfmLineSubState_e subState;
    bool_t allLineError;
    pfmLineState_e preState;
}pfmLineRegState_t;

/**
 * @brief 未接来电、短消息、Mwi相关
 */
typedef struct
{
    int32_t nums;  /*未读数目*/
    
}pfmUnReadNotify_t;

typedef struct
{
    char ip[IP_ADDRESS_LEN_MAX];
    pfmNetType_e netType;
    pfmNetMode_e netMode;
    bool_t  isEnable;
}pfmNetChanged_t;

typedef struct
{
    bool_t natStatus;
}pfmStunChanged_t;

typedef struct
{
    char* fileName;
    bool_t isExisted;
}pfmStorageChanged_t;

/**
 * @brief 配置改变，如DND, 前传, 自动应答, Mute
 */
typedef struct
{
    bool_t state;  /*1 开启  0 关闭*/
    int32_t line;  /*线路*/
    
}pfmConfChange_t;

/**
 * @brief agent变化的处理
 */
typedef struct
{
    int32_t state;  /*0:logoff 1:trying 2:logon*/
    int32_t line;  /*线路*/
    
}pfmStateChange_t;

/**
 * @brief agent变化的处理
 */
typedef struct
{
    int32_t line;  /*线路*/
    int32_t featureState;  /*0:on 1:off 2:unAvailable 3:available 4: wrap up*/
    char reason[E164_LEN_MAX];
    
}pfmAgentFeatureChange_t;

/**
 * @brief 短消息的发送结果
 */
typedef struct
{
    int32_t smsId;
    pfmSmsSendType_e result; 

}pfmSmsSendReport_t;


typedef struct
{
    pfmKeyLockType_e status;
    
}pfmPhoneLockState_t;

typedef struct
{
    int32_t line;
    char number[PFM_NUMBER_LEN_MAX];
    
}pfmClickToTalk_t;

/**
 * @brief pfm上报UI协议线路收到Notify的push xml，交给UI进行解析处理
 */
typedef struct
{
    int32_t line;                   /* external Line */
    char number[PFM_NUMBER_LEN_MAX];/* Remote Number */
    char *content;                  /* xml content */
}pfmNotifyPushXml_t;

typedef struct
{
    int32_t verifyServer;   /* SSL是否启用服务器身份认证 */
    int32_t checkCommonName;/* SSL身份认证时是否检查commonName */
}pfmSSLConfig_t;

typedef struct
{
    int32_t times;      /* 重播总次数 */
    int32_t interval;   /* 倒计时时间，单位:秒 */
    char dialedNumber[PFM_NUMBER_LEN_MAX];  /* 电话号码 */
    int32_t currenttimes;   /* 当前次数 */
}pfmAutoRedial_t;

typedef struct
{
    char dialedNumber[PFM_NUMBER_LEN_MAX];  /* 电话号码 */
    int32_t line;                           /* 线路 */
    cfmCallMediaType_e mediaType;           /* 呼叫媒体类型 */
}pfmCallCompletion_t;

typedef struct
{
    char *ringPath;     /* 播放铃声的名称，非内置铃声则是播放铃声的完整路径 */
    pfmRingResult_e result; /* 铃声播放结束，播放的结果 */
    int32_t streamId;     /*播放铃声流id*/
}pfmRingResultInfo_t;

typedef struct
{
    bool_t changed; /* 联动状态是否发生了改变; 例如:启动时的状态上报，是根据启动前保存的联动状态，并非联动状态改变引起的事件 */
    bool_t on;      /* 联动当前状态; FALSE:关闭; TRUE:开启 */
}pfmRemoteControl_t;

typedef struct
{
    bool_t value; 
}pfmDisplayCallDuration_t;

/**
 * @brief pfm上报给UI的event事件结构体
 * 对于配置变了，只上报是什么配置变了，具体的配置值需要UI自己取
 */
typedef struct
{
    pfmEventType_e type;

    union
    {
        pfmLineRegState_t lineReg;
        pfmUnReadNotify_t call;
        pfmUnReadNotify_t sms;
        pfmUnReadNotify_t mwi;
        pfmConfChange_t phoneDnd;
        pfmConfChange_t mute;
        pfmConfChange_t enableFwd;
        pfmConfChange_t autoAnswer;
        pfmStateChange_t agentState;
        pfmSmsSendReport_t smsSend;
        pfmNetChanged_t netChanged;
        pfmStunChanged_t stunChanged;
        pfmStorageChanged_t storageChanged;
        pfmPhoneLockState_t phoneLock;
        pfmClickToTalk_t clickToTalk;
        pfmConfChange_t autoHeadset;
        pfmAutoRedial_t autoRedialInfo;
        pfmCallCompletion_t callCompletion;
        pfmEventMacCheckResult_e macCheckResult;
        int32_t lockDown;
        char macSet[8];   /*保存新获取的mac地址*/
        pfmAgentFeatureChange_t agentFeature;
        pfmNotifyPushXml_t notifyPushXml;
        pfmSSLConfig_t sslConfig;
        char forwardTo[PFM_NUMBER_LEN_MAX];     /* 通话前转的目的方号码 */
        pfmEventUsbStatus_e usbStatus;
        int32_t netStormLv;
        pfmRingResultInfo_t ringResult;
        storageResetType_e resetType;
        pfmRemoteControl_t remoteControl;
        pfmDisplayCallDuration_t displayCallDuration;
        uint16_t sipHsActiveCallNum;    /* sip热点当前存在的通话数量 */
    }u;
    
}pfmEventChanged_t;

/**
 * @brief blf 状态上报给ca或者UI, 有订阅
 */
typedef struct
{
    int32_t line;
    char number[PFM_NUMBER_LEN_MAX];
    int32_t state;
    
}pfmEventBlf_t;

/**
 * @brief 发起blf订阅
 */
status_t pfmEventRequestBlf(int32_t line, char *number);

/**
 * @brief 取消blf订阅
 */
void pfmEventRequestBlfCancel(int32_t line, char *number);

/**
 * @brief 获取线路对应的注册状态
 * @param line 外线
 * @param state 获取到的注册状态
 * @param subState 注册的子状态，如果注册失败，失败原因
 * @return OK/ERROR
 */
status_t pfmGetLineRegisterState(int32_t line, int32_t *state, int32_t *subState);

/**
 * @brief UI 查看了未接来电，短信息等时通知平台
 * @param type 通知的类型，目前只有未接来电和未读短信息
 * @return void 
 */
void pfmEventUpdateMessage(pfmInfoUpdateType_e type);

/**
 * @brief 获取mute的状态，这个配置待定，还等再协商
 * @param void
 * @return mute 的状态
 */
bool_t pfmGetPhoneMuteState();

/**
 * @brief 当前是否是DND
 * @param void
 * @param 是DND返回TRUE，否则返回FALSE
 */
bool_t pfmEventDndStateCheck();

/**
 * @brief 检查前传配置是否开启，针对所有线路
 * @param void
 * @return 开启返回TURE，否则返回FALSE
 */
bool_t pfmEventForwardStateCheck();

/**
 * @brief 获取是否开启了来电前传，针对某一天线路查询
 * @param line 线路
 * @return 开启来电前传返回TRUE，否则返回FALSE
 */
bool_t pfmGetForwardState(int32_t line);

/**
 * @brief 获取是否开启了自动应答
 * @param line 线路
 * @return 开启返回TRUE，否则返回FALSE
 */
bool_t pfmGetAutoAnswerState(int32_t line);

/**
 * @brief 检查自动应答配置是否开启，针对所有线路
 * @param void
 * @return 开启返回TRUE，否则返回FALSE
 */
bool_t pfmEventAutoAnswerStateCheck();

/**
 * @brief 获取网络通断状态
 * @return FALSE 网口未插入
 */
bool_t pfmEventNetConnectedState();

/**
 * @brief 获取IP地址冲突的信息
 * @return TRUE 有冲突，FALSE 没有冲突
 */
bool_t pfmEventGetIpConfictState();

/**
 * @brief 获取STUN探测到的NAT状态
 * @return TRUE:探测到处于nat下面; FALSE:不在nat下面，直接连接internet
 */
bool_t pfmEventStunNatStatusGet();

/**
 * @brief 该函数是为了防止Mac地址校验信息上报时UI还没成功启动添加的。
 *        UI 启动之后调用一次
 * @return   0: Valid 1: Invalid Mac 2: Default Mac
 */
pfmEventMacCheckResult_e pfmEventGetMacCheckResult();

/**
 * @brief 获取锁话机的状态; 话机一旦锁住，UI, sip, 按键等都需要锁住
 * @param void
 * @return 返回是否需要锁话机
 */
int32_t pfmEventPhoneLockDownStateGet();

/**
 * @brief 线路启动/关闭联动功能的通知接口
 * @param on 联动开启/关闭
 * @param changed 联动状态是否发生了改变；存在启动时根据配置初始化联动状态情况，联动状态并没有改变
 * @return 无
 */
void pfmEventRemoteControlInform(bool_t on, bool_t changed);

/**
 * @brief 获取线路联动功能的状态
 * @return TRUE/FALSE
 */
bool_t pfmEventRemoteControlStateGet();
    
/**
 * @brief 获取系统存在的通话数量
 * @return 存在的通话数量
 */
int32_t pfmSysCallNumGet();

#ifdef  __cplusplus
}
#endif

#endif
