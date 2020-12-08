#include "ipcInternal.h"
#include "ipcConfig.h"
#include "ipcMain.h"

IPC_CONFIG_DATA_T ipcConfData;

#define IPC_CONF_TABLE_HEAD   "<IPC CONFIG MODULE>"
#define IPCAMERA_CONF_TABLE_HEAD    "<IPCAMERA CONFIG MODULE>"

#if 0
static configItem_t  IpcConfModuleTable[] =
{
        {"IPC Connect Mode   :",         (int)&ipcConfData.connectMode,                    CONFIG_ITEM_DATA_INT32,          sizeof(int32_t),        1, NULL,  NULL, -1},
            
        {"IPC Encode Profile :",         (int)&ipcConfData.videoSet.encProfile,            CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC FirEnc BRt Res :",         (int)ipcConfData.videoSet.firVideoEnc.resolution, CONF_ITEM_CHAR,        IPC_USR_COMM_LEN,     CONFIG_EXPORT_LEVEL},
        {"IPC FirEnc BRt Fmt :",         (int)ipcConfData.videoSet.firVideoEnc.encodeFmt,  CONF_ITEM_CHAR,        IPC_USR_COMM_LEN,     CONFIG_EXPORT_LEVEL},
        {"IPC FirEnc BRt Ctl :",         (int)ipcConfData.videoSet.firVideoEnc.bitRateCtrl,CONF_ITEM_CHAR,        IPC_USR_COMM_LEN,     CONFIG_EXPORT_LEVEL},
        {"IPC FirEnc BitRate :",         (int)&ipcConfData.videoSet.firVideoEnc.bitRate,   CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC FirEnc Initqt  :",         (int)&ipcConfData.videoSet.firVideoEnc.initquant, CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC FirEnc FRate   :",         (int)&ipcConfData.videoSet.firVideoEnc.frameRate, CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC FirEnc Enable  :",         (int)&ipcConfData.videoSet.firVideoEnc.enable,    CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC FirEnc Quality :",         (int)&ipcConfData.videoSet.firVideoEnc.quality,   CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},

        {"IPC SecSec BRt Res :",         (int)ipcConfData.videoSet.secVideoEnc.resolution, CONF_ITEM_CHAR,        IPC_USR_COMM_LEN,     CONFIG_EXPORT_LEVEL},
        {"IPC SecEnc BRt Fmt :",         (int)ipcConfData.videoSet.secVideoEnc.encodeFmt,  CONF_ITEM_CHAR,        IPC_USR_COMM_LEN,     CONFIG_EXPORT_LEVEL},
        {"IPC SecEnc BRt Ctl :",         (int)ipcConfData.videoSet.secVideoEnc.bitRateCtrl,CONF_ITEM_CHAR,        IPC_USR_COMM_LEN,     CONFIG_EXPORT_LEVEL},
        {"IPC SecEnc BitRate :",         (int)&ipcConfData.videoSet.secVideoEnc.bitRate,   CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC SecEnc Initqt  :",         (int)&ipcConfData.videoSet.secVideoEnc.initquant, CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC SecEnc FRate   :",         (int)&ipcConfData.videoSet.secVideoEnc.frameRate, CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC SecEnc Enable  :",         (int)&ipcConfData.videoSet.secVideoEnc.enable,    CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC SecEnc Quality :",         (int)&ipcConfData.videoSet.secVideoEnc.quality,   CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},

        {"IPC Cap Britness   :",         (int)&ipcConfData.videoCap.brightness,            CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap Contrast   :",         (int)&ipcConfData.videoCap.contrast,              CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap Saturation :",         (int)&ipcConfData.videoCap.saturation,            CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap Sharpness  :",         (int)&ipcConfData.videoCap.sharpness,             CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap BackLight  :",         (int)&ipcConfData.videoCap.backLight,             CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap WBalan     :",         (int)&ipcConfData.videoCap.whiteBalance,          CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap AExpBlan   :",         (int)&ipcConfData.videoCap.autoExpBlan,           CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap TVSystem   :",         (int)&ipcConfData.videoCap.tvSystem,              CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap HFlip      :",         (int)&ipcConfData.videoCap.hFlip,                 CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap VFlip      :",         (int)&ipcConfData.videoCap.vFlip,                 CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap IRCutMode  :",         (int)&ipcConfData.videoCap.ircutMode,             CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap IRCutSwap  :",         (int)&ipcConfData.videoCap.ircutSwap,             CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap IRCut KClr :",         (int)&ipcConfData.videoCap.ircutKeepColor,        CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap IRCutDNMode:",         (int)&ipcConfData.videoCap.ircutDNMode,           CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Cap IRCut NST  :",         (int)ipcConfData.videoCap.ircutNStTime,           CONF_ITEM_CHAR,       IPC_USR_COMM_LEN,      CONFIG_EXPORT_LEVEL},
        {"IPC Cap IRCut NED  :",         (int)ipcConfData.videoCap.ircutNEndTime,          CONF_ITEM_CHAR,       IPC_USR_COMM_LEN,      CONFIG_EXPORT_LEVEL},
        {"IPC CAP Anti Fli   :",         (int)&ipcConfData.videoCap.antiFlicker,           CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC CAP DNC Thres  :",         (int)&ipcConfData.videoCap.DNCThres,              CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC CAP BL Comp    :",         (int)&ipcConfData.videoCap.BLComp,                CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC CAP AutoFillSen:",         (int)&ipcConfData.videoCap.autoFillSensi,         CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC CAP Img Cap    :",         (int)&ipcConfData.videoCap.imgCap,                CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC CAP Img Cap Int:",         (int)&ipcConfData.videoCap.imgCapInter,           CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC CAP Img Cap Sen:",         (int)&ipcConfData.videoCap.imgCapSensi,           CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC Fill Light     :",         (int)&ipcConfData.videoCap.fillLightEnable,       CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},

        {"IPC Dgital WDR     :",         (int)&ipcConfData.videoCap.dwdrEnable,            CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},
        {"IPC WDR Upper Limit:",         (int)&ipcConfData.videoCap.dwdrUpperLimit,        CONF_ITEM_INTEGER,          8,               CONFIG_EXPORT_LEVEL},

        {"OSD Time Enable    :",         (int)&ipcConfData.OSD.timeEnable,                 CONF_ITEM_INTEGER,      8,                   CONFIG_EXPORT_LEVEL},
        {"OSD Title Enable   :",         (int)&ipcConfData.OSD.titleEnable,                CONF_ITEM_INTEGER,      8,                   CONFIG_EXPORT_LEVEL},
        {"OSD Title Content  :",         (int)ipcConfData.OSD.titleCode,                   CONF_ITEM_CHAR,       IPC_USR_OSD_TITLE_LEN, CONFIG_EXPORT_LEVEL},
        
};

#define IPC_CONF_LIST_NUM    sizeof(IpcConfModuleTable)/sizeof(confTable)
#endif


void loadIpCameraDefaultConfig()
{
    memset(&ipcConfData,0,sizeof(IPC_CONFIG_DATA_T));

    snprintf(ipcConfData.account.username,IPC_USR_NAME_LEN,"%s","admin");
    snprintf(ipcConfData.account.password,IPC_USR_PWD_LEN,"%s","tlJwpbo6");
}


const char * ipcGetUserName()
{
    return ipcConfData.account.username;
}

const char * ipcGetUserPasswd()
{
    return ipcConfData.account.password;
}

int ipcSearchDevice()
{
    switch(ipcCurBrandGet())
    {
        case IPC_XM:
            return ipcSearchDevice_XM();
        case IPC_FANVIL:
            return ipcSearchDevice_Fanvil();
    }
    return USR_MSG_ERROR;
}

static void sysTimeGet(tUsrTime *pParamOut)
{
    time_t now;
    struct tm tm;

    time(&now);
    localtime_r(&now, &tm);

    pParamOut->year  = tm.tm_year + 1900;
    pParamOut->month = tm.tm_mon + 1;
    pParamOut->day   = tm.tm_mday;
    pParamOut->hour  = tm.tm_hour;
    pParamOut->minute= tm.tm_min;
    pParamOut->second= tm.tm_sec;
}

int ipcSetTime()
{
    tUsrTime tSystemTime;
    int ret = USR_MSG_ERROR;

    sysTimeGet(&tSystemTime);

    switch(ipcCurBrandGet()) {
        case IPC_XM: {
            ret = ipcSetTime_XM(tSystemTime);
            break;
        }
        case IPC_FANVIL: {
            ret = ipcSetTime_Fanvil(tSystemTime);
            break;
        }
        default:
            break;
    }
    return ret;
}

int ipcRebootCmd()
{
    int ret = USR_MSG_ERROR;

    switch(ipcCurBrandGet()) {
        case IPC_XM: {
            ret = ipcReboot_XM();
            break;
        }
        case IPC_FANVIL: {
            ret = ipcReboot_Fanvil();
            break;
        }
        default:
            break;
    }
    return ret;
}

int ipcResetCmd()
{
    int ret = USR_MSG_ERROR;

    switch(ipcCurBrandGet()) {
        case IPC_XM: {
            ret = USR_MSG_OK;
            break;
        }
        case IPC_FANVIL: {
            ret = ipcReset_Fanvil();
            break;
        }
        default:
            break;
    }
    return ret;
}

int ipcChangeDefaultOption()
{
    int ret = USR_MSG_ERROR;

    switch(ipcCurBrandGet()) {
        case IPC_XM: {
            ret = ipcChangeDefaultOption_XM();
            break;
        }
        case IPC_FANVIL: {
            ret = ipcChangeDefaultOption_Fanvil();
            break;
        }
        default:
            break;
    }
    return ret;
}

int ipcWriteAllConfig()
{
    int ret = USR_MSG_ERROR;

    switch(ipcCurBrandGet()) {
        case IPC_XM: {
            ret = ipcWriteAllConfig_XM();
            break;
        }
        case IPC_FANVIL: {
            ret = ipcWriteAllConfig_Fanvil();
            break;
        }
        default:
            break;
    }
    return ret;
}

int ipcWriteEncodeConfig()
{
    int ret = USR_MSG_ERROR;

    ipcConfSetLock();
    switch(ipcCurBrandGet()) {
        case IPC_XM: {
            ret = ipcWriteEncodeConfig_XM();
            break;
        }
        case IPC_FANVIL: {
            ret = ipcWriteEncodeConfig_Fanvil();
            break;
        }
        default:
            break;
    }
    ipcConfSetUnlock();
    return ret;
}

int ipcWriteCaptureConfig()
{
    int ret = USR_MSG_ERROR;

    ipcConfSetLock();
    switch(ipcCurBrandGet()) {
        case IPC_XM: {
            ret = ipcWriteCaptureConfig_XM();
            break;
        }
        case IPC_FANVIL: {
            ret = ipcWriteCaptureConfig_Fanvil();
            break;
        }
        default:
            break;
    }
    ipcConfSetUnlock();
    return ret;
}

int ipcWriteOSDConfig()
{
    int ret = USR_MSG_ERROR;

    ipcConfSetLock();
    switch(ipcCurBrandGet()) {
        case IPC_XM: {
            ret = ipcWriteOSDConfig_XM();
            break;
        }
        case IPC_FANVIL: {
            ret = ipcWriteOSDConfig_Fanvil();
            break;
        }
        default:
            break;
    }
    ipcConfSetUnlock();
    return ret;
}

int ipcWriteOnlineUpgradeConfig()
{
    int ret = USR_MSG_ERROR;

    switch(ipcCurBrandGet()) {
        case IPC_FANVIL: {
            ret = ipcWriteOnlineUpgradeConfig_Fanvil();
            break;
        }
        default:
            break;
    }
    return ret;
}

int ipcGetRequestUrl(int streamId, char *url)
{
    int ipcBrand = ipcCurBrandGet();

    if(url == NULL)
    {
        return 0;
    }

    switch(streamId){
        case VIDEO_MAIN_STREAM:
            if(ipcBrand == IPC_XM) 
            {
                snprintf(url,MAX_RTSP_URL_LEN,"rtsp://%s%s",ipcConfData.assChan.ip, XM_RTSP_M_URL);
            } 
            else if (ipcBrand == IPC_FANVIL) 
            {
                snprintf(url,MAX_RTSP_URL_LEN,"rtsp://%s%s",ipcConfData.assChan.ip, FANVIL_RTSP_M_URL);
            }
            break;
        case VIDEO_SUB_STREAM1:
            if(ipcBrand == IPC_XM) 
            {
                snprintf(url,MAX_RTSP_URL_LEN,"rtsp://%s%s",ipcConfData.assChan.ip, XM_RTSP_S_URL);
            } 
            else if (ipcBrand == IPC_FANVIL) 
            {
                snprintf(url,MAX_RTSP_URL_LEN,"rtsp://%s%s",ipcConfData.assChan.ip, FANVIL_RTSP_S_URL);
            }
            break;
        default:
            return 0;
    }

    return 1;
}


char * ipcIpGet()
{
    return ipcConfData.assChan.ip;
}

int ipcPortGet()
{
    return ipcConfData.assChan.port;
}

char *ipcMacGet()
{
    return ipcConfData.assChan.mac;
}

char *ipcVersionGet()
{
    return ipcConfData.assChan.version;
}

