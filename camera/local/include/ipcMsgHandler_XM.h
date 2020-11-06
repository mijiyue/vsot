#ifndef __IPC_MSG_HANDLER_XM_H__
#define __IPC_MSG_HANDLER_XM_H__




/****************雄迈摄像头************************************************/
typedef enum {
    MSG_LOGIN_REQ           = 999,
    MSG_LOGIN_RSP,
    MSG_LOGOUT_REQ,
    MSG_LOGOUT_RSP,
    MSG_FORCE_LOGOUT_REQ,
    MSG_FORCE_LOGOUT_RSP,
    MSG_KEEP_ALIVE_REQ,
    MSG_KEEP_ALIVE_RSP,

    MSG_SYSINFO_REQ         = 1020,
    MSG_SYSINFO_RSP,

    MSG_CONFIG_SET          = 1040,
    MSG_CONFIG_SET_RSP,
    MSG_CONFIG_GET,
    MSG_CONFIG_GET_RSP,
    MSG_DEFAULT_CONFIG_GET,
    MSG_DEFAULT_CONFIG_GET_RSP,
    MSG_CONFIG_CHANNELTILE_SET,
    MSG_CONFIG_CHANNELTILE_SET_RSP,
    MSG_CONFIG_CHANNELTILE_GET,
    MSG_CONFIG_CHANNELTILE_GET_RSP,
    MSG_CONFIG_CHANNELTILE_DOT_SET,
    MSG_CONFIG_CHANNELTILE_DOT_SET_RSP,

    MONITOR_REQ             = 1410,
    MONITOR_RSP,
    MONITOR_DATA,
    MONITOR_CLAIM,
    MONITOR_CLAIM_RSP,
    
    SYSMANAGER_REQ          =1450,          /*系统管理请求*/
    SYSMANAGER_RSP,                         /*系统管理请求响应*/
    TIMEQUERY_REQ,                          /*获取PU系统时间*/
    TIMEQUERY_RSP,                          /*获取PU系统时间响应*/

    MSG_SEARCH_REQ          = 1530,
    MSG_SEARCH_RSP,
    MSG_IP_SET_REQ,
    MSG_IP_SET_RSP,

    MSG_SET_OSD_INFO_REQ    = 1654,
    MSG_SET_OSD_INFO_RSP
}eMsgId;

typedef struct {
    unsigned char   flg;
    unsigned char   version;
    unsigned short  reserved;
    unsigned int    sessionID;
    unsigned int    sequenceNum;
    unsigned char   totalPacket;
    unsigned char   curPacket;
    unsigned short  msgId;
    unsigned int    dataLen;
}tMsgHead;

typedef struct {
    tMsgHead    msgHead;
    char        *data;
}tMsg;

/****************雄迈摄像头************************************************/
eUsrRetCode ipcSearchHdler_XM(void *paramOut_);
eUsrRetCode ipcSearchSetIpHdler_XM(void *paramIn_);
eUsrRetCode ipcLoginHdler_XM(void *paramIn_, void *paramOut_, int msTimeout);
eUsrRetCode ipcLogoutHdler_XM(int msTimeout);
eUsrRetCode ipcSetVideoEncHdler_XM(void *paramIn_, int msTimeout);
eUsrRetCode ipcSetVideoCapHdler_XM(void *paramIn_, int msTimeout);
eUsrRetCode ipcGetVideoWidgetHdler_XM(void *paramOut_, int msTimeout);
eUsrRetCode ipcSetVideoWidgetHdler_XM(void *paramIn_, int msTimeout);
eUsrRetCode ipcSetTimeHdler_XM(void *paramIn_, int msTimeout);
eUsrRetCode ipcRebootHdler_XM(int msTimeout);
eUsrRetCode ipcGetRecordHdler_XM(void *paramOut_, int msTimeout);
eUsrRetCode ipcSetRecordHdler_XM(void *paramIn_, int msTimeout);
eUsrRetCode ipcGetAutoMaintainHdler_XM(void *paramOut_, int msTimeout);
eUsrRetCode ipcSetAutoMaintainHdler_XM(void *paramIn_, int msTimeout);
eUsrRetCode ipcGetOnlineUpgradeHdler_XM(void *paramOut_, int msTimeout);
eUsrRetCode ipcSetOnlineUpgradeHdler_XM(void *paramIn_, int msTimeout);

#endif


