
#ifndef H_HSM_EXT_INFO
#define H_HSM_EXT_INFO

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "ulist.h"
#include "sipApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

/*******************************************************************************
  这里用到了两种ID
  分机检索ID: 用于唯一标识一个分机设备信息的ID;
  分机账号ID: 用于分机设备注册SIP账号的ID, 分机默认用此ID对应的号码注册SIP;
*******************************************************************************/

#define HSM_EXT_DELETE_EVENT    "HSM_EXT_DELETE_EVENT"
#define HSM_EXT_MANAGE_CHANGED_EVENT    "HSM_EXT_MANAGE_CHANGED_EVENT"

/* 分机接口返回结果定义 */
typedef enum
{
    HSM_EXT_RET_OK = 0,
    HSM_EXT_RET_MAC_ABSENCE,
    HSM_EXT_RET_ALREADY_EXIST,
    HSM_EXT_RET_ID_CONFLICT,
    HSM_EXT_RET_ID_INVALID,
    HSM_EXT_RET_ID_FULL,
    HSM_EXT_RET_DEVICE_FULL,
    HSM_EXT_RET_INVALID_PARAM,
    HSM_EXT_RET_NO_MEM,
    HSM_EXT_RET_DB_ERROR,
    HSM_EXT_RET_LINE_INFO_CONFLICT,
    HSM_EXT_RET_MAC_INVALID,
    HSM_EXT_RET_NOT_EXIST,
    HSM_EXT_RET_DEVICETYPE_INVALID,
    HSM_EXT_RET_DEVICEID_INVALID,    
}hsmExtRet_e;


/**
 * @ breif 区分不同终端设备时使用的标识符类型
 */
typedef enum
{
    HSM_DEVICE_ID_TYPE_INVALID = -1,
    HSM_DEVICE_ID_TYPE_MAC = 0, /* 使用终端设备的mac作为标识符 */
    HSM_DEVICE_ID_TYPE_IPUI,    /* 使用终端设备的ipui码作为标识符 */
    HSM_DEVICE_ID_TYPE_IMEI,    /* 移动手机设备的唯一标识 */
    
    HSM_DEVICE_ID_TYPE_MAX,
}hsmDevIdType_e;


/* 分机的在线信息 */
typedef enum
{
    HSM_EXT_STATUS_OFFLINE = 0,
    HSM_EXT_STATUS_ONLINE,
    HSM_EXT_STATUS_DETECTING,
}hsmExtStatus_e;

typedef enum
{
    HSM_EXT_LINE_REGISTERED = 0,
    HSM_EXT_LINE_UNREGISTERED,
}hsmExtLineState_e;

typedef enum
{
    HSM_EXT_LINE_MODE_SHARE = 0,    /* 热点共享账号，需要检查号码是否和外线号码冲突 */
    HSM_EXT_LINE_MODE_MONOPOLY,     /* 独立账号，每条线路所用号码和服务器信息不需要检查冲突 */
}hsmExtLineMode_e;

typedef enum
{
    HSM_EXT_CALL_IDLE = 0,
    HSM_EXT_CALL_OUTGOING,
    HSM_EXT_CALL_INCOMING,
    HSM_EXT_CALL_ESTABLISHED,
}hsmExtCallState_e;

typedef enum
{
    HSM_CALL_END_NORMAL = 0,
    HSM_CALL_END_ANSWERED_ELSE_WHERE,
    HSM_CALL_END_FORWARDED,
}hsmExtCallEndReason_e;

typedef struct
{
    int32_t extId;
    int32_t line;   /* 0~N */
    char *number;   /* 用户自定义号码/分机id */
    char *name;     /* 用户自定义的名字 */
    
    hsmExtLineState_e state;
}hsmExtLineInfo_t;

typedef struct
{
    int32_t extId;      /* 通话的分机ID */
    int32_t remoteExtId;/* 通话远端是分机设备时, 此值表示远端分机id; 否则值为-1 */
    int32_t line;       /* 0~N; 热点呼叫所使用的sip线路值(外线) */
    char remoteNum[E164_LEN_MAX];    /* 通话的远端号码 */
    char remoteDisplay[DISPLAY_NAME_LEN_MAX];   /* 通话的远端设备displayname */
    hsmExtCallState_e state;
    void *callId;       /* 通话的唯一ID, 实际是sip dialog结构体地址 */  
    hsmExtCallEndReason_e endReason;    /* 通话结束的原因 */
    char localNum[E164_LEN_MAX];     /* 通话的分机所用线路号码 */
    char thirdPartyNum[E164_LEN_MAX];   /* diversion号码、referred-by号码 */
}hsmExtCallInfo_t;


typedef struct
{
    int32_t line;   /* 0~N */
    char *number;   /* 自定义号码 */
    char *serverName;   /* 线路所用服务器profile名字 */
}hsmExtCustomLineInfo_t;

/* 分机相关信息 */
typedef struct
{
    char *name;         /* 用户自定义分机的名字, 最大长度:HS_NAME_SIZE */
    char *deviceId;     /* 分机的标识符,ipct需要考虑如何使用,其余情况值与mac相同 */
    hsmDevIdType_e deviceType;  /* 分机使用标识符类型,与deviceId配合使用 */
    char *mac;          /* 分机的mac, 最大长度:HS_STR_MAC_SIZE */
    int32_t extId;      /* 分机账号Id */
    ulist_t *groupIdList;   /* 分机所属分组列表, 成员是分组的Id(int32_t *), 动态分配的空间 */
    bool_t managed;     /* 是否属于已管理设备 */
    ulist_t *customLineList;    /* 分机自定义线路信息, 每条线路一个, 也可以不配置, 成员是hsmExtCustomLineInfo_t * */
    hsmExtLineMode_e lineMode;  /* 使用线路账号的模式 */

    /* 以下信息不可编辑 */
    char *model;        /* 分机设备型号, 最大长度:MODEL_LEN_MAX */
    char *softwareVer;  /* 分机软件版本号, 最大长度:VERSION_LEN_MAX */
    char *ip;           /* 分机设备的ip地址, 最大长度:HS_STR_IP_SIZE */
    hsmExtStatus_e status;  /* 分机当前状态 */
    char *recordFile;   /* 录音文件的完整路径, 最大长度:FILE_PATH_LEN_MAX */
    ulist_t *regNumList;/* 分机注册号码列表, 成员是char *number */
}hsmExtInfo_t;

/*
 * @brief 记录设备mac地址与标识符之间的对应关系
 */
typedef struct
{
    char *deviceId;     /* 分机的标识符 */
    hsmDevIdType_e deviceType;  /* 分机使用标识符类型 */
}hsmExtDeviceIdInfo_t;

typedef struct
{
    char *mac;      /* 将要删除的设备mac */
    int32_t id;     /* 将要删除的设备ID(分机检索ID) */
}hsmExtWillDelInfo_t;

typedef struct
{
    char *deviceId;     /* 分机的标识符 */
    hsmDevIdType_e deviceType;  /* 分机使用标识符类型 */    
    char *mac;      /* 发生改变的设备mac */
    bool_t managed; /* 更新后的managed状态 */
    int32_t id;     /* 将要删除的设备ID(分机检索ID) */
}hsmExtManageChanged_t;

typedef void (*hsmExtLineChangedProcFuncPtr)(hsmExtLineInfo_t *extLineInfo);
typedef void (*hsmExtCallChangedProcFuncPtr)(hsmExtCallInfo_t *extCallInfo);

void hsmExtCustomLineInfoFree(hsmExtCustomLineInfo_t *info);

/**
 * @brief 动态创建一个存储分机信息的结构体, ulist_t *会创建并初始化
 * @param 无
 * @return NULL:失败; !NULL:成功创建并初始化结构体;
 */
hsmExtInfo_t *hsmExtInfoMalloc();

/**
 * @brief 释放分机信息申请的资源
 * @param extInfo 分机信息结构体指针
 * @return 无
 */
void hsmExtInfoFree(hsmExtInfo_t *extInfo);

/**
 * @brief 释放分机的标识符信息
 * @param value 要释放的标识符信息
 * @return void
 */
void hsmExtDeviceIdInfoFree(hsmExtDeviceIdInfo_t *value);

status_t hsmExtGetDeviceMacById(hsmDevIdType_e deviceType, const char *deviceId, char *buf, size_t size);

/**
 * @brief 根据设备地址获取对应设备的标识符信息,获取到的信息需要手动释放
 * @param mac 要获取标识符的对应设备mac地址
 * @return 存在对应设备则返回对应标识符信息hsmExtDeviceIdInfo_t,不存在则返回NULL
 */
hsmExtDeviceIdInfo_t *hsmExtGetDeviceIdByMac(const char *mac);

/**
 * @brief 添加一个分机
 * @param extInfo 需添加的分机信息
 * @param id 新的分机检索ID
 * @return 返回添加的结果
 */
hsmExtRet_e hsmExtAdd(hsmExtInfo_t *extInfo, int32_t *id);

/**
 * @brief 删除指定分机
 * @param id 需删除的分机检索ID
 * @return OK/ERROR
 */
status_t hsmExtDelete(int32_t id);

/**
 * @brief 删除指定MAC的分机
 * @param mac 分机的mac地址；格式(XX:XX:XX:XX:XX:XX)
 * @return 返回删除的结果
 */
hsmExtRet_e hsmExtDeleteByMac(const char *mac);

/**
 * @brief 删除指定分机
 * @brief deviceType 分机标识符的类型
 * @param deviceId 分机的标识符 
 * @return 返回删除的结果
 */
hsmExtRet_e hsmExtDeleteByDeviceId(hsmDevIdType_e deviceType,const char *deviceId);

status_t hsmExtModifyMac(hsmDevIdType_e deviceType, char *deviceId, char *deviceMac);

/**
 * @brief 修改指定分机信息
 * @param id 需修改的分机检索ID
 * @param extInfo 分机新的信息
 * @return 返回修改的结果
 */
hsmExtRet_e hsmExtModify(int32_t id, hsmExtInfo_t *extInfo);

/**
 * @brief 获取系统已存管理/未管理分机的检索Id列表（不包含热点自身使用的分机）
 * @param managed 获取已管理/未管理的分机
 * @param idList 存储分机检索ID的链表，需已创建好；链表成员是动态分配的int32_t *, 需要调用者自己释放
 * @return 返回获取的id数量
 */
int32_t hsmExtGetExtIdList(bool_t managed, ulist_t *idList);

/**
 * @brief 获取系统已存所有分机的检索Id列表（不包含热点自身使用的分机）
 * @param idList 存储分机检索ID的链表，需已创建好；链表成员是动态分配的int32_t *, 需要调用者自己释放
 * @return 返回获取的id数量
 */
int32_t hsmExtGetAllExtIdList(ulist_t *idList);

/**
 * @brief 获取属于指定分组的分机列表
 * @param groupId 热点创建好的分组id
 * @param idList 存储分机检索ID的链表，需已创建好；链表成员是动态分配的int32_t *, 需要调用者自己释放
 * @return 返回获取的id数量
 */
int32_t hsmExtGetExtIdListByGroupId(int32_t groupId, ulist_t *idList);

/**
 * @brief 获取热点自身所使用分机的检索Id
 * @param 无
 * @return 分机的检索Id
 */
int32_t hsmExtGetLocalExtId();

/**
 * @brief 获取指定ID分机的信息
 * @param id 分机检索ID
 * @param extInfo 用于保存分机信息的数据结构, (动态创建资源, 需要调用者释放此资源)
 * @return OK/ERROR
 */
status_t hsmExtGetInfo(int32_t id, hsmExtInfo_t **extInfo);

/**
 * @brief 获取可以分配的分机账号Id列表，用于用户编辑分机时选择
 * @param extIdList 用于保存可用分机账号ID的链表; 链表成员是动态分配的int32_t *, 需要调用者自己释放
 * @return OK/ERROR
 */
status_t hsmExtGetAvailableExtIdList(ulist_t *extIdList);

/**
 * @brief 获取指定分机账号ID对应的电话号码(优先使用客户自定义的号码, 其次有号码前缀, 则是Prefix+index)
 * @param extId 分机账号ID
 * @param line sip线路值 0~N
 * @param buf 保存号码的存储空间
 * @param size buf的字节数
 * @return OK/ERROR
 */
status_t hsmExtGetCustomNumber(int32_t extId, int32_t line, char *buf, int32_t size);

/**
 * @brief 删除指定ID的录音文件
 * @param id 分机检索ID
 * @return OK/ERROR
 */
status_t hsmExtRemoveRecord(int32_t id);

/**
 * @brief 给指定分机添加一个分组
 * @param id 分机检索ID
 * @param groupId 分组ID
 * @return OK/ERROR
 */
status_t hsmExtAddGroup(int32_t id, int32_t groupId);

/**
 * @brief 删除指定分机的一个分组
 * @param id 分机检索ID
 * @param groupId 分组ID
 * @return OK/ERROR
 */
status_t hsmExtDelGroup(int32_t id, int32_t groupId);

/**
 * @brief 重启指定ID的录音文件
 * @param id 分机检索ID
 * @return OK/ERROR
 */
status_t hsmExtReboot(int32_t id);

/**
 * @brief 指定ID分机设备获取指定url的配置文件并更新
 * @param id 分机检索ID
 * @param url 配置文件URL
 * @return OK/ERROR
 */
status_t hsmExtAutoprovision(int32_t id, const char *url);

/**
 * @brief 通知指定ID分机设备加入/退出指定动态组播
 * @param id 分机检索ID
 * @param dynamicMcast 动态组播的相关信息；
 * @return OK/ERROR
 */
status_t hsmExtProcessDynamicMcastAction(int32_t id, sipDynamicMcast_t *dynamicMcast);


/**
 * @brief 通知指定ID分机设备加入/退出指定动态组播
 * @param id 分机账号ID
 * @param dynamicMcast 动态组播的相关信息；
 * @return OK/ERROR
 */
status_t hsmExtProcessDynamicMcastActionWithExtId(int32_t extId, sipDynamicMcast_t *dynamicMcast);


/**
 * @brief 根据号码和线路信息查找分机检索ID
 * @param line sip线路，0~N
 * @param number 分机号码
 * @return -1:未找到；>=0分机账号id
 */
int32_t hsmExtGetIdByNumber(int32_t line, char *number);


status_t hsmExtLineChangedNotifyCbRegister(hsmExtLineChangedProcFuncPtr cb);
status_t hsmExtLineChangedNotifyCbUnregister(hsmExtLineChangedProcFuncPtr cb);

status_t hsmExtCallChangedNotifyCbRegister(hsmExtCallChangedProcFuncPtr cb);
status_t hsmExtCallChangedNotifyCbUnregister(hsmExtCallChangedProcFuncPtr cb);

void hsmExtCloseSpecificCall(int32_t extId, int32_t line, char *remoteNum);

void hsmExtLineInfoChanged(int32_t extId, int32_t line, char *number, char *name, bool_t registered);
void hsmExtCallInfoChanged(int32_t extId, char *localNum, int32_t line, char *remoteNum, char *remoteDisplayName, 
    int32_t remoteExtId, int32_t dialogStatus, void *callId, int32_t endReason, char *thirdPartyNum);

typedef struct
{
    char *phoneNumber;      /* SIP线路注册号码 */
    char *displayName;      /* sip线路显示名 */
    char *regServerAddr;    /* sip服务器地址 */
    uint16_t regServerPort; /* sip服务器端口 */
    int32_t regExpires;     /* 注册超时时间 */
    int32_t transportType;  /* 注册传输协议类型; 0:UDP; 1:TCP; 2:TLS */
}hsmExtSipAccount_t;

/**
 * @brief 获取指定ID设备的所有热点账号信息; 每个账号信息即hsmExtSipAccount_t中的信息
 * @param deviceID 热点管理模块添加设备时指定的设备唯一标识
 * @return NULL:无可用的SIP账号信息; !NULL:可以配置的sip账号信息链表, 成员是hsmExtSipAccount_t *; 使用完毕需使用接口hsmExtReleaseSipAccountList释放
 */
ulist_t *hsmExtGetAllSipAccount(char *deviceID);

/**
 * @brief 获取指定ID设备的所有热点账号信息; 每个账号信息即hsmExtSipAccount_t中的信息
 * @param devType 分机标识符的类型
 * @param devID 分机的标识符
 * @return NULL:无可用的SIP账号信息; !NULL:可以配置的sip账号信息链表, 成员是hsmExtSipAccount_t *; 使用完毕需使用接口hsmExtReleaseSipAccountList释放
 */
ulist_t *hsmExtGetAllSipAccountByDeviceId(hsmDevIdType_e devType, const char *devId);

/**
 * @brief 释放hsmExtGetAllSipAccount返回的链表资源
 * @param list 要释放的sip账号信息链表
 * @return 无
 */
void hsmExtReleaseSipAccountList(ulist_t *list);

/**
 * @brief 修改分机名字
 * @param mac mac地址
 * @param name 名字
 * @return OK/ERROR
 */
status_t hsmExtModifyNameByMac(const char *mac, const char *name);

/**
 * @brief 修改分机名字
 * @param devType 分机标识符的类型
 * @param devId 分机的标识符
 * @param name 名字
 * @return OK/ERROR
 */
status_t hsmExtModifyNameByDeviceId(hsmDevIdType_e devType, const char *devId, const char *name);

/**
 * @brief 获取分机状态
 * @param devType 分机标识符的类型
 * @param devId 分机的标识符
 * @param status 保存分机状态的内存地址
 * @return OK/ERROR
 */
status_t hsmExtGetStatusByDeviceId(hsmDevIdType_e devType, const char *devId, hsmExtStatus_e *status);
/**
 * @brief 通过mac地址来刷新各个分机的状态
 * @param mac 需要刷新的所有的客户端的mac地址的字符串
 * @return 无
 */
void hsmExtRefreshStatusByMac(unsigned char *mac);

#ifdef __cplusplus
}
#endif

#endif

