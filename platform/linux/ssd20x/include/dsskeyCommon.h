/**
 * @file dsskeyCommon.h
 * @brief dsskey配置及配置解析相关的公共处理
 * @author Candy 2015-12-21
 */

#ifndef _DSSKEY_COMMON_H_
#define _DSSKEY_COMMON_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef int32_t dssLineId;
typedef int32_t dssChanId;

#define DSS_TITLE_LEN_MAX TITLE_LEN_MAX
#define DSS_VALUE_LEN_MAX VALUE_LEN_MAX

#ifndef DSS_NUMBER_LEN_MAX
#define DSS_NUMBER_LEN_MAX       E164_LEN_MAX
#endif
#define DSS_NAME_LEN_MAX         64
#define DSS_CODEC_LEN_MAX        64
#define DSS_DIALOG_LEN_MAX       64

#define BLF_TYPE_TAG_NCALL "bc"    /*busy lamp field /new call*/
#define BLF_TYPE_TAG_BXFER "bb"   /* busy lamp field /blind transfer*/
#define BLF_TYPE_TAG_AXFER "ba"   /* busy lamp field /attended transfer*/
#define BLF_TYPE_TAG_CONFE "bf"   /* busy lamp field /conference call*/
#define BLF_TYPE_TAG_DTMF  "bd"   /* busy lamp field /dtmf */
#define BLF_TYPE_TAG_END   "be"

/**************** 公用的类型定义 *******************/

/**
 * @brief dsskey的类型
 */
typedef enum
{
    DSS_KEY_TYPE_INVALID    = -1,
    DSS_KEY_NONE            = 0,
    DSS_KEY_MEMORY          = 1,
    DSS_KEY_LINE            = 2,
    DSS_KEY_HARDKEY         = 3,
    DSS_KEY_DTMF            = 4,
    DSS_KEY_URL             = 7,
    DSS_KEY_SHARELINE       = 8, /*废弃*/
    DSS_KEY_BLFLIST         = 13,
    DSS_KEY_MCAST_PAGE      = 14,
    //DSS_KEY_LDAP            = 15,
    DSS_KEY_APPLICATION     = 16,
    //DSS_KEY_XMLPB           = 17,
    //DSS_KEY_BWPB            = 18, /*broadsoft 电话本*/
    DSS_KEY_ACTIONURL       = 20,
    DSS_KEY_XML_BROWSER     = 21,
    DSS_KEY_MCAST_LISTENING = 22,
    DSS_KEY_PTT             = 24,
    DSS_KEY_HS_CLIENT       = 25,
    DSS_KEY_MEDIA_PLAY      = 26,
    DSS_KEY_NCS_EVENT       = 28,
    DSS_KEY_TYPE_MAX,
    
}dssKeyType_e;

/**
 * @brief MemoryKey的子类型
 */
typedef enum
{
    MEMORY_FUNC_INVALID      = -1,
    MEMORY_FUNC_NONE         = 0,
    MEMORY_FUNC_BLF          = 1, /*"b"*/
    MEMORY_FUNC_PRESENCE     = 2, /*"p"*/
    MEMORY_FUNC_MWI          = 3, /*"m"*/
    MEMORY_FUNC_INTERCOM     = 5, /*"i"*/
    MEMORY_FUNC_CALLPARK     = 6, /*"c"*/
    MEMORY_FUNC_CALLFORWARD  = 7, /*"a"*/
    MEMORY_FUNC_TRANSFER     = 8, /*"t"*/  /*废弃*/
    MEMORY_FUNC_SPEEDDIAL    = 9, /*"f"*/
    MEMORY_FUNC_SOS          = 10, /*"s"*/
}dsskeyMemoryType_e;


/**
 * @brief PTT的子类型
 */
typedef enum
{
    PTT_FUNC_INVALID      = -1,
    PTT_FUNC_NONE         = 0,
    PTT_FUNC_INTERCOM     = 1, /*"i"*/
    PTT_FUNC_SPEEDDIAL    = 2, /*"f"*/
    PTT_FUNC_MULTICAST    = 3, /*"u"*/  /*ptt组播*/
    
}dsskeyPttType_e;

/*
* @brief 呼叫媒体类型
*/
typedef enum
{
    DSSKEY_CALL_MEDIA_TYPE_NONE = -1,
    DSSKEY_CALL_MEDIA_TYPE_DEFAULT = 0,    /*根据配置去取值*/
    DSSKEY_CALL_MEDIA_TYPE_AUDIO,
    DSSKEY_CALL_MEDIA_TYPE_VIDEO,
}dsskeyCallMediaType_e;

typedef enum
{
    DSSKEY_INVALID_DIAL = -1,
    DSSKEY_NEW_DIAL = 0, 
    DSSKEY_PRE_DIAL,
    DSSKEY_FWD_DIALING,
    DSSKEY_XFER_DIALING,
    DSSKEY_CONF_DIALING,
    DSSKEY_XFER_SELECTION,
    DSSKEY_CONF_SELECTION,
}dsskeyDialingSubState_e;

/*
* @brief 呼叫的业务类型
*/
typedef enum
{   
    DSSKEY_CALL_FEATURE_TYPE_NONE = -1,
    DSSKEY_CALL_FEATURE_TYPE_NORMAL          = 0,
    DSSKEY_CALL_FEATURE_TYPE_INTERCOM ,
    DSSKEY_CALL_FEATURE_TYPE_JOIN_CALL,
    DSSKEY_CALL_FEATURE_TYPE_PICK_UP,
    DSSKEY_CALL_FEATURE_TYPE_AUTOANSWER,
    DSSKEY_CALL_FEATURE_TYPE_TALK,
    DSSKEY_CALL_FEATURE_TYPE_GROUPPAGING,
    DSSKEY_CALL_FEATURE_TYPE_EASY_CONFCALL,
    DSSKEY_CALL_FEATURE_TYPE_PARK,
    DSSKEY_CALL_FEATURE_TYPE_RETRIEVE,
}dsskeyCallFeatureType_e;

typedef enum
{
    DSSKEY_NOTIFY_ERROR,
    DSSKEY_LINE_UNAVAILABLE,
    DSSKEY_CALL_ALERTING_WAIT,
    DSSKEY_INFORM_OP_CANNOT_PROCESS,
    DSSKEY_BLOCK_XML_WHEN_CALL,
    DSSKEY_DOWNLOAD_FAILED,
    DSSKEY_UP_TO_MAX_CALL,
}dsskeyNotifyType_e;

/***************** 配置解析相关 *******************/

typedef enum
{
    DSSKEY_BLF_TYPE_INVALID = 0,
    DSSKEY_BLF_TYPE_NCALL = 1,  /*"bc"*/
    DSSKEY_BLF_TYPE_BXFER = 2,  /*"bb"*/
    DSSKEY_BLF_TYPE_AXFER = 3,  /*"ba"*/
    DSSKEY_BLF_TYPE_CONFE = 4,  /*"bf"*/
    DSSKEY_BLF_TYPE_DTMF  = 5,  /*"bd"*/
    DSSKEY_BLF_TYPE_END   = 6,  /*"be"*/
}dsskeyBlfType_e;

typedef enum
{
    DSSKEY_ACTIONURL_GET = 0,
    DSSKEY_ACTIONURL_POST = 1,
    
}dsskeyActionUrlSubType_e;

/**
 * @brief lineSeize状态
 */
typedef enum
{
    DSSKEY_LINESEIZE_TERMINATED = 0, /*appearance-index lineSeize状态空闲*/
    DSSKEY_LINESEIZE_ONGOING = 1,  /*lineSeize订阅中，等服务器回复*/
    DSSKEY_LINESEIZE_ACTIVE = 2,   /*lineSeize 抢占成功*/

}dsskeyLineSeizeState_e;

/**
 * @brief dsskey memory callPark state
 */
typedef enum
{
    DSS_CALLPARK_IDLE = 0,
    DSS_CALLPARK_BUSY,
    DSS_CALLPARK_NONE,
    
    DSS_CALLPARK_BLF_IDLE,   /*3cx 的订阅状态*/
    DSS_CALLPARK_BLF_RINGING,
    DSS_CALLPARK_BLF_TALKING,
    DSS_CALLPARK_BLF_FAILED,
    DSS_CALLPARK_BLF_SUCCESS,    
    DSS_CALLPARK_BLF_ONGOING,
    DSS_CALLPARK_BLF_HOLDING,
    
}dsskeyCallParkStatus_e;

/**
 * @brief dsskey keyEvent visual callPark state
 */
typedef enum
{
    DSS_VISUAL_CALLPARK_IDLE = 0,
    DSS_VISUAL_CALLPARK_BUSY,
    DSS_VISUAL_CALLPARK_NONE,
    
}dsskeyVisualCallParkStatus_e;

typedef enum
{
    DSSKEY_NCS_TYPE_INVAILD = -1,
    DSSKEY_NCS_TYPE_NURSE_CALL_NORMAL,
    DSSKEY_NCS_TYPE_NURSE_CALL_PRIORITY,
    DSSKEY_NCS_TYPE_NURSE_CALL_EMERGENCY,
    // DSSKEY_NCS_TYPE_TOILET_CALL,
    DSSKEY_NCS_TYPE_TOILET_CALL_EMERGENY,
    DSSKEY_NCS_TYPE_STAFF_ASSIST_CALL,
    DSSKEY_NCS_TYPE_STAFF_EMERGENCY_CALL,
    // DSSKEY_NCS_TYPE_DOCTOR_CALL,
    DSSKEY_NCS_TYPE_CODE_BLUE_CALL,
    DSSKEY_NCS_TYPE_PRESENCE,
    DSSKEY_NCS_TYPE_CANCEL,
    DSSKEY_NCS_TYPE_SERVICE_CALL,
    DSSKEY_NCS_TYPE_MAX,
}dsskeyNcsSubType_e;
/**
 * @brief 存储MemoryKey的信息
 */
typedef struct
{
    ulist_t *numberList;
    char *number;
    char pickup[DSS_NUMBER_LEN_MAX];
    dsskeyMemoryType_e subType;
    dssLineId line;
    dsskeyCallMediaType_e media;
    int32_t blfAllStatus;
    uint32_t blfTimerId;

    union
    {
        dsskeyBlfType_e blfType;
    }u;

}dsskeyMemory_t;

/**
 * @brief 存储PttKey的信息
 */
typedef struct
{
    dsskeyPttType_e subType;
    
    union
    {
        struct
        {
            dssLineId line;  
            ulist_t *numberList;
            char *number;
            dsskeyCallMediaType_e media;
        }memory;

        struct
        {
            char addr[DOMAIN_LEN_MAX];  /* IP address:port */ 
            char codec[DSS_CODEC_LEN_MAX];
        }mcast;
        
    }param;

}dsskeyPtt_t;


/**
 * @brief 存储keyEvent的信息
 */
typedef struct
{
    /*枚举*/
    int32_t key;
    char number[DSS_NUMBER_LEN_MAX];
    
}dsskeyHard_t;


/**
 * @brief 存储lineKey的信息
 */
typedef struct
{
   dssLineId line;
   dsskeyCallParkStatus_e callParkState;
   int32_t appearanceIndex;
}dsskeyLine_t;

/**
 * @brief 存储Multicast
 */
typedef struct
{
    dssLineId line;
    char addr[DOMAIN_LEN_MAX];  /* IP address:port */ 
    char codec[DSS_CODEC_LEN_MAX];
    char fileName[DSS_VALUE_LEN_MAX];   /* 音乐文件的完整路径名 */
    bool_t localPlay;   /* 音乐组播是否本地播放 */
}dsskeyMulticast_t;

/**
 * @brief 存储ldap
 */
typedef struct
{
    int32_t index;  /*ldap的编号，从0开始*/
    
}dsskeyLdap_t;

/**
 * @brief 存储XML电话本
 */
typedef struct
{
    int32_t index;  /*xml电话本的编号，从0开始*/
    
}dsskeyXmlPb_t;

/**
 * @brief 存储broadsoft电话本
 */
typedef struct
{
    int32_t index;  /*broadsoft电话本的编号，从0开始*/
    
}dsskeyBwPb_t;

/**
 * @brief dsskey设置的URL类型
 */
typedef enum
{
    DSSKEY_URL_TYPE_AUTO = 0,
    DSSKEY_URL_TYPE_XML_PHONEBOOK,
    DSSKEY_URL_TYPE_LDAP,
    DSSKEY_URL_TYPE_IP_CAMERA,
    DSSKEY_URL_TYPE_OPEN_DOOR,
    DSSKEY_URL_TYPE_IP_CAMERA_LIST,
    DSSKEY_URL_TYPE_INVALID,
    
}dsskeyUrlType_e;


/**
 * @brief URL返回的结果类型
 */
typedef enum
{
    URL_RESULT_TYPE_SUCCESS = 0,
    URL_RESULT_TYPE_FAIL,
    URL_RESULT_TYPE_INVALID,
}dsskeyUrlResult_e;

typedef enum
{
    DSS_BLFlIST_AUTO_INVAILD = -1,
    DSS_BLFlIST_AUTO_TYPE,   /* type是非固定的，也就是由none转换的 */   
    DSS_BLFlIST_AUTO_LINE,   /* type固定，line、number是随机的 */ 
    DSS_BLFlIST_AUTO_NUMBER, /* type、line固定，number是随机的 */   
    DSS_BLFlIST_AUTO_NONE,   /* type、line、number都是固定 */
}dssBlfListAutoType_e;  

/**
 * @brief URL返回的结果信息
 */
typedef struct
{
    int32_t keyIndex;
    dsskeyUrlType_e type;
    dsskeyUrlResult_e result;
}dsskeyUrlResult_t;


typedef struct
{
    dsskeyUrlType_e type;
    char value[VALUE_LEN_MAX];
    
}dsskeyUrl_t;

typedef struct
{
    dsskeyActionUrlSubType_e subType;
    char value[VALUE_LEN_MAX];
    
}dsskeyActionUrl_t;

typedef struct
{
    char value[VALUE_LEN_MAX];
    int32_t state;
    
}dsskeyDtmf_t;

/**
 * @brief blf 有通话parked到blflist号码上，被parked的通话的信息
 */
typedef struct
{
    char number[DSS_NUMBER_LEN_MAX];    /*被parked的号码*/
    char displayName[DSS_NAME_LEN_MAX]; /*被parked的名字*/
}dssParkedInfo_t;

/**
 * @brief blf 抢接信息
 */
typedef struct
{
    int32_t line;                           /* 线路 */
    dsskeyCallMediaType_e media;            /* 媒体类型 */
    char callerNumber[DSS_NUMBER_LEN_MAX];  /* 被抢接的号码 */
    char pickUpNumber[DSS_NUMBER_LEN_MAX];  /* 抢接码 */   
    char memoryNumber[DSS_NUMBER_LEN_MAX];  /* memoryKey配置的号码 */  
    char memoryNumName[DSS_NAME_LEN_MAX]; /* memoryKey配置的号码的名字 */
    char title[DSS_TITLE_LEN_MAX];          /* dsskey按键名 */ 
    char dialogId[DSS_DIALOG_LEN_MAX];
    int32_t keyIndex;                       /* 标记一下是否有dsskey上报这个抢接信息 */
}dssPickUpInfo_t;

typedef struct
{
    char number[DSS_NUMBER_LEN_MAX];
    char ext[DSS_NUMBER_LEN_MAX]; /*broadsoft blflist 携带分机号*/
    int32_t line;
    dssBlfListAutoType_e autoType;
    dssParkedInfo_t parkedPartyInfo; 
}dsskeyBlfList_t;

typedef struct
{
    int32_t line;   /*保存外线值*/
    int32_t index;  /*对应SCA的索引*/
    dsskeyLineSeizeState_e state;  /*active的时候才可以CallStart*/
    
}dsskeyShareLine_t;

typedef struct
{
    char addr[DOMAIN_LEN_MAX];
    bool_t status;
    bool_t isCandidate;     /* 通话绑定mcast listening时优先绑定此参数为true的dsskey */
}dsskeyMcastListenInfo_t;

typedef struct
{
    char number[DSS_NUMBER_LEN_MAX]; /**<热点分机号码*/
    dssLineId line; /**<热点分机线路*/
    int32_t extId; /**<热点分机id*/
}dsskeyHsClient_t;

/* 音频播放类型 */
typedef enum
{
    DSSKEY_MEDIA_SUBTYPE_INVALID = -1,
    DSSKEY_MEDIA_SUBTYPE_LOCAL = 0,  /* 本地播放类型 */
    DSSKEY_MEDIA_SUBTYPE_CALL,       /* 通话播放类型 */
}dsskeyMediaPlaySubType_e;

/* 记录音频按键相关信息 */
typedef struct
{
    dsskeyMediaPlaySubType_e subtype;   /* 播放类型 */
    char name[TITLE_LEN_MAX];  /* 设置的播放模块名 */
    int32_t playerId;              /* 设置的播放模块触发的播放器ID */
}dsskeyMediaPlay_t;

/* 护理服务的相关信息 */
typedef struct
{
    int32_t line;                       /* 线路 */
    dsskeyCallMediaType_e media;        /* 媒体类型 */
    dsskeyNcsSubType_e subType;         /* ncs子类型 */
    char callNumber[DSS_NUMBER_LEN_MAX];
}dsskeyNcs_t;

typedef union
{
    dsskeyLine_t       line;
    dsskeyMemory_t     memory;
    dsskeyHard_t       hardkey;
    dsskeyMulticast_t  mcast;
    dsskeyLdap_t       ldap;
    dsskeyUrl_t        url;
    dsskeyDtmf_t       dtmf;
    dsskeyBlfList_t    blfList;
    dsskeyUrl_t        app;
    dsskeyShareLine_t  shared;
    dsskeyXmlPb_t      xmlPb;
    dsskeyBwPb_t       bwPb;
    dsskeyActionUrl_t  actionUrl;
    dsskeyUrl_t        xmlBrowser;
    dsskeyMcastListenInfo_t  mcastListen;
    dsskeyPtt_t        ptt;
    dsskeyHsClient_t   hsClient;
    dsskeyMediaPlay_t  mediaPlay;
    dsskeyNcs_t        ncs;
}dsskeyInfo_u;

/**
 * @brief 存储dsskey配置解析后的信息
 */
typedef struct
{
    dssKeyType_e type;
    dsskeyInfo_u u;
    
}dsskeyInfo_t;


/****************** 解析函数 **************************/

/**
 * @brief 对dsskey Value 配置项进行解析，并将配置解析后的数据存到dsskeyInfo中
 * @param type dsskey的类型
 * @param dsskeyInfo 存储配置项解析后的dsskeyInfo结构体
 * @param confValue 配置项的value值
 * @return OK/ERROR
 */
status_t dsskeyConfigValueParse(dssKeyType_e type, const char *confValue, dsskeyInfo_t *dsskeyInfo);


/******************** 组合函数 ************************/

/**
 * @brief 组合dsskey Value配置项
 * @param dsskeyInfo dsskey的信息
 * @param 存放组合后的value值
 * @param maxlen value的最大长度,防止越界
 * @return OK/ERROR
 */
status_t dsskeyConfigValueGenerate(dsskeyInfo_t *dsskeyInfo, char *value, int32_t maxlen);


/****************************** 配置值的获取函数  ****************/

/**
 * @brief 获取dsskey总的按键数目
 * @param 无
 * @return 返回dsskey的总数目
 */
int32_t dsskeyGetNums();

/**
 * @brief 获取funkey每一页的按键数目
 * @param 无
 * @return 返回funkey每一页的按键数目
 */
int32_t dsskeyGetFuncKeyNums();

/**
 * @brief 获取funkey的页数
 * @param 无
 * @return 返回funkey的页数
 */
int32_t dsskeyGetFuncBlockNums();

/**
 * @brief 获取sidekey每一页的按键数目
 * @param 无
 * @return 返回sidekey每一页的按键数目
 */
int32_t dsskeyGetSideKeyNums();

/**
 * @brief 获取sidekey的页数
 * @param 无
 * @return 返回sidekey的页数
 */
int32_t dsskeyGetSideBlockNums();

/**
 * @brief 获取externKey每一页的按键数目
 * @param 无
 * @return 返回externKey每一页的按键数目
 */
int32_t dsskeyGetExternKeyNums();

/**
 * @brief 获取扩展板可以配置的页数
 * @param 无
 * @return 返回扩展板可以配置的页数
 */
int32_t dsskeyGetExternPageNums();

/**
 * @brief 获取externKey的页数
 * @param 无
 * @return 返回externKey的页数
 */
int32_t dsskeyGetExternBlockNums();

/**
 * @brief 获取当前显示几个dsskey页，副屏要用
 * @void
 * @return 返回dsskey页显示的个数
 */
int32_t dsskeyConfigGetPageNums();

/**
 * @brief 获取当前显示几个sidekey页
 * @param 无
 * @return 返回sidekey页显示的个数
 */
int32_t dsskeyConfigGetSidekeyPageNums();

/**
 * @brief 获取softDsskey的数目
 * @param 无
 * @return 返回softDsskey的数目
 */
int32_t dsskeySoftDsskeyGetNums();

/**
 * @brief 获取已连接的扩展板数量
 * @return 返回实际连接的扩展板数量
 */
int32_t dsskeyConfigGetConnectedExternBlocks();

/**
 * @brief 获取扩展板的总页数
 * @param void
 * @return 返回扩展板的总页数
 */
int32_t dsskeyConfigGetExternPageTotals();

/**
 * @brief 根据页编号获取属于第几个扩展板
 * @param page 页编号， 从1开始
 * @return 返回属于第几个扩展板，编号从1开始，返回0表示这个页还没分
 */
int32_t dsskeyConfigGetExternIndex(int32_t page);

/**
 * @brief 给扩展板分配一个空闲页
 * @param block 扩展板设备编号， 从1开始
 * @return 返回该编号的设备分配的dsskey页的编号
 */
int32_t dsskeyConfigSetExternPage(int32_t block);

/**
 * @brief 获取某一个扩展板设备有几页dsskey的配置
 * @param block 扩展板设备编号， 从1开始
 * @return 返回该编号的设备拥有的dsskey的页数
 */
int32_t dsskeyConfigGetExternPageNums(int32_t block);

/**
 * @brief 获取某一页属于扩展板的第几页
 * @param 要查询的扩展板编号，从1开始
 * @param 要查询的页，从1开始
 * @return 返回该页属于扩展板的第几页，返回0表示查找失败
 */
int32_t dsskeyConfigGetExternPageIndex(int32_t block, int32_t page);

/**
 * @brief 扩展板的页编号转为话机上的页编号
 * @param 要查询的扩展板编号，从1开始
 * @param 要查询的扩展板的页编号，从1开始
 * @return 返回话机上的页编号,从1开始，返回-1表示查找失败
 */
int32_t dsskeyConfigGetPhonePageIndex(int32_t block, int32_t page);

/**
 * @brief 某一扩展板删一页配置
 * @param block 扩展板的编号，从1开始
 * @param page 扩展板上的页编号，从1开始
 * @return OK/ERROR
 */
status_t dsskeyConfigExternDeletePage(int32_t block, int32_t page);

/**
 * @brief 从话机上删除某一页扩展板的配置
 * @param page 话机中扩展板页的编号，从1开始
 * @return OK/ERROR
 */
status_t dsskeyExternConfigGroupDelete(int32_t page);

/**
 * @brief 某个扩展板加一页配置
 * @param block 扩展板的编号，从1开始
 * @param page 扩展板上的页编号，从1开始
 * @return OK/ERROR
 */
status_t dsskeyConfigExternAddPage(int32_t block, int32_t page);

/**
 * @brief 从末尾加一页配置
 * @return 返回添加之后的编号，从1开始
 */
int32_t dsskeyExternConfigGroupAdd();

/**
 * @brief 从末尾加一页SideKey配置
 * @return 返回添加之后的编号，从1开始
 */
int32_t dsskeySidekeyConfigGroupAdd();

void dsskeyUrlParse(const char *confValue, char *urlValue, int32_t urlValueLen, dsskeyUrlType_e *type);

/**
 * @brief 释放dsskeyInfo
 * @param dsskeyInfo
 * @return 无
 */
void dsskeyInfoFree(dsskeyInfo_t *dsskeyInfo);

#ifdef __cplusplus
}
#endif

#endif

