#ifndef _TR69_API_H
#define _TR69_API_H

//#include <time.h>
#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define TR069_NEWEGSLOG_NAME "InternetGatewayDevice.X_VENDOR_SPECIFIC.DoorPhone.NewEgsLog"

typedef int (*TR069FUNCPTR) (int , char *);

/**
 * @brief 获取系统中内置或用户自定义的设备证书完整路径的回掉函数定义
 * @param char * 保存路径缓冲区
 * @param size_t 缓冲区大小
 */
typedef void (*tr069GetDeviceCertFullPathFuncPtr)(char *, size_t);

/**
 * @brief 获取系统中内置或用户自定义的信任证书列表文件完整路径的回掉函数定义
 * @param char * 保存路径缓冲区
 * @param size_t 缓冲区大小
 * @return 是否启用信任证书
 */
typedef int (*tr069GetPermissionFileFullPathFuncPtr)(char *, size_t);

/**
 * @brief 响应ACS反向访问WEB的回掉函数定义
 * @param 与ACS建立连接的socket，ACS将HTTP请求发送至此socket
 * @return OK成功/ERROR失败
 */
typedef status_t (*tr069AcsReverseAccessFuncPtr)(int sock);

/* Has the ACS been contacted,
* This is used to determine the type of Inform Event on 
* startup.
*/
typedef enum {
    eACS_NEVERCONTACTED = 0,
    eACS_CONTACTED,          /* NOTICE: These enum are order dependent*/
    eACS_DOWNLOADREBOOT,
    eACS_SETVALUEREBOOT,
    eACS_ADDOBJECTREBOOT,
    eACS_DELOBJECTREBOOT,
    eACS_RPCREBOOT
} eACSContactedState;       /* NOTICE: These enum are order dependent*/

typedef enum
{
    TR069_NOT_INIT = 0,     /* TR069任务未启动 */
    TR069_INITIALIZED,      /* TR069任务已启动, 但未启用TR069功能 */
    TR069_RUNNING,          /* 已启用TR069功能 */
    TR069_WAIT_CLOSE,       /* 关闭TR069功能，但由于会话未结束，处于等待状态，待会话结束后变为stopped状态 */
    TR069_STOPPED,          /* 关闭TR069功能，且没有任何会话存在 */
}tr069Status_e;

typedef enum
{
    TR069_MSG_NONE = 0,
    TR069_ACS_ADDR_FAILED = 1,              /*地址错误 状态会进入stop*/
    TR069_ACS_AUTH_FAILED = 2,              /*验证错误 状态会进入stop*/
    TR069_ACS_CONNECT_FAILED = 3,           /*连接失败*/
    TR069_ACS_CONNECT_SUCCESS = 4,          /*连接成功*/
    TR069_ACS_POST_FAILED = 5,              /*发送消息失败*/
    TR069_ACS_POST_SUCCESS = 6,             /*发送消息成功*/
    TR069_ACS_FIRMWARE_CHECK_FAILED = 7,    /*版本检查失败*/
    TR069_ACS_FIRMWARE_CHECK_SUCCESS = 8,   /*版本检查成功*/
    TR069_ACS_DOWNLOAD_START = 9,           /*开始下载*/
    TR069_ACS_UPLOAD_START = 10,             /*开始上传*/
    TR069_ACS_CLOSE = 11,                    /*进入stop状态*/
    TR069_ACS_VENDOR_CODE = 12,              /*厂商特定的code*/
    TR069_ACS_CONNECT_DISCONNECT = 13,       /*与acs链接正常断开*/
    TR069_ACS_DOWNLOAD_FINISH = 14,           /*下载完成*/
    TR069_ACS_INFORM_SENDING_PERIOD = 15,     /*cpe周期通知acs时的提前准备*/
    TR069_ACS_INITIATIVE_CONNECT_CPE = 16,    /*tr069服务器主动链接CPE(话机)(即tr069反向连接)*/
    TR069_ACS_PENDING_EVENT=17,               /*连接acs失败时有 event 需要发送*/
}tr069MsgType_e;

#define instanceIDMASK "##"

typedef enum {
    TRX_OK=0,
    TRX_REBOOT,
    TRX_ERR
}TRX_STATUS;

typedef enum {
    tUnknown=0,
    tObject,
    tString,
    tInt,     
    tUnsigned,
    tBool,
    tDateTime,
    tBase64,
    tInstance,
    tStringSOnly    /* Set strings only */
} eTRxType;

typedef struct InstanceDesc {
    struct      InstanceDesc *next;
    struct      InstanceDesc *parent;
    int         instanceID;             /* instance index 1、2、3、... */
    void        *hwUserData;            /* user Handle, can save some information */
} InstanceDesc;

typedef struct InstanceDope {
    struct InstanceDope *next;
    InstanceDesc *instance;  /* set to currentInstance Desc*/
    char *pdata;
    unsigned notification:2;
    unsigned accessListIndex:1;
} InstanceDope;

typedef union TRxPAttrib {
    struct Attrib {
    eTRxType    etype:8;
    unsigned    slength:16;
    unsigned    inhibitActiveNotify:1; /* set to always inhibit change notification: use on counters */
    unsigned    notification:2;
    unsigned    accessListIndex:1;  /* is 0 for no Subscriber access or 1 to enable */
                                    /* subscriber access */
    } attrib;
    InstanceDesc    *instance;      /* 节点的instance起始指针，内部是一个链表，instance节点的链表 */
} TRxPAttrib;

typedef TRX_STATUS (*TRxSETFUNC)(const char *value);
typedef TRX_STATUS (*TRxGETFUNC)(char **value);
#define TRXGFUNC(XX) TRX_STATUS XX (char **)
#define TRXSFUNC(XX) TRX_STATUS XX (const char *)

typedef struct TRxObjNode {
    const char  *name;
    TRxPAttrib  paramAttrib;
    TRxSETFUNC  setTRxParam;    /* only set if parameter is writeable */
    TRxGETFUNC  getTRxParam;
    void        *objDetail;     /* TRxObjNode *, subNode detail */
    InstanceDope *instanceDope;
} TRxObjNode;

typedef void (*tr069EventHandler)(void*);

/**
 * @brief 主动检查版本
 */
void tr069FirmwareCheck();

/**
 * @brief 从tr069服务器下载文件升级完成后，话机向tr069服务器发送升级结果
 * @param result 升级成功或失败信息
 */
void tr069ComfirmDownload(int result);
/**
 * @brief 注册tr069状态处理函数
 * @param func 注册函数
 */
void tr069StatusUpdateFuncSet(TR069FUNCPTR func);

/**
 * @brief tr069启动函数
 */
int tr069Perform();
/**
 * @brief tr069关闭函数
 */
void tr069Close();

/**
 * @brief 结束一个TR069会话
 */
void stopTR069Session(void *param);

/**
 * @brief tr069初始化函数
 */
void tr069Init();

/**
 * @brief 创建tr069任务函数
 */
status_t tr069TaskSpawn(void);

/**
 * @brief tr069lib配置初始化
 */
void tr069ConfigProcess();

/**
 * @brief 非tr069模块自身的配置发生变化时，tr069的处理;
 */
void unTr069ConfigChange();

/**
 * @brief tr069lib配置变化后的处理;
 * @return 1,需要重启tr069，return 0 不需要；
 */
int Tr069libConfigChange();

/**
 * @brief tr069acsServerType改变;
 * @param value(1:电信，0:普通);
 */
void informAcsServerTyreChange(int value);

/**
 * @brief 修改acs的url，user和password，并重新连接;
 * @param url 
 * @param username
 * @param password
 */
void tr069ConnectAcsServer(char *url, char *user, char *password);

/**
 * @brief 通知tr069按指定url链接
 * @param url 
 * @param username
 * @param password
 */
void sendConnectionRequestInfom(char *url, char *username, char *password);

/**
 * @brief 把tr06配置恢复为主服务器配置
 */
void tr069ConfigurationRestoreThePrimaryServer();

/**
 * @brief 获取现在运行的acsUrl
 */
char *currentAcsUrl();

/**
 * @brief tr069状态跟新
 * @param  type tr069状态
 * @param  param 传递的参数(一般填(""))
 */
void  tr069StatusUpdate(int type, char * param);

/**
 * @brief 门禁网页Dial Peer添加一个，tr069这边添加一个DialPeer list节点，做到tr069与网页同步
 */
int addDialPeerSync();

/**
 * @brief 门禁网页上Dial Peer删除一个，tr069也删除一个DialPeer list节点，龅絫r069与网页同步
 * @param num 删除第几个。
 */
int delectDialPeerSync(int num);

/**
 * @brief 获取tr069任务状态。(如，TR069_NOT_INIT:tr069未初始化，TR069_INITIALIZED:正在初始化，等等) 
 */
int getTr069TaskStatus();

/**
 * @brief tr069重新启动时使用setTime函数设置。 
 */
void tr069SetTime(tr069EventHandler func,void *handle, int ms);

/**
 * @brief 开门日志实时上传
 */
void tr069UploadNewEgsLog(void);

/**
 * @brief 检查acs url的活跃状态，即是否可连接
 * @param url acsUrl
 */
int isTr069AcsUrlActive(const char *url);

/**
 * @brief 发送 informPendingEventLists 保存的 event
 * @param user 用户名
 * @param pwd 密码
 * @param url acsUrl
 */
void tr069PendingEventAcsServer(const char *user, const char *pwd, const char *url);

/**
 * @brief 如果设备处于连接状态，inform会保存在informPendingEventLists，但是相同event code只能保存一个，
          使用parameterName注册，向informPendingEventLists添加parameterName消息          不限制数量
 * @param parameterName 参数名
 */
void addInformPendingListFilter(const char *parameterName);

/**
 * @brief 删除使用addInformPendingListFilter注册的parameterName
 * @param parameterName 参数名
 */
void delInformPendingListFilter(const char *parameterName);

/**
 * @brief 注册 tr069 产品节点初始化处理函数
 * @param func 注册函数
 */
void tr069VendorSpecificInitFuncSet(FUNCPTR func);

/**
 * @brief 获取 acsDeviceName.X_VENDOR_SPECIFIC 下的可用节点，获取到后填充节点信息
 * @return 成功返回可用节点地址，失败返回 NULL
 */
TRxObjNode *tr069VendorSpecificAvailableObjNodeGet(void);

/**
 * @brief 创建新的 InstanceDesc 并链接到节点 n
 * @return 成功返回 InstanceDesc 地址，失败返回 NULL
 */
InstanceDesc *tr069GetNewInstanceDesc(TRxObjNode *n, InstanceDesc *parent, int id);

/**
 * @brief 获取参数树种最后一个遍历的 InstanceDesc
 * @return InstanceDesc 地址
 */
InstanceDesc *tr069GetCurrentInstanceDesc(void);

/**
 * @brief 删除 InstanceDope
 */
void tr069DeleteDope(TRxObjNode *n, InstanceDesc *idp);

/**
 * @brief 检查 InstanceDesc 与推送到 instanceStack 的 InstanceDesc 是否相同
 * @return 0：没有发现 parents，1：parents 相同
 */
int tr069CheckInstancePath(InstanceDesc *idp);

/**
 * @brief 获取 rpcAction->parameterKey
 * @return parameterKey 地址
 */
char *tr069RpcActionParameterKeyGet(void);

/**
 * @brief 释放 rpcAction->parameterKey 并将指针置空
 */
void tr069RpcActionParamterKeyFree(void);

/**
 * @brief 获取ACS服务器类型名
 * @return 类型名字符串
 */
char *acsDeviceName();

/**
 * @brief 服务端控制客户端失败时设置故障代码，返回错误信息携带错误原因
 * @param faultCode 故障代码
 * @param faultSubCode 故障子码
 */
void tr069CpeFaultCodeSet(int faultCode, int faultSubCode);

/**
 * @brief 服务端控制客户端，配置保存失败时设置故障代码，返回错误信息携带错误原因
 * @param paramName TR069参数名
 * @param faultCode 故障代码
 * @param faultSubCode 故障子码
 */
void setTr069CpeFaultByParamName(const char *paramName, int faultCode, int faultSubCode);

/**
 * @brief 获取系统中内置或用户自定义的设备证书完整路径的回掉函数注册
 * @param func 注册函数
 */
void tr069GetDeviceCertFullPathFuncRegister(tr069GetDeviceCertFullPathFuncPtr func);

/**
 * @brief 获取系统中内置或用户自定义的信任证书列表文件完整路径的回掉函数注册
 * @param func 注册函数
 */
void tr069GetPermissionFileFullPathFuncRegister(tr069GetPermissionFileFullPathFuncPtr func);

/**
 * @brief 响应ACS反向访问WEB的回掉函数注册
 * @param func 注册函数
 */
void tr069AcsReverseAccessFuncRegister(tr069AcsReverseAccessFuncPtr func);

/**
 * @brief 获取eSight设置参数flag
 */
bool_t tr069EsightSetParamFlagGet(void);

/**
 * @brief eSight设置参数flag清零
 */
void tr069EsightSetParamFlagClear(void);

/**
 * @brief eSight配置改变处理，不发送inform
 */
void tr069EsightLibConfigChange(void);

/**
 * @brief 网页Account添加一个，tr069添加一个Account list节点，做到tr069与网页同步
 */
status_t tr069AccountSyncAdd(void);

/**
 * @brief 网页Account删除一个，tr069删除一个Account list节点，做到tr069与网页同步
 * @param num 删除第几个
 */
status_t tr069AccountSyncDelete(int32_t num);

#ifdef __cplusplus
}
#endif

#endif
