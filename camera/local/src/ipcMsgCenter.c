#include "ipcInternal.h"
#include "ipcConfig.h"
static eUsrRetCode (*pIpcSearchChanInitHdler)(void *);
static eUsrRetCode (*pIpcAssChanInitHdler)(void *);
static eUsrRetCode (*pIpcSearchHdler)(void *);
static eUsrRetCode (*pIpcSearchSetIpHdler)(void *);
static eUsrRetCode (*pIpcLoginHdler)(void *,void *, int);
static eUsrRetCode (*pIpcLogoutHdler)(int);
static eUsrRetCode (*pIpcGetVedioEncHdler)(void *, int);
static eUsrRetCode (*pIpcSetVedioEncHdler)(void *, int);
static eUsrRetCode (*pIpcGetVedioCapHdler)(void *, int);
static eUsrRetCode (*pIpcSetVedioCapHdler)(void *, int);
static eUsrRetCode (*pIpcSetDayNightModeHdler)(void *, int);
static eUsrRetCode (*pIpcGetOSDHdler)(void *, int);
static eUsrRetCode (*pIpcSetOSDHdler)(void *, int);
static eUsrRetCode (*pIpcGetNetConfHdler)(void *);
static eUsrRetCode (*pIpcSetNetConfHdler)(void *);
static eUsrRetCode (*pIpcGetMediaStreamHdler)(void *, int);
static eUsrRetCode (*pIpcSetMediaStreamHdler)(void*, int);
static eUsrRetCode (*pIpcSetTimeHdler)(void *, int);
static eUsrRetCode (*pIpcRebootHdler)(int);
static eUsrRetCode (*pIpcResetHdler)(int);
static eUsrRetCode (*pIpcGetRecordHdler)(void *, int);
static eUsrRetCode (*pIpcSetRecordHdler)(void *, int);
static eUsrRetCode (*pIpcGetAutoMaintainHdler)(void *, int);
static eUsrRetCode (*pIpcSetAutoMaintainHdler)(void *, int);
static eUsrRetCode (*pIpcGetOnlineUpgradeHdler)(void *, int);
static eUsrRetCode (*pIpcSetOnlineUpgradeHdler)(void *, int);

int ipcMsgCenterInit()
{
    int ipcBrand = ipcCurBrandGet();
    
    switch(ipcBrand)
    {
        case IPC_XM:
        {
            pIpcSearchChanInitHdler = ipcUsrSearChanInitHdler;
            pIpcAssChanInitHdler    = ipcUsrAssChanInitHdler;
            pIpcSearchHdler         = ipcSearchHdler_XM;
            pIpcSearchSetIpHdler    = ipcSearchSetIpHdler_XM;
            pIpcLoginHdler          = ipcLoginHdler_XM;
            pIpcLogoutHdler         = ipcLogoutHdler_XM;
            pIpcGetVedioEncHdler    = NULL;
            pIpcSetVedioEncHdler    = ipcSetVideoEncHdler_XM;
            pIpcGetVedioCapHdler    = NULL;
            pIpcSetVedioCapHdler    = ipcSetVideoCapHdler_XM;
            pIpcSetDayNightModeHdler= NULL;
            pIpcGetOSDHdler         = ipcGetVideoWidgetHdler_XM;
            pIpcSetOSDHdler         = ipcSetVideoWidgetHdler_XM;
            pIpcGetNetConfHdler     = NULL;
            pIpcSetNetConfHdler     = NULL;
            pIpcGetMediaStreamHdler = NULL;
            pIpcSetMediaStreamHdler = NULL;
            pIpcSetTimeHdler        = ipcSetTimeHdler_XM;
            pIpcRebootHdler         = ipcRebootHdler_XM;
            pIpcResetHdler          = NULL;
            pIpcGetRecordHdler      = ipcGetRecordHdler_XM;
            pIpcSetRecordHdler      = ipcSetRecordHdler_XM;
            pIpcGetAutoMaintainHdler= ipcGetAutoMaintainHdler_XM;
            pIpcSetAutoMaintainHdler= ipcSetAutoMaintainHdler_XM;
            pIpcGetOnlineUpgradeHdler= ipcGetOnlineUpgradeHdler_XM;
            pIpcSetOnlineUpgradeHdler= ipcSetOnlineUpgradeHdler_XM;
            break;
        }
        case IPC_FANVIL:
        {
            pIpcSearchChanInitHdler = ipcUsrSearChanInitHdler;
            pIpcAssChanInitHdler    = ipcUsrAssChanInitHdler;
            pIpcSearchHdler         = ipcSearchHdler_Fanvil;
            pIpcSearchSetIpHdler    = ipcSearchSetIpHdler_Fanvil;
            pIpcLoginHdler          = NULL;
            pIpcLogoutHdler         = NULL;
            pIpcGetVedioEncHdler    = NULL;
            pIpcSetVedioEncHdler    = ipcSetVideoEncHdler_Fanvil;
            pIpcGetVedioCapHdler    = NULL;
            pIpcSetVedioCapHdler    = ipcSetVideoCapHdler_Fanvil;
            pIpcSetDayNightModeHdler= NULL;
            pIpcGetOSDHdler         = NULL;
            pIpcSetOSDHdler         = ipcSetVideoWidgetHdler_Fanvil;
            pIpcGetNetConfHdler     = NULL;
            pIpcSetNetConfHdler     = NULL;
            pIpcGetMediaStreamHdler = NULL;
            pIpcSetMediaStreamHdler = NULL;
            pIpcSetTimeHdler        = ipcSetTimeHdler_Fanvil;
            pIpcRebootHdler         = ipcRebootHdler_Fanvil;
            pIpcResetHdler          = ipcResetHdler_Fanvil;
            pIpcGetRecordHdler      = NULL;
            pIpcSetRecordHdler      = NULL;
            pIpcGetAutoMaintainHdler= NULL;
            pIpcSetAutoMaintainHdler= NULL;
            pIpcGetOnlineUpgradeHdler= NULL;
            pIpcSetOnlineUpgradeHdler= ipcOnlineUpgradeHdler_Fanvil;
            break;
        }
        default:
            break;
    }
}

eUsrRetCode ipcUsrCmdHdler(eUsrCmd usrCmd, void *paramIn, void *paramOut, int msTimeout)
{
    int ret = USR_PARAM_ERROR;
    
    if(usrCmd <= MIN_USR_CMD_TYPE || usrCmd >= MAX_USR_CMD_TYPE)
        return USR_PARAM_ERROR;
    
    switch(usrCmd) {
        case USR_CMD_ASS_CHAN_INIT: {
            if(pIpcAssChanInitHdler) {
                ret = pIpcAssChanInitHdler(paramIn);
            }
            break;
        }
        case USR_CMD_SEAR_CHAN_INIT: {
            if(pIpcSearchChanInitHdler) {
                ret = pIpcSearchChanInitHdler(paramIn);
            }
            break;
        }
        case USR_CMD_SEARCH: {
            if(pIpcSearchHdler) {
                ret = pIpcSearchHdler(paramOut);
            }
            break;
        }
        case USR_CMD_SEARCH_SET_IP: {
            if(pIpcSearchSetIpHdler) {
                ret = pIpcSearchSetIpHdler(paramIn);
            }
            break;
        }
        case USR_CMD_LOGIN: {
            if(pIpcLoginHdler) {
                ret = pIpcLoginHdler(paramIn,paramOut,msTimeout);
            }
            break;
        }
        case USR_CMD_LOGOUT: {
            if(pIpcLogoutHdler) {
                ret = pIpcLogoutHdler(msTimeout);
            }
            break;
        }
        case USR_CMD_VEDIO_ENC_SET: {
            if(pIpcSetVedioEncHdler) {
                ret = pIpcSetVedioEncHdler(paramIn,msTimeout);
            }
            break;
        }
        case USR_CMD_VEDIO_ENC_GET: {
            if(pIpcGetVedioEncHdler) {
                ret = pIpcGetVedioEncHdler(paramOut,msTimeout);
            }
            break;
        }
        case USR_CMD_VEDIO_CAP_SET: {
            if(pIpcSetVedioCapHdler) {
                ret = pIpcSetVedioCapHdler(paramIn,msTimeout);
            }
            break;
        }
        case USR_CMD_VEDIO_CAP_GET: {
            if(pIpcGetVedioCapHdler) {
                ret = pIpcGetVedioCapHdler(paramOut,msTimeout);
            }
            break;
        }
        case USR_CMD_VEDIO_CAP_DNMODE_SET: {
            if(pIpcSetDayNightModeHdler) {
                ret = pIpcSetDayNightModeHdler(paramIn,msTimeout);
            }
            break;
        }
        case USR_CMD_OSD_GET: {
            if(pIpcGetOSDHdler) {
                ret = pIpcGetOSDHdler(paramOut,msTimeout);
            }
            break;
        }
        case USR_CMD_OSD_SET: {
            if(pIpcSetOSDHdler) {
                ret = pIpcSetOSDHdler(paramIn,msTimeout);
            }
            break;
        }
        case USR_CMD_DEV_NET_CONF_SET: {
            if(pIpcSetNetConfHdler) {
                ret = pIpcSetNetConfHdler(paramIn);
            }
            break;
        }
        case USR_CMD_DEV_NET_CONF_GET: {
            if(pIpcGetNetConfHdler) {
                ret = pIpcGetNetConfHdler(paramOut);
            }
            break;
        }
        case USR_CMD_MEDIA_STREAM_SET: {
            if(pIpcSetMediaStreamHdler) {
                ret = pIpcSetMediaStreamHdler(paramIn,msTimeout);
            }
            break;
        }
        case USR_CMD_MEDIA_STREAM_GET: {
            if(pIpcGetMediaStreamHdler) {
                ret = pIpcGetMediaStreamHdler(paramOut,msTimeout);
            }
            break;
        }
        case USR_CMD_TIME_SET: {
            if(pIpcSetTimeHdler) {
                ret = pIpcSetTimeHdler(paramIn,msTimeout);
            }
            break;
        }
        case USR_CMD_REBOOT: {
            if(pIpcRebootHdler) {
                ret = pIpcRebootHdler(msTimeout);
            }
            break;
        }
        case USR_CMD_RESET: {
            if(pIpcResetHdler) {
                ret = pIpcResetHdler(msTimeout);
            }
            break;
        }
        case USR_CMD_RECORD_GET: {
            if(pIpcGetRecordHdler) {
                ret = pIpcGetRecordHdler(paramOut,msTimeout);
            }
            break;
        }
        case USR_CMD_RECORD_SET: {
            if(pIpcSetRecordHdler) {
                ret = pIpcSetRecordHdler(paramIn,msTimeout);
            }
            break;
        }
        case USR_CMD_AUTO_MAINTAIN_GET: {
            if(pIpcGetAutoMaintainHdler) {
                ret = pIpcGetAutoMaintainHdler(paramOut,msTimeout);
            }
            break;
        }
        case USR_CMD_AUTO_MAINTAIN_SET: {
            if(pIpcSetAutoMaintainHdler) {
                ret = pIpcSetAutoMaintainHdler(paramIn,msTimeout);
            }
            break;
        }
        case USR_CMD_ONLINE_UPGRADE_GET: {
            if(pIpcGetOnlineUpgradeHdler) {
                ret = pIpcGetOnlineUpgradeHdler(paramOut,msTimeout);
            }
            break;
        }
        case USR_CMD_ONLINE_UPGRADE_SET: {
            if(pIpcSetOnlineUpgradeHdler) {
                ret = pIpcSetOnlineUpgradeHdler(paramIn,msTimeout);
            }
            break;
        }
        default: {
            ret = USR_PARAM_ERROR;
            break;
        }
    }
    return ret;
}

eUsrRetCode ipcUsrAssChanInitHdler(void *paramIn_)
{
    tUsrDevChan *paramIn;
    
    if(!paramIn_) return USR_PARAM_ERROR;
    
    paramIn = (tUsrDevChan *)paramIn_;
    if(ipcReqSocketInit(paramIn->ip,paramIn->port) != SOCK_OK)
        return USR_ASS_INIT_ERROR;
        
    return USR_MSG_OK;
}
eUsrRetCode ipcUsrSearChanInitHdler(void *paramIn_)
{
    tUsrSchChan *paramIn;
        
    if(!paramIn_) return USR_PARAM_ERROR;
    
    paramIn = (tUsrSchChan *)paramIn_;
    if(ipcIPSSendSockInit(paramIn->src.ip, paramIn->dst.ip,paramIn->dst.port) != SOCK_OK)
        return USR_SEAR_INIT_ERROR;
    if(ipcIPSRecvSockInit(paramIn->src.port) != SOCK_OK)
        return USR_SEAR_INIT_ERROR;
        
    return USR_MSG_OK;        
}


