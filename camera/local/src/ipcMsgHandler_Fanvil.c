#include "ipcInternal.h"
#include "logApi.h"

static char *ipcMsgFanvilLogTag = "ipc.msgHandler.fanvil";

static char ipcPost[]=
"POST /xmlservice HTTP/1.1\r\n\
Host: $host\r\n\
Accept: */*\r\n\
Content-Type: text/xml\r\n\
Connection: keep-alive\r\n\
Accept-Encoding: gzip, deflate\r\n\
User-Agent: VoIP\r\n\
Content-Length: $length\r\n\r\n";

static char configXmlHead[] =
"<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n\
<FanvilConfiguration cmd=\"set\" >\n";

static char configXmlTail[] =
"</FanvilConfiguration>\n";

static char executXmlHead[] =
"<?xml version=\"1.0\" encoding=\"UTF-8\" ?>\n\
<FanvilPhoneExecute>\n";

static char executeXmlTail[] =
"</FanvilPhoneExecute>\n";


static int ipcReplaceStringWith(char *src, char *key, char *value)
{
    char *dst = NULL;
    char *pDstIndex, *pSrcIndex, *str;
    int32_t keyLen;
    int32_t valueLen;
    int32_t count = 0;

    if (src==NULL || key==NULL || value==NULL)
    {
        return 0;
    }

    str = strstr(src, key);
    if (str == NULL)
    {
        return 0;
    }
    
    keyLen= strlen(key);
    valueLen= strlen(value);
    dst = uMalloc(MSG_MAX_LENGTH);
    if (dst == NULL)
    {
        return 0;
    }
    pDstIndex = dst;
    pSrcIndex = src;
    while (*pSrcIndex !='\0')
    {
        str = strstr(pSrcIndex, key);
        if (str)
        {
            strncpy(pDstIndex, pSrcIndex, (str-pSrcIndex));
            pDstIndex += (str-pSrcIndex);
            strcpy(pDstIndex, value);
            pDstIndex += valueLen;
            pSrcIndex = (str+keyLen);
            count++;
        }
        else
        {
            strcpy(pDstIndex, pSrcIndex);
            break;
        }
    }

    strcpy(src, dst);
    
    uFree(dst);
    return count;
}

static int widgetGenerate(vSotCameraConfig_t *OSDCfg, char **OSDData)
{
    char *data = NULL;
    int offset = 0;
    if (OSDCfg)
    {
        data = uMalloc(MSG_MAX_LENGTH);
        if (NULL==data)
        {
            return offset;
        }
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", configXmlHead);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.OsdColor=%d</Item>\n", OSDCfg[0].osdColor);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.OsdTimeEnabled=%d</Item>\n", OSDCfg[0].osdTime);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.OsdTimePosition=%d</Item>\n", OSDCfg[0].osdTimePosition);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.OsdTimeFormat=%d</Item>\n", OSDCfg[0].osdTimeFormat);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.OsdTimeNorm=%d</Item>\n", OSDCfg[0].osdTimeNorm);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.OsdWeekEnabled=%d</Item>\n", OSDCfg[0].osdWeekDisplay);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.OsdTitleEnabled=%d</Item>\n", OSDCfg[0].osdText);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.OsdTitleInfo=%s</Item>\n", OSDCfg[0].osdTestInfo);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.OsdTitlePosition=d</Item>\n", OSDCfg[0].osdTextPosition);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", configXmlTail);
        *OSDData = data;
    }
    return offset;
}

static int encodeGenerate(imVideoStreamConfigData_t *encCfg, char **encData)
{
    char *data = NULL;
    int offset = 0;
    if (encCfg)
    {
        data = uMalloc(MSG_MAX_LENGTH);
        if (NULL==data)
        {
            return offset;
        }
        
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", configXmlHead);

        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.FirVideoCodec=%d</Item>\n", encCfg[0].videoCodec);/*4 H264*/
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.SecVideoCodec=%d</Item>\n", encCfg[1].videoCodec);
        
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.FirEncFRate=%d</Item>\n", encCfg[0].frameRate);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.SecEncFRate=%d</Item>\n", encCfg[1].frameRate);

        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.FirEncBitRate=%d</Item>\n", encCfg[0].bitRate);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.SecEncBitRate=%d</Item>\n", encCfg[1].bitRate);

        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.FirEncBRtRes=%d</Item>\n", encCfg[0].resolution);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.SecEncBRtRes=%d</Item>\n", encCfg[1].resolution);
        
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.FirEncInitqt=%d</Item>\n", encCfg[0].IInterval);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.SecEncInitqt=%d</Item>\n", encCfg[1].IInterval);

        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.FirEncodeProfile=%d</Item>\n", encCfg[0].profile);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.SecEncodeProfile=%d</Item>\n", encCfg[1].profile);

        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.FirEncBRtCtl=%d</Item>\n", encCfg[0].bitrateControl);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.SecEncBRtCtl=%d</Item>\n", encCfg[1].bitrateControl);
        /*
        no support:
        quality
        */        
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", configXmlTail);
        *encData = data;
    }
    return offset;
}

static int captureGenerate(vSotCameraConfig_t *capCfg, char **capData)
{
    char *data = NULL;
    int offset = 0;
    if (capCfg)
    {
        data = uMalloc(MSG_MAX_LENGTH);
        if (NULL==data)
        {
            return offset;
        }
        
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", configXmlHead);
        
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.CapIRCutEnabled=%d</Item>\n", capCfg[0].ircut);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.CapDayNight=%d</Item>\n", capCfg[0].daynightMode);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.CapWBalan=%d</Item>\n", capCfg[0].whiteBalance);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.AutoExposure=%d</Item>\n", capCfg[0].autoExposure);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.DgitalWDR=%d</Item>\n", capCfg[0].wideDynamic);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.WDRUpperLimit=%d</Item>\n", capCfg[0].wdrRange);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.MirrorEnabled=%d</Item>\n", capCfg[0].mirrorMode);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ipc.Rotate=%d</Item>\n", capCfg[0].rotate);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", configXmlTail);
        *capData = data;
    }
    return offset;
}

static int rebootGenerate(char **rebootData)
{
    char *data = NULL;
    int offset = 0;
    
    data = uMalloc(MSG_MAX_LENGTH);
    if (NULL==data)
    {
        return offset;
    }
    offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", executXmlHead);
    offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<executeItem>URI=\"cmd:reboot\"</executeItem>\n");    
    offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", executeXmlTail);
    *rebootData = data;
    
    return offset;
}

static int resetGenerate(char **resetData)
{
    char *data = NULL;
    int offset = 0;
    
    data = uMalloc(MSG_MAX_LENGTH);
    if (NULL==data)
    {
        return offset;
    }
    offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", executXmlHead);
    offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<executeItem>URI=\"cmd:reset\"</executeItem>\n");    
    offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", executeXmlTail);
    *resetData = data;
    
    return offset;
}

static int timeGenerate(tUsrTime *timeCfg, char **OSDData)
{
    char *data = NULL;
    int offset = 0;
    char timeStr[40];
    if (timeCfg)
    {
        data = uMalloc(MSG_MAX_LENGTH);
        if (NULL==data)
        {
            return offset;
        }
        memset(timeStr, 0, sizeof(timeStr));
        sprintf(timeStr, "%04d-%02d-%02d %02d:%02d:%02d", timeCfg->year, timeCfg->month, timeCfg->day, timeCfg->hour, timeCfg->minute, timeCfg->second);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", executXmlHead);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<executeItem>URI=\"cmd:timeSet\" time=\"%s\"</executeItem>\n", timeStr);
        offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", executeXmlTail);
        *OSDData = data;
    }
    return offset;
}

static int onlineUpgradeGenerate(tUsrOnlineUpgrade *imageCfg, char **imageData)
{
    char *data = NULL;
    int offset = 0;

    data = uMalloc(MSG_MAX_LENGTH);
    if (NULL==data)
    {
        return offset;
    }
    offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", executXmlHead);
    /*offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<Item>cfg.ota.FirmwareUrl=http://%s:%d/%s</Item>\n", imageCfg->serverAddr,imageCfg->serverPort,IPC_UPGRADE_FILE_NAME);*/
    offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "<executeItem>URI=\"cmd:update\" url=\"http://%s:%d/%s\"</executeItem>\n", imageCfg->serverAddr,imageCfg->serverPort,IPC_UPGRADE_FILE_NAME);
    offset += snprintf(data+offset, MSG_MAX_LENGTH-offset, "%s", executeXmlTail);
    *imageData = data;
    
    return offset;
}

static int ipcMsgGenerate(int msgType, void *paramIn, char **reqMsg)
{
    char *msg = NULL;
    char *data = NULL;
    char lenStr[8];
    int headLen;
    int dataLen = 0;
    vSotCameraConfig_t *cameraConfig = NULL;
    imVideoStreamConfigData_t *streamConfig = NULL;

    switch (msgType)
    {
        case IPC_MSG_WIDGET:
        {
            dataLen = widgetGenerate((vSotCameraConfig_t *)paramIn, &data);
            if (dataLen<=0 || data==NULL)
            {
                return 0;
            }
            break;
        }
        case IPC_MSG_ENC:
        {
            dataLen = encodeGenerate((imVideoStreamConfigData_t *)paramIn, &data);
            if (dataLen<=0 || data==NULL)
            {
                return 0;
            }
            break;
        }
        case IPC_MSG_CAP:
        {
            dataLen = captureGenerate((vSotCameraConfig_t *)paramIn, &data);
            if (dataLen<=0 || data==NULL)
            {
                return 0;
            }
            break;
        }
        case IPC_MSG_REBOOT:
        {
            dataLen = rebootGenerate(&data);
            if (dataLen<=0 || data==NULL)
            {
                return 0;
            }
            break;
        }
        case IPC_MSG_RESET:
        {
            dataLen = resetGenerate(&data);
            if (dataLen<=0 || data==NULL)
            {
                return 0;
            }
            break;
        }
        case IPC_MSG_TIME:
        {
            dataLen = timeGenerate((tUsrTime *)paramIn, &data);
            if (dataLen<=0 || data==NULL)
            {
                return 0;
            }
            break;
        }
        case IPC_MSG_ONLINE_UPGRADE:
        {
            dataLen = onlineUpgradeGenerate((tUsrOnlineUpgrade*)paramIn, &data);
            if (dataLen<=0 || data==NULL)
            {
                return 0;
            }
            break;
        }
        default:
            return ;
    }

    msg = uMalloc(MSG_MAX_LENGTH);
    if (NULL == msg)
    {
        uFree(data);
        return 0;
    }
    
    strcpy(msg, ipcPost);
    
    ipcReplaceStringWith(msg, "$host", ipcIpGet());
    
    memset(lenStr, 0, sizeof(lenStr));
    sprintf(lenStr, "%d", dataLen);
    ipcReplaceStringWith(msg, "$length", lenStr);
    
    headLen = strlen(msg);
    uStrSafeCopy(msg+headLen, MSG_MAX_LENGTH-headLen, data);

    uFree(data);
    *reqMsg = msg;
    
    return (headLen+dataLen);
}

int ipcGetMsgRet_Fanvil(char *res)
{
    if (res)
    {
        char *str = NULL;
        
        str = strstr(res, "<RetCode>");
        if (str)
        {
            if (atoi((str+strlen("<RetCode>"))) == 0)
            {
                return CA_OK;
            }
        }
    }
    
    return CA_ERROR;
}

eUsrRetCode ipcSearchHdler_Fanvil(void *paramOut_)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    tUsrNetComm_XM *paramOut = NULL;
    
    if(!paramOut_) {
        goto funcExit;
    }
    paramOut = (tUsrNetComm_XM *)paramOut_;
    
    len = jsonBuildSearchMsg(&reqMsg);
    if(len <= 0 || reqMsg == NULL)  {
        logInfo(ipcMsgFanvilLogTag, "ipc generate search msg error");
        goto funcExit;
    }
    ret = ipcMsgIPSearchHdler(reqMsg,&resMsg);
    if(ret <= 0 || resMsg == NULL) {
        logInfo(ipcMsgFanvilLogTag, "ipc request search msg error");
        ret = USR_MSG_ERROR;
        goto funcExit;
    } 
    ret = jsonParseSearchMsg(resMsg,paramOut);
    if(ret != CA_OK) {
        ret = jsonParseNetComm(resMsg,paramOut);
        if(ret != CA_OK) {
            logInfo(ipcMsgFanvilLogTag, "ipc parse search msg error");
            ret = USR_MSG_ERROR;
            goto funcExit;
        }
    }

    ret = USR_MSG_OK;
    
funcExit:
    if(resMsg) {
        if(resMsg->data) {
            free(resMsg->data);
        }
        free(resMsg);
    }
    if(reqMsg) {
        if(reqMsg->data) { 
            free(reqMsg->data);
        }
        free(reqMsg);
    }
    return ret;
}

eUsrRetCode ipcSearchSetIpHdler_Fanvil(void *paramIn_)
{
    int ret = USR_MSG_ERROR;
    int len = 0, msgRet = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    tUsrNetComm_XM *paramIn = NULL;
    
    if(!paramIn_) {
        goto funcExit;
    }
    
    paramIn = (tUsrNetComm_XM *)paramIn_;
    
    len = jsonBuildSearchSetIpMsg(paramIn, &reqMsg);
    if(len <= 0 || reqMsg == NULL)  
    {
        logInfo(ipcMsgFanvilLogTag, "ipc generate setIp msg error");
        goto funcExit;
    }
    ret = ipcMsgIPSearchHdler(reqMsg,&resMsg);
    if(ret <= 0 || resMsg == NULL) 
    {
        logInfo(ipcMsgFanvilLogTag, "ipc request setIp msg error");
        ret = USR_MSG_ERROR;
        goto funcExit;
    } 
    ret = jsonGetMsgRet(resMsg, &msgRet);
    if(ret != CA_OK || msgRet != 100) 
    {
        logInfo(ipcMsgFanvilLogTag, "ipc parse setIp msg error");
        ret = USR_MSG_ERROR;
        goto funcExit;
    }
    ret = USR_MSG_OK;
    
funcExit:
    if(resMsg) {
        if(resMsg->data) {
            free(resMsg->data);
        }
        free(resMsg);
    }
    if(reqMsg) {
        if(reqMsg->data) {
            free(reqMsg->data);
        }
        free(reqMsg);
    }
    return ret;
}

eUsrRetCode ipcSetVideoEncHdler_Fanvil(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    char *reqMsg = NULL;
    char *resMsg = NULL;
    int msgRet = -1;
    
    if(!paramIn_) goto fucExit;
    
    len = ipcMsgGenerate(IPC_MSG_ENC, paramIn_, &reqMsg);
    /*printf("-> %s %d len=%d,reqMsg=\n%s\n", __FUNCTION__, __LINE__, len, reqMsg?reqMsg:"null");*/
    if(len <= 0 || reqMsg == NULL)  
    {
        logInfo(ipcMsgFanvilLogTag, "ipc generate enc msg error");
        goto fucExit;
    }
    
    ret = ipcMsgRequestHdler_Fanvil(reqMsg,len,&resMsg,msTimeout);
    /*printf("-> %s %d ret=%d,resMsg=\n%s\n", __FUNCTION__, __LINE__, ret, resMsg?resMsg:"null");*/
    if(ret <= 0 || resMsg == NULL) 
    {
        logInfo(ipcMsgFanvilLogTag, "ipc request enc msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    ret = ipcGetMsgRet_Fanvil(resMsg);
    if(ret == CA_ERROR)
    {
        logInfo(ipcMsgFanvilLogTag, "ipc parse enc msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    uFree(resMsg);
    uFree(reqMsg);
    return ret;
}

eUsrRetCode ipcSetVideoCapHdler_Fanvil(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    char *reqMsg = NULL;
    char *resMsg = NULL;
    int msgRet = -1;
    
    if(!paramIn_) goto fucExit;
        
    len = ipcMsgGenerate(IPC_MSG_CAP, paramIn_, &reqMsg);
    /*printf("-> %s %d len=%d,reqMsg=\n%s\n", __FUNCTION__, __LINE__, len, reqMsg?reqMsg:"null");*/
    if(len <= 0 || reqMsg == NULL) 
    {
        logInfo(ipcMsgFanvilLogTag, "ipc generate cap msg error");
        goto fucExit;
    }

    ret = ipcMsgRequestHdler_Fanvil(reqMsg,len,&resMsg,msTimeout);
    /*printf("-> %s %d ret=%d,resMsg=\n%s\n", __FUNCTION__, __LINE__, ret, resMsg?resMsg:"null");*/
    if(ret <= 0 || resMsg == NULL) 
    {
        logInfo(ipcMsgFanvilLogTag, "ipc request cap msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    ret = ipcGetMsgRet_Fanvil(resMsg);
    if(ret == CA_ERROR)
    {
        logInfo(ipcMsgFanvilLogTag, "ipc parse cap msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    uFree(resMsg);
    uFree(reqMsg);
    return ret;
}


eUsrRetCode ipcSetVideoWidgetHdler_Fanvil(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    char *reqMsg = NULL;
    char *resMsg = NULL;
    int msgRet = -1;
    
    if(!paramIn_) goto fucExit;
    
    len = ipcMsgGenerate(IPC_MSG_WIDGET, paramIn_, &reqMsg);
    /*printf("-> %s %d len=%d,reqMsg=\n%s\n", __FUNCTION__, __LINE__, len, reqMsg?reqMsg:"null");*/
    if(len <= 0 || reqMsg == NULL)  
    {
        logInfo(ipcMsgFanvilLogTag, "ipc generate osd msg error");
        goto fucExit;
    }
    
    ret = ipcMsgRequestHdler_Fanvil(reqMsg,len,&resMsg,msTimeout);
    /*printf("-> %s %d ret=%d,resMsg=\n%s\n", __FUNCTION__, __LINE__, ret, resMsg?resMsg:"null");*/
    if(ret <= 0 || resMsg == NULL) 
    {
        logInfo(ipcMsgFanvilLogTag,"ipc request osd msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    ret = ipcGetMsgRet_Fanvil(resMsg);
    if(ret == CA_ERROR)
    {
        logInfo(ipcMsgFanvilLogTag, "ipc parse osd msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    uFree(resMsg);
    uFree(reqMsg);
    return ret;
}

eUsrRetCode ipcSetTimeHdler_Fanvil(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    char *reqMsg = NULL;
    char *resMsg = NULL;
    int msgRet = -1;
   
    if(!paramIn_) goto fucExit;
    
    len = ipcMsgGenerate(IPC_MSG_TIME, paramIn_, &reqMsg);
    /*printf("-> %s %d len=%d,reqMsg=\n%s\n", __FUNCTION__, __LINE__, len, reqMsg?reqMsg:"null");*/
    if(len <= 0 || reqMsg == NULL)  
    {
        logInfo(ipcMsgFanvilLogTag, "ipc generate time msg error");
        goto fucExit;
    }
    
    ret = ipcMsgRequestHdler_Fanvil(reqMsg,len,&resMsg,msTimeout);
    /*printf("-> %s %d ret=%d,resMsg=\n%s\n", __FUNCTION__, __LINE__, ret, resMsg?resMsg:"null");*/
    if(ret <= 0 || resMsg == NULL) 
    {
        logInfo(ipcMsgFanvilLogTag, "ipc request time msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    ret = ipcGetMsgRet_Fanvil(resMsg);
    if(ret == CA_ERROR)
    {
        logInfo(ipcMsgFanvilLogTag, "ipc parse time msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    uFree(resMsg);
    uFree(reqMsg);
    return ret;
}

eUsrRetCode ipcRebootHdler_Fanvil(int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    char *reqMsg = NULL;
    char *resMsg = NULL;
    int msgRet = -1;
    
    len = ipcMsgGenerate(IPC_MSG_REBOOT, NULL, &reqMsg);
    /*printf("-> %s %d len=%d,reqMsg=\n%s\n", __FUNCTION__, __LINE__, len, reqMsg?reqMsg:"null");*/
    if(len <= 0 || reqMsg == NULL)  
    {
        logInfo(ipcMsgFanvilLogTag, "ipc generate reboot msg error");
        goto fucExit;
    }
    
    ret = ipcMsgRequestHdler_Fanvil(reqMsg,len,&resMsg,msTimeout);
    /*printf("-> %s %d ret=%d,resMsg=\n%s\n", __FUNCTION__, __LINE__, ret, resMsg?resMsg:"null");*/
    if(ret <= 0 || resMsg == NULL) 
    {
        logInfo(ipcMsgFanvilLogTag, "ipc request reboot msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    ret = ipcGetMsgRet_Fanvil(resMsg);
    if(ret == CA_ERROR)
    {
        logInfo(ipcMsgFanvilLogTag, "ipc parse reboot msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    uFree(resMsg);
    uFree(reqMsg);
    return ret;
}

eUsrRetCode ipcResetHdler_Fanvil(int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    char *reqMsg = NULL;
    char *resMsg = NULL;
    int msgRet = -1;
    
    len = ipcMsgGenerate(IPC_MSG_RESET, NULL, &reqMsg);
    /*printf("-> %s %d len=%d,reqMsg=\n%s\n", __FUNCTION__, __LINE__, len, reqMsg?reqMsg:"null");*/
    if(len <= 0 || reqMsg == NULL)  
    {
        logInfo(ipcMsgFanvilLogTag, "ipc generate reboot msg error");
        goto fucExit;
    }
    
    ret = ipcMsgRequestHdler_Fanvil(reqMsg,len,&resMsg,msTimeout);
    /*printf("-> %s %d ret=%d,resMsg=\n%s\n", __FUNCTION__, __LINE__, ret, resMsg?resMsg:"null");*/
    if(ret <= 0 || resMsg == NULL) 
    {
        logInfo(ipcMsgFanvilLogTag, "ipc request reboot msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    ret = ipcGetMsgRet_Fanvil(resMsg);
    if(ret == CA_ERROR)
    {
        logInfo(ipcMsgFanvilLogTag, "ipc parse reboot msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    uFree(resMsg);
    uFree(reqMsg);
    return ret;
}

eUsrRetCode ipcOnlineUpgradeHdler_Fanvil(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    char *reqMsg = NULL;
    char *resMsg = NULL;
    int msgRet = -1;
    
    len = ipcMsgGenerate(IPC_MSG_ONLINE_UPGRADE, paramIn_, &reqMsg);
    /*printf("-> %s %d len=%d,reqMsg=\n%s\n", __FUNCTION__, __LINE__, len, reqMsg?reqMsg:"null");*/
    if(len <= 0 || reqMsg == NULL)  
    {
        logInfo(ipcMsgFanvilLogTag, "ipc generate reboot msg error");
        goto fucExit;
    }
    
    ret = ipcMsgRequestHdler_Fanvil(reqMsg,len,&resMsg,msTimeout);
    /*printf("-> %s %d ret=%d,resMsg=\n%s\n", __FUNCTION__, __LINE__, ret, resMsg?resMsg:"null");*/
    if(ret <= 0 || resMsg == NULL) 
    {
        logInfo(ipcMsgFanvilLogTag, "ipc request reboot msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    
    ret = ipcGetMsgRet_Fanvil(resMsg);
    if(ret == CA_ERROR)
    {
        logInfo(ipcMsgFanvilLogTag, "ipc parse reboot msg error");
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    uFree(resMsg);
    uFree(reqMsg);
    return ret;
}


