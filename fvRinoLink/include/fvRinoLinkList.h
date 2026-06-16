#ifndef _FANVIL_RINO_LINK_LIST_H_
#define _FANVIL_RINO_LINK_LIST_H_

#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "RinoLink_API.h"
#include "ulist.h"
#include "logApi.h"
#include "uMem.h"
#include "uString.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

/**
* @brief 已经绑定通道的通话数量获取接口
* @param  
* @return 总数
*/
int32_t fvRinoLinkCallListSizeGet();

/**
* @brief 已经绑定通道的监控数量获取接口
* @param  
* @return 总数
*/
int32_t fvRinoLinkMonitorListSizeGet();

/**
* @brief 通话和通道绑定接口
* @param  1.远端号码 2.通道名称
* @return OK or ERROR
*/
status_t fvRinoLinkListCallAdd(char *remoteNum, char *channelName);

/**
* @brief 监控和通道绑定接口
* @param  1.远端号码 2.通道名称
* @return OK or ERROR
*/
status_t fvRinoLinkListMonitorAdd(char *remoteNum, char *channelName);

/**
* @brief 删除通话和通道接口
* @param  远端号码
* @return OK or ERROR
*/
status_t fvRinoLinkListTokenInfoDelete(char *remoteNum);

/**
* @brief 删除监控接口
* @param  远端号码
* @return OK or ERROR
*/
status_t fvRinoLinkListMonitorInfoDelete(char *remoteNum);

/**
* @brief 添加通话token信息接口
* @param  1.远端号码 2.token信息
* @return OK or ERROR
*/
status_t fvRinoLinkListCallTokenInfoAdd(char *remoteNum, Agora_RTCToken *tokenInfo);

/**
* @brief 添加通话token信息接口
* @param  1.远端号码 2.token信息
* @return OK or ERROR
*/
status_t fvRinoLinkListMonitorTokenInfoUpdate(Agora_RTCToken *tokenInfo);

/**
* @brief 更新通话token信息接口
* @param  token信息
* @return OK or ERROR
*/
status_t fvRinoLinkListCallTokenInfoUpdate(Agora_RTCToken *tokenInfo);

/**
* @brief 获取通话token信息接口
* @param  远端号码
* @return token信息
*/
Agora_RTCToken *fvRinoLinkListCallTokenInfoGet(char *remoteNum);

/**
* @brief 获取监控token信息接口
* @param  
* @return token信息
*/
Agora_RTCToken *fvRinoLinkListMonitorTokenInfoGet();

/**
* @brief 获取通话通道名称接口
* @param  远端号码
* @return 通道名称
*/
char *fvRinoLinkListCallChannelGet(char *remoteNum);

/**
* @brief 获取通话通道名称接口
* @param  index
* @return 通道名称
*/
char *fvRinoLinkListCallChannelGetByIndex(int32_t pos);

/**
* @brief 获取正在通话的通道名称接口
* @param  
* @return 通道名称
*/
char *fvRinoLinkListActiviteCallChannelGet();

/**
* @brief 获取监控的通道名称接口
* @param  
* @return 通道名称
*/
char *fvRinoLinkListMonitorChannelGet();

/**
* @brief 清空监控token信息接口
* @param  
* @return OK or ERROR
*/
status_t fvRinoLinkListMonitorChannelReset();

/**
* @brief 清空全部监控号码列表（不清 channel/token，与 MonitorChannelReset 配合使用）
* @param
* @return OK or ERROR
*/
status_t fvRinoLinkListMonitorClean();

/**
* @brief 查询是否是最后一个监控接口
* @param  远端号码
* @return TRUE or FALSE
*/
bool_t fvRinoLinkListLastMonitorCheck(char *remoteNum);

/**
* @brief 设置当前通话为activite接口
* @param  远端号码
* @return OK or ERROR
*/
status_t fvRinoLinkListActiviteCallSet(char *remoteNum);

/**
* @brief 设置全部通话为非activite接口
* @param  
* @return OK or ERROR
*/
status_t fvRinoLinkListActiviteCallReset();

/**
* @brief 设置全部通话为非activite接口
* @param  
* @return OK or ERROR
*/
bool_t fvRinoLinkListActiviteCallCheck();

/**
* @brief 当前号码是否已经绑定通道名称
* @param 远端号码
* @return TRUE or FALSE
*/
bool_t fvRinoLinkListCallInfoHaveCheck(char *remoteNum);

/**
* @brief 当前号码是否已经绑定通道名称
* @param 远端号码
* @return TRUE or FALSE
*/
bool_t fvRinoLinkListMonitorInfoHaveCheck(char *remoteNum);

/**
* @brief 切换通道通知app接口
* @param 1.监控的app链表 2.token信息
* @return OK or ERROR
*/
status_t fvRinoLinkListMonitorGetProcess(ulist_t **appList,Agora_RTCToken *tokenInfo);

/**
* @brief 通话通道通清空接口
* @param 
* @return OK or ERROR
*/
status_t fvRinoLinkListCallClean();

/**
* @brief call id重复检查
* @param 1.号码 2.call id
* @return TRUE or FALSE
*/
bool_t fvRinoLinkCallIdCheckExist(char *number, char *callId);

/**
* @brief 通话通道链表初始化
* @param 
* @return OK or ERROR
*/
status_t fvRinoLinkCallListInit();

/**
* @brief 通话通道链表反初始化
* @param 
* @return OK or ERROR
*/
status_t fvRinoLinkCallListUninit();

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif
