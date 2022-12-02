/**
 * @file dssManagerApi.h
 * @brief 扩展板管理模块相关接口
 * @author Candy 2017-07-18
 */

#ifndef _DSSKEY_MANAGER_API_H_
#define _DSSKEY_MANAGER_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "coreKeyDefs.h"
#include "vRpcApi.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define DSS_EXPAND_CONNECT_REPORT_NAME    "DSS_EXPAND_CONNECT_REPORT_NAME"
#define DSS_EXPAND_NAME_LEN   64
#define DSS_EXPAND_VERSION_LEN  32

typedef enum
{
    DSSKEY_CONFIG_TYPE = 0,
    DSSKEY_CONFIG_TITLE = 1,
    DSSKEY_CONFIG_VALUE = 2,
    DSSKEY_CONFIG_ICON  = 3,
    DSSKEY_CONFIG_ALL   = 4,
    
}dsskeyCfgItemType_e;

typedef enum
{
    DSSKEY_CFG_CHANGED_PAGE1 = 1,

    DSSKEY_CFG_CHANGED_LANGUAGE = 11,
    DSSKEY_CFG_CHANGED_PAGENUMS = 12,
    
}dssManagerCfgChangedType_e;

typedef struct
{
    char version[DSS_EXPAND_NAME_LEN];

    /* 扩展板设备的唯一信息，vbus根据远端连接提供的唯一identity和当前值进行匹配，以确定对应扩展板 */
    char identity[DSS_EXPAND_NAME_LEN]; 
}dssManagerExpandConnect_t;

typedef struct 
{    
    int32_t moduleId;   /* 扩展板的顺序，从1开始 */
    char version[DSS_EXPAND_VERSION_LEN];

    /* 扩展板设备的唯一信息，vbus根据远端连接提供的唯一identity和当前值进行匹配，以确定对应扩展板 */
    char identity[DSS_EXPAND_NAME_LEN]; 

    /* vbus和远端建立连接后为远端提供的一个为id，用于和扩展板通信 */
    int32_t vBusRemoteId;   /* 复用此id作为每个分机的唯一id表示，远端接口参数为此id（非扩展板id） */
}dssExpandInfo_t;

typedef struct 
{
    int32_t expandUniqueId; /* 主机给每个扩展板定义的唯一id(vBusRemoteId) */

    vRpcCbFunc_t onCallStateChanged;  /**<上报绑定的通话状态发生变化*/
    vRpcCbFunc_t onKeyStateChanged;   /**<上报UI按键状态发生变化*/
    vRpcCbFunc_t onScaChangedInfo;     /**<上报shareCallApprence相关信息*/
    
}dssManagerUiCbRegistry_t;

typedef struct 
{
    int32_t expandUniqueId; /* 主机给每个扩展板定义的唯一id */
    vRpcCbFunc_t onConfigChanged;  /**<上报配置信息发生变化*/
}dssManagerCfgCbRegistry_t;

/**
 * @brief 外部dsskey向dsskey管理模块连接的接口
 * @param 外部dsskey的连接信息
 * @param 返回连接的序号
 */
int32_t dssManagerExpandConnect(dssManagerExpandConnect_t *expandConnectInfo);

/**
 * @brief 外部dsskeyUI向dsskey管理模块注册的接口
 * @param id 外部dsskey的标识
 * @param cbRegistry 需要注册的回调结构体
 * @return OK/ERROR
 */
status_t dssManagerUiCbRegister(int32_t id, dssManagerUiCbRegistry_t *cbRegistry);

/**
 * @brief 收到扩展板上报的按键事件
 * @param moduleId 扩展板的标识
 * @param index 按键信息；最高位为0表示扩展板的dsskey按键顺序, 多页时累加计算, 0~N；最高位为1时去掉最高位后的值表示平台定义的按键值
 * @param status 按键状态
 * @return OK/ERROR
 */
status_t dssManagerKeyEventNotify(int32_t moduleId, int32_t index, vCoreKeyStatus_e status);

/**
 * @brief 获取扩展版连接状态的接口
 */
int32_t dssManagerExpandConnectStateGet(int32_t moduleId);

/**
 * @brief 获取扩展版版本号
 * @param moduleId 扩展板编号
 * @param version 保存获取到的版本信息
 * @param versionLen 防止越界
 * @return OK/ERROR
 */
status_t dssManagerExpandVersionGet(int32_t moduleId, char *version, int32_t versionLen);

/**
 * @brief 扩展板拓扑结构改变后，通知dsskey管理模块新的拓扑下扩展板的顺序
 * @param moduleId 扩展板的位置信息；从1开始；
 * @param vBusRemoteId vbus给扩展板分配的唯一id
 * @return 无
 */
void dssManagerExpandTopologyChanged(int32_t moduleId, int32_t vBusRemoteId);

/**
 * @brief dsskey管理模块初始化
 * @param void
 * @return OK/ERROR
 */
status_t dssManagerModuleInit();

/**
 * @brief dsskey管理模块取消初始化
 * @param void
 * @return OK/ERROR
 */
status_t dssManagerModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif

