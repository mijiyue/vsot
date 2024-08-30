/**
 * @file coreBaseDefs.h
 * @brief 定义一些常用的宏
 *
 * @author 2015-5-12 
 */

#ifndef _CORE_BASE_DEFS_H_
#define _CORE_BASE_DEFS_H_


#ifdef __cplusplus
extern "C" {
#endif

/*因为视频流时，RTP包会很大，参考T2693*/
#define PDU_BUFF_SIZE       5120

/*音频流或者转发的RTP包不是特别大时，使用该长度*/
#define PDU_BUFF_LIMITED_SIZE 1024

#define SOCKADDR_IN         struct sockaddr_in
#define SOCKADDR_LEN        sizeof(SOCKADDR_IN)
#define PSOCKADDR           struct sockaddr*

#define DOMAIN_LEN_MAX  256
#define URL_LEN_MAX 512
#define FILE_PATH_LEN_MAX  256
#define FILE_NAME_LEN_MAX  128
#define E164_LEN_MAX  40  /* max telephone number length */

#define USERNAME_LEN_MAX 200
#define PASSWORD_LEN_MAX 200
#define BASE64_ENCRYPTED_PASSWORD_LEN_MAX (PASSWORD_LEN_MAX + PASSWORD_LEN_MAX/3 + (PASSWORD_LEN_MAX%3 ? 1 : 0) + 1)
#define BOUNDARY_LEN_MAX    512

#define USER_AGENT_LEN_MAX 256
#define PORT_LEN 8

/*根据规范最大可为64位，电信用了32位，我们也沿用32位*/
#define SERIAL_NUMBER_LEN_MAX   32 + 8 /*多定义8位，防止strcpy时出错*/

//dialplan
#define DIALPLAN_NAME_LEN              64
#define DIALPLAN_NUMBER_LEN            512
#define DIALPLAN_ADDRESS_LEN           512
#define DIALPLAN_ALIAS_LEN             512
#define DIALPLAN_PORT_LEN               256

#define MODEL_LEN_MAX            32
#define SERIES_LEN_MAX           32
#define VENDOR_LEN_MAX           64

#define POWER_CONSUMPTION_LEN_MAX 32
#define SYSTEM_NAME_LEN_MAX       16
#define VERSION_TITLE_LEN_MAX     16
#define SYSTEM_DESCRIPTION_LEN_MAX 32

#define HTTP_USER_AGENT_LEN_MAX   USER_AGENT_LEN_MAX


#define VERSION_LEN_MAX          32
#define BUILD_DATE_LEN_MAX       32

#define HOST_NAME_LEN_MAX        64

#define CALL_GENERIC_PARAM_LEN_MAX  256

#define VENDOR_MAC_RANGE_LEN_MAX    256

#define DM_VOICE_MENU_LEN_MAX        32


#define GET_HIGH32(x)                   (0xffffffff & ((unsigned long)(x) >> 32))
#define GET_LOW32(x)                    (0xffffffff & (unsigned long)(x))
#define ASSEMBLE_32_TO_64(high, low)    (((unsigned long)(high) << 32) | (unsigned int)(low))

/*sdevDbEmb*/
#define SDEV_DB_EMB_NAME "sqlite3"
#define SDEV_DB_FILE_NAME "config.db"
#define SDEV_DB_FILE_BACK_NAME "config_back.db"
#define SDEV_DB_BACK_NAME "backup.db"
#define SDEV_DB_HS_FILE_NAME "sipHs.db"
#define SDEV_DB_HS_BACK_NAME "sipHsBak.db"
/*sdevDbXmlNetPhoneBook*/
#define SDEV_DB_XMLNPB_NAME "XmlNetPhoneBook"
/*sdevDbldapPhoneBook*/
#define SDEV_DB_LDAPNPB_NAME "ldapPhoneBook"

#define SDEV_DB_GROUPS_NAME "groups"

/* contact模块相关 */
#define PHONEBOOK_ITEM_MIN_LEN 64
#define PHONEBOOK_ITEM_MID_LEN 128
#define PHONEBOOK_ITEM_MAX_LEN 256

#define PHONEBOOK_GROUP_NUM_MAX 20

#define PHONEBOOK_IMAGE_DATA_MAX_LEN (2*1024*1024)

#define CODEC_SETS_LEN_MAX 128
#define CODEC_NAME_LEN_MAX 20
#define NAME_LEN_MAX 64
#define IP_ADDRESS_LEN_MAX 48
#define IPV6_PREFIX_LEN_MAX 4
#define MAC_LEN_MAX 24
#define PROMPT_LEN_MAX 16
#define PARAMETER_KEY_LEN_MAX 32
#define AREA_CODE_LEN_MAX 8
#define WAN_MODE_LEN_MAX 40
#define ALERT_INFO_LEN_MAX 64   /**< sip alert-info字段的参数值的最大长度 */
#define ALERT_INFO_PARAM_LEN    64  /**< sip alert-info字段的info参数值的最大长度 */
#define DISPLAY_INFO_LEN_MAX 128    /* 线路显示信息最大长度，支持 $name等形式，所以需要长一些 */
#define LANGUAGE_LEN_MAX 64
#define TIME_ZONE_LEN_MAX 64
#define SOFTKEY_CONFIG_LEN_MAX 256
#define REASON_LEN_MAX 32
#define VALUE_LEN_MAX 192
#define TITLE_LEN_MAX 64
#define ICON_LEN_MAX 64
#define CRYPTO_KEY_LEN_MAX 80
#define PARK_MODE_LEN_MAX 20
#define SERVICE_CODE_LEN_MAX 20
#define LOG_LEVEL_LEN_MAX 8
#define LOG_STYLE_LEN_MAX 128
#define LOG_OUTPUT_DEVICE_LEN_MAX 128
#define LOG_FILE_SIZE_LEN_MAX 16
#define BASE64_KEY_LEN_MAX 80
#define TR069_URL_LEN_MAX 256
#define TR069_USERNAME_LEN_MAX 256
#define TR069_PASSWORD_LEN_MAX 256
#define HASH_HEX_LEN_MAX 33

#define DISPLAY_NAME_LEN_MAX    64
#define LINE_NAME_LEN_MAX       16  /* 线路默认名称最大长度; 例如:SIP1、Mobile1 */
#define CALL_ID_FORMAT_LEN_MAX  32
#define SIP_CALLID_LEN_MAX      128 /* sip消息callid的最大长度 */
#define PROXY_REQUIRE_LEN_MAX   64

//sysTime
#define TIME_DATE_BUF_LEN                32
#define TIME_START_YEAR                  1900
#define TIME_STAMP_MSECOND_BUF_LEN       14 //13+'\0'
#define TIME_STAMP_SECOND_BUF_LEN        11 //10+'\0'
#define TIME_STAMP_BUF_LEN               16

#define TIME_UTC_FORMAT_BUF_LEN          10 //UTC格式时间值 UTC(+/-)(x/xx)[:(x/xx)] : UTC+13:30

//timeZone
#define TIMEZONE_SINGLE_COUNTRY_BUF_LEN  64
#define TIMEZONE_COUNTRYS_SET_BUF_LEN    1024
#define DECIMAL_LEN_MAX 16

/** 按键名称的长度*/
#define KEY_NAME_LEN 32

#define IP_LIST_MAX_LEN     512     /**< @brief ip列表的最大长度; ip list是指172.16.1.1,172.16.2.1,172.16.3.1*/
#define IP_LIST_BREAK       ','     /**< @brief ip list的分割字符 */

#define SQL_CMD_LEN_MAX     1024    /**< @brief sql语句的最大长度 */
#define LINE_URI_LEN    (E164_LEN_MAX+LINE_NAME_LEN_MAX)    /* 线路uri的最大长度; 格式: number@SIPN */

#define ORDER_ID_LEN_MAX 64	/* 订单号的最大长度 */ 

/* 编码相关 */
#define UNICODE_LEN_MAX         8 /* Unicode 字符最长为 4 个字节，前缀 '\u' 长度为 2 */
#define PINYIN_LEN_MAX          8 /* 最长的拼音是 zhuang，长度为 6 */
#define MAPPING_LINE_LEN_MAX    (UNICODE_LEN_MAX + PINYIN_LEN_MAX) /* 映射文件每行的格式为 'unicode,拼音首字母'，但以后可能拓展 */
/**
 * @brief 定义设备支持的http api名称 例如: http://ip:port/api path/xxx[?parameters]中的xxx
 */
#define HTTP_API_NAME_REBOOT            "reboot"
#define HTTP_API_NAME_AUTOPROVISION     "autoProvision"
#define HTTP_API_NAME_CLEARCONTACT      "clearContact"
#define HTTP_API_NAME_GETRUNTIMEINFO    "getRuntimeInformation"

#define HTTP_API_NAME_SETITEMVALUE      "setItemValue"  /**< http://ip:port/api path/setItemValue */
#define HTTP_API_NAME_GETITEMVALUE      "getItemValue"  /**< http://ip:port/api path/getItemValue */

#define HTTP_API_ITEM_ENABLEEXPORTLOG   "enableExportLog"


/**
 * @brief 定义设备支持的http相关服务的路径 例如: http://ip:port/xxx[?parameters]中的xxx
 */
#define HTTP_SERVICE_PATH_API           "device"
#define HTTP_SERVICE_PATH_WEBCAPTURE    "cgi-bin/WebCapture"
#define HTTP_SERVICE_PATH_WEBWIFICAPTURE    "cgi-bin/WebWifiCapture"
#define HTTP_SERVICE_PATH_EXPORTLOG     "cgi-bin/syslog"
#define HTTP_SERVICE_PATH_EXPORTCONTACT "cgi-bin/phonebook"
#define HTTP_SERVICE_PATH_ACTIVEURI     "cgi-bin/ConfigManApp.com"
#define HTTP_SERVICE_PATH_PUSHXML       "xmlService"

#define HTTP_SERVICE_PATH_IPCTTERMINALINFO      "ipct/terminal/information"
#define HTTP_SERVICE_PATH_IPCTTERMINALCALLLOG   "ipct/terminal/callLog"
#define HTTP_SERVICE_PATH_IPCTTERMINALCONFIG    "ipct/terminal/config"
#define HTTP_SERVICE_PATH_IPCTTERMINALLINECFG   "ipct/terminal/line/config"
/**
 * @brief 定义JSON数据字段名
 */
#define JSON_OBJ_RUNTIME        "runtime"
#define JSON_OBJ_INFORMATION    "information"

#define JSON_ITEM_UPTIME        "upTime"
#define JSON_ITEM_RAMTOTAL      "ramTotal"
#define JSON_ITEM_RAMFREE       "ramFree"
#define JSON_ITEM_ROMTOTAL      "romTotal"
#define JSON_ITEM_ROMFREE       "romFree"
#define JSON_ITEM_BATTERYPOWER  "batteryPower"

#define JSON_ITEM_MAC           "mac"
#define JSON_ITEM_MODEL         "model"
#define JSON_ITEM_VENDOR        "vendor"
#define JSON_ITEM_SWVERSION     "softwareVersion"
#define JSON_ITEM_HWVERSION     "hardwareVersion"
#define JSON_ITEM_HTTPAPIURL    "httpApiUrl"

#define JSON_ITEM_NAME      "name"
#define JSON_ITEM_VALUE     "value"
#define JSON_ITEM_ITEMS     "items"

#define LINE_REGISTER_SUCCESS   "success"
#define LINE_REGISTER_FAILED    "failed"
#define LINE_REGISTER_NONE      "unregister"


#if 0

/*应该放在DSSKEY模块*/
//#define DSSKEY_LENGTH       64 /*DSS Key value 的最大长度*//*C系列*/
#define DSSKEY_LENGTH       128 /*DSS Key value 的最大长度*//*D系列*/

/* defines */
#define MAX_URI_INPUT       100               

/*HTL*/
#define PDU_BUFF_SIZE       1024

/*应该定义一个全局的URL的最大长度*/
#ifdef ACTION_URL
#define MAX_ACTION_URL_LEN  128               
#endif



/*数据结构的定义，还是应该放在某个模块中合适*/
/*GWAPP+TELE*/
typedef struct
{
    char ipordomain[40];
    int32_t port;
}addrIporDomain_PARAM,*PaddrIporDomain_PARAM;

/*GWAPP+TELE+GWSIPAPP+MMI*/
typedef struct 
{
    uint32_t len;                        /* number length */ 
    uint8_t number[E164_LEN_MAX+1];  /* unsinged chars of the number */
}NUMBER_T, *PNUMBER_T;

/*只有tele用，考虑放到CM中*/
typedef struct 
{
    uint32_t len;                        /* number length */ 
    uint8_t number[MAX_URI_INPUT+1];    /* unsinged chars of the number */
}URI_NUMBER_T;

/*主要是rtp协商的时候用到了，可以考虑放到MM*/
typedef struct
{
    uint32_t ip;
    uint32_t port;
}ADDR_PARAM, *PADDR_PARAM;
/*只有rcw和tele任务用到了，没有太大必要*/
typedef struct
{
    int8_t taskName[20];
    int32_t pri;
    int32_t stack;
}TASK_PARAM, *PTASK_PARAM;

/*CM*/
/*
typedef struct
{
    MSG_Q_ID    queue;
    uint16_t      type;
    uint16_t      value;
    int32_t      chan;
}MSG_PARAM, *PMSG_PARAM;*/




/*PM*/
#define NONE_PROTOCOL 0
#define H323_PROTOCOL 1
#define SIP_PROTOCOL 2
#define LIFELINE_PROTOCOL 3
#define IAX2_PROTOCOL    4
#define MCAST_PROTOCOL   6

/*SLA*/
#define PEER_IDLE       0
#define PEER_RING       1
#define PEER_USING      2
#define PEER_FAILED     3
#define PEER_SUCCESS    4
#define PEER_HOLDING       5  

/*SCA*/
/*broadsoft shared call appearance的状态*/
#define SCA_IDLE            1
#define SCA_SEIZED          2
#define SCA_PROGRESSING     3
#define SCA_ALERTING        4
#define SCA_ACTIVE          5
#define SCA_HELD            6
#define SCA_HELD_PRIVATE    7
#define SCA_BRIDGE_ACTIVE   8
#define SCA_BRIDGE_HELD     9



/*NOT USED*/
#define CM_RUM_UPDATING_FLAG "CM_RUM_RECOVERY_MODE"
#define CM_RUM_UPDATING_FLAG_LEN 20



#define CONFIG_CALL_NONE            0      /* 不发起呼叫 */
#define CONFIG_CALL_IP              1      /* 点到点呼叫 */
#define CONFIG_CALL_PORT            2     /*  本地端口呼叫*/

    

/*telephone event service??*/
#define TELE_EVENT_NONE             0
#define TELE_EVENT_DIALING        1
#define TELE_EVENT_WAITING       2
#define TELE_EVENT_ALERTING     3
#define TELE_EVENT_CLOSE     4
#define TELE_EVENT_BUSY  5
#define TELE_EVENT_RUNNING  6


/*sip or mm?*/
#define  CALL_SENDRECV_START            0
#define  CALL_IVR                                   1
#define  CALL_RECEIVEONLY                   2
#define  CALL_SENDONLY                        3
#define  CALL_CHANGE                            5


/*config*/
#if 0
typedef struct
{
    char *name;
    int      addr;
    int      type;
    int      maxValuelen;
    int      flag;                     /* flag  
                                          读控制表示当前级别，范围为1-9
                                          设置为1，正常模式
                                          设置为2-8，保存到flash 但不倒出
                                          (注:设置为7，保存到Flash,而且清配置时不会被清除)
                                          
                                          设置为9， 不倒出也不保存到FLASH 
                                        */
} confTable;
#define END_LINE_FLAG
#define CONF_MODULE_HEAD_LEN 30
#define CONF_ITEM_NAME_LEN 20


#define CONF_ITEM_CHAR          1
#define CONF_ITEM_INTEGER       2 
#define CONF_ITEM_IP            3    
#define CONF_ITEM_ULONG         4  
#define CONF_ITEM_USHORT        5
#define CONF_ITEM_HOST_IP       6
#define CONF_ITEM_LIST          7
#define CONF_ITEM_FUNC          8
#define CONF_ITEM_PASSWORD      9   /*该类型的配置项和CONF_ITEM_CHAR类似，唯一不同的是在配置文件导出时，用6个'*'代替显示*/

#define CONF_ITEM_FUNC_VAR     100


/* read  为空时候，表示这次是一个写调用，设置

    如果read 有值，表示是一个读调用，要读字符串出来
*/
typedef  void  (*CONF_FUNC_PTR)(char  *read,char *addr,int len);
typedef  void  (*CONF_FUNC_PTR_VAR)(char  *read,char *addr,int len,int id);
#endif


/*AP*/
#if 0
#define AUTOPROVISON_EVENT_NONE         0
#define AUTOPROVISON_EVENT_INPUT        1
#define AUTPPROVISION_EVENT_LOGIN       2
#endif


/*TR069*/
#if 0
#define SIU_TR069_SUBTYPE_ACS_ADDR 0
#define SIU_TR069_SUBTYPE_ACS_CONN 1
#define SIU_TR069_SUBTYPE_AUTH 2
#define SIU_TR069_SUBTYPE_AUTH_RESULT 3
#define SIU_TR069_SUBTYPE_CONFIG 4
#define SIU_TR069_SUBTYPE_FIRMWARE 5

#define ACS_SERVER_CTC            0
#define ACS_SERVER_COMMON    1
#endif

#if 0
#ifdef IMP_VP
#define NO_DATA_FLASH
#endif
#endif


#endif

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _CORE_BASE_DEFS_H_ */

