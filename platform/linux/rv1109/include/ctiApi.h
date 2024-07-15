/**
 * @file  ctiApi.h
 * @brief CTI模块对外的api接口和回调注册模块头文件
 *
 *
 * @author Tony 创建于 2015年10月19日12:05:12
*
*/

#ifndef _CTI_API_H_
#define _CTI_API_H_

#include "coreBaseTypes.h"
#include "ulist.h"
#include "coreKeyDefs.h"

#ifdef __cplusplus
extern "C" {
#endif


#define CTI_MODULE_NAME  "CTI"

#define CTI_ACTIVE_URI_PREFIX "/cgi-bin/ConfigManApp.com"


/**
 * @brief:设备的技能节点
 */
typedef struct
{
    int32_t version;      //版本号
    bool_t support;       //是否支持，TRUE表示支持
    char *name;           //功能名称
}equipmentSkill_t;

/**
 * @brief:url发生改变会将现有设备支持数据上报，如果数据没有准备好则不会等待数据准备完毕之后重新发送
 * @return: 无
 */
void equipmentCapabilityUrlChange();

/**
 * @brief:将记录设备支持数据的链表通过uParaJson转换为字符串,并保存
 * @param:inputList,记录设备支持数据的链表，节点为equipmentSkill_t类型
 * @return:成功返回TRUE,失败返回FALSE
 */
bool_t equipmentCapabilityRegister(ulist_t *inputList);



typedef status_t (*ctiActiveUriProcessCb)(char *queryString, char *result, int32_t len);

/**
 * @brief 当需要上报的按键按下，提供相应模块按键的信息用来合成最终url
 */
typedef status_t (*ctiGetActiveKeyInfoCb)(vCoreKey_e keyIndex, char *value, int32_t valueSize, char *keyName, char *nameSize);

/*
* @brief cti模块初始化
* @return OK
*/
status_t ctiInit();

/*
* @brief cti模块取消初始化
* @return OK
*/
status_t ctiUninit();

/*
* @brief cti模块发送不需要解析的Url字符串
* @return OK
*/
void ctiActionUrlWithoutParseMsgSend(char *url);

/*
* @brief 如果是特殊格式的url，其它模块可以自己解析
*/
status_t ctiActiveUriProcessFuncRegister(ctiActiveUriProcessCb func);
void ctiActiveUriProcessFuncUnregister(ctiActiveUriProcessCb func);

void ctiGetActiveKeyInfoCbRegister(ctiGetActiveKeyInfoCb func);

typedef enum
{
    CTI_LINE_STATE = 1,
    CTI_INSUFFICIENT_ROM,
    CTI_RESET_PHONE,
    CTI_START_REBOOT,

    //门禁处理以下3个事件
    CTI_EGS_LOCK_STATE,    //门锁状态
    CTI_EGS_RUNNING_STATE, //门禁运行状态
    CTI_EGS_OPENING_LOG,   //开门日志
    CTI_TAMPER_DEVICE = 9,/**<防拆告警*/
}ctiActionUrlCommonEvent_e;

bool_t  ctiActionUrlCommonEventConcerned(ctiActionUrlCommonEvent_e commonEventType);

/**
 * @brief 获取防拆状态注册回调
 * @param 无
 * @return TRUE/FALSE
 */
typedef bool_t (*pCtiGetPreventTamperState_f)();
void ctiRegisterPreventTamperStateGetCb(pCtiGetPreventTamperState_f funcPtr);


#ifdef __cplusplus
}
#endif

#endif


