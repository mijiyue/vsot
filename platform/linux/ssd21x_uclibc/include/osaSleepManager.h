#ifndef H_OSA_SLEEP_MANAGER
#define H_OSA_SLEEP_MANAGER

/* 
  OSA(Operating System Adapter) 
  SM(Sleep Manager) 
*/

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 休眠管理模块定义的系统资源锁类型；应用根据需要申请相关资源，以阻止系统休眠 */
#define OSA_SM_LOCK_CPU     (1<<0)  /* 系统cpu资源锁 */
#define OSA_SM_LOCK_SCREEN  (1<<1)  /* 系统屏幕资源锁 */
#define OSA_SM_LOCK_LED     (1<<2)  /* 系统led资源锁 */


typedef int32_t osaSmAppId_t;   /* 活跃应用的唯一id; 合法值：0~N */
//typedef int32_t osaSmTimerId_t; /* 睡眠管理模块唤醒定时器的唯一id; 合法值：0~N */

/* 系统唤醒后的回调函数定义；各个应用根据需要注册时提供一个回调，以便系统唤醒时及时处理 */
typedef void (*osaSmWakeUpFuncPtr)();

typedef osaSmAppId_t (*osaSmRegisterAppFuncPtr)(const char *name, osaSmWakeUpFuncPtr cb);
typedef void (*osaSmUnregisterAppFuncPtr)(osaSmAppId_t appId);
typedef status_t (*osaSmAddActiveAppFuncPtr)(osaSmAppId_t appId, int32_t lockType);
typedef status_t (*osaSmDelActiveAppFuncPtr)(osaSmAppId_t appId);
typedef status_t (*osaSmUpdateActiveAppLockFuncPtr)(osaSmAppId_t appId, int32_t lockType);

typedef status_t (*osaSmAddWakeUpTimerFuncPtr)(osaSmAppId_t appId, int32_t interval);
typedef status_t (*osaSmDelWakeUpTimerFuncPtr)(osaSmAppId_t appId);

typedef int32_t (*osaSmAddPeriodicSendFuncPtr)(uint16_t srcPort, char *destIp, uint16_t destPort, uint8_t *data, int32_t len, int32_t interval);
typedef void (*osaSmDelPeriodicSendFuncPtr)(int32_t id);

typedef struct
{
    osaSmRegisterAppFuncPtr registerAppCb;      /* 系统提供的注册应用给休眠管理的回调 */
    osaSmUnregisterAppFuncPtr unregisterAppCb;  /* 系统提供的注销休眠管理已注册的应用的回调 */
    
    osaSmAddActiveAppFuncPtr addAppCb;      /* 系统提供的添加一个活跃应用的回调 */
    osaSmDelActiveAppFuncPtr delAppCb;      /* 系统提供的删除一个活跃应用的回调 */
    osaSmUpdateActiveAppLockFuncPtr updateAppLockCb;    /* 更新app所需系统资源锁 */
    
    osaSmAddWakeUpTimerFuncPtr addTimerCb;  /* 系统提供的添加定时唤醒的回调 */
    osaSmDelWakeUpTimerFuncPtr delTimerCb;  /* 系统提供的删除定时唤醒的回调 */

    osaSmAddPeriodicSendFuncPtr addPeriodicSendCb;
    osaSmDelPeriodicSendFuncPtr delPeriodicSendCb;
}osaSmFuncSet_t;

/**
 * @brief 产品注册休眠管理所需回调接口；osa休眠管理封装相关接口给上层应用使用
 * @param funcSet 产品注册的回调函数集合
 * @return 无
 */
void osaSmRegisterFuncSet(osaSmFuncSet_t *funcSet);


/****************************** 以下接口是提供给上层应用使用的 *********************************/
/**
 * @brief 应用注册到休眠管理模块接口，以便使用休眠管理模块提供的功能
 * @param name 应用的名称；唯一标识一个应用
 * @param cb 应用提供的休眠唤醒回调函数；当系统唤醒时会通过回调通知应用
 * @return 休眠管理模块为每个注册应用定义的唯一ID
 */
osaSmAppId_t osaSmRegisterApp(const char *name, osaSmWakeUpFuncPtr cb);

/**
 * @brief 应用从休眠管理模块中注销
 * @param appId 应用注册休眠管理模块时返回的唯一ID
 * @return 无
 */
void osaSmUnregisterApp(osaSmAppId_t appId);


/**
 * @brief 应用处于活跃状态，通知休眠管理模块申请cpu锁，以便阻止系统休眠
 * @param appId 应用注册休眠管理模块时返回的唯一ID
 * @param lockType 应用需要锁住的系统资源类型; 可以运用'|'运算符将多个类型组合到一起
 * @return OK/ERROR
 */
status_t osaSmAddActiveApp(osaSmAppId_t appId, int32_t lockType);

/**
 * @brief 应用处于休眠状态，不再需要占用cpu资源，通知休眠管理模块，以便系统可以休眠
 * @param appId 应用注册休眠管理模块时返回的唯一ID
 * @return OK/ERROR
 */
status_t osaSmDelActiveApp(osaSmAppId_t appId);

/**
 * @brief 活跃应用所需资源锁发生改变，更新系统所需资源类型
 * @param appId 应用注册休眠管理模块时返回的唯一ID
 * @param lockType 应用需要锁住的系统资源类型; 可以运用'|'运算符将多个类型组合到一起
 * @return OK/ERROR
 */
status_t osaSmUpdateActiveAppLockType(osaSmAppId_t appId, int32_t lockType);


/**
 * @brief 应用添加定时唤醒定时器，以便系统休眠后也可以在指定时间时唤醒系统，以便应用得以执行
 * @param appId 应用注册休眠管理模块时返回的唯一ID
 * @param interval 定时唤醒时间长度；单位: 毫秒
 * @return OK/ERROR
 */
status_t osaSmAddWakeUpTimer(osaSmAppId_t appId, int32_t interval);

/**
 * @brief 应用删除不再需要的定时唤醒定时器
 * @param appId 应用注册休眠管理模块时返回的唯一ID
 * @return OK/ERROR
 */
status_t osaSmDelWakeUpTimer(osaSmAppId_t appId);

int32_t osaSmAddPeriodicSendSerivce(uint16_t srcPort, char *destIp, uint16_t destPort, char *data, int32_t len, int32_t interval);

void osaSmDelPeriodicSendSerivce(int32_t id);

/**
 * @brief 获取系统是否支持休眠管理功能
 * @return TRUE/FALSE
 */
bool_t osaSmIsSupported();

#ifdef __cplusplus
}
#endif

#endif

