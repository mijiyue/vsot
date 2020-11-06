#ifndef __IPC_MSG_HANDLER_FANVIL_H__
#define __IPC_MSG_HANDLER_FANVIL_H__

#define MSG_MAX_LENGTH      4096

typedef enum {
    IPC_MSG_NONE,
    IPC_MSG_WIDGET,
    IPC_MSG_ENC,
    IPC_MSG_CAP,
    IPC_MSG_REBOOT,
    IPC_MSG_RESET,
    IPC_MSG_TIME,
    IPC_MSG_ONLINE_UPGRADE,
    IPC_MSG_MAX,
}eIpcMsgType;

/****************雄迈摄像头************************************************/
eUsrRetCode ipcSearchHdler_Fanvil(void *paramOut_);
eUsrRetCode ipcSearchSetIpHdler_Fanvil(void *paramIn_);;
eUsrRetCode ipcSetVideoEncHdler_Fanvil(void *paramIn_, int msTimeout);
eUsrRetCode ipcSetVideoCapHdler_Fanvil(void *paramIn_, int msTimeout);
eUsrRetCode ipcSetVideoWidgetHdler_Fanvil(void *paramIn_, int msTimeout);
eUsrRetCode ipcSetTimeHdler_Fanvil(void *paramIn_, int msTimeout);
eUsrRetCode ipcRebootHdler_Fanvil(int msTimeout);
eUsrRetCode ipcResetHdler_Fanvil(int msTimeout);
eUsrRetCode ipcOnlineUpgradeHdler_Fanvil(void *paramIn_, int msTimeout);

#endif


