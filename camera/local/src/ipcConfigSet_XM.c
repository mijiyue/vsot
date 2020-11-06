#include "ipcInternal.h"
#include "ipcConfig.h"
#include "nmApi.h"
#include "logApi.h"

static char *ipcXmLogTag = "ipc.xm";

extern IPC_CONFIG_DATA_T ipcConfData;

static void ipcEncConfigConvert(imVideoStreamConfigData_t *src, tUsrVideoEnc *dst)
{
    if (src==NULL || dst==NULL)
    {
        return ;
    }
    
    /*profile*/
    dst->encProfile = src[0].profile;

    /*resolution*/
    uStrSafeCopy(dst->firVideoEnc.resolution, IPC_USR_COMM_LEN, "720P");
    if (src[1].resolution == MM_VIDEO_RESOLUTION_4CIF)
    {
        uStrSafeCopy(dst->secVideoEnc.resolution, IPC_USR_COMM_LEN, "D1");
    }
    else
    {
        uStrSafeCopy(dst->secVideoEnc.resolution, IPC_USR_COMM_LEN, "CIF");
    }

    /*format*/
    uStrSafeCopy(dst->firVideoEnc.encodeFmt, IPC_USR_COMM_LEN, "H.264");
    uStrSafeCopy(dst->secVideoEnc.encodeFmt, IPC_USR_COMM_LEN, "H.264");

    /*bitrate control*/
    if (src[0].bitrateControl == IM_VIDEO_BITRATE_CONTROL_VBR)
    {
        uStrSafeCopy(dst->firVideoEnc.bitRateCtrl, IPC_USR_COMM_LEN, "VBR");
    }
    else
    {
        uStrSafeCopy(dst->firVideoEnc.bitRateCtrl, IPC_USR_COMM_LEN, "CBR");
    }
    
    if (src[1].bitrateControl == IM_VIDEO_BITRATE_CONTROL_VBR)
    {
        uStrSafeCopy(dst->secVideoEnc.bitRateCtrl, IPC_USR_COMM_LEN, "VBR");
    }
    else
    {
        uStrSafeCopy(dst->secVideoEnc.bitRateCtrl, IPC_USR_COMM_LEN, "CBR");
    }

    /*initquant*/
    dst->firVideoEnc.initquant = (src[0].IInterval/src[0].frameRate);
    dst->secVideoEnc.initquant = (src[1].IInterval/src[1].frameRate);

    /*bitrate*/
    dst->firVideoEnc.bitRate = src[0].bitRate/1000;
    dst->secVideoEnc.bitRate = src[1].bitRate/1000;

    /*frameRate*/
    dst->firVideoEnc.frameRate = src[0].frameRate;
    dst->secVideoEnc.frameRate = src[1].frameRate;

    dst->firVideoEnc.enable = 1;
    dst->secVideoEnc.enable = 1;

    dst->firVideoEnc.quality = 3;
    dst->secVideoEnc.quality = 3;
}

static ipcCapConfigConvert(vSotCameraConfig_t *src, tUsrVideoCap *dst)
{
    dst->whiteBalance=0;
    dst->hFlip=0;
    dst->vFlip=0;
    dst->ircutMode=1;
    dst->ircutSwap=0;
    dst->ircutDNMode = IRCUT_AUTO_DN_MODE;
    dst->antiFlicker=0;
    dst->DNCThres=29;      /*ircut Day Night mode Change Threshold*/
    dst->BLComp=0;         /*BackLight Compensation*/
    dst->autoFillSensi=5;  /*auto fill sensitivity*/
    dst->elecLevel=50;
    dst->dwdrEnable=1;
    dst->dwdrUpperLimit=30;
}

static int ipcNetConfCheck_XM(tUsrNetComm_XM netComm)
{
    uint32_t lanIp,lanMask,ipcIp,ipcMask,expectIp,nIp;
    int ret = IPC_NET_CONF_CHECK_OK;

    lanIp = ipcLanGet(&lanMask);
    sscanf(netComm.hostIP, "0x%x", &ipcIp);
    sscanf(netComm.submask, "0x%x", &ipcMask);

    nIp = htonl(lanIp);
    if((nIp & 0x000000ff) > 200) {
        nIp -= 1;
    }
    else {
        nIp += 1;
    }
    expectIp = ntohl(nIp);
    
    if(ipcMask != lanMask || ipcIp != expectIp)
    {/*ip camera net config need to change*/
        ret = IPC_NET_CONF_NEED_CHANGE;
    }
    
    return ret;
}

static void ipcGetNewDevNetConf(tUsrNetComm_XM *netComm)
{
    uint32_t lanIp,lanMask,newIpcIp,nIp;
    struct in_addr newIp,newMask,gateway;
    char newIpStr[50],newMaskStr[50],gatewayStr[50];
    char dvrMacStr[IPC_USR_COMM_LEN];
    
    lanIp = ipcLanGet(&lanMask);
    nIp = htonl(lanIp);
    if((nIp & 0x000000ff) > 200) {
        nIp -= 1;
    }
    else {
        nIp += 1;
    }
    newIpcIp = ntohl(nIp);
    
    memset(dvrMacStr, 0, sizeof(dvrMacStr));
    nmGetMacAddress(dvrMacStr, NM_MAC_ADDR_CHAR_WITH_COLON);
    snprintf(netComm->dvrMac, IPC_USR_COMM_LEN, dvrMacStr);
    snprintf(netComm->hostIP, IPC_USR_COMM_LEN, "0x%08x", newIpcIp);
    snprintf(netComm->submask, IPC_USR_COMM_LEN, "0x%08x", lanMask);
    snprintf(netComm->gateWay, IPC_USR_COMM_LEN, "0x%08x", lanIp);
    netComm->encryptType = 1;
    netComm->monMode = 2;
    netComm->transferPlan = TRANSMISSION;
    snprintf(netComm->userName, IPC_USR_COMM_LEN, ipcConfData.account.username);
    snprintf(netComm->passWord, IPC_USR_COMM_LEN, ipcConfData.account.password);
}

int ipcSearchDevice_XM()
{
    tUsrNetComm_XM netComm;
    uint32_t ipcIp;
    struct in_addr ipAddr;
    char ipStr[50];
    int ret = USR_MSG_ERROR;

    ipAddr.s_addr = ipcLanGet(NULL);
    memset(ipStr, 0, sizeof(ipStr));
    inet_ntoa_b(ipAddr,ipStr);
    if(ipcUsrSearChannelInit(ipStr,IPC_SEARCH_RES_PORT_XM,IPC_SEARCH_ADDR,IPC_SEARCH_REQ_PORT_XM) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_SEAR_INIT_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrSearchDevGetNetConf((void *)&netComm) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s search fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }

    if(ipcNetConfCheck_XM(netComm) == IPC_NET_CONF_NEED_CHANGE)
    {
        logInfo(ipcXmLogTag, "%s need change ip", __FUNCTION__);
        /*ip camera net config need to change*/
        ipcGetNewDevNetConf(&netComm);
        if(ipcUsrSearchDevSetNetConf((void *)&netComm) != USR_MSG_OK) {
            ret = USR_MSG_ERROR;
            goto fucExit;
        }
    }
    
    sscanf(netComm.hostIP, "0x%x", &ipcIp);
    ipAddr.s_addr = ipcIp;
    inet_ntoa_b(ipAddr,ipStr);
    snprintf(ipcConfData.assChan.ip, IPC_USR_COMM_LEN, "%s", ipStr);
    ipcConfData.assChan.port = netComm.tcpPort;
    snprintf(ipcConfData.assChan.mac, IPC_USR_COMM_LEN, "%s", netComm.mac);
    snprintf(ipcConfData.assChan.version, IPC_USR_COMM_LEN, "%s", netComm.version);
    ret = USR_MSG_OK;
    
fucExit:
    ipcSearchSocketClose();
    return ret;
}

int ipcWriteAllConfig_XM()
{
    tUsrAuthOut tOut;
    tUsrVideoEnc vdioEnc;
    tIpcVideoEnc *tmpVideoEnc;
    tUsrVideoCap videoCap;
    int ret = USR_MSG_OK;
    vSotCameraConfig_t *cameraConfig = NULL;
    imVideoStreamConfigData_t *streamConfig = NULL;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {   
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrLogin((void *)&ipcConfData.account,(void *)&tOut,300) != USR_MSG_OK)  {   
        logInfo(ipcXmLogTag, "%s login fail", __FUNCTION__);
        ret = USR_AUTH_ERROR;
        goto fucExit;
    }

    streamConfig = imVideoStreamConfigGet();
    ipcEncConfigConvert(streamConfig, &vdioEnc);
    if(ipcUsrVideoEncSet((void *)&vdioEnc,300) != USR_MSG_OK)  {    
        logInfo(ipcXmLogTag, "%s enc set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    cameraConfig = imCameraConfigGet();
    ipcCapConfigConvert(cameraConfig, &videoCap);
    if(ipcUsrVideoCapSet((void *)&videoCap,300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s cap set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrLogout(300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s logout fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcWriteEncodeConfig_XM()
{
    tUsrAuthOut tOut;
    tUsrDevChan paramIn;
    int ret = USR_MSG_OK;
    imVideoStreamConfigData_t *streamConfig = NULL;
    tUsrVideoEnc vdioEnc;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip, ipcConfData.assChan.port) != USR_MSG_OK) {   
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrLogin((void *)&ipcConfData.account, (void *)&tOut, 300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s login fail", __FUNCTION__);
        ret = USR_AUTH_ERROR;
        goto fucExit;
    }

    streamConfig = imVideoStreamConfigGet();
    ipcEncConfigConvert(streamConfig, &vdioEnc);
    if(ipcUsrVideoEncSet((void *)&vdioEnc, 300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrLogout(300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s logout fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcWriteCaptureConfig_XM()
{
    tUsrAuthOut tOut;
    tUsrDevChan paramIn;
    int ret = USR_MSG_OK;
    vSotCameraConfig_t *cameraConfig = NULL;
    tUsrVideoCap videoCap;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip, ipcConfData.assChan.port) != USR_MSG_OK) {   
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    if(ipcUsrLogin((void *)&ipcConfData.account, (void *)&tOut, 300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s login fail", __FUNCTION__);
        ret = USR_AUTH_ERROR;
        goto fucExit;
    }

    cameraConfig = imCameraConfigGet();
    ipcCapConfigConvert(cameraConfig, &videoCap);
    if(ipcUsrVideoCapSet((void *)&videoCap, 300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    if(ipcUsrLogout(300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s logout fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcSetTime_XM(tUsrTime tSystemTime)
{
    tUsrAuthOut tOut;
    int ret = USR_MSG_OK;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrLogin((void *)&ipcConfData.account,(void *)&tOut,300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s login fail", __FUNCTION__);
        ret = USR_AUTH_ERROR;
        goto fucExit;
    } 

    if(ipcUsrTimeSet((void *)&tSystemTime,300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }

    if(ipcUsrLogout(300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s logout fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcReboot_XM()
{
    tUsrAuthOut tOut;
    int ret = USR_MSG_OK;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrLogin((void *)&ipcConfData.account,(void *)&tOut,300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s login fail", __FUNCTION__);
        ret = USR_AUTH_ERROR;
        goto fucExit;
    } 

    if(ipcUsrReboot(300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcChangeDefaultOption_XM()
{
    tUsrAuthOut tOut;
    int ret = USR_MSG_OK;
    vSotCameraConfig_t *cameraConfig = NULL;
    tUsrVideoCap videoCap;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    if(ipcUsrLogin((void *)&ipcConfData.account,(void *)&tOut,300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s login fail", __FUNCTION__);
        ret = USR_AUTH_ERROR;
        goto fucExit;
    }

    cameraConfig = imCameraConfigGet();
    if(ipcUsrOSDSet((void *)cameraConfig, 300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s osd set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrRecordDisable() != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s record set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrAutoMaintainDisable() != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s maintanin set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrOnlineUpgradeDisable() != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s onlineUp fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }

    if(ipcUsrLogout(300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s logout fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcWriteOSDConfig_XM()
{
    tUsrAuthOut tOut;
    int ret = USR_MSG_OK;
    vSotCameraConfig_t *cameraConfig = NULL;
    tUsrVideoCap videoCap;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    if(ipcUsrLogin((void *)&ipcConfData.account,(void *)&tOut,300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s lonin fail", __FUNCTION__);
        ret = USR_AUTH_ERROR;
        goto fucExit;
    }

    cameraConfig = imCameraConfigGet();
    if(ipcUsrOSDSet((void *)cameraConfig, 300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }

    if(ipcUsrLogout(300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s logout fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcRecordDisable_XM()
{
    tUsrAuthOut tOut;
    int ret = USR_MSG_OK;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    if(ipcUsrLogin((void *)&ipcConfData.account,(void *)&tOut,300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s login fail", __FUNCTION__);
        ret = USR_AUTH_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrRecordDisable() != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }

    if(ipcUsrLogout(300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s logout fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcAutoMaintainDisable_XM()
{
    tUsrAuthOut tOut;
    int ret = USR_MSG_OK;
    
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    if(ipcUsrLogin((void *)&ipcConfData.account,(void *)&tOut,300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s lonin fail", __FUNCTION__);
        ret = USR_AUTH_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrAutoMaintainDisable() != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }

    if(ipcUsrLogout(300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s logout fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcOnlineUpgradeDisable_XM()
{
    tUsrAuthOut tOut;
    int ret = USR_MSG_OK;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s init fail", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    if(ipcUsrLogin((void *)&ipcConfData.account,(void *)&tOut,300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s login fail", __FUNCTION__);
        ret = USR_AUTH_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrOnlineUpgradeDisable() != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s set fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }

    if(ipcUsrLogout(300) != USR_MSG_OK) {
        logInfo(ipcXmLogTag, "%s logout fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}


