#ifndef _CFM_API_H
#define _CFM_API_H
/**
 * @file  cfmApi.h
 * @brief CFM模块对外的api接口和回调注册模块头文件，以及模块内用的常量，字符串，宏等值定义
 *
 *
 * @author Tony 创建于 2015年6月30日13:21:44
*
*/

#include "mmDefs.h"
#include "coreKeyDefs.h"
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#include "ulist.h"
#include "osaSem.h"
#include "osaWd.h"
#include "osaMsg.h"

#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
* @breif cfm 模块名称，用于log，或者向其它模块注册是携带的标识符
*/
#define CFM_MODULE_NAME  "cfm"

/**********cfm 模块定义的数组长度常量，可以和其它模块统一***************/
#define PHONE_NUMBER_MAX_LENGTH   E164_LEN_MAX  /*最大的号码长度*/
#define PHONE_NAME_MAX_LENGTH     64  /*最大的名字长度*/

#define UI_MODULE_NAME_MAX_LEN  40  /*UI注册到CFM中时设置的名字的最大长度*/

#define CFM_MSG_MAX_NUM   50        /*cfm消息队列的个数*/

#define IPV4_MAX_LEN  16            /*IP地址的最大长度*/

#define CALL_GENERIC_PARAM_LEN  CALL_GENERIC_PARAM_LEN_MAX

#define CFM_MEDIA_CODEC_SETS_LEN    128
 

#define CFM_NONE_STRING_LABEL "none"
#define CFM_AUTO_LINE_INDEX  -1
#define CFM_INVALID_LINE_INDEX  -2 /* 改为-2，-1为auto线路 */


/**
* @brief platform ui注册进来模块名称
*/
#define CFM_REGISTER_PLATFORM_UI_NAME "platform-ui"

/**
* @brief local ui注册进来模块名称
*/
#define CFM_REGISTER_LOCAL_UI_NAME "main-ui"
/**
* @brief ca注册进来的模块名称
*/
#define CFM_REGISTER_CA_NAME "ca"
/**
* @brief cti注册进来的模块名称
*/
#define CFM_REGISTER_CTI_NAME "cti"
/**
* @brief dss注册进来的模块名称
*/
#define CFM_REGISTER_DSS_NAME "dss"


#define CFM_REGISTER_WIRELESS_NAME "wp"

/**
* @brief CFM对外广播CA被paused的事件名称
*/
#define CFM_BROADCAST_EVENT_CA_PAUSED "CFM_BROADCAST_EVENT_CA_PAUSED"
/**
* @brief CFM对外广播CA被resumed的事件名称
*/
#define CFM_BROADCAST_EVENT_CA_RESUMED "CFM_BROADCAST_EVENT_CA_RESUMED"
/**
* @brief CFM对外广播ui启动了键盘锁事件名称
*/
#define CFM_BROADCAST_EVENT_KEYPAD_LOCKED "CFM_BROADCAST_EVENT_KEYPAD_LOCKED" 
/**
* @brief CFM对外广播ui关闭了键盘锁事件名称
*/
#define CFM_BROADCAST_EVENT_KEYPAD_UNLOCKED "CFM_BROADCAST_EVENT_KEYPAD_UNLOCKED"
/**
* @brief CFM对外广播phonestate changed的事件名称
*/
#define CFM_BROADCAST_EVENT_PHONESTATE_CHANGED "CFM_BROADCAST_EVENT_PHONESTATE_CHANGED"
/**
* @brief CFM对外广播phone mute的事件名称
*/
#define CFM_BROADCAST_EVENT_PHONE_MUTE_STATE_CHANGED "CFM_BROADCAST_EVENT_PHONE_MUTE_STATE_CHANGED"
/**
* @brief CFM对外广播phone recording的事件名称
*/
#define CFM_BROADCAST_EVENT_RECORD_STATE_CHANGED "CFM_BROADCAST_EVENT_RECORD_STATE_CHANGED"
/**
* @brief CFM对外广播missed call的事件名称
*/
#define CFM_BROADCAST_EVENT_NEW_MISSED_CALL "CFM_BROADCAST_EVENT_NEW_MISSED_CALL"
/**
* @brief CFM对外广播AUDIO DEV CHANGED的事件名称
*/
#define CFM_BROADCAST_EVENT_AUDIO_DEV_CHANGED "CFM_BROADCAST_EVENT_AUDIO_DEV_CHANGED"
/**
* @brief CFM对外广播VIDEO DEV CHANGED的事件名称
*/
#define CFM_BROADCAST_EVENT_VIDEO_DEV_CHANGED "CFM_BROADCAST_EVENT_VIDEO_DEV_CHANGED"
/**
* @brief CFM对外广播HOOK STATE CHANGED的事件名称
*/
#define CFM_KEY_HOOK_STATE_CHANGED "CFM_KEY_HOOK_STATE_CHANGED"

/**
* @brief CFM对外广播RTP lost的事件名称
*/
#define CFM_STREAM_RTP_LOST_EVENT "CFM_STREAM_RTP_LOST_EVENT"


#define CFM_GROUP_CALL_ID  "cfm-group-call-id"


/**
* @brief 话机从无通话->有通话, 以及从有通话->无通话状态切换事件通知; 事件的参数为int(0:话机进入无通话状态; 1:话机进入有通话状态)
*/
#define CFM_EVENT_PHONE_CALL_EXIST_CHANGED    "CFM_EVENT_PHONE_CALL_EXIST_CHANGED"

/**
* @brief 特殊类型(sos、监控等)通话状态改变事件
*/
#define CFM_EVENT_SPECIAL_FEATURE_CALL_CHANGED    "CFM_EVENT_SPECIAL_FEATURE_CALL_CHANGED"

/*自动重拨的枚举值*/
typedef enum
{
    AUTOREDIAL_NONE,    /* 没有重播 */
    AUTOREDIAL_PERMIT,  /* 允许重播 */
    AUTOREDIAL_ONGOING, /* 处于重播状态 */
    AUTOREDIAL_ENDING,  /* 重播结束 */
}cfmAutoRedial_e;


/*
* @brief 呼叫方向枚举值
*/
typedef enum
{
    CALL_DIR_OUTGOING = 0,
    CALL_DIR_INCOMING,
    CALL_DIR_MISSED,
    CALL_DIR_FORWARD,
    CALL_DIR_DISCARD,    //不是有效的call，不需要保存呼叫记录
}cfmCallDirection_e;

/*
* @brief 呼叫媒体类型
*/
typedef enum
{
    CALL_MEDIA_TYPE_NONE = -1,
    CALL_MEDIA_TYPE_DEFAULT = 0,    /*根据配置去取值*/
    CALL_MEDIA_TYPE_AUDIO,
    CALL_MEDIA_TYPE_VIDEO,

}cfmCallMediaType_e;

/*
* @brief 手柄的摘挂状态
*/
typedef enum
{
    HOOK_STATE_ON,
    HOOK_STATE_OFF,
}cfmHookState_e;

/*
* @brief 耳机插播状态
*/
typedef enum
{
    HEADSET_PLUG_IN,
    HEADSET_PLUG_OUT,
}cfmHeadsetPluginState_e;

/*
* @brief 蓝牙耳机连接状态
*/
typedef enum
{
    CFM_BLUETOOTH_ON,
    CFM_BLUETOOTH_OFF,
    
}cfmBluetoothState_e;

/*
* @brief phonestate状态值
*/
typedef enum
{
    PHONE_STATE_IDLE,
    PHONE_STATE_RINGING,
    PHONE_STATE_TALKING,
}cfmPhoneState_e;

/*
* @brief phonestate变化原因枚举值
* 暂时未用，考虑删除
*/
typedef enum
{
    PHONE_STATE_CHANGED_BY_INCOMINING_CALL,
    PHONE_STATE_CHANGED_BY_CALL_END,
    PHONE_STATE_CHANGED_BY_START_CALL,
}cfmPhoneStateChangedReason_e;

/*
* @brief 视频状态枚举值
*/
typedef enum 
{
    VIDEO_IDLE = 0,
    VIDEO_INVITING, 
    VIDEO_INVITED,
    VIDEO_TALKING,
    VIDEO_INVITED_FAIL,
}cfmVideoState_e;

/*
* @brief call的状态值
*/
typedef enum
{
    CALL_STATE_IDLE            = 0, 
    CALL_STATE_INCOMING,
    CALL_STATE_PREDIAL,
    CALL_STATE_DIALING,
    CALL_STATE_TRYING, 
    CALL_STATE_ALERTING, 
    CALL_STATE_RECEIVED,
    CALL_STATE_RING, 
    CALL_STATE_TALKING,
    CALL_STATE_HOLDING,
    CALL_STATE_HELD,
    CALL_STATE_TRANSFERRING,
    CALL_STATE_ENDING,
}cfmCallState_e;

/*
* @brief dialing时的子状态，
* cfm只保存这些状态值，但是不处理。ca/ui会用到。
*/
typedef enum
{
    INVALID_DIAL = -1,
    NEW_DIAL = 0, 
    PRE_DIAL,
    FWD_DIALING,
    XFER_DIALING,
    CONF_DIALING,
    XFER_SELECTION,
    CONF_SELECTION,
}cfmDialingSubState_e;

/*
* @brief conf的状态值
*/
typedef enum
{
    CONF_STATE_IDLE = 0, 
    CONF_STATE_RUNNING,
    CONF_STATE_EXITED,
}cfmConfState_e;


/*
* @brief 呼叫的业务类型
*/
typedef enum
{   
    CALL_FEATURE_TYPE_NONE = -1,
    CALL_FEATURE_TYPE_NORMAL          = 0,
    CALL_FEATURE_TYPE_INTERCOM ,
    CALL_FEATURE_TYPE_JOIN_CALL,
    CALL_FEATURE_TYPE_PICK_UP,
    CALL_FEATURE_TYPE_AUTOANSWER,
    CALL_FEATURE_TYPE_TALK,
    CALL_FEATURE_TYPE_GROUPPAGING,
    CALL_FEATURE_TYPE_EASY_CONFCALL,
    CALL_FEATURE_TYPE_PARK,
    CALL_FEATURE_TYPE_RETRIEVE,
    CALL_FEATURE_TYPE_HIDDEN,   /* 用户不可见的通话；例如:监听、视频查看等; 此类通话不需要用户操作，也不受用户操作影响 */
    CALL_FEATURE_TYPE_SOS, /**<报警，用户不可见*/
    CALL_FEATURE_TYPE_MONITOR, /**<监控，用户不可见*/
}cfmCallFeatureType_e;

/*
* @brief audio dev模式值
*/
typedef enum
{
    AUDIO_DEV_NONE = 0,
    AUDIO_DEV_HANDFREE, 
    AUDIO_DEV_HEADSET,
    AUDIO_DEV_HANDSET,
    AUDIO_DEV_BLUETOOTH,
    AUDIO_DEV_IVR,
    AUDIO_DEV_MAX,
}cfmAudioDev_e;

/**
 * @brief group listening的状态值
 */
typedef enum
{
    GROUP_LISTENING_OFF = 0,
    GROUP_LISTENING_ON = 1,
    
}cfmGroupListeningState_e;

/*
* @brief video dev模式值
*/
typedef enum
{   
    VIDEO_DEV_NONE = 0,
    VIDEO_DEV_FRONT_CAMERA = 10,
    VIDEO_DEV_BACK_CAMERA,
    VIDEO_DEV_USB_CAMERA,
    VIDEO_DEV_IP_CAMERA,
    VIDEO_DEV_MAX,
}cfmVideoDev_e;

/*
* @brief DND模式值
*/
typedef enum
{   
    DND_OFF = 0,
    DND_PHONE,
    DND_LINE,
}cfmDNDMODE_e;

typedef enum
{
    DIAL_PLAN_CHECK_BASIC = 0,
    DIAL_PLAN_CHECK_DIGIT_MAP,
    DIAL_PLAN_CHECK_CUSTOM,
    DIAL_PLAN_CHECK_BAN_OUTGOING,
    DIAL_PLAN_CHECK_ALL,
}cfmDialPlanCheckType_e;

/*
* @brief cfm对外支持的播放tone的类型值 
*/
typedef enum
{
    TONE_NONE = 0,
    TONE_DTMF,
    TONE_DTMF1 = 0x31,      /* '1' */
    TONE_DTMF2 = 0x32,      /* '2' */
    TONE_DTMF3 = 0x33,      /* '3' */
    TONE_DTMF4 = 0x34,      /* '4' */
    TONE_DTMF5 = 0x35,      /* '5' */
    TONE_DTMF6 = 0x36,      /* '6' */
    TONE_DTMF7 = 0x37,      /* '7' */
    TONE_DTMF8 = 0x38,      /* '8' */
    TONE_DTMF9 = 0x39,      /* '9' */
    TONE_DTMF0 = 0x30,      /* '0' */
    TONE_DTMF_STAR = 0x2A,  /* '*' */
    TONE_DTMFF_POUND = 0x23,/* '#' */
    TONE_DTMFA = 0x41,
    TONE_DTMFB,
    TONE_DTMFC,
    TONE_DTMFD,        
    TONE_DIALING,
    TONE_ALERTING,
    TONE_CALLWAITING,
    TONE_HOLDING,
    TONE_HELD,
    TONE_BUSY,
    TONE_INTERCOM,
    TONE_PROMPT,
    TONE_CONGESTION,
    TONE_ERROR_KEY,
    TONE_INFORMATION,
    TONE_DIALRECALL,
    TONE_MSGW,   
    TONE_HOWLER,
    TONE_NUMUNOBTAIN,
    TONE_WARN,
    TONE_RECORD,
    TONE_MWIDIAL,
    TONE_RING,  /*不实现，由ui播放。*/
}cfmToneType_e;

/*
* @brief cfm对ui上报notify的类型
*/
typedef enum
{
    CALL_NOTIFY_NONE = 0,
    CALL_BAN_OUTGOING,     /*禁止呼出已开启*/
    CALL_XFER_DISABLED,    /*转移功能未开启*/
    CALL_CONF_DISABLED,    /*三方功能未开启*/
    CALL_SEMI_XFER_DISABLED, /*半出席转*/
    CALL_XFER_FAILED,     /*转移失败*/
    CALL_XFER_SUCCESS,    /*转移成功*/
    CALL_PARK_FAILED,     /*通话park失败*/
    CALL_PARK_SUCESS,     /*通话park成功*/   
    CALL_FORWARDED,       /*去电被别人前转*/
    CALL_RETRIEVE,        /*通话取回失败*/
    CALL_CONF_FAILED,     /*会议失败*/
    CALL_CONF_FULL,       /* 会议已满，成员数量已达最大值，无法添加新的成员 */
    CALL_UPDATE_FAILED,   /*通话更新失败*/
    CALL_ALERTING_WAIT,   /*正在呼叫，请等待*/
    CALL_FORWARDING,      /*来电被前转*/
    LINE_UNAVAILABLE,     /*线路不可用*/
    
    INFORM_INVALID_CHAN,        /*不合法的通话chan*/
    INFORM_OP_CANNOT_PROCESS,   /*不合法的操作*/
    INFORM_INTERNAL_ERROR,      /*内部错误*/

    INFORM_ERROR_NONE,          /*未知错误*/   
    INFORM_UP_TO_MAX_CALL,      /*达到最大通话数目*/
    INFORM_NO_ENOUGHT_MEMORY,   /*内存不足*/
    INFORM_INVALID_NUMINFO,     /*输入号码有误*/
    INFORM_HEADSET_NOT_PLUGIN,  /*耳机未插入*/
    CALL_BAN_P2P,               /*禁止点对点呼叫*/
    CALL_REMOTE_END,            /*远端挂断通话*/
    CALL_MEDIA_NEGOTIATE_FAILED,/* 媒体协商失败 */
    SCA_RESOURCE_UNAVAILABLE,   /*获取SCA资源失败*/
    CALL_END_WITH_404,          /*呼叫号码不存在*/
    NET_UNAVALIABLE,            /*网络不通*/

    CALL_VIDEO_DECODER_ERROR,   /*视频解码失败*/
    CALL_VIDEO_ENCODER_ERROR,   /*视频编码失败*/
    CALL_REMOTE_REJECT_VIDEO,   /* 远端拒绝视频邀请 */
    CALL_VIDEO_INVITE_FAILED,   /* 视频邀请失败 */
    CALL_VIDEO_IPCAMERA_UNAVAILABLE,    /* IP Camera不可用 */
    CALL_VIDEO_USBCAMERA_UNAVAILABLE,   /* USB Camera不可用 */
    
    BLOCK_XML_WHEN_CALL,        /*通话中禁止XML推送*/
    DOWNLOAD_FAILED,            /*xmlBrowser下载失败*/

    CALL_ACTION_PLAN_RTSP_FAILED, /* 通话时关联action plan rtsp，但是执行action时失败了 */
    NO_LINE_AVAILABLE,  /* 没有可用线路 */
}cfmNotifyType_e;

typedef enum
{
    CHECK_OK = 0,
    NULL_CALLING,  /*空主叫*/
    NOT_ACCEPT,    
    NO_DISTURB,    /*dnd*/
    BLACK_LIST,    /*黑名单号码*/
    ALWAYS_FORWARD,/*无条件前转*/
    BUSY_FORWARD,  /*遇忙前转*/
    PORT_BUSY,     /*busy here*/
    AUTO_ANSWER,   /*自动接听*/
    
}cfmInCallCheckResult_e;

/*
* @brief cfm支持的错误类型
* ui调用cfm接口操作时，如果cfm返回error，ui可以查找errorNum了解错误原因。
*
* 2015年12月2日16:30:37
* 需要根据实际来扩展，跟cm，mm，统一。目前定义的可能不合适。
*/
typedef enum
{
    ERROR_NONE = 0,   /*没有错误*/
    ERROR_UP_TO_MAX_CALL,
    ERROR_INVALID_LINE,
    ERROR_BAN_OUTGOING,
    ERROR_NO_ENOUGHT_MEMORY,
    ERROR_INTERNAL_ERROR,
    ERROR_INVALID_CHAN,
    ERROR_INVALID_NUMINFO,
    ERROR_REQUEST_NOT_ACCEPTABLE
}cfmErrorType_e;

/*
* @brief cfm通话录音支持的操作
*/
typedef enum
{
    RECORD_ACTION_NONE = 0,
    RECORD_ACTION_STOP,
    RECORD_ACTION_START,
    RECORD_ACTION_PAUSE,
    RECORD_ACTION_RESUME,
}cfmRecordAction_e;

/*
* @brief cfm通话录音的状态
*/
typedef enum
{
    RECORD_STATE_ERROR = -1,
    RECORD_STATE_IDLE = 0,
    RECORD_STATE_RECORDING,
    RECORD_STATE_PAUSED,
}cfmRecordState_e;

/**
 * @brief 来去电查询联系人的来源
 * 这里的宏定义是有优先级顺序的，添加时需慎重
 */
typedef enum
{
    SOURCE_NUMBER = 0,
    SOURCE_CALLLOG,
    SOURCE_SIP,
    SOURCE_LOCAL,
    SOURCE_LDAP, /*ldap*/
    SOURCE_XML,  /*xml contact*/
    SOURCE_BW,   /*broadsoft contact*/
    SOURCE_BLUETOOTH,   /*bluetooth*/
    
}cfmContactSource_e;

/**
 * @brief 来电时，采用18x/2xx模式实现视频预览状态
 */
typedef enum
{
    CFM_PREVIEW_IDLE = 0,
    CFM_PREVIEW_TRYING,         /* 收到来电回复的响应中包含sdp，要求建立前向媒体流通话 */
    CFM_PREVIEW_ESTABLISHED,    /* 对于2xx方式，收到invite后回复200以后进入此状态; 对于18x, 则在回复183后进入此状态 */
    CFM_PREVIEW_FINISHED,       /* 发送18x以后或者2xx方式用户接听以后进入此状态 */
}cfmPreviewState_e;

/**
 * @brief 通话在服务器三方中的角色
 */
typedef enum
{
    SERVER_CONF_NONE = 0,   /* 不属于任何服务器三方 */
    SERVER_CONF_MEMBER,     /* 服务器三方的成员，是要转移给服务器三方号码的通话 */
    SERVER_CONF_HOST,       /* 和服务器三方号码建立的通话，不需要再转移给服务器三方号码 */
    SERVER_CONF_RING_MEMBER, /* ring 路加入服务器三方，需要先接听*/
}cfmServerConfRole_e;


/**
 * @brief 通话结束的原因
 */
typedef enum
{
    END_REASON_NORMAL = 0,  /*正常结束通话*/
    END_REASON_USER_REJECT, /*用户按拒接键*/
    END_REASON_DND,         /*开启了DND*/
    END_REASON_BLACKLIST,   /*在黑名单中*/
    END_REASON_PORT_BUSY,   /*port busy*/
    END_REASON_MEDIA_ERROR, /*媒体协商出错*/
    END_REASON_ANSWERED_BY_OTHER,   /* 同振时别人接听了来电，我们不记录未接 */
    END_REASON_NET_UNAVAILABLE,  /*网线没插入导致通话结束*/
    END_REASON_MAC_INVALID,  /*MAC地址非法*/
    END_REASON_CALL_TIMEOUT,     /* 呼叫number1超时挂断 */
    END_REASON_LOWER_PRIORITY_MCAST, /**< @brief 低优先级组播*/

    REMOTE_END_404 = 404,    /*远端回404*/
    REMOTE_END_480 = 480,    /*远端回480*/
    REMOTE_END_486 = 486,    /*远端回486*/
    REMOTE_END_488 = 488,    /*远端回488*/
    REMOTE_END_5XX = 500,    /**< @brief 远端回5xx*/
    REMOTE_END_603 = 603,    /*远端回603*/
    REMOTE_END_481 = 481,    /* 远端回复481, Dialog/Transaction Does Not Exist */
}cfmCallEndReason_e;

/**
 * @brief 通话hold的原因
 */
typedef enum
{
    CFM_HOLD_REASON_NORMAL = 0,   /*正常hold*/
    CFM_HOLD_REASON_CONFCALL = 1, /* 要创建三方通话*/
    
}cfmCallHoldReason_e;


/**
 * @brief Broadsoft支持Call Center功能，话机作为Agent时可以请求Call Center提供一些服务
 */
typedef enum
{
    CFM_SERVICE_DISPOSITION = 0,
    CFM_SERVICE_ESCALATE,
    CFM_SERVICE_TRACE,
}cfmServiceCtlType_e;

/*
* @brief lineSeize的状态
*/
typedef enum
{
    CFM_LINE_SEIZE_IDEL = 0,
    CFM_LINE_SEIZE_ONGOING = 1,
    CFM_LINE_SEIZE_ACTIVE = 2,
    CFM_LINE_SEIZE_TERMINATED = 3,
    
}cfmLineSeizeState_e;

/*
* @brief 通话的保存形式
*/
typedef enum
{
    CFM_CALLLOG_SAVE_NONE = 0,
    CFM_CALLLOG_SAVE_NOMAL = 1,
    CFM_CALLLOG_SAVE_UPDATED = 2,
    
}cfmCallLogSaveType_e;

typedef enum
{
    CFM_RING_REASON_DEFAULT,
    CFM_RING_REASON_INCOMING,
    CFM_RING_REASON_TIMEPLAN,
    CFM_RING_REASON_AUDITION,
    CFM_RING_REASON_ACTIVE_URI,
    CFM_RING_REASON_HTTP_API,
    CFM_RING_REASON_ATE,
    CFM_RING_REASON_DSSKEY,
    CFM_RING_REASON_LOCAL_PLAY,
    CFM_RING_REASON_IO,
    CFM_RING_REASON_TAMPER,
    CFM_RING_REASON_433,
}cfmRingReason_e;


/*
* @brief 通话的优先级
*/
typedef enum
{
    CFM_CALL_PRIORITY_URGENT = -2,      /* 能打断其一切非urgent的通话 */
    CFM_CALL_PRIORITY_DISABLED = -1,    /* 不开启优先级，除urgent外其他通话不能打断此通话，此通话也不能打断其它通话 */
    CFM_CALL_NO_PRIORITY = 50,          /* 没有优先级 */
}cfmCallPriority_e;


typedef enum
{
    CFM_PLAY_MEDIA_FILE_IDLE = 0,
    CFM_PLAY_MEDIA_FILE_RUNNING,
    CFM_PLAY_MEDIA_FILE_FINISHED,
    CFM_PLAY_MEDIA_FILE_INTERRUPTED,
}cfmPlayMediaFileState_e;


/*
* @brief cfm通话时间数据结构
*/
typedef struct
{
    time_t endTime;                          /*通话结束时的时间，避免开始通话时没有获得sntp，通话中才获得。所以取通话结束时间。*/
    unsigned long createTick;                   /*ring/trying的tick值, 单位是秒*/
    unsigned long startTick;                    /*通话建立的tick时间， 单位是秒*/
    unsigned long endTick;                      /*通话结束的tick时间，单位是秒*/
}cfmCallTime_t;

/*
* @brief 通话录音保存信息数据结构
*/
typedef struct
{
    cfmRecordState_e state;                  /*0:stop, 1:recording, 2:pause*/
    int32_t streamId;      /*在哪个stream上录音*/
    char *fileName;             /*录音文件名*/
    time_t endTime;             /*录音结束时间*/
    unsigned long startTick;    /*录音开始时的tick, 单位是秒*/
    unsigned long endTick;      /*录音结束时的tick, 单位是秒*/     
}cfmRecordInfo_t;


/**
* @brief cfm提供ui修改mediainfo相关的参数信息
* 主要用于特殊应用场景下，目前提供的接口无法满足时，可以通过updateMediaInfo
* 来设置，更改媒体属性。
* 
* 2015年12月2日16:37:02
* 暂时没有实现，等后续有实际应用场景时，根据需要来扩展参数。
*/
typedef struct
{
    /*audio*/
    char audioCodec[MM_CODEC_NAME_LEN_MAX]; /**< @brief 语音编解码器 */
    int32_t audioEncBps;    /**< @brief 语音编码速率 */
    int32_t audioDecBps;    /**< @brief 语音解码速率 */ 

    /*video*/
    char videoCodec[MM_CODEC_NAME_LEN_MAX]; /**< @brief 视频编解码器 */
    
    /*encode*/
    char videoEncResolution[MM_RESOLUTION_NAME_LEN_MAX];  /* 视频编码分辨率 */
    int32_t videoEncFrameWidth;  /**< @brief 编码帧宽 */ 
    int32_t videoEncFrameHeight; /**< @brief 编码帧高 */
    int32_t videoEncBps;         /**< @brief 视频编码速率 */
    int32_t videoEncFps;         /**< @brief 视频编码帧速率 */ 
    
    /*decode*/
    char videoDecResolution[MM_RESOLUTION_NAME_LEN_MAX];  /* 当前视频解码分辨率 */
    int32_t videoDecFrameWidth;  /**< @brief 解码帧宽 */
    int32_t videoDecFrameHeight; /**< @brief 解码帧高 */ 
    int32_t videoDecBps;         /**< @brief 当前视频解码速率 */
    int32_t videoDecFps;         /**< @brief 当前视频解码帧速率 */  
    
}cfmMediaInfo_t;


/**
* @brief 呼叫时传入的号码信息数据结构
* 考虑到某些时候可能只是更改部分参数，并不需要全部填充该数据结构内容。此时就需要将
* 不修改的参数值，设置为特殊的非法值。
* 比如: ui拨号时，dss按了line键，更改了线路信息。此次dss来updateNumInfo的时候，该数据
* 结构里面只设置line的值，其它的参数都设置为特殊非法值。这样cfm处理的时候，会只将line
* 的信息更新上去，其它值都保留原来的值。
* 特殊非法值，可以参考 
*    numInfo->mediaType = CALL_MEDIA_TYPE_NONE;
*    numInfo->featureType = CALL_FEATURE_TYPE_NONE;
*    numInfo->line = CFM_INVALID_LINE_INDEX;
*    numInfo->cursor = -1;
*    numInfo->dialSubState = INVALID_DIAL;
*    strcpy(numInfo->dialedNumber, CFM_NONE_STRING_LABEL);  
*/
typedef struct
{
    char dialedName[DIALPLAN_NAME_LEN];      /* 规则名字 */
    char dialedNumber[E164_LEN_MAX];    /*用户输入的号码,呼出时会根据规则发生变化*/
    char secondNumber[E164_LEN_MAX];    /*二次拨号的号码*/
    int32_t cursor;                                /*光标位置，ui同步用*/
    cfmCallMediaType_e mediaType;                  /*通话媒体类型*/                              
    int32_t line;                               /* 0, 1 ~ N*/
    
    cfmCallFeatureType_e featureType;       /*通话业务类型*/
    cfmDialingSubState_e dialSubState;      /*dialing 子状态， ca需要用*/
    char audioCodecSets[CFM_MEDIA_CODEC_SETS_LEN];
    char videoCodecSets[CFM_MEDIA_CODEC_SETS_LEN];
    char moduleName[UI_MODULE_NAME_MAX_LEN];  /*设置dialNumber的模块名*/
    char genericParam[CALL_GENERIC_PARAM_LEN];  /* 呼叫除了号码外，还有其他信息需要传给协议的都放到此 */
    bool_t requestTelCall;
    //int32_t bindChan;
    int32_t appearanceIndex; /*临时保存appearanceIndex，便于makeCall时传参*/
    cfmLineSeizeState_e appearanceIndexState; /*临时保存appearanceIndexState，便于makeCall时传参*/
    bool_t noDialplanCheck; /*是否不需要规则替换，默认false规则检查，true不需要规则检查*/
    bool_t skipNumConvert; /**<@brief 是否略过号码转换*/
    int32_t groupCallId;       /**<@brief 组呼的id；<0时，创建callInfo时自动创建一个groupCallId；=0时，不创建groupCallId；>0时，设置callInfo中groupCallId为对应的值*/
}cfmDialedNumInfo_t;


/**
* @brief cfm中使用的联系人信息数据结构
* 
* 2015年12月2日16:47:25
* 暂时只用这些数据，根据需要扩展。
*/
typedef struct
{
    int32_t id; /*如果是查的本地电话本的话，就是本地电话本的contactId*/
    char remoteRingName[FILE_PATH_LEN_MAX];
    char ringName[FILE_PATH_LEN_MAX];  /*保存联系人对应的来电铃声*/
    char contactName[PHONE_NAME_MAX_LENGTH]; /*保存查到的联系人的名字*/
    cfmContactSource_e contactSource; /*联系人名字的来源，0:number 1:callLog, 2:sip, 3:ldap, 4:local*/
    char contactNumber[PHONE_NAME_MAX_LENGTH]; /*contactName对应的号码*/
    int32_t contactIndex; /*xml/ldap电话本索引，local为0 */
    char *imageData; /*头像数据 */
    int32_t imageLength; /*头像数据长度 */
    ulist_t *displayAttrList;   /* 用户自定义的显示属性和值; 成员为columnValue_t*; */
}cfmContactInfo_t;

/**
 * @brief 保存设备信息，一键开门用
 */
typedef struct
{
    int32_t deviceType;   /*对端的设备类型，1代表是门禁产品，以后扩展的时候可以用枚举*/
    char param1[PHONE_NAME_MAX_LENGTH]; /*设备相关的信息，对于门禁设备保存远端密码 accessCode */
    char param2[PHONE_NAME_MAX_LENGTH]; /*设备相关的信息，对于门禁设备保存本地密码 password */
    
}cfmDeviceInfo_t;

typedef enum
{
    CFM_FNRP_STATE_IDLE = 0,
    CFM_FNRP_STATE_RUNNING,
    CFM_FNRP_STATE_SUCCESS,
    CFM_FNRP_STATE_FAILED,
}cfmFnrpState_e;

typedef enum
{
    CFM_FAR_MUTE_NORMAL = 0,
    CFM_FAR_MUTE_BY_183,
}cfmFarMuteReason_e;

/**
* @brief cfm call数据结构
* 核心数据结构，call的所有相关信息都在该数据结构中保存。
*/
typedef struct
{
    int32_t callTimestamp;
    int32_t reference;
    int32_t chan;
    int32_t port;   /*该call是在哪个port上的， port从0开始*/
    
    SEM_ID lock;
    
    cfmDialedNumInfo_t dialedNumInfo;      /*call相关的号码信息，包括号码，外线，通话属性等*/
    cfmContactInfo_t contactInfo;
    int32_t callLogId;          /*保存呼叫记录对应的id值*/
    cfmCallDirection_e callDirection;
    ulist_t * numberList;

    /*远端通话的实际号码。
    呼出时，用户实际输入的号码保存在这里，将dialedNumber经过dial rule等处理后实际送出的号码保存到DialedNumber中。
    呼入时，从协议获得来电号码，会保存在这里。
    当协议中号码更新时，比如: PAI更新，也会更新该号码*/
    char remoteNumber[E164_LEN_MAX]; 
    char displayName[PHONE_NAME_MAX_LENGTH];     /*协议上送过来的name，from或者pai中带的*/
    char callLogNumber[PHONE_NAME_MAX_LENGTH];  /*保存calllog时用到的号码, 将首次呼叫的号码存到此处，防止被转移后号码变了*/
    char callLogName[PHONE_NAME_MAX_LENGTH];    /*保存calllog时用到的名字，也就是callLogNumber对应的名字*/
    char *peerUri;      /* Obsoleted */
    
    cfmCallTime_t callTime;    /*call相关的时间，和定时器*/

    cfmCallState_e callState;               /*当前的通话状态*/
    cfmCallState_e preCallState;            /*之前的状态*/

    
    cfmVideoState_e videoState;                /*视频状态:NONE, OPEN, LOCAL Invite, Local Play等*/
    int32_t videoLayoutMode;                    /*可以自定义的几种视频布局, layout*/
    WDOG_ID videoTimer;                         /*记录通话发起视频邀请的start时间*/

    int32_t autoAnswerAfterTime;

    int32_t joinChan;
    
    int32_t appearanceIndex;
    int32_t appearanceIndexSeizeState;

    char *xferByNumber;         /* 被前转、被转移时记录发起前转或者转移的一方的号码 */

    char *thirdPartyNumber;     /* 前转、转移时保存转移到的第三方号码 */
        
    char *diversionNumber;      /* 接收到前转来电，该号码保存了是谁将这个通话前转给我们的*/
    char *diversionName;        /* 前转/转移来电的displayname信息 */
    int32_t diversionInhibite;  /* 此参数不为0，表示不要对此通话进行自动前转，即便开启了always fwd */

    ulist_t *confIdList;        /* 改路通话所属的conf，可以属于多个conf*/
    ulist_t *streamIdList;      /* 视频通话的相关属性;codecs, resolution, bitRate, tx, rx等*/
    ulist_t *streamInfoList;

    cfmServerConfRole_e serverConfRole;     /* SERVER_CONF_NONE/SERVER_CONF_MEMBER/SERVER_CONF_HOST */

    
    //int32_t audioDevMode;   /*针对call的audio dev模式*/
    //int32_t videoDevMode;   /*针对call的video dev模式*/
    mmDevId_t audioDev;
    mmDevId_t videoDev;

    
    cfmRecordInfo_t record; /*录音状态, 录音文件名, 录音时长等*/
    
    char *alertInfo;        /*记录铃声名字,Alert-Info里携带的*/
    char *alertInfoParam;   /**< 内部使用；记录alert-info字段的info参数值 */

    cfmCallEndReason_e endReason;   /*什么原因导致的sessionEnd*/
    bool_t hiddenRemoteReason;      /* 隐藏远端end reason，不提示用户远端结束原因(例如半出席转时转移目的方结束通话可以不提示具体原因) */

    bool_t isSRTP;          /*加密通话类型:None、SRTP等*/
    bool_t isHDAudio;
    bool_t isHDVideo;
    bool_t isIvr;           /* Audio IVR状态 */
    bool_t isTel;
    bool_t isInactive;      /* holding下是否远端也hold了，处于inactive状态 */
    int32_t xferBindChan;   /*与本路建立转移绑定关系的通话chan*/
    bool_t isXferor;        /*是否是转换或者三方的发起方*/
    int32_t confBindChan;   /*与本路建立三方绑定关系的通话chan*/
    bool_t isPrivateHold;   /* shared call appearance支持privatehold */

    cfmDeviceInfo_t deviceInfo;     /*通话对端的设备类型信息*/

    cfmPreviewState_e previewState; /* 2xx模式下区分状态处理的视频预览状态 */
    
    cfmCallHoldReason_e holdReason; /*通话hold的原因*/

    void *negotiateMI;   /* media协商结果 */
    bool_t isNewCall;    /* 当前通话的建立是否是一个新的, hold/resume/videostart/videostop都不是 */
    bool_t isRingSplash;    /* 特殊来电，可以振铃时需要播放铃音 */

    cfmAutoRedial_e autoRedial; /* autoredial的状态 */
    bool_t callCompletion;      /* 上报是否有callCompletion */

    char *calledNumber;     /* 来电时协议上呼叫的号码；例如: to字段中的username */
    char *calledDisplayName;/* 来电时协议上呼叫的uri中的displayname；例如：to字段中的displayname */
    bool_t closed;          /* 本路通话是否已经close */
    cfmCallPriority_e callPriority;   /* 通话的优先级 */
    cfmFnrpState_e fnrpState;
    bool_t farMute;         /* 远端静音，不播放远端语音 */
    cfmFarMuteReason_e farMuteReason; /**< @brief farMute的原因*/
    bool_t alertMute;       /* alerting时是否mute了mic; 配合block rtp when alerting功能在alerting时不采集设备语音, 发送静音rtp */
    int32_t groupCallId;       /**< @brief 同组（时）呼叫的id*/
    int32_t handfreeVolume; /**<通话协议上报的免提音量，大于0使用此音量，等于0使用配置音量*/

    char *captureFilePath;     /* 保存抓拍数据的地址 */ 
}cfmCallInfo_t;

/**
* @brief 会议的数据结构
* 相对比较简单，ui可以不用这些信息，通过检索call info来刷新界面。
*/
typedef struct _cfmConfInfo_t
{
    int32_t confId;
    SEM_ID  lock;
    
    int32_t hostChan;       /* 三方的主持方cfmCall chan */ 
    ulist_t *chanList;      /* 属于三方中的cfmCall chan，host chan除外 */

    cfmConfState_e confState;
    int32_t confBindChan;
    unsigned long startTick;
}cfmConfInfo_t;

/**
 * @brief 未接来电相关信息
 */
typedef struct
{
    char number[E164_LEN_MAX]; 
    int32_t line;
    int32_t chan;
}cfmMissedCallInfo_t;


/**
 * @brief 音频文件的操作类型
 */
typedef enum
{
    CFM_PLAY_FILE_START,     /**< @brief 开始播放*/
    CFM_PLAY_FILE_STOP,      /**< @brief 停止播放*/
}cfmPlayFileAction_e;

/**
 * @brief 音频文件的播放类型
 */
typedef enum
{
    CFM_PLAY_LOCAL,              /**< @brief 本地播放*/
    CFM_PLAY_REMOTE,             /**< @brief 远端播放*/
    CFm_PLAY_LOCAL_AND_REMOTE,   /**< @brief 本地和远端同时播放*/
}cfmPlayFileType_e;

/**
 * @brief 呼出方式
 */
typedef enum
{
    CFM_CALL_NORMAL,        /**< @brief 正常呼出*/
    CFM_CALL_GROUP,         /**< @brief 组呼出*/
}cfmCallMode_e;


/*******************回调接口，函数指针声明**********************************/
/**
* @brief cfmCallInfoChangedCb
*/
typedef status_t (*cfmCallInfoChangedCb)(int32_t chan, cfmCallInfo_t *cfmCallInfo);
/**
* @brief cfmConfInfoChangedCb
*/
typedef status_t (*cfmConfInfoChangedCb)(int32_t confId, cfmConfInfo_t *cfmConfInfo);
/**
* @brief cfmCurrentCallChangedCb
*/
typedef status_t (*cfmCurrentCallChangedCb)(int32_t currentChan);
/**
* @brief cfmCallNotifyCb
*/
typedef status_t (*cfmCallNotifyCb)(int32_t chan, int32_t msgType);
/**
* @brief cfmAudioDeviceModeChangedCb
*/
typedef status_t (*cfmAudioDeviceModeChangedCb)(int32_t am);
/**
* @brief cfmVideoDeviceModeChangedCb
*/
typedef status_t (*cfmVideoDeviceModeChangedCb)(int32_t vm);
/**
* @brief cfmPhoneMuteStateChangedCb
*/
typedef status_t (*cfmPhoneMuteStateChangedCb)(int32_t state);
/**
* @brief cfmKeyEventNotifyCb
*/
typedef int32_t (*cfmKeyEventNotifyCb)(vCoreKey_e key, vCoreKeyStatus_e status);
/**
* @brief cfmTouchEventNotifyCb
*/
typedef int32_t (*cfmTouchEventNotifyCb)(vCoreTouch_t touch);
/**
* @brief cfmCallReceivedCb
*/
typedef status_t (*cfmCallReceivedCb)(int32_t chan, cfmDialedNumInfo_t *numInfo);
/**
* @brief cfmDTMFReceivedCb
*/
typedef status_t (*cfmDTMFReceivedCb)(int32_t chan, int32_t key);

/**
* @brief 话机组听状态变化的回调定义
*/
typedef status_t (*cfmPhoneGroupListeningStateChangedCb)(int32_t state);

/*
* @brief 检测播放铃声优先级的回调定义
*/
typedef bool_t (*cfmRingPriorityCheckPtr)(const char *ringName, int32_t playTimes, cfmRingReason_e reason);

/*
* @brief 检测是否停止当前铃声的回调定义
*/
typedef bool_t (*cfmRingStopCheckPtr)(cfmRingReason_e reason);

/**
* @brief ui模块注册给cfm的回调接口函数数据结构
* 
*/
typedef struct 
{
    char moduleName[UI_MODULE_NAME_MAX_LEN];
    
    cfmCallInfoChangedCb onCallInfoChanged;
    cfmConfInfoChangedCb onConfInfoChanged;
    cfmCurrentCallChangedCb onCurrentCallChanged;
    
    cfmCallNotifyCb onCallNotify;
    cfmKeyEventNotifyCb onKeyEventNotify;
    cfmTouchEventNotifyCb onTouchEventNotify;

    cfmAudioDeviceModeChangedCb onAudioDeviceModeChanged;
    cfmVideoDeviceModeChangedCb onVideoDeviceModeChanged;

    cfmCallReceivedCb onCallreceived;
    cfmDTMFReceivedCb onDTMFReceived;

    cfmPhoneMuteStateChangedCb onPhoneMuteStateChanged;

    cfmPhoneGroupListeningStateChangedCb groupListeningStateChanged;
    
}cfmUiCbRegistry_t;

/**
* @brief cfm rtp lost结果上报信息结构体
*/
typedef struct
{
    bool_t rtpLost;     /**< @brief rtp丢失*/
}cfmStreamRtpLostInfo_t;

/***************************CFM 模块API 接口声明**************************/

/*
* @brief cfm模块的初始化入口
* @param 无
* @return 成功或失败
*/
status_t cfmInit();

/*
* @brief cfm模块取消初始化
* 支持动态重新加载
* @param none
* @return OK/ERROR
*/
status_t cfmUninit();

/*
* @brief 提供cfm初始化状态信息,用于外部查看cfm状态
* @param none
* @return true 初始化完成，false 未初始化
*/
bool_t cfmInitStateGet();

/*
* @brief cfmUiCb提供注册回调接口
* 由各ui 调用该接口，将各自的处理函数挂进来，等待cfm 回调
* 同一模块名，不能重复注册。如果需要更改已经注册进去的函数指针，可以先取消注册，再重新填充数据结构注册。
* 
* @param uiCbRegistry 需要注册的回调函数的指针信息，不注册的函数，需要将数据结构中的值设置NULL,避免野指针问题。
* @return 注册成功失败。
*
* 2015年12月2日17:20:28
* 本地ui，ca，cti，dss模块注册进来的时候，需要约定统一的模块名称，这样在某些状态下，cfm
* 可以有选择的回调某一模块做事情。比如；ui开启键盘锁时，cfm可以只将按键信息送给本地ui去解锁，
* 不用回调给其它ui了。确保在开启键盘锁状态下，话机不响应任何操作。
* 请使用下面的宏，来设置系统内部的注册模块名称为
* CFM_REGISTER_LOCAL_UI_NAME 
* CFM_REGISTER_CA_NAME 
* CFM_REGISTER_CTI_NAME 
* CFM_REGISTER_DSS_NAME 
*/
status_t cfmUiCbRegister(cfmUiCbRegistry_t *uiCbRegistry);

/*
* @brief cfmUiCb 取消注册回调接口
* 当取消注册回调后，cfm有事件发生时，UI将收不到通知
* 
* @param moduleName 之前注册进来的模块名称。
* @return ok/error
*/
status_t cfmUiCbUnRegister(const char *moduleName);

/****************************request 请求接口*********************************/

/**
 * @brief 获取PhoneState
 * @param void
 * @return 返回phone的状态
 */
cfmPhoneState_e getPhoneState();

/**
 * @brief 获取手柄摘挂状态
 * @param void
 * @param 返回手柄摘挂状态
 */
cfmHookState_e cfmHandsetStateGet();

/**
 * @brief 获取耳机是否插入
 * @return 返回耳机插入状态
 */
cfmHeadsetPluginState_e cfmHeadsetPlugInStateGet();

/**
 * @brief 获取蓝牙耳机连接状态
 * @param void
 * @return 返回蓝牙耳机的连接状态
 */
cfmBluetoothState_e cfmBluetoothConnectStateGet();

/*
* @brief 根据配置查找第一条可用的外线线路
* @param void
* @return 外线线路
*/
int32_t cfmFirstVaildLineGet();

/*
* @brief 对numInfo初始化，设置默认值。可以直接用默认值发起呼叫。
* @param numInfo需要初始化的数据指针
* @return OK/ERROR
*/
status_t cfmNumInfoInitByDefault(cfmDialedNumInfo_t *numInfo);

/*
* @brief 创建chan，初始化对应chan的callInfo结构,并上报事件
*
* @param numInfo 调用者传进来的号码相关参数，可以为空。
* @param newState 创建call时，call需要进入什么状态。predial或者dialing。cfm不关心这个值，保存下来给ui用。
* @return 创建的chan值，后续所有call的操作都在这个chan上进行
*/
int32_t callCreate(cfmDialedNumInfo_t *dialedNumInfo, cfmCallState_e newState);

/*
* @brief 创建chan，初始化对应chan的callInfo结构
*
* 首先要检查配置，是否可以发起呼叫，
* 线路注册状态，号码合法性都不检查，最终送号的时候再检查。
* 再调用cm创建chan，然后创建callInfo，添加到coreList里统一维护，
*
* @param numInfo 调用者传进来的号码相关参数，可以为空。
* @param newState 创建call时，call需要进入什么状态。predial或者dialing。cfm不关心这个值，保存下来给ui用。
* @param eventState 是否上报事件。
* @return 创建的chan值，后续所有call的操作都在这个chan上进行
*/
int32_t callCreateWithEvent(cfmDialedNumInfo_t *dialedNumInfo, cfmCallState_e newState, bool_t eventState);

/*
* @brief 对numInfo初始化，设置非法值
* @param numInfo需要初始化的数据指针
* @return OK/ERROR
*/
status_t cfmNumInfoInitByNone(cfmDialedNumInfo_t *numInfo);

/*
* @brief 创建call之后，makecall之前，可以随时设置更改号码信息
* 
* 这里不会检查线路或者号码的合法性，只有真正送号的时候才会检查，并上报错误信息
* 如果只设置部分参数的值，则把不需要设置的参数值设置为非法值，比如:dss 可能只需要
* 切换线路，其它的都不变，则dss调用该接口时，只设置line值，其它值分别设置为 
* dialedNumber = "none",
* mediaType = CALL_MEDIA_TYPE_NONE,
* featureType = CALL_FEATURE_TYPE_NONE,
*
* @param chan  需要在哪个chan上设置号码信息
* @param numInfo 号码信息
*
* @return 返回操作成功，失败
*/
status_t callNumInfoSet(int32_t chan, cfmDialedNumInfo_t *numInfo);

/**
 * @brief 发起呼叫
 * 使用之前callCreate和 callNumInfoSet两个接口设置的信息，直接发起呼叫。
 *
 * @param  chan 建立通话的chan
 * @return 返回操作成功，失败
 */
status_t callStart(int32_t chan);

/**
 * @brief 根据numInfo信息，直接发起呼叫
 * 填充完整的numInfo结构，cfm直接发起呼叫。 
 *
 * @param numInfo 号码相关信息
 * @return 新建的chan信息；返回值小于0时，可以通过cfmErrorNumGet获取具体错误
 */
int32_t makeCall(cfmDialedNumInfo_t *numInfo);

/**
 * @brief 收到对端来电，app检查后，允许呼入振铃，
 * 不允许呼入的话，就调用closeCall拒决
 *
 * @param chan
 * @param retCode 会给远端的响应码 180，182
 * @return ok/error
 */
#ifdef __LINUX_OS__
/* 逐渐废弃，请用callStartRing接口 */
status_t startRing(int32_t chan, int32_t retCode);
#endif
status_t callStartRing(int32_t chan, int32_t retCode);

/**
 * @brief 关闭一路通话
 * @param chan 
 * @return 操作成功失败
 */
status_t closeCall(int32_t chan);

/**
 * @brief 接听一路通话
 * @param chan 
 * @param mediaType 接听通话的媒体类型
 * @return 操作成功失败
 */
status_t answerCall(int32_t chan, cfmCallMediaType_e mediaType);

/*
* @brief URL解析函数，将url转换为cfmNumInfo_t结构
*
* url 类型有  
*           xxxx
*           192.168.1.10
*           xxxx@1
*           tel:xxxx
*           sip:xxxx
*           sip:xxxx
*           sip:xxxx@1
*           sip:xxxx@192.168.1.10
*
*   sip tel iax2 pstn msn qq ...
*   TODO: video pickup joincall intercom multicast in url not defined
*
* @param url
* @param numInfo
*
* @return 成功或者失败
*/
status_t parseUrlToNumInfo(const char *url, cfmDialedNumInfo_t *numInfo);

/*
* @brief 将chan设置为当前call
*
* @param chan
* @return OK/ERROR
*/
status_t currentCallSet(int32_t chan);

/*
* @brief 获取当前call的chan
*
* @param none
* @return 通话的chan
*/
int32_t currentCallGet();

/**
 * @brief 对当前call进行呼叫保持、恢复
 * @param chan
 * @param on 
 * @return OK/ERROR
 */
status_t callHold(int32_t chan, bool_t on);

/**
 * @brief 对当前call进行private hold
 * 解除private hold 仍然用callHold接口
 * @param chan
 * @return OK/ERROR
 */
status_t callPrivateHold(int32_t chan);

/**
 * @brief 将ring设置为静音， 记得检查返回值，设置不一定生效
 * @param on 开启或者关闭
 * @return OK/ERROR
 */
status_t phoneSilent(bool_t on);

/*
 * @brief 获取是否是ring静音
 */
int32_t getPhoneSilentState();

/*
* @brief 将通话设置为静音模式
* mute是针对整个电话，所有通话都结束退出后，mute自动解除
*
* @param onoff
*
* @return 
*/
status_t phoneMute(bool_t on);

/*
* @brief 获取当前通话静音模式
*
* @param none
*
* @return 当前静音状态
*/
int32_t getPhoneMuteState();

/**
 * @brief 设置组听的状态
 * @param state 组听状态
 * @return OK/ERROR
 */
status_t cfmGroupListeningSet(cfmGroupListeningState_e state);

/**
 * @brief 获取组听状态
 * @param void
 * @return 返回获取到的组听状态
 */
cfmGroupListeningState_e cfmGroupListeningGet();

/**
 * @brief 更新抓拍地址
 * @param chan 
 * @param filePath 新的抓拍地址，当filePath为NULL或其指向的内容为空时\
                   清空指定的chan的抓拍地址,最大长度为FILE_PATH_LEN_MAX
 * @return OK/ERROR 
 */
status_t updateCallCaptureFilePath(int32_t chan, const char *filePath);

/**
 * @brief 开启通话录音功能
 * @param chan
 * @param action 
 * @param mediaType 0 audio, 1 video ,只有当action值为start的时候，这个参数才有意义。
 * @return OK/ERROR
 */
status_t callRecord(int32_t chan, cfmRecordAction_e action, cfmCallMediaType_e mediaType);

/**
 * @brief 将fromChan的通话转移给tochan, 成功后本地退出
 * @param fromChan
 * @param toChan
 * @param OK/ERROR
 */
status_t makeTransfer(int32_t fromChan, int32_t toChan);

/**
 * @brief 将chan通话盲转给指定的号码
 * @param chan 要转移的通话chan
 * @param toNumber 转移的目的方号码
 * @param OK/ERROR
 */
status_t makeBlindTransfer(int32_t chan, char *toNumber, int32_t line);

/**
 * @brief 将chan通话前转给指定的号码
 * @param chan 要前转的通话chan
 * @param toNumber 转移的目的方号码
 * @param OK/ERROR
 */
status_t makeCallForward(int32_t chan, char *toNumber);

/**
 * @brief 通话中callPark的接口
 * @param chan 通话的chan
 * @param parkNumber park 号码，如果设为NULL，则调用线路自设的号码
 * @return OK/ERROR
 */
status_t callPark(int32_t chan, char* parkNumber);

/**
 * @brief 任何模块在收到通话chan的Idle状态时都有义务调用此接口来通知cfm释放资源
 * @param chan 要释放的通话chan
 * @param moduleName 释放cfm chan的模块名字
 * @param 无
 */
status_t releaseCall(int32_t chan, const char *moduleName);


/**
 * @brief 分配会议confId
 * @param hostChan 会议主持者的通话chan
 * @return 返回创建的confId
*/
int32_t createConference(int32_t hostChan);

/**
 * @brief 将通话添加到会议
 * @param confId 会议ID
 * @param chan 要加入会议的通话chan
 * @return OK/ERROR
*/
status_t addCallToConference(int32_t confId, int32_t chan);

/*
* @brief 开启会议，将会议中所有call进行混音
*
* @param confId
* @return 成功或失败
*/
status_t startConference(int32_t confId);

/*
* @brief 解散会议，并结束所有通话
*
* @param confId
* @return 成功或失败
*/
status_t closeConference(int32_t confId);

/*
* @brief 将某一路通话从会议中删除。可以自动挂断，也可以后台保持，由配置开关。
*
* @param confid
* @param chan
*
* @return 成功或失败
*/
status_t removeCallFromConference(int32_t confId, int32_t chan);

/*
* @brief 解散会议，停止混音，将所有call都设置为hold模式
*
* @param confId
* @return 成功或失败
*/
status_t splitConference(int32_t confId);

/*
* @brief 将会议保持
*
* @param confId
* @param flag  保持、恢复
* @return 成功或失败
*/
status_t holdConference(int32_t confId, int32_t flag);

/**
 * @brief 开启视频
 *
 * @param chan
 * @return OK/ERROR
 */
status_t startVideo(int32_t chan);

/**
 * @brief 暂停视频
 *
 * @param chan
 * @return OK/ERROR
 */
status_t stopVideo(int32_t chan);

/*
* @brief 视频通话时，将ui创建好的surface传给mm，视频采集后preview到local surface上,将远端视频显示在该surface上
*
* @param chan
* @param localSurface
* @param remoteSurface
*
* @return 成功或失败
*/
status_t setVideoSurface(int32_t chan, void*localSurface, void *remoteSurface);

/*
* @brief 视频通话时，将ui创建好的surface传给mm，视频采集后preview到local surface上,将远端视频显示在该surface上
*
* @param mmStreamId 设置surface的video stream id，通话中指定的video stream
* @param localSurface  UI创建好的local surface
* @param remoteSurface  UI创建好的remote surface
*
* @return OK/ERROR
*/
status_t setVideoStreamSurface(int32_t chan, int32_t mmStreamId, void *localSurface, void *remoteSurface);


/*
* @brief 播放指定的tone音，由mm提供接口实现.
* 外部调用该接口时，cfm会根据当前的audioDev模式，调用mm接口，在指定的audioDev上播放tone音。
*
* @param type tone类型，dtmf，alerting tone，
* @return OK
*/
#ifdef __LINUX_OS__
/* 逐渐废弃，请用cfmPlayTone接口 */
status_t playTone(cfmToneType_e type);
#endif
status_t cfmPlayTone(cfmToneType_e type);
/*
* @brief 放到Vcc线程播放tone音
*
* @param type tone类型，dtmf，alerting tone，
* @return OK/ERROR
*/
status_t cfmAsynPlayTone(cfmToneType_e type);

/*
* @brief 停止上一次播放的tone音,由mm提供接口实现。
* cfm调用mm接口时，需要带audioDev参数。
*
* @param 无
* @return 
*/
#ifdef __LINUX_OS__
/* 逐渐废弃，请用cfmStopTone接口 */
status_t stopTone();
#endif
status_t cfmStopTone();

/*
* @brief 在指定设备上停止tone
* @param audioDev 设备类型
* @return OK/ERROR
*/
status_t cfmStopToneWithDevMode(cfmAudioDev_e audioDev);

/*
* @brief 播放指定的ring
* @param ringName，如果是1-99，会播放普通的铃声,
* 如果是其它字符串,会当做wav铃声的名字去播放，并且是要带路径的。
* 对应使用默认铃声又不知道路径的，可以将ringName设为NULL，此时会默认使用默认铃声
* @return OK/ERROR
*/
#ifdef __LINUX_OS__
/* 逐渐废弃，请用cfmPlayRing接口 */
status_t playRing(const char *ringName);
#endif
status_t cfmPlayRing(const char *ringName);

/*
* @brief 播放指定的ring，指定次数；0表示无限循环
* @param ringName，如果是1-99，会播放普通的铃声,
* 如果是其它字符串,会当做wav铃声的名字去播放，并且是要带路径的。
* 对应使用默认铃声又不知道路径的，可以将ringName设为NULL，此时会默认使用默认铃声
* @param playTimes 播放铃声次数；>0:播放指定次数，<=0:非法
* @return OK/ERROR
*/
status_t cfmPlayRingWithTimes(const char *ringName, int32_t playTimes);

/*
* @brief 播放指定的ring，指定原因
* @param ringName，如果是1-99，会播放普通的铃声,
* 如果是其它字符串,会当做wav铃声的名字去播放，并且是要带路径的。
* 对应使用默认铃声又不知道路径的，可以将ringName设为NULL，此时会默认使用默认铃声
* @param playTimes 播放铃声次数；>0:播放指定次数，<=0:非法
* @param reason 播放铃声原因
* @return OK/ERROR
*/
status_t cfmPlayRingWithReason(const char *ringName, int32_t playTimes, cfmRingReason_e reason);

/*
* @brief 在指定设备上播放铃声
* @param audioDev 设备类型
* @param ringName 铃声名字
* @return OK/ERROR
*/
status_t cfmPlayRingWithDevMode(cfmAudioDev_e audioDev, const char *ringName);

/*
* @brief 停止上一次播放的ring。
* @param 无
* @return OK/ERROR
*/
#ifdef __LINUX_OS__
/* 逐渐废弃，请用cfmStopRing接口 */
status_t stopRing();
#endif
status_t cfmStopRing();

/*
* @brief 在指定设备上停止铃声
* @param audioDev 设备类型
* @return OK/ERROR
*/
status_t cfmStopRingWithDevice(cfmAudioDev_e audioDev);

/*
* @brief 停止播放ring，指定原因
* @param reason 播放铃声原因
* @return OK/ERROR
*/
status_t cfmStopRingWithReason(cfmRingReason_e reason);

/**
 * @brief 待机状态下播放tone音的语音模式
 */
cfmAudioDev_e cfmPhoneRingAudioDevDefaultModeGet();

/**
 * @brief 在指定模式上播放tone音
 *
 *        注意!!!!!! 如果有通话时在指定dev上播放完tone后需要将模式设置为当前通话所用dev
 *
 * @param type 要播放的tone的类型
 * @param audioDev 播放tone的语音通道
 * @return OK/ERROR
 */
status_t cfmPlayToneWithDevMode(cfmToneType_e type, cfmAudioDev_e audioDev);


/**
 * @brief 发送dtmf, 调用cm接口来实现具体功能。cm和pm根据协议线上的配置，再决定是调mm，还是调sip传输
 
 * @param chan 指定call id，将dtmf在该call的stream上送出
 * @param dtmf 0~9, *, #, A~F
 * @return OK/ERROR
 */
status_t sendDTMF(int32_t chan, const char dtmf);

/**
 * @brief 通过发送协议的info消息给服务器来实现flash功能
 * @param chan 当前通话的chan
 * @return OK/ERROR  
 */
status_t sendFlashInfo(int32_t chan);


/**
 * @brief 请求一些通话上的服务，主要是用于Broadsoft的Agent请求Call Center提供服务
 * @param chan 指定call id
 * @param type 请求的服务类型
 * @param number 对应服务可能需要一些号码信息
 * @return OK/ERROR
 */
status_t callServiceControl(int32_t chan, cfmServiceCtlType_e type, const char *number);

/*
* @brief 获取phone  audio dev 预设模式值
* @param none 
* @return 预设模式值
*/
cfmAudioDev_e cfmPhonePreSetAudioDevModeGet();

/*
* @brief 设置语音通道模式，由mm提供接口实现
* audioDev模式改变后，mm会自动将所有相关stream重新attach，cfm只需要更新状态即可。
*
* @param audioDev 目前支持手柄，免提，耳机，蓝牙
* @return 设置成功还是失败 
*/
status_t setPhoneAudioDevMode(cfmAudioDev_e audioDev);

/*
* @brief 获取话机的audio dev模式值
*
* @param none
* @return  返回phone的audio dev模式
*/
cfmAudioDev_e getPhoneAudioDevMode();

/*
* @brief 设置视频通道模式
* cfm需要将现有的video stream全部detach再重新attach
*
* @param videoDev 目前只支持板载前置摄像头
* @return 设置成功还是失败 
*
* 2015年12月2日15:12:20
* 由于此时只支持板载前置摄像头，外部可以不用设置video dev。以后增加新的类型后，
* 需要重新考虑该接口是否完善?
*/
status_t setPhoneVideoDevMode(cfmVideoDev_e videoDev);

/*
* @brief 获取话机的video dev模式值
*
* @param none
* @return 返回phone的video dev模式
*/
cfmVideoDev_e getPhoneVideoDevMode();

/*
* @brief 获取当前可用call的数目
* 该接口只是检索系统中当前所有合法的chan数目，并不代表通话的数目。
*
* @param none
* @return 所有chan数目
*/
int32_t getActiveCalls();

/*
* @brief 通过索引值，从系统中获取对应call的chan信息。
* 一般是用于ui检索cfm所有call信息的时候使用。ui先拿到系统中所有call的数量，然后从1开始，
* 依次获取每个call的chan信息，在通过chan，拿到callinfo。
*
* @param callIndex 1~当前系统存在的合法chan数目
* @return 返回对应的chan值
*/
int32_t getCallChanFromCallIndex(int32_t callIndex);


/*
* @brief 通过chan值，获取到callinfo信息
*
* @param chan 通话标识
* @param **callInfo 保存callinfo指针的指针。该接口将callinfo地址传给调用者，调用者自己copy数据。
*
* @return 返回成功和失败。
*/
status_t getCallInfo(int32_t chan, cfmCallInfo_t **callInfo);

/**
 * @brief 根据chan获取通话状态
 * @param chan 通话的chan
 * @return 返回通话状态
 */
cfmCallState_e cfmCallStateGet(int32_t chan);

/*
* @brief 更新md参数
* 用于ui灵活控制media属性而增加的接口。
*
* @param chan 需要更新md的chan，根据chan来查找到对应的stream，更新md。
* @param attribute 新的md信息
*
* @return 返回成功和失败。
*
* 2015年12月3日10:30:02
* TODO  暂时空着，等有实际应用场景时，再添加需要参数实现。
*/
status_t updateCallMediaInfo(int32_t chan, cfmMediaInfo_t *attribute);

/*
* @brief 获取md参数
* 用于ui灵活控制media属性而增加的接口。
*
* @param chan 指定chan，根据chan来查找到对应的stream，组建md给调用者。
* @param attribute 用于保存md信息的指针的指针
*
* @return 返回成功和失败。
*
* 2015年12月3日10:30:02
* TODO  暂时空着，等有实际应用场景时，再添加需要参数实现。
*/
status_t getCallMediaInfo(int32_t chan, cfmMediaInfo_t *attribute);

/*
* @brief 获取CFM错误码信息
*
* @param none
* @return 错误码
*/
cfmNotifyType_e getErrorNumber();

/*
* @brief 设置键盘锁状态
* 当ui进入键盘锁状态时，调用该接口通知cfm。cfm收到的按键，只送给本地ui做解锁操作。
* 不再触发其它绑定模块处理按键。
* 
* @param isLocked 是否开启了键盘锁
* @return OK
*
* 2015年12月2日15:48:00
* cfm 判断是否将按键通知给某一绑定模块时，是根据模块注册进来时带的模块名字来决定的。
* 本地ui注册到cfm时，名字约定为"main-ui". 
* ca模块作为特殊的ui，名字约定为"ca"
*/
status_t setKeyPadLocked(bool_t isLocked);

/*
* @brief 设置ca状态
* 某些时候ui不希望ca处理按键的时候，ui可以设置ca为paused状态。这样所有按键只交给ui处理
*
* @param isPaused 暂停和恢复
* @return ok
*/
status_t setCaProcessState(bool_t isPaused);

/**
 * @brief 设置按键复用的状态
 * @param controllerState TRUE 表示需要按键服用， FALSE表示不需要按键服用
 * @return OK/ERROR
 */
status_t setCallControllerState(bool_t controllerState);

/**
 * @brief 获取是否需要按键复用
 * @return 需要服用则返回TRUE, 否则返回FALSE
 */
bool_t getCallControllerState();

/**
 * @brief dialPlan检查函数，给UI提供的去电检查接口
 * @param numInfo 存放number信息
 * @param checkType dialPlan的检查类型(cfmDialPlanCheckType_e)
 * @return 符合dialPlan的规则返回1，否则返回0
 * @return timeOut 超时收好超时时间
 */
int32_t dialPlanCheck(cfmDialedNumInfo_t *numInfo, int32_t checkType, int32_t *timeOut);

/**
 * @brief 获取与当前通话进行转移操作绑定的通话的chan
 * @param chan 当前通话的chan
 * @return 返回要与这一路通话进行转移操作的通话的chan
 */
int32_t cfmCallXferBindChanGet(int32_t chan);

/**
 * @brief 设置两路通话进行转移操作的绑定关系
 * @param xferFrom 要进行转移的通话
 * @param xferTo 要将通话转移到的某一路通话，转移的目的方
 * @return void
 */
void cfmCallXferBindChanSet(int32_t xferFrom, int32_t xferTo);

/**
 * @brief 判断某一路通话是否是将要被转移的通话
 * @param chan 通话的chan
 * @return 如果通话时被转移方，返回TRUE，否则返回FALSE
 */
bool_t cfmCallIsXferorGet(int32_t chan);

/**
 * @brief 获取与某一路通话进行会议绑定的通话
 * @param chan 通话的chan
 * @return 返回与这一路通话有三方绑定关系的通话的chan
 */
int32_t cfmCallConfBindChanGet(int32_t chan);

/**
 * @brief 设置与某一路进行会议绑定关系的通话
 * @param chan 通话的chan
 * @param bindChan 与这一路通话进行会议绑定的通话的chan
 * @return void
 */
void cfmCallConfBindChanSet(int32_t chan, int32_t bindChan);

/**
 * @brief 解除某一路通话的所有绑定关系
 * @param chan 通话的chan
 * @return void
 */
void cfmCallReleaseBindChan(int32_t chan);

/**
 * @brief 获取通话的IVR状态
 * @param chan 通话的chan
 * @return TRUE/FALSE
 */
bool_t cfmCallHaveIvrGet(int32_t chan);

/**
 * @brief 设置通话的Inactive状态,即holding下是否远端也hold了
 * @param chan 通话的chan
 * @param isInactive Inactive 状态
 * @return void
 */
void cfmCallIsInactiveSet(int32_t chan, bool_t isInactive);

/**
 * @brief 获取通话的Inactive状态
 * @param chan 通话的chan
 * @return 返回通话是否是Inactive状态,即holding下是否远端也hold了
 */
bool_t cfmCallIsInactiveGet(int32_t chan);

int32_t cfmGetMmStreamIdByMediaType(int32_t chan, cfmCallMediaType_e media);

void cfmKeyCodeToString(vCoreKey_e key, char *keyString, int32_t keyLen);

/**
 * @brief 获取通话的isRingSplash状态
 * @param chan 通话的chan
 * @return TRUE/FALSE
 */
bool_t cfmCallGetRingSplash(int32_t chan);

/************* conference 相关的接口 *************/

/*
* @brief 通过chan来查找confInfo结构
* @param confId 制定会议的confId
* @return 对应confId的confInfo数据结构指针
*/
cfmConfInfo_t *cfmConfInfoGet(int32_t confId);

/**
 * @brief 获取通话的confId
 * @param chan 通话的chan
 * @param index confId的索引，从0开始计数，因为一路通话可能有多个confId
 * @return 返回获取到的会议Id
 */
int32_t cfmCallGetConfId(int32_t chan, int32_t index);

/**
 * @brief 获取某一路通话的conference状态，一路通话可以属于多个会议，默认只属于一个
 * @param chan 通话的chan
 * @return 返回conference的状态
 */
cfmConfState_e cfmCallGetConfState(int32_t chan);

/**
 * @brief 根据confId获取conference的状态
 * @param confId 会议ID
 * @return 会议的状态
 */
cfmConfState_e cfmConfGetConfState(int32_t confId);

/**
 * @brief cfm根据confId获取hostChan(会议主持方的chan)
 * @param confId 会议Id
 * @return 成功返回获取到的会议主持方的chan(hostChan), 失败返回-1
 */
int32_t cfmConfInfoGetHostChan(int32_t confId);

/**
 * @brief 根据timestamp获取cfm的callInfo信息(异步通知cfm的模块都用此接口)
 * @param timestamp 通话的timestamp
 * @return 成功返cfmCallInfo_t *, 失败返回NULL
 */
cfmCallInfo_t *cfmCallInfoGetByTimestamp(int32_t timestamp);

/**
 * @brief 获取系统支持的最大通话数目
 * @param void
 * return 返回系统支持的最大通话数目
 */
int32_t cfmGetMaxActiveCalls();

/**
 * @brief 设置callInfo的EndReason属性
 * @param chan 通话的chan
 * @param reason 通话结束的原因
 * @return OK/ERROR
 */
status_t cfmCallInfoSetEndReason(int32_t chan, cfmCallEndReason_e reason);

/**
 * @brief 获取CA是否被pause
 * @return CA被pause则返回TRUE, 否则返回FALSE
 */
bool_t getCaPausedState();


cfmCallDirection_e cfmCallGetDirection(int32_t chan);

/**
 * @brief 通过网页的号码隐私配置生成号码隐私规则
 * @param ruleBuf    规则缓冲区
 * @param ruleBufLen 缓冲区长度
 * @return OK/ERROR
 */
status_t numberPrivacyRuleForm(char *ruleBuf, int32_t ruleBufLen);

/**
 * @brief 根据隐私规则解析出匹配方向、开始位置、隐藏位数
 * @return void
 */
void numberPrivacyRuleParse();

/**
 * @brief 获取经过号码隐私规则处理后的字符串的接口
 * @param src        原始号码
 * @param destBuf    存储处理后号码的缓冲区
 * @param destBufLen 缓冲区长度
 * @return OK/ERROR
 */
status_t displayBufFormByNumberPrivacyRule(char *src, char *destBuf, int32_t destBufLen);

/**
 * @brief 获取号码隐私规则匹配方向
 * @return 0:从左往右 1:从右往左
 */
int32_t getMatchDirection();

/**
 * @brief 获取号码隐私规则开始隐藏位置
 * @return 开始隐藏位置
 */
int32_t getStartPosition();

/**
 * @brief 获取号码隐私规则隐藏位数
 * @return 隐藏位数
 */
int32_t getHideDigits();

/**
 * @brief 设置号码隐私规则匹配方向、开始隐藏位置、隐藏位数，并生成规则
 * @param matchDirection 匹配方向
 * @param startPosition  开始隐藏位置
 * @param hideDigits     隐藏位数
 * @return OK/ERROR
 */
status_t setNumberPrivacyInfo(int32_t matchDirection, int32_t startPosition, int32_t hideDigits);

/**
 * @brief 获取某路通话的录音状态
 * @param chan
 * @return 返回通话的录音状态，失败返回-1
 */
cfmRecordState_e cfmGetCallRecordState(int32_t chan);

/**
 * @brief 平台的录音接口, 此接口是通话混音的方式录音，不同于dsp录音
 * @param chan 通话的chan
 * @param action 录音开始，暂停，恢复，停止录音
 * @param mediaType 媒体类型
 * @return OK/ERROR
 */
status_t cfmCallRecord(int32_t chan, cfmRecordAction_e action, cfmCallMediaType_e mediaType);

/**
 * @brief 设置通话hold的原因
 * @param chan 通话的chan
 * @param reason 通话hold的具体原因, 解除hold之后还需要再设回来
 * @return OK/ERROR
 */
status_t cfmCallInfoSetHoldReason(int32_t chan, cfmCallHoldReason_e reason);

/**
 * @brief 获取通话hold的原因
 * @param chan 通话的chan
 * @return 返回通话hold的具体原因
 */
cfmCallHoldReason_e cfmCallInfoGetHoldReason(int32_t chan);

/**
 * @brief 获取可以转移的通话数目
 * 可以转移的定义为同线或者同一服务器的异线
 * @param 转移方的通话chan
 * @return 返回可以转移的通话数目
 */
int32_t cfmCallInfoGetCanXferredCallNums(int32_t chan);

/**
 * @brief 获取cfm callinfo处于holding状态时是否是privatehold
 * @param chan cfm通话id
 * @return TRUE/FALSE
 */
bool_t cfmCallInfoGetPrivateHold(int32_t chan);

/**
 * @brief 通话结束后，用户点确定自动重拨
 * @param chan cfm通话id
 * @return OK/ERROR
 */
status_t cfmAutoRedialOk(int32_t chan);

/**
 * @brief autoredial倒计时过程中，用户点取消重播
 */
void cfmAutoRedialCancel();

/**
 * @brief autoredial倒计时过程中，用户点确定重播
 * @return OK/ERROR
 */
status_t cfmAutoRedialMakeCall();

/**
 * @brief 通话结束后，用户确定监听对方话机状态
 * @param chan cfm通话id
 * @return OK/ERROR
 */
status_t cfmCallCompletionEnsureWait(int32_t chan);
/**
 * @brief 被监听的话机为idle时，用户点重播
 * @param line 线路，dialNumber 电话号码
 * @return OK/ERROR
 */
status_t cfmCallCompletionOk(int line, char *dialNumber);

/**
 * @brief 被监听的话机为idle/failed，用户点取消
 * @param line 线路，dialNumber 电话号码
 * @return OK/ERROR
 */
status_t cfmCallCompletionCancel(int line, char *dialNumber);

/**
 * @brief 获取指定通话中指定media上active的媒体流使用的编码值
 * @param chan 通话chan
 * @param mediaType 通话媒体类型(CALL_MEDIA_TYPE_AUDIO/CALL_MEDIA_TYPE_VIDEO)
 * @return 出错返回:MM_CODEC_INVALID，成功返回对应编码值(mmCodec_e)
 */
mmCodec_e getCallMediaCodec(int32_t chan, cfmCallMediaType_e mediaType);

/**
 * @brief 语音通道为耳机时，是否检测耳机的状态
 * @param check TRUE:检测, FALSE:不检测
 * @return 无
 */
void setHeadsetStateCheck(bool_t check);

/**
 * @brief 检测line是否可以呼出（包括ip通话）
 * @param line 需要检测的线路
 * @retrun TRUE/FALSE
 */
bool_t cfmLineCallOutCheck(int32_t line);

/**
 * @brief 会议可以添加新的成员的个数；
 * @param confId 会议的id
 * @return 可添加成员的数量
 */
int32_t getConferenceAvailableMemberNum(int32_t confId);

/**
 * @brief 获取话机支持的会议成员最大数量；例如支持五方会议，则返回5；
 * @return 支持的会议成员最大数量
 */
int32_t getPhoneSupportedConfMemberNum();

/**
 * @brief 在指定通话上添加一个rtp监听流，将通话的语音/视频转发给指定地址和端口
 * @param chan 通话chan
 * @param streamType 通话媒体类型(CALL_MEDIA_TYPE_AUDIO/CALL_MEDIA_TYPE_VIDEO)
 * @param listenCodec 监听流发送的rtp编码类型
 * @param listenHost 监听流发送的rtp的目的地址
 * @param listenPort 监听流发送的rtp的目的端口
 * @return -1:添加失败; >=0添加成功，返回创建的stream id
 */
mmStreamId_t addListenStream(int32_t chan, cfmCallMediaType_e streamType, mmStreamId_t callStreamId, mmCodec_e listenCodec, int32_t payload, char *listenHost, uint16_t listenPort);

/**
 * @brief 播放指定音乐文件转换为rtp发送到指定地址和端口
 * @param musicFile 播放的音乐文件
 * @param codec 创建的stream发送的rtp编码类型
 * @param playDev 本地播放音乐的设备
 * @param dstAddr 创建的stream流远端地址
 * @param dstPort 创建的stream流远端端口
 * @param playToLocal 是否同时本地播放
 * @return -1:添加失败; >=0添加成功，返回创建的stream id
 */
mmStreamId_t playMusicToStream(const char *musicFile, mmCodec_e codec, cfmAudioDev_e playDev, const char *dstAddr, uint16_t dstPort, bool_t playToLocal);

/**
 * @brief 设置播放音乐文件给远端时是否本地播放
 * @param streamId 已经创建好的播放音乐文件的stream流id
 * @param playToLocal 是否同时本地播放
 * @param playDev 本地播放音乐的设备; 只在playToLocal为真时有效；
 * @return OK/ERROR
 */
status_t setPlayMusicToStreamPlayToLocal(mmStreamId_t streamId, bool_t playToLocal, cfmAudioDev_e playDev);

/*
* @brief 获取指定通话上的所有video stream id，并返回数量
* @param chan 通话chan;
* @param idList 存储每个video stream的id值；
* @return 返回video stream id的数量
*/
int32_t cfmGetCallVideoStreamId(int32_t chan, ulist_t *idList);

/*
* @brief 获取指定通话视频方向
* @param chan 通话chan
* @return 视频方向
*/
mmDirType_e cfmGetCallVideoDirection(int32_t chan);

void cfmStreamIdListFree(ulist_t *streamIdList);

/**
 * @brief 更新播放的音乐文件
 * @param streamId 已经创建好的播放音乐文件的stream流id
 * @param file 更新后的文件完整路径
 * @return OK/ERROR
 */
status_t updateMusicStreamFile(mmStreamId_t streamId, const char *file);

/**
 * @brief 注册检测播放铃声优先级的回调函数
 * @param ringPriorityCheck 回调函数
 * @return 无
 */
void cfmRingPriorityCheckCbRegister(cfmRingPriorityCheckPtr ringPriorityCheck);

/**
 * @brief 注册是否停止播放当前铃声的回调函数
 * @param ringStopCheck 回调函数
 * @return 无
 */
void cfmRingStopCheckCbRegister(cfmRingStopCheckPtr ringStopCheck);

/**
 * @brief 将指定通话静音/取消静音
 * @param chan   静音的通话chan
 * @param farMute TURE/FALSE 静音/取消静音
 * @return OK/ERROR
 */
status_t cfmCallFarMute(int32_t chan, bool_t farMute);

/**
 * @brief 将会议中指定通话静音/取消静音
 * @param chan   静音的通话chan
 * @param farMute TURE/FALSE 静音/取消静音
 * @return OK/ERROR
 */
status_t confFarMute(int32_t chan, bool_t farMute);

/**
 * @brief 将会议中所有通话静音/取消静音
 * @param confId 会议id
 * @param farMuteAll TURE/FALSE 静音/取消静音
 * @return OK/ERROR
 */
status_t confFarMuteAll(int32_t confId, bool_t farMuteAll);

/**
 * @brief 判断会议是否处于hold状态,即会议所有成员处于hold
 * @param confId 会议id
 * @return TRUE/FALSE
 */
bool_t cfmConfIsHold(int32_t confId);

/**
 * @brief 判断会议是否处于held状态,即会议所有成员处于held
 * @param confId 会议id
 * @return TRUE/FALSE
 */
bool_t cfmConfIsHeld(int32_t confId);

/**
 * @brief 设置通话特定媒体从文件读取媒体数据播放给远端
 * @param chan 通话唯一标识
 * @param mediaType 媒体类型（audio/video）
 * @param filePath 媒体文件的路径
 * @param playTimes 循环播放的次数；0:无限循环; >0:播放指定次数
 * @param localPlay 本地喇叭是否同步播放媒体文件
 * @param remoteMuted 远端是否被mute了，TRUE:本端不播放远端的媒体; FALSE:播放
 * @return OK/ERROR
 */
status_t setCallPlayMediaFile(int32_t chan, cfmCallMediaType_e mediaType, const char *filePath, 
    int32_t playTimes, bool_t localPlay, bool_t remoteMuted);

/**
 * @brief 清除通话特定媒体播放媒体文件的信息；即停止媒体文件的播放；
 * @param chan 通话唯一标识
 * @param mediaType 媒体类型（audio/video）
 * @return OK/ERROR
 */
status_t clearCallPlayMediaFile(int32_t chan, cfmCallMediaType_e mediaType);

/**
 * @brief 更新通话特定媒体从文件读取媒体数据播放给远端
 * @param chan 通话唯一标识
 * @param mediaType 媒体类型（audio/video）
 * @param filePath 媒体文件的路径
 * @param playTimes 循环播放的次数；0:无限循环; >0:播放指定次数
 * @param localPlay 本地喇叭是否同步播放媒体文件
 * @param remoteMuted 远端是否被mute了，TRUE:本端不播放远端的媒体; FALSE:播放
 * @return OK/ERROR
 */
status_t updateCallPlayMediaFile(int32_t chan, cfmCallMediaType_e mediaType, const char *filePath, 
    int32_t playTimes, bool_t localPlay, bool_t remoteMuted);

/**
 * @brief 设置通话特定媒体播放媒体文件时是否本地播放
 * @param chan 通话唯一标识
 * @param mediaType 媒体类型（audio/video）
 * @param enabled TRUE/FALSE
 * @return OK/ERROR
 */
status_t setCallMediaFileLocalPlay(int32_t chan, cfmCallMediaType_e mediaType, bool_t enabled);

/**
 * @brief 设置通话特定媒体播放媒体文件时是否播放远端的媒体
 * @param chan 通话唯一标识
 * @param mediaType 媒体类型（audio/video）
 * @param muted TRUE:不播放; FALSE:播放
 * @return OK/ERROR
 */
status_t setCallMediaFileRemoteMuted(int32_t chan, cfmCallMediaType_e mediaType, bool_t muted);

/**
 * @brief 获取通话指定媒体播放特定媒体文件的状态
 * @param chan 通话唯一标识
 * @param mediaType 媒体类型（audio/video）
 * @param filePath 播放的媒体文件路径
 * @return 返回cfmPlayMediaFileState_e播放媒体文件的状态
 */
cfmPlayMediaFileState_e getCallPlayMediaFileState(int32_t chan, cfmCallMediaType_e mediaType, const char *filePath);

typedef status_t (*pCfmNumConvert_f)(const char *num, char *buf, size_t size, int32_t chan);

/**
 * @brief 号码转换函数注册
 * @param func 函数指针
 * @return OK/ERROR
 */
status_t cfmNumConvertFuncRegister(pCfmNumConvert_f func);

/**
 * @brief 组播通话时本地喇叭是否同步播放
 * @param chan 通话唯一标识
 * @param type 媒体类型（audio/video）
 * @return TRUE/FALSE
 */
bool_t cfmCallGetLocalPlay(int32_t chan, mmStreamType_e type);

/**
 * @brief 通话中播放音频给远端
 * @param chan 通话唯一标识
 * @param ringPath 音频文件路径
 * @return OK/ERROR
 */
status_t cfmPlayRingToRemote(int32_t chan, const char *ringPath);


/**
 * @brief 通话中播放音频
 * @param chan 通话唯一标识
 * @param action 对音频文件的操作
 * @param playTimes 播放次数
 * @param type 音频文件播放类型
 * @return OK/ERROR
 */
status_t cfmPlayFile(int32_t chan, char *filePath, cfmPlayFileAction_e action, int32_t playTimes, cfmPlayFileType_e type);

/**
 * @brief 设置指定去电的顺序拨号信息，指定去电未接通时将会顺序播设置的号码
 * @param chan 通话唯一标识
 * @param numbersStr 号码字符串，通话chan未接通时将会顺序播字符串里的号码，号码与号码用逗号分隔，如"1234,2345,3456"
 * @param skipNumConvert 拨号时是否跳过号码替换
 * @return 无
 */
void cfmOrderDialListSet(int32_t chan, char *numbersStr, bool_t skipNumConvert);

/**
 * @brief 通话中按指定方向播放tone
 * @param chan 通话唯一标识
 * @param tone 播放的tone
 * @param action 操作类型
 * @param playTimes 播放的次数
 * @param direction 播放的方向 
 * @return OK/ERROR
 */
status_t cfmPlayToneWithDirection(int32_t chan, cfmToneType_e tone, cfmPlayFileAction_e action, int32_t playTimes, cfmPlayFileType_e direction);

/**
 * @brief 创建一个groupCallId
 * @return groupCallId
 */
int32_t cfmGroupCallIdCreate();

/**
 * @brief 释放通话的GroupCallId资源
 * @param groupCallId  群组呼叫的id
 * @param chan 通话chan
 */
void  cfmGroupCallIdRelease(int32_t groupCallId, int32_t chan);

/**
 * @brief 设置通话绑定的GroupCallId
 * @param groupCallId  群组呼叫的id
 * @param chan 通话chan
 */
void cfmGroupCallIdSet(int32_t groupCallId, int32_t chan);

/**
 * @brief 获取通话绑定的GroupCallId
 * @param chan 通话chan
 * @return groupCallId
 */
int32_t cfmGroupCallIdGet(int32_t chan);

/**
 * @brief 判断两通话是否是同一个组
 * @param chan1 通话1的chan
 * @param chan2 通话2的chan
 * @return TRUE/FALSE
 */
bool_t cfmCallsAreSameGroup(int32_t chan1, int32_t chan2);

/**
 * @brief 获取指定群组呼叫中已经建立的通话chan
 * @param groupCallId  群组呼叫的id
 * @return 通话的chan
 */
int32_t cfmGroupCallGetEstablishedChan(int32_t groupCallId);

/**
 * @brief 获取群组呼叫中除了指定chan之外已建立的通话chan
 * @param groupCallId  群组呼叫的id
 * @param chan  指定chan
 * @return 通话的chan
 */
int32_t cfmGroupCallGetOtherEstablishedChan(int32_t groupCallId, int32_t chan);


/**
 * @brief 结束群组呼叫中除指定chan以外的其他通话
 * @param groupCallId 群组呼叫的id
 * @param chan 通话的chan
 */
void  cfmGroupCallCloseOtherCall(int32_t groupCallId, int32_t chan);

/**
 * @brief 关闭群组呼叫中的所有通话
 * @param groupCallId 群组呼叫的id
 */
void cfmGroupCallCloseAllCall(int32_t groupCallId);

/**
 * @brief 获取指定群组呼叫中除指定chan之外的active（未结束的）的通话chan
 * @param groupCallId  群组呼叫的id
 * @param chan  指定chan
 * @return 通话的chan
 */
int32_t cfmGroupCallFindOtherActiveChan(int32_t groupCallId, int32_t chan);

/**
 * @brief 组呼存在ivr通话的处理
 * @param chan 通话的chan
 */
void cfmGroupCallIvrChanProcess(int32_t chan);


/**
 * @brief 将组呼除指定通话外的第一路ivr通话取消farMute
 * @param groupCallId  群组呼叫的id
 * @param chan  指定通话的chan
 * @return chan 取消farMute的通话
 */
int32_t cfmGroupCallResumeOtherIvrChan(int32_t groupCallId, int32_t chan);


/**
 * @brief 获取Reboot in Talking配置的值
 * 
 * @return TRUE通话过程中允许重启, FALSE通话过程中不允许重启
 */
bool_t cfmConfigRebootInTalkingGet();

#ifdef __cplusplus
}
#endif

#endif
