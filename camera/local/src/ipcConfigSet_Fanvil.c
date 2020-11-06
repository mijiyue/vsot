#include "ipcInternal.h"
#include "ipcConfig.h"
#include "nmApi.h"
#include "logApi.h"

extern IPC_CONFIG_DATA_T ipcConfData;
static char *ipcFanvilLogTag = "ipc.fv";

static int ipcNetConfCheck_Fanvil(tUsrNetComm_XM netComm)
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


static void ipcGetNewDevNetConf_Fanvil(tUsrNetComm_XM *netComm)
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

int ipcSearchDevice_Fanvil()
{
    tUsrNetComm_XM netComm;
    unsigned long ipcIp;
    struct in_addr ipAddr;
    char ipStr[50];
    int ret = USR_MSG_ERROR;

    ipAddr.s_addr = ipcLanGet(NULL);
    memset(ipStr, 0, sizeof(ipStr));
    inet_ntoa_b(ipAddr,ipStr);
    if(ipcUsrSearChannelInit(ipStr,IPC_SEARCH_RES_PORT_FANVIL,IPC_SEARCH_ADDR,IPC_SEARCH_REQ_PORT_FANVIL) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s init fail", __FUNCTION__);
        ret = USR_SEAR_INIT_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrSearchDevGetNetConf((void *)&netComm) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s searce fail", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }

    if(ipcNetConfCheck_Fanvil(netComm) == IPC_NET_CONF_NEED_CHANGE)
    {/*ip camera net config need to change*/
        logInfo(ipcFanvilLogTag, "%s need change ip", __FUNCTION__);
        ipcGetNewDevNetConf_Fanvil(&netComm);
        if(ipcUsrSearchDevSetNetConf((void *)&netComm) != USR_MSG_OK) {
            ret = USR_MSG_ERROR;
            goto fucExit;
        }
    }

    sscanf(netComm.hostIP, "0x%x", &ipcIp);
    ipAddr.s_addr = ipcIp;
    memset(ipStr, 0, sizeof(ipStr));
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


int ipcWriteEncodeConfig_Fanvil()
{
    int ret = USR_MSG_OK;
    imVideoStreamConfigData_t *streamConfig = NULL;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip, ipcConfData.assChan.port) != USR_MSG_OK) { 
        logInfo(ipcFanvilLogTag, "%s Init error", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }

    streamConfig = imVideoStreamConfigGet();
    if(ipcUsrVideoEncSet((void *)streamConfig, 500) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s enc set error", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
        
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcWriteCaptureConfig_Fanvil()
{
    int ret = USR_MSG_OK;
    vSotCameraConfig_t *cameraConfig = NULL;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip, ipcConfData.assChan.port) != USR_MSG_OK) { 
        logInfo(ipcFanvilLogTag, "%s Init error", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }

    cameraConfig = imCameraConfigGet();
    if(ipcUsrVideoCapSet((void *)cameraConfig, 500) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s Cap set error", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcWriteAllConfig_Fanvil()
{
    int ret = USR_MSG_OK;

    ipcWriteEncodeConfig_Fanvil();

    ipcWriteCaptureConfig_Fanvil();
    return ret;
}


int ipcSetTime_Fanvil(tUsrTime tSystemTime)
{
    int ret = USR_MSG_OK;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s Init error", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrTimeSet((void *)&tSystemTime,500) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s Time set error", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcReboot_Fanvil()
{
    int ret = USR_MSG_OK;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s init error", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrReboot(500) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s reboot error", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcReset_Fanvil()
{
    int ret = USR_MSG_OK;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s Init error", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }
    
    if(ipcUsrReset(500) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s reset error", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcChangeDefaultOption_Fanvil()
{
    int ret = USR_MSG_OK;
    vSotCameraConfig_t *cameraConfig = NULL;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s Init error", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }

    cameraConfig = imCameraConfigGet();
    if(ipcUsrOSDSet((void *)cameraConfig, 500) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s osd set error", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
        
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcWriteOSDConfig_Fanvil()
{
    int ret = USR_MSG_OK;
    vSotCameraConfig_t *cameraConfig = NULL;
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s Init error", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }

    cameraConfig = imCameraConfigGet();
    if(ipcUsrOSDSet((void *)cameraConfig, 500) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s osd set error", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

int ipcWriteOnlineUpgradeConfig_Fanvil()
{
    tUsrOnlineUpgrade onlineUpgradeCfg;
    int ret = USR_MSG_OK;
    struct in_addr inetActiveIp;
    char Ip[20];
        
    if(ipcUsrAssChannelInit(ipcConfData.assChan.ip,ipcConfData.assChan.port) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s Init error", __FUNCTION__);
        ret = USR_ASS_INIT_ERROR;
        goto fucExit;
    }

    memset(&onlineUpgradeCfg, 0, sizeof(tUsrOnlineUpgrade));
    inetActiveIp.s_addr = ipcLanGet(NULL);
    inet_ntoa_b(inetActiveIp, onlineUpgradeCfg.serverAddr);
    onlineUpgradeCfg.serverPort = IPC_UPGRADE_PORT;

    if(ipcUsrOnlineUpgrade(&onlineUpgradeCfg, 500) != USR_MSG_OK) {
        logInfo(ipcFanvilLogTag, "%s upgrade error", __FUNCTION__);
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
fucExit:
    ipcReqSocketClose();
    return ret;
}

