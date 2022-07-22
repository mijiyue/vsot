#include "egsMain.h"
#include "logApi.h"
#include "egsApi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

STATIC char *egsInforLogName = "egs.inform";

status_t egsInformRelayClose(egsRelayOpenInfo_t *info)
{
    egsMsgInfo_t msg;

    if (NULL == info)
    {
        return ERROR;
    }

    logDebug(egsInforLogName, "%s ", __FUNCTION__);    

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_RELAY_CLOSE;
    memcpy(&msg.u.openInfo, info, sizeof(egsRelayOpenInfo_t));
    
    return egsMsgSend(&msg);
}


status_t egsInformRelayOpen(egsRelayOpenInfo_t *info)
{
    egsMsgInfo_t msg;

    if (NULL == info)
    {
        return ERROR;
    }

    logDebug(egsInforLogName, "%s ", __FUNCTION__);    

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_RELAY_OPEN;
    memcpy(&msg.u.openInfo, info, sizeof(egsRelayOpenInfo_t));
    
    return egsMsgSend(&msg);
}

status_t egsInformFace(egsFaceValue_t *faceInfo)
{
    egsMsgInfo_t msg;
    int32_t ret;

    logDebug(egsInforLogName, "%s faceId=%llu", __FUNCTION__, faceInfo->faceId); 

    if (NULL == faceInfo->facePicData || NULL == faceInfo->scenePicData)
    {
        logError(egsInforLogName, "%s picData error !", __FUNCTION__); 
        return ERROR;
    }

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    ret = egsPicSave(faceInfo->facePicData, faceInfo->facePicSize, EGS_PICTURE_LOGS_PATH, msg.u.faceInfo.picPath);
    if (ret == ERROR)
    {
        logError(egsInforLogName, "%s picData save error !", __FUNCTION__); 
    }

    ret = egsPicSave(faceInfo->scenePicData, faceInfo->scenePicSize, EGS_SCENE_LOGS_PATH, msg.u.faceInfo.scenePicPath);
    if (ret == ERROR)
    {
        logError(egsInforLogName, "%s picData save error !", __FUNCTION__); 
    }
    
    msg.event = EGS_EVENT_FACE_RECV;
    msg.u.faceInfo.faceId = faceInfo->faceId;
    msg.u.faceInfo.temperature = faceInfo->temperature;
    msg.u.faceInfo.masks = faceInfo->masks;
    msg.u.faceInfo.faceSimilarity = faceInfo->faceSimilarity;
    msg.u.faceInfo.faceRect = faceInfo->faceRect;
    
    return egsMsgSend(&msg);
}

status_t egsInformIdentityCard(idCardInfo_t *info)
{
    egsMsgInfo_t msg;
    int32_t ret;

    logDebug(egsInforLogName, "%s ", __FUNCTION__); 

    if (NULL == info)
    {
        logError(egsInforLogName, "%s info error !", __FUNCTION__); 
        return ERROR;
    }

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_IDENTITY_RECV;
    msg.u.identityInfo.info = uMalloc(sizeof(idCardInfo_t));
    if (NULL == msg.u.identityInfo.info)
    {
        logError(egsInforLogName, "%s malloc error !", __FUNCTION__); 
        return ERROR;
    }
    memcpy(msg.u.identityInfo.info, info, sizeof(idCardInfo_t));
    
    return egsMsgSend(&msg);
}


status_t egsInformCard(egsCardReaderType_e type, char *cardNumber)
{
    egsMsgInfo_t msg;

    logDebug(egsInforLogName, "%s type=%d,number=%s", __FUNCTION__, type, cardNumber);
    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_CARD_RECV;
    msg.u.cardInfo.type = type;
    uStrSafeCopy(msg.u.cardInfo.cardId, EGS_CARD_NUMBER_MAX_LEN, cardNumber);

    egsMsgSend(&msg);

    return OK;
}

status_t egsInformKey(vCoreKey_e key, vCoreKeyStatus_e status)
{
    egsMsgInfo_t msg;
    egsRelayOpenInfo_t openInfo;
    int32_t keypadMode = egsConfigKeypadModeGet();
    int32_t callState = cfmCallStateGet(currentCallGet());
    egsStatus_e egsStatus = egsStatusGet();
    
    int32_t ret = ERROR;

    logDebug(egsInforLogName, "%s key=%d,status=%d,keypadMode=%d,callState=%d", __FUNCTION__, key, status, keypadMode,callState);    

    if (key>=KEY_SWITCH1 && key<=KEY_SWITCH_MAX)
    {
        if (status == KEY_STATUS_PRESSED)
        {
            memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
            openInfo.result = RELAY_OPEN_SUCCESS;
            openInfo.type = RELAY_OPEN_TYPE_INDOOR;
            openInfo.relayIndex = key-KEY_SWITCH1;
            egsInformRelayOpen(&openInfo);
        }
        ret = OK;
    }
    else if (egsIsDtmfCheck(key) || key==KEY_LOCK)
    {
        if (keypadMode==KEYPAD_MODE_DISABLE)
        {
            ret = OK;
        }
        else if (callState == CALL_STATE_IDLE)
        {
            if (key==KEY_LOCK || egsStatus==EGS_STATUS_KEYPAD_INPUT || keypadMode==KEYPAD_MODE_PWD_ONLY || keypadMode==KEYPAD_MODE_PWD_DIAL)
            {
                if (status == KEY_STATUS_RELEASED)
                {
                    memset(&msg, 0, sizeof(egsMsgInfo_t));
                    msg.event = EGS_EVENT_KEYPAD_INPUT;
                    msg.u.keypadInfo.key = key;
                    egsMsgSend(&msg);
                }
                ret = OK;
            }
        }
    }
    else if (key==KEY_RELEASE || key==KEY_CANCEL || key==KEY_EXIT)
    {
        if (egsStatus!=EGS_STATUS_NORMAL && egsStatus!=EGS_STATUS_REMOTE_INPUT)
        {
            if (status == KEY_STATUS_RELEASED)
            {
                egsInformStatusUpdate(EGS_STATUS_NORMAL);
            }
            ret = OK;
        }
    }

    logDebug(egsInforLogName, "%s ret=%d", __FUNCTION__, ret);
    return ret;
}

status_t egsInformPwd(char *pwd)
{
    egsMsgInfo_t msg;

    if (NULL==pwd || strlen(pwd)==0)
    {
        logWarn(egsInforLogName, "%s pwd error", __FUNCTION__); 
        return ERROR;
    }

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_PWD_RECV;
    uStrSafeCopy(msg.u.pwdInfo.pwd, EGS_DTMF_MAX_LEN, pwd);
    egsMsgSend(&msg);

    return OK;
}

status_t egsInformQrCode(char *qrCodeString, egsQrCodeDetectMode_e mode)
{
    egsMsgInfo_t msg;

    if (NULL==qrCodeString || strlen(qrCodeString)==0)
    {
        logWarn(egsInforLogName, "%s qrCodeString error", __FUNCTION__); 
        return ERROR;
    }
    
    if (egsMultiCheckQrStringRecv() > 0)
    {
        logWarn(egsInforLogName, "%s is multi check mode, do nothing", __FUNCTION__); 
        return ERROR;
    }

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_QRCODE_RECV;
    msg.u.qrCodeInfo.mode = mode;
    
    uStrSafeCopy(msg.u.qrCodeInfo.qrString, EGS_BUFFER_LEN_1024_BYTES, qrCodeString);
    egsMsgSend(&msg);
    
    return OK;
}


status_t egsInformStatusUpdate(egsStatus_e status)
{
    egsMsgInfo_t msg;

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_STATUS_UPDATE;
    msg.u.statusInfo.status = status;

    egsMsgSend(&msg);

    return OK;
}

