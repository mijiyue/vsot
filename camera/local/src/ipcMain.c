#include <stdio.h>
#include "ipcConfig.h"
#include "ipcRtsp.h"
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "configItemDefine.h"
#include "logApi.h"
#include "networkUtils.h"
#include "ipcMain.h"

static char *ipcMainLogTag = "ipc.main";
static char ipcLanIp[20];
static int32_t ipcCurBrand = IPC_XM;
static int32_t ipcStatus = IPC_STATUS_NONE;
static int32_t ipcNeedReboot = 0;
static rtspServerContext_t *ipcRtspContext = NULL;
static ipcCtrlCbRegistry_t ipcCtrlCbInfo;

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

static void ipcChangeProcess()
{
    int groupNum;
    char itemName[40];
    char temp[URL_LEN_MAX];
    char url[URL_LEN_MAX];
    int changed = 0;
    static int firstFind = 1;

    groupNum = configGroupTotalNumberGet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);
    if (firstFind && groupNum>0)
    {
        firstFind = 0;
        configGroupDelete(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, 1);
    }

    groupNum = configGroupTotalNumberGet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);
    /*main*/
    memset(url, 0, sizeof(url));
    ipcGetRequestUrl(VIDEO_MAIN_STREAM, url);
    
    if (groupNum <= 0)
    {
        configGroupAdd(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD);
        memset(itemName, 0, sizeof(itemName));
        sprintf(itemName, "%s%d %s", IPCAMERA_CONF_PREFIX, 1, IPCAMERA_CONF_NAME);
        configItemValueSet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, "auto");
    }

    memset(itemName, 0, sizeof(itemName));
    memset(temp, 0, sizeof(temp));
    sprintf(itemName, "%s%d %s%d:", IPCAMERA_CONF_PREFIX, 1, IPCAMERA_CONF_URL, 1);
    configItemValueGetWithLen(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, (char *)temp, URL_LEN_MAX);
    if (strcmp(temp, url) != 0)
    {
        configItemValueSet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, (char *)url);
        changed = 1;
    }

#if 0
    /*sub*/
    memset(url, 0, sizeof(url));
    ipcGetRequestUrl(VIDEO_SUB_STREAM1, url);
    
    memset(itemName, 0, sizeof(itemName));
    memset(temp, 0, sizeof(temp));
    sprintf(itemName, "%s%d %s%d:", IPCAMERA_CONF_PREFIX, 1, IPCAMERA_CONF_URL, 2);
    configItemValueGetWithLen(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, (char *)temp, URL_LEN_MAX);
    if (strcmp(temp, url) != 0)
    {
        configItemValueSet(IPCAMERA_LOCAL_CONF_TABLE_HEAD, IPCAMERA_CONF_LIST_HEAD, itemName, (char *)url);
        changed = 1;
    }
#endif
    if (changed)
    {
        logInfo(ipcMainLogTag, "ipCamera update ");
        configApply();
    }
}

static uint32_t ipcLanIPGenerate()
{
    uint32_t  wanIp,lanIp;

    wanIp = nmGetActiveNonVirtualIp(NULL);

    if (wanIp == 0)
    {
        uStrSafeCopy(ipcLanIp, 20, "10.10.10.10");
    }
    else if (ntohl(wanIp) < ntohl(inet_addr("128.0.0.0")))
    {
        uStrSafeCopy(ipcLanIp, 20, "192.168.10.10");
    }
    else
    {
        uStrSafeCopy(ipcLanIp, 20, "10.10.10.10");
    }
    return inet_addr(ipcLanIp);
}

static void ipcNetInit()
{    
    if (ipcCtrlCbInfo.ipcLanModeCtrl)
    {
        ipcCtrlCbInfo.ipcLanModeCtrl(LAN_MODE_ROUTE);
    }
    ipcLanIPGenerate();
    networkUtilsConfigureInterface("eth1", ipcLanIp, "255.255.255.0", "0.0.0.0");
}

void ipcPowerCtrl(int on)
{
    if (ipcCtrlCbInfo.ipcPowerCtrl)
    {
        ipcCtrlCbInfo.ipcPowerCtrl(on);
    }
}

static int32_t ipcMjpegGet(char *path, char **data)
{
    if (IPC_STATUS_CONNECT_SUCCESS != ipcStatusGet())
    {
        return 0;
    }
    return 0;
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

static void ipcRegister()
{
    cameraCbRegistry_t registry;
    
    memset(&registry, 0, sizeof(cameraCbRegistry_t));

    registry.onCameraOsdParamSetCb = ipcOsdSetProcess;
    registry.onCameraCapParamSetCb = ipcCapSetProcess;
    registry.onCamerastreamParamSetCb = ipcEncSetProcess;
    registry.onCameraMjpegStreamGetCb = ipcMjpegGet;
    
    cameraDevCbRegister(&registry);
    
    return OK;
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

static void ipcDeviceSearch()
{
    int ret = USR_MSG_OK;
    int failNum = 0;

    ipcMsgCenterInit();   
    loadIpCameraDefaultConfig();
    ipcStatusSet(IPC_STATUS_INITIALIZING);
    
    while(IPC_STATUS_NONE != ipcStatusGet())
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
                ipcChangeProcess();
                ipcStatusSet(IPC_STATUS_CONNECT_SUCCESS);    
                ipcRtspServerStart();
                logInfo(ipcMainLogTag, "%s search success", __FUNCTION__);
            }
            sleep(10);
        }
    }    
}


void ipcLocalInit()
{
    if (CAMERA_EXTERNAL == imCameraGetCameraType(0))
    {
        logInfo(ipcMainLogTag, "ipc without init!\n");
        return ;
    }
    ipcPowerCtrl(1);
    ipcNetInit();
    ipcRegister();
    taskSpawn("ipcInit", 254, 0, 64*1024, (FUNCPTR)ipcDeviceSearch, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}

