/**
 *@file pfmAgent.h
 *@brief agent相关接口
 *@author Candy 2016-09-29
 */
 
#ifndef _PFM_AGENT_H_
#define _PFM_AGENT_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define PFM_AGENT_NUMBER_LEN    E164_LEN_MAX
#define PFM_AGENT_USER_LEN      32
#define PFM_AGENT_PASSWORD_LEN  32
#define PFM_AGENT_REASON_LEN    32

/**
 * @brief agent 的状态
 */
typedef enum
{
    PFM_AGENT_LOGOFF = 0,   /* 未启用agent */
    PFM_AGENT_TRYING,       /* 启用agent, 正在建立连接中 */
    PFM_AGENT_LOGON,        /* 启用agent, Logon成功 */
    PFM_AGENT_LOGFAILED,    /* 启用agent, Logon失败 */

    PFM_AGENT_STATE_END,
}pfmAgentState_e;

/**
 * @brief agent logOn 之后的子状态
 */
typedef enum
{
    PFM_AGENT_ON_LOGON = 0, 
    PFM_AGENT_ON_LOGOFF, 
    PFM_AGENT_ON_UNAVAILABLE, 
    PFM_AGENT_ON_AVAILABLE, 
    PFM_AGENT_ON_WRAPUP,
    
    PFM_AGENT_ON_END_MARK,
}pfmAgentSubState_e;

/**
 * @brief logOff的行为
 */
typedef enum
{
    PFM_AGENT_CLEAR = 0, 
    PFM_AGENT_UNREGISTER = 1,
    
}pfmAgentOffType_e;

/**
 * @brief agent操作错误码
 */
typedef enum
{
    PFM_AGENT_ERR_NONE = 0, /* 无错误 */
    PFM_AGENT_ERR_TYPE,     /* agent的type值非法 */
    PFM_AGENT_ERR_LINE,     /* agent的line错误, 一般是hotel guest模式必须用broadsoft服务器 */
    PFM_AGENT_ERR_USER,     /* user未输入错误 */
    PFM_AGENT_ERR_NUMBER,   /* 号码未输入错误 */
    PFM_AGENT_ERR_PARAM,    /* 参数错误 */
    
    PFM_AGENT_ERR_GENERAL,  /* 通用的错误，其他所有不确定的错误都返回此值 */
}pfmAgentErr_e;

/**
 * @brief agent的类型
 */
typedef enum
{
    PFM_AGENT_TYPE_NORMAL = 0,  /* 线路注册类型agent */
    PFM_AGENT_TYPE_HOTEL_GUEST, /* Broadsoft Hotel Guest agent */
    
    PFM_AGENT_TYPE_MAX,         /* 总是最后一个 */
}pfmAgentType_e;


/**
 * brief 获取agent number信息
 * @param buf 保存number信息的存储空间
 * @param size buf的大小
 * @return 返回agent的number信息
 */
char *pfmAgentGetNumber(char *buf, int32_t size);

/**
 * brief 获取agent user信息
 * @param buf 保存user信息的存储空间
 * @param size buf的大小
 * @return 返回agent的user信息
 */
char *pfmAgentGetUser(char *buf, int32_t size);

/**
 * brief 获取agent password信息
 * @param buf 保存password信息的存储空间
 * @param size buf的大小
 * @return 返回agent的password信息
 */
char *pfmAgentGetPassword(char *buf, int32_t size);

/**
 * brief 获取Agent的线路信息
 * @return 外线值
 */
int32_t pfmAgentGetLine();

/**
 * brief 获取Agent的类型
 * @return pfmAgentType_e类型
 */
pfmAgentType_e pfmAgentGetType();

/**
 * brief 获取Agent的状态信息
 * @return pfmAgentState_e类型
 */
pfmAgentState_e pfmAgentGetState();

/**
 * brief 获取Agent的子状态信息
 * @return pfmAgentSubState_e类型
 */
pfmAgentSubState_e pfmAgentGetStatus();

/**
 * brief 获取reason信息
 * @param buf 保存reason信息的存储空间
 * @param size buf的大小
 * @return 返回agent的reason信息
 */
char *pfmAgentGetReason(char *buf, int32_t size);

/**
 * brief 获取Agent LogOff时是否要求清除通话记录
 * @return TRUE/FALSE
 */
bool_t pfmAgentGetClearCallLog();

/**
 * @brief 设置agent的类型
 * @param value agent的类型值
 * @return 返回值OK/ERROR
 */
status_t pfmAgentSetType(pfmAgentType_e type);

/**
 * @brief 设置agent的line
 * @param value agent的line
 * @return 返回值OK/ERROR
 */
status_t pfmAgentSetLine(int32_t line);

/**
 * @brief 设置agent的号码
 * @param number agent号码配置
 * @return 返回OK/ERROR
 */
status_t pfmAgentSetNumber(char *number);

/**
 * @brief 设置agent的用户名
 * @param user 新的用户名
 * @return OK/ERROR
 */
status_t pfmAgentSetUser(char *user);

/**
 * @brief 设置agent的密码
 * @param password agent新的密码
 * @return OK/ERROR
 */
status_t pfmAgentSetPassword(char *password);

/**
 * @brief 设置agent的状态
 * @param value agent的状态值
 * @return 返回值OK/ERROR
 */
status_t pfmAgentSetStatus(pfmAgentSubState_e status);

/**
 * @brief 设置agent reason
 * @param line 线路
 * @param value 设置到的无应答前转号码的配置项的值
 * @return 返回值OK/ERROR
 */
status_t pfmAgentSetReason(char *reason);

/**
 * @brief 设置agent clear callLog配置，logoff时是否清除通话记录
 * @param clear TRUE:清除 FALSE:不清楚
 * @return 返回值OK/ERROR
 */
status_t pfmAgentSetClearCallLog(bool_t clear);

/**
 * @brief 通过agent set接口设置完参数后，logOn的处理
 * @return pfmAgentErr_e类型
 */
pfmAgentErr_e pfmAgentLogOnAfterSetting();

/**
 * @brief agent logOn的处理
 * @param void
 * @return OK/ERROR, 需要检查返回值
 */
status_t pfmAgentLogOnRequest();

/**
 * @brief agent logOff 的处理
 * @param action clear 清配置并取消注册，unregister只取消注册
 * @return OK/ERROR, 需要检查返回值
 */
status_t pfmAgentLogOffRequest(pfmAgentOffType_e type);

/**
 * @brief agent logon后修改clearCallLog/status/reason后的处理
 * @param 无
 * @return pfmAgentErr_e类型
 */
pfmAgentErr_e pfmAgentSettingsApply();

/**
 * @brief 上报给pfmFeature模块进行与服务器状态同步。内部使用接口
 */
status_t pfmAgentFeatureSyncInform(int32_t line, int32_t state, char *reason);

/**
 * @brief PFM Agent模块初始化函数
 * @param void
 * @return void
 */
void pfmAgentModuleInit();

/**
 * @brief PFM Agent模块取消初始化
 * @param void
 * @return void
 */
void pfmAgentModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif
