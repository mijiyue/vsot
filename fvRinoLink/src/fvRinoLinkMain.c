#include "RinoLink_API.h"
#include "fvRinoLinkMain.h"
#include "uString.h"
#include "logApi.h"
#include "uTimer.h"
#include "nmApi.h"
#include "cfmApi.h"
#include "uEvent.h"
#include "osaSystem.h"
#include "pmProtocol.h"
#include "fvRinoLinkList.h"
#include "uMem.h"
#include "cameraApi.h"
#include "mqttApi.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h> 
#include <unistd.h>
#include <fcntl.h>
#include <pthread.h> 
#include <sys/time.h>   // gettimeofday
#include <signal.h>
#include <netinet/in.h>
#include <netdb.h>  	// linux gethostbyname
#include <net/if.h>
#include <sched.h>
#include <stdarg.h>  // va_start va_end
#include <dirent.h>
#include <arpa/inet.h>	// inet_ntoa
#include <errno.h>
#include <stdbool.h>


/**
 * @brief 设备类型
*/
typedef enum
{
    FV_RINO_LINK_UNKNOWN = 0,
    FV_RINO_LINK_INDOORS,
    FV_RINO_LINK_DOOR_PHONE,
}fvRinoLinkDeviceType_e;

#define FV_RINO_LINK_TOKEN_GET_TIMEOUT 3
#define FV_RINO_INFO_PATH_USER          "/userdata/etc/user/rino_dir"
#define FV_RINO_P2P_INFO_PATH_USER      "/userdata/etc/user/rino_dir/Rino/p2pinfo"
/**
 * @brief 注册到CFM模块的名字
 */
#define FV_RINO_LINK_REGISTER_CFM_NAME    "fvRinoLink"

#define FV_RINO_LINK_TASK_NAME            "fvRinoLinkTask"
#define FV_RINO_LINK_TASK_PRIORITY        104
#define FV_RINO_LINK_TASK_STACK_SIZE      64*1024
#define FV_RINO_LINK_MSG_NUM_MAX          32
#define FV_RINO_LINK_SIP_DEFAULT_LINE		1
#define FV_RINO_LINK_SIP_SERVER_TYPE		43

STATIC char *fvRinoLinkMainLogName = "fvRinoLink.main";

STATIC MSG_Q_ID gEgsMsgQ = NULL;
STATIC bool_t gRinoRunFlag = FALSE;
STATIC int32_t gUid = 0;
STATIC Agora_RTCToken gUnboundTokenInfo = {0};
STATIC mqttSipRegisterType_e gRegisterStatus = MQTT_SIP_NO_REGISTER;
STATIC fvRinoLinkDeviceType_e gDeviceType = FV_RINO_LINK_UNKNOWN;
STATIC char gActiviteChannelName[MAX_CHANNEL_NAME_LENGTH] = {0};
STATIC int32_t gSipServerType = -1;
STATIC status_t fvRinoLinkMsgSend(fvRinoLinkMsgInfo_t *msg);

typedef enum 
{
    FV_RINO_LINK_TOKEN_RESET = 0,
    FV_RINO_LINK_TOKEN_GET = 1,
}fvRinoLinkTokenStatus_e;

mqttSipRegisterType_e fvRinoLinkSipRegGet()
{
    return gRegisterStatus;
}

/**
 * @brief 设置媒体流模式配置
 * @param 
 * @return ERROR or OK
**/
STATIC status_t fvRinoLinkSipAdapterConfigSet(int32_t state)
{
    char itemName[NAME_LEN_MAX] = {0};

    if(REGISTER_SUCESS == state)
    {
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_STRICT_PROXY);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "1");
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_DIRECT_CONTACT);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);//0正常rtp传输 43共享一路外挂filter
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "43");
    }
    else
    {
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_STRICT_PROXY);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_DIRECT_CONTACT);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "1");
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);//0正常rtp传输 43共享一路外挂filter
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
    }
    configApply();
    return OK;
}

STATIC status_t fvRinoLinkSipRegChangeProcess(mqttSipRegisterType_e type)
{
    mqttSipRegisterType_e fvMqttStatus = mqttSipRegGet();
    int32_t getState = REGISTER_FAILED;
    int32_t getReason = REGISTER_403;
    int32_t setState = REGISTER_FAILED;
    int32_t setReason = REGISTER_403;
    char itemValue[16] = {0};
    char itemName[NAME_LEN_MAX] = {0};

    gRegisterStatus = type;
    if(MQTT_SIP_REGISTER == type)
    {
        if(MQTT_SIP_REGISTER == fvMqttStatus)
        {
            setState = REGISTER_SUCESS;
            setReason = REGISTER_REGISTERED;
        }
        else
        {
            setState = REGISTER_FAILED;
            setReason = REGISTER_403;
        }
    }
    else
    {
        if(MQTT_SIP_REGISTER == fvMqttStatus)
        {
            setState = REGISTER_FAILED;
            setReason = REGISTER_TIMEOUT;
        }
        else
        {
            setState = REGISTER_FAILED;
            setReason = REGISTER_SYSTEM_ERROR;
        }
        
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_ENABLE_REG);
    configItemValueGet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, itemValue);
    if(0 == strcmp(itemValue,"1"))
    {
        pmGetRegisterStatebyProtocol(SIP_PROTOCOL,1,&getState,&getReason);
        if(getState != setState)
        {
            pmRecvLineRegisterStateProcess(SIP_PROTOCOL,1,setState,setReason);
            if(REGISTER_SUCESS == setState)
            {
                fvRinoLinkSipAdapterConfigSet(setState);
            }
            else
            {
                fvRinoLinkSipAdapterConfigSet(setState);
            }
        }
    }
    else
    {

    }
    return OK;
}
STATIC const char *fvRinoLinkEventToString(fvRinoLinkEventType_e event)
{
    switch(event)
    {
        case FV_RINO_LINK_EVENT_JOIN_CHANNEL:     	return "join channel";
        case FV_RINO_LINK_EVENT_LEAVE_CHANNEL:  	return "leave channel";
        default:									return "invalid event";
    }
}

STATIC status_t fvRinoLinkChannelCreate(char *channelBuf,int32_t len);

STATIC bool_t fvRinoLinkChannelNameValid(const char *channelName)
{
    return (NULL != channelName && 0 != strlen(channelName));
}

STATIC status_t fvRinoLinkJoinChannelProcess(fvRinoLinkJoinInfo_t *joinInfo)
{
    int32_t ret = OPRT_FAIL;
    Agora_TokenData tokenData = {0};

    logDebug(fvRinoLinkMainLogName, "[%s]num = [%s] channel name = [%s]!\n",__FUNCTION__,joinInfo->remoteNum,joinInfo->tokenInfo.channelName);

    fvRinoLinkListActiviteCallSet(joinInfo->remoteNum);
    if(0 != strlen(gActiviteChannelName))
    {
        if(0 == strncmp(joinInfo->tokenInfo.channelName,gActiviteChannelName,strlen(gActiviteChannelName)))
        {
            logInfo(fvRinoLinkMainLogName, "[%s]channel name same,not need to leave!\n",__FUNCTION__);
            return (ret = OPRT_OK);
        }
        else
        {
            logWarn(fvRinoLinkMainLogName, "[%s]need to leave first [%s]!\n",__FUNCTION__,gActiviteChannelName);
            ret = Rinolink_Leave_Agora_Channel(gActiviteChannelName);
            if(OPRT_FAIL == ret)
            {
                logError(fvRinoLinkMainLogName, "[%s] error!\n",__FUNCTION__);
            }
            memset(gActiviteChannelName,0,sizeof(gActiviteChannelName));
        }
    }
    tokenData.rtcTokenCount = 1;
    memcpy(&tokenData.rtcTokens[0],&joinInfo->tokenInfo,sizeof(Agora_RTCToken));
    ret = Rinolink_Join_Agora_Channel(&tokenData);
    if(OPRT_FAIL == ret)
    {
        logError(fvRinoLinkMainLogName, "[%s] error!\n",__FUNCTION__);
    }
    uStrSafeCopy(gActiviteChannelName,sizeof(gActiviteChannelName),joinInfo->tokenInfo.channelName);
    return ret;
}

STATIC status_t fvRinoLinkTokenRefreshProcess(int conn_id, char *tokenStr)
{
    int32_t ret = OPRT_FAIL;

    logDebug(fvRinoLinkMainLogName, "[%s]!\n",__FUNCTION__);
    ret = Rinolink_Refresh_Agora_Token(conn_id,tokenStr);
    if(OPRT_FAIL == ret)
    {
        logError(fvRinoLinkMainLogName, "[%s] error!\n",__FUNCTION__);
    }
    return ret;
}

STATIC status_t fvRinoLinkLeaveChannelProcess(fvRinoLinkLeaveInfo_t *info)
{
    int32_t ret = OPRT_FAIL;

    logDebug(fvRinoLinkMainLogName, "[%s] channel name = [%s]!\n",__FUNCTION__,info->channelName);
    fvRinoLinkListActiviteCallReset();
    if(0 == strncmp(gActiviteChannelName,info->channelName,strlen(info->channelName)))
    {
        memset(gActiviteChannelName,0,sizeof(gActiviteChannelName));
    }
    ret = Rinolink_Leave_Agora_Channel(info->channelName);
    if(OPRT_FAIL == ret)
    {
        logError(fvRinoLinkMainLogName, "[%s] error!\n",__FUNCTION__);
    }
    return OK;
}

STATIC status_t fvRinoLinkTokenUpdateProcess(Agora_RTCToken *tokenInfo)
{
    status_t ret = ERROR;
    char *channelName = NULL;

    logDebug(fvRinoLinkMainLogName, "[%s] channel = [%s]!\n",__FUNCTION__,tokenInfo->channelName);
    ret = fvRinoLinkListCallTokenInfoUpdate(tokenInfo);
    if(ERROR == ret)
    {
        logError(fvRinoLinkMainLogName, "[%s] fvRinoLinkListInfoUpdate error!\n",__FUNCTION__);
    }

    channelName = fvRinoLinkListMonitorChannelGet();
    if(channelName)
    {
        if(0 == strcmp(tokenInfo->channelName,channelName))
        {
            ret = fvRinoLinkListMonitorTokenInfoUpdate(tokenInfo);
            if(ERROR == ret)
            {
                logError(fvRinoLinkMainLogName, "[%s] fvRinoLinkListInfoUpdate error!\n",__FUNCTION__);
            }
        }
    }
    else
    {
        logError(fvRinoLinkMainLogName, "[%s] monitor channel name get error!\n",__FUNCTION__);
    }
    

    return OK;
}

STATIC status_t fvRinoLinkChannelCreate(char *channelBuf,int32_t len)
{
    struct timeval time;
    char mac[MAC_LEN_MAX];

    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);

    gettimeofday(&time,NULL);
    snprintf(channelBuf,len,"%s_%ld%ld",mac,time.tv_sec,time.tv_usec/1000);
    return OK;
}

STATIC status_t fvRinoLinkChannelChangeSendToApp(Agora_RTCToken *tokenInfo)
{
    ulist_t *appList = NULL;
    char *appItem = NULL;
    int32_t pos = 0;

    logDebug(fvRinoLinkMainLogName, "[%s] channel = [%s]!\n",__FUNCTION__,tokenInfo->channelName);
    fvRinoLinkListMonitorGetProcess(&appList, tokenInfo);
    if(appList)
    {
        while(!uListEol(appList, pos))
        {
            appItem = (char *)uListGet(appList, pos);
            if(appItem)
            {
                mqttClientChannelChangeSend(appItem,tokenInfo->channelName);
            }
            pos++;
        }
    }
    return OK;
}

char * fvRinoLinkChannelNameGet(char *remoteNum)
{
    if(NULL != fvRinoLinkListCallChannelGet(remoteNum))
    {
        return fvRinoLinkListCallChannelGet(remoteNum);
    }
    else if(NULL != fvRinoLinkListMonitorChannelGet())
    {
        return fvRinoLinkListMonitorChannelGet();
    }
    return NULL;
}

int32_t fvRinoLinkAidGet()
{
    return gUid;
}

status_t fvRinoLinkUidSet(int32_t uid)
{
    if(0 == uid)
    {
        logWarn(fvRinoLinkMainLogName, "[%s] uid = 0!\n",__FUNCTION__);
    }
    gUid = uid;
    return OK;
}

status_t fvRinoLinkTokenGetProcess(fvRinoLinkTokenGetInfo_t *info)
{
    mqttTokenGetInfo_t tokenGetInfo = {0};

    if(NULL == info)
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ERROR;
    }

    logDebug(fvRinoLinkMainLogName, "[%s] channel name = [%s] type = [%d]!\n",__FUNCTION__,info->channelName,info->type);
    uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),info->channelName);
    uStrSafeCopy(tokenGetInfo.remoteNumber,sizeof(tokenGetInfo.remoteNumber),info->remoteNumber);
    tokenGetInfo.rejoin = info->rejoin;
    tokenGetInfo.connectId = info->connectId;
    tokenGetInfo.aid = gUid;
    tokenGetInfo.type = info->type;
    mqttClientTokenGetSend(&tokenGetInfo);
    return OK;
}

status_t fvRinoLinkJoinChannelMsgSend(char *remoteNumber, Agora_RTCToken *recvTokenInfo)
{
    fvRinoLinkMsgInfo_t msg;
    int32_t ret;

    if(NULL == remoteNumber || NULL == recvTokenInfo)
    {
        logError(fvRinoLinkMainLogName, "%s params is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(fvRinoLinkMsgInfo_t));
    msg.event = FV_RINO_LINK_EVENT_JOIN_CHANNEL;  
    msg.u.joinInfo = (fvRinoLinkJoinInfo_t *)uMalloc(sizeof(fvRinoLinkJoinInfo_t));
    if (!msg.u.joinInfo)
    {
        logError(fvRinoLinkMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    memcpy(&msg.u.joinInfo->tokenInfo,recvTokenInfo,sizeof(Agora_RTCToken));
    uStrSafeCopy(msg.u.joinInfo->remoteNum,sizeof(msg.u.joinInfo->remoteNum),remoteNumber);
    ret = fvRinoLinkMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.joinInfo);
        msg.u.joinInfo = NULL;
        logError(fvRinoLinkMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

status_t fvRinoLinkLeaveChannelMsgSend(char *channel)
{
    fvRinoLinkMsgInfo_t msg;
    int32_t ret;

    if(NULL == channel)
    {
        logError(fvRinoLinkMainLogName, "%s channel is NULL !\n", __FUNCTION__);
        return ERROR;
    }

    memset(&msg, 0, sizeof(fvRinoLinkMsgInfo_t));
    msg.event = FV_RINO_LINK_EVENT_LEAVE_CHANNEL;

    msg.u.leaveInfo = (fvRinoLinkLeaveInfo_t *)uMalloc(sizeof(fvRinoLinkLeaveInfo_t));
    if (!msg.u.leaveInfo)
    {
        logError(fvRinoLinkMainLogName, "%s malloc error !\n", __FUNCTION__);
        return ERROR;
    }
    uStrSafeCopy(msg.u.leaveInfo->channelName,sizeof(msg.u.leaveInfo->channelName),channel);
    ret = fvRinoLinkMsgSend(&msg);
    if (ret != OK)
    {
        uFree(msg.u.leaveInfo);
        msg.u.leaveInfo = NULL;
        logError(fvRinoLinkMainLogName, "%s send error !\n", __FUNCTION__);
        return ERROR;
    }
    return OK;
}

STATIC void fvRinoLinkLeaveMonitorChannelIfNeeded(const char *targetChannel)
{
    char *monitorChannel = fvRinoLinkListMonitorChannelGet();

    if (!fvRinoLinkChannelNameValid(monitorChannel))
    {
        return;
    }
    if (fvRinoLinkChannelNameValid(targetChannel) &&
        0 == strcmp(monitorChannel, targetChannel))
    {
        return;
    }
    fvRinoLinkLeaveChannelMsgSend(monitorChannel);
}

status_t fvRinoLinkTokenSet(fvRinoLinkTokenAckInfo_t *recvTokenInfo)
{
    Agora_RTCToken tokenInfo = {0};
    char *channelName = NULL;

    if(NULL == recvTokenInfo)
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ERROR;
    }

    logDebug(fvRinoLinkMainLogName, "[%s] channel name = [%s] type = [%d]!\n",
                                __FUNCTION__,recvTokenInfo->tokenGetInfo.channelName,recvTokenInfo->tokenGetInfo.type);
    
    uStrSafeCopy(tokenInfo.channelName,sizeof(tokenInfo.channelName),recvTokenInfo->tokenGetInfo.channelName);
    uStrSafeCopy(tokenInfo.rtcToken,sizeof(tokenInfo.rtcToken),recvTokenInfo->tokenStr);
    tokenInfo.expireSecond = recvTokenInfo->timeout;
    tokenInfo.uid = gUid;

    if(MQTT_RINO_CHANNEL_REFRESH == recvTokenInfo->tokenGetInfo.type)
    {
        if(TRUE == fvRinoLinkListActiviteCallCheck())
        {
            channelName = fvRinoLinkListActiviteCallChannelGet();
            if(channelName)
            {
                if(0 == strcmp(recvTokenInfo->tokenGetInfo.channelName,channelName))
                {
                    fvRinoLinkTokenRefreshProcess(recvTokenInfo->tokenGetInfo.connectId,recvTokenInfo->tokenStr);
                }
            }
            else
            {
                logError(fvRinoLinkMainLogName, "[%s] activite call channel name get error!\n",__FUNCTION__);
            }
        }
        else
        {
            channelName = fvRinoLinkListMonitorChannelGet();
            if(channelName)
            {
                if(0 == strcmp(recvTokenInfo->tokenGetInfo.channelName,channelName))
                {
                    fvRinoLinkTokenRefreshProcess(recvTokenInfo->tokenGetInfo.connectId,recvTokenInfo->tokenStr);
                }
            }
            else
            {
                logError(fvRinoLinkMainLogName, "[%s] monitor channel name get error!\n",__FUNCTION__);
            }
        }
        fvRinoLinkTokenUpdateProcess(&tokenInfo);
    }
    else if(MQTT_RINO_CALL_CHANNEL_CREATE == recvTokenInfo->tokenGetInfo.type)
    {
        fvRinoLinkListCallTokenInfoAdd(recvTokenInfo->tokenGetInfo.remoteNumber,&tokenInfo);
    }
    else if(MQTT_RINO_MONITOR_CHANNEL_CREATE == recvTokenInfo->tokenGetInfo.type)
    {
        fvRinoLinkListMonitorTokenInfoUpdate(&tokenInfo);
    }
    else if(MQTT_RINO_CHANNEL_UNBOUND == recvTokenInfo->tokenGetInfo.type)
    {
        memset(&gUnboundTokenInfo,0,sizeof(Agora_RTCToken));
        memcpy(&gUnboundTokenInfo,&tokenInfo,sizeof(Agora_RTCToken));
    }
    else
    {
        logError(fvRinoLinkMainLogName, "[%s] unknow type[%d]!\n",__FUNCTION__,recvTokenInfo->tokenGetInfo.type);
    }
    return OK;
}

status_t fvRinoLinkChannelUseUnbound(char *remoteNum)
{
    Agora_RTCToken *tokenInfo = NULL;
    fvRinoLinkTokenGetInfo_t tokenGetInfo = {0};
    if(NULL == remoteNum)
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ERROR;
    }
    if(0 != strlen(gUnboundTokenInfo.channelName))
    {
        fvRinoLinkListCallAdd(remoteNum,gUnboundTokenInfo.channelName);
    }
    else
    {
        if(0 < fvRinoLinkMonitorListSizeGet())
        {
            fvRinoLinkListCallAdd(remoteNum,fvRinoLinkListMonitorChannelGet());
            tokenInfo = fvRinoLinkListMonitorTokenInfoGet();
            if(tokenInfo && 0 != strlen(tokenInfo->channelName))
            {
                fvRinoLinkListCallTokenInfoAdd(remoteNum,tokenInfo);
            }
        }
        else
        {
            if(FV_RINO_LINK_INDOORS == gDeviceType)
            {
                fvRinoLinkChannelCreate(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName));
                tokenGetInfo.type = MQTT_RINO_CALL_CHANNEL_CREATE;
                uStrSafeCopy(tokenGetInfo.remoteNumber,sizeof(tokenGetInfo.remoteNumber),remoteNum);
                tokenGetInfo.rejoin = FALSE;
                tokenGetInfo.connectId = 0;
                fvRinoLinkTokenGetProcess(&tokenGetInfo);
                fvRinoLinkListCallAdd(remoteNum,tokenGetInfo.channelName);
                logWarn(fvRinoLinkMainLogName, "[%s]token regain number = [%s] channel = [%s]!\n",__FUNCTION__,remoteNum,tokenGetInfo.channelName);
            }
            else if(FV_RINO_LINK_DOOR_PHONE == gDeviceType)
            {
                fvRinoLinkChannelCreate(gUnboundTokenInfo.channelName,sizeof(gUnboundTokenInfo.channelName));
                uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),gUnboundTokenInfo.channelName);
                tokenGetInfo.rejoin = FALSE;
                tokenGetInfo.connectId = 0;
                tokenGetInfo.type = MQTT_RINO_CHANNEL_UNBOUND;
                fvRinoLinkTokenGetProcess(&tokenGetInfo);
                fvRinoLinkListCallAdd(remoteNum,tokenGetInfo.channelName);
                logWarn(fvRinoLinkMainLogName, "[%s]unbound token regain number = [%s] channel = [%s]!\n",__FUNCTION__,remoteNum,tokenGetInfo.channelName);
            }
            else
            {
                logError(fvRinoLinkMainLogName, "[%s]remoteNum = [%s] fail to handle !\n",__FUNCTION__,remoteNum);
            }
        }
    }
    logDebug(fvRinoLinkMainLogName, "[%s] number = [%s]!\n",__FUNCTION__,remoteNum);
    return OK;
}

status_t fvRinoLinkChannelBound(char *remoteNum,char *channelName,bool_t monitor)
{
    fvRinoLinkTokenGetInfo_t tokenGetInfo = {0};
    if(NULL == remoteNum || NULL == channelName)
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ERROR;
    }
    if(TRUE == monitor)
    {
        if(0 != strlen(gUnboundTokenInfo.channelName))
        {
            uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),gUnboundTokenInfo.channelName);
        }
        else
        {
            if(0 < fvRinoLinkMonitorListSizeGet())
            {
                char *existingChannel = fvRinoLinkListMonitorChannelGet();

                if (TRUE == fvRinoLinkListMonitorInfoHaveCheck(remoteNum))
                {
                    return OK;
                }
                if (fvRinoLinkChannelNameValid(existingChannel))
                {
                    fvRinoLinkListMonitorAdd(remoteNum, existingChannel);
                    return OK;
                }
            }
            if(TRUE == fvRinoLinkListActiviteCallCheck())
            {
                char *activeChannel = fvRinoLinkListActiviteCallChannelGet();

                if (fvRinoLinkChannelNameValid(activeChannel))
                {
                    uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),activeChannel);
                }
                else
                {
                    fvRinoLinkChannelCreate(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName));
                }
            }
            else
            {
                fvRinoLinkChannelCreate(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName));
            }
        }
        fvRinoLinkListMonitorAdd(remoteNum,tokenGetInfo.channelName);
        tokenGetInfo.type = MQTT_RINO_MONITOR_CHANNEL_CREATE;
    }
    else
    {
        if(0 == strlen(channelName))
        {
            if(0 != strlen(gUnboundTokenInfo.channelName))
            {
                uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),gUnboundTokenInfo.channelName);
            }
            else
            {
                if(TRUE == fvRinoLinkListActiviteCallCheck())
                {
                    fvRinoLinkChannelCreate(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName));
                }
                else
                {
                    if(0 < fvRinoLinkMonitorListSizeGet())
                    {
                        char *monitorChannel = fvRinoLinkListMonitorChannelGet();

                        if (fvRinoLinkChannelNameValid(monitorChannel))
                        {
                            uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),monitorChannel);
                        }
                        else
                        {
                            fvRinoLinkChannelCreate(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName));
                        }
                    }
                    else
                    {
                        fvRinoLinkChannelCreate(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName));
                    }
                }
            }
        }
        else
        {
            uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),channelName);
        }
        fvRinoLinkListCallAdd(remoteNum,tokenGetInfo.channelName);
        tokenGetInfo.type = MQTT_RINO_CALL_CHANNEL_CREATE;
    }
    uStrSafeCopy(tokenGetInfo.remoteNumber,sizeof(tokenGetInfo.remoteNumber),remoteNum);
    tokenGetInfo.rejoin = FALSE;
    tokenGetInfo.connectId = 0;
    if(0 == strlen(tokenGetInfo.channelName))
    {
        logError(fvRinoLinkMainLogName, "[%s] channel name empty after resolve, remote=[%s]!\n",
                 __FUNCTION__, remoteNum);
        return ERROR;
    }
    fvRinoLinkTokenGetProcess(&tokenGetInfo);
    logDebug(fvRinoLinkMainLogName, "[%s] number = [%s]  channel = [%s] type = [%d]!\n",
                                    __FUNCTION__,remoteNum,tokenGetInfo.channelName,tokenGetInfo.type);
    return OK;
}

status_t fvRinoLinkCallChannelUnbound(char *remoteNum)
{
    fvRinoLinkTokenGetInfo_t tokenGetInfo = {0};
    if(NULL == remoteNum)
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ERROR;
    }
    fvRinoLinkListTokenInfoDelete(remoteNum);

    logDebug(fvRinoLinkMainLogName, "[%s] number = [%s]!\n",__FUNCTION__,remoteNum);
    return OK;
}

status_t fvRinoLinkMonitorChannelUnbound(char *remoteNum)
{
    if(NULL == remoteNum)
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ERROR;
    }
    fvRinoLinkListMonitorInfoDelete(remoteNum);

    logDebug(fvRinoLinkMainLogName, "[%s] number = [%s]!\n",__FUNCTION__,remoteNum);
    return OK;
}

bool_t fvRinoLinkChannelHaveCheck(char *remoteNum)
{
    bool_t ret = FALSE;
    if(NULL == remoteNum)
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ret;
    }
    if(TRUE == fvRinoLinkListCallInfoHaveCheck(remoteNum) || TRUE == fvRinoLinkListMonitorInfoHaveCheck(remoteNum))
    {
        ret = TRUE;
    }
    return ret;
}

bool_t fvRinoLinkCallChannelHaveCheck(char *remoteNum)
{
    bool_t ret = FALSE;
    if(NULL == remoteNum)
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ret;
    }
    if(TRUE == fvRinoLinkListCallInfoHaveCheck(remoteNum))
    {
        ret = TRUE;
    }
    return ret;
}

status_t fvRinoLinkRecvSipPreview(char *remoteNum)
{
    Agora_RTCToken * tokenInfo = NULL;
    if(NULL == remoteNum)
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ERROR;
    }
    if(FV_RINO_LINK_DOOR_PHONE != gDeviceType)
    {
        logInfo(fvRinoLinkMainLogName, "[%s] not neel hanle!\n",__FUNCTION__);
        return OK;
    }
    if(0 != strlen(gUnboundTokenInfo.channelName))
    {
        if(FALSE == fvRinoLinkListActiviteCallCheck())
        {
            fvRinoLinkJoinChannelMsgSend(remoteNum,&gUnboundTokenInfo);
        }
        fvRinoLinkListCallTokenInfoAdd(remoteNum,&gUnboundTokenInfo);
        fvRinoLinkListActiviteCallSet(remoteNum);
    }
    else
    {
        tokenInfo = fvRinoLinkListCallTokenInfoGet(remoteNum);
        if(tokenInfo)
        {
            fvRinoLinkJoinChannelMsgSend(remoteNum,tokenInfo);
        }
    }
    logDebug(fvRinoLinkMainLogName, "[%s] number = [%s]!\n",__FUNCTION__,remoteNum);
    return OK;
}

STATIC void sdk_StatusCallback(const Rinolink_Status_e Rinolink_status,char *data,int datalen)
{
    logDebug(fvRinoLinkMainLogName, "[%s]sdk_StatusCallback = [%d]!\n",__FUNCTION__,Rinolink_status);
    if (RINOLINK_UNBIND == Rinolink_status)
    {
        fvRinoLinkSipRegChangeProcess(MQTT_SIP_REGISTER);
        logDebug(fvRinoLinkMainLogName, "[%s] Device RINOLINK_UNBIND!\n",__FUNCTION__);
    }
    else if (RINOLINK_BINDED == Rinolink_status)
    {
        fvRinoLinkSipRegChangeProcess(MQTT_SIP_REGISTER);
        logDebug(fvRinoLinkMainLogName, "[%s] Device RINOLINK_BINDED OK!\n",__FUNCTION__);
    }
    else if (RINOLINK_DEVICEONLINE == Rinolink_status)
    {
        fvRinoLinkSipRegChangeProcess(MQTT_SIP_REGISTER);
        logDebug(fvRinoLinkMainLogName, "[%s] Device Online!\n",__FUNCTION__);
    }
    else if (RINOLINK_CLOUD_CONNECT == Rinolink_status)
    {
        fvRinoLinkSipRegChangeProcess(MQTT_SIP_REGISTER);
        logDebug(fvRinoLinkMainLogName, "[%s] rino connect!\n",__FUNCTION__);
    }
    else if(RINOLINK_CLOUD_DISCONNECT == Rinolink_status)
    {
        fvRinoLinkSipRegChangeProcess(MQTT_SIP_NO_REGISTER);
        logDebug(fvRinoLinkMainLogName, "[%s] rino disconnect!\n",__FUNCTION__);
    }
}

//定义控制信令接受回调
STATIC void sdk_CmdDataCallback(const char *cmdjData,char *response,int *responselen)
{
    fvRinoLinkTokenGetInfo_t tokenGetInfo = {0};
    int32_t connectId = 0;

    if(0 == strcmp(cmdjData,CMD_TYPE_REG_IFRAME))
    {
#ifdef __FCMS_CAMERA_SUPPORT__
        cameraVideoRequestIFrame(0,0);
#endif
        logInfo(fvRinoLinkMainLogName, "[%s] need I frame!\n",__FUNCTION__);
    }
    else if (0 == strcmp(cmdjData,CMD_TYPE_USER_JOIN_CHANNEL))
    {
#ifdef __FCMS_CAMERA_SUPPORT__
        cameraVideoRequestIFrame(0,0);
#endif
        logDebug(fvRinoLinkMainLogName, "[%s] remote join channel = [%s]!\n",__FUNCTION__,response);
    }
    else if (0 == strcmp(cmdjData,CMD_TYPE_USER_LEAVE_CHANNEL))
    {
        logDebug(fvRinoLinkMainLogName, "[%s] remote leave channel = [%s]!\n",__FUNCTION__,response);
    }
    else if (0 == strcmp(cmdjData,CMD_TYPE_RTC_TOKEN_EXPIRE))
    {
        connectId = atoi(response);
        if(TRUE == fvRinoLinkListActiviteCallCheck())
        {
            uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),fvRinoLinkListActiviteCallChannelGet());
        }
        else
        {
            uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),fvRinoLinkListMonitorChannelGet());
        }
        tokenGetInfo.rejoin = TRUE;
        tokenGetInfo.connectId = connectId;
        tokenGetInfo.type = MQTT_RINO_CHANNEL_REFRESH;
        fvRinoLinkTokenGetProcess(&tokenGetInfo);
        logDebug(fvRinoLinkMainLogName, "[%s] token lose effectiveness = [%s]!\n",__FUNCTION__,response);
    }
    else
    {
        //do nothing
    }
}

STATIC status_t fvRinoLinkLeaveAllChannelProcess()
{
    int32_t listSize = fvRinoLinkCallListSizeGet();
    int32_t pos = 0;
    char *channelName = NULL;

    logDebug(fvRinoLinkMainLogName, "[%s] leave all channel !\n",__FUNCTION__);

    for(pos = 0; pos < listSize; pos++)
    {
        channelName = fvRinoLinkListCallChannelGetByIndex(pos);
        if(channelName)
        {
            fvRinoLinkLeaveChannelMsgSend(channelName);
        }
    }
    channelName = fvRinoLinkListMonitorChannelGet();
    if(fvRinoLinkChannelNameValid(channelName))
    {
        fvRinoLinkLeaveChannelMsgSend(channelName);
    }
    return OK;
}

STATIC int32_t fvRinoLinkCallChangedProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    fvRinoLinkTokenGetInfo_t tokenGetInfo = {0};
    fvRinoLinkTokenStatus_e tokenStatus = *(int32_t *)eventParam;
    int32_t callListSize = 0;
    int32_t monitorListSize = 0;
    if(TRUE != gRinoRunFlag)
    {
        logInfo(fvRinoLinkMainLogName, "[%s] rino sdk not run !\n",__FUNCTION__);
        return OK;
    }

    logDebug(fvRinoLinkMainLogName, "[%s] tokenStatus = [%d]!\n",__FUNCTION__,tokenStatus);
    if(FV_RINO_LINK_TOKEN_GET == tokenStatus)
    {
        monitorListSize = fvRinoLinkMonitorListSizeGet();
        callListSize = fvRinoLinkCallListSizeGet();
        if(0 >= monitorListSize && 0 >= callListSize)
        {
            fvRinoLinkChannelCreate(gUnboundTokenInfo.channelName,sizeof(gUnboundTokenInfo.channelName));
            uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),gUnboundTokenInfo.channelName);
            tokenGetInfo.rejoin = FALSE;
            tokenGetInfo.connectId = 0;
            tokenGetInfo.type = MQTT_RINO_CHANNEL_UNBOUND;
            fvRinoLinkTokenGetProcess(&tokenGetInfo);
        }
        logDebug(fvRinoLinkMainLogName, "[%s] monitorListSize = [%d] callListSize = [%d]!\n",__FUNCTION__,monitorListSize,callListSize);
    }
    else if(FV_RINO_LINK_TOKEN_RESET == tokenStatus)
    {
        fvRinoLinkLeaveAllChannelProcess();
        fvRinoLinkListCallClean();
        fvRinoLinkListMonitorChannelReset();
        fvRinoLinkListMonitorClean();
        memset(&gUnboundTokenInfo,0,sizeof(Agora_RTCToken));
    }
    else
    {
        //do nothing
    }

    return OK;
}

STATIC int32_t fvRinoLinkMonitorChangedProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    Agora_RTCToken * tokenInfo = NULL;
    cfmCallInfo_t *callInfo = NULL;
    int32_t count = 0;
    int32_t callChan = *(int32_t *)eventParam;
    getCallInfo(callChan, &callInfo);

    if(NULL == callInfo)
    {
        return ERROR;
    }
    
    if(CALL_FEATURE_TYPE_MONITOR != callInfo->dialedNumInfo.featureType)
    {
        return OK;
    }
    if(MQTT_SIP_REGISTER != gRegisterStatus || FV_RINO_LINK_SIP_SERVER_TYPE != gSipServerType ||
        FV_RINO_LINK_SIP_DEFAULT_LINE != callInfo->dialedNumInfo.line)
    {
        logInfo(fvRinoLinkMainLogName, "monitor skip mqtt path: register=[%d] line=[%d] server=[%d]\n",
            gRegisterStatus, callInfo->dialedNumInfo.line, gSipServerType);
        return OK;
    }
    logDebug(fvRinoLinkMainLogName, "[%s]number = [%s] status = [%d]\n",__FUNCTION__,callInfo->remoteNumber,callInfo->callState);
    if(CALL_STATE_TALKING == callInfo->callState)
    {
        if(FALSE == fvRinoLinkListActiviteCallCheck())
        {
            for(count = 0;count <= 20; count++)
            {
                tokenInfo = fvRinoLinkListMonitorTokenInfoGet();
                if(tokenInfo)
                {
                    if(0 != strlen(tokenInfo->rtcToken))
                    {
                        if(0 == strncmp(gActiviteChannelName,tokenInfo->channelName,strlen(tokenInfo->channelName)))
                        {
                            logInfo(fvRinoLinkMainLogName, "[%s][%d] channel same,not need update!\n",__FUNCTION__,__LINE__);
                        }
                        else
                        {
                            fvRinoLinkJoinChannelMsgSend(callInfo->remoteNumber,tokenInfo);
                        }
                        return OK;
                    }
                }
                usleep(50*1000);
            }
            cfmCallInfoSetEndReason(callChan,REMOTE_END_488);
            closeCall(callChan);
            logError(fvRinoLinkMainLogName, "[%s][%d] token get error, close call [chan]=[%d] !\n",__FUNCTION__,__LINE__,callChan);
        }
        else
        {
            //do nothing
        }
    }
    else if(CALL_STATE_IDLE == callInfo->callState || CALL_STATE_ENDING == callInfo->callState)
    {
        bool_t isLastMonitor = fvRinoLinkListLastMonitorCheck(callInfo->remoteNumber);
        bool_t hasActiveCall = fvRinoLinkListActiviteCallCheck();

        if(FALSE == hasActiveCall && TRUE == isLastMonitor)
        {
            fvRinoLinkLeaveMonitorChannelIfNeeded(NULL);
            fvRinoLinkListMonitorChannelReset();
        }
        fvRinoLinkMonitorChannelUnbound(callInfo->remoteNumber);
    }
    else
    {
        //do nothing
    }
    return OK;
}

STATIC status_t fvRinoLinkMsgSend(fvRinoLinkMsgInfo_t *msg)
{
    int32_t ret = ERROR;
    
    if (gEgsMsgQ)
    {
        ret = msgQSend(gEgsMsgQ, (char *)msg, sizeof(fvRinoLinkMsgInfo_t), NO_WAIT, MSG_PRI_NORMAL);
        if (ret != OK)
        {
            logError(fvRinoLinkMainLogName, "[%s]fvRinoLink msg send error \n",__FUNCTION__);
        }
    }
    return ret;
}

STATIC void fvRinoLinkTaskCenter()
{
    fvRinoLinkMsgInfo_t msg;

    while (TRUE)
    {
        memset(&msg, 0, sizeof(fvRinoLinkMsgInfo_t));
        msgQReceive(gEgsMsgQ, (char *)&msg, sizeof(fvRinoLinkMsgInfo_t), WAIT_FOREVER);
        logDebug(fvRinoLinkMainLogName, "receive msg type=[%s]\n", fvRinoLinkEventToString(msg.event));

        if(FV_RINO_LINK_EVENT_JOIN_CHANNEL == msg.event)
        {
            if(msg.u.joinInfo)
            {
                fvRinoLinkJoinChannelProcess(msg.u.joinInfo);
                uFree(msg.u.joinInfo);
                msg.u.joinInfo = NULL;
            }
        }
        else if(FV_RINO_LINK_EVENT_LEAVE_CHANNEL == msg.event)
        {
            if(msg.u.leaveInfo)
            {
                fvRinoLinkLeaveChannelProcess(msg.u.leaveInfo);
                uFree(msg.u.leaveInfo);
                msg.u.leaveInfo = NULL;
            }
        }
        else
        {
            logWarn(fvRinoLinkMainLogName, "[%s] event error",__FUNCTION__);
        }
    }
    return;
}

STATIC status_t fvRinoLinkCallInfoChangedCb(int32_t chan, cfmCallInfo_t *callInfo)
{
    Agora_RTCToken * tokenInfo = NULL;
    int32_t count = 0;
    int32_t enbalePreview = -1;
    int32_t previewMode = -1;
    char itemName[NAME_LEN_MAX] = {0};
    char value[8] = {0};
    char *channelName = NULL;
    if (NULL == callInfo)
    {
        return ERROR;
    }

    if(MQTT_SIP_REGISTER == gRegisterStatus && FV_RINO_LINK_SIP_SERVER_TYPE == gSipServerType && 
        FV_RINO_LINK_SIP_DEFAULT_LINE == callInfo->dialedNumInfo.line)
    {
        logDebug(fvRinoLinkMainLogName, "[%s]number = [%s] status = [%d] preStatus = [%d]\n",__FUNCTION__,callInfo->remoteNumber,callInfo->callState,callInfo->preCallState);
        if(FV_RINO_LINK_INDOORS == gDeviceType)
        {
            if(CALL_STATE_INCOMING == callInfo->callState)
            {
                memset(&gUnboundTokenInfo,0,sizeof(Agora_RTCToken));
                snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_ENBALE_PREVIEW);
                configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName,value,sizeof(value));
                enbalePreview = atoi(value);
                snprintf(itemName, sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_PREVIEW_MODE);
                configItemValueGetWithLen(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName,value,sizeof(value));
                previewMode = atoi(value);
                if(1 != enbalePreview || 0 != previewMode)
                {
                    logInfo(fvRinoLinkMainLogName, "[%s] params error enbalePreview = [%d] previewMode = [%d] !\n",__FUNCTION__,enbalePreview,previewMode);
                    return OK;
                }
                if(TRUE == fvRinoLinkListActiviteCallCheck())
                {
                    logInfo(fvRinoLinkMainLogName, "[%s][%d] have activite call!!!!!\n",__FUNCTION__,__LINE__);
                    return OK;
                }
                for(count = 0; count <= 20;count++)
                {
                    tokenInfo = fvRinoLinkListCallTokenInfoGet(callInfo->remoteNumber);
                    if(tokenInfo)
                    {
                        fvRinoLinkJoinChannelMsgSend(callInfo->remoteNumber,tokenInfo);
                        return OK;
                    }
                    usleep(50*1000);
                }
                logError(fvRinoLinkMainLogName, "[%s][%d]tokenInfo get error!!!!!\n",__FUNCTION__,__LINE__);
                return OK;
            }
        }
        else
        {
            //do nothing
        }
        if(CALL_STATE_TALKING == callInfo->callState)
        {
            if(CALL_STATE_RING == callInfo->preCallState || CALL_STATE_ALERTING == callInfo->preCallState 
                || CALL_STATE_INCOMING == callInfo->preCallState || CALL_STATE_TRYING == callInfo->preCallState)
            {
                if(0 != strlen(gUnboundTokenInfo.channelName))
                {
                    if(CALL_STATE_INCOMING == callInfo->preCallState)
                    {
                        logInfo(fvRinoLinkMainLogName, "[%s][%d]incoming call high priority!\n",__FUNCTION__,__LINE__);
                        memset(&gUnboundTokenInfo,0,sizeof(Agora_RTCToken));
                        for(count = 0; count <= 10;count++)
                        {
                            tokenInfo = fvRinoLinkListCallTokenInfoGet(callInfo->remoteNumber);
                            if(tokenInfo)
                            {
                                fvRinoLinkChannelChangeSendToApp(tokenInfo);
                                fvRinoLinkJoinChannelMsgSend(callInfo->remoteNumber,tokenInfo);
                                return OK;
                            }
                            usleep(30*1000);
                        }
                        cfmCallInfoSetEndReason(chan,REMOTE_END_488);
                        closeCall(chan);
                        logError(fvRinoLinkMainLogName, "[%s][%d] token get error, close call [chan]=[%d] !\n",__FUNCTION__,__LINE__,chan);
                        return ERROR;
                    }
                    if(TRUE == fvRinoLinkListActiviteCallCheck())
                    {
                        fvRinoLinkListCallTokenInfoAdd(callInfo->remoteNumber,&gUnboundTokenInfo);
                        fvRinoLinkListActiviteCallSet(callInfo->remoteNumber);
                        memset(&gUnboundTokenInfo,0,sizeof(Agora_RTCToken));
                        return OK;
                    }
                    if(0 < fvRinoLinkMonitorListSizeGet())
                    {
                        logInfo(fvRinoLinkMainLogName, "[%s][%d] have monitor do nothing!\n",__FUNCTION__,__LINE__);
                        fvRinoLinkListActiviteCallSet(callInfo->remoteNumber);
                    }
                    else
                    {
                        fvRinoLinkJoinChannelMsgSend(callInfo->remoteNumber,&gUnboundTokenInfo);
                        fvRinoLinkListCallTokenInfoAdd(callInfo->remoteNumber,&gUnboundTokenInfo);
                    }
                    memset(&gUnboundTokenInfo,0,sizeof(Agora_RTCToken));
                }
                else
                {
                    for(count = 0; count <= 10;count++)
                    {
                        tokenInfo = fvRinoLinkListCallTokenInfoGet(callInfo->remoteNumber);
                        if(tokenInfo)
                        {
                            if(TRUE == fvRinoLinkListActiviteCallCheck())
                            {
                                channelName = fvRinoLinkListActiviteCallChannelGet();
                                if(channelName)
                                {
                                    if(0 != strcmp(tokenInfo->channelName,channelName))
                                    {
                                        fvRinoLinkChannelChangeSendToApp(tokenInfo);
                                        fvRinoLinkLeaveChannelMsgSend(fvRinoLinkListActiviteCallChannelGet());
                                        fvRinoLinkJoinChannelMsgSend(callInfo->remoteNumber,tokenInfo);
                                    }
                                    else
                                    {
                                        logInfo(fvRinoLinkMainLogName, "[%s][%d] channel same,not need update!\n",__FUNCTION__,__LINE__);
                                    }
                                }
                                else
                                {
                                    logError(fvRinoLinkMainLogName, "[%s][%d] activite call channel get error!!!\n",__FUNCTION__,__LINE__);
                                }
                            }
                            else
                            {
                                if(0 < fvRinoLinkMonitorListSizeGet())
                                {
                                    fvRinoLinkLeaveMonitorChannelIfNeeded(tokenInfo->channelName);
                                }
                                fvRinoLinkChannelChangeSendToApp(tokenInfo);
                                fvRinoLinkJoinChannelMsgSend(callInfo->remoteNumber,tokenInfo);
                            }
                            return OK;
                        }
                        usleep(30*1000);
                    }
                    cfmCallInfoSetEndReason(chan,REMOTE_END_488);
                    closeCall(chan);
                    logError(fvRinoLinkMainLogName, "[%s][%d] token get error, close call [chan]=[%d] !\n",__FUNCTION__,__LINE__,chan);
                }
            }
            else if(CALL_STATE_HOLDING == callInfo->preCallState)
            {
                if(FALSE == fvRinoLinkListActiviteCallCheck())
                {
                    fvRinoLinkLeaveMonitorChannelIfNeeded(NULL);
                }

                channelName = fvRinoLinkListActiviteCallChannelGet();
                if(channelName && fvRinoLinkListCallChannelGet(callInfo->remoteNumber) && 0 == strcmp(fvRinoLinkListCallChannelGet(callInfo->remoteNumber),channelName))
                {
                    logInfo(fvRinoLinkMainLogName, "[%s][%d] channel same,not need update!\n",__FUNCTION__,__LINE__);
                }
                else
                {
                    tokenInfo = fvRinoLinkListCallTokenInfoGet(callInfo->remoteNumber);
                    if(tokenInfo)
                    {
                        fvRinoLinkChannelChangeSendToApp(tokenInfo);
                        fvRinoLinkLeaveChannelMsgSend(channelName);
                        fvRinoLinkJoinChannelMsgSend(callInfo->remoteNumber,tokenInfo);
                    }
                    else
                    {
                        cfmCallInfoSetEndReason(chan,REMOTE_END_488);
                        closeCall(chan);
                        logError(fvRinoLinkMainLogName, "[%s][%d] tokenInfo is NULL!\n",__FUNCTION__,__LINE__);
                    }
                }
            }
            else
            {
                //do nothing
            }
        }
        else if(CALL_STATE_ENDING == callInfo->callState)
        {
            if(CALL_STATE_TALKING == callInfo->preCallState)
            {
                if(0 >= fvRinoLinkMonitorListSizeGet())
                {
                    fvRinoLinkLeaveChannelMsgSend(fvRinoLinkListCallChannelGet(callInfo->remoteNumber));
                }
                fvRinoLinkCallChannelUnbound(callInfo->remoteNumber);
            }
            else if(CALL_STATE_RING == callInfo->preCallState || CALL_STATE_ALERTING == callInfo->preCallState 
                || CALL_STATE_INCOMING == callInfo->preCallState || CALL_STATE_TRYING == callInfo->preCallState 
                || CALL_STATE_HOLDING == callInfo->preCallState)
            {
                fvRinoLinkCallChannelUnbound(callInfo->remoteNumber);
            }
        }
        else if(CALL_STATE_IDLE == callInfo->callState)
        {
            if(CALL_STATE_TALKING == callInfo->preCallState)
            {
                if(0 >= fvRinoLinkMonitorListSizeGet())
                {
                    fvRinoLinkLeaveChannelMsgSend(fvRinoLinkListCallChannelGet(callInfo->remoteNumber));
                }
                fvRinoLinkCallChannelUnbound(callInfo->remoteNumber);
            }
            else if(CALL_STATE_RING == callInfo->preCallState || CALL_STATE_ALERTING == callInfo->preCallState 
                || CALL_STATE_INCOMING == callInfo->preCallState || CALL_STATE_TRYING == callInfo->preCallState)
            {
                fvRinoLinkCallChannelUnbound(callInfo->remoteNumber);
            }
        }
        else
        {
            //do nothing
        }
    }
    else
    {
        logInfo(fvRinoLinkMainLogName, "[%s]sip register status = [%d] line = [%d] sip server type = [%d]\n",
                                __FUNCTION__,gRegisterStatus,callInfo->dialedNumInfo.line,gSipServerType);
    }
    

    if(CALL_STATE_IDLE == callInfo->callState)
    {
        releaseCall(chan, FV_RINO_LINK_REGISTER_CFM_NAME);
    }
    return OK;
}

STATIC status_t fvRinoLinkCurrentCallChangedCb(int32_t chan)
{
    cfmCallInfo_t *curCallInfo = NULL;
    Agora_RTCToken * tokenInfo = NULL;

    if(MQTT_SIP_REGISTER != gRegisterStatus || FV_RINO_LINK_SIP_SERVER_TYPE != gSipServerType || FV_RINO_LINK_INDOORS != gDeviceType)
    {
        logInfo(fvRinoLinkMainLogName, "[%s]sip register status = [%d] sip server type = [%d] gDeviceType = [%d]\n",
                                __FUNCTION__,gRegisterStatus,gSipServerType,gDeviceType);
        return OK;
    }

    if(0 > chan)
    {
        logError(fvRinoLinkMainLogName, "[%s][%d]chan = [%d]\n",__FUNCTION__,__LINE__,chan);
        return ERROR;
    }

    if(TRUE == fvRinoLinkListActiviteCallCheck())
    {
        logInfo(fvRinoLinkMainLogName, "[%s][%d] have activite call!!!!!\n",__FUNCTION__,__LINE__);
        return OK;
    }

    getCallInfo(chan, &curCallInfo);
    if(NULL == curCallInfo)
    {
        logError(fvRinoLinkMainLogName, "[%s][%d]curCallInfo is NULL!\n",__FUNCTION__,__LINE__);
        return ERROR;
    }

    if(1 != curCallInfo->dialedNumInfo.line)
    {
        logInfo(fvRinoLinkMainLogName, "[%s] line = [%d]\n",__FUNCTION__,curCallInfo->dialedNumInfo.line);
        return OK;
    }

    if(NULL != curCallInfo && CALL_STATE_RING == curCallInfo->callState)
    {
        tokenInfo = fvRinoLinkListCallTokenInfoGet(curCallInfo->remoteNumber);
        if(tokenInfo)
        {
            logInfo(fvRinoLinkMainLogName, "[%s][%d] preview set num = [%s]!\n",__FUNCTION__,__LINE__,curCallInfo->remoteNumber);
            fvRinoLinkJoinChannelMsgSend(curCallInfo->remoteNumber,tokenInfo);
        }
        else
        {
            cfmCallInfoSetEndReason(chan,REMOTE_END_488);
            closeCall(chan);
            logError(fvRinoLinkMainLogName, "[%s][%d] tokenInfo is NULL!\n",__FUNCTION__,__LINE__);
        }
    }
    logDebug(fvRinoLinkMainLogName, "[%s]chan = [%d] status = [%d] number = [%s]\n",__FUNCTION__,chan,curCallInfo->callState,curCallInfo->remoteNumber);
    return OK;
}

/**
    * @brief fvRinoLink向cfm注册回调接口
    * @param 无
    * @return OK/ERROR
    */
STATIC status_t fvRInoLinkCallRegisterToCfm()
{
    cfmUiCbRegistry_t imRegistry;

    memset(&imRegistry, 0, sizeof(imRegistry));
    strcpy(imRegistry.moduleName, FV_RINO_LINK_REGISTER_CFM_NAME);
    imRegistry.onCallInfoChanged = fvRinoLinkCallInfoChangedCb;
    imRegistry.onCurrentCallChanged = fvRinoLinkCurrentCallChangedCb;
    return cfmUiCbRegister(&imRegistry);
}

status_t fvRinoLinkStart(mqttRinolink_SnParam_t  *pstSNParamInfo,char *rinoMqrrUrl)
{
    Rinolink_SnParam_t pstSNParam = {0};
    Rinolink_SdkEnvVar_t pstSdkEnvVar = {0};
    int32_t ret = OPRT_FAIL;
    char mac[MAC_LEN_MAX];
    char deviceTypeStr[8] = {0};
    char cmdStr[SN_SECRET_LEN] = {0};

    if(TRUE == gRinoRunFlag)
    {
        logInfo(fvRinoLinkMainLogName, "[%s] running!\n",__FUNCTION__);
        return OK;
    }

    if(!pstSNParamInfo || 0 == strlen(rinoMqrrUrl))
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ERROR;
    }

    if (0 != access(FV_RINO_INFO_PATH_USER, F_OK))
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "mkdir -p %s", FV_RINO_INFO_PATH_USER);
        osaSystem(cmdStr);
    }
    else
    {
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "rm -rf %s", FV_RINO_P2P_INFO_PATH_USER);
        osaSystem(cmdStr);
    }
    logDebug(fvRinoLinkMainLogName, "[%s] rinoMqrrUrl = [%s]!\n",__FUNCTION__,rinoMqrrUrl);

    uStrSafeCopy(pstSNParam.pid,sizeof(pstSNParam.pid),pstSNParamInfo->pid);
    uStrSafeCopy(pstSNParam.uuid,sizeof(pstSNParam.uuid),pstSNParamInfo->uuid);
    uStrSafeCopy(pstSNParam.secret,sizeof(pstSNParam.secret),pstSNParamInfo->secret);
    pstSdkEnvVar.devType = 1; /**< 设备类型0表示ipc， 1表示bpi, 2表示nvr, 3表示基站 参考 IvyDevType_e 类型定义 */
    pstSdkEnvVar.maxChannels = 1; /**< 最大支持的通道数 */
    pstSdkEnvVar.streanChanels = 1;/**< 通道下支持的码流数量 1:单码流，2:双码流 */
    pstSdkEnvVar.maxdataspace = 256*3*1024;/*最小不低于512*1024*/  
    pstSdkEnvVar.maxframesize = 256*1024;/*最大单帧大小*/   
    pstSdkEnvVar.deviceparamterbuff="{\"properties\":{\"basic_device_volume\":44},\"sw_version\":\"1.0.1\"}"; 
    // uStrSafeCopy(pstSdkEnvVar.country,sizeof(pstSdkEnvVar.country), "86");
    uStrSafeCopy(pstSdkEnvVar.mqttserverurl,sizeof(pstSdkEnvVar.mqttserverurl), rinoMqrrUrl); 
    uStrSafeCopy(pstSdkEnvVar.configfilePath,sizeof(pstSdkEnvVar.configfilePath), FV_RINO_INFO_PATH_USER);/**< SDK内部配置文件存放路径，要求可读写，掉电不丢失 */
    pstSdkEnvVar.min_bwe_bitrate = 1130;
    pstSdkEnvVar.max_bwe_bitrate = 2260;
    pstSdkEnvVar.start_bwe_bitrate = 1600;

    memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
    uStrSafeCopy(pstSNParam.mac,sizeof(pstSNParam.mac),mac);

    ret = Rinolink_Initialize(&pstSNParam,&pstSdkEnvVar);
    if(OPRT_FAIL == ret)
    {
        logError(fvRinoLinkMainLogName, "[%s] rino sdk init error!\n",__FUNCTION__);
        return ERROR;
    }
    configItemValueGetWithLen(FDDP_CONFIG_MODULE, NULL, FDDP_DEVICE_TYPE,deviceTypeStr,sizeof(deviceTypeStr));
    gDeviceType = atoi(deviceTypeStr);
    fvRinoLinkCallListInit();
    fvRInoLinkCallRegisterToCfm();
    uEventCare(CFM_EVENT_SPECIAL_FEATURE_CALL_CHANGED, (EVENTPROCESS)fvRinoLinkMonitorChangedProcess, NULL);
    gEgsMsgQ = msgQCreate(FV_RINO_LINK_MSG_NUM_MAX, sizeof(fvRinoLinkMsgInfo_t), MSG_Q_FIFO);
    taskSpawn(FV_RINO_LINK_TASK_NAME, FV_RINO_LINK_TASK_PRIORITY, 0, FV_RINO_LINK_TASK_STACK_SIZE, (FUNCPTR)fvRinoLinkTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    Rinolink_SetLogLevel(RINOLINK_LOG_ERROR);

    gRinoRunFlag = TRUE;
    logDebug(fvRinoLinkMainLogName, "[%s] start ok! device type = [%d] sip server type = [%d]\n",__FUNCTION__,gDeviceType,gSipServerType);
    return OK;
}


STATIC status_t fvRinoLinkSipServerTypeChangeCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    char tempBuf[NAME_LEN_MAX] = {0};
    configChangeEvent_t *newEventParam = (configChangeEvent_t*)eventParam;

    if(NULL == newEventParam)
    {
        logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
        return ERROR;
    }

    if((0 == strcmp(newEventParam->moduleName, SIP_CONF_TABLE_HEAD)) && (0 == strcmp(newEventParam->subModuleName,SIP_LINE_TABLE_HEAD)))
    {
        snprintf(tempBuf,sizeof(tempBuf), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);//0正常rtp传输 43共享一路外挂filter
        gSipServerType = configItemValueGetInteger(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, tempBuf);
        logDebug(fvRinoLinkMainLogName, "[%s]sip server type = [%d]\n",__FUNCTION__,gSipServerType);
    }

    if((0 == strcmp(newEventParam->moduleName, LOG_CONF_TABLE_HEAD)))
    {
        RINO_LOG_LEVEL logLevele = RINOLINK_LOG_ERROR;
        memset(tempBuf,0,sizeof(tempBuf));
        configItemValueGetWithLen(LOG_CONF_TABLE_HEAD, NULL, LOG_CONF_LEVEL, tempBuf, sizeof(tempBuf));
        if(0 == strncmp(tempBuf,"DEBUG",strlen("DEBUG")))
        {
            logLevele = RINOLINK_LOG_DEBUG;
        }
        else
        {
            logLevele = RINOLINK_LOG_ERROR;
        }
        Rinolink_SetLogLevel(logLevele);
        logDebug(fvRinoLinkMainLogName, "[%s]rino log level [%d]\n",__FUNCTION__,logLevele);
    }
    return OK;
}


status_t fvRinoLinkMoudleUninit()
{
    if(TRUE == gRinoRunFlag)
    {
        Rinolink_DeInitialize();
        gRinoRunFlag = FALSE;
    }
    fvRinoLinkCallListUninit();
    uEventClear(CONFIG_EVENT_NAME, (EVENTPROCESS)fvRinoLinkSipServerTypeChangeCb, NULL);
    uEventClear(CFM_EVENT_PHONE_CALL_EXIST_CHANGED, (EVENTPROCESS)fvRinoLinkCallChangedProcess, NULL);
    return OK;
}

status_t fvRinoLinkMoudleInit()
{
    char itemName[NAME_LEN_MAX] = {0};
    gRegisterStatus = MQTT_SIP_NO_REGISTER;
    snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_SERVER_TYPE);//0正常rtp传输 43共享一路外挂filter
    gSipServerType = configItemValueGetInteger(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName);
    Rinolink_RegisterStatusCallback(sdk_StatusCallback);
    Rinolink_RegisterCmdCallback(sdk_CmdDataCallback);

    regFvRinoLinkStartCb(fvRinoLinkStart);
    regFvRinoLinkAidGetCb(fvRinoLinkAidGet);
    regFvRinoLinkTokenSetCb(fvRinoLinkTokenSet);
    regFvRinoLinkUidSetCb(fvRinoLinkUidSet);
    regFvRinoLinkSipRegGetCb(fvRinoLinkSipRegGet);
    regFvRinoLinkRecvSipPreviewCb(fvRinoLinkRecvSipPreview);
    regFvRinoLinkCallChannelHaveCheckCb(fvRinoLinkCallChannelHaveCheck);
    regFvRinoLinkChannelBoundCb(fvRinoLinkChannelBound);
    regFvRinoLinkChannelUseUnboundCb(fvRinoLinkChannelUseUnbound);
    regFvRinoLinkChannelNameGetCb(fvRinoLinkChannelNameGet);
    regFvRinoLinkCallIdExistCheckCb(fvRinoLinkCallIdCheckExist);

    uEventCare(CONFIG_EVENT_NAME, (EVENTPROCESS)fvRinoLinkSipServerTypeChangeCb, NULL);
    uEventCare(CFM_EVENT_PHONE_CALL_EXIST_CHANGED, (EVENTPROCESS)fvRinoLinkCallChangedProcess, NULL);
    return OK;
}
