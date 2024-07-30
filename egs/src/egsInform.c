#include "egsMain.h"
#include "imApi.h"
#include "pfmSoftkey.h"
#include "logApi.h"
#include "egsApi.h"
#include "nmApi.h"
#include "vSotConfigItem.h"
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

status_t egsInformStatusUpdate(egsStatus_e status)
{
    egsMsgInfo_t msg;

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_STATUS_UPDATE;
    msg.u.statusInfo.status = status;

    egsMsgSend(&msg);

    return OK;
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
    int facePictureDisplayMode = 0;

    logDebug(egsInforLogName, "%s faceId=%llu", __FUNCTION__, faceInfo->faceId); 

    if (NULL == faceInfo->facePicData || NULL == faceInfo->scenePicData)
    {
        logError(egsInforLogName, "%s picData error !", __FUNCTION__); 
        return ERROR;
    }

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    facePictureDisplayMode = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_FACE_SETTING, CONFIG_VSOT_FACE_PICTURE_DISPLAY_MODE);
    if (FACE_PICTURE_NOT_DISPLAY != facePictureDisplayMode)
    {
        ret = egsPicSave(faceInfo->facePicData, faceInfo->facePicSize, EGS_PICTURE_LOGS_SUCCESS_FACE_PATH, msg.u.faceInfo.picPath);
        if (ret == ERROR)
        {
            logError(egsInforLogName, "%s picData save error !", __FUNCTION__); 
        }

        ret = egsPicSave(faceInfo->scenePicData, faceInfo->scenePicSize, EGS_SUCCESS_SCENE_LOGS_PATH, msg.u.faceInfo.scenePicPath);
        if (ret == ERROR)
        {
            logError(egsInforLogName, "%s picData save error !", __FUNCTION__); 
        }
    }
    else
    {
        /*do nothing*/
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

status_t egsInformQrCodeCard(egsCardReaderType_e type, char *cardNumber,char *qrCodeStr)
{
    egsMsgInfo_t msg;

    logDebug(egsInforLogName, "%s type=%d,number=%s", __FUNCTION__, type, cardNumber);
    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_CARD_RECV;
    msg.u.cardInfo.type = type;
    uStrSafeCopy(msg.u.cardInfo.cardId, EGS_CARD_NUMBER_MAX_LEN, cardNumber);
    uStrSafeCopy(msg.u.cardInfo.qrCode, EGS_BUFFER_LEN_128_BYTES, qrCodeStr);

    egsMsgSend(&msg);

    return OK;
}

status_t egsInformBluetoothUsrId(egsCardReaderType_e type, char *cardNumber)
{
    egsMsgInfo_t msg;
    if (NULL == cardNumber)
    {
        return ERROR;
    }
    logDebug(egsInforLogName, "%s type=%d,number=%s", __FUNCTION__, type, cardNumber);
    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_BLUETOOTH_RECV;
    msg.u.cardInfo.type = type;
    uStrSafeCopy(msg.u.cardInfo.bluetoothUsrId, EGS_CARD_NUMBER_MAX_LEN, cardNumber);

    egsMsgSend(&msg);

    return OK;
}
status_t egsInformKey(vCoreKey_e key, vCoreKeyStatus_e status)
{
    egsMsgInfo_t msg;
    egsRelayOpenInfo_t openInfo;
    cfmDialedNumInfo_t numInfo;
    cfmCallInfo_t *callInfo = NULL;
    int32_t keypadMode = egsConfigKeypadModeGet();
    int32_t callChan = currentCallGet();
    int32_t callState = cfmCallStateGet(callChan);
    egsStatus_e egsStatus = egsStatusGet();
    imCoreAppState_e curAppState = imAppGetCurrentState();
    char phoneNumber[EGS_DTMF_MAX_LEN] = {'\0'};
    vCoreKey_e newKey = KEY_INVALID;
    int32_t ret = ERROR;

    logDebug(egsInforLogName, "%s key=%d,status=%d,egsStatus=%d,callState=%d", 
        __FUNCTION__, key, status, egsStatus,callState);    

    if (TRUE==nmDefaultMacCheck())
    {
        return ERROR;
    }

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
    else if (keypadMode==KEYPAD_MODE_DISABLE)
    {
        logInfo(egsInforLogName, "%s keypad disable \n", __FUNCTION__);
        ret = OK;
    }
    else if (curAppState==IMCORE_APP_STATE_IDLE && status == KEY_STATUS_RELEASED)
    {
        if (egsStatusIsMultiCheck(egsStatus))
        {
            if (egsIsDtmfCheck(key) || key==KEY_LOCK || key==KEY_DIAL || key==KEY_SEND 
                || key==KEY_HANDFREE || key==KEY_RELEASE || key==KEY_CANCEL || key==KEY_EXIT)
            {
                memset(&msg, 0, sizeof(egsMsgInfo_t));
                msg.event = EGS_EVENT_KEYPAD_INPUT;
                msg.u.keypadInfo.key = key;
                egsMsgSend(&msg);
                ret = OK;
            }
        }
        else if (callState==CALL_STATE_IDLE)
        {
            if (egsStatus==EGS_STATUS_KEYPAD_INPUT)
            {
                if (egsIsDtmfCheck(key) || key==KEY_LOCK)
                {
                    memset(&msg, 0, sizeof(egsMsgInfo_t));
                    msg.event = EGS_EVENT_KEYPAD_INPUT;
                    msg.u.keypadInfo.key = key;
                    egsMsgSend(&msg);
                    return OK;
                }

                if (OK == egsGetDtmfBuf(phoneNumber))
                {
                    if (key==KEY_DIAL || key==KEY_SEND || key==KEY_HANDFREE)
                    {
                        memset(&numInfo, 0, sizeof(cfmDialedNumInfo_t));
                        numInfo.cursor = strlen(phoneNumber);
                        numInfo.line = -1;
                        uStrSafeCopy(numInfo.dialedNumber, E164_LEN_MAX, phoneNumber);
                        logDebug(egsInforLogName, "%s: call %s \n", __FUNCTION__, numInfo.dialedNumber);
                        if (makeCall(&numInfo) < 0)
                        {
                            logInfo(egsInforLogName, "%s: make call error\n", __FUNCTION__);
                        }
                        egsInformStatusUpdate(EGS_STATUS_NORMAL);
                        ret = OK;
                    }
                    else if (key==KEY_RELEASE || key==KEY_CANCEL || key==KEY_EXIT)
                    {
                        egsInformStatusUpdate(EGS_STATUS_NORMAL);
                        ret = OK;
                    }
                }
                else 
                {
                    if (key==KEY_RELEASE || key==KEY_CANCEL || key==KEY_EXIT)
                    {
                        egsInformStatusUpdate(EGS_STATUS_NORMAL);
                        ret = OK;
                    }
                }
            }
            else if (egsStatus==EGS_STATUS_NORMAL)
            {
                if ((egsIsDtmfCheck(key) && (keypadMode==KEYPAD_MODE_PWD_ONLY 
                || keypadMode==KEYPAD_MODE_PWD_DIAL)) || key==KEY_LOCK)
                {
                    if(TRUE == egsConfigAsteriskKeypadModeGet() && key == KEY_STAR && keypadMode == KEYPAD_MODE_PWD_DIAL)
                    {
                        dmKeyGenerateJob(KEY_HANDFREE);
                    }
                    else
                    {
                        memset(&msg, 0, sizeof(egsMsgInfo_t));
                        msg.event = EGS_EVENT_KEYPAD_INPUT;
                        msg.u.keypadInfo.key = key;
                        egsMsgSend(&msg);
                    }

                    ret = OK;
                }
                else if (TRUE == egsConfigAsteriskKeypadModeGet() && egsIsDtmfCheck(key) && keypadMode == KEYPAD_MODE_DIAL_PWD && key == KEY_STAR)
                {
                    egsInformStatusUpdate(EGS_STATUS_KEYPAD_INPUT);
                    ret = OK;
                }
                else
                {
                }
            }
        }
        else if (callState==CALL_STATE_DIALING)
        {  
            if (key==KEY_LOCK)
            {
                getCallInfo(callChan, &callInfo);
                imCallKeyPrcocess(KEY_RELEASE, status);

                if (strlen(callInfo->dialedNumInfo.dialedNumber) != 0)
                {
                    memset(&msg, 0, sizeof(egsMsgInfo_t));
                    msg.event = EGS_EVENT_PWD_RECV;
                    snprintf(msg.u.pwdInfo.pwd, EGS_DTMF_MAX_LEN, callInfo->dialedNumInfo.dialedNumber);
                    egsMsgSend(&msg);
                }
                else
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
    
    uStrSafeCopy(msg.u.qrCodeInfo.qrString, EGS_QR_STRING_BUFFER_LEN_BYTES, qrCodeString);
    egsMsgSend(&msg);
    
    return OK;
}


