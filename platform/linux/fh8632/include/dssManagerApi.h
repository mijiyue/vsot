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

typedef enum
{
    DSSKEY_CONFIG_TYPE = 0,
    DSSKEY_CONFIG_TITLE = 1,
    DSSKEY_CONFIG_VALUE = 2,
    DSSKEY_CONFIG_ALL   = 3,
    
}dsskeyCfgItemType_e;

typedef enum
{
    DSSKEY_CFG_CHANGED_PAGE1 = 1,

    DSSKEY_CFG_CHANGED_LANGUAGE = 11,
    DSSKEY_CFG_CHANGED_PAGENUMS = 12,
    
}dssManagerCfgChangedType_e;

typedef struct 
{
    int32_t moduleId;
    char moduleMac[DSS_EXPAND_NAME_LEN];
    char moduleIp[DSS_EXPAND_NAME_LEN];
    char version[DSS_EXPAND_NAME_LEN];
    int32_t socket;
    
}dssExpandInfo_t;

typedef struct 
{
    int32_t moduleId;

    vRpcCbFunc_t onCallStateChanged;  /**<上报绑定的通话状态发生变化*/
    vRpcCbFunc_t onKeyStateChanged;   /**<上报UI按键状态发生变化*/
    vRpcCbFunc_t onScaChangedInfo;     /**<上报shareCallApprence相关信息*/
    
}dssManagerUiCbRegistry_t;

typedef struct 
{
    int32_t moduleId;
    vRpcCbFunc_t onConfigChanged;  /**<上报配置信息发生变化*/
    
}dssManagerCfgCbRegistry_t;

/**
 * @brief 外部dsskey向dsskey管理模块连接的接口
 * @param 外部dsskey的连接信息
 * @param 返回连接的序号
 */
int32_t dssMamagerExpandConnect(dssExpandInfo_t *expandInfo);

/**
 * @brief 外部dsskeyUI向dsskey管理模块注册的接口
 * @param id 外部dsskey的标识
 * @param cbRegistry 需要注册的回调结构体
 * @return OK/ERROR
 */
status_t dssManagerUiCbRegister(int32_t id, dssManagerUiCbRegistry_t *cbRegistry);

/**
 * @brief 收到扩展板上报的按键按下事件
 * @param moduleId 扩展板的标识
 * @param index 按键值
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

