#include "ipcInternal.h"

int ipcUsrAssChannelInit(char * ip, int port)
{
    tUsrDevChan tParamIn;
    
    memset(&tParamIn,0,sizeof(tUsrDevChan));  
    snprintf(tParamIn.ip,IPC_USR_COMM_LEN,"%s",ip);
    tParamIn.port = port;   
    return ipcUsrCmdHdler(USR_CMD_ASS_CHAN_INIT,&tParamIn,NULL,-1);       
}

int ipcUsrSearChannelInit(char * srcIp, int srcPort, char * dstIp, int dstPort)
{
    tUsrSchChan tParamIn;
    
    memset(&tParamIn,0,sizeof(tUsrDevChan));
    snprintf(tParamIn.src.ip,IPC_USR_COMM_LEN,"%s",srcIp);
    tParamIn.src.port = srcPort;
    snprintf(tParamIn.dst.ip,IPC_USR_COMM_LEN,"%s",dstIp);
    tParamIn.dst.port = dstPort;
    return ipcUsrCmdHdler(USR_CMD_SEAR_CHAN_INIT,&tParamIn,NULL,-1);       
}

int ipcUsrLogin(void * tParamIn, void * tParamOut, int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_LOGIN, tParamIn, tParamOut, msTimeout);
}

int ipcUsrLogout(int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_LOGOUT, NULL, NULL, msTimeout);
}

int ipcUsrVideoEncSet(void * videoParam, int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_VEDIO_ENC_SET,videoParam,NULL,msTimeout);
}

int ipcUsrVideoEncGet(void * videoParam, int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_VEDIO_ENC_GET,NULL,videoParam,msTimeout);
}

int ipcUsrVideoCapSet(void * capParam, int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_VEDIO_CAP_SET,capParam,NULL,msTimeout);
}

int ipcUsrVideoCapGet(void * capParam, int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_VEDIO_CAP_GET,NULL,capParam,msTimeout);
}

int ipcUsrSearchDevSetNetConf(void * capParam)
{
    return ipcUsrCmdHdler(USR_CMD_SEARCH_SET_IP,capParam,NULL,-1);
}

int ipcUsrSearchDevGetNetConf(void * capParam)
{
    return ipcUsrCmdHdler(USR_CMD_SEARCH,NULL,capParam,-1);
}

int ipcUsrVideoCapDNModeSet(void * capParam, int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_VEDIO_CAP_DNMODE_SET,capParam,NULL,msTimeout);
}

int ipcUsrMediaStreamSet(void* param, int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_MEDIA_STREAM_SET, param, NULL, msTimeout);
}
int ipcUsrMediaStreamGet(void * param, int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_MEDIA_STREAM_GET, NULL, param, msTimeout);
}

int ipcUsrTimeSet(void* param, int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_TIME_SET, param, NULL, msTimeout);
}

int ipcUsrReboot(int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_REBOOT, NULL, NULL, msTimeout);
}

int ipcUsrReset(int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_RESET, NULL, NULL, msTimeout);
}

int ipcUsrOSDSet(void * paramIn, int msTimeout)
{
    int ret;
    int ipcBrand = ipcCurBrandGet();

    if(ipcBrand == IPC_XM) {
        tUsrVideoWidget videoWidget;
        vSotCameraConfig_t *cameraConfig = NULL;
        
        if(!paramIn) {
            return USR_MSG_ERROR;
        }
        
        cameraConfig = (vSotCameraConfig_t *)paramIn;
        
        ret = ipcUsrCmdHdler(USR_CMD_OSD_GET,NULL,&videoWidget,msTimeout);
        if(ret != USR_MSG_OK)
        {
            return ret;
        }

        if(cameraConfig[0].osdTime) {
            videoWidget.timeAttribute.encodeBlend = 1;
            videoWidget.timeAttribute.previewBlend = 1;
        }
        else {
            videoWidget.timeAttribute.encodeBlend = 0;
            videoWidget.timeAttribute.previewBlend = 0;
        }

        if(cameraConfig[0].osdText) {
            videoWidget.channelAttribute.encodeBlend = 1;
            videoWidget.channelAttribute.previewBlend = 1;
            snprintf(videoWidget.channelTitle, IPC_USR_OSD_TITLE_LEN, "%s", cameraConfig[0].osdTestInfo);
        }
        else {
            videoWidget.channelAttribute.encodeBlend = 0;
            videoWidget.channelAttribute.previewBlend = 0;
            snprintf(videoWidget.channelTitle, IPC_USR_OSD_TITLE_LEN, "");
        }

        ret = ipcUsrCmdHdler(USR_CMD_OSD_SET,&videoWidget,NULL,msTimeout);
        if(ret != USR_MSG_OK)
            return ret;
    }
    else if(ipcBrand == IPC_FANVIL) {
        ret = ipcUsrCmdHdler(USR_CMD_OSD_SET,paramIn,NULL,msTimeout);
        if(ret != USR_MSG_OK)
            return ret;
    }
    
    return USR_MSG_OK;
}

int ipcUsrRecordDisable()
{
    int ret;
    tUsrRecord recordCfg;
    int ipcBrand = ipcCurBrandGet();

    memset(&recordCfg, 0, sizeof(tUsrRecord));

    if(ipcBrand == IPC_XM) {
        ret = ipcUsrCmdHdler(USR_CMD_RECORD_GET,NULL,&recordCfg,300);
        if(ret != USR_MSG_OK) {
            return ret;
        }
        snprintf(recordCfg.recordMode, IPC_USR_COMM_LEN, "ClosedRecord");
        ret = ipcUsrCmdHdler(USR_CMD_RECORD_SET,&recordCfg,NULL,300);
        if(ret != USR_MSG_OK) {
            return ret;
        }
    }
    
    return USR_MSG_OK;
}

int ipcUsrAutoMaintainDisable()
{
    int ret;
    tUsrAutoMaintain autoMaintainCfg;
    int ipcBrand = ipcCurBrandGet();

    memset(&autoMaintainCfg, 0, sizeof(tUsrAutoMaintain));

    if(ipcBrand == IPC_XM) {
        ret = ipcUsrCmdHdler(USR_CMD_AUTO_MAINTAIN_GET,NULL,&autoMaintainCfg,300);
        if(ret != USR_MSG_OK) {
            return ret;
        }
        snprintf(autoMaintainCfg.autoRebootDay, IPC_USR_COMM_LEN, "Never");
        ret = ipcUsrCmdHdler(USR_CMD_AUTO_MAINTAIN_SET,&autoMaintainCfg,NULL,300);
        if(ret != USR_MSG_OK) {
            return ret;
        }
    }
    
    return USR_MSG_OK;
}

int ipcUsrOnlineUpgradeDisable()
{
    int ret;
    tUsrOnlineUpgrade onlineUpgradeCfg;
    int ipcBrand = ipcCurBrandGet();

    memset(&onlineUpgradeCfg, 0, sizeof(tUsrOnlineUpgrade));

    if(ipcBrand == IPC_XM) {
        ret = ipcUsrCmdHdler(USR_CMD_ONLINE_UPGRADE_GET,NULL,&onlineUpgradeCfg,300);
        if(ret != USR_MSG_OK) {
            return ret;
        }
        onlineUpgradeCfg.autoCheck = 0;
        ret = ipcUsrCmdHdler(USR_CMD_ONLINE_UPGRADE_SET,&onlineUpgradeCfg,NULL,300);
        if(ret != USR_MSG_OK) {
            return ret;
        }
    }
    
    return USR_MSG_OK;
}

int ipcUsrOnlineUpgrade(void * paramIn, int msTimeout)
{
    return ipcUsrCmdHdler(USR_CMD_ONLINE_UPGRADE_SET, paramIn, NULL, msTimeout);
}


