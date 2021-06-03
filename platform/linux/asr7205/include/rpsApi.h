/**
 * @file rpsApi.h
 * @brief 远程升级服务管理模块
 * @author Candy 2017-12-14
 */
 
#ifndef _RPS_API_H_
#define _RPS_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief rps名字统一定义
 */
#define RPS_MODULE_NAME_FDPS     "fdps"
#define RPS_MODULE_NAME_DIGIUN   "digium"
#define RPS_MODULE_NAME_KCT      "kct"
#define RPS_MODULE_NAME_ALE      "ale"
#define RPS_MODULE_NAME_RTK      "rtk"

#define RPS_RESULT_EVENT      "RPS_RESULT_EVENT"  /*rps result 结果通知*/
#define RPS_AP_REQUEST        "RPS_AP_REQUEST"       /*通知AP执行本地的autoProvision*/
#define RPS_LOCKDOWN_INFORM   "RPS_LOCKDOWN_INFORM"  /*锁话机事件通知给UI*/

/**
 * @brief rps执行后的返回状态
 */
typedef enum
{
    RPS_STATUS_IDLE = 0,  /* RPS未执行*/
    RPS_STATUS_OK,        /* RPS 模块自己完成自动部署*/
    RPS_STATUS_BYPASS,    /* RPS 模块不处理自动部署 走ap*/
    RPS_STATUS_ERR,       /* RPS 模块错误 , 服务器连接失败，内容错误等，统一一个错误*/
    RPS_STATUS_LOCKDOWN,  /* RPS 模块处理完成，但是要求锁定设备 */
    
}rpsStatus_e;

typedef rpsStatus_e (*rpsMasterExecutePtr)();

/**
 * @brief 添加rps信息到rps管理队列，交由rps master统一管理
 * @param name rps的名字
 * @param url 需要处理的URL
 * @param rpsMasterExecute rps的执行处理，阻塞调用
 */
status_t rpsAddMaster(char *name, rpsMasterExecutePtr rpsMasterExecute, char *url);

/**
 * @brief rps管理模块初始化
 * @param void
 * @return OK/ERROR
 */
status_t rpsModuleInit();

/**
 * @brief rps管理模块取消初始化
 * @param void
 * @return OK/ERROR
 */
status_t rpsModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif 

