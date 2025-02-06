#include <stdio.h>
#include <unistd.h>
#include "ipcConfig.h"
#include "ipcRtsp.h"
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "configItemDefine.h"
#include "vSotConfigItem.h"
#include "logApi.h"
#include "networkUtils.h"
#include "ipcMain.h"
#include <time.h>
#include "ipcMain.h"
#include <string.h>
#include <stdlib.h>
#include "ulist.h"

static char *ipcMainLogTag = "ipc.main";
static char ipcLanIp[20];
static char ipcLanGateway[20];
static int32_t ipcCurBrand = IPC_XM;
static bool_t ipcActive = FALSE;
static int32_t ipcStatus = IPC_STATUS_NONE;
static int32_t ipcNeedReboot = 0;
static rtspServerContext_t *ipcRtspContext = NULL;
static ipcCtrlCbRegistry_t ipcCtrlCbInfo;
static SEM_ID ipcConfSem = NULL;

ulist_t *ipcReleaseStreamList = NULL;

static void ipcDeviceSearch();

void ipcConfSetLock()
{
    if (ipcConfSem == NULL)
    {
        ipcConfSem = semCCreate(SEM_Q_FIFO, SEM_FULL);
    }
    semTake(ipcConfSem, WAIT_FOREVER);
}

void ipcConfSetUnlock()
{
    if (ipcConfSem)
    {
        semGive(ipcConfSem);
    }
}


void ipcCtrlCbRegister(ipcCtrlCbRegistry_t *ipcCtrlCb)
{
    if (ipcCtrlCb)
    {
        ipcCtrlCbInfo.ipcPowerCtrl = ipcCtrlCb->ipcPowerCtrl;
        ipcCtrlCbInfo.ipcLanModeCtrl = ipcCtrlCb->ipcLanModeCtrl;
    }
}

int32_t ipcCurBrandGet()
{
    return ipcCurBrand;
}

int32_t ipcStatusGet()
{
    return ipcStatus;
}

void ipcNeedRebootSet(int value)
{
    ipcNeedReboot = value;
}

int ipcNeedRebootGet()
{
    return ipcNeedReboot;
}

void ipcStatusSet(int value)
{
    ipcStatus = value;
}

uint32_t ipcLanGet(uint32_t *mask)
{
    uint32_t addr;

    addr = inet_addr(ipcLanIp);
    if (mask)
    {
        *mask = inet_addr("255.255.255.0");
    }
    return addr;
}

void ipcConnectProcess()
{
    int groupNum;
    char itemName[40];
    char temp[URL_LEN_MAX];
    char url[URL_LEN_MAX];
    int changed = 0;
    int callStream = 0;
    
    groupNum = configGroupTotalNumberGet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);
    if (groupNum>0)
    {
        configGroupClear(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);
    }

    groupNum = configGroupTotalNumberGet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);    
    if (groupNum <= 0)
    {
        configGroupAdd(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", IPCAMERA_CONF_PREFIX, 1, IPCAMERA_CONF_NAME);
        configItemValueSet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, "auto");
    }

    callStream = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, "", CONFIG_VSOT_CAMERA_CALL_STREAM);
    if(!callStream)
    {
        /*main*/
        memset(itemName, 0, sizeof(itemName));
        memset(temp, 0, sizeof(temp));
        sprintf(itemName, "%s%d %s%d:", IPCAMERA_CONF_PREFIX, 1, IPCAMERA_CONF_URL, 1);
        configItemValueGetWithLen(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, (char *)temp, URL_LEN_MAX);
        memset(url, 0, sizeof(url));
        ipcGetRequestUrl(VIDEO_MAIN_STREAM, url);
        if (strcmp(temp, url) != 0)
        {
            configItemValueSet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, (char *)url);
            changed = 1;
        }
    }

    /*sub*/
    memset(itemName, 0, sizeof(itemName));
    memset(temp, 0, sizeof(temp));
    if(callStream)
    {
        sprintf(itemName, "%s%d %s%d:", IPCAMERA_CONF_PREFIX, 1, IPCAMERA_CONF_URL, 1);
    }
    else
    {
        sprintf(itemName, "%s%d %s%d:", IPCAMERA_CONF_PREFIX, 1, IPCAMERA_CONF_URL, 2);
    }
    configItemValueGetWithLen(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, (char *)temp, URL_LEN_MAX);
    memset(url, 0, sizeof(url));
    ipcGetRequestUrl(VIDEO_SUB_STREAM1, url);
    if (strcmp(temp, url) != 0)
    {
        configItemValueSet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, (char *)url);
        changed = 1;
    }

    if (changed)
    {
        logInfo(ipcMainLogTag, "ipCamera update ");
        configApply();
    }
}

static void ipcClean()
{
    int groupNum;

    groupNum = configGroupTotalNumberGet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);
    if (groupNum>0)
    {
        configGroupClear(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);
        configApply();
    }
}

static void ipcDisconnectProcess()
{
    int groupNum;
    char itemName[40];
    char temp[URL_LEN_MAX];

    groupNum = configGroupTotalNumberGet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);
    if (groupNum>0 && strlen(ipcLanIp))
    {
        memset(itemName, 0, sizeof(itemName));
        memset(temp, 0, sizeof(temp));
        sprintf(itemName, "%s%d %s%d:", IPCAMERA_CONF_PREFIX, 1, IPCAMERA_CONF_URL, 1);
        configItemValueGetWithLen(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, (char *)temp, URL_LEN_MAX);
        if (strstr(temp, ipcLanIp))
        {
            configGroupClear(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);
            configApply();
            logInfo(ipcMainLogTag, "ipCamera url clear.");
        }
    }
}


static uint32_t ipcLanIPGenerate()
{
    uint32_t  wanIp,lanIp;

    wanIp = nmGetActiveNonVirtualIp(NULL);

    if (wanIp == 0)
    {
        uStrSafeCopy(ipcLanIp, 20, "10.10.10.10");
        uStrSafeCopy(ipcLanGateway, 20, "10.10.10.1");
    }
    else if (ntohl(wanIp) < ntohl(inet_addr("128.0.0.0")))
    {
        uStrSafeCopy(ipcLanIp, 20, "192.168.10.10");
        uStrSafeCopy(ipcLanGateway, 20, "192.168.10.1");
    }
    else
    {
        uStrSafeCopy(ipcLanIp, 20, "10.10.10.10");
        uStrSafeCopy(ipcLanGateway, 20, "10.10.10.1");
    }
    return inet_addr(ipcLanIp);
}

static void ipcNetCtrl(int bridge)
{ 
    nmLinkProperties_t *link = NULL;
    char ipAddr[32] = {0};
    char netmask[32] = {0};
    char gateway[32] = {0};

    if (bridge)
    {
        if (ipcCtrlCbInfo.ipcLanModeCtrl)
        {
            ipcCtrlCbInfo.ipcLanModeCtrl(LAN_MODE_BRIDGE);
        }
    }
    else
    {
        ipcLanIPGenerate();
        networkUtilsConfigureInterface("eth1", ipcLanIp, "255.255.255.0", ipcLanGateway);

        if (ipcCtrlCbInfo.ipcLanModeCtrl)
        {
            ipcCtrlCbInfo.ipcLanModeCtrl(LAN_MODE_ROUTE);
        }

        link = nmGetLinkProperties(nmGetActiveNetworkType());
        if (link)
        {
            snprintf(ipAddr, sizeof(ipAddr), "%s", inet_ntoa(link->mLinkAddress.address.addr));
            snprintf(netmask, sizeof(netmask), "%s", inet_ntoa(link->mLinkAddress.mask.addr));
            snprintf(gateway, sizeof(gateway), "%s", inet_ntoa(link->gateway.addr));

            networkUtilsConfigureInterface(link->mIfaceName, ipAddr,  netmask, gateway);
        }
    }
}

static void ipcPowerCtrl(int on)
{
    if (ipcCtrlCbInfo.ipcPowerCtrl)
    {
        ipcCtrlCbInfo.ipcPowerCtrl(on);
    }
}

static void ipcAdvancedNetworkClose()
{
    int close = 0;
    char pValue[20];

    memset(pValue, 0, sizeof(pValue));
    configItemValueGet(CONFIG_QOS_MODULE, "", CONFIG_QOS_VLAN_ENABLE, pValue);
    if (atoi(pValue))
    {
        close = 1;
        configItemValueSet(CONFIG_QOS_MODULE, "", CONFIG_QOS_VLAN_ENABLE, "0");
    }
    
    memset(pValue, 0, sizeof(pValue));
    configItemValueGet(CONFIG_QOS_MODULE, "", CONFIG_QOS_CDP_ENABLE, pValue);
    if (atoi(pValue))
    {
        close = 1;
        configItemValueSet(CONFIG_QOS_MODULE, "", CONFIG_QOS_CDP_ENABLE, "0");
    }
    
    memset(pValue, 0, sizeof(pValue));
    configItemValueGet(CONFIG_QOS_MODULE, "", CONFIG_QOS_LLDP_TRANSMIT, pValue);
    if (atoi(pValue))
    {
        close = 1;
        configItemValueSet(CONFIG_QOS_MODULE, "", CONFIG_QOS_LLDP_TRANSMIT, "0");
    }
    
    memset(pValue, 0, sizeof(pValue));
    configItemValueGet(CONFIG_QOS_MODULE, "", CONFIG_QOS_LLDP_LERAN_POLICY, pValue);
    if (atoi(pValue))
    {
        close = 1;
        configItemValueSet(CONFIG_QOS_MODULE, "", CONFIG_QOS_LLDP_LERAN_POLICY, "0");
    }

    memset(pValue, 0, sizeof(pValue));
    configItemValueGet(CONFIG_QOS_MODULE, "", CONFIG_QOS_DIFFSERV_ENABLE, pValue);
    if (atoi(pValue))
    {
        close = 1;
        configItemValueSet(CONFIG_QOS_MODULE, "", CONFIG_QOS_DIFFSERV_ENABLE, "0");
    }

    if (close)
    {
        configApply();
    }
}


static void ipcRtspServerStart()
{
    struct in_addr addr;
    char  wanIp[20],ipcIp[20];
    char itemName[64];
    char username[64];
    char password[64];
    int32_t accountNum = 0;
    int32_t i = 1;
    int32_t level = 0;

    if (ipcRtspContext)
    {
        rtspServerDestroy(ipcRtspContext);
        ipcRtspContext = NULL;
    }
        
    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = nmGetActiveNonVirtualIp(NULL);
    inet_ntoa_b(addr, wanIp);
    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = inet_addr(ipcIpGet(NULL));
    inet_ntoa_b(addr, ipcIp);

    accountNum = configGroupTotalNumberGet(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD);
    for(i = 1; i <= accountNum; i++)
    {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", MMI_ACCOUNT_PREFIX, i, MMI_ACCOUNT_LEVEL);
        level = configItemValueGetInteger(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName);

        if (10 == level)
        {
            memset(itemName, 0, sizeof(itemName));
            snprintf(itemName, sizeof(itemName), "%s%d %s", MMI_ACCOUNT_PREFIX, i, MMI_ACCOUNT_NAME);
            configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, username, sizeof(username));

            memset(itemName, 0, sizeof(itemName));
            snprintf(itemName, sizeof(itemName), "%s%d %s", MMI_ACCOUNT_PREFIX, i, MMI_ACCOUNT_PASSWORD);
            configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, password, sizeof(password));
        }
    }
    
    ipcRtspContext = rtspServerContextNew("ipcRtspServer", wanIp, 554, username, password, SERVER_TYPE_EX_IPCAMERA, ipcIp, 554);
    rtspServerExecute(ipcRtspContext);
}

static void ipcRtspServerStop()
{
    if (ipcRtspContext)
    {
        rtspServerDestroy(ipcRtspContext);
        ipcRtspContext = NULL;
    }
}

static int ipcTypeCheck()
{
    if (CAMERA_EXTERNAL==imCameraGetCameraType(0) && ipcActive)
    {
        ipcActive = FALSE;
        ipcDisconnectProcess();
        while(IPC_STATUS_NONE != ipcStatusGet())
        {
            usleep(20*1000);
        }
        ipcPowerCtrl(0);
        ipcNetCtrl(1);
        logInfo(ipcMainLogTag, "%s close ipc success", __FUNCTION__);
        return 1;
    }
    else if (CAMERA_LOCAL==imCameraGetCameraType(0) && !ipcActive)
    {
        ipcClean();
        ipcAdvancedNetworkClose();
        ipcActive = TRUE;
        ipcPowerCtrl(1);
        ipcNetCtrl(0);
        taskSpawn(IPC_TASK_NAME, 254, 0, 64*1024, (FUNCPTR)ipcDeviceSearch, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        logInfo(ipcMainLogTag, "%s open ipc success", __FUNCTION__);
        return 1;
    }
    return 0;
}

static int32_t ipcMjpegGet(char *path, cameraH264StreamInfo_t *stream, int32_t handle)
{
    char cmd[256];
    int32_t fd = 0;
    char *pictureBuf = NULL;
    int32_t pictureSize = 0;

    if (stream == NULL)
    {
        logInfo(ipcMainLogTag,"%s stream is NULL .",__FUNCTION__);
        return 0;
    }

    if (IPC_STATUS_CONNECT_SUCCESS != ipcStatusGet())
    {
        logInfo(ipcMainLogTag,"%s ipc Can't capture.",__FUNCTION__);
        return 0;
    }

    memset(cmd, 0, sizeof(cmd));

    if (ipcCurBrandGet() == IPC_XM)
    {
        sprintf(cmd, "http://%s/webcapture.jpg?command=snap&channel=0", ipcIpGet());
    }
    else
    {
        //功能未实现
        /*
        if (strlen(ipcGetUserName()) > 0)
        {
            sprintf(cmd, "http://%s:%s@%s/cgi-bin/snapShot?channel=%d", ipcGetUserName(), ipcGetUserPasswd(), ipcIpGet(), ipcMaxChannelGet());
        }
        else
        {
        sprintf(cmd, "http://%s/cgi-bin/snapShot?channel=%d", ipcIpGet(), ipcMaxChannelGet());
        }
        */
        return 0;
    }

    fd = curlClientReadOpen(cmd, 5, NULL, NULL, NULL, NULL, NULL);
    if (fd > 0)
    {
        pictureSize = uSocketReadWithoutSize(fd, &pictureBuf);
        close(fd);
        fd = 0;
    }
    else
    {
        logInfo(ipcMainLogTag, "%s open the fd failure", __FUNCTION__);
        return 0;
    }

    if (pictureSize > 0)
    {
        stream->chan = pictureBuf;
        stream->start = pictureBuf;
        stream->length = pictureSize;

        uListAppend(ipcReleaseStreamList, pictureBuf);
    }
    else
    {
        logInfo(ipcMainLogTag, "%s pictureSize is zero", __FUNCTION__);
        return 0;
    }

    return 0;
}

static status_t ipcStreamOptionGet(int32_t chan, cameraStreamConfigOptions_t *param)
{
    if (chan == 0)
    {
        if (ipcCurBrandGet() == IPC_XM)
        {
            param->u.h264Opt.sizeResolution = 1;
            param->u.h264Opt.resolutions[0] = MM_VIDEO_RESOLUTION_720P;
        }
    }
    else
    {
        if (ipcCurBrandGet() == IPC_XM)
        {
            param->u.h264Opt.sizeResolution = 2;
            param->u.h264Opt.resolutions[0] = MM_VIDEO_RESOLUTION_4CIF;
            param->u.h264Opt.resolutions[1] = MM_VIDEO_RESOLUTION_CIF;
        }
    }
    return OK;
}

static int32_t ipcMaxChannelGet()
{
    return 2;
}

static status_t ipcOsdSetProcess(OsdConfInfo_t *osdConf)
{
    if (IPC_STATUS_CONNECT_SUCCESS != ipcStatusGet())
    {
        return OK;
    }
    uAsyncCall((FUNCPTR)ipcWriteOSDConfig, NULL);
    return OK;
}

static status_t ipcCapSetProcess()
{
    if (ipcTypeCheck())
    {
        return OK;
    }
    if (IPC_STATUS_CONNECT_SUCCESS != ipcStatusGet())
    {
        return OK;
    }
    uAsyncCall((FUNCPTR)ipcWriteCaptureConfig, NULL);
    return OK;
}

static status_t ipcEncSetProcess(int32_t chan, videoConfInfo_t *arguments)
{
    if (IPC_STATUS_CONNECT_SUCCESS != ipcStatusGet())
    {
        return OK;
    }
    uAsyncCall((FUNCPTR)ipcWriteEncodeConfig, NULL);
    return OK;
}
static status_t ipcStreamRelease(int32_t chan, int32_t index)
{
    char *ipcTempPtr = NULL;
    int32_t temp = 0;
    int32_t pos = 0;

    if (index == NULL)
    {
        return ERROR;
    }

    temp = uListSize(ipcReleaseStreamList);
    if (temp > 0)
    {
        while (!uListEol(ipcReleaseStreamList, pos))
        {
            ipcTempPtr = (char *)uListGet(ipcReleaseStreamList, pos);
            if (ipcTempPtr != NULL)
            {
                if (index == ipcTempPtr)
                {
                    uFree(ipcTempPtr);
                    ipcTempPtr=NULL;
                    uListRemove(ipcReleaseStreamList,pos);
                    return 0;
                }
                else
                {
                    pos++;
                }
            }
            else
            {
                pos++;
            }
        }
    }
    else
    {
        logInfo(ipcMainLogTag, "%s ipcReleaseStreamList is NULL", __FUNCTION__);
        return ERROR;
    }
}

STATIC status_t ipcStreamStart(int32_t chan, videoConfInfo_t *conf)
{
    return TRUE;
}

static void ipcRegister()
{
    cameraCbRegistry_t registry;  

    ipcReleaseStreamList=uListInit(0);

    memset(&registry, 0, sizeof(cameraCbRegistry_t));

    registry.onCameraOsdParamSetCb = ipcOsdSetProcess;
    registry.onCameraCapParamSetCb = ipcCapSetProcess;
    registry.onCamerastreamParamSetCb = ipcEncSetProcess;
    registry.onCameraMjpegStreamGetCb = ipcMjpegGet;
    registry.onCameraStreamOptionGetCb = ipcStreamOptionGet;
    registry.onCameraMaxChannelGetCb = ipcMaxChannelGet;
    registry.onCameraStreamReleaseCb = ipcStreamRelease;
    registry.onCameraVideoStartCb = ipcStreamStart;

    cameraDevCbRegister(&registry);
    
    return OK;
}


static void ipcDeviceSearch()
{
    int ret = USR_MSG_OK;
    int failNum = 0;

    ipcMsgCenterInit();   
    loadIpCameraDefaultConfig();
    ipcStatusSet(IPC_STATUS_INITIALIZING);
    
    while(ipcActive)
    {
        ret = ipcSearchDevice();
        if(ret != USR_MSG_OK) 
        {
            if (failNum >= 20)
            {
                logInfo(ipcMainLogTag, "%s search fail", __FUNCTION__);
                if (IPC_STATUS_CONNECT_SUCCESS == ipcStatusGet())/*之前是成功的就断电恢复下*/
                {
                    ipcPowerCtrl(0);
                    sleep(1);
                    ipcPowerCtrl(1);
                }
                ipcStatusSet(IPC_STATUS_CONNECT_FAIL);
            }
            else
            {
                failNum++;
            }
            sleep(3);
        }
        else
        {
            failNum = 0;
            if (ipcNeedRebootGet())
            {
                logInfo(ipcMainLogTag, "%s ipc reboot", __FUNCTION__);
                ipcNeedRebootSet(0);
                ipcStatusSet(IPC_STATUS_REBOOTING);
                ipcRebootCmd();
                sleep(10);
                while (ipcSearchDevice() != USR_MSG_OK)
                {
                    sleep(1);
                }
            }
            if (IPC_STATUS_CONNECT_SUCCESS != ipcStatusGet())
            {
                ret = ipcChangeDefaultOption();
                if (ret != USR_MSG_OK)
                {
                    logInfo(ipcMainLogTag, "%s set default fail", __FUNCTION__);
                }
                ret = ipcWriteAllConfig();
                if (ret != USR_MSG_OK)
                {
                    logInfo(ipcMainLogTag, "%s set all fail", __FUNCTION__);
                }
                ret = ipcSetTime();
                if (ret != USR_MSG_OK)
                {
                    logInfo(ipcMainLogTag, "%s set time fail", __FUNCTION__);
                }
                ipcConnectProcess();
                ipcStatusSet(IPC_STATUS_CONNECT_SUCCESS);    
                //ipcRtspServerStart();
                logInfo(ipcMainLogTag, "%s search success", __FUNCTION__);
            }
            sleep(10);
        }
    }    
    //ipcRtspServerStop();
    ipcStatusSet(IPC_STATUS_NONE);
}

STATIC int32_t ipcNetConnectEventProcess(char *eventName, void *handle,int32_t *eventParam, size_t paramSize)
{
    if (NULL==eventName || NULL==eventParam)
    {
        return 0;
    }
    if (CAMERA_LOCAL==imCameraGetCameraType(0) && ipcActive)
    {
        ipcNetCtrl(0);
    }

    return 0;
}

void ipcLocalInit()
{
    ipcRegister();
    uEventCare(NM_EVENT_NET_CONNECTED, (FUNCPTR)ipcNetConnectEventProcess, NULL);

    if (CAMERA_EXTERNAL == imCameraGetCameraType(0))
    {
        logInfo(ipcMainLogTag, "ipc without init!\n");
        return ;
    }
    ipcActive = TRUE;
    ipcPowerCtrl(1);
    ipcNetCtrl(0);
    taskSpawn(IPC_TASK_NAME, 254, 0, 64*1024, (FUNCPTR)ipcDeviceSearch, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}

