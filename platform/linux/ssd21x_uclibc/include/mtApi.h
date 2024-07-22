#ifndef _MT_API_H_
#define _MT_API_H_

#ifdef __cplusplus
extern "C" {
#endif
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#define MT_INFO_EVENT            "MT_INFO_EVENT"

#define KEY_LEN_MAX     256

typedef enum
{
    MT_FILE_SUBTYPE_IMAGE = 0,
    MT_FILE_SUBTYPE_WALLPAPER,
    MT_FILE_SUBTYPE_ICON,
    MT_FILE_SUBTYPE_SCREENSAVER,
}mtUpdateFileSubType_e;

/**
 * @brief mt升级文件类型
 */
typedef enum mtUpdateFileType
{
    MT_FILE_UPDATE_NONE,
    MT_FILE_UPDATE_CFG,
    MT_FILE_UPDATE_DEFAULT_CFG,
    MT_FILE_UPDATE_DEVICE_CFG,
    MT_FILE_UPDATE_SYS,
    MT_FILE_UPDATE_ETC,
    MT_FILE_UPDATE_CTT,
    MT_FILE_UPDATE_EXP, /* 扩展板相关文件升级 */
    MT_FILE_UPDATE_USERLIST,
    MT_FILE_UPDATE_DPEER,
    MT_FILE_UPDATE_CARDLIST,
    MT_FILE_UPDATE_PSWDLIST,
    MT_FILE_UPDATE_FACELIST,
    MT_FILE_UPDATE_BOOT_LOGO,
    MT_FILE_UPDATE_PROFILELIST,
    MT_FILE_UPDATE_BLACKLIST,
    MT_FILE_UPDATE_WHITELIST,
    MT_FILE_UPDATE_CALLBARRING,
    MT_FILE_UPDATA_SCREENSAVER_XML,
}mtUpdateFileType_e;

/**
 * @brief 调用mt接口的来源
 */
typedef enum mtUpdateInterface
{
    MT_UPDATE_INTERFACE_NONE,                   
    MT_UPDATE_INTERFACE_WEB,                    
    MT_UPDATE_INTERFACE_AP,
    MT_UPDATE_INTERFACE_CONFIG,//以后不会使用
    MT_UPDATE_INTERFACE_TR069,
    MT_UPDATE_INTERFACE_OTA,
    MT_UPDATE_INTERFACE_ATE,
}mtUpdateInterface_e;

/**
 * @brief 调用mt接口的来源模式
 */
typedef enum mtUpdateForm
{
    MT_UPDATE_FROM_NONE,
    MT_UPDATE_FROM_FD,
    MT_UPDATE_FROM_URL,
}mtUpdateFrom_e;

typedef enum mtUpdateType
{
    MT_UPDATE_TYPE_NONE,
    MT_UPDATE_TYPE_FIRMWARE,
    MT_UPDATE_TYPE_CONFIG,
    MT_UPDATE_TYPE_CERTIFICATE,
    MT_UPDATE_TYPE_BACKGROUND,
    MT_UPDATE_TYPE_PHONEBOOK,
    MT_UPDATE_TYPE_RINGTONE,
}mtUpdateType_e;

/**
 * @brief mt的升级返回结果
 */
typedef enum mtUpdateResult
{
    MT_UPDATE_RESULT_OK = 1,  
    MT_UPDATE_RESULT_NONE = 0,    
    MT_UPDATE_RESULT_ERROR = -1,  
    MT_UPDATE_RESULT_BUSY = -2,
    MT_UPDATE_RESULT_FILE_INVALID = -3,
    MT_UPDATE_RESULT_LOGIN_DENIED = -4,
    MT_UPDATE_RESULT_SPACE_INSUFFICIENT = -5,
    MT_UPDATE_RESULT_XML_TO_TXT_ERROR =-6,
    MT_UPDATE_RESULT_SAME_FILE=-7,
    MT_UPDATE_RESULT_ERROR_CONTACT_FULL = -8,
    MT_UPDATE_RESULT_DOT_TO_TXT_ERROR =-9,
    MT_UPDATE_RESULT_FILE_LARGE = -10,
    MT_UPDATE_RESULT_USER_LIST_FULL = -18,
    MT_UPDATE_RESULT_PERIOD_LIST_FULL = -19,
}mtUpdateResult_e;

/**
 * @brief mt的升级模式
 */
typedef enum mtFileUpdateMode{

    MT_FILE_UPDATE_BLOCKING,
    MT_FILE_UPDATE_NOBLOCKING,
    
}mtFileUpdateMode_e;

/**
 * @brief mt的状态
 */
typedef enum mtState
{
    MT_STATE_IDLE = 0,
    MT_STATE_RUNNING,
    MT_STATE_DOWNLOADING,
    MT_STATE_UPDATING,
    MT_STATE_UPDATING_WHILE_DOWNLOADING,
    MT_STATE_UPLOADING,
    MT_STATE_COMPLETED,
    MT_STATE_TERMINATED,
    MT_STATE_INTERRUPTED,  /*被人为中断*/
    MT_STATE_MAX,
}mtState_e;


typedef struct mtUpadateTaskContext mtUpadateTaskContext_t;

typedef bool_t (*mtEventInformableCheckCb)(mtUpadateTaskContext_t *);

/**
 * @brief 存储mt当前正在升级的信息
 */
struct mtUpadateTaskContext
{
    mtState_e mtState;                      /*mt状态*/
    mtUpdateFileType_e fileType;            /*文件类型*/
    mtUpdateFileSubType_e subType;          /* 升级文件的具体类型 */
    mtUpdateInterface_e infc;               /*升级的接口*/
    mtUpdateFrom_e from;                    /*接口模式，fd 或者 url*/
    int32_t fd;
    char fileName[FILE_NAME_LEN_MAX];       /*下载的文件名*/
    char *sdevPathName;                     /*目的目录名*/
    char *digest;                           /*MD5值 32位*/
    char key[KEY_LEN_MAX];                  /*加密的密钥*/     
    char url[URL_LEN_MAX];
    char user[USERNAME_LEN_MAX];
    char password[PASSWORD_LEN_MAX];
    char boundary[BOUNDARY_LEN_MAX];        /*边界*/
    int32_t *progress;                      /*进度百分比  0~100*/
    int32_t fileSize;                       /*文件大小(Byte)*/

    mtEventInformableCheckCb informCheck;
    mtUpdateResult_e updateResult;          /*更新的结果*/   
};


/**
 * @brief 用于存放请求mt进行更新的数据
 */
typedef struct mtRequestInfo
{
    mtFileUpdateMode_e mode;                /*调用模式，阻塞和非阻塞*/
    mtUpdateInterface_e infc;               /*升级的接口，ap,web...*/
    mtUpdateFrom_e from;                    /*升级的调用来源,fd或者url*/
    mtUpdateFileType_e fileType;            /*升级的文件类型，cfg,etc,sys,ctt*/
    mtUpdateFileSubType_e subType;          /* 具体升级的文件类别 */
    char *fileName;
    char *sdevPathName;                     /*目的目录名*/
    char *digest;                           /*MD5值 32位*/
    char *key;                              /*加密文件的密钥*/ 
    int32_t retryTimes;
    bool_t notifiedState[MT_STATE_MAX];
    int32_t fileSize;                       /*文件大小(Byte)*/
    mtUpdateType_e updateType;
    union
    {
        struct 
        {
            char *url;
            char *user;
            char *password;
        }fromUrl;
        
        struct
        {
            int32_t fd;
            char *boundary;
        }fromFd;
    }requestParam;

    mtEventInformableCheckCb informCheck;
}mtRequestInfo_t;

typedef mtUpdateResult_e (*fileUpdateFuncCb)(mtUpadateTaskContext_t *);
typedef bool_t (*webFileUpdateFuncCb)(char *);

const char *mtUpdateResultString(int32_t result);
const char *mtFileUpdateTypeString(int32_t type);
const char *mtInterfaceString(mtUpdateInterface_e infc);
const char *mtStateString(mtState_e state);
const char *mtUpdateModeString(mtFileUpdateMode_e mode);
const char *mtUpdateFromString(mtUpdateFrom_e from);
int32_t mtFileDownloadErrorCode();
status_t mtHttpSendMsgHeader(int32_t sock, char *pResponseLine, char *pContentType, char *pContentLength, char *pExtra);
status_t mtHttpSendMsgBody(int32_t sock, char *pBody, int32_t len);

/**
 * @brief 通过fd读取限制大小的文件
 * @param fd 文件描述符
 * @param buffer 存储空间指针
 * @param maxsize 指定最大读取
 * @return 读取多少字节
 */
int32_t mtReadNormalData(int fd,char *buffer, int maxsize);
/**
 * @brief 通过fd读取不限制大小的文件
 * @param fd 文件描述符
 * @param buffer 存储空间指针
 * @return 读取多少字节
 */
int32_t mtReadWithoutSize(int fd,char **buffer);

/**
 * @brief 上报mt当前状态
 * @param state mt状态
 */
void mtEventRaise(mtState_e state);

/**
 * @brief 通过url获得文件描述符fd
 * @param url 从此变量截取文件名
 * @param user 用户名
 * @param passwd 认证密码
 * @param progress 进度百分比 0~100
 * @param 文件描述符
 */
int32_t mtGetFdFromUrl(char *url, char *user, char *passwd, int32_t *progress);
/**
 * @brief 分析URL 判断是否为我们支持的协议 从中可以获得主机地址，文件，用户名，口令等信息,Url format  http://user:password@serverip/file 
 * @param fullUrl 完整的url
 * @param dstUrl 分解后的url
 * @param fileName 从完整url中解析出来的文件名
 * @param user 从完整url中解析出来的用户名
 * @param password 从完整url中解析出来的密码
 * @param withSuffix 文件名解析规则是否带后缀 True只有带后缀及不带后缀的特殊文件名才做为文件名处理/False表示'/'后存在内容都当做文件名处理
 * @return 返回结果 OK/ERROR
 */
status_t mtUrlParse(char *fullUrl, char *dstUrl, char *fileName, char *user, char *password, bool_t withSuffix);

/**
 * @brief 请求mt进行升级的接口
 * @param requestInfo 升级所需要的信息结构
 * @return 返回升级的结果
 */
mtUpdateResult_e mtUpdateRequest(mtRequestInfo_t *requestInfo);

/**
 * @brief WEB请求mt进行升级的接口
 * @param info 升级所需要的信息
 * @return 返回升级的结果
 */
status_t mtWebUpdateRequest(char *info);


/**
 * @brief 获取下载进度，范围(0到100)
 * @param void
 * @return 返回进度百分比，失败返回-1
 */
int32_t mtUpdateProgressGet();

/**
 * @brief 注册各个产品自己的升级函数
 * @param fileType 文件类型
 * @param fileName 文件名字，文件全名或后缀名(.suffix)
 * @param fileUpdateFunc 升级函数
 * @return 返回ok or error
 */
status_t mtUpdateFuncRegister(mtUpdateFileType_e fileType, char *fileName, fileUpdateFuncCb  fileUpdateFunc);

/**
 * @brief 产品可注册自己的网页本地升级函数
 * @param fileUpdateFunc 升级函数
 * @return 返回ok or error
 */
status_t mtWebUpdateFuncRegister(webFileUpdateFuncCb FileUpdateFunc);

/**
 * @brief 计算内存中信息的Digest
 * @param address 要计算Digest的内容地址
 * @param length 要计算Digest的内容长度
 * @digest 存放Digest的地址
 */
void mtGetHEXDigestByMemory(char *address,long int length, char *digest);

/*
 * @brief 去服务器取下载文件的digest
 * @param 取digest的URL
 * @param digest 本地的digest
 * @param 服务器访问的用户名
 * @param 服务器访问的密码
 * @retrun 如果digest一样返回OK，否则返回ERROR
 */
status_t mtCheckDigestFromUrl(char *url, char *digest, char *user, char *passwd);

/*
 * @brief 获取mt的状态
 * @param void
 * @return 返回mt的状态枚举类型
 */
mtState_e mtCurrentStateGet();

/**
 * @brief MT模块的初始化
 * @return 返回初始化结果
 */
status_t mtModuleInit();

/**
 * @brief MT模块卸载
 * @return 返回初始化结果
 */
status_t mtModuleUninit();

/**
 * @brief 释放mtRequestInfo_t结构
 * @param info
 */
void mtRequestInfoFree(mtRequestInfo_t *info);

#ifdef __cplusplus
}
#endif

#endif 
