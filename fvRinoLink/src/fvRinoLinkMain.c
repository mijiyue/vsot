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

#define FV_RINO_LINK_TOKEN_GET_TIMEOUT 3
#define FV_RINO_INFO_PATH          "/userdata/etc/rino_dir"

STATIC char *fvRinoLinkMainLogName = "fvRinoLink.main";

STATIC bool_t gRinoRunFlag = FALSE;
STATIC Agora_RTCToken gLocalAgoraTokenData = {0};
STATIC Agora_RTCToken gRomoteAgoraTokenData = {0};
STATIC mqttSipRegisterType_e gRegisterStatus = MQTT_SIP_NO_REGISTER;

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
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_CFG_CUSTOM_MEDIA_PROC_TYPE);//0正常rtp传输 1外挂filter 2共享一路外挂filter
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "2");
    }
    else
    {
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_STRICT_PROXY);
        configItemValueSet(SIP_CONF_TABLE_HEAD, SIP_LINE_TABLE_HEAD, itemName, "0");
        snprintf(itemName,sizeof(itemName), "%s%d %s", SIP_LINE_PREFIX, 1, SIP_CFG_CUSTOM_MEDIA_PROC_TYPE);//0正常rtp传输 1外挂filter 2共享一路外挂filter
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

	gRegisterStatus = type;
	if(MQTT_SIP_REGISTER == type)
	{
		if(MQTT_SIP_REGISTER == fvMqttStatus)
		{
			setState = REGISTER_SUCESS;
			setReason = REGISTER_SUCESS;
		}
		else
		{
			setState = REGISTER_FAILED;
			setReason = REGISTER_403;
		}
	}
	else
	{
		setState = REGISTER_FAILED;
		setReason = REGISTER_403;
	}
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
    return OK;
}

char *fvRinoLinkLocalChannelNameGet()
{
	return gLocalAgoraTokenData.channelName;
}

char *fvRinoLinkRomoteChannelNameGet()
{
	return gRomoteAgoraTokenData.channelName;
}

int32_t fvRinoLinkAidGet()
{
	return gRomoteAgoraTokenData.uid;
}

status_t fvRinoLinkUidSet(int32_t uid)
{
	if(0 == uid)
	{
		logWarn(fvRinoLinkMainLogName, "[%s] uid = 0!\n",__FUNCTION__);
	}
	gLocalAgoraTokenData.uid = uid;
	gRomoteAgoraTokenData.uid = uid;
	return OK;
}

status_t fvRinoLinkTokenSet(char *channelName, char *token,mqttChannelNameType_e type, int timeout)
{
	Agora_TokenData agora_token = {0};
	int32_t ret = OPRT_FAIL;

	if(NULL == channelName || NULL == token)
	{
		logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
		return ERROR;
	}

	logDebug(fvRinoLinkMainLogName, "[%s] channel name = [%s] type = [%d]!\n",__FUNCTION__,channelName,type);

	if(MQTT_CHANNEL_NAME_REMOTE == type)
	{
		agora_token.rtcTokenCount = 1;
		uStrSafeCopy(gRomoteAgoraTokenData.channelName,sizeof(gRomoteAgoraTokenData.channelName),channelName);
		uStrSafeCopy(gRomoteAgoraTokenData.rtcToken,sizeof(gRomoteAgoraTokenData.rtcToken),token);
		gRomoteAgoraTokenData.expireSecond = timeout;
		memcpy(&agora_token.rtcTokens[0],&gRomoteAgoraTokenData,sizeof(Agora_RTCToken));
		ret = Rinolink_Join_Agora_Channel(&agora_token);
		if(OPRT_FAIL == ret)
		{
			logError(fvRinoLinkMainLogName, "[%s] Rinolink_Join_Agora_Channel error !\n",__FUNCTION__);
		}
	}
	else
	{
		//do nothing
	}
	uStrSafeCopy(gLocalAgoraTokenData.channelName,sizeof(gLocalAgoraTokenData.channelName),channelName);
	uStrSafeCopy(gLocalAgoraTokenData.rtcToken,sizeof(gLocalAgoraTokenData.rtcToken),token);
	gLocalAgoraTokenData.expireSecond = timeout;
	return OK;
}

status_t fvRinoLinkTokenGetProcess(char *channelName, bool_t rejoin,int32_t connectId, mqttChannelNameType_e type)
{
	mqttTokenGetInfo_t tokenGetInfo = {0};

	if(NULL == channelName)
	{
		if(MQTT_CHANNEL_NAME_LOCAL == type)
		{
			uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),gLocalAgoraTokenData.channelName);
		}
		else if(MQTT_CHANNEL_NAME_REMOTE == type)
		{
			uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),gRomoteAgoraTokenData.channelName);
		}
		else
		{
			//do nothing
		}
	}
	else
	{
		uStrSafeCopy(tokenGetInfo.channelName,sizeof(tokenGetInfo.channelName),channelName);
	}
	logDebug(fvRinoLinkMainLogName, "[%s] channel name = [%s]!\n",__FUNCTION__,tokenGetInfo.channelName);
	tokenGetInfo.rejoin = rejoin;
	tokenGetInfo.connectId = connectId;
	tokenGetInfo.aid = gRomoteAgoraTokenData.uid;
	tokenGetInfo.type = type;
	mqttClientTokenGetSend(&tokenGetInfo);
	return OK;
}

status_t fvRinoLinkChannelNameNegotiationProcess(char *local, char *remote)
{
	Agora_TokenData agora_token = {0};
	int32_t ret = OPRT_FAIL;

	if(NULL == local || NULL == remote)
	{
		logError(fvRinoLinkMainLogName, "[%s] params error!\n",__FUNCTION__);
		return OK;
	}
	logDebug(fvRinoLinkMainLogName, "[%s]recv local = [%s] remote = [%s] now local = [%s] remote = [%s]!\n",
									__FUNCTION__,local,remote,gLocalAgoraTokenData.channelName,gRomoteAgoraTokenData.channelName);
	if(0 != strlen(local) && 0 == strlen(remote))
	{
		if(0 == strlen(gLocalAgoraTokenData.channelName) && 0 == strlen(gRomoteAgoraTokenData.channelName))
		{
			fvRinoLinkTokenGetProcess(local,FALSE,0,MQTT_CHANNEL_NAME_REMOTE);
			uStrSafeCopy(gLocalAgoraTokenData.channelName,sizeof(gLocalAgoraTokenData.channelName),local);
			uStrSafeCopy(gRomoteAgoraTokenData.channelName,sizeof(gRomoteAgoraTokenData.channelName),local);
		}
		else if(0 != strlen(gLocalAgoraTokenData.channelName) && 0 == strlen(gRomoteAgoraTokenData.channelName))
		{
			agora_token.rtcTokenCount = 1;
			memcpy(&agora_token.rtcTokens[0],&gLocalAgoraTokenData,sizeof(Agora_RTCToken));
			ret = Rinolink_Join_Agora_Channel(&agora_token);
			if(OPRT_FAIL == ret)
			{
				logError(fvRinoLinkMainLogName, "[%s] Rinolink_Join_Agora_Channel error !\n",__FUNCTION__);
			}
			uStrSafeCopy(gRomoteAgoraTokenData.channelName,sizeof(gRomoteAgoraTokenData.channelName),gLocalAgoraTokenData.channelName);
			uStrSafeCopy(gRomoteAgoraTokenData.rtcToken,sizeof(gRomoteAgoraTokenData.rtcToken),gLocalAgoraTokenData.rtcToken);
			gRomoteAgoraTokenData.expireSecond = gLocalAgoraTokenData.expireSecond;
		}
		else
		{
			//do nothing
		}
	}
	else if(0 != strlen(local) && 0 != strlen(remote) && 0 == strcmp(local,remote))
	{
		if(0 != strlen(gLocalAgoraTokenData.channelName) && 0 == strlen(gRomoteAgoraTokenData.channelName))
		{
			if(0 == strcmp(remote,gLocalAgoraTokenData.channelName))
			{
				agora_token.rtcTokenCount = 1;
				memcpy(&agora_token.rtcTokens[0],&gLocalAgoraTokenData,sizeof(Agora_RTCToken));
				ret = Rinolink_Join_Agora_Channel(&agora_token);
				if(OPRT_FAIL == ret)
				{
					logError(fvRinoLinkMainLogName, "[%s] Rinolink_Join_Agora_Channel error !\n",__FUNCTION__);
				}
				uStrSafeCopy(gRomoteAgoraTokenData.channelName,sizeof(gRomoteAgoraTokenData.channelName),remote);
			}
			else
			{
				fvRinoLinkTokenGetProcess(remote,FALSE,0,MQTT_CHANNEL_NAME_REMOTE);
				uStrSafeCopy(gLocalAgoraTokenData.channelName,sizeof(gLocalAgoraTokenData.channelName),remote);
				uStrSafeCopy(gRomoteAgoraTokenData.channelName,sizeof(gRomoteAgoraTokenData.channelName),remote);
			}
			
		}
		else
		{
			//do nothing
		}
	}
	else if(0 == strlen(local) && 0 == strlen(remote))
	{
		if(0 == strlen(gRomoteAgoraTokenData.channelName))
		{
			fvRinoLinkTokenGetProcess(NULL,FALSE,0,MQTT_CHANNEL_NAME_REMOTE);
			uStrSafeCopy(gRomoteAgoraTokenData.channelName,sizeof(gRomoteAgoraTokenData.channelName),"remoteChannelName");
		}
		else
		{
			//do nothing
		}
	}
	else
	{

	}
	logDebug(fvRinoLinkMainLogName, "[%s]result local = [%s] remote = [%s]!\n",
									__FUNCTION__,gLocalAgoraTokenData.channelName,gRomoteAgoraTokenData.channelName);
	return OK;
}

status_t fvRinoLinkTokenRefresh(int conn_id, char* token)
{
	int32_t ret = OPRT_FAIL;

	logDebug(fvRinoLinkMainLogName, "[%s] channel name = [%s]!\n",__FUNCTION__,gRomoteAgoraTokenData.channelName);
	ret = Rinolink_Refresh_Agora_Token(conn_id,token);
	if(OPRT_FAIL == ret)
	{
		logError(fvRinoLinkMainLogName, "[%s] error!\n",__FUNCTION__);
	}
	return ret;
}

status_t fvRinoLinkLeaveChannel()
{
	int32_t ret = OPRT_FAIL;

	logDebug(fvRinoLinkMainLogName, "[%s] channel name = [%s]!\n",__FUNCTION__,gRomoteAgoraTokenData.channelName);
	ret = Rinolink_Leave_Agora_Channel(gRomoteAgoraTokenData.channelName);
	if(OPRT_FAIL == ret)
	{
		logError(fvRinoLinkMainLogName, "[%s] error!\n",__FUNCTION__);
	}
	memset(gRomoteAgoraTokenData.channelName, 0, sizeof(gRomoteAgoraTokenData.channelName));
	memset(gRomoteAgoraTokenData.rtcToken, 0, sizeof(gRomoteAgoraTokenData.rtcToken));

	memset(gLocalAgoraTokenData.channelName, 0, sizeof(gLocalAgoraTokenData.channelName));
	memset(gLocalAgoraTokenData.rtcToken, 0, sizeof(gLocalAgoraTokenData.rtcToken));
	return ret;
}

STATIC void sdk_StatusCallback(const Rinolink_Status_e Rinolink_status,char *data,int datalen)
{
	printf("===========sdk_StatusCallback:%d===========\n",Rinolink_status);
	if (RINOLINK_UNBIND == Rinolink_status)
	{
		fvRinoLinkSipRegChangeProcess(MQTT_SIP_REGISTER);
		printf("===========Device RINOLINK_UNBIND===========\n");
	}
	else if (RINOLINK_BINDED == Rinolink_status)
	{
		fvRinoLinkSipRegChangeProcess(MQTT_SIP_REGISTER);
		printf("===========Device RINOLINK_BINDED OK===========\n");
	}
	else if (RINOLINK_DEVICEONLINE == Rinolink_status)
	{
		fvRinoLinkSipRegChangeProcess(MQTT_SIP_REGISTER);
		printf("===========Device Online===========\n");
	}
	else if (RINOLINK_RESET == Rinolink_status)
	{
		fvRinoLinkSipRegChangeProcess(MQTT_SIP_REGISTER);
		printf("===========Device Reset ===========\n");
	}
	else if (RINOLINK_OTA == Rinolink_status)
	{
		fvRinoLinkSipRegChangeProcess(MQTT_SIP_REGISTER);
		printf("===========ota upgrade===========\n");
	}
	else if(RINOLINK_CLOUD_DISCONNECT == Rinolink_status)
	{
		fvRinoLinkSipRegChangeProcess(MQTT_SIP_NO_REGISTER);
		printf("===========rino disconnect===========\n");
	}
}

//定义控制信令接受回调
STATIC void sdk_CmdDataCallback(const char *cmdjData,char *response,int *responselen)
{
	int32_t connectId = 0;
	printf("sdk_CmdDataCallback:%s\n",cmdjData);
	if (strcmp(cmdjData,CMD_TYPE_REG_IFRAME) == 0)
	{
		printf("==================req_key_frame=====================\n");
	}
	else if (strcmp(cmdjData,CMD_TYPE_BITRATE) == 0)
	{
		printf("=================bitrate_changed======================\n");
	}
	else if (strcmp(cmdjData,CMD_TYPE_USER_JOIN_CHANNEL) == 0)
	{
		printf("==================用户加入通道=====================%s\n", response);
	}
	else if (strcmp(cmdjData,CMD_TYPE_USER_LEAVE_CHANNEL) == 0)
	{
		printf("==================用户离开通道=====================%s\n", response);
	}
	else if (strcmp(cmdjData,CMD_TYPE_RTC_TOKEN_EXPIRE) == 0)
	{
		connectId = atoi(response);
		fvRinoLinkTokenGetProcess(NULL,TRUE,connectId,MQTT_CHANNEL_NAME_REMOTE);
		printf("==================token失效, conn_id=%s\n", response);
	}
	else
	{
		//do nothing
	}
}

STATIC int32_t fvRinoLinkCallChangedProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    fvRinoLinkTokenStatus_e tokenStatus = *(int32_t *)eventParam;

	logDebug(fvRinoLinkMainLogName, "[%s] tokenStatus = [%d]!\n",__FUNCTION__,tokenStatus);
    if(FV_RINO_LINK_TOKEN_GET == tokenStatus)
	{
		if(0 == strlen(gLocalAgoraTokenData.channelName) && 0 == strlen(gRomoteAgoraTokenData.channelName))
		{
			fvRinoLinkTokenGetProcess(NULL,FALSE,0,MQTT_CHANNEL_NAME_LOCAL);
		}
	}
	else if(FV_RINO_LINK_TOKEN_RESET == tokenStatus)
	{
		fvRinoLinkLeaveChannel();
	}
	else
	{
		//do nothing
	}

    return OK;
}

status_t fvRinoLinkStart(Rinolink_SnParam_t *pstSNParamInfo,char *rinoMqrrUrl)
{
	Rinolink_SnParam_t pstSNParam = {0};
	Rinolink_SdkEnvVar_t pstSdkEnvVar = {0};
	char mac[MAC_LEN_MAX];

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

	if (0 != access(FV_RINO_INFO_PATH, F_OK))
    {
        char cmdStr[SN_SECRET_LEN];
        memset(cmdStr, 0, sizeof(cmdStr));
        snprintf(cmdStr, sizeof(cmdStr), "mkdir -p %s", FV_RINO_INFO_PATH);
        vSystem(cmdStr);
    }
	else
	{
		//do nothing
	}
	logDebug(fvRinoLinkMainLogName, "[%s] rinoMqrrUrl = [%s]!\n",__FUNCTION__,rinoMqrrUrl);

	memcpy(&pstSNParam,pstSNParamInfo,sizeof(Rinolink_SnParam_t));
    pstSdkEnvVar.devType = 1; /**< 设备类型0表示ipc， 1表示bpi, 2表示nvr, 3表示基站 参考 IvyDevType_e 类型定义 */
    pstSdkEnvVar.maxChannels = 1; /**< 最大支持的通道数 */
	pstSdkEnvVar.streanChanels = 1;/**< 通道下支持的码流数量 1:单码流，2:双码流 */
	pstSdkEnvVar.maxdataspace = 256*3*1024;/*最小不低于512*1024*/  
	pstSdkEnvVar.maxframesize = 256*1024;/*最大单帧大小*/   
	pstSdkEnvVar.deviceparamterbuff="{\"properties\":{\"basic_device_volume\":44},\"sw_version\":\"1.0.1\"}"; 
	uStrSafeCopy(pstSdkEnvVar.country,sizeof(pstSdkEnvVar.country), "86");
	uStrSafeCopy(pstSdkEnvVar.mqttserverurl,sizeof(pstSdkEnvVar.mqttserverurl), rinoMqrrUrl); 
    uStrSafeCopy(pstSdkEnvVar.configfilePath,sizeof(pstSdkEnvVar.configfilePath), FV_RINO_INFO_PATH);/**< SDK内部配置文件存放路径，要求可读写，掉电不丢失 */

	memset(mac, 0, sizeof(mac));
    nmGetMacAddress(mac, NM_MAC_ADDR_CHAR_WITHOUT_COLON);
	uStrSafeCopy(pstSNParam.mac,sizeof(pstSNParam.mac),mac);

    Rinolink_Initialize(&pstSNParam,&pstSdkEnvVar);
	gRinoRunFlag = TRUE;
	logDebug(fvRinoLinkMainLogName, "[%s] start ok!\n",__FUNCTION__);
	return OK;
}

status_t fvRinoLinkMoudleInit()
{
	gRegisterStatus = MQTT_SIP_NO_REGISTER;
    Rinolink_RegisterStatusCallback(sdk_StatusCallback);
	Rinolink_RegisterCmdCallback(sdk_CmdDataCallback);
	uEventCare(CFM_EVENT_PHONE_CALL_EXIST_CHANGED, (EVENTPROCESS)fvRinoLinkCallChangedProcess, NULL);
	return OK;
}

status_t fvRinoLinkMoudleUninit()
{
	if(TRUE == gRinoRunFlag)
	{
		Rinolink_DeInitialize();
		gRinoRunFlag = FALSE;
	}
	uEventClear(CFM_EVENT_PHONE_CALL_EXIST_CHANGED, (EVENTPROCESS)fvRinoLinkCallChangedProcess, NULL);
	return OK;
}