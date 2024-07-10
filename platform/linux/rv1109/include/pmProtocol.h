/**
 * @file pmProtocol.h
 * @brief pm模块协议和线路管理
 * @author Candy 2015-07-27
 */
 
#ifndef _PM_PROTOCOL_H_
#define _PM_PROTOCOL_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif


/* DTMF 0~9 *(10) #(11) A~D(12~15) Flash(16) */
#define PM_INFO_HOOK_FLASH      16  /* flash键转换为sipInfo通知服务器的信令 */

/* 保留后续扩展，自定义的从下面开始 */
#define PM_INFO_RECORD_ON       128     /* 避免和字母冲突，从128开始 */
#define PM_INFO_RECORD_OFF      129


#define PM_INVALID_LINE         -2
#define PM_AUTO_LINE            -1
#define PM_AUTO_LINE_NAME       "AUTO"
#define PM_DIAL_PEER_NAME       "DIALPEER"

/*协议宏定义*/
typedef enum
{
    NONE_PROTOCOL = 0,
    H323_PROTOCOL = 1,
    SIP_PROTOCOL = 2,
    LIFELINE_PROTOCOL = 3,
    IAX2_PROTOCOL = 4,
    MCAST_PROTOCOL = 6,
    RTSP_PROTOCOL = 7,
    BT_PROTOCOL = 8,
    INOVANCE_PRIVATE_PROTOCOL = 9, //汇川路由器私有协议
    VOLTE_PROTOCOL = 10,    
}pmProtocolType_e;

/*注册状态宏定义*/
#define REGISTER_FAILED  (-1)
#define REGISTER_UNREGISTER 0
#define REGISTER_SUCESS  1
#define REGISTER_ONGOING 2

/*注册失败原因*/
#define REGISTER_UNAPPLIED     0  
#define REGISTER_WAIT_STUN     1
#define REGISTER_STARTING      2
#define REGISTER_TRYING        100
#define REGISTER_REGISTERED    200
#define REGISTER_403           403

#define REGISTER_BAD_SERVER    (-1)
#define REGISTER_SYSTEM_ERROR  (-5)
#define REGISTER_TIMEOUT       (-60)
#define REGISTER_PORT_BIND_ERR (-101)
#define REGISTER_NET_NOT_AVAILABLE  (-102)

#define PM_PROTOCOL_LOGNAME   "pmProtocol"

#define PM_MAX_PROTOCOL_PREFIX_LEN  16

#ifndef PM_MAX_NUMBER_LEN
#define PM_MAX_NUMBER_LEN  64
#endif

#ifndef PM_MAX_NAME_LEN 
#define PM_MAX_NAME_LEN   64
#endif



#define PM_REGISTER_STATE_EVENT_NAME  "PM_REGISTER_STATE_EVENT_NAME"
#define PM_SIP_HS_CALL_NUM_CHANGED_EVENT    "PM_SIP_HS_CALL_NUM_CHANGED_EVENT"

typedef enum
{
    PM_MCAST_TYPE_CONFIG = 0,
    PM_MCAST_TYPE_DYNAMIC,
    PM_MCAST_TYPE_LISTEN,
    PM_MCAST_TYPE_RELAY,

    PM_MCAST_TYPE_MAX,  /* 总是最后一个 */
}pmMcastType_e;

/* vcore和组播交互的xml关键字定义 */
typedef enum
{
    PM_MCAST_KEY_ROOT = 0,  /* 组播的根节点描述名称 */
    PM_MCAST_KEY_TYPE,      /* 组播的类型，数值，由pm定义 */
    PM_MCAST_KEY_PRIORITY,  /* 组播优先级，数字 */
    PM_MCAST_KEY_CHANNEL,   /* 组播频道，数字 */
    PM_MCAST_KEY_LOCAL,     /* relay组播的本地信息 */
    PM_MCAST_KEY_REMOTE,    /* relay组播的远端信息 */
    PM_MCAST_KEY_RTP_PORT,  /* relay组播的本地/远端rtp端口，数值 */
    PM_MCAST_KEY_RTCP_PORT, /* relay组播的本地/远端rtcp端口，数值 */
    PM_MCAST_KEY_HOST,      /* relay组播的远端地址，字符串 */
}pmMcastXmlKey_e;

typedef enum
{
    PM_INFO_STUN_NAT = 0,
    PM_INFO_REGISTER,
    PM_INFO_CALL_PEER_URI,
    PM_INFO_CALL_INFO,
}pmInfoType_e;

/* 媒体数据传输处理方式 */
typedef enum
{
    PM_MEDIA_PROC_RTP = 0,      /* 媒体传输采用rtp协议, 由dsp接收和发送RTP, 协议不需要特殊处理 */
    PM_MEDIA_PROC_DSP_FILTER,   /* 协议自己处理媒体数据, 并通过自定义dsp filter方式和dsp配合完成媒体处理 */
    PM_MEDIA_PROC_DSP_FILTER_SHARED,    /* 采用dsp filter方式, 但是所有stream共享一个服务器stream; 只需要且只能有一个mm stream和服务器stream进行收发媒体数据 */
}pmMediaProcType_e;

/* 协议支持的媒体传输处理方式 */
typedef enum
{
    PM_PROTO_CUSTOM_MEDIA_PROC_NONE = 0,     /* 协议无特殊的媒体处理机制, 采用标准的rtp方式传输媒体数据 */
    PM_PROTO_CUSTOM_MEDIA_PROC_ALL,      /* 协议采用特殊的媒体处理机制, 且整个协议采用一种处理机制 */
    PM_PROTO_CUSTOM_MEDIA_PROC_BY_LINE,  /* 协议采用特殊的媒体处理机制, 每条线路可以使用不同的处理机制 */
}pmProtoCustomMediaProcMode_e;

typedef struct
{
    bool_t enable;      /* true/false */
}pmCtlParam_t;

typedef enum
{
    PM_CTL_CALL = 0,    /* 特定线路上是否允许指定号码的来电 */
}pmCtlType_e;


typedef struct
{
    pmProtocolType_e protocol;      /* 协议类型(SIP/IAX2...) */
    int32_t line;   /* 对于vcore是外线值，对于协议是线路索引0~N */
    char *number;
    int32_t expires;
    int32_t periodic;
    char *event;
    char *accept;
    char *mime;
    char *body;
    char *callInfo;
}pmSubscribe_t;

typedef struct
{
    pmProtocolType_e protocol;      /* 协议类型(SIP/IAX2...) */    
    int32_t line;
    char *number;
    char *event;
    char *accept;
}pmUnsubscribe_t;

typedef struct
{
    pmProtocolType_e protocol;      /* 协议类型(SIP/IAX2...) */    
    int32_t line;   /* instance:0~N */
    char *number;
    char *event;
    char *contentType;
    char *body;
}pmNotify_t;

/* 协议上的info消息参数定义 */
typedef struct
{
    int32_t line;   /* 对于vcore是外线值，对于协议是线路索引0~N */
    char *number;
    char *contentType;
    char *body;
}pmInfo_t;

/* 平台获取协议相关信息(information)的参数定义 */
typedef union
{
    struct
    {
        bool_t natStatus;
    }stun;

    struct
    {
        int32_t instance;
        int32_t status;
        int32_t subState;
    }reg;

    struct
    {
        void *protocolHandle;
        char *uri;
        void *info;
    }peer;
    
}pmInfoParam_t;


typedef status_t (*pmInviteRequestFunc)(int32_t, char*);
typedef status_t (*pmInstanceRegisterFunc)(int32_t, int32_t);
typedef status_t (*pmMessageSendFunc)(int32_t, char *, char *, char *, int32_t);
typedef status_t (*pmPublishSendFunc)(int32_t, char *, char *, char *);
typedef status_t (*pmSubscribeSendFunc)(pmSubscribe_t *param);
typedef status_t (*pmUnsubscribeFunc)(pmUnsubscribe_t *param);
typedef status_t (*pmCallRequestFunc)(void *, void *);
typedef status_t (*pmInfoGetFunc)(pmInfoType_e, pmInfoParam_t *);
typedef status_t (*pmSendInfoFunc)(pmInfo_t *);
typedef status_t (*pmCtlFunc)(int32_t, char *, pmCtlType_e, pmCtlParam_t *);
typedef status_t (*pmNotifyFunc)(pmNotify_t *param);

typedef void *(*pmCreatHandleFunc)(int32_t);
typedef void (*pmReleaseHandleFunc)(void *);
typedef void *(*pmDupHandleFunc)(void *);
typedef void (*pmBindCmChanFunc)(void *, int32_t);


#if 0
typedef status_t (*pmGetInformation)(pmInfoType_e, pmInfoParam_t *);
#endif


/*协议回调函数*/
typedef struct
{
    pmInstanceRegisterFunc registerFunc;
    pmSubscribeSendFunc subscribe;
    pmUnsubscribeFunc unsubscribe;
    pmMessageSendFunc message;
    pmPublishSendFunc publish;
    pmInfoGetFunc info;     /* 协议保存的相关信息获取接口 */
    pmSendInfoFunc sendInfo;    /* 协议上的一种消息类型info的发送，通知协议发送info消息给远端 */
    pmInviteRequestFunc invite;
    pmCtlFunc ctl;
    pmNotifyFunc notify;
    
//    pmBindCmChanFunc bindCmChan;
    pmCreatHandleFunc createHandle;
    pmReleaseHandleFunc releaseHandle;
    pmDupHandleFunc dupHandle;

    
    pmCallRequestFunc makeCall;
    pmCallRequestFunc closeCall;
    pmCallRequestFunc updateCall;
    pmCallRequestFunc transferCall;
    pmCallRequestFunc forwardCall;
    pmCallRequestFunc attendTranser;
    pmCallRequestFunc acceptCall;
    pmCallRequestFunc answerCall;
    pmCallRequestFunc confirmResponse;

    pmCallRequestFunc cancelUpdate;
    pmCallRequestFunc rejectUpdate;
    pmCallRequestFunc holdOn;
    pmCallRequestFunc holdOff;
    pmCallRequestFunc sendDtmf;
    pmCallRequestFunc sendIntraFrame;
    pmCallRequestFunc serviceControl;   /* 通话上的特殊服务; 例如: escalate、trace、dispostion */
    
}pmProtocolFuncSet_t;

/*注册状态发送变化时，上报的结构体*/
typedef struct
{
    int32_t line;        /*线路, 外线值*/
    int32_t state;       /*状态*/
    int32_t subState;   /*注册失败原因*/

}pmRegisterState_t;


/*协议管理的结构体*/
typedef struct
{
    char prefix[PM_MAX_PROTOCOL_PREFIX_LEN];   /*协议前缀*/
    pmProtocolType_e protocol;      /* 协议类型(SIP/IAX2...) */
    int32_t numbers;                /* 线路数目 */
    int32_t supportP2p;             /* 是否支持点到点 */
    pmProtoCustomMediaProcMode_e mediaProcessMode;  /* 协议采用的媒体处理模式 */
    pmMediaProcType_e mediaProcessType;     /* 协议采用的媒体处理机制 */
    pmProtocolFuncSet_t funcs;      /* 协议的回调函数 */
}pmProtocolInfo_t;

/*线路管理的结构体*/
typedef struct
{
    int32_t protocol;    /*协议名， 属于何种协议*/
    int32_t instance;    /*协议实例索引，协议线，从0开始(默认0表示协议的dialpeer)*/
    int32_t state;       /*状态*/
    int32_t subState;   /*注册失败原因*/
}pmLineInfo_t;


/**
 * @brief PM模块协议管理模块初始化
 * @param 无
 * @return OK/ERROR  
 */
status_t pmProtocolModuleInit();

/**
 * @brief PM模块协议管理模块注销接口
 * @param 无
 * @return 无
 */
void pmProtocolModuleUninit();


/**
 * @brief 添加协议到协议列表，协议相关信息统一由协议列表pmProtocolList维护
 * @param protocolInfo 协议注册时提供的相关协议信息
 * @return OK/ERROR
 */
status_t pmAddProtocol(pmProtocolInfo_t *protocolInfo);



/**
 * @brief 获取系统支持的协议的数目
 * @param 无
 * @return 支持的协议的数目
 */
int32_t pmGetProtocolNumbers();


/**
 * @brief 检查系统是否支持某协议
 * @param protocol 协议名
 * @return TRUE/FALSE
 */
bool_t pmValidateProtocol(pmProtocolType_e protocol);


/**
 * @brief 根据线路判断是何种协议
 * @param line 线路
 * @return 返回协议类型
 */
pmProtocolType_e pmGetProtocolbyLine(int32_t line);


/**
 * @brief 通过协议获取协议前缀
 * @param protocol 协议
 * @param prefix 获取到的协议前缀
 * @param prefix_len 字符串的长度
 * @return OK/ERROR
 */
status_t pmGetProtocolPrefixbyProtocol(pmProtocolType_e protocol, char *prefix, int32_t prefix_len);


/**
 * @brief 通过线路获取协议前缀
 * 先根据线路获取协议，再根据协议获取协议前缀.
 * @param line 线路
 * @param prefix 前缀
 * @return OK/ERROR
 */
status_t pmGetProtocolPrefixbyLine(int32_t line, char *prefix, int32_t prefix_len);

/**
 * @brief 获取协议支持的线路数目
 * @param protocol 协议
 * @return 获取到的协议支持的线路数目
 */
int32_t pmGetProtocolTotalInstances(pmProtocolType_e protocol);


/**
 * @brief 根据协议获取协议相关的回调函数集
 * @param protocol 协议
 * @return 回调函数集
 */
pmProtocolFuncSet_t *pmGetProtocolFuncSetsByProtocol(pmProtocolType_e protocol);

/**
 * @brief 根据线路获取协议相关的回调函数集
 * @param line 线路
 * @return 回调函数集
 */
pmProtocolFuncSet_t *pmGetProtocolFuncSetsByLine(int32_t line);

/**
 * @brief 获取系统支持的总的线路数目
 * @param 无
 * @return 返回获取到的系统支持的总的线路数目
 */
int32_t pmGetTotalLines();


/**
 * @brief 获取第index个是何种协议
 * @param index 索引，这个索引是从1开始的
 * @return 返回协议类型
 */
pmProtocolType_e pmGetProtocolbyIndex(int32_t index);


/**
 * @brief 验证是否支持某一种应用
 * @param protocol 协议
 * @param application 应用名
 * @return TRUE/FALSE
 */
bool_t pmValidateApplicationbyProtocol(pmProtocolType_e prototol, int32_t application);


/**
 * @brief 验证是否支持某一种应用
 * @param line 线路
 * @param application 应用名
 * @return TRUE/FALSE
 */
bool_t pmValidateApplicationByLine(int32_t line, int32_t application);


/**
 * @brief 根据协议前缀找到对应的协议索引
 * @param prefx 协议前缀
 * @return 协议的索引
 */
pmProtocolType_e pmProtocolPrefixToProtocol(char *prefix);


/**
 * @brief 协议线转外线
 * @param protocol 协议
 * @param instance 协议线
 * @return 返回外线
 */
int32_t pmProtocolInstanceToLine(pmProtocolType_e protocol, int32_t instance);


/**
 * @brief 外线转协议线
 * @param line 外线
 * @return 返回协议线
 */
int32_t pmLineToProtocolInstance(int32_t line);


/**
 * @brief 线路注册
 * @param line 线路
 * @return OK/ERROR
 */
status_t pmLineRegister(int32_t line);


/**
 * @brief 线路取消注册
 * @param line 线路
 * @return OK/ERROR
 */
status_t pmLineUnRegister(int32_t line);


/**
 * @brief 获取线路对应的注册状态
 * @param line 外线
 * @param state 获取到的注册状态
 * @param code 如果注册失败，失败原因
 * @return OK/ERROR
 */
status_t pmGetRegisterStatebyLine(int32_t line, int32_t *state, int32_t *code);

/**
 * @brief 获取线路是否注册成功
 * @param line 外线
 * @return TRUE/FALSE
 */
bool_t pmValidateLineRegisterStatus(int32_t line);


/**
 * @brief 保存线路注册状态
 * @param line 线路，从1开始
 * @param state 状态
 * @param code 失败原因
 * @return 无
 */
status_t pmSetLineRegisterState(int32_t line, int32_t state, int32_t code);


/**
 * @brief 注册状态发送变化，通知其他模块
 * @param line 线路
 * @param state 状态
 * @param code 失败原因
 * @return 无
 */
void pmLineRegisterStateReport(int32_t line, int32_t state, int32_t code);


/**
 * @brief 收到线路注册状态的处理函数
 * @param protocol 协议
 * @param line 协议线路
 * @param state 状态
 * @param code 失败原因
 * @return OK/ERROR
 */
status_t pmRecvLineRegisterStateProcess(pmProtocolType_e protocol, int32_t instance, int32_t state, int32_t code);

/**
 * @brief 根据协议获取协议线对应的注册状态
 * @param protocol 协议
 * @param instance 协议线
 * @param state 获取到的注册状态
 * @param subState 如果注册失败，失败原因
 * @return OK/ERROR
 */
status_t pmGetRegisterStatebyProtocol(pmProtocolType_e protocol, int32_t instance, int32_t *state, int32_t *subState);

/**
 * @brief 验证线路是否是组播线
 * @param line 线路
 * @retrun line属于组播协议返回TRUE，否则返回FALSE
 */
bool_t pmValidateMulticateProtocolByLine(int32_t line);

/**
 * @brief 验证线路是否属于SIP协议
 * @param line 线路
 * @retrun 线路属于SIP协议返回TRUE，否则返回FALSE
 */
bool_t pmValidateSipProtocolByLine(int32_t line);

/**
 * @brief 获取线路的名字，优先级是server name>display name>number>prefix+line
 * @param line 要获取的线路
 * @param buf 保存查询到的名字的buffer
 * @param size buf的大小
 * @retrun 成功返回OK，失败返回ERROR
 */
status_t pmGetLineName(int32_t line, char *buf, int32_t size);

/**
 * @brief 检查协议是否支持P2P
 * @param protocol 要检查的协议类型
 * @retrun 0:不支持，1:支持
 */
int32_t pmGetProtocolSupportP2p(pmProtocolType_e protocol);

/**
 * @brief 根据协议类型获取对应的协议名
 * @param protocol 协议类型
 * @retrun 协议名
 */
char *pmGetProtocolName(pmProtocolType_e protocol);

/**
 * @brief 获取sip注册的线路数
 */
int32_t pmConfigGetSipLineNums();

/**
 * @brief 检查线路是否可以编辑配置，例如线路注册失败时按dsskey可以编辑线路的配置
 * @param line 外线值
 * @return TRUE/FALSE
 */
bool_t pmGetLineEditable(int32_t line);

bool_t pmValidateRtspProtocolByLine(int32_t line);

char *pmGetMcastXmlKeyName(pmMcastXmlKey_e key);

/**
 * @brief sip热点存在的通话数量改变的处理, 上报事件给vcore其他模块进行处理
 * @param activeCallNum 存在的通话数量
 * @return 无
 */
void pmSipHsCallNumChanged(int32_t activeCallNum);

/**
 * @brief 检查指定协议是否存在注册成功的线路; 注意!!! p2p不认为是注册成功的线路
 * @param protocol 查询的协议类型
 * @return TRUE/FALSE
 */
bool_t pmProtocolHaveRegisterSuccessLine(pmProtocolType_e protocol);

/**
 * @brief pmInfo_t释放接口
 * @return 无
 */
void pmInfoFree(pmInfo_t *pmInfo);


/**
 * @brief 获取指定线路上采用的媒体处理机制
 * @param line 查询的外线线路值
 * @return pmMediaProcType_e
 */
pmMediaProcType_e pmLineGetMediaProcessType(int32_t line);

#ifdef __cplusplus
}
#endif

#endif

