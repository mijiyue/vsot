#include "egsMain.h"
#include "logApi.h"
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

status_t egsInformFace(int32_t faceId, char *picPath)
{
    egsMsgInfo_t msg;

    logDebug(egsInforLogName, "%s faceId=%d,picPath=%s", __FUNCTION__, faceId, picPath?picPath:"null");    

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_FACE_RECV;
    msg.u.faceInfo.faceId = faceId;
    uStrSafeCopy(msg.u.faceInfo.picPath, EGS_PATH_LEN, picPath);
    
    return egsMsgSend(&msg);
}

status_t egsInformCard(int32_t cardReaderIndex, char *cardNumber)
{
    egsMsgInfo_t msg;

    logDebug(egsInforLogName, "%s index=%d,number=%s", __FUNCTION__, cardReaderIndex, cardNumber);
    
    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_CARD_RECV;
    msg.u.cardInfo.index = cardReaderIndex;
    uStrSafeCopy(msg.u.cardInfo.cardId, EGS_CARD_NUMBER_MAX_LEN, cardNumber);

    egsMsgSend(&msg);

    return OK;
}

status_t egsInformLocalDtmf(vCoreKey_e key, vCoreKeyStatus_e status)
{
    egsMsgInfo_t msg;

    logDebug(egsInforLogName, "%s key=%d,status=%d", __FUNCTION__, key, status);    

    if (status != KEY_STATUS_RELEASED)
    {
        logInfo(egsInforLogName, "%s status %d no processing ", __FUNCTION__, status);
        return ERROR;
    }

    if (egsIsDtmfCheck(key) && cfmCallStateGet(currentCallGet()) == CALL_STATE_IDLE)
    {
        memset(&msg, 0, sizeof(egsMsgInfo_t));
        msg.event = EGS_EVENT_DTMF_RECV;
        msg.u.dtmfInfo.chan = EGS_CHAN_LOCAL_INPUT;
        msg.u.dtmfInfo.dtmf = dmKeyToChar(key);
        egsMsgSend(&msg);
        return OK;
    }

    logDebug(egsInforLogName, "%s no processing", __FUNCTION__, key, status);
    return ERROR;
}


