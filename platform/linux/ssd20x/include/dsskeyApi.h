/**
 * @file dsskeyApi.h
 * @brief  dssKey模块对外提供的接口和宏定义
 * @author Candy 2015-11-09
 */

#ifndef _DSSKEY_API_H_
#define _DSSKEY_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "dsskeyCommon.h"
#include "dmApi.h"
#include "ulist.h"
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

#ifndef DSS_NUMBER_LEN_MAX
#define DSS_NUMBER_LEN_MAX       E164_LEN_MAX
#endif

#define DSS_UI_NAME_LEN_MAX      64
#define DSS_PARKED_INFO_LEN_MAX  136
#define DSSKEY_FUNCPAGE_CHANGED_REPORT_NAME   "DSSKEY_FUNCPAGE_CHANGED_REPORT_NAME"
#define DSSKEY_SIDEPAGE_CHANGED_REPORT_NAME   "DSSKEY_SIDEPAGE_CHANGED_REPORT_NAME"
#define  DSSKEY_URL_RESULT_EVEVT "DSSKEY_URL_RESULT_EVEVT"

/**
 * @brief 定义 dsskeyConf_t 成员发生改变的位掩码
 */
#define DSSKEY_CONF_TYPE_CHANGED_BIT                    ((uint32_t)1 << 0)
#define DSSKEY_CONF_TITLE_CHANGED_BIT                   ((uint32_t)1 << 1)
#define DSSKEY_CONF_DSSICON_CHANGED_BIT                 ((uint32_t)1 << 2)

/**
 * @brief 公共的 LINE_CHANGED 位掩码，表示以下结构体中的的相关成员发生变化时使用：
 * - dsskeyMemory_t (line)
 * - dsskeyLine_t (line)
 * - dsskeyBlfList_t (line)
 * - dsskeyMulticast_t (line)
 * - dsskeyPtt_t (param memory line)
 * - dsskeyHsClient_t (line)
 * - dsskeySendSms_t (line)
 * - dsskeyNcs_t (line)
 */
#define DSSKEY_CONF_LINE_CHANGED_BIT                    ((uint32_t)1 << 3)
/**
 * @brief 公共的 SUBTYPE_CHANGED 位掩码，表示以下结构体中的相关成员发生变化时使用：
 * - dsskeyMemory_t (subType)
 * - dsskeyHard_t (key)
 * - dsskeyUrl_t (type)
 * - dsskeyBlfList_t (autoType)
 * - dsskeyMulticast_t (codec)
 * - dsskeyActionUrl_t (subType)
 * - dsskeyPtt_t (subType)
 * - dsskeyMediaPlay_t (subtype)
 * - dsskeyNcs_t (subType)
 */
#define DSSKEY_CONF_SUBTYPE_CHANGED_BIT                 ((uint32_t)1 << 4)

/**
 * @brief dsskeyConf_t 中 value 的起始位偏移，如果上面的宏增加，该值也需要增加
 */
#define DSSKEY_CONF_VALUE_BIT_OFFSET 5

/**
 * @brief 定义 dsskeyInfo_u 其他成员的偏移量
 * 注意：如果 DSSKEY_CONF_TYPE_CHANGED_BIT 发生变化，那么下面宏表示的位将不会被设置
 */
#define DSSKEY_CONF_VALUE_CHANGED_OFFSET(bitOffset)     ((uint32_t)1 << (DSSKEY_CONF_VALUE_BIT_OFFSET + (bitOffset)))

/* dsskeyMemory_t 结构体成员改变的宏 */
#define DSSKEY_CONF_MEMORY_NUMBERLIST_CHANGED_BIT       DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)
#define DSSKEY_CONF_MEMORY_PICKUP_CHANGED_BIT           DSSKEY_CONF_VALUE_CHANGED_OFFSET(1)
#define DSSKEY_CONF_MEMORY_MEDIA_CHANGED_BIT            DSSKEY_CONF_VALUE_CHANGED_OFFSET(2)
#define DSSKEY_CONF_MEMORY_PLAYTONE_CHANGED_BIT         DSSKEY_CONF_VALUE_CHANGED_OFFSET(3)
#define DSSKEY_CONF_MEMORY_DISPLAY_CHANGED_BIT          DSSKEY_CONF_VALUE_CHANGED_OFFSET(4)

/* dsskeyHard_t 结构体成员改变的宏 */
#define DSSKEY_CONF_HARD_NUMBER_CHANGED_BIT             DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)

/* dsskeyDtmf_t 结构体成员改变的宏 */
#define DSSKEY_CONF_DTMF_VALUE_CHANGED_BIT              DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)

/* dsskeyUrl_t 结构体成员改变的宏 */
#define DSSKEY_CONF_URL_VALUE_CHANGED_BIT               DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)

/* dsskeyBlfList_t 结构体成员改变的宏 */
#define DSSKEY_CONF_BLFLIST_NUMBER_CHANGED_BIT          DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)
#define DSSKEY_CONF_BLFLIST_EXT_CHANGED_BIT             DSSKEY_CONF_VALUE_CHANGED_OFFSET(1)

/* dsskeyMulticast_t 结构体成员改变的宏 */
#define DSSKEY_CONF_MULTICAST_ADDR_CHANGED_BIT          DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)
#define DSSKEY_CONF_MULTICAST_FILENAME_CHANGED_BIT      DSSKEY_CONF_VALUE_CHANGED_OFFSET(1)
#define DSSKEY_CONF_MULTICAST_LOCALPLAY_CHANGED_BIT     DSSKEY_CONF_VALUE_CHANGED_OFFSET(2)

/* dsskeyUrl_t 结构体 app 改变的宏 */
#define DSSKEY_CONF_APP_VALUE_CHANGED_BIT               DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)

/* dsskeyActionUrl_t 结构体成员改变的宏 */
#define DSSKEY_CONF_ACTIONURL_VALUE_CHANGED_BIT         DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)

/* dsskeyUrl_t 结构体 xml browser 改变的宏 */
#define DSSKEY_CONF_XMLBROWSER_VALUE_CHANGED_BIT        DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)

/* dsskeyMcastListenInfo_t 结构体成员改变的宏 */
#define DSSKEY_CONF_MCASTLISTEN_ADDR_CHANGED_BIT        DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)

/* dsskeyPtt_t 结构体成员改变的宏 */
#define DSSKEY_CONF_PTT_MEMORY_NUMBERLIST_CHANGED_BIT   DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)
#define DSSKEY_CONF_PTT_MEMORY_MEDIA_CHANGED_BIT        DSSKEY_CONF_VALUE_CHANGED_OFFSET(1)
#define DSSKEY_CONF_PTT_MCAST_CODEC_CHANGED_BIT         DSSKEY_CONF_VALUE_CHANGED_OFFSET(2)

/* dsskeyHsClient_t 结构体成员改变的宏 */
#define DSSKEY_CONF_HSCLIENT_NUMBER_CHANGED_BIT         DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)
#define DSSKEY_CONF_HSCLIENT_EXTID_CHANGED_BIT          DSSKEY_CONF_VALUE_CHANGED_OFFSET(1)

/* dsskeyMediaPlay_t 结构体成员改变的宏 */
#define DSSKEY_CONF_MEDIAPLAY_NAME_CHANGED_BIT          DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)

/* dsskeySendSms_t 结构体成员改变的宏 */
#define DSSKEY_CONF_SENDSMS_NUMBER_CHANGED_BIT          DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)

/* dsskeyNcs_t 结构体成员改变的宏 */
#define DSSKEY_CONF_NCS_MEDIA_CHANGED_BIT               DSSKEY_CONF_VALUE_CHANGED_OFFSET(0)
#define DSSKEY_CONF_NCS_CALLNUMBER_CHANGED_BIT          DSSKEY_CONF_VALUE_CHANGED_OFFSET(1)

/******************************** UI 回调注册接口 **********************/

/**
 * @brief dsskey非通话相关的应用类型
 */
typedef enum
{
    DSS_APP_BLF = 0,
    DSS_APP_PRESENCE,
    DSS_APP_CALLPARK,
    DSS_APP_MWI,
    DSS_APP_SMS,
    DSS_APP_DND,
    DSS_APP_HEADSET,
    DSS_APP_POWERLED,
    DSS_APP_BLFLIST,
    DSS_APP_PHONELOCK,
    DSS_APP_AUTOHEADSET,
    DSS_APP_AGENT,
    DSS_APP_ACTIONURL,
    DSS_APP_MCASTLISTEN,
    DSS_APP_DTMF,
    DSS_APP_AFWD,
    DSS_APP_LED_POLL,    
    DSS_APP_HS_CLIENT,
    DSS_APP_AUDIO_PLAY,
    DSS_APP_SIMPLEX_MODE,
    DSS_APP_VISUAL_PARK,
    DSS_APP_MEDIA_PLAY,
}dsskeyAppType_e;

typedef enum
{
    DSS_LINE_REG_FAILED = -2,
    DSS_LINE_REG_UNREGISTER = 0,
    DSS_LINE_REG_SUCESS = 1,
    DSS_LINE_REG_ONGOING = 2,
    /* 为了保持兼容，上面的宏定义值和dsskeyCallStatus_e前几个保持一直 */
    
    DSS_LINE_REG_MAX,
}dsskeyLineStatus_e;

/**
 * @brief 定义的通话点灯状态
 */
typedef enum
{
    /* 关于注册的几个宏定义将要废弃，改用dsskeyLineStatus_e里定义的 */
    DSS_CALL_REG_FAILED = -2,       
    DSS_CALL_REG_UNREGISTER = 0,
    DSS_CALL_REG_SUCESS = 1,
    DSS_CALL_REG_ONGOING = 2,
    /* 为了兼容老的实现，上面的宏定义和值不要改动 */
    DSS_CALL_STATE_IDLE = 5,
    DSS_CALL_STATE_DIALING = 6,
    DSS_CALL_STATE_ONGOING = 7,
    DSS_CALL_STATE_RING = 8,
    DSS_CALL_STATE_TALKING = 9,
    DSS_CALL_STATE_HOLD = 10,
    DSS_CALL_STATE_CALLPARK = 11,
    
    DSS_CALL_STATE_MAX = 12,
    
}dsskeyCallStatus_e;

/**
 * @brief dsskey MemoryKey Blf Type state 
 */
typedef enum
{
    DSS_APP_BLF_INVALID = -1,
    DSS_APP_BLF_IDLE = 0,
    DSS_APP_BLF_RINGING,
    DSS_APP_BLF_TALKING,
    DSS_APP_BLF_FAILED,
    DSS_APP_BLF_SUCCESS,    
    DSS_APP_BLF_ONGOING,
    DSS_APP_BLF_HOLDING,
    DSS_APP_BLF_CALLPARK,   /*broadsoft blfList 订阅的号码有park的通话*/
    DSS_APP_BLF_LIST_CLEAR, /*BLF List清除状态，不需要点灯提示*/
    DSS_APP_BLF_LIST_FINISH,    /* BLF List一次Notify中的所有内容解析完毕事件 */
    DSS_APP_BLF_RESET,      /* blf订阅的服务器重启了，需要重新订阅一次 */
    DSS_APP_BLF_DIALING,
    DSS_APP_BLF_DND,
    DSS_APP_BLF_MAX,
    
}dsskeyBlfStatus_e;

/**
 * @brief dssKey MemoryKey Presence state
 */
typedef enum
{
    DSS_APP_PRESENCE_INVALID = -1,
    DSS_APP_PRESENCE_OFFLINE = 0,
    DSS_APP_PRESENCE_ONLINE,
    DSS_APP_PRESENCE_TALKING,
    DSS_APP_PRESENCE_RINGING,
    DSS_APP_PRESENCE_FAILED,
    DSS_APP_PRESENCE_ONGOING,
    DSS_APP_PRESENCE_MAX,
    
}dsskeyPresenceStatus_e;

/**
 * @brief SCA状态定义
 */
typedef enum
{
    DSSKEY_SCA_STATE_ERROR = -1,
    DSSKEY_SCA_STATE_IDLE = 0,
    DSSKEY_SCA_STATE_SEIZED = 1,
    DSSKEY_SCA_STATE_PROGRESSING = 2,   /*outgoing call*/
    DSSKEY_SCA_STATE_ALERTING = 3,      /*incomming call*/
    DSSKEY_SCA_STATE_ACTIVE = 4,        /*talking*/
    DSSKEY_SCA_STATE_HELD = 5,          /*hold*/
    DSSKEY_SCA_STATE_HELD_PRIVATE = 6,  /*private hold*/
    DSSKEY_SCA_STATE_BRIDGE_ACTIVE = 7, /*barge in*/
    DSSKEY_SCA_STATE_BRIDGE_HELD = 8,   /*All Client Hold bridge*/
    
}dsskeyScaStatus_e;

/**
 * @brief mwi 点灯定义的状态
 */
typedef enum
{
    DSS_APP_MWI_DEFAULT = 0,
    DSS_APP_MWI_NEW,
    
}dsskeyMwiStatus_e;


typedef enum
{
    DSS_KEY_SMS_DEFAULT = 0,
    DSS_KEY_SMS_NEW,
    
}dsskeySmsStatus_e;

/*dnd status*/
typedef enum
{
    DSS_KEY_DND_OFF = 0,
    DSS_KEY_DND_ON,
    
}dsskeyDndStatus_e;

/*phone lock status*/
typedef enum
{
    DSS_PHONE_LOCK_OFF = 0,
    DSS_PHONE_LOCK_ON,
    
}dsskeyPhoneLockStatus_e;

/*电源灯的状态*/
typedef enum
{
    DSS_POWERLED_INVALID = -1,
    DSS_POWERLED_OFF = 0,
    DSS_POWERLED_ON = 1,
    DSS_POWERLED_BLINK_FAST = 2,
    DSS_POWERLED_BLINK_SLOW = 3,
    
}dsskeyPowerLedStatus_e;

/**
 * @brief 耳机点灯定义的状态
 */
typedef enum
{
    DSS_KEY_HEADSET_OFF = 0,
    DSS_KEY_HEADSET_ON,
    
}dsskeyHeadsetStatus_e;

/**
 * @brief 组播监听点灯定义的状态
 */
typedef enum
{
    DSS_KEY_MCAST_LISTEN_IDLE = 0,
    DSS_KEY_MCAST_LISTEN_RTP,    
}dsskeyMcastListenStatus_e;

/**
 * @brief 自动耳机模式点灯定义的状态
 */
typedef enum
{
    DSS_KEY_AUTOHEADSET_OFF = 0,
    DSS_KEY_AUTOHEADSET_ON,
    
}dsskeyAutoHeadsetStatus_e;

/**
 * @brief dtmf的状态
 */
typedef enum
{
    DSS_KEY_DTMF_START = 0,
    DSS_KEY_DTMF_STOP,    
}dsskeyDtmfStatus_e;

/**
 * @brief Afwd的状态
 */
typedef enum
{
    DSS_KEY_AFWD_OFF = 0,
    DSS_KEY_AFWD_ON,    
    DSS_KEY_AFWD_TIP,
}dsskeyAfwdStatus_e;

/**
 * @brief agent的状态
 */
typedef enum
{
    DSS_KEY_AGENT_ERROR = -1,
    DSS_KEY_AGENT_LOGOFF = 0,
    DSS_KEY_AGENT_UNAVAILABLE = 1,
    DSS_KEY_AGENT_LOGON  = 2,
    DSS_KEY_AGENT_ON_OFF = 3, /*下面这些是agent logon之后的子状态*/
    DSS_KEY_AGENT_ON_UNAVAILABLE = 4,
    DSS_KEY_AGENT_ON_AVAILABLE = 5,
    DSS_KEY_AGENT_ON_WRAPUP = 6,
    
}dsskeyAgentStatus_e;


/**
 * @brief simplex mode的状态
 */
typedef enum
{
    DSS_SIMPLEX_MODE_OFF = 0,
    DSS_SIMPLEX_MODE_IDLE,      /**< @brief 没有使用simplex mode按键或非Talking时按下simplex mode按键*/
    DSS_SIMPLEX_MODE_USING ,    /**< @brief 通话处于Talking时按下simplex mode按键*/
}dsskeySimplexModeStatus_e;

/**
 * @brief actionUrl的结果
 */
typedef enum
{
    DSS_ACTIONURL_RESULT_IDEL = 0,
    DSS_ACTIONURL_RESULT_OK = 1,
    DSS_ACTIONURL_RESULT_ERROR = 2,
    
}dsskeyActionUrlResult_e;

/**
 * @brief audio play的状态
 */
typedef enum
{
    DSS_KEY_AUDIO_PLAY_RUNNING = 0,
    DSS_KEY_AUDIO_PLAY_STOPPED,
}dsskeyAudioPlayStatus_e;

/**
 * @brief media play的状态
 */
typedef enum
{
    DSS_KEY_MEDIA_PLAY_INVALID = -1,
    DSS_KEY_MEDIA_PLAY_RUNNING = 0,
    DSS_KEY_MEDIA_PLAY_STOPPED,
}dsskeyMediaPlayStatus_e;

/**
 * @brief dsskey点灯的类型
 */
typedef enum
{
    DSS_LED_INVALID = 0,
    DSS_LED_CALL = 1,
    DSS_LED_BLF,
    DSS_LED_PRESENCE,
    DSS_LED_CALLPARK,
    DSS_LED_SMS,
    DSS_LED_MWI,
    DSS_LED_DND,
    DSS_LED_HEADSET,
    DSS_LED_POWER,
    DSS_LED_SCA_LOCAL,
    DSS_LED_SCA_REMOTE,
    DSS_LED_PHONELOCK,
    DSS_LED_AUTOHEADSET,
    DSS_LED_AGENTSTATE,
    DSS_LED_ACTIONURL,
    DSS_LED_LINE,
    DSS_LED_MCASTLISTEN,
    DSS_LED_DTMF,
    DSS_LED_AFWD,
    DSS_LED_HS_CLIENT,
    DSS_LED_AUDIO_PLAY,
    DSS_LED_SIMPLEX_MODE,
    DSS_LED_VISUAL_CALLPARK,
    DSS_LED_MEDIA_PLAY,
    DSS_LED_MAX,
}dsskeyLedType_e;

typedef enum
{
    DSS_DISPLAY_PICKUP,
    DSS_CENCEL_PICKUP,
}dsskeyDisplayType_e;

typedef union
{
    dsskeyCallStatus_e call;
    dsskeyBlfStatus_e blf;
    dsskeyPresenceStatus_e presence;
    dsskeyCallParkStatus_e callPark;
    dsskeyMwiStatus_e mwi;
    dsskeySmsStatus_e sms;
    dsskeyDndStatus_e dnd;
    dsskeyHeadsetStatus_e headset;
    dsskeyPowerLedStatus_e powerled; /*电源灯的状态*/
    dsskeyScaStatus_e shareLine;
    dsskeyAfwdStatus_e afwd;
    dsskeyVisualCallParkStatus_e visualCallPark;
}dsskeyLedStatus_u;

/**
 * @brief blf 子类型的结构体
 */
typedef struct
{
    dssLineId line;
    char number[DSS_NUMBER_LEN_MAX];    /*号码线路暂时未上报，因为有按键索引，UI可以从配置取*/
    char name[DSS_NAME_LEN_MAX];        /* blf list会带有name信息，要设置到dsskey上显示 */
    dsskeyBlfStatus_e status;
    dsskeyBlfStatus_e realStatus;
    int32_t allStatus;
    char ext[DSS_NUMBER_LEN_MAX];       /*broadsoft BLFList 携带的分机号*/
    char parkedInfo[DSS_PARKED_INFO_LEN_MAX];
    dssParkedInfo_t dssParkInfo;
    dssPickUpInfo_t pickUpInfo;
}dsskeyAppBlf_t;

/**
 * @brief dtmf 子类型的结构体
 */
typedef struct
{
    char value[VALUE_LEN_MAX];
    int32_t state;
}dsskeyAppDtmf_t;

/**
 * @brief presence子类型的结构体定义
 */
typedef struct
{
    dssLineId line;
    char number[DSS_NUMBER_LEN_MAX]; /*号码线路暂时未上报，因为有按键索引，UI可以从配置取*/
    dsskeyPresenceStatus_e status;
    
}dsskeyAppPresence_t;

/**
 * @brief mwi, sms 相关的结构体定义
 */
typedef struct
{
    dssLineId line;
    dsskeyMwiStatus_e unRead;  /*上报是否有未读语音留言*/
    
}dsskeyAppMwi_t;

/**
 * @brief mwi, sms 相关的结构体定义
 */
typedef struct
{
    dssLineId line;
    dsskeySmsStatus_e unRead;  /*上报是否有未读短信息*/
    
}dsskeyAppSms_t;

typedef struct
{
    int32_t line;
    int32_t type;  /*0表示memoryKey类型的callPark, 1表示线路类型的callPark*/
    dsskeyCallParkStatus_e status;
    
}dsskeyAppCallPark_t;

/**
 * @brief Afwd 子类型的结构体
 */
typedef struct
{
    int32_t line;
    char number[VALUE_LEN_MAX];
    dsskeyAfwdStatus_e state;
}dsskeyAppAfwd_t;

/**
 * @brief LedPoll 子类型的结构体
 */
typedef struct
{
    int32_t keyIndex;
}dsskeyAppLedPoll_t;

typedef enum
{
    DSSKEY_HS_CLIENT_UNREGISTERED = 0,
    DSSKEY_HS_CLIENT_REGISTERED,
    DSSKEY_HS_CLIENT_IDLE,
    DSSKEY_HS_CLIENT_OUTGOING,
    DSSKEY_HS_CLIENT_INCOMING,
    DSSKEY_HS_CLIENT_ESTABLISHED,
}dsskeyHsClientStatus_e;

typedef struct
{
    int32_t extId;
    int32_t line;
    dsskeyHsClientStatus_e status;
    char name[DSS_NAME_LEN_MAX];
    char localNum[DSS_NUMBER_LEN_MAX];
    char remoteNum[DSS_NUMBER_LEN_MAX];
}dsskeyHsClientInfo_t;


/**
 * @brief 应用状态发生变化时上报的结构体类型
 */
typedef struct
{
    dsskeyAppType_e type;
    union
    {
        dsskeyAppBlf_t blf;              /*上报BLF或者blflist的状态*/
        dsskeyAppPresence_t presence;    /*上报presence的状态*/
        dsskeyAppCallPark_t park;        /*上报callPark的状态*/
        dsskeyAppMwi_t mwi;              /*上报未读MWI的状态*/
        dsskeyAppSms_t sms;              /*上报短信息的状态*/
        dsskeyDndStatus_e dnd;           /*上报DND的状态*/
        dsskeyHeadsetStatus_e headset;   /*上报耳机键的状态*/
        dsskeyPowerLedStatus_e powerled; /*电源灯的状态*/
        dsskeyPhoneLockStatus_e phoneLock; /*话机上锁*/
        dsskeyAutoHeadsetStatus_e autoHead; /*自动耳机模式*/
        dsskeyAgentStatus_e agentState;     /*agent状态*/
        dsskeyActionUrlResult_e actionUrl;   /*执行actionUrl的结果*/
        dsskeyMcastListenStatus_e mcastListenState;      /*上报MCAST Listerning的状态*/
        dsskeyAppDtmf_t dtmf;              /*上报dtmf的状态*/
        dsskeyAppAfwd_t afwd;              /*上报afwd的状态*/
        dsskeyAppLedPoll_t ledPoll;        /*上报ledPoll*/
        dsskeyHsClientInfo_t hsClient;
        dsskeyAudioPlayStatus_e audioPlay;       /* 上报audioPlay */
        dsskeySimplexModeStatus_e simplexMode;
        dsskeyVisualCallParkStatus_e visualCallPark;
        dsskeyMediaPlayStatus_e mediaPlay;       /* 上报mediaPlay */
    }u;

    dmLedCtl_e ledCmd;      /* 平台赋予按键当前状态下的led显示模式:常亮、灭、闪烁等 */
    dmLedColor_e ledColor;  /* 平台赋予按键当前状态下的led显示颜色:绿色、红色等 */
}dssAppChangedEvent_t;

/**
 * @brief SCA 相关信息
 */
typedef struct
{
    int32_t line;
    int32_t index;
    dsskeyScaStatus_e status;
    bool_t isLocal;     /* sca状态是local还是remote, TRUE:Local FALSE:Remote */
}dsskeyScaInfo_t;

/**
 * @brief lineSeize状态变化通知
 */
typedef struct
{
    int32_t line;
    int32_t appearanceId;
    int32_t dialingCallId;
    int32_t status; /*0:terminated 1:ongoing 2:active*/
    
}dssKeyLineSeizeEvent_t;

typedef struct
{
    dsskeyCallStatus_e status;
    dmLedCtl_e ledCtl;
    dmLedColor_e ledColor;
}dsskeyCallStateInfo_t;

typedef struct
{
    dsskeyLineStatus_e status;
    dmLedCtl_e ledCtl;
    dmLedColor_e ledColor;
}dsskeyLineStateInfo_t;

/*虽然这个回调函数没有用到，但是这个函数的第二个参数太大，需要修改，如果确认没有用到，需要去掉*/
typedef status_t (*dsskeyKeyStateChangedCb)(int32_t keyIndex, dssAppChangedEvent_t *appChanged);
typedef status_t (*dsskeyKeyEditProcessCb)(int32_t keyIndex);
typedef status_t (*dsskeyUrlProcessCb)(int32_t keyIndex, char *url);
typedef status_t (*dsskeyAppProcessCb)(int32_t keyIndex, char *app);
typedef status_t (*dsskeyLdapProcessCb)(int32_t keyIndex, int32_t ldapIndex);
typedef status_t (*dsskeyCallStateChangedCb)(int32_t keyIndex, dsskeyCallStatus_e status);
typedef status_t (*dsskeyLineRegInfoProcessCb)(int32_t keyIndex, int32_t line);
typedef status_t (*dsskeyScaInfoProcessCb)(int32_t keyIndex, dsskeyScaInfo_t *scaInfo);
typedef status_t (*dsskeyXmlPbProcessCb)(int32_t keyIndex, int32_t xmlIndex);
typedef status_t (*dsskeyBwPbProcessCb)(int32_t keyIndex, int32_t bwIndex);
typedef status_t (*dsskeyXmlBrowserProcessCb)(int32_t keyIndex, char *url);
typedef status_t (*dsskeyLineRegStateChangedCb)(int32_t keyIndex, dsskeyLineStatus_e status);
typedef status_t (*dsskeyDisplayCb)(int32_t keyIndex, dsskeyDisplayType_e type, void *param);
typedef status_t (*dsskeyNcsHandlleProcessCb)(int32_t keyIndex, dsskeyNcsSubType_e type, char *value);
typedef status_t (*dsskeyNcsLongPressHandleProcessCb)(int32_t keyIndex, dsskeyNcsSubType_e type, char *value);

typedef void (*dsskeyConfigChangePtr)(int32_t keyIndex, uint32_t dsskeyConfigChange);

typedef struct 
{
    char moduleName[DSS_UI_NAME_LEN_MAX];

    dsskeyCallStateChangedCb onCallStateChanged;  /**<上报绑定的通话状态发生变化*/
    dsskeyKeyStateChangedCb onKeyStateChanged;   /**<上报UI按键状态发生变化*/
    dsskeyKeyEditProcessCb  onKeyEditProcess;    /**<上报按键让UI去编辑*/
    dsskeyUrlProcessCb onUrlProcess;             /**<上报UI处理Url按键*/
    dsskeyAppProcessCb onApplicationProcess;     /**<上报UI处理App按键*/
    dsskeyLdapProcessCb onLdapProcess;           /**<上报UI处理Ldap按键*/
    dsskeyLineRegInfoProcessCb onLineRegInfo;    /**<上报UI显示line键的注册状态*/
    dsskeyScaInfoProcessCb onScaChangedInfo;     /**<上报shareCallApprence相关信息*/
    dsskeyXmlPbProcessCb onXmlPbProcess;         /**<上报UI访问xml电话本*/
    dsskeyBwPbProcessCb onBwPbProcess;           /**<上报UI访问broadsoft contacts*/
    dsskeyXmlBrowserProcessCb onXmlBrowserProcess; /**<上报UI处理XML Browser按键, 解析失败需处理返回值，弹框提示*/
    dsskeyLineRegStateChangedCb onLineRegChanged;/* 上报line注册状态改变 */
    dsskeyDisplayCb onDisplay;                    /* 上报UI需显示的信息 */
    dsskeyNcsHandlleProcessCb onNcsProcessCb;     /* 上报产品需要处理Ncs类型的按键 */

    dsskeyNcsLongPressHandleProcessCb onLongPressNcsProcessCb; /* 上报产品处理ncs类型按键的长按事件 */
}dsskeyUiCbRegistry_t;


/**
 * @brief 其他UI模块注册到dsskey模块的接口，dsskey提供按键信息上报给UI
 * @param cbRegistry 注册回调参数
 * @return OK/ERROR
 */
status_t dsskeyUiCallBackRegister(dsskeyUiCbRegistry_t *cbRegistry);

/**
 * @brief 其他UI模块取消注册到dsskey模块的接口
 * @param 注册时填写的注册名
 * @return OK/ERROR
 */
status_t dsskeyUiCallBackUnRegister(const char *moduleName);

/*************************** 对外提供的联系人查询接口 ********************************/

/**
 * @brief dsskey对外提供联系人查询功能
 * @param line 线路
 * @param dssNumber 号码
 * @param dssName 获取到的dsskey配置的名字
 * @param maxLen dssName参数的长度
 * @param chan 通话的chan
 * @return OK/ERROR
 */
status_t dsskeyGetContactName(dssLineId line, char *dssNumber, char *dssName, int32_t maxLen, int32_t chan);


/******************** 初始化、取消初始化相关的接口  ***********************/

/**
 * @brief dssKey模块的初始化函数
 * @param 无
 * @return 无
 */
void dsskeyModuleInit();

/**
 * @brief dssKey模块的取消初始化函数
 * @param 无
 * @return 无
 */
void dsskeyModuleUnInit();

/**
 * @brief dssKey模块提供对外接口，用于获取dsskey指定led类型特定状态下的led颜色值
 * @param ledType Dsskey定义的应用的led类型
 * @param appStatus 特定应用的指定状态，例如: DSS_APP_BLF_RINGING
 * @return DM_LED_COLOR_INVALID:表示获取失败，否则返回DM定义的颜色值
 */
dmLedColor_e dsskeyLedColorGetByAppStatus(dsskeyLedType_e ledType, int32_t appStatus);

/**
 * @brief dssKey模块提供对外接口，用于获取dsskey指定led类型特定状态下的led显示方式
 * @param ledType Dsskey定义的应用的led类型
 * @param appStatus 特定应用的指定状态，例如: DSS_APP_BLF_RINGING
 * @return DM_LED_CTL_INVALID:表示获取失败，否则返回DM定义的led显示方式(DM_LED_CTL_ON/DM_LED_CTL_OFF...)
 */
dmLedCtl_e dsskeyLedCtlGetByAppStatus(dsskeyLedType_e ledType, int32_t appStatus);

/**
 * @brief dssKey模块提供对外接口，用于抢接订阅号码的来电
 * @param pickUpInfo 抢接信息
 * @return OK/ERROR
 */
status_t dsskeyCallActionPickUp(dssPickUpInfo_t *pickUpInfo);

/**
* @brief 查看指定index和id的dssKey url是否处于忙碌状态
* @param id 
* @return 成功:keyIndex 失败:-1
*/
int32_t dsskeyUrlBusyIndexInfoExist(int32_t id);

/**
* @brief 设置指定index和id的dssKey url处于忙碌状态
* @param index dsskey索引
* @param id id号
* @return 无
*/
void dsskeyUrlBusyIndexInfoAdd(int32_t index, int32_t id);

/**
* @brief 设置指定index和id的dssKey url处于空闲状态
* @param index dsskey索引
* @param id id号，为-1时表示任意id
* @return 无
*/
void dsskeyUrlBusyIndexInfoDel(int32_t index, int32_t id);

/**
 * @brief 获取dsskey子类型url的类型
 * @param keyIndex 按键索引
 * @return url的类型
 */
dsskeyUrlType_e dsskeyInfoUrlGetType(int32_t keyIndex);

status_t dsskeyHsClientInfoGet(int32_t keyIndex, dsskeyHsClientInfo_t *hsClientInfo);


/**
 * @brief 通过chan获取chan绑定的按键索引
 * @param chan 通话的chan
 * @return 按键索引
 */
int32_t dsskeyInfoKeyIndexGetByChan(dssChanId chan);


/**
 * @brief 产品注册回调函数，sidekey softkey dsskey hardline exkey 配置修改成功后需要处理的操作
 * @param 需要注册的回调函数
 */
void dsskeyConfigChangeCbReg(dsskeyConfigChangePtr func);

/**
 * @brief 检查 dsskey 成员是否发生了改变
 * @param 需要检查的标志位
 * @param 位掩码
 * @return TRUE/FALSE
 */
bool_t dsskeyConfChanged(uint32_t changedBits, uint32_t memberMask);

typedef struct
{
    char *name;
    char *originalNum; /**<原号码*/
    char *number; /**<新号码*/
}dsskeySpeedDialInfo_t;

typedef struct
{
    char *originalName; /**<原名字*/
    char *originalStreamUrl; /**<原rtsp地址*/
    char *name; /**<新名字*/
    char *streamUrl; /**<新rtsp地址*/
}dsskeyIpCameraInfo_t;

/**
 * @brief 升级memory类型速拨键
 * @param speedDialInfoList dsskeySpeedDialInfo_t列表
 * @return OK/ERROR
 */
status_t dsskeyUpdateMemorySpeedDial(ulist_t *speedDialInfoList);

/**
 * @brief 升级url类型ip camera键
 * @param ipCameraInfoList dsskeyIpCameraInfo_t列表
 * @return OK/ERROR
 */
status_t dsskeyUpdateUrlIpCamera(ulist_t *ipCameraInfoList);

typedef struct
{
    dsskeyUrlType_e urlType;
    char *oldName;
    char *oldValue;
    char *newName;
    char *newValue;
}dsskeyUrlKeyParam_t;

status_t dsskeyUpdateUrlKey(ulist_t *dsskeyUrlKeyParamList);

#ifdef __cplusplus
}
#endif

#endif

