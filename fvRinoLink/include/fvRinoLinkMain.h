#ifndef _FANVIL_RINO_LINK_API_H_
#define _FANVIL_RINO_LINK_API_H_

#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "RinoLink_API.h"
#include "mqttApi.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

/**
* @brief 获取rino状态来通知sip是否注册成功
* @param 
* @return 注册状态
*/
mqttSipRegisterType_e fvRinoLinkSipRegGet();
int32_t fvRinoLinkAidGet();
char *fvRinoLinkLocalChannelNameGet();
char *fvRinoLinkRomoteChannelNameGet();
status_t fvRinoLinkUidSet(int32_t uid);
status_t fvRinoLinkTokenSet(char *channelName, char *token,mqttChannelNameType_e type, int timeout);
status_t fvRinoLinkTokenRefresh(int conn_id, char* token);
status_t fvRinoLinkChannelNameNegotiationProcess(char *local, char *remote);
status_t fvRinoLinkTokenGetProcess(char *channelName, bool_t rejoin,int32_t connectId, mqttChannelNameType_e type);
status_t fvRinoLinkStart(Rinolink_SnParam_t *pstSNParamInfo,char *rinoMqrrUrl);
status_t fvRinoLinkMoudleInit();
status_t fvRinoLinkMoudleUninit();

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif

#endif
