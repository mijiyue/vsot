/**
 * @file caApi.h
 * @brief am 定义CA模块需要的类型和宏定义，以及公共接口声明
 * @author 
 */
#ifndef CA_API_HEADER
#define CA_API_HEADER

#include "coreBaseTypes.h"
#include "coreKeyDefs.h"
#include "coreBaseDefs.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief edial相关信息
 */
typedef struct
{
    char number[E164_LEN_MAX];  /*要更新的号码, 如果号码不需要更新，请赋值为 CFM_NONE_STRING_LABEL "none"*/
    int32_t line;   /* 要更新的线路, 如果线路不需要更新，请传-1*/
    bool_t update;  /*更新后的号码是否要通知其他UI。如果是UI通过CFM的callInfoChanged事件收到的号码，就是FALSE,因为这个事件每个UI都会收到，
                     甚至UI都可以不用告诉CA，因为CA也会收到,这样可以避免循环更新。其他情况就传TRUE*/
    
}caDialInfo_t;


/**
 * @brief CA模块的初始化，入口
 * @param void
 * @param void
 */
void caModuleInit();

/**
 * @brief CA模块的取消初始化函数
 * @param void
 * @param void
 */
void caModuleUnInit();

/**
 * @brief CA处理外部(UI)发送的按键
 * @param keyType 需要处理的按键
 * @param keyStatus 按键状态 按键按下或者抬起
 * @param keyValue, 如果是数字按键，表示按键的实际值，非数字键设为0
 * @return OK/ERROR
 */
status_t caKeyRequest(vCoreKey_e keyType, vCoreKeyStatus_e status, char keyValue);

/**
 * @brief CA处理外部(UI)号码更新的请求
 * @param number 要更新的号码
 * @param update 更新后的号码是否要通知其他UI。
 * 如果是UI通过CFM的callInfoChanged事件收到的号码，就是FALSE,因为这个事件每个UI都会收到，
 * 甚至UI都可以不用告诉CA，因为CA也会收到,这样可以避免循环更新。其他情况就传TRUE
 * @return OK/ERROR
 */
status_t caNumberRequest(char *number, bool_t update);

/**
 * @brief CA处理外部(UI)号码和线路等信息更新的请求
 * @param dialInfo 存储要更新的信息
 * @return OK/ERROR
 */
status_t caEdialRequest(caDialInfo_t *dialInfo);

/**
 * @brief xfer selection或者conf selection界面用户选中某一路通话进行转移或者三方操作
 * @param 被选中的通话chan，NEWCALL 传本次dialing的chan即可
 * @return void
 */
void caDialingSelectionRequest(int32_t selecChan);

/*
* @brief 检查当前所有通话是否存在处于ring状态的通话
* @param 无
* @return 存在返回通话的chan，否则返回0
*/
int32_t caInfoHaveRingCall();

/**
 * @brief conf selection界面用户选中多路通话进行多方会议操作
 * @param chanList 被选中的通话chanList
 * @return 无
 */
void caSelectCallsToConference(ulist_t *chanList);


#ifdef __cplusplus
}
#endif

#endif

