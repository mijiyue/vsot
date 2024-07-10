/**
 * @file configApi.h
 *
 * @brief config模块提供给外界的接口
 *
 * @author Chrissie 2015-5-11
 */
#ifndef _CONFIG_API_H_
#define _CONFIG_API_H_

#include "configItemDefine.h"
#include "coreBaseTypes.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CONFIG_NC_NAME  "sysConf"   /* 内部config nc */
#define CONFIG_SYS_NC_NAME "cfg"    /* 需要与映射表名字一致, 公司统一的config nc */
#define DOT_CONFIG_IDENTIFICATION "#<Voip Config File>#" /*dot格式配置文件的识别数据*/
#define DOT_CONFIG_ANNOTATION "#" /*dot格式文件的注释标志*/ 

/**
 * @brief 定义配置文件的最大长度
 */
#define CONFIG_FILE_LEN_MAX    64*1024

/**
 * @brief 定义配置模块名称的最大长度
 */
#define CONFIG_MODULE_NAME_LEN_MAX    32
/**
 * @brief 定义配置项名称的最大长度
 */
#define CONFIG_ITEM_NAME_LEN_MAX      64
/**
 * @brief 定义配置项值的最大长度
 */
#define CONFIG_ITEM_VALUE_LEN_MAX     512
/**
 * @brief 定义配置项名称前缀的最大长度
 */
#define CONFIG_LIST_PREFIX_LEN_MAX    16
/**
 * @brief 配置项来源的最大长度
 */
#define CONFIG_SOURCE_LEN_MAX    8

/**
 * @brief 用于指定配置项值的实际数据存储类型
 */
typedef enum 
{
     CONFIG_ITEM_DATA_CHAR,  
     CONFIG_ITEM_DATA_INT32, 
     CONFIG_ITEM_DATA_IP,
     CONFIG_ITEM_DATA_PORT,
     CONFIG_ITEM_DATA_LIST,
     CONFIG_ITEM_DATA_FUNC,
     CONFIG_ITEM_DATA_PASSWD,
     CONFIG_ITEM_DATA_STRING,
     CONFIG_ITEM_DATA_INVALID = -1
}configItemDataType_e;

typedef enum
{
    CONFIG_CLEAR_ERROR_NONE = 0,
    CONFIG_CLEAR_ERROR_SPECIAL_SUPPLY,
}configClearErrorType_e;

/**
* @brief CONFIG对外广播的事件
*/
#define CONFIG_EVENT_NAME   "CONFIG_CHANGED_EVENT"

#define CONFIG_CLEAR_EVENT   "CONFIG_CLEAR_EVENT"

/**
 * @brief 配置文件格式 .xml .txt
 */
typedef enum
{
    DEFAULT_USER_CONFIG_TXT = 1,
    DEFAULT_USER_CONFIG_XML = 2,
    DEFAULT_USER_CONFIG_DOT = 3,
    DEFAULT_NC_CONFIG_DOT = 4,
}configFileType_e;

/**
 * @brief password类型的配置项是否允许导出及导出是否加密T15600
 */
typedef enum
{
    PSWD_CONFIG_ITEM_EXPORT = 0,     //导出不加密
    PSWD_CONFIG_ITEM_ENCRYPTION = 1, //导出加密
    PSWD_CONFIG_ITEM_NOT_EXPORT = 2,     //不导出
}pswdConfigItemExportType_e;

/**
 * @brief 用于指定配置项值在导入、导出，以及是否保存到flash的各种级别
 */
typedef enum
{
     CONFIG_ITEM_ACCESS_NORMAL = 1, 
     CONFIG_ITEM_ACCESS_EXPORT_LEVEL_MAX = CONFIG_ITEM_ACCESS_NORMAL,
     CONFIG_ITEM_ACCESS_NOT_EXPORT = 2,     /* 大于或者等于此level的配置项不导出，用户的配置文件里看不到 */
     CONFIG_ITEM_ACCESS_FLASH_LEVEL = 8,    /* 大于或者等于此level的配置项不保存flash，重启后配置丢失 */
     CONFIG_ITEM_ACCESS_ONLY_IMPORT = 9, 
     CONFIG_ITEM_ACCESS_LEVEL_INVALID, 

}configItemAccessLevel_e;

/**
 * @brief 用于标识各个功能模块配置初始化的状态
 */
typedef enum
{
    MODULE_CONFIG_INIT_NONE = 0,
    MODULE_CONFIG_INIT_BY_DEFAULT,
    MODULE_CONFIG_INIT_BY_CONFIG,
    MODULE_CONFIG_INIT_FINISH
}moduleConfigInitState_e;

/**
 * @brief 配置产生的错误码定义
 */
typedef enum
{
    CONF_OK = 0,

    CONF_EINTERNAL_ERROR,
    CONF_ENO_SETTING_CACHE_DATA,
    CONF_EPRE_PROC_FAILED,
    CONF_EPOST_PROC_FAILED,
    CONF_ENO_MORE_MEMORY,
    CONF_EMODULE_NOT_FOUND,
    CONF_EITEM_NOT_FOUND,
    CONF_EITEM_INDEX, 

    CONF_EGROUP_INDEX,
    
    CONF_EVAL_OUT_OF_RANGE,
    CONF_EVAL_TOO_LONG,
    CONF_EVAL_FORMAT_ERROR,
    CONF_EVAL_ILLEGAL,  /* 值非法; 一般指参数为NULL */
    CONF_EVAL_INVALID,  /* 值无效; 一般指参数内容不符合配置要求 */

    CONF_EHAVE_ACTIVE_CALL,
   
/* SIP Module errNo definition */
    CONF_ESIP_FWD_NUM_EQUAL_PHONE_NUM,
    CONF_ESIP_BUSY_FWD_NUM_EQUAL_PHONE_NUM,
    CONF_ESIP_ALWAYS_FWD_NUM_EQUAL_PHONE_NUM,
    CONF_ESIP_NOANSWER_FWD_NUM_EQUAL_PHONE_NUM,
    CONF_ESIP_HOTLINE_NUM_EQUAL_PHONE_NUM,
    CONF_ESIP_BUSY_FWD_NUM_EQUAL_EMPTY,
    CONF_ESIP_ALWAYS_FWD_NUM_EQUAL_EMPTY,
    CONF_ESIP_NOANSWER_FWD_NUM_EQUAL_EMPTY,
/* MCast Module errNo definition */
    CONF_EMCAST_ALREADY_EXIST,
    CONF_EMCAST_HAVE_ACTIVE_CALL,
    
/* Dial_Plan Module errNo definition */
    CONF_EDIAL_PLAN_UP_TO_MAX_CALL,
    CONF_EDIAL_PLAN_ALREADY_EXIST,
    CONF_EDIAL_PLAN_DELLEN,
    CONF_EDIAL_PLAN_NUMBER,
    CONF_EDIAL_PLAN_DIGITMAP,
    
/* MD Plan Module errNo definition */
    CONF_EMD_PLAN_UP_TO_MAX_CALL,
    CONF_EMD_PLAN_ALREADY_EXIST,
    CONF_EMD_PLAN_DIGITMAP,
    
/* Firewall Module errNo definition */
    CONF_EFIREWALL_UP_TO_MAX_CALL,
    CONF_EFIREWALL_ALREADY_EXIST,
    CONF_EFIREWALL_ALREADY_WHITE,
    CONF_EFIREWALL_ALREADY_BLACK,
    CONF_EFIREWALL_DELLEN,

 /* action plan*/
    CONF_ACTIONPLAN_RTSP_ERROR,
    CONF_ACTIONPLAN_ALREADY_EXIST,

/* MM Module errNo definition */
    CONF_EMM_PT_DUPLICATED,      /*payloadType is duplicated */  

/* CFM DND TIME Module errNo definition */
    CONF_DND_TIME_ERROR,

/* CFM errNo definition */
    CONF_ECONFLICT_SLIENT,

/* nm errNo definition*/
    CONF_NM_IPV6_EMPTY,

/* nm ipv4 gw errNo definition*/
   CONF_NM_IPV4_GATEWAY_ILLEGAL,
		
/* mmi errNo definition*/
    CONF_MMI_ADMIN_ACCOUNT_MAX,
    CONF_NOT_APPLY_DURING_CALL,
    CONF_NOT_ALLOWED_BE_ADMIN,
    CONF_ONLY_ONE_ADMIN_ACCOUNT,

/* volume errNo definition */
    CONF_EVOLUME_SET_CONFLICT,

/* option is used*/
    CONF_EOPTION_USED,
    
/* Time_Plan Module errNo definition */
    CONF_ETIMEPLAN_UP_TO_MAX,
    CONF_ETIMEPLAN_ALREADY_EXIST,
    CONF_ETIMEPLAN_DATE_DEFECT,
    CONF_ETIMEPLAN_MCAST_ADDR_INVALID,
    CONF_ETIMEPLAN_DATE_MISMATCH,

/* Wifi Module errNo definition */
    CONF_EWIFI_UP_TO_MAX_CALL,
    CONF_EWIFI_ALREADY_EXIST,
    CONF_EWIFI_DIGITMAP,
    CONF_EWIFI_UNUSABLE,
    CONF_EWIFI_PASSWORD_FORMAT_ERROR,

    /* ip camera err */
    CONF_EIPCAMERA_NAME_CONFLICT,
    CONF_EIPCAMERA_INVALID_NAME,
    CONF_EIPCAMERA_FULL,
    CONF_EIPCAMERA_INVALID_IP,
    CONF_EIPCAMERA_INVALID_PORT,
    CONF_EIPCAMERA_CREATE_FAILED,

    CONF_EGB28181_ID_EXIST,
    CONF_EGB28181_DEV_ALREADY_CONFIGURED,
    CONF_EGB28181_DEV_NOT_EXIST,

    CONF_ETIMEPLANPAUSE_UP_TO_MAX,
    CONF_ETIMEPLANPAUSE_ALREADY_EXIST,

/* dm Module VoiceMenu errNo definition */
    CONF_DM_VOICE_MENU_EXIST,

/* 433 */
    CONF_WP_ADDRID_EXIST,
    CONF_WP_PHONENUM_EMPTY,
}configErrNo_e;

/* 配置项来源 */
typedef enum
{
    CONFIG_SOURCE_DEFAULT,   //默认配置
    CONFIG_SOURCE_AP,        //自动部署
    CONFIG_SOURCE_USER,      //用户手动配置
}configSource_e;

/* 配置项优先级 */
typedef enum
{
    CONFIG_PRIORITY_NORMAL,
    CONFIG_PRIORITY_USER,    
}configPriority_e;

typedef struct
{

    char moduleName[CONFIG_MODULE_NAME_LEN_MAX];

    char subModuleName[CONFIG_MODULE_NAME_LEN_MAX];

}configChangeEvent_t;

/**
 * @brief 用于检查配置项值是否合法的回调函数
 */
typedef configErrNo_e (*configItemErrorCheckCb)(const char *value);

/**
 * @brief 用于存放各个配置项的信息
 */
typedef struct
{ 
    /**
     * @brief 配置项的名称
     */
    char *name;
    /**
     * @brief 配置项值的数据存储地址
     */
    addr_t dataAddr;
    /**
     * @brief 配置项值的数据存储类型
     */
    configItemDataType_e dataType;
    /**
     * @brief 配置项值的最大存储空间，以字节为单位
     */
    int32_t dataLenMax;
    /**
     * @brief 配置项导入、导入的权限级别
     */
    configItemAccessLevel_e level;  
    /**
     * @brief 用户检查传入的配置项的值的合法性
     */
    configItemErrorCheckCb errorCb;
    /**
     * @brief 配置项值的简单描述，会显示在配置文件中，用做配置修改的参考
     */
    char *dscp; 
    /**
     * @brief 配置项的分组标识，每组配置项，有一组对应的修改处理函数
     */
    int32_t groupId;
}configItem_t;

/**
 * @brief 用于检查组内各配置项的值之间是否有冲突等,需要各组自己实现; dataTableIndex:0~N
 */
typedef status_t (*configGroupModifyCb)(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result);
/**
 * @brief 用于配置修改前的预处理,需要各组自己实现; dataTableIndex:0~N
 */
typedef status_t (*configGroupPreModifyCb)(int32_t dataTableIndex);
/**
 * @brief 用于配置修改完的后处理,需要各组自己实现; dataTableIndex:0~N
 */
typedef status_t (*configGroupPostModifyCb)(int32_t dataTableIndex);
/**
 * @brief 用于给模块添加一个组，需要各组自己实现
 */  
typedef int32_t (*configGroupAddCb)();
/**
 * @brief 用于删除某项配置的对调函数,需要各组自己实现; dataTableIndex:1~N
 */
typedef status_t (*configGroupDeleteCb)(int32_t dataTableIndex);
/**
 * @brief 用于删除全部的分组,需要各组自己实现
 */
typedef status_t (*configGroupClearCb)();
/**
 * @brief 用于获取全部分组的总数,需要各组自己实现
 */
typedef int32_t (*configGroupTotalNumberGetCb)();

/**
 * @brief  用于存放各个配置模块的配置项分组信息
 */
typedef struct
{
    /**
     * @brief 配置项的分组标识，每组配置项，有一组对应的修改处理函数
     */
    int32_t groupId;
    
    /**
     * @brief 用于标记配置修改后，是否需要重启
     */
    bool_t reboot;
    /**
     * @brief 用于检查组内各配置项的值之间是否有冲突等,需要各组自己实现
     */
    configGroupModifyCb modifyCb;
    /**
     * @brief 用于配置修改前的预处理,需要各组自己实现
     */
    configGroupPreModifyCb preModifyCb;
    /**
     * @brief 用于配置修改完的后处理,需要各组自己实现
     */
    configGroupPostModifyCb postModifyCb;
    /**
     * @brief 用于给模块添加一个组，需要各组自己实现
     */    
    configGroupAddCb addCb;
    /**
     * @brief 用于删除某项配置的对调函数,需要各组自己实现
     */
    configGroupDeleteCb deleteCb;
    /**
     * @brief 用于删除全部的分组,需要各组自己实现
     */
    configGroupClearCb clearCb;
    /**
     * @brief 用于获取全部分组的总数,需要各组自己实现
     */
    configGroupTotalNumberGetCb totalNumberCb;
}configGroup_t;




/**
 * @brief 用于各个功能模块注册配置时提供模块的相关信息
 */
typedef struct
{
     /**
     * @brief 模块的名字，以<>为标记，例如:<SIP CONFIG MODULE>
     */
     char moduleName[CONFIG_MODULE_NAME_LEN_MAX];
     /**
     * @brief 子模块的名字，以--为标记，例如:--SIP Line List--
     */
     char subModuleName[CONFIG_MODULE_NAME_LEN_MAX];
     /**
     * @brief 该模块的所有配置项的数据结构首地址
     */
    configItem_t *itemTable;
    /**
     * @brief 该模块的配置项的数量
     */
    int32_t itemTotal;
    /**
     * @brief 该模块的配置项名称的前缀
     */
    char prefix[CONFIG_LIST_PREFIX_LEN_MAX];
    /**
     * @brief 该模块的所有配置项的值对应的数据存储结构的首地址
     */
    addr_t dataTable; 
    /**
     * @brief 该模块的所有配置项的值对应的数据存储结构的空间大小
     */
    int32_t dataTableSize;
    /**
     * @brief 该模块包含多少个同样的分组，比如SIP line，可以为多个,
     * 因为有些模块的分组是动态的，所以这里用了指针形式，可以让模块修改此值。
     */
    int32_t *dataTableTotal; 
    /**
    * @brief 该模块支持的实例数量最大值
    */
    int32_t dataTableMax;
    /**
     * @brief 该模块的所有配置项的分组的数据结构首地址
     */
    configGroup_t *groupTable;
    /**
     * @brief group数量
     */
    int32_t groupTotal;
    /**
     * @brief 各模块配置的初始化状态
     */
    moduleConfigInitState_e initState;   
    /**
     * @brief 各模块提供的用于默认初始化的回调函数
     */
    void (*initByDefault)(int32_t groupId);
    bool_t isDyncList;
    bool_t groupDeleteEventNotRaise;     /*是否上报配置组删除事件*/
    void (*dyncListNodeDefaultDeleteCb)(void);
    void (*configModuleLockCb)(void);
    void (*configModuleUnlockCb)(void);
    addr_t (*dataTableCopyCb)(int32_t groupId, int32_t index);  /* index:0~N; Malloc一个实例的存储空间, 如果存在指定实例配置数据, 则用相应数据设置新malloc的存储空间 */
    void (*dataTableDestoryCb)(addr_t dataTable);
    status_t (*moduleCheckCb)(ulist_t *dataTableList);   /*用于模块内不同分组之间的合法性检查*/
    bool_t notClearGroup; /**< @brief 通过导入配置文件修改配置时，不清除group中其他配置项数据*/
    void (*defaultCfgProcessCb)(void); /**<默认配置文件初始化完毕后执行应用的回调函数，以便处理默认配置*/
    bool_t (*dataTableSaveCheckCb)(int32_t index);  /* index:0~N; 检查多实例配置中特定实例是否保存; 不保存的实例也不支持从文件初始化 */
}moduleConfigRegistry_t;


typedef struct
{
    char moduleName[CONFIG_MODULE_NAME_LEN_MAX];
    char aliasName[CONFIG_MODULE_NAME_LEN_MAX];
}moduleAliasInfo_t;

typedef void (*cfgModuleRegistryInformCb)(moduleConfigRegistry_t *moduleCfgRegistry);

/*
* @breif config模块的初始化入口
* 先初始化必要的数据结构，读系统默认配置文件，默认用户配置文件，多用户模块下的当前用户配置。
* 将配置文件读到内存中，启动五分钟后，默认初始化完成，会释放这些buffer内存，如果之后还有模块
* 注册进来，则config模块重新读配置文件到buffer里。
*/
status_t configModuleInit();

/*
* @breif config模块的退出接口，释放配置模块占用的资源
*/
status_t configModuleUninit();

/*
* @breif config模块提供模块注册时的回调注册接口，当有模块注册时回调注册的函数
* @param func 其他模块注册回调函数
* @return OK/ERROR
*/
status_t configRegisterModuleRegistryCb(cfgModuleRegistryInformCb func);

/**
* @brief 由功能模块调用，注册进来各个模块的配置信息。注册的时候，配置模块就直接将功能模块初始化了。
* @param moduleRegistry 功能模块填充的数据结构
* @return 如果已经注册过，则直接返回OK
*/
status_t moduleConfigRegister(const moduleConfigRegistry_t *moduleRegistry);

/**
* @brief 由功能模块调用，取消注册进来的配置信息。以后配置变化时，不再更新保存。
* @param moduleName 功能模块名
* @param subModuleName 子模块名
* @return  OK
*/
status_t moduleConfigUnregister(const char *moduleName, const char *subModuleName);

/**
 * @brief 从config模块获取某个配置项的值.
 * @param moduleName 配置项所属的模块的模块名.
 * @param subModuleName 配置项所属的子模块名. 
 * @param itemName 配置项的名字. 
 * @param value 用于存放获取的字符串型配置项值的buffer. 
 * @return 成功返回OK,失败返回ERROR.
 */
status_t configItemValueGet(const char *module, const char *subModule, const char *itemName, char *value);

/**
 * @brief 从config模块获取某个配置项的值，功能同configItemValueGet，但加了防止越界处理
 * @param moduleName 配置项所属的模块的模块名.
 * @param subModuleName 配置项所属的子模块名. 
 * @param itemName 配置项的名字. 
 * @param value 用于存放获取的字符串型配置项值的buffer. 
 * @param valueLen value的长度，防止越界
 * @return 成功返回OK,失败返回ERROR.
 */
status_t configItemValueGetWithLen(const char *module, const char *subModule, const char *itemName, char *value, int32_t valueLen);

/**
 * @brief 从config模块获取某个配置项的整型值(该配置项必须为CONFIG_ITEM_DATA_INT32类型).
 * @param moduleName 配置项所属的模块的模块名.
 * @param subModuleName 配置项所属的子模块名. 
 * @param itemName 配置项的名字. 
 * @return 成功返回其值，没有该项配置，或者不是int类型的配置项，返回ERROR.
 */
int32_t configItemValueGetInteger(const char *module, const char *subModule, const char *itemName);

/**
 * @brief 设置系统任何一个配置项的接口，所有配置模块都采用统一的接口。
 * @param module  配置项所属的模块名
 * @param subModule  配置项所属的子模块名，可以为空，表示属于整个模块的
 * @param itemName  配置项名，和配置文件里的保持一致
 * @param value  为该配置项设置的新的参数值
 * @retval OK  设置的配置项值合法有效
 * @retval ERROR  设置出现错误，需要通过get config errno来得到具体的错误码
 */
status_t configItemValueSet(const char *module, const char *subModule, const char *itemName, const char *value);

/**
 * @brief 设置系统任何一个配置项导入,导出权限级别的接口，所有配置模块都采用统一的接口。
 * @param module  配置项所属的模块名
 * @param subModule  配置项所属的子模块名，可以为空，表示属于整个模块的
 * @param itemName  配置项名，和配置文件里的保持一致
 * @param configItemAccessLevel_e  设置配置项导入、导入的权限级别(1:表示正常可导入导出，2:表示不可导出，9:表示可导入不可保存);
 * @return 成功返回OK，失败返回ERROR
 */
status_t configItemLevelSet(const char *moduleName, const char *subModuleName, const char *itemName, configItemAccessLevel_e level);


/**
 * @brief 用于给模块添加一个组，需要各组自己实现,只是增加一个组，不能直接设置
 *        参数值，需要再通过configItemValueSet去设置对应的项的值
 * @param module 模块名
 * @param 子模块名
 * @return 成功返回添加成功的group个数，失败返回-1
 */  
int32_t configGroupAdd(const char *module, const char *subModule);

/**
 * @brief 用于删除某组配置的回调函数,需要各组自己实现
 */
status_t configGroupDelete(const char *module, const char *subModule, int32_t dataTableIndex);

/**
 * @brief 用于删除全部的分组,需要各组自己实现
 */
status_t configGroupClear(const char *module, const char *subModule);

/**
 * @brief 用于获取全部分组的总数,需要各组自己实现
 */
int32_t configGroupTotalNumberGet(const char *module, const char *subModule);

/**
 * @brief 设置一个配置文件中的所有配置项
 * @param confData  以文本文件形式存储的配置文件的数据
 * @return 如果confData 为空返回ERROR,其它情况返回OK
 */
status_t configItemValueSetByFile(char *confData);

/**
 * @brief 使通过configItemValueSet接口修改的配置的值生效
 * @return 如果apply的配置项存在关联性检查错误或者逻辑错误，则返回ERROR，需要根据configErrNoGet()来获取具体的错误原因, 否则返回OK
 */
status_t configApply();

/**
 * @brief 将当前系统中的生效的配置保存到存储设备中
 * @return 如果成功将配置保存到存储器中，返回OK，否则返回ERROR
 */
status_t configSave();

/**
 * @brief 使通过configItemValueSet接口修改的配置的值生效，并将应用后的系统配置保存到
 * 存储设备中
 * @return 如果成功使修改配置生效并将配置保存到存储器中，返回OK，否则返回ERROR，具体错误根据configErrNoGet()接口获取
 */
status_t configApplySave();

/**
 * @brief 更新存储设备中的default_sys_config.txt文件
 * @return 如果更新成功，返回OK，否则返回ERROR
 */
status_t configUpdateSysConfigFileToStorage(char *fileData,int32_t fileLen);

/**
 * @brief 更新存储设备中的default_device_config.txt文件
 * @return 如果更新成功，返回OK，否则返回ERROR
 */
 status_t configUpdateDeviceConfigFileToStorage(char *fileData,int32_t fileLen);

/**
 * @brief 获取所有配置的数据
 * @return 如果成功将配置保存到存储器中，返回OK，否则返回ERROR
 */
int32_t configFileDataGet(char **dstBufAddr,configFileType_e fileType);


/**
 * @brief 按导出权限获取配置的数据
 * @param dstBufAddr  存储配置内容的内存空间指针
 * @param fileType  文件格式类型
 * @param level  导出权限
 * @return 如果成功将配置保存到存储器中，返回OK，否则返回ERROR
 */
int32_t configFileDataGetByLevel(char **dstBufAddr,configFileType_e fileType, configItemAccessLevel_e level);

/**
 * @brief 将通过configItemValueSet接口修改的配置的值取消，放弃修改
 * @return 返回OK
 */
status_t configCancel();


/**
* @brief 检查配置文件的合法性.
* @param confData  存储config内容的内存空间指针.
* @return 合法返回OK，非法返回ERROR. 具体错误信息设置配置模块的errno.
*/
bool_t configFileValidityCheck(char *confData);

/*
status_t configItemErrnoSet(const char *module, const char *subModule, const char *item, int32_t errno);
status_t configGroupErrnoSet(const char *module, const char *subModule, int32_t groupId, int32_t errno);
int32_t  configErrnoGet();
*/

/**
 * @brief 设置配置模块的错误码.
 * @param errNo 配置模块定义的具体错误码.
 * @return 无.
 */
void configErrNoSet(configErrNo_e errNo);

/**
 * @brief 在配置返回error时获取当前配置模块记录的错误信息，只在发生错误时获取才会是正确的错误, 否则获取的是上次遗留的错误.
 * @param 无.
 * @return 配置模块的错误码.
 */
configErrNo_e  configErrNoGet();

/**
 * @brief 在清除配置前，标记某个模块的所有配置在清除配置时予以保留，不清除。
 * @param moduleName 要保留的模块的模块名.
 * @return 成功标记需要保留的模块，返回OK，否则返回ERROR
 */
status_t configReserveEntireModulePreClear(const char *module);

/**
 * @brief 在清除配置前，标记某个模块指定的子模块配置在清除配置时予以保留，不清除。
 * @param moduleName 要保留的模块的模块名.
 * @param subModuleName 要保留的模块的子模块名. 
 * @return 成功标记需要保留的模块，返回OK，否则返回ERROR
 */
status_t configReservePreClearByModule(const char *module, const char *subModule);

/**
 * @brief 在清除配置前，标记某个配置项的配置在清除配置时予以保留，不清除。
 * @param moduleName 要保留的模块的模块名.
 * @param subModuleName 要保留的模块的子模块名. 
 * @param item 要保留的配置项的名字
 * @return 成功标记需要保留的配置项，返回OK，否则返回ERROR
 */
status_t configReservePreClearByItem(const char *module, const char *subModule, const char *item);

/**
 * @brief 清除当前系统的配置，恢复到默认配置
 * @return 成功清除，返回CONFIG_CLEAR_ERROR_NONE，失败返回对应错误信息
 */
configClearErrorType_e configClear();



/**********以下提供几个常见类型的配置项的错误检查函数，供各个模块使用**********/

/**
 * @brief 检查IP地址类型的的配置项的值是否合法
 * @param pString 需要检查的值
 * @return 合法返回CONF_OK，否则返回具体的配置模块定义的错误码.
 */
configErrNo_e ipAddressErrorCheckCB(const char *pString);

/**
 * @brief 检查端口类型的的配置项的值是否合法
 * @param value 需要检查的值
 * @return 合法返回CONF_OK，否则返回具体的配置模块定义的错误码.
 */
configErrNo_e portErrorCheckCB(const char *value);

/**
 * @brief 检查IPv6地址类型的的配置项的值是否合法
 * @param pString 需要检查的值
 * @return 合法返回CONF_OK，否则返回具体的配置模块定义的错误码.
 */
configErrNo_e ipv6AddressErrorCheckCB(const char *pString);


/**
 * @brief 检查开关类型的的配置项的值是否合法，只有0和1是合法的
 * @param pString 需要检查的值
 * @return 合法返回CONF_OK，否则返回具体的配置模块定义的错误码.
 */ 
configErrNo_e checkBoxErrorCheckCB(const char *value);

/**
 * @brief 检查密码加密的配置项的值是否合法，只有0,1,2是合法的
 * @param pString 需要检查的值
 * @return 合法返回CONF_OK，否则返回具体的配置模块定义的错误码.
 */
configErrNo_e pswdEncryptionErrorCheckCB(const char *value);

/**
 * @brief 检查参数中是否包含某些特定的非法字符
 * @param num 需要检查的非法字符的个数
 * @param sor 被检查的字符串
 * @return 合法返回OK，否则返回ERROR
 */  
int32_t testCharsInString(int32_t num, const char *sor,...);

/**
 * @brief 检查有符号整数的有效性
 * @param value 字符形式的数字
 * @param min 配置项有效的最小值
 * @param max 配置项有效的最大值
 * @return 合法返回CONF_OK，否则返回具体的错误码.
 */ 
configErrNo_e configIntegerValidationCheckCB(const char *value, int32_t min, int32_t max);

/**
 * @brief 兼容V23平台的配置，外部挂载3.0平台各模块配置注册到config模块后，调用configCompatibleModuleInit接口，如果存在
 * V23配置文件，将V23配置文件的内容读取并设置到各模块
 */  
void configCompatibleProcess();

/**
 * @brief 获取配置模块定义的config Nc的名字
 */
const char *configNcNameGet();

/**
 * @brief 自定义模块或者子模块的别名，每一个都可以有多个别名
 * @param aliasInfo 要添加的模块和别名信息
 * @return OK/ERROR
 */ 
status_t addModuleAlias(moduleAliasInfo_t *aliasInfo);

/**
 * @brief 根据模块/子模块名查询对应的别名，(有多个别名的话返回最后添加的一个别名)
 * @param moduleName 模块/子模块名
 * @return 别名信息，没查到则返回NULL
 */ 
char *getModuleAlias(const char *moduleName);

/**
 * @brief 根据别名查询对应的模块/子模块名
 * @param alias 模块/子模块的别名
 * @return 模块/子模块名，没查到则返回NULL
 */ 
char *getModuleNameByAlias(const char *alias);

pswdConfigItemExportType_e configPswdEncryptionGetByModule(char *moduleName);

/**
 * @brief 根据模块名和子模块名更新dataTable的数据
 * 此接口适用于保存配置信息的dataTable是动态注册到config模块的情况
 * @param moduleName 配置模块名
 * @param subModuleName 配置子模块名
 * @param dataTable 要更新的dataTable的首地址，也就是配置项的值对应的数据存储结构的首地址
 * @return OK/ERROR
 */
status_t configDataTableUpdateByName(const char *moduleName, const char *subModuleName, addr_t dataTable);

/**
 * @brief 根据各个模块的序列号获得模块的名字信息
 * @param moduleSn 模块在配置中的序列号
 * @return 模块名，没查到则返回NULL
 */ 
const char *configModuleNameGetByModuleSn(int32_t moduleSn);

/**
 * @brief 根据各个模块的序列号获得子模块的名字信息
 * @param moduleSn 模块在配置中的序列号
 * @return 子模块名，没查到则返回NULL
 */ 
const char *configSubModuleNameGetByModuleSn(int32_t moduleSn);

/**
 * @brief 获取配置定义的模块序列号起始值
 * @return 第一个模块序列号
 */
int32_t configModuleFirstSnGet();

/**
 * @brief 获取配置定义的模块序列号结束值
 * @return 最后一个序列号值
 */
int32_t configModuleLastSnGet();

void configGetActiveCallsCbRegister(FUNCPTR func);

/**
 * @brief 判断配置模块注册时是否有prefix，是则认为是list形式
 * @return TRUE/FALSE
 */
bool_t checkSubModulePrefix(const char *moduleName, const char *subModuleName);

/**
 * @brief 添加reset不清除的配置项
 * @param moduleName 模块名
 * @param subModuleName 子模块名
 * @param itemName 配置项名字
 * @return OK/ERROR
 */
status_t configAddUnclearedItem(char *moduleName, char *subModuleName, char *itemName);

/**
 * @brief 设置配置项和来源
 * @param module 配置项所属的模块名
 * @param subModule 配置项所属的子模块名
 * @param itemName 配置项的名字
 * @param value 配置项的参数值
 * @param source 配置项的来源
 * @retval OK/ERROR
 */
status_t configItemValueSetWithSource(const char *moduleName, const char *subModuleName, const char *itemName, const char *value, configSource_e source);

/**
 * @brief 从config模块获取某个配置项的来源
 * @param module 配置项所属的模块名
 * @param subModule 配置项所属的子模块名
 * @param itemName 配置项的名字
 * @param source 配置项的来源存放在此
 * @return OK/ERROR
 */
status_t configItemConfigSourceGet(const char *module, const char *subModule, const char *itemName, configSource_e *source);

#ifdef __cplusplus
}
#endif

#endif
