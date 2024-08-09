#include "ipcInternal.h"
#include "ipcConfig.h"
#include "cJSON.h"
#include "nmApi.h"
#include "vSotBaseDefs.h"
#include "logApi.h"

static char *ipcJsonLogTag = "ipc.json";

#define RE_HDL(x) (x)?(x):""

#define JSON_KEY_NAME               "Name"
#define JSON_KEY_SESSION_ID         "SessionID"
#define JSON_KEY_RET                "Ret"

#define JSON_KEY_NET_WORK           "NetWork"
#define JSON_KEY_NET_COMMON         "NetCommon"
#define JSON_KEY_DEVICE_TYPE        "DeviceType"
#define JSON_KEY_DVR_MAC            "DvrMac"
#define JSON_KEY_ENCRYPT_TYPE       "EncryptType"
#define JSON_KEY_GATE_WAY           "GateWay"
#define JSON_KEY_HOST_IP            "HostIP"
#define JSON_KEY_HOST_NAME          "HostName"
#define JSON_KEY_HTTP_PORT          "HttpPort"
#define JSON_KEY_MAC                "MAC"
#define JSON_KEY_MAX_BPS            "MaxBps"
#define JSON_KEY_MON_MODE           "MonMode"
#define JSON_KEY_PASS_WORD          "PassWord"
#define JSON_KEY_PASSWORD           "Password"
#define JSON_KEY_SN                 "SN"
#define JSON_KEY_SSL_PORT           "SSLPort"
#define JSON_KEY_SUBMASK            "Submask"
#define JSON_KEY_TCP_MAX_CONN       "TCPMaxConn"
#define JSON_KEY_TCP_PORT           "TCPPort"
#define JSON_KEY_TRANSFER_PLAN      "TransferPlan"
#define JSON_KEY_UDP_PORT           "UDPPort"
#define JSON_KEY_USE_HS_DOWNLOAD    "UseHSDownLoad"
#define JSON_KEY_USER_NAME          "UserName"
#define JSON_KEY_USERNAME           "Username"
#define JSON_KEY_VERSION            "Version"
#define JSON_KEY_LOGIN_TYPE         "LoginType"
#define JSON_KEY_ONLINE_UPGRADE     "OnlineUpgrade"
#define JSON_KEY_AUTO_CHECK         "AutoCheck"
#define JSON_KEY_AUTO_UPGRADE_IMP   "AutoUpgradeImp"
#define JSON_KEY_ENABLE             "Enable"
#define JSON_KEY_IGNORE_ALL_VERSION "IgnoreAllVersion"
#define JSON_KEY_IGNORE_CUR_TIME    "IgnoreCurTime"
#define JSON_KEY_IGNORE_CUR_VERSION "IgnoreCurVersion"
#define JSON_KEY_JUST_IMP_VERSION   "JustImpVersion"
#define JSON_KEY_SERVER_ADDR        "ServerAddr"
#define JSON_KEY_SERVER_PORT        "ServerPort"

#define JSON_KEY_SIMPLIFY           "Simplify"
#define JSON_KEY_ENCODE             "Encode"
#define JSON_KEY_EXTRA_FORMAT       "ExtraFormat"
#define JSON_KEY_MAIN_FORMAT        "MainFormat"
#define JSON_KEY_AUDIO              "Audio"
#define JSON_KEY_AUDIO_ENABLE       "AudioEnable"
#define JSON_KEY_VIDEO              "Video"
#define JSON_KEY_VIDEO_ENABLE       "VideoEnable"
#define JSON_KEY_BIT_RATE           "BitRate"
#define JSON_KEY_MAX_VOLUME         "MaxVolume"
#define JSON_KEY_SAMPLE_RATE        "SampleRate"
#define JSON_KEY_BIT_RATE_CTL       "BitRateControl"
#define JSON_KEY_COMPRESSION        "Compression"
#define JSON_KEY_FPS                "FPS"
#define JSON_KEY_GOP                "GOP"
#define JSON_KEY_QUALITY            "Quality"
#define JSON_KEY_RESOLUTION         "Resolution"

#define JSON_KEY_CAMERA             "Camera"
#define JSON_KEY_PARAM              "Param"
#define JSON_KEY_IRCUT_MODE         "IRCUTMode"
#define JSON_KEY_DN_COLOR           "DayNightColor"
#define JSON_KEY_DNC_THR            "DncThr"
#define JSON_KEY_AE_SENSITIVITY     "AeSensitivity"
#define JSON_KEY_APERTUREMODE       "ApertureMode"
#define JSON_KEY_BLC_MODE           "BLCMode"
#define JSON_KEY_DAY_NF_LEVEL       "Day_nfLevel"
#define JSON_KEY_NIGHT_NF_LEVEL     "Night_nfLevel"
#define JSON_KEY_ELEC_LEVEL         "ElecLevel"
#define JSON_KEY_ES_SHUTTER         "EsShutter"
#define JSON_KEY_EXPOSURE_PARAM     "ExposureParam"
#define JSON_KEY_LEAST_TIME         "LeastTime"
#define JSON_KEY_LEVEL              "Level"
#define JSON_KEY_MOST_TIME          "MostTime"
#define JSON_KEY_GAIN_PARAM         "GainParam"
#define JSON_KEY_AUTO_GAIN          "AutoGain"
#define JSON_KEY_GAIN               "Gain"
#define JSON_KEY_IRCUT_SWAP         "IrcutSwap"
#define JSON_KEY_PICTURE_FLIP       "PictureFlip"
#define JSON_KEY_PICTURE_MIRROR     "PictureMirror"
#define JSON_KEY_REJECT_FLICKER     "RejectFlicker"
#define JSON_KEY_WHITE_BALANCE      "WhiteBalance"

#define JSON_KEY_ACTION             "Action"
#define JSON_KEY_PARAMETER          "Parameter"
#define JSON_KEY_CHANNEL            "Channel"
#define JSON_KEY_COMBIN_MODE        "CombinMode"
#define JSON_KEY_STREAM_TYPE        "StreamType"
#define JSON_KEY_TRANS_MODE         "TransMode"

#define JSON_KEY_AV_ENC             "AVEnc"
#define JSON_KEY_VIDEO_WIDGET       "VideoWidget"
#define JSON_KEY_CHANNEL_TITLE      "ChannelTitle"
#define JSON_KEY_SERIAL_NO          "SerialNo"
#define JSON_KEY_CHANNEL_TITLE_ATTR "ChannelTitleAttribute"
#define JSON_KEY_COVERS_NUM         "CoversNum"
#define JSON_KEY_COVERS             "Covers"
#define JSON_KEY_TIME_TITLE_ATTR    "TimeTitleAttribute"
#define JSON_KEY_BACK_COLOR         "BackColor"
#define JSON_KEY_ENCODE_BLEND       "EncodeBlend"
#define JSON_KEY_FRONT_COLOR        "FrontColor"
#define JSON_KEY_PREVIEW_BLEND      "PreviewBlend"
#define JSON_KEY_RELATIVE_POS       "RelativePos"
#define JSON_KEY_ENCODE_STATIC_PARAM "EncodeStaticParam"
#define JSON_KEY_LEVEL              "Level"
#define JSON_KEY_PROFILE            "Profile"

#define JSON_KEY_OPTIME_SETTING     "OPTimeSetting"

#define JSON_KEY_PARAM_EX           "ParamEx"
#define JSON_KEY_DIGITAL_WDR        "DigitalWDR"
#define JSON_KEY_BROAD_TRENDS       "BroadTrends"
#define JSON_KEY_AE_MEANSURE        "AeMeansure"
#define JSON_KEY_CORRIDOR_MODE      "CorridorMode"
#define JSON_KEY_DIS                "Dis"
#define JSON_KEY_EXPOSURE_TIME      "ExposureTime"
#define JSON_KEY_LDC                "Ldc"
#define JSON_KEY_LOW_LUX_MODE       "LowLuxMode"
#define JSON_KEY_STYLE              "Style"

#define JSON_KEY_OPMACHINE          "OPMachine"
#define JSON_KEY_ACTION             "Action"

#define JSON_KEY_RECORD             "Record"
#define JSON_KEY_MASK               "Mask"
#define JSON_KEY_PACKET_LENGTH      "PacketLength"
#define JSON_KEY_PRE_RECORD         "PreRecord"
#define JSON_KEY_RECORD_MODE        "RecordMode"
#define JSON_KEY_REDUNDANCY         "Redundancy"
#define JSON_KEY_TIME_SECTION       "TimeSection"

#define JSON_KEY_GENERAL            "General"
#define JSON_KEY_AUTO_MAINTAIN      "AutoMaintain"
#define JSON_KEY_AUTO_DELETE_FILES_DAYS "AutoDeleteFilesDays"
#define JSON_KEY_AUTO_REBOOT_DAY    "AutoRebootDay"
#define JSON_KEY_AUTOREBOOT_HOUR    "AutoRebootHour"

char transferPlan[TRANSFER_PLAN_MAX][IPC_USR_COMM_LEN] = {
    "AutoAdapt",
    "Quality",
    "Fluency",
    "Transmission"
};

static int gSessionID = 0;


int jsonGetMsgRet(tMsg *msg,int *msgRet)
{
    cJSON *root, *item;
    
    if(!msg || !(msg->data))    return CA_ERROR;
    
    root = cJSON_Parse(msg->data);
    if(item = cJSON_GetObjectItem(root, JSON_KEY_RET)) {
        if(NULL != msgRet){
            *msgRet = item->valueint;
        }
    }
    
    if(root) {
        cJSON_Delete(root);
    }
    return CA_OK;
}

int jsonBuildSearchMsg(tMsg **reqMsg)
{
    tMsg *msg;
    int ret = 0;
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (msg)
    {
        memset(msg, 0, sizeof(tMsg));
        *reqMsg = msg;
        
        msg->msgHead.flg = 0xff;
        msg->msgHead.version = 0;
        msg->msgHead.reserved = 0;
        msg->msgHead.sessionID = 0;
        msg->msgHead.totalPacket = 0;
        msg->msgHead.curPacket = 0;
        msg->msgHead.msgId = MSG_SEARCH_REQ;
        msg->msgHead.dataLen = 0;
        
        ret = sizeof(tMsgHead);
    }
    else
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
    }

    return ret;
}

int jsonParseSearchMsg(tMsg *msg,tUsrNetComm_XM *paramOut)
{
    int ret = CA_ERROR;
    cJSON *root, *netComm, *item;
    char msgName[IPC_USR_COMM_LEN];
    int deviceType = 0;
    
    if(!paramOut) {
        logInfo(ipcJsonLogTag, "%s %d error",__FUNCTION__,__LINE__);
        return -1;
    }
    
    snprintf(msgName, IPC_USR_COMM_LEN, "%s.%s", JSON_KEY_NET_WORK, JSON_KEY_NET_COMMON);

    root = cJSON_Parse(msg->data);
    if(!root) {
        logInfo(ipcJsonLogTag, "%s %d error",__FUNCTION__,__LINE__);
        return -1;
    }
    netComm = cJSON_GetObjectItem(root, msgName);
    if(!netComm) {
        logInfo(ipcJsonLogTag, "%s %d error",__FUNCTION__,__LINE__);
        return -1;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_DEVICE_TYPE)) {
        deviceType = item->valueint;
    }
    if(deviceType == 0)
    {
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_DVR_MAC)) {
            snprintf(paramOut->dvrMac, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_ENCRYPT_TYPE)) {
            paramOut->encryptType = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_GATE_WAY)) {
            snprintf(paramOut->gateWay, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_HOST_IP)) {
            snprintf(paramOut->hostIP, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_HOST_NAME)) {
            snprintf(paramOut->hostName, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_HTTP_PORT)) {
            paramOut->httpPort = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_MAC)) {
            snprintf(paramOut->mac, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_MAX_BPS)) {
            paramOut->maxBps = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_MON_MODE)) {
            paramOut->monMode = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_PASSWORD)) {
            snprintf(paramOut->passWord, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_SSL_PORT)) {
            paramOut->sslPort = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_SUBMASK)) {
            snprintf(paramOut->submask, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_TCP_MAX_CONN)) {
            paramOut->tcpMaxConn = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_TCP_PORT)) {
            paramOut->tcpPort = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_TRANSFER_PLAN)) {
            int index = 0;
            for(index = 0; index < TRANSFER_PLAN_MAX; index++) {
                if(0 == strcmp(transferPlan[index], RE_HDL(item->valuestring))) {
                    paramOut->transferPlan = index;
                }
            }
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_UDP_PORT)) {
            paramOut->udpPort = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_USE_HS_DOWNLOAD)) {
            paramOut->useHSDownload = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_USERNAME)) {
            snprintf(paramOut->userName, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_VERSION)) {
            snprintf(paramOut->version, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        ret = CA_OK;
    }
    else if(deviceType == 1)
    {
        char dvrMacStr[20];
        memset(dvrMacStr, 0, sizeof(dvrMacStr));
        nmGetMacAddress(dvrMacStr, NM_MAC_ADDR_CHAR_WITH_COLON);
        snprintf(paramOut->dvrMac, IPC_USR_COMM_LEN, dvrMacStr);
        paramOut->encryptType = 1;
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_GATE_WAY)) {
            snprintf(paramOut->gateWay, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_HOST_IP)) {
            snprintf(paramOut->hostIP, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_HOST_NAME)) {
            snprintf(paramOut->hostName, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_HTTP_PORT)) {
            paramOut->httpPort = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_MAC)) {
            snprintf(paramOut->mac, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_MAX_BPS)) {
            paramOut->maxBps = item->valueint;
        }
        paramOut->monMode = 0;
        snprintf(paramOut->passWord, IPC_USR_COMM_LEN, "tlJwpbo6");/*XM default password*/
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_SSL_PORT)) {
            paramOut->sslPort = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_SUBMASK)) {
            snprintf(paramOut->submask, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_TCP_MAX_CONN)) {
            paramOut->tcpMaxConn = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_TCP_PORT)) {
            paramOut->tcpPort = item->valueint;
        }
        paramOut->transferPlan = TRANSMISSION;
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_UDP_PORT)) {
            paramOut->udpPort = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_USE_HS_DOWNLOAD)) {
            paramOut->useHSDownload = item->valueint;
        }
        if(item = cJSON_GetObjectItem(netComm, JSON_KEY_VERSION)) {
            snprintf(paramOut->version, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        snprintf(paramOut->userName, IPC_USR_COMM_LEN, "admin");/*XM default user*/
        ret = CA_OK;
    }
    
funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

int jsonBuildSearchSetIpMsg(tUsrNetComm_XM *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root;
    int dataLen;
    char gateWayStr[IPC_USR_COMM_LEN],hostIPStr[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
    
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    root = cJSON_CreateObject();
    if(root == NULL)
        return 0;
    
    cJSON_AddStringToObject(root, JSON_KEY_DVR_MAC,         paramIn->dvrMac);
    cJSON_AddNumberToObject(root, JSON_KEY_ENCRYPT_TYPE,    paramIn->encryptType);
    cJSON_AddStringToObject(root, JSON_KEY_GATE_WAY,        paramIn->gateWay);
    cJSON_AddStringToObject(root, JSON_KEY_HOST_IP,         paramIn->hostIP);
    cJSON_AddStringToObject(root, JSON_KEY_HOST_NAME,       "LocalHost");
    cJSON_AddNumberToObject(root, JSON_KEY_HTTP_PORT,       paramIn->httpPort);
    cJSON_AddStringToObject(root, JSON_KEY_MAC,             paramIn->mac);
    cJSON_AddNumberToObject(root, JSON_KEY_MAX_BPS,         paramIn->maxBps);
    cJSON_AddNumberToObject(root, JSON_KEY_MON_MODE,        paramIn->monMode);
    cJSON_AddStringToObject(root, JSON_KEY_PASSWORD,        paramIn->passWord);
    cJSON_AddNumberToObject(root, JSON_KEY_SSL_PORT,        paramIn->sslPort);
    cJSON_AddStringToObject(root, JSON_KEY_SUBMASK,         paramIn->submask);
    cJSON_AddNumberToObject(root, JSON_KEY_TCP_MAX_CONN,    paramIn->tcpMaxConn);
    cJSON_AddNumberToObject(root, JSON_KEY_TCP_PORT,        paramIn->tcpPort);
    cJSON_AddStringToObject(root, JSON_KEY_TRANSFER_PLAN,   transferPlan[TRANSMISSION]);/*网传优先*/
    cJSON_AddNumberToObject(root, JSON_KEY_UDP_PORT,        paramIn->udpPort);
    cJSON_AddBoolToObject(root,   JSON_KEY_USE_HS_DOWNLOAD, paramIn->useHSDownload);
    cJSON_AddStringToObject(root, JSON_KEY_USERNAME,        paramIn->userName);
    
    // msg->data = cJSON_Print_Oneline(root);
    
    cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0xfe;
    msg->msgHead.sessionID = 0;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_IP_SET_REQ;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonBuildLoginMsg(tUsrAuthIn *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root;
    int dataLen;
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
    
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_ENCRYPT_TYPE, "MD5");
    cJSON_AddStringToObject(root, JSON_KEY_LOGIN_TYPE, "DVRIP-Web");
    cJSON_AddStringToObject(root, JSON_KEY_PASS_WORD, paramIn->password);
    cJSON_AddStringToObject(root, JSON_KEY_USER_NAME, paramIn->username);
    
    msg->data = cJSON_Print(root);
    cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = 0;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_LOGIN_RSP;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonParseLogin(tMsg *msg,tUsrAuthOut *paramOut)
{
    cJSON *root, *item;
    
    if(!paramOut) return CA_ERROR;
    
    root = cJSON_Parse(msg->data);
    if(!root) {
        goto funcExit;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_SESSION_ID)) {
        snprintf(paramOut->sessionId, IPC_SESSION_ID_LEN, RE_HDL(item->valuestring));
    }
    sscanf(paramOut->sessionId,"0x%x", &gSessionID);
    
funcExit:
    cJSON_Delete(root);
    return CA_OK;
}

int jsonBuildLogoutMsg(tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root;
    int dataLen;
    char sessionIDStr[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
    
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(sessionIDStr, 20, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME, "");
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = 1502;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    gSessionID = 0;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonBuildGetParamMsg(char *msgType, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root;
    int dataLen;
    char sessionIDStr[IPC_USR_COMM_LEN],nameStr[IPC_USR_NAME_LEN];
    
    if(msgType == NULL) {
        return -1;
    }
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
    
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(sessionIDStr, 20, "0x%08x", gSessionID);
    snprintf(nameStr, 50, "%s", msgType);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME, nameStr);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    cJSON_Delete(root);
    if(msg->data == NULL) {
        return 0;
    }
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_GET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonParseNetComm(tMsg *msg,tUsrNetComm_XM *paramOut)
{
    int ret = CA_ERROR;
    cJSON *root=NULL, *netComm=NULL, *item=NULL;
    char msgName[IPC_USR_COMM_LEN];
    char msgName_[IPC_USR_COMM_LEN];

    memset(msgName, 0 ,sizeof(msgName));
    memset(msgName_, 0 ,sizeof(msgName_));

    if(!paramOut) {
        logInfo(ipcJsonLogTag, "%s %d error",__FUNCTION__,__LINE__);
        goto funcExit;
    }
    
    snprintf(msgName, IPC_USR_COMM_LEN, "%s.%s", JSON_KEY_NET_WORK, JSON_KEY_NET_COMMON);
    
    root = cJSON_Parse(msg->data);
    if(!root) {
        logInfo(ipcJsonLogTag, "%s %d error",__FUNCTION__,__LINE__);
        goto funcExit;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_NAME)) {
        snprintf(msgName_, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(strncmp(msgName_, msgName, IPC_USR_COMM_LEN) != 0) {
        logInfo(ipcJsonLogTag, "%s %d error",__FUNCTION__,__LINE__);
        goto funcExit;
    }
    netComm = cJSON_GetObjectItem(root, msgName);
    if(!netComm) {
        logInfo(ipcJsonLogTag, "%s %d error",__FUNCTION__,__LINE__);
        goto funcExit;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_DVR_MAC)) {
        snprintf(paramOut->dvrMac, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_ENCRYPT_TYPE)) {
        paramOut->encryptType = item->valueint;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_GATE_WAY)) {
        snprintf(paramOut->gateWay, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_HOST_IP)) {
        snprintf(paramOut->hostIP, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_HOST_NAME)) {
        snprintf(paramOut->hostName, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_HTTP_PORT)) {
        paramOut->httpPort = item->valueint;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_MAC)) {
        snprintf(paramOut->mac, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_MAX_BPS)) {
        paramOut->maxBps = item->valueint;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_MON_MODE)) {
        paramOut->monMode = item->valueint;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_PASSWORD)) {
        snprintf(paramOut->passWord, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_SSL_PORT)) {
        paramOut->sslPort = item->valueint;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_SUBMASK)) {
        snprintf(paramOut->submask, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_TCP_MAX_CONN)) {
        paramOut->tcpMaxConn = item->valueint;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_TCP_PORT)) {
        paramOut->tcpPort = item->valueint;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_TRANSFER_PLAN)) {
        int index = 0;
        for(index = 0; index < TRANSFER_PLAN_MAX; index++) {
            if(0 == strcmp(transferPlan[index], RE_HDL(item->valuestring))) {
                paramOut->transferPlan = index;
            }
        }
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_UDP_PORT)) {
        paramOut->udpPort = item->valueint;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_USE_HS_DOWNLOAD)) {
        paramOut->useHSDownload = item->valueint;
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_USERNAME)) {
        snprintf(paramOut->userName, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(netComm, JSON_KEY_VERSION)) {
        snprintf(paramOut->version, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    ret = CA_OK;
    
funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

int jsonParseEncode(tMsg *msg,tUsrVideoEnc *paramOut)
{
    int ret = CA_ERROR;
    long gateWay,hostIp;
    cJSON *root=NULL;
    
    if(!paramOut) goto funcExit;
    
    root = cJSON_Parse(msg->data);
  
    ret = CA_OK;
    
funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

int jsonBuildSetEncodeMsg(tUsrVideoEnc *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root,*encode,*format,*audio,*video;
    int dataLen;
    char msgName[IPC_USR_NAME_LEN],sessionIDStr[IPC_USR_COMM_LEN],compression[IPC_USR_COMM_LEN],compression1[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s.%s", JSON_KEY_SIMPLIFY, JSON_KEY_ENCODE, "[0]");
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    snprintf(compression, IPC_USR_COMM_LEN, "%s", paramIn->firVideoEnc.encodeFmt);
    if(strncmp(compression, "H264", IPC_USR_COMM_LEN) == 0) {
        snprintf(compression, IPC_USR_COMM_LEN, "H.264");
    }
    snprintf(compression1, IPC_USR_COMM_LEN, "%s", paramIn->secVideoEnc.encodeFmt);
    if(strncmp(compression1, "H264", IPC_USR_COMM_LEN) == 0) {
        snprintf(compression1, IPC_USR_COMM_LEN, "H.264");
    }
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
        encode = cJSON_CreateObject();
            format = cJSON_CreateObject();
                audio = cJSON_CreateObject();
                cJSON_AddNumberToObject(audio, JSON_KEY_BIT_RATE, 0);
                cJSON_AddNumberToObject(audio, JSON_KEY_MAX_VOLUME, 0);
                cJSON_AddNumberToObject(audio, JSON_KEY_SAMPLE_RATE, 0);
            cJSON_AddItemToObject(format, JSON_KEY_AUDIO, audio);
            cJSON_AddFalseToObject(format, JSON_KEY_AUDIO_ENABLE);
                video = cJSON_CreateObject();
                cJSON_AddNumberToObject(video, JSON_KEY_BIT_RATE, paramIn->secVideoEnc.bitRate);
                cJSON_AddStringToObject(video, JSON_KEY_BIT_RATE_CTL, paramIn->secVideoEnc.bitRateCtrl);
                cJSON_AddStringToObject(video, JSON_KEY_COMPRESSION, compression1);
                cJSON_AddNumberToObject(video, JSON_KEY_FPS, paramIn->secVideoEnc.frameRate);
                cJSON_AddNumberToObject(video, JSON_KEY_GOP, paramIn->secVideoEnc.initquant);
                cJSON_AddNumberToObject(video, JSON_KEY_QUALITY, paramIn->secVideoEnc.quality);
                cJSON_AddStringToObject(video, JSON_KEY_RESOLUTION, paramIn->secVideoEnc.resolution);
            cJSON_AddItemToObject(format, JSON_KEY_VIDEO, video);
            cJSON_AddBoolToObject(format, JSON_KEY_VIDEO_ENABLE, paramIn->secVideoEnc.enable);
        cJSON_AddItemToObject(encode, JSON_KEY_EXTRA_FORMAT, format);
            format = cJSON_CreateObject();
                audio = cJSON_CreateObject();
                cJSON_AddNumberToObject(audio, JSON_KEY_BIT_RATE, 0);
                cJSON_AddNumberToObject(audio, JSON_KEY_MAX_VOLUME, 0);
                cJSON_AddNumberToObject(audio, JSON_KEY_SAMPLE_RATE, 0);
            cJSON_AddItemToObject(format, JSON_KEY_AUDIO, audio);
            cJSON_AddFalseToObject(format, JSON_KEY_AUDIO_ENABLE);
                video = cJSON_CreateObject();
                cJSON_AddNumberToObject(video, JSON_KEY_BIT_RATE, paramIn->firVideoEnc.bitRate);
                cJSON_AddStringToObject(video, JSON_KEY_BIT_RATE_CTL, paramIn->firVideoEnc.bitRateCtrl);
                cJSON_AddStringToObject(video, JSON_KEY_COMPRESSION, compression);
                cJSON_AddNumberToObject(video, JSON_KEY_FPS, paramIn->firVideoEnc.frameRate);
                cJSON_AddNumberToObject(video, JSON_KEY_GOP, paramIn->firVideoEnc.initquant);
                cJSON_AddNumberToObject(video, JSON_KEY_QUALITY, paramIn->firVideoEnc.quality);
                cJSON_AddStringToObject(video, JSON_KEY_RESOLUTION, paramIn->firVideoEnc.resolution);
            cJSON_AddItemToObject(format, JSON_KEY_VIDEO, video);
            cJSON_AddTrueToObject(format, JSON_KEY_VIDEO_ENABLE);/*摄像头不支持取消主码流，会在视频转发处做处理*/
        cJSON_AddItemToObject(encode, JSON_KEY_MAIN_FORMAT, format);
    cJSON_AddItemToObject(root, msgName, encode);
    
    msg->data = cJSON_Print(root);
    if(root)
        cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_SET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}


int jsonBuildSetCameraParamMsg(tUsrVideoCap *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root,*cameraParam,*exposureParam,*gainParam;
    int dataLen;
    char msgName[IPC_USR_NAME_LEN],sessionIDStr[IPC_USR_COMM_LEN];
    char strBuff[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
    
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s.%s", JSON_KEY_CAMERA, JSON_KEY_PARAM, "[0]");
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    cameraParam = cJSON_CreateObject();
        cJSON_AddNumberToObject(cameraParam, JSON_KEY_AE_SENSITIVITY,paramIn->autoFillSensi);
        cJSON_AddStringToObject(cameraParam, JSON_KEY_APERTUREMODE,"0x0");
        snprintf(strBuff, IPC_USR_COMM_LEN, "0x%x", paramIn->BLComp);
        cJSON_AddStringToObject(cameraParam, JSON_KEY_BLC_MODE,strBuff);
        snprintf(strBuff, IPC_USR_COMM_LEN, "0x%08x", paramIn->ircutDNMode);
        cJSON_AddStringToObject(cameraParam, JSON_KEY_DN_COLOR,strBuff);
        cJSON_AddNumberToObject(cameraParam, JSON_KEY_DAY_NF_LEVEL,3);
        cJSON_AddNumberToObject(cameraParam, JSON_KEY_DNC_THR,paramIn->DNCThres);
        cJSON_AddNumberToObject(cameraParam, JSON_KEY_ELEC_LEVEL,paramIn->elecLevel);
        cJSON_AddStringToObject(cameraParam, JSON_KEY_ES_SHUTTER,"0x2");
        exposureParam = cJSON_CreateObject();
            cJSON_AddStringToObject(exposureParam, JSON_KEY_LEAST_TIME,"0x100");
            cJSON_AddNumberToObject(exposureParam, JSON_KEY_LEVEL,0);
            cJSON_AddStringToObject(exposureParam, JSON_KEY_MOST_TIME,"0x10000");
        cJSON_AddItemToObject(cameraParam, JSON_KEY_EXPOSURE_PARAM, exposureParam);
        gainParam = cJSON_CreateObject();
            cJSON_AddNumberToObject(gainParam, JSON_KEY_AUTO_GAIN,1);
            cJSON_AddNumberToObject(gainParam, JSON_KEY_GAIN,50);
        cJSON_AddItemToObject(cameraParam, JSON_KEY_GAIN_PARAM, gainParam);
        cJSON_AddNumberToObject(cameraParam, JSON_KEY_IRCUT_MODE,paramIn->ircutMode);
        cJSON_AddNumberToObject(cameraParam, JSON_KEY_IRCUT_SWAP,paramIn->ircutSwap);
        cJSON_AddNumberToObject(cameraParam, JSON_KEY_NIGHT_NF_LEVEL,3);
        snprintf(strBuff, IPC_USR_COMM_LEN, "0x%x", paramIn->vFlip);
        cJSON_AddStringToObject(cameraParam, JSON_KEY_PICTURE_FLIP,strBuff);
        snprintf(strBuff, IPC_USR_COMM_LEN, "0x%x", paramIn->hFlip);
        cJSON_AddStringToObject(cameraParam, JSON_KEY_PICTURE_MIRROR,strBuff);
        snprintf(strBuff, IPC_USR_COMM_LEN, "0x%x", paramIn->antiFlicker);
        cJSON_AddStringToObject(cameraParam, JSON_KEY_REJECT_FLICKER,strBuff);
        snprintf(strBuff, IPC_USR_COMM_LEN, "0x%x", paramIn->whiteBalance);
        cJSON_AddStringToObject(cameraParam, JSON_KEY_WHITE_BALANCE,strBuff);
    cJSON_AddItemToObject(root, msgName, cameraParam);
    
    msg->data = cJSON_Print(root);
    if(root)
        cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_SET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    return (sizeof(tMsgHead) + dataLen);
}

int jsonBuildSetCameraParamExMsg(tUsrVideoCap *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root,*cameraParamEx,*BroadTrendsParamEx;
    int dataLen;
    char msgName[IPC_USR_NAME_LEN],sessionIDStr[IPC_USR_COMM_LEN];
    char strBuff[IPC_USR_COMM_LEN];

    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;

    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s.%s", JSON_KEY_CAMERA, JSON_KEY_PARAM_EX, "[0]");
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);

    BroadTrendsParamEx  = cJSON_CreateObject();
        cJSON_AddNumberToObject(BroadTrendsParamEx, JSON_KEY_AUTO_GAIN,paramIn->dwdrEnable);
        cJSON_AddNumberToObject(BroadTrendsParamEx, JSON_KEY_GAIN,paramIn->dwdrUpperLimit);

    cameraParamEx  = cJSON_CreateObject();
        cJSON_AddNumberToObject(cameraParamEx, JSON_KEY_AE_MEANSURE,0);
        cJSON_AddItemToObject(cameraParamEx, JSON_KEY_BROAD_TRENDS, BroadTrendsParamEx);
        cJSON_AddNumberToObject(cameraParamEx, JSON_KEY_CORRIDOR_MODE,0);
        cJSON_AddNumberToObject(cameraParamEx, JSON_KEY_DIS,0);
        cJSON_AddStringToObject(cameraParamEx, JSON_KEY_EXPOSURE_TIME,"0x100" );
        cJSON_AddNumberToObject(cameraParamEx, JSON_KEY_LDC,0);
        cJSON_AddNumberToObject(cameraParamEx, JSON_KEY_LOW_LUX_MODE,0);
        cJSON_AddStringToObject(cameraParamEx, JSON_KEY_STYLE,"type1");
   
    root = cJSON_CreateObject();
        cJSON_AddItemToObject(root, msgName, cameraParamEx);
        cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
        cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);

    msg->data = cJSON_Print(root);
    if(root)
        cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;

    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_SET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;

    return (sizeof(tMsgHead) + dataLen);
}

int jsonBuildGetVideoWidgetMsg(tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root;
    int dataLen;
    char msgName[IPC_USR_NAME_LEN],sessionIDStr[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_AV_ENC, JSON_KEY_VIDEO_WIDGET);
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    if(root)
        cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_GET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonParseVideoWidgetMsg(tMsg *msg, tUsrVideoWidget *paramOut)
{
    int ret = CA_ERROR;
    cJSON *root, *widget, *member, *memberList, *item;
    int arraySize,listIndex,index;
    char msgName[IPC_USR_NAME_LEN], msgName_[IPC_USR_NAME_LEN];

    memset(msgName, 0 ,sizeof(msgName));
    memset(msgName_, 0 ,sizeof(msgName_));

    if(!paramOut) {
        return CA_ERROR;
    }
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_AV_ENC, JSON_KEY_VIDEO_WIDGET);
    
    root = cJSON_Parse(msg->data);
    if(!root) {
        goto funcExit;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_NAME)) {
        snprintf(msgName_, IPC_USR_NAME_LEN, RE_HDL(item->valuestring));
    }
    if(strncmp(msgName_, msgName, IPC_USR_NAME_LEN) != 0) {
        goto funcExit;
    }
    widget = cJSON_GetObjectItem(root, msgName);
    if(widget == NULL) {
        goto funcExit;
    }
    widget = widget->child;
    member = cJSON_GetObjectItem(widget, JSON_KEY_CHANNEL_TITLE);
    if(member == NULL) {
        goto funcExit;
    }
    {
        if(item = cJSON_GetObjectItem(member, JSON_KEY_NAME)) {
            snprintf(paramOut->channelTitle, IPC_USR_OSD_TITLE_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(member, JSON_KEY_SERIAL_NO)){
            snprintf(paramOut->channelSeriaNo, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
    }
    member = cJSON_GetObjectItem(widget, JSON_KEY_CHANNEL_TITLE_ATTR);
    if(member == NULL) {
        goto funcExit;
    }
    {
        if(item = cJSON_GetObjectItem(member, JSON_KEY_BACK_COLOR)) {
            snprintf(paramOut->channelAttribute.backcolor, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(member, JSON_KEY_ENCODE_BLEND)) {
            paramOut->channelAttribute.encodeBlend = item->valueint;
        }
        if(item = cJSON_GetObjectItem(member, JSON_KEY_FRONT_COLOR)) {
            snprintf(paramOut->channelAttribute.frontColor, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(member, JSON_KEY_PREVIEW_BLEND)) {
            paramOut->channelAttribute.previewBlend = item->valueint;
        }
        memberList = cJSON_GetObjectItem(member, JSON_KEY_RELATIVE_POS);
        if(memberList == NULL) {
            goto funcExit;
        }
        arraySize = cJSON_GetArraySize(memberList);//数组大小
        if(arraySize > 4) {
            goto funcExit;
        }
        memberList = memberList->child;//子对象
        for(index = 0; memberList != NULL; index++)
        {
            paramOut->channelAttribute.relativePos[index] = memberList->valueint;
            memberList = memberList->next;
        }
    }
    if(item = cJSON_GetObjectItem(member, JSON_KEY_COVERS_NUM)) {
        paramOut->coversNum = item->valueint;
    }
    member = cJSON_GetObjectItem(widget, JSON_KEY_COVERS);
    if(member == NULL) goto funcExit;
    {
        member = member->child;//子对象
        for(listIndex = 0; (listIndex < coversMaxNum) && (member != NULL); listIndex++)
        {
            if(item = cJSON_GetObjectItem(member, JSON_KEY_BACK_COLOR)) {
                snprintf(paramOut->coversAttribute[listIndex].backcolor, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
            }
            if(item = cJSON_GetObjectItem(member, JSON_KEY_ENCODE_BLEND)) {
                paramOut->coversAttribute[listIndex].encodeBlend = item->valueint;
            }
            if(item = cJSON_GetObjectItem(member, JSON_KEY_FRONT_COLOR)) {
                snprintf(paramOut->coversAttribute[listIndex].frontColor, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
            }
            if(item = cJSON_GetObjectItem(member, JSON_KEY_PREVIEW_BLEND)) {
                paramOut->coversAttribute[listIndex].previewBlend = item->valueint;
            }
            memberList = cJSON_GetObjectItem(member, JSON_KEY_RELATIVE_POS);
            if(memberList == NULL) {
                goto funcExit;
            }
            arraySize = cJSON_GetArraySize(memberList);//数组大小
            if(arraySize > 4) {
                goto funcExit;
            }
            memberList = memberList->child;//子对象
            for(index = 0; memberList != NULL; index++)
            {  
                paramOut->coversAttribute[listIndex].relativePos[index] = memberList->valueint;
                memberList = memberList->next;
            }
            member = member->next;
        }
    }
    member = cJSON_GetObjectItem(widget, JSON_KEY_TIME_TITLE_ATTR);
    if(member  == NULL) goto funcExit;
    {
        if(item = cJSON_GetObjectItem(member, JSON_KEY_BACK_COLOR)) {
            snprintf(paramOut->timeAttribute.backcolor, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(member, JSON_KEY_ENCODE_BLEND)) {
            paramOut->timeAttribute.encodeBlend = item->valueint;
        }
        if(item = cJSON_GetObjectItem(member, JSON_KEY_FRONT_COLOR)) {
            snprintf(paramOut->timeAttribute.frontColor, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
        }
        if(item = cJSON_GetObjectItem(member, JSON_KEY_PREVIEW_BLEND)) {
            paramOut->timeAttribute.previewBlend = item->valueint;
        }
        memberList = cJSON_GetObjectItem(member, JSON_KEY_RELATIVE_POS);
        if(memberList == NULL) {
            goto funcExit;
        }
        arraySize = cJSON_GetArraySize(memberList);//数组大小  
        if(arraySize > 4) {
            goto funcExit;
        }
        memberList = memberList->child;//子对象
        for(index = 0; memberList != NULL; index++)
        {
            paramOut->timeAttribute.relativePos[index] = memberList->valueint;
            memberList = memberList->next;
        }
    }
    ret = CA_OK;
    
funcExit:
    if(root)
        cJSON_Delete(root);
    return ret;
}

int jsonBuildSetVideoWidgetMsg(tUsrVideoWidget *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root,*videoWidgetArray,*member,*memberItem,*memberList,*memberList_;
    int dataLen,index;
    char msgName[IPC_USR_NAME_LEN],sessionIDStr[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_AV_ENC, JSON_KEY_VIDEO_WIDGET);
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    videoWidgetArray = cJSON_CreateArray();
        member = cJSON_CreateObject();
            memberItem = cJSON_CreateObject();
            cJSON_AddStringToObject(memberItem, JSON_KEY_NAME,paramIn->channelTitle);
            cJSON_AddStringToObject(memberItem, JSON_KEY_SERIAL_NO,paramIn->channelSeriaNo);
        cJSON_AddItemToObject(member,JSON_KEY_CHANNEL_TITLE,memberItem);
            memberItem = cJSON_CreateObject();
            cJSON_AddStringToObject(memberItem, JSON_KEY_BACK_COLOR,paramIn->channelAttribute.backcolor);
            cJSON_AddBoolToObject(memberItem, JSON_KEY_ENCODE_BLEND, paramIn->channelAttribute.encodeBlend);
            cJSON_AddStringToObject(memberItem, JSON_KEY_FRONT_COLOR,paramIn->channelAttribute.frontColor);
            cJSON_AddBoolToObject(memberItem, JSON_KEY_PREVIEW_BLEND, paramIn->channelAttribute.previewBlend);
            memberList = cJSON_CreateIntArray(paramIn->channelAttribute.relativePos,4);
            cJSON_AddItemToObject(memberItem,JSON_KEY_RELATIVE_POS,memberList);
        cJSON_AddItemToObject(member,JSON_KEY_CHANNEL_TITLE_ATTR,memberItem);
            memberItem = cJSON_CreateArray();
            for(index = 0; index < coversMaxNum; index++)
            {
                memberList = cJSON_CreateObject();
                    cJSON_AddStringToObject(memberList, JSON_KEY_BACK_COLOR,paramIn->coversAttribute[index].backcolor);
                    cJSON_AddBoolToObject(memberList, JSON_KEY_ENCODE_BLEND, paramIn->coversAttribute[index].encodeBlend);
                    cJSON_AddStringToObject(memberList, JSON_KEY_FRONT_COLOR,paramIn->coversAttribute[index].frontColor);
                    cJSON_AddBoolToObject(memberList, JSON_KEY_PREVIEW_BLEND, paramIn->coversAttribute[index].previewBlend);
                    memberList_ = cJSON_CreateIntArray(paramIn->coversAttribute[index].relativePos,4);
                    cJSON_AddItemToObject(memberList,JSON_KEY_RELATIVE_POS,memberList_);
                cJSON_AddItemToArray(memberItem,memberList);
            }
        cJSON_AddItemToObject(member,JSON_KEY_COVERS,memberItem);
        cJSON_AddNumberToObject(member,JSON_KEY_COVERS_NUM,paramIn->coversNum);
            memberItem = cJSON_CreateObject();
            cJSON_AddStringToObject(memberItem, JSON_KEY_BACK_COLOR,paramIn->timeAttribute.backcolor);
            cJSON_AddBoolToObject(memberItem, JSON_KEY_ENCODE_BLEND, paramIn->timeAttribute.encodeBlend);
            cJSON_AddStringToObject(memberItem, JSON_KEY_FRONT_COLOR,paramIn->timeAttribute.frontColor);
            cJSON_AddBoolToObject(memberItem, JSON_KEY_PREVIEW_BLEND, paramIn->timeAttribute.previewBlend);
            memberList = cJSON_CreateIntArray(paramIn->timeAttribute.relativePos,4);
            cJSON_AddItemToObject(memberItem,JSON_KEY_RELATIVE_POS,memberList);
        cJSON_AddItemToObject(member,JSON_KEY_TIME_TITLE_ATTR,memberItem);
    cJSON_AddItemToArray(videoWidgetArray,member);
    cJSON_AddItemToObject(root, msgName, videoWidgetArray);
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_SET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonBuildSetTimeMsg(tUsrTime *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root;
    int dataLen;
    char msgName[IPC_USR_NAME_LEN],timeStr[IPC_USR_COMM_LEN],sessionIDStr[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
    
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s", JSON_KEY_OPTIME_SETTING);
    snprintf(timeStr, IPC_USR_COMM_LEN, "%d-%d-%d %d:%d:%d", paramIn->year, paramIn->month, paramIn->day, paramIn->hour, paramIn->minute, paramIn->second);
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
    cJSON_AddStringToObject(root, JSON_KEY_OPTIME_SETTING, timeStr);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    if(root)
        cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = SYSMANAGER_REQ;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonBuildSetEncStaticMsg(eUsrProfileType *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root, *memberEncStaticParam, *memberArray;
    int level, profile;
    int dataLen;
    char msgName[IPC_USR_NAME_LEN], sessionIDStr[IPC_USR_COMM_LEN];

    switch(*paramIn)
    {
        case BASE_LINE:
            level = 51;
            profile = 1;
        break;
        case MAIN_PROFILE:
            level = 41;
            profile = 2;
        break;
        case HIGH_PROFILE:
            level = 40;
            profile = 3;
        break;
        default:
            level = 51;
            profile = 1;
        break;
    }
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
    
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_AV_ENC, JSON_KEY_ENCODE_STATIC_PARAM);
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
        memberEncStaticParam = cJSON_CreateArray();
            memberArray = cJSON_CreateObject();
            cJSON_AddNumberToObject(memberArray, JSON_KEY_LEVEL, level);
            cJSON_AddNumberToObject(memberArray, JSON_KEY_PROFILE, profile);
        cJSON_AddItemToArray(memberEncStaticParam, memberArray);
    cJSON_AddItemToObject(root, msgName, memberEncStaticParam);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    if(root)
        cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_SET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonBuildRebootMsg(tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root, *memberOPMachine;
    int dataLen;
    char msgName[IPC_USR_NAME_LEN], sessionIDStr[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s", JSON_KEY_OPMACHINE);
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
        memberOPMachine = cJSON_CreateObject();
        cJSON_AddStringToObject(memberOPMachine, JSON_KEY_ACTION, "Reboot");
    cJSON_AddItemToObject(root, JSON_KEY_OPMACHINE, memberOPMachine);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    if(root)
        cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = SYSMANAGER_REQ;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonBuildGetRecordMsg(tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root;
    int dataLen;
    char msgName[IPC_USR_NAME_LEN],sessionIDStr[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_RECORD, "[0]");
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    if(root)
        cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_GET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonParseRecordMsg(tMsg *msg, tUsrRecord *paramOut)
{
    int ret = CA_ERROR;
    cJSON *root, *record, *array, *array_, *item;
    int arraySize, memberNum, listIndex, index;
    char msgName[IPC_USR_NAME_LEN], msgName_[IPC_USR_NAME_LEN];

    memset(msgName, 0 ,sizeof(msgName));
    memset(msgName_, 0 ,sizeof(msgName_));

    if(!paramOut) {
        return CA_ERROR;
    }
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_RECORD, "[0]");
    
    root = cJSON_Parse(msg->data);
    if(!root) {
        goto funcExit;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_NAME)) {
        snprintf(msgName_, IPC_USR_NAME_LEN, RE_HDL(item->valuestring));
    }
    if(strncmp(msgName_, msgName, IPC_USR_NAME_LEN) != 0) {
        goto funcExit;
    }
    record = cJSON_GetObjectItem(root, msgName);
    if(record == NULL) {
        goto funcExit;
    }
    array = cJSON_GetObjectItem(record, JSON_KEY_MASK);
    if(array == NULL) {
        goto funcExit;
    }
    arraySize = cJSON_GetArraySize(array);//数组大小
    if(arraySize > DAYS_PER_WEEK) {
        goto funcExit;
    }
    array = array->child;//子对象
    for(listIndex = 0; array != NULL && listIndex < DAYS_PER_WEEK; listIndex++) {
        memberNum = cJSON_GetArraySize(array);//数组大小
        if(memberNum > OPTIONS_PER_DAY) {
            goto funcExit;
        }
        array_ = array->child;//子对象
        for(index = 0; array_ != NULL && index < OPTIONS_PER_DAY; index++) {
            snprintf(paramOut->mask[listIndex][index], IPC_USR_COMM_LEN, RE_HDL(array_->valuestring));
            array_ = array_->next;
        }
        array = array->next;
    }
    if(item = cJSON_GetObjectItem(record, JSON_KEY_PACKET_LENGTH)) {
        paramOut->packetLength = item->valueint;
    }
    if(item = cJSON_GetObjectItem(record, JSON_KEY_PRE_RECORD)) {
        paramOut->preRecord = item->valueint;
    }
    if(item = cJSON_GetObjectItem(record, JSON_KEY_RECORD_MODE)) {
        snprintf(paramOut->recordMode, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(record, JSON_KEY_REDUNDANCY)) {
        paramOut->redundancy = item->valueint;
    }
    array = cJSON_GetObjectItem(record, JSON_KEY_TIME_SECTION);
    if(array == NULL) {
        goto funcExit;
    }
    arraySize = cJSON_GetArraySize(array);//数组大小
    if(arraySize > DAYS_PER_WEEK) {
        goto funcExit;
    }
    array = array->child;//子对象
    for(listIndex = 0; array != NULL && listIndex < DAYS_PER_WEEK; listIndex++) {
        memberNum = cJSON_GetArraySize(array);//数组大小
        if(memberNum > OPTIONS_PER_DAY) {
            goto funcExit;
        }
        array_ = array->child;//子对象
        for(index = 0; array_ != NULL && index < OPTIONS_PER_DAY; index++) {
            snprintf(paramOut->timeSection[listIndex][index], IPC_USR_COMM_LEN, RE_HDL(array_->valuestring));
            array_ = array_->next;
        }
        array = array->next;
    }
    
    ret = CA_OK;
    
funcExit:
    if(root) {
        cJSON_Delete(root);
    }
    return ret;
}

int jsonBuildSetRecordMsg(tUsrRecord *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root, *record, *array, *array_;
    int dataLen, index;
    char msgName[IPC_USR_NAME_LEN], sessionIDStr[IPC_USR_COMM_LEN];
    int i;
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_RECORD, "[0]");
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
        record = cJSON_CreateObject();
            array = cJSON_CreateArray();
            for(index = 0; index < DAYS_PER_WEEK; index++) {
                array_ = cJSON_CreateArray();
                for(i = 0; i < OPTIONS_PER_DAY; i++) {
                    cJSON_AddItemToArray(array_, cJSON_CreateString(paramIn->mask[index][i]));
                }
                cJSON_AddItemToArray(array, array_);
            }
        cJSON_AddItemToObject(record, JSON_KEY_MASK, array);
        cJSON_AddNumberToObject(record, JSON_KEY_PACKET_LENGTH, paramIn->packetLength);
        cJSON_AddNumberToObject(record, JSON_KEY_PRE_RECORD, paramIn->preRecord);
        cJSON_AddStringToObject(record, JSON_KEY_RECORD_MODE, paramIn->recordMode);
        cJSON_AddBoolToObject(record, JSON_KEY_REDUNDANCY, paramIn->redundancy);
            array = cJSON_CreateArray();
            for(index = 0; index < DAYS_PER_WEEK; index++) {
                array_ = cJSON_CreateArray();
                for(i = 0; i < OPTIONS_PER_DAY; i++) {
                    cJSON_AddItemToArray(array_, cJSON_CreateString(paramIn->timeSection[index][i]));
                }
                cJSON_AddItemToArray(array, array_);
            }
        cJSON_AddItemToObject(record, JSON_KEY_TIME_SECTION, array);
    cJSON_AddItemToObject(root, msgName, record);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    if(root) {
        cJSON_Delete(root);
    }
    if(msg->data == NULL) {
        return 0;
    }
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_SET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonBuildGetAutoMaintainMsg(tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root;
    int dataLen;
    char msgName[IPC_USR_NAME_LEN],sessionIDStr[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_GENERAL, JSON_KEY_AUTO_MAINTAIN);
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    if(root)
        cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_GET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonParseAutoMaintainMsg(tMsg *msg, tUsrAutoMaintain *paramOut)
{
    int ret = CA_ERROR;
    cJSON *root, *autoMaintain, *item;
    int arraySize, memberNum, listIndex, index;
    char msgName[IPC_USR_NAME_LEN], msgName_[IPC_USR_NAME_LEN];

    memset(msgName, 0 ,sizeof(msgName));
    memset(msgName_, 0 ,sizeof(msgName_));

    if(!paramOut) {
        return CA_ERROR;
    }
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_GENERAL, JSON_KEY_AUTO_MAINTAIN);
    
    root = cJSON_Parse(msg->data);
    if(!root) {
        goto funcExit;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_NAME)) {
        snprintf(msgName_, IPC_USR_NAME_LEN, RE_HDL(item->valuestring));
    }
    if(strncmp(msgName_, msgName, IPC_USR_NAME_LEN) != 0) {
        goto funcExit;
    }
    autoMaintain = cJSON_GetObjectItem(root, msgName);
    if(autoMaintain == NULL) {
        goto funcExit;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_AUTO_DELETE_FILES_DAYS)) {
        paramOut->autoDeleteFilesDays = item->valueint;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_AUTO_REBOOT_DAY)) {
        snprintf(paramOut->autoRebootDay, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_AUTOREBOOT_HOUR)) {
        paramOut->autoRebootHour = item->valueint;
    }
    
    ret = CA_OK;
    
funcExit:
    if(root) {
        cJSON_Delete(root);
    }
    return ret;
}

int jsonBuildSetAutoMaintainMsg(tUsrAutoMaintain *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root, *autoMaintain;
    int dataLen, index;
    char msgName[IPC_USR_NAME_LEN], sessionIDStr[IPC_USR_COMM_LEN];
    int i;
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_GENERAL, JSON_KEY_AUTO_MAINTAIN);
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
        autoMaintain = cJSON_CreateObject();
        cJSON_AddNumberToObject(autoMaintain, JSON_KEY_AUTO_DELETE_FILES_DAYS, paramIn->autoDeleteFilesDays);
        cJSON_AddStringToObject(autoMaintain, JSON_KEY_AUTO_REBOOT_DAY, paramIn->autoRebootDay);
        cJSON_AddNumberToObject(autoMaintain, JSON_KEY_AUTOREBOOT_HOUR, paramIn->autoRebootHour);
    cJSON_AddItemToObject(root, msgName, autoMaintain);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    if(root) {
        cJSON_Delete(root);
    }
    if(msg->data == NULL) {
        return 0;
    }
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_SET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonBuildGetOnlineUpgradeMsg(tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root;
    int dataLen;
    char msgName[IPC_USR_NAME_LEN],sessionIDStr[IPC_USR_COMM_LEN];
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_NET_WORK, JSON_KEY_ONLINE_UPGRADE);
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    if(root)
        cJSON_Delete(root);
    if(msg->data == NULL)
        return 0;
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_GET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

int jsonParseOnlineUpgradeMsg(tMsg *msg, tUsrOnlineUpgrade *paramOut)
{
    int ret = CA_ERROR;
    cJSON *root, *autoMaintain, *item;
    int arraySize, memberNum, listIndex, index;
    char msgName[IPC_USR_NAME_LEN], msgName_[IPC_USR_NAME_LEN];

    memset(msgName, 0 ,sizeof(msgName));
    memset(msgName_, 0 ,sizeof(msgName_));

    if(!paramOut) {
        return CA_ERROR;
    }
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_NET_WORK, JSON_KEY_ONLINE_UPGRADE);
    
    root = cJSON_Parse(msg->data);
    if(!root) {
        goto funcExit;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_NAME)) {
        snprintf(msgName_, IPC_USR_NAME_LEN, RE_HDL(item->valuestring));
    }
    if(strncmp(msgName_, msgName, IPC_USR_NAME_LEN) != 0) {
        goto funcExit;
    }
    autoMaintain = cJSON_GetObjectItem(root, msgName);
    if(autoMaintain == NULL) {
        goto funcExit;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_AUTO_CHECK)) {
        paramOut->autoCheck = item->valueint;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_AUTO_UPGRADE_IMP)) {
        paramOut->autoUpgradeImp = item->valueint;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_ENABLE)) {
        paramOut->enable = item->valueint;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_IGNORE_ALL_VERSION)) {
        paramOut->ignoreAllVersion = item->valueint;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_IGNORE_CUR_TIME)) {
        snprintf(paramOut->ignoreCurTime, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_IGNORE_CUR_VERSION)) {
        paramOut->ignoreCurVersion = item->valueint;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_JUST_IMP_VERSION)) {
        paramOut->justImpVersion = item->valueint;
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_SERVER_ADDR)) {
        snprintf(paramOut->serverAddr, IPC_USR_COMM_LEN, RE_HDL(item->valuestring));
    }
    if(item = cJSON_GetObjectItem(root, JSON_KEY_SERVER_PORT)) {
        paramOut->serverPort = item->valueint;
    }
    
    ret = CA_OK;
    
funcExit:
    if(root) {
        cJSON_Delete(root);
    }
    return ret;
}

int jsonBuildSetOnlineUpgradeMsg(tUsrOnlineUpgrade *paramIn, tMsg **reqMsg)
{
    tMsg *msg;
    cJSON *root, *onlineUpgrade;
    int dataLen, index;
    char msgName[IPC_USR_NAME_LEN], sessionIDStr[IPC_USR_COMM_LEN];
    int i;
    
    msg = (tMsg*)malloc(sizeof(tMsg));
    if (NULL == msg)
    {
        vSotDebug(ipcJsonLogTag, "malloc error.");
        return 0;
    }
        
    memset(msg, 0, sizeof(tMsg));
    *reqMsg = msg;
    
    snprintf(msgName, IPC_USR_NAME_LEN, "%s.%s", JSON_KEY_NET_WORK, JSON_KEY_ONLINE_UPGRADE);
    snprintf(sessionIDStr, IPC_USR_COMM_LEN, "0x%08x", gSessionID);
    
    root = cJSON_CreateObject();
    
    cJSON_AddStringToObject(root, JSON_KEY_NAME,    msgName);
        onlineUpgrade = cJSON_CreateObject();
        cJSON_AddNumberToObject(onlineUpgrade, JSON_KEY_AUTO_CHECK, paramIn->autoCheck);
        cJSON_AddNumberToObject(onlineUpgrade, JSON_KEY_AUTO_UPGRADE_IMP, paramIn->autoUpgradeImp);
        cJSON_AddNumberToObject(onlineUpgrade, JSON_KEY_ENABLE, paramIn->enable);
        cJSON_AddNumberToObject(onlineUpgrade, JSON_KEY_IGNORE_ALL_VERSION, paramIn->ignoreAllVersion);
        cJSON_AddStringToObject(onlineUpgrade, JSON_KEY_IGNORE_CUR_TIME, paramIn->ignoreCurTime);
        cJSON_AddNumberToObject(onlineUpgrade, JSON_KEY_IGNORE_CUR_VERSION, paramIn->ignoreCurVersion);
        cJSON_AddNumberToObject(onlineUpgrade, JSON_KEY_JUST_IMP_VERSION, paramIn->justImpVersion);
        cJSON_AddStringToObject(onlineUpgrade, JSON_KEY_SERVER_ADDR, paramIn->serverAddr);
        cJSON_AddNumberToObject(onlineUpgrade, JSON_KEY_SERVER_PORT, paramIn->serverPort);
    cJSON_AddItemToObject(root, msgName, onlineUpgrade);
    cJSON_AddStringToObject(root, JSON_KEY_SESSION_ID, sessionIDStr);
    
    msg->data = cJSON_Print(root);
    if(root) {
        cJSON_Delete(root);
    }
    if(msg->data == NULL) {
        return 0;
    }
    
    msg->msgHead.flg = 0xff;
    msg->msgHead.version = 0;
    msg->msgHead.reserved = 0;
    msg->msgHead.sessionID = gSessionID;
    msg->msgHead.totalPacket = 0;
    msg->msgHead.curPacket = 0;
    msg->msgHead.msgId = MSG_CONFIG_SET;
    dataLen = strlen(msg->data);
    msg->msgHead.dataLen = dataLen;
    
    return (sizeof(tMsgHead) + dataLen);
}

