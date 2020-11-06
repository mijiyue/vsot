#include "ipcInternal.h"
#include "logApi.h"

static char *ipcMsgXmLogTag = "ipc.msgHandler.xm";

eUsrRetCode ipcSearchHdler_XM(void *paramOut_)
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
        logInfo(ipcMsgXmLogTag, "ipc generate search msg error");
        goto funcExit;
    }
    ret = ipcMsgIPSearchHdler(reqMsg,&resMsg);
    if(ret <= 0 || resMsg == NULL) {
        logInfo(ipcMsgXmLogTag, "ipc request search msg error");
        ret = USR_MSG_ERROR;
        goto funcExit;
    } 
    ret = jsonParseSearchMsg(resMsg,paramOut);
    if(ret != CA_OK) {
        ret = jsonParseNetComm(resMsg,paramOut);
        if(ret != CA_OK) {
            logInfo(ipcMsgXmLogTag, "ipc pares search msg error");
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

eUsrRetCode ipcSearchSetIpHdler_XM(void *paramIn_)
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
    if(len <= 0 || reqMsg == NULL)  {
        goto funcExit;
    }
    ret = ipcMsgIPSearchHdler(reqMsg,&resMsg);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto funcExit;
    } 
    ret = jsonGetMsgRet(resMsg, &msgRet);
    if(ret != CA_OK || msgRet != 100) {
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

eUsrRetCode ipcLoginHdler_XM(void *paramIn_, void *paramOut_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    tUsrAuthIn *paramIn = NULL;
    tUsrAuthOut *paramOut = NULL;
    
    if(!paramIn_ || !paramOut_) goto funcExit;
    
    paramIn = (tUsrAuthIn *)paramIn_;
    paramOut = (tUsrAuthOut *)paramOut_;
    
    len = jsonBuildLoginMsg(paramIn,&reqMsg);
    if(len <= 0 || reqMsg == NULL)  goto funcExit;
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto funcExit;
    } 
    ret = jsonParseLogin(resMsg,paramOut);
    if(ret != CA_OK) {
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
        if(reqMsg->data) free(reqMsg->data);
        free(reqMsg);
    }
    return ret;
}

eUsrRetCode ipcLogoutHdler_XM(int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0, msgRet = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    
    len = jsonBuildLogoutMsg(&reqMsg);
    if(len <= 0 || reqMsg == NULL)  goto funcExit;
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto funcExit;
    } 
    ret = jsonGetMsgRet(resMsg, &msgRet);
    if(ret != CA_OK || msgRet != 100) {
        ret = USR_MSG_ERROR;
        goto funcExit;
    }

    ret = USR_MSG_OK;
    
funcExit:
    if(resMsg) {
        if(resMsg->data) free(resMsg->data);
        free(resMsg);
    }
    if(reqMsg) {
        if(reqMsg->data) free(reqMsg->data);
        free(reqMsg);
    }
    return ret;
}

eUsrRetCode ipcSetVideoEncHdler_XM(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    tUsrVideoEnc *paramIn = NULL;
    
    if(!paramIn_) goto fucExit;
    
    paramIn = (tUsrVideoEnc *)paramIn_;
    
    len = jsonBuildSetEncodeMsg(paramIn,&reqMsg);
    if(len <= 0 || reqMsg == NULL)  goto fucExit;
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonGetMsgRet(resMsg,&msgRet);
    if(ret == CA_ERROR || (ret == CA_OK && msgRet < 0)){
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    if (msgRet == 603)
    {
        ipcNeedRebootSet(1);
    }
    
    if(resMsg) {
        if(resMsg->data) free(resMsg->data);
        free(resMsg);
    }
    if(reqMsg) {
        if(reqMsg->data) free(reqMsg->data);
        free(reqMsg);
    }
    
    len = jsonBuildSetEncStaticMsg(&(paramIn->encProfile),&reqMsg);
    if(len <= 0 || reqMsg == NULL)  goto fucExit;
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonGetMsgRet(resMsg,&msgRet);
    if(ret == CA_ERROR || (ret == CA_OK && msgRet < 0)){
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    if (msgRet == 603)
    {
        ipcNeedRebootSet(1);
    }
    ret = USR_MSG_OK;
    
fucExit:
    if(resMsg) {
        if(resMsg->data) free(resMsg->data);
        free(resMsg);
    }
    if(reqMsg) {
        if(reqMsg->data) free(reqMsg->data);
        free(reqMsg);
    }
    return ret;
}

eUsrRetCode ipcSetVideoCapHdler_XM(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    tMsg *reqExMsg = NULL;
    tMsg *resExMsg = NULL;
    int msgRet = -1;
    tUsrVideoCap *paramIn = NULL;
    
    if(!paramIn_) goto fucExit;
    
    paramIn = (tUsrVideoCap *)paramIn_;
    
    len = jsonBuildSetCameraParamMsg(paramIn,&reqMsg);
    if(len <= 0 || reqMsg == NULL)  goto fucExit;
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonGetMsgRet(resMsg,&msgRet);
    if(ret == CA_ERROR || (ret == CA_OK && msgRet != 100)){
        ret = USR_MSG_ERROR;
        goto fucExit;
    }

    len = jsonBuildSetCameraParamExMsg(paramIn,&reqExMsg);
    if(len <= 0 || reqExMsg == NULL)  goto fucExit;
    ret = ipcMsgRequestHdler(reqExMsg,&resExMsg,msTimeout);
    if(ret <= 0 || resExMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonGetMsgRet(resExMsg,&msgRet);
    if(ret == CA_ERROR || (ret == CA_OK && msgRet != 100)){
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    if(resMsg) {
        if(resMsg->data) free(resMsg->data);
        free(resMsg);
    }
    if(reqMsg) {
        if(reqMsg->data) free(reqMsg->data);
        free(reqMsg);
    }
    if(resExMsg) {
        if(resExMsg->data) free(resExMsg->data);
        free(resExMsg);
    }
    if(reqExMsg) {
        if(reqExMsg->data) free(reqExMsg->data);
        free(reqExMsg);
    }
    return ret;
}

eUsrRetCode ipcGetVideoWidgetHdler_XM(void *paramOut_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    tUsrVideoWidget *paramOut = NULL;
    
    if(!paramOut_) goto fucExit;
    
    paramOut = (tUsrVideoWidget *)paramOut_;
    
    len = jsonBuildGetVideoWidgetMsg(&reqMsg);
    if(len <= 0 || reqMsg == NULL)  goto fucExit;
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonParseVideoWidgetMsg(resMsg,paramOut);
    if(ret != CA_OK) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    if(resMsg) {
        if(resMsg->data) free(resMsg->data);
        free(resMsg);
    }
    if(reqMsg) {
        if(reqMsg->data) free(reqMsg->data);
        free(reqMsg);
    }
    return ret;
}

eUsrRetCode ipcSetVideoWidgetHdler_XM(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    tUsrVideoWidget *paramIn = NULL;
    
    if(!paramIn_) goto fucExit;
    
    paramIn = (tUsrVideoWidget *)paramIn_;
    
    len = jsonBuildSetVideoWidgetMsg(paramIn,&reqMsg);
    if(len <= 0 || reqMsg == NULL)  goto fucExit;
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonGetMsgRet(resMsg,&msgRet);
    if(ret == CA_ERROR || (ret == CA_OK && msgRet != 100)){
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    if(resMsg) {
        if(resMsg->data) free(resMsg->data);
        free(resMsg);
    }
    if(reqMsg) {
        if(reqMsg->data) free(reqMsg->data);
        free(reqMsg);
    }
    return ret;
}

eUsrRetCode ipcSetTimeHdler_XM(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    tUsrTime *paramIn = NULL;
    
    if(!paramIn_) goto fucExit;
    
    paramIn = (tUsrTime *)paramIn_;
    
    len = jsonBuildSetTimeMsg(paramIn,&reqMsg);
    if(len <= 0 || reqMsg == NULL)  goto fucExit;
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonGetMsgRet(resMsg,&msgRet);
    if(ret == CA_ERROR || (ret == CA_OK && msgRet < 0)){
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
    if(resMsg) {
        if(resMsg->data) free(resMsg->data);
        free(resMsg);
    }
    if(reqMsg) {
        if(reqMsg->data) free(reqMsg->data);
        free(reqMsg);
    }
    return ret;
}

eUsrRetCode ipcRebootHdler_XM(int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    
    len = jsonBuildRebootMsg(&reqMsg);
    if(len <= 0 || reqMsg == NULL)  {
        goto fucExit;
    }
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonGetMsgRet(resMsg,&msgRet);
    if(ret == CA_ERROR || (ret == CA_OK && msgRet < 0)){
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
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

eUsrRetCode ipcGetRecordHdler_XM(void *paramOut_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    tUsrRecord *paramOut = NULL;
    
    if(!paramOut_) goto fucExit;
    
    paramOut = (tUsrRecord *)paramOut_;
    
    len = jsonBuildGetRecordMsg(&reqMsg);
    if(len <= 0 || reqMsg == NULL) {
        goto fucExit;
    }
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonParseRecordMsg(resMsg,paramOut);
    if(ret != CA_OK) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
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

eUsrRetCode ipcSetRecordHdler_XM(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    tUsrRecord *paramIn = NULL;
    
    if(!paramIn_) {
        goto fucExit;
    }
    
    paramIn = (tUsrRecord *)paramIn_;
    
    len = jsonBuildSetRecordMsg(paramIn,&reqMsg);
    if(len <= 0 || reqMsg == NULL) {
        goto fucExit;
    }
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonGetMsgRet(resMsg,&msgRet);
    if(ret == CA_ERROR || (ret == CA_OK && msgRet != 100)){
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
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

eUsrRetCode ipcGetAutoMaintainHdler_XM(void *paramOut_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    tUsrAutoMaintain *paramOut = NULL;
    
    if(!paramOut_) goto fucExit;
    
    paramOut = (tUsrAutoMaintain *)paramOut_;
    
    len = jsonBuildGetAutoMaintainMsg(&reqMsg);
    if(len <= 0 || reqMsg == NULL) {
        goto fucExit;
    }
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonParseAutoMaintainMsg(resMsg,paramOut);
    if(ret != CA_OK) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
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

eUsrRetCode ipcSetAutoMaintainHdler_XM(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    tUsrRecord *paramIn = NULL;
    
    if(!paramIn_) {
        goto fucExit;
    }
    
    paramIn = (tUsrRecord *)paramIn_;
    
    len = jsonBuildSetAutoMaintainMsg(paramIn,&reqMsg);
    if(len <= 0 || reqMsg == NULL) {
        goto fucExit;
    }
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonGetMsgRet(resMsg,&msgRet);
    if(ret == CA_ERROR || (ret == CA_OK && msgRet != 100)){
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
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

eUsrRetCode ipcGetOnlineUpgradeHdler_XM(void *paramOut_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    tUsrOnlineUpgrade *paramOut = NULL;
    
    if(!paramOut_) goto fucExit;
    
    paramOut = (tUsrOnlineUpgrade *)paramOut_;
    
    len = jsonBuildGetOnlineUpgradeMsg(&reqMsg);
    if(len <= 0 || reqMsg == NULL) {
        goto fucExit;
    }
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonParseOnlineUpgradeMsg(resMsg,paramOut);
    if(ret != CA_OK) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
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

eUsrRetCode ipcSetOnlineUpgradeHdler_XM(void *paramIn_, int msTimeout)
{
    int ret = USR_MSG_ERROR;
    int len = 0;
    tMsg *reqMsg = NULL;
    tMsg *resMsg = NULL;
    int msgRet = -1;
    tUsrOnlineUpgrade *paramIn = NULL;
    
    if(!paramIn_) {
        goto fucExit;
    }
    
    paramIn = (tUsrOnlineUpgrade *)paramIn_;
    
    len = jsonBuildSetOnlineUpgradeMsg(paramIn,&reqMsg);
    if(len <= 0 || reqMsg == NULL) {
        goto fucExit;
    }
    ret = ipcMsgRequestHdler(reqMsg,&resMsg,msTimeout);
    if(ret <= 0 || resMsg == NULL) {
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = jsonGetMsgRet(resMsg,&msgRet);
    if(ret == CA_ERROR || (ret == CA_OK && msgRet != 100)){
        ret = USR_MSG_ERROR;
        goto fucExit;
    }
    ret = USR_MSG_OK;
    
fucExit:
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

