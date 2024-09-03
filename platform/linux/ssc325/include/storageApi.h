/**
 *@file storageApi.h
 *@brief storage模块API头文件，供外部调用。
 *@author diablo
 *@date 2015-09-17
 */
#ifndef _STORAGE_API_H_
#define _STORAGE_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "osaTask.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SDEV_MOUNT_POINT_CHAR  '/'

#define SDEV_NAME            "/"
#define SDEV_SYS_NAME            "/sys"
#define SDEV_SYS_TEMP_NAME       "/sys/tmp" /* 用于存放一些临时文件 */
#define SDEV_CMD_NAME            "syscmd"   /*产品系统命令回调注册的名字*/
//#define SDEV_HTTP_TMP_NAME       "/tmp"     /*发起http GET请求时临时目录路径*/

/**
 * @brief 定义默认配置文件的名称
 */
#define DEFAULT_SYS_CONFIG_FILE_NAME  "default_sys_config.txt"
#define DEFAULT_SYS_CONFIG_BACK_FILE_NAME  "default_sys_config_back.txt"

/**
 * @brief 定义设备配置文件的名称
 */
#define DEFAULT_DEVICE_CONFIG_FILE_NAME  "default_device_config.txt"

/**
 * @brief 定义当前用户的配置文件的名称
 */
#define DEFAULT_USER_CONFIG_FILE_NAME "default_user_config.txt"
#define DEFAULT_USER_CONFIG_BACK_FILE_NAME "default_user_config_back.txt"
#define DEFAULT_USER_TEMPORARY_CONFIG_FILE_NAME "default_user_temporary_config.txt"

/**
 * @brief reset不清除的配置文件
 */
#define DEFAULT_UNCLEARED_CONFIG_FILE_NAME "default_uncleared_config.txt"

/**
 *@brief 存储 unicode 和拼音的映射表
 */
#define UNI_PIN_MAPPING_FILE_NAME "uniPinMapping.csv"

#define SDEV_CFG_NAME            "/cfg"
//#define SDEV_CFG_DEFAULT_NAME    "/cfg/default"
//#define SDEV_CFG_USER_NAME       "/cfg/user"

#define SDEV_ETC_NAME            "/etc"
#define SDEV_ETC_TEMP_NAME       "/etc/tmp"
#define SDEV_ETC_DEFAULT_NAME        "/etc/default"
#define SDEV_ETC_DEFALUT_RING_NAME   "/etc/default/ring"    /**<@brief 默认铃声存放路径*/
#define SDEV_ETC_DEFALUT_FONT_NAME   "/etc/default/font"
#define SDEV_ETC_DEFALUT_CERT_NAME   "/etc/default/cert"
#define SDEV_ETC_DEFALUT_DATA_NAME   "/etc/default/data"
#define SDEV_ETC_DEFALUT_MMISET_NAME "/etc/default/mmiset"
#define SDEV_ETC_DEFALUT_KEYMAP_NAME "/etc/default/keymap"
#define SDEV_ETC_DEFALUT_SYMBOL_NAME "/etc/default/symbol"
#define SDEV_ETC_DEFAULT_AUDIO_PROFILE "/etc/default/audioProfile"
#define SDEV_ETC_DEFALUT_IMAGE_NAME  "/etc/default/image"
#define SDEV_ETC_DEFAULT_UNIPINMAPPING_NAME "/etc/default/uniPinMapping"

#define SDEV_ETC_USER_NAME        "/etc/user"
#define SDEV_ETC_USER_RING_NAME   "/etc/user/ring"      /**<@brief 用户自定义铃声存放路径*/
#define SDEV_ETC_USER_FONT_NAME   "/etc/user/font"
#define SDEV_ETC_USER_CERT_NAME   "/etc/user/cert"
#define SDEV_ETC_USER_MMISET_NAME "/etc/user/mmiset"
#define SDEV_ETC_USER_RECORD_NAME "/etc/user/record"
#define SDEV_ETC_USER_SYSLOG_NAME "/etc/user/syslog"
#define SDEV_ETC_USER_APK_NAME    "/etc/user/apk"
#define SDEV_ETC_USER_LOCALXML_NAME "/etc/user/localXml"
#define SDEV_ETC_USER_LOCALXML_PHONEBOOK_NAME "/etc/user/localXml/phonebook"
#define SDEV_ETC_USER_LOCALXML_PICTURE_NAME "/etc/user/localXml/picture"

#define SDEV_ETC_USER_IMAGE_XML_NAME "/etc/user/image/xml"
#define SDEV_ETC_USER_IMAGE_LDAP_NAME "/etc/user/image/ldap"
#define SDEV_ETC_USER_IMAGE_CALLLOG_NAME "/etc/user/image/calllog"
#define SDEV_ETC_USER_IMAGE_LOCAL_NAME "/etc/user/image/local"

#define SDEV_ETC_DEFAULT_CERT_DEFALUT_NAME       "/etc/default/cert/default"
#define SDEV_ETC_DEFAULT_CERT_PERMISSION_NAME    "/etc/default/cert/permission"
#define SDEV_ETC_DEFAULT_CERT_HTTPS_NAME         "/etc/default/cert/https"
#define SDEV_ETC_DEFAULT_CERT_SIPS_NAME          "/etc/default/cert/sips"
#define SDEV_ETC_DEFAULT_CERT_CLIENT_NAME        "/etc/default/cert/client"     /* 设备自己的证书 */
#define SDEV_ETC_DEFAULT_CERT_CA_NAME            "/etc/default/cert/ca"         /* 用于产生设备证书的ca证书和密钥 */
#define SDEV_ETC_DEFAULT_CERT_CLIENT_CUSTOM_NAME "/etc/default/cert/client/custom"  /* 客户自定义设备证书存放目录，优先使用此证书 */

#define SDEV_ETC_DEFAULT_MMISET_FRAMEWORK_NAME   "/etc/default/mmiset/framework"
#define SDEV_ETC_DEFAULT_MMISET_LANGUAGE_NAME    "/etc/default/mmiset/language"
#define SDEV_ETC_DEFAULT_MMISET_MENU_NAME        "/etc/default/mmiset/menu"
#define SDEV_ETC_DEFAULT_MMISET_WALLPAPER_NAME   "/etc/default/mmiset/wallpaper"
#define SDEV_ETC_DEFAULT_MMISET_SCREENSAVER_NAME "/etc/default/mmiset/screensaver"
#define SDEV_ETC_DEFAULT_MMISET_LOGO_NAME        "/etc/default/mmiset/logo"
#define SDEV_ETC_DEFAULT_MMISET_VERSION_NAME     "/etc/default/mmiset/version"

#define SDEV_ETC_USER_CERT_PERMISSION_NAME    "/etc/user/cert/permission"
#define SDEV_ETC_USER_CERT_HTTPS_NAME         "/etc/user/cert/https"
#define SDEV_ETC_USER_CERT_SIPS_NAME          "/etc/user/cert/sips"
#define SDEV_ETC_USER_CERT_OPENVPN_NAME       "/etc/user/cert/openvpn"
#define SDEV_ETC_USER_CERT_DOT1X_NAME         "/etc/user/cert/dot1x"
#define SDEV_ETC_USER_CERT_DOT1X_NAME_ETH                "/etc/user/cert/dot1x/eth"
#define SDEV_ETC_USER_CERT_DOT1X_NAME_ETH_CA         "/etc/user/cert/dot1x/eth/ca"
#define SDEV_ETC_USER_CERT_DOT1X_NAME_ETH_CLIENT     "/etc/user/cert/dot1x/eth/client"
#define SDEV_ETC_USER_CERT_DOT1X_NAME_WIFI               "/etc/user/cert/dot1x/wifi"
#define SDEV_ETC_USER_CERT_DOT1X_NAME_WIFI_CA        "/etc/user/cert/dot1x/wifi/ca"
#define SDEV_ETC_USER_CERT_DOT1X_NAME_WIFI_CLIENT    "/etc/user/cert/dot1x/wifi/client"
#define SDEV_ETC_USER_CERT_CLIENT_NAME        "/etc/user/cert/client"
#define SDEV_ETC_USER_MMISET_FRAMEWORK_NAME   "/etc/user/mmiset/framework"
#define SDEV_ETC_USER_MMISET_LANGUAGE_NAME    "/etc/user/mmiset/language"
#define SDEV_ETC_USER_MMISET_MENU_NAME        "/etc/user/mmiset/menu"
#define SDEV_ETC_USER_MMISET_WALLPAPER_NAME   "/etc/user/mmiset/wallpaper"
#define SDEV_ETC_USER_MMISET_SCREENSAVER_NAME "/etc/user/mmiset/screensaver"
#define SDEV_ETC_USER_MMISET_LOGO_NAME        "/etc/user/mmiset/logo"
#define SDEV_ETC_USER_MMISET_SCREENLOGO_NAME  "/etc/user/mmiset/screenLogo"
#define SDEV_ETC_USER_ICON_DSSICON_NAME       "/etc/user/icon/dssicon"
#define SDEV_ETC_USER_ICON_KEYICON_NAME       "/etc/user/icon/keyicon"


#define SDEV_TAB_NAME                    "/tab"
#define SDEV_TAB_LOCAL_NAME              "/tab/local"
#define SDEV_TAB_LOCAL_CONTACT_NAME      "/tab/local/contact"
#define SDEV_TAB_LOCAL_GROUP_NAME        "/tab/local/group"
#define SDEV_TAB_LOCAL_GROUPCONTACT_NAME "/tab/local/groupcontact"
#define SDEV_TAB_LOCAL_CALLLOG_NAME      "/tab/local/callLog"
#define SDEV_TAB_LOCAL_BLACKLIST_NAME    "/tab/local/blackList"
#define SDEV_TAB_LOCAL_CALLBARRING_NAME  "/tab/local/callBarring"
#define SDEV_TAB_LOCAL_WHITELIST_NAME    "/tab/local/whiteList"
#define SDEV_TAB_LOCAL_SMS_NAME          "/tab/local/sms"
#define SDEV_TAB_LOCAL_MEMO_NAME         "/tab/local/memo"
#define SDEV_TAB_LOCAL_DOORACCESS_NAME   "/tab/local/doorAccess"
#define SDEV_TAB_LOCAL_REMOTEXML_NAME    "/tab/local/remoteXml"
#define SDEV_TAB_LOCAL_REMOTEXML_CUSTOM_NAME    "/tab/local/remoteXmlCustom"
#define SDEV_TAB_LOCAL_SPECIAL_CONTACT    "/tab/local/specialContact"
#define SDEV_TAB_LOCAL_CUSTOM_IMAGE_NAME    "/tab/local/image"

#define SDEV_TAB_HS_NAME                "/tab/hs"

#define SDEV_TAB_HS_EXT_NAME            "sipHsExtTable"
#define SDEV_TAB_HS_EXT_GROUP_NAME      "sipHsExtGroupTable"
#define SDEV_TAB_HS_EXT_REF_GROUP_NAME  "sipHsExtRefGroupTable"
#define SDEV_TAB_HS_EXT_LINE_NUM_NAME   "sipHsExtLineNumberTable"

#define SDEV_TAB_NET_NAME        "/tab/net"
#define SDEV_TAB_NET_XML_NAME    "/tab/net/xml"
#define SDEV_TAB_NET_LDAP_NAME   "/tab/net/ldap"
#define SDEV_TAB_NET_BLUETOOTH_NAME    "/tab/net/bluetooth"

#define SDEV_TAB_BW_DIRECTORY_NAME "/tab/bw/directory"
#define SDEV_TAB_BW_CALLLOG_NAME   "/tab/bw/calllogs"

/**
 * @brief 数据库名字
 */
#define DB_CONTACT_TABLE_NAME "contacts"
#define DB_GROUP_TABLE_NAME "groups"
#define DB_CONTACT_GROUP_TABLE_NAME "contact_group"
#define DB_BLACKLIST_TABLE_NAME "blackLists"
#define DB_CALLBARRING_TABLE_NAME "callBarrings"
#define DB_WHITELIST_TABLE_NAME "whiteLists"
#define DB_CALLLOG_TABLE_NAME "callLogs"
#define DB_MEMO_TABLE_NAME "memos"
#define DB_SMS_TABLE_NAME "smss"
#define DB_DOORACCESS_TABLE_NAME "doorAccesss"
#define DB_REMOTE_XML_TABLE_NAME "remoteXml"
#define DB_CONTACT_IMAGE_TABLE_NAME "customContactImage"
#define DB_REMOTE_XML_CUSTOM_TABLE_NAME "remoteXmlCustom"
#define DB_SPECIAL_CONTACT_TABLE_NAME "specialContacts"
#define DB_UNI_PIN_MAPPING_TABLE_NAME "uniPinMapping"

typedef struct sDbOpenedFileInfo{
    void *db;
    char *devDbName;
    char *fileName;
    taskId_t taskId;    /* 打开此数据库的任务ID, 要求只有此任务可以重复利用和关闭此数据库 */
    int32_t ref;        /* 使用当前Db的实例数量，如果DB支持多实例的话，同一个Db可以多次打开和关闭 */
}sDbOpenedFileInfo_t;

/**
 *@brief Ioctl的控制类型
 */
typedef enum sIoctlCmd{
    STORAGE_IOCTL_FILE_SIZE_GET,
    STORAGE_IOCTL_DELETE,
    STORAGE_IOCTL_EMPTY,
    STORAGE_IOCTL_UPDATED,              /* 产品在更新某个目录下的文件后调用此接口通知storage模块，并由storage模块Raise Event */
    STORAGE_IOCTL_FILE_LIST_GET,
    STORAGE_IOCTL_FILE_TOTAL_GET,
    STORAGE_IOCTL_FILE_PATH_GET,        /*获取文件所在的目录，不包括文件名字*/
    STORAGE_IOCTL_FILE_FULL_PATH_GET,   /*获取文件所在的目录，包括文件名字*/
    STORAGE_IOCTL_FILE_PATH_CREAT,      /*创建文件目录，不包含文件*/
    STORAGE_IOCTL_FILE_CHECK,           /*检查某文件是否存在*/
    STORAGE_IOCTL_FILE_PATH_CLEAR,      /*清空对应的目录*/
    STORAGE_IOCTL_PATH_BFREE_GET,       /*获取目录空间剩余大小*/
    STORAGE_IOCTL_PATH_BLOCKS_GET,      /*获取目录空间总大小*/
    STORAGE_IOCTL_FILE_NAME_GET,        /*获取文件名列表，参数类型sIoctlFileNameArg_t*/

    STORAGE_IOCTL_INVALID,              /* 最后一个，用于表示无效IOCTL */
}sIoctlCmd_e;

/**
 *@brief 系统命令类型
 */
typedef enum
{
    STORAGE_CMD_TAR,        /*解压缩命令*/
    
    STORAGE_CMD_INVALID,
    
}sSysCmdType_e;

/**
 *@brief 系统命令参数结构体
 */
typedef struct
{
    char option[E164_LEN_MAX];
    char param1[FILE_PATH_LEN_MAX];
    char param2[FILE_PATH_LEN_MAX];
    
}sSysCmdParam_t;

/**
 *@brief 打开文件函数类型
 *@param fileName 要打开的文件名
 *@param param 注册时传入的param会在此传回
 *@return 文件描述符，错误返回ERROR
 */
typedef int32_t (*sdevOpenFuncptr)(const char *fileName, void *param);
/**
 *@brief 文件读取函数类型
 *@param sd 文件描述符
 *@param fileOffset 从文件起始位置的偏移量，大于0有效，否则从当前位置读取。
 *@param buf 数据读到此buf内
 *@param maxLen 要读取的数据大小
 *@return 读取的数据大小
 */
typedef int32_t (*sdevReadFuncptr)(int32_t sd, int32_t fileOffset, addr_t buf, int32_t maxLen);
/**
 *@brief 文件写入函数类型
 *@param sd 文件描述符
 *@param fileOffset 从文件起始位置的偏移量，大于0有效，否则从当前位置写入。
 *@param buf 要写入的数据
 *@param maxLen 数据大小
 *@return 写入成功的数据大小
 */
typedef int32_t (*sdevWriteFuncptr)(int32_t sd, int32_t fileOffset, const addr_t buf, int32_t maxLen);
/**
 *@brief 关闭文件函数类型
 *@param sd 文件描述符
 *@return OK/ERROR
 */
typedef status_t (*sdevCloseFuncptr)(int32_t sd);
/**
 *@brief 文件控制函数类型
 *@param fileName 文件名
 *@param cmd 控制命令
 *@param args 其他参数
 *@return OK/ERROR
 */
typedef status_t (*sdevIoctlFuncptr)(const char *fileName, void *param, int32_t cmd, addr_t args);

/**
 *@brief 执行系统命令
 *@param fileName 文件名
 *@param cmd 控制命令
 *@param args 其他参数
 *@return OK/ERROR
 */
typedef status_t (*sdevCmdFuncptr)(sSysCmdType_e cmd, sSysCmdParam_t args);

typedef struct sdevFuncptr
{
    sdevOpenFuncptr open;
    sdevReadFuncptr read;
    sdevWriteFuncptr write;
    sdevCloseFuncptr close;
    sdevIoctlFuncptr ioctl;
    sdevCmdFuncptr cmd;
    
}sdevFuncptr_t;


/**
 *@brief 打开一个文件
 *@param sDevName 设备名。所有的name是一个有限集合，在本文件的开始处已经定义好了
         目前所有支持的设备的名字。
 *@param fileName 要打开的文件名
 *@return 文件描述符，错误返回ERROR
 */
int32_t sOpen(const char *sDevName, const char *fileName);

/**
 *@brief 从打开的文件内读取数据
 *@param sd 文件描述符
 *@param fileOffset 从文件起始位置的偏移量，大于0有效，否则从当前位置读取。
 *@param buf 数据读到此buf内
 *@param len 要读取的数据大小
 *@return 读取的数据大小
 */
int32_t sRead(int32_t sd, int32_t fileOffset, addr_t buf, int32_t len);

/**
 *@brief 从打开的文件内读取一行数据
 *@param sd 文件描述符
 *@param buf 数据读到此buf内
 *@param maxsize buf的长度
 *@return 读取的数据大小，未读到时返回ERROR.
 */
int32_t sReadLine(int32_t sd, char *buf, int32_t maxsize);

/**
 *@brief 向打开的文件内写入数据
 *@param sd 文件描述符
 *@param fileOffset 从文件起始位置的偏移量，大于0有效，否则从当前位置写入。
 *@param buf 要写入的数据
 *@param dataLen 数据大小
 *@return 写入成功的数据大小
 */
int32_t sWrite(int32_t sd, int32_t fileOffset, const addr_t buf, int32_t dataLen);

/**
 *@brief 关闭打开的文件
 *@param sd 文件描述符
 *@return OK/ERROR
 */
status_t sClose(int32_t sd);

/**
 *@brief 文件控制函数
 *@param sDevName 设备名
 *@param fileName 文件名
 *@param cmd 控制类型
 *@param args 其他参数
 *@return OK/ERROR
 */
status_t sIoctl(const char *sDevName, const char *fileName, sIoctlCmd_e cmd, addr_t args);

/**
 * @brief 执行系统命令函数
 * @param sDevName 设备名
 * @param cmd 系统命令
 * @param 命令参数
 * @return OK/ERROR
 */
status_t sCmd(const char *sDevName, sSysCmdType_e cmd, sSysCmdParam_t args);

/**
 *@brief 向storage模块注册Fs设备
 *@param sDevName 要注册的设备名
 *@param sFunc 文件操作函数集
 *@param param 此参数会在打开文件时传回
 *@return OK/ERROR
 */
status_t sdevRegister(const char *sDevName, const sdevFuncptr_t *sFunc, void *param);

/**
 *@brief 注销设备名为sDevName的设备
 *@param sDevName 设备名
 *@return OK/ERROR
 */
status_t sdevUnRegister(const char *sDevName);

/**
 *@brief 获取注册时传入的param
 *@param sDevName 设备名
 *@return 返回param
 */
void *sdevParamGet(const char *sDevName);




#define MAX_DB_ITEM_LEN 60
#define MAX_DB_BRACKET_LEN 16

typedef struct sDbResult{
    /**
     * @brief 
     *  it is one-dimentional string array, 
     *      it is not two-demontional char array, got from sqlite 3 internal API
     *      eg. select * from table user; which user table is (name vchar[40],number vchar[40])
     *      it will return 
     *      dbResult[0] = name
     *      dbResult[1] = number
     *      dbResult[2] = firstRecord.name
     *      dbResult[3] = firstRecord.number
     */
    char **result;
    int row;        /**< number of total records if dbResult is not NULL */
    int column;     /**< items nubmer of one record */
    char *erroMsg; /**< if function return is not OK, erroMsg present here */
}sDbResult_t;

/**
 *@brief search条件约束类型
 */
typedef enum{
    TYPE_ALL,
    TYPE_EQUAL,      /**< 条件相等 */
    TYPE_NOT_EQUAL,  /**< 条件不等 */
    TYPE_GREATER,    /**< 条件大于 */
    TYPE_LESS,       /**< 条件小于 */
    TYPE_LIKE,       /**< 条件相似，比如搜索name列以ki开头的名字searchInfo中的column="name"; columnValue="ki%"; 以ki结尾的columnValue="ki%"; */
    TYPE_END_LIKE,   /**< 条件相似，模糊查询, 比如搜索name列以ki结尾的名字searchInfo中的column="name"; columnValue="%ki" */
    TYPE_ANY_LIKE,   /**< 条件相似，模糊查询, 比如搜索name列中包含ki的名字searchInfo中的column="name"; columnValue="%ki%" */
    TYPE_IN,         /**< 条件是一个子集 */
    TYPE_REGEXP,     /**< 匹配正则表达式 */
    TYPE_NOT_LIKE,   /**< 条件不相似 */
    TYPE_INVALID     /**< 无效的条件 */
}searchType_e;
/**
 *@brief search结果排序 以searchInfo中的sortByColumn列 升序/降序 排列
 */
typedef enum{
    SORT_INVALID,
    SORT_ASC,
    SORT_DESC
}searchSort_e;
/**
 *@brief 子条件并存方式
 */
typedef enum{
    SUB_TYPE_INVALID,
    SUB_TYPE_AND,
    SUB_TYPE_OR,
    SUB_TYPE_WHERE_IN,
    SUB_TYPE_UNION,      /**< 合并两个或多个 SELECT 语句的结果，不返回任何重复的行 */
    SUB_TYPE_INNER_JOIN, /* 多表联立查询 */
}subSearchType_e;

/**
 *@brief 括号类型
 */
typedef enum{
    BRACKET_TYPE_INVALID,
    BRACKET_TYPE_LEFT,
    BRACKET_TYPE_RIGHT
}bracketsType_e;

/**
 *@brief 搜索范围 默认0，全局搜索
 */
typedef enum
{
    SEARCH_SCOPE_SUB = 0,   //递归
    SEARCH_SCOPE_ONE = 1,   //当前目录

}searchScope_e; 

/**
 *@brief 子条件
 *   例：AND tableName.column > 'columnValue'
 */
struct subSearchInfo;
typedef struct subSearchInfo subSearchInfo_t;
struct subSearchInfo{
    subSearchType_e subType; /**< 当前与其它条件关系 AND/OR */
    searchType_e type; /**< 当前条件类型 */
    char targetColumn[MAX_DB_ITEM_LEN]; /**< search结果为此列的值 */
    char tableName[MAX_DB_ITEM_LEN]; /**< 当前条件作用的表 */
    char column[MAX_DB_ITEM_LEN]; /**< 当前条件作用的列 */
    char columnValue[MAX_DB_ITEM_LEN]; /**< 当前条件约束值 */
    bool_t valueIsElement; /* 约束值是数据库元素，不需要用引号 */
    bracketsType_e brackets; /**< 括号添加的位置(左/右),必须在两个查询条件中分别设置左右括号, 不使用置为0 */
    char bracketValue[MAX_DB_BRACKET_LEN]; /**< 括号值,由使用者传入,可以在查询条件左/右添加多个同方向的括号 */
    subSearchInfo_t *next; /**< 指向下一个子条件 */
};

/**
 *@brief 搜索条件
 */
typedef struct searchInfo{
    searchType_e type; /**< 当前条件类型 */
    searchSort_e sort; /**< 搜索结果排序类型 升序/降序 */
    int32_t limitNums;
    int32_t offset;
    char targetColumn[MAX_DB_ITEM_LEN]; /**< search结果为此列的值 */
    char sortByColumn[MAX_DB_ITEM_LEN]; /**< 当排序类型有效时，必须在此指定有效的列名，结果会按此列的升序/降序排列 */
    char column[MAX_DB_ITEM_LEN]; /**< 当前条件作用的列 */
    char columnValue[URL_LEN_MAX]; /**< 当前条件约束值 */
    char groupByColumn[MAX_DB_ITEM_LEN]; /* 根据该列对结果集进行分组，即此列相同的结果只有一个 */
    bracketsType_e brackets; /**< 括号添加的位置(左/右),必须在两个查询条件中分别设置左右括号, 不使用置为0 */
    char bracketValue[MAX_DB_BRACKET_LEN]; /**< 括号值,由使用者传入,可以在查询条件左/右添加多个同方向的括号 */
    searchScope_e searchScope;  /**< 搜索范围 */
    subSearchInfo_t *subSearch; /**< 指向子条件 */
}searchInfo_t;

struct subDelCondition;
typedef struct subDelCondition subDelCondition_t;
typedef searchType_e deleteType_e;
typedef subSearchType_e subDelType_e;
/**
 *@brief 删除子条件
 */
struct subDelCondition{
    subDelType_e subType; /**< 当前与其它条件关系 AND/OR */
    deleteType_e type; /**< 当前条件类型 */
    char targetColumn[MAX_DB_ITEM_LEN]; /**< search结果为此列的值 */
    char tableName[MAX_DB_ITEM_LEN]; /**< 当前条件作用的表 */
    char column[MAX_DB_ITEM_LEN]; /**< 当前条件作用的列 */
    char columnValue[MAX_DB_ITEM_LEN]; /**< 当前条件约束值 */
    bracketsType_e brackets; /**< 括号添加的位置(左/右),必须在两个查询条件中分别设置左右括号, 不使用置为0 */
    char bracketValue[MAX_DB_BRACKET_LEN]; /**< 括号值,由使用者传入,可以在查询条件左/右添加多个同方向的括号 */
    subDelCondition_t *next; /**< 指向下一个子条件 */
};

/**
 *@brief 删除条件
 */
typedef struct
{
    deleteType_e type; /**< 当前条件类型 */
    char column[MAX_DB_ITEM_LEN]; /**< 当前条件作用的列 */
    char columnValue[URL_LEN_MAX]; /**< 当前条件约束值 */
    bracketsType_e brackets; /**< 括号添加的位置(左/右),必须在两个查询条件中分别设置左右括号, 不使用置为0 */
    char bracketValue[MAX_DB_BRACKET_LEN]; /**< 括号值,由使用者传入,可以在查询条件左/右添加多个同方向的括号 */
    subDelCondition_t *subCondition; /**< 指向子条件 */
}deleteCondition_t;

/**
 *@brief 存储字段名和对应字段值
 */
typedef struct
{
    char columnName[MAX_DB_ITEM_LEN]; /**< 字段名 */
    char columnValue[URL_LEN_MAX]; /**< 字段值 */
}columnValue_t;

/**
 *@brief 数据库ioctl的控制类型
 */
typedef enum {
    STORAGEDB_IOCTL_NET_PBOOK_MAX_NUM = 0, /**< 设置网络电话本缓存最大条数 */
    STORAGEDB_IOCTL_VACUUM, /**< 设置数据库文件在删除数据时是否自动变小，默认不变小 */

    /* 废弃的ioctl, 建议改用sDbClearTable接口 */
    STORAGEDB_IOCTL_CLEAR,  /* 清空对应的表或者数据库 */

    STORAGEDB_IOCTL_DELETE, /*删除数据库文件*/
}sDbIoctlCmd_e;
/**
 *@brief 打开数据库文件
 *@param fileName 数据库文件名
 *@param param 向storage模块注册时传过去的param会在open时传回来
 *@return 数据库指针
 */
typedef void *(*sdevDbOpenFuncptr)(const char *fileName, void *param);
/**
 *@brief 关闭数据库文件
 *@param db 数据库指针
 *@return OK/ERROR
 */
typedef status_t(*sdevDbCloseFuncptr)(void *db);
/**
 *@brief 开始数据库事务，begin操作
 *@param db 数据库指针
 *@return OK/ERROR
 */
typedef status_t(*sdevDbBeginTransactionFuncptr)(void *db);
/**
 *@brief 结束（提交）数据库事务，即end(commit)操作。end失败，自动rollback。
 *@param db 数据库指针
 *@return OK/ERROR
 */
typedef status_t(*sdevDbEndTransactionFuncptr)(void *db);
/**
 *@brief 执行数据库语句
 *@param db 数据库指针
 *@param cmdStr 数据库语句
 *@param pResult 结果回填到此结构体
 *@return OK/ERROR
 */
typedef status_t (*sdevDbExecFuncptr)(void *db, const char *cmdStr, sDbResult_t *pResult);
/**
 *@brief 释放sdevDbExec函数执行结果
 *@param pResult sdevDbExec函数回填的结果
 *@return OK/ERROR
 */
typedef status_t (*sdevDbFreeResultFuncptr)(sDbResult_t *pResult);
/**
 *@brief 添加新的行
 *@param db 数据库指针
 *@param tableName 表名
 *@param column 列数，即有多少个columnValue_t结构体数组
 *@param columnValueList 存储字段名和字段值的结构体数组的地址
 *@return 成功返回ID，失败返回-1
 */
typedef int32_t (*sdevDbAddRowFuncptr)(void *db, const char *tableName, int column, columnValue_t *columnValueList);
/**
 *@brief 删除指定的行
 *@param db 数据库指针
 *@param tableName 表名
 *@param id 行id
 *@return OK/ERROR
 */
typedef status_t (*sdevDbDeleteRowFuncptr)(void *db, const char *tableName, int id);
/**
 *@brief 删除特定条件的数据
 *@param db 数据库指针
 *@param tableName 表名
 *@param deleteInfo 删除条件
 *@return OK/ERROR
 */
typedef status_t (*sdevDbDeleteWithConditionsFuncPtr)(void *db, const char *tableName, deleteCondition_t *deleteCondition);
/**
 *@brief 获取指定id的行，行的值回填到columnValList参数
 *@param db 数据库指针
 *@param tableName 要查找数据的表名
 *@param id 指定的id
 *@param column 回填列数，即有多少个columnValue_t结构体数组
 *@param columnValueList 回填存储字段名和字段值的结构体数组的地址，需要调用者释放
 *@return OK/ERROR
 */
typedef status_t (*sdevDbGetRowFuncptr)(void *db, const char *tableName, int id, int *column, columnValue_t **columnValueList);

/**
 *@brief 获取指定id行的数据，结果返回到pResult
 *@param sdb sDB数据库指针
 *@param tableName 要查找数据的表名
 *@param id 指定的id
 *@param pResult 回填获取结果的结构体地址，需要调用者释放
 *@return OK/ERROR
 */
typedef status_t (*sdevDbGetRowResultFuncptr)(void *db, const char *tableName, int id, sDbResult_t *pResult);

/**
 *@brief 更新指定id的行，columnValList参数必须包含所有列的值
 *@param db 数据库指针
 *@param tableName 要更新数据的表名
 *@param id 指定的id
 *@param column 列数，即有多少个columnValue_t结构体数组
 *@param columnValueList 存储字段名和字段值的结构体数组的地址
 *@return OK/ERROR
 */
typedef status_t (*sdevDbSetRowFuncptr)(void *db, const char *tableName, int id, int column, columnValue_t *columnValueList);
/**
 *@brief 获取指定表的总行数
 *@param db 数据库指针
 *@param tableName 表名
 *@return 行数
 */
typedef int32_t (*sdevDbGetRowsTotalFuncptr)(void *db, const char *tableName);
/**
 *@brief 清除指定表的数据
 *@param db 数据库指针
 *@param tableName 表名
 *@return OK/ERROR
 */
typedef status_t (*sdevDbClearTableFuncptr)(void *db, const char *tableName);
/**
 *@brief 搜索满足特定条件的联系人信息
 *@param db 数据库指针
 *@param tableName 表名
 *@param info 搜索条件
 *@param result 搜索结果回填到该结构体
 *@return OK/ERROR
 */
typedef status_t (*sdevDbSearchFuncptr)(void *db, const char *tableName, searchInfo_t *info, sDbResult_t *pResult);
/**
 *@brief 数据库控制函数类型
 *@param fileName 数据库文件名
 *@param param 向storage模块注册时传过去的param会传回来
 *@param cmd 控制命令
 *@param args 其他参数
 *@return OK/ERROR
 */
typedef status_t (*sdevDbIoctlFuncptr)(const char *fileName, void *param, int32_t cmd, addr_t args);

/**
 *@brief db open不会load数据，此接口是在open后从服务器上获取顶层目录下的数据
 *@param db 数据库指针
 *@return OK/ERROR
 */
typedef status_t (*sdevDbLoadDataFuncptr)(void *db, const char *tableName);

/**
 * @brief 数据库表名字映射接口，将storage定义的名字映射为sdev自定义名字
 * @param char * name storage定义的名字
 * @return sdev自定义数据库表名
 */
 typedef status_t (*sdevDbTableNameMapFuncptr)(const char *tableName, char *devName, int32_t len);

typedef int32_t (*sdebDbUpdateFuncptr)(void *db, const char *tableName);

/**
 *@brief 获取联系人头像数据信息
 *@param db 数据库指针
 *@param tableName 表名
 *@param imageId 头像唯一标识
 *@param imageData 头像数据指针
 *@param user 用户名
 *@param password 密码
 *@return 长度
 */
typedef int32_t (*sdevDbGetImageFuncptr)(void *db, const char *tableName, char *imageId, void **imageData, char *user, char *password);

typedef struct sdevDbFuncptr
{
    sdevDbOpenFuncptr open;
    sdevDbCloseFuncptr close;
    sdevDbBeginTransactionFuncptr beginTransaction;
    sdevDbEndTransactionFuncptr endTransaction;
    sdevDbExecFuncptr exec;
    sdevDbFreeResultFuncptr freeResult;
    sdevDbAddRowFuncptr addRow;
    sdevDbDeleteRowFuncptr deleteRow;
    sdevDbDeleteWithConditionsFuncPtr deleteWithConditions;
    sdevDbGetRowFuncptr getRow;
    sdevDbGetRowResultFuncptr getRowResult;
    sdevDbSetRowFuncptr setRow;
    sdevDbGetRowsTotalFuncptr getRowsTotal;
    sdevDbClearTableFuncptr clearTable;
    sdevDbSearchFuncptr search;
    sdevDbIoctlFuncptr ioctl;
    sdevDbLoadDataFuncptr load;
    sdevDbTableNameMapFuncptr nameMap;
    sdebDbUpdateFuncptr update;
    sdevDbGetImageFuncptr getImage;
}sdevDbFuncptr_t;

struct sDbOpenedFileInfo;
typedef struct sDbOpenedFileInfo sDB;

/**
 *@brief 打开数据库文件
 *@param sDevDbName 设备名(向storageDb注册设备时的设备名)
 *@param fileName 数据库文件名
 *@return sDB数据库指针
 */
sDB *sDbOpen(const char *sDevDbName, const char *fileName);
/**
 *@brief 关闭数据库文件
 *@param sdb sDB数据库指针
 *@return OK/ERROR
 */
status_t sDbClose(sDB *sdb);
/**
 *@brief 开始数据库事务，begin操作
 *@param sdb sDB数据库指针
 *@return OK/ERROR
 */
status_t sDbBeginTransaction(sDB *sdb);
/**
 *@brief 结束（提交）数据库事务，即end(commit)操作。end失败，自动rollback。
 *@param sdb sDB数据库指针
 *@return OK/ERROR
 */
status_t sDbEndTransaction(sDB *sdb);
/**
 *@brief 执行数据库语句
 *@param sdb sDB数据库指针
 *@param cmdStr 数据库语句
 *@param pResult 结果回填到此结构体
 *@return OK/ERROR
 */
status_t sDbExec(sDB *sdb, const char *cmdStr, sDbResult_t *pResult);
/**
 *@brief 释放sDbExec函数执行结果
 *@param sdb sDB数据库指针
 *@param pResult sDbExec函数回填的结果
 *@return OK/ERROR
 */
status_t sDbFreeResult(sDB *sdb, sDbResult_t *pResult);
/**
 *@brief 添加新的行
 *@param sdb sDB数据库指针
 *@param tableName 表名
 *@param column 列数，即有多少个columnValue_t结构体数组
 *@param columnValueList 存储字段名和字段值的结构体数组的地址
 *@return 成功返回ID，失败返回-1
 */
int32_t sDbAddRow(sDB *sdb, const char *tableName, int column, columnValue_t *columnValueList);
/**
 *@brief 删除指定的行
 *@param sdb sDB数据库指针
 *@param tableName 表名
 *@param id 行id
 *@return OK/ERROR
 */
status_t sDbDeleteRow(sDB *sdb, const char *tableName, int id);

/**
 *@brief 删除特定条件的数据
 *@param sdb sDB数据库指针
 *@param tableName 表名
 *@param deleteInfo 删除条件
 *@return OK/ERROR
 */
status_t sDbDeleteWithConditions(sDB *sdb, const char *tableName, deleteCondition_t *deleteCondition);

/**
 *@brief 获取指定id的行，行的值回填到columnValList参数
 *@param sdb sDB数据库指针
 *@param tableName 要查找数据的表名
 *@param id 指定的id
 *@param column 回填列数，即有多少个columnValue_t结构体数组
 *@param columnValueList 回填存储字段名和字段值的结构体数组的地址，需要调用者释放
 *@return OK/ERROR
 */
status_t sDbGetRow(sDB *sdb, const char *tableName, int id, int *column, columnValue_t **columnValueList);

/**
 *@brief 获取指定id行的数据，结果返回到pResult
 *@param sdb sDB数据库指针
 *@param tableName 要查找数据的表名
 *@param id 指定的id
 *@param pResult 回填获取结果的结构体地址，需要调用者释放
 *@return OK/ERROR
 */
status_t sDbGetRowResult(sDB *sdb, const char *tableName, int id, sDbResult_t *pResult);

/**
 *@brief 更新指定id的行，columnValList参数必须包含所有列的值
 *@param sdb sDB数据库指针
 *@param tableName 要更新数据的表名
 *@param id 指定的id
 *@param column 列数，即有多少个columnValue_t结构体数组
 *@param columnValueList 存储字段名和字段值的结构体数组的地址
 *@return OK/ERROR
 */
status_t sDbSetRow(sDB *sdb, const char *tableName, int id, int column, columnValue_t *columnValueList);
/**
 *@brief 获取指定表的总行数
 *@param sdb sDB数据库指针
 *@param tableName 表名
 *@return 行数
 */
int32_t sDbGetRowsTotal(sDB *sdb, const char *tableName);
/**
 *@brief 清除指定表的数据
 *@param sdb sDB数据库指针
 *@param tableName 表名
 *@return OK/ERROR
 */
status_t sDbClearTable(sDB *sdb, const char *tableName);
/**
 *@brief 搜索满足特定条件的联系人信息
 *@param sdb sDB数据库指针
 *@param tableName 表名
 *@param info 搜索条件
 *@param result 搜索结果回填到该结构体
 *@return OK/ERROR
 */
status_t sDbSearch(sDB *sdb, const char *tableName, searchInfo_t *info, sDbResult_t *pResult);

/**
 *@brief 数据库控制函数
 *@param sDevDbName 设备名(向storageDb注册设备时的设备名)
 *@param fileName 数据库文件名 (特殊的: 网络电话本控制，fileName传NULL，控制整个类型的网络电话本)
 *@param cmd 控制类型
 *@param args 其他参数
 *@return OK/ERROR
 */
status_t sDbIoctl(const char *sDevDbName, const char *fileName, sDbIoctlCmd_e cmd, addr_t args);
/**
 *@brief 读取指定table的所有信息
 *@param sdb sDB数据库指针
 *@param tableName 表名
 *@return OK/ERROR
 */
status_t sDbLoadData(sDB *sdb, const char *tableName);

/**
 *@brief 将sdb的数据更新到dstDb的指定表dstTableName中
 *@param sdb sDB数据库指针
 *@param dstDb 保存sdb数据的数据库
 *@param dstTableName dstDb中对应的表名
 *@param index 同一类型多个实例的数据库索引，例如remote xml phonebook 1~N
 *@return 电话本条数
 */
int32_t sDbUpdate(sDB *sdb, const char *tableName);

/**
 *@brief 获取联系人头像信息
 *@param sdb sDB数据库指针
 *@param tableName 表名
 *@param imageId 头像id
 *@param imageData 存放头像数据指针
 *@param user 用户名
 *@param password 密码
 *@return 头像数据长度
 */
int32_t sDbGetImage(sDB *sdb, const char *tableName, char *imageId, void **imageData, char *user, char *password);

/**
 *@brief 向storage模块注册Db设备
 *@param sDevDbName 设备名
 *@param sFunc 数据库操作函数集
 *@param param 调用sdevDbOpenFuncptr函数时会回传
 *@return OK/ERROR
 */
status_t sdevDbRegister(const char *sDevDbName, const sdevDbFuncptr_t *sFunc, void *param);
/**
 *@brief 注销设备名为sDevDbName的设备
 *@param sDevDbName 设备名
 *@return OK/ERROR
 */
status_t sdevDbUnRegister(const char *sDevDbName);

/**
 *@brief 数据库支持多实例属性设置接口
 *@param sDevDbName 设备名
 *@param support 是否支持多实例
 *@return OK/ERROR
 */
status_t sdevDbSupportMultiInstanceSet(const char *sDevDbName, bool_t support);

/**
 * @brief storage模块发生变化事件名
 */
#define STORAGE_CHANGED_EVENT       "STORAGE_CHANGED_EVENT"


/**
 * @brief storage模块发生变化事件参数
 */
typedef struct
{
    char nameOfChanged[FILE_PATH_LEN_MAX];  /* 发生变化的sdev name */
    void *param;    /* 发生变化的其他参数，暂时未用 */
}sEventParam_t;

/**
 *@brief 初始化storage模块
 */
status_t storageModuleInit();

typedef struct
{
    char *pattern;    //文件名或通配符，多个用'|'分隔
    ulist_t *fileList;
}sIoctlFileNameArg_t;

#ifdef __cplusplus
}
#endif

#endif
