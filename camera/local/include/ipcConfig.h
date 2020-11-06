#ifndef __IPC_CONFIG_H__
#define __IPC_CONFIG_H__
#include "ipcUsrApi.h"
#include "cameraApi.h"
#include "cameraConfig.h"

#define IPC_UPGRADE_PORT        45678
#define IPC_UPGRADE_FILE_NAME    "ipcImage.z"

typedef enum
{
    IPC_XM,
    IPC_FANVIL,
    IPC_BRAND_MAX,
}ipcBrandType_e;

typedef enum {
    IPC_NETWORK_STATIC = 0,
    IPC_NETWORK_DHCP
}eIpcNetWorkMode;

typedef enum {
    MIN_IRCUT_MODE = -1,
    IRCUT_SYNC,
    IRCUT_AUTO,
    MAX_IRCUT_MODE
}eIpcIRCutMode;

typedef struct {
    tUsrAuthIn   account;
    tUsrDevChan  assChan;   
    #if 0
    tUsrVideoEnc videoSet;    
    tUsrVideoCap videoCap;        
    tUsrOSD      OSD;
    #endif
} IPC_CONFIG_DATA_T;

typedef enum {
    MIN_IRCUT_DN_MODE = -1,
    IRCUT_AUTO_DN_MODE,
    IRCUT_DAY_DN_MODE,
    IRCUT_NIGHT_DN_MODE,
    MAX_IRCUT_DN_MODE
}eIpcDayNightMode;

typedef enum {
    IPC_NET_CONF_NEED_CHANGE = 0,
    IPC_NET_CONF_CHECK_OK
} eIPC_NET_CONF_CHECK_RESULT;

typedef enum {
    IPC_BUILT_OUT = 0,
    IPC_BUILT_IN,
    IPC_BUILT_BOTH,
}eIpcLinkMode;

typedef enum {
    IPC_CONNECT_EXTERNAL = 0,
    IPC_CONNECT_LOCAL,
}eIpcConnectMode;

typedef enum
{
    IPC_CFG_ALL = 1,
    IPC_CFG_ENC,    
    IPC_CFG_CAP,
    IPC_CFG_STREAM,
    IPC_CFG_TIME,
    IPC_CFG_REBOOT,
    IPC_CFG_CHANGE_DEFAULT,
    IPC_CFG_OSD,
    IPC_CFG_ONLINE_UPGRADE,
    IPC_CFG_RESET,
    IPC_CFG_MAX,
}ipcCfgType_e;

typedef enum
{
    AUTO_ADAPT = 0,
    QUALITY,
    FLUENCY,
    TRANSMISSION,
    TRANSFER_PLAN_MAX,
}ipcTransferPlan_e;

typedef enum {
    LAN_MODE_BRIDGE,
    LAN_MODE_ROUTE,
}ipcLanMode_e;

void ipcPowerSet(int value);
void loadIpCameraDefaultConfig();
int ipcSearchDevice();
int ipcSetTime();
int ipcRebootCmd();
int ipcWriteAllConfig();
int ipcWriteEncodeConfig();
int ipcWriteCaptureConfig();
int ipcWriteOSDConfig();
int ipcGetRequestUrl(int streamId, char *url);

#endif


