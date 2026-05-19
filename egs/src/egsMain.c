/**
 * @file egsMain.c
 * @brief EGS 主处理模块
 * @author Candy 2020-03-30
 */
 
#include "egsConfig.h"
#include "egsMain.h"
#include "egsDbApi.h"
#include "egsApi.h"
#include "imDeviceApi.h"
#include "imPushXmlApi.h"
#include "vSotConfigItem.h"
#include "imApi.h" 
#include "imCtiApi.h"
#include "cfmApi.h"
#include "pfmTimePlan.h"
#include "tr069Api.h"
#include "vSotBaseDefs.h"
#include "mqttApi.h"

#include "securityApi.h"
#include "storageReset.h"
#include "logApi.h"
#include "uString.h"
#include "uEvent.h"
#include "uTimer.h"
#include "osaMsg.h"
#include "osaTask.h"
#include "osaSem.h"
#include "osaSystem.h"
#include "coreKeyDefs.h"
#include "uMem.h"
#include "mtHttp.h"
#include "uParaUrl.h"
#include "uEvent.h"
#include "relayLogs.h"
#include "egsUtils.h"
#include "curlService.h"
#include "cJSON.h"
#include "configItemDefine.h"
#include "mqttApi.h"
#include "ctiApi.h"
#include "duressAlarmApi.h"
#include "lcApi.h"


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <arpa/inet.h>
#include <zlib.h>
#include <openssl/aes.h>
#include <openssl/evp.h>
#include <openssl/bio.h>
#include <openssl/buffer.h>
#include <dirent.h>

/**
 * @brief 注册到CFM模块的名字
 */
#define EGSCALL_REGISTER_CFM_NAME    "egs"

#define EGS_HEALTH_CODE_PERMISSION_GET_URL      "http://127.0.0.1:8888/v1/api/health-data"

/*健康码结果显示*/
#define EGS_HEALTH_CODE_GREEN_RESULT    "未见异常"
#define EGS_HEALTH_CODE_YELLOW_RESULT   "居家观察"
#define EGS_HEALTH_CODE_RED_RESULT      "医学观察"

#define EGS_HEALTH_CODE_STATUS_GREEN        "00"
#define EGS_HEALTH_CODE_STATUS_GREY         "01"
#define EGS_HEALTH_CODE_STATUS_YELLOW       "10"
#define EGS_HEALTH_CODE_STATUS_RED          "11"
#define EGS_HTTP_SNAPSHOT_PATH              "/userdata"
#define EGS_SIPINFO_PREFIX                  "#01"

STATIC status_t egsPwdReceivedProcess(egspwdRecvInfo_t *info);
STATIC void egsRelayClose(egsRelayOpenInfo_t *closeInfo, relayIndex_e relay, relayIndex_e *relaySign, relayIndex_e *relayReport);
STATIC void egsRelayOpenSuccess(egsRelayOpenInfo_t *openInfo, relayIndex_e relayIndex, relayIndex_e *relaySign, relayIndex_e *relayReport);

STATIC MSG_Q_ID gEgsMsgQ = NULL;
STATIC bool_t gEgsInitialized = FALSE;
STATIC egsContext_t gEgsContext;
STATIC egsFaceCtrlFunc_t gEgsFaceCtrlFunc;
STATIC egsWiegandCtrlFunc_t gEgsWiegandCtrlFunc;
STATIC egsHealthCodeInfoFunc_t gEgsHealthCodeInfoFunc;
STATIC egsBluetoothOpenDoorCb  gEgsBluetoothOpenDoorFunc;
STATIC egsSnapshotCallback  gEgsSnapshotFunc;
STATIC int32_t egsAutoOpenCount[RELAY_MAX];   /*记录对应门的自动执行个数*/

static int32_t gEgsDoorForcedOpenFlag[RELAY_MAX] = {0};

STATIC char gEgsMultiMap[EGS_MULTI_MAX][NAME_LEN_MAX] = 
{
    EGS_CARD_STR,
    EGS_PWD_STR,
    EGS_FACE_STR,
    EGS_QR_CODE_STR,
    EGS_ID_CARD_STR,
    EGS_TEMP_STR,
    EGS_HEALTH_CODE_STR,
    EGS_MASK_STR,
};

STATIC char *egsMainLogName = "egs.main";

status_t egsGetDtmfBuf(char* value)
{
    if (NULL == value || 0 == strlen(gEgsContext.dtmfBuf))
    {
        return ERROR;
    }
    
    sprintf(value, "%s", gEgsContext.dtmfBuf);

    return OK;
}

STATIC status_t egsRemoveIdCardInfoFile()
{
    if (-1 != access(ID_CARD_INFO_FILE_PATH, F_OK))
    {
        remove(ID_CARD_INFO_FILE_PATH);
    }

    return OK;
}

STATIC int32_t egsMultiCheckTypeGet(char *value)
{
    int i = 0;
    
    while (i < EGS_MULTI_MAX)
    {
        if (strncasecmp(gEgsMultiMap[i], value, strlen(gEgsMultiMap[i])) == 0)
        {
            break;
        }
        i++;
    }
    return i;
}

STATIC char *egsMultiCheckValueGet(int32_t type)
{
    int i = 0;

    if (type>=EGS_MULTI_CARD && type<EGS_MULTI_MAX)
    {
        return gEgsMultiMap[type];
    }
    
    return NULL;
}

STATIC int32_t egsMultiCheckPassItemCopy(char *value)
{
    if (NULL == value || NULL == gEgsContext.multiInfo)
    {
        return ERROR;
    }

    if (strlen(gEgsContext.multiInfo->multiPassItem) == 0)
    {
        uStrSafeCopy(gEgsContext.multiInfo->multiPassItem, FILE_PATH_LEN_MAX, value);
    }
    else
    {
        uStrSafeCat(gEgsContext.multiInfo->multiPassItem, FILE_PATH_LEN_MAX, ";");
        uStrSafeCat(gEgsContext.multiInfo->multiPassItem, FILE_PATH_LEN_MAX, value);
    }

    return OK;
}


STATIC int32_t egsRelayExtraItemCopy(char *value, char *extra, char *header, uint32_t len)
{
    if (NULL == value || NULL == extra || NULL == header || (0 == strlen(value)))
    {
        return ERROR;
    }

    if (strlen(extra) == 0)
    {
        uStrSafeCopy(extra, len, header);
        uStrSafeCat(extra, len, value);
    }
    else
    {
        uStrSafeCat(extra, len, ";");
        uStrSafeCat(extra, len, header);
        uStrSafeCat(extra, len, value);
    }

    return OK;
}

STATIC status_t egsDtmfInputClear()
{
    logDebug(egsMainLogName, "%s \n", __FUNCTION__);
    if (gEgsContext.dtmfTimerId > 0)
    {
        uTimerDel(gEgsContext.dtmfTimerId);
        gEgsContext.dtmfTimerId = 0;
    }
    gEgsContext.callChan = -1;
    memset(gEgsContext.dtmfBuf, 0, sizeof(gEgsContext.dtmfBuf));
    memset(gEgsContext.number, 0, sizeof(gEgsContext.number));
    return OK;
}

STATIC void egsReportInfoShow(egsReportInfo_t *reportInfo)
{
    if (NULL == reportInfo)
    {
        logDebug(egsMainLogName, "%s reportInfo error \n", __FUNCTION__);
        return;
    }
    logDebug(egsMainLogName, "%s type=%s \n", __FUNCTION__, egsReportToString(reportInfo->type)); 
    switch(reportInfo->type)
    {
        case EGS_REPORT_STATUS_UPDATE:
        {
            logDebug(egsMainLogName, "%s preStatus=%s,newStatus=%s\n", __FUNCTION__, 
                egsStatusToString(reportInfo->u.statusInfo.preStatus), egsStatusToString(reportInfo->u.statusInfo.newStatus)); 
            break;
        }
        case EGS_REPORT_KEYPAD_INPUT:
        {
            logDebug(egsMainLogName, "%s dtmf=%c,dtmfBuf=%s\n", __FUNCTION__, reportInfo->u.keypadInfo.dtmf, reportInfo->u.keypadInfo.dtmfBuf); 
            break;
        }
        case EGS_REPORT_RELAY_OPEN:
        case EGS_REPORT_RELAY_CLOSE:
        {
            logDebug(egsMainLogName, "%s always=%d,result=%d,type=%d,index=%d,name=%s,extra=%s\n", 
                __FUNCTION__,reportInfo->u.openInfo.isAlways,reportInfo->u.openInfo.result,reportInfo->u.openInfo.type,reportInfo->u.openInfo.relayIndex,
                reportInfo->u.openInfo.userName,reportInfo->u.openInfo.extra);
            break;
        }
        case EGS_REPORT_CARD_ADD:
        case EGS_REPORT_CARD_DEL:
        {
            logDebug(egsMainLogName, "%s result=%d,CardReadType=%d,cardNumber=%s\n", 
                __FUNCTION__,reportInfo->u.cardInfo.result,reportInfo->u.cardInfo.type,reportInfo->u.cardInfo.cardNumber);
            break;
        }
        default:
            break;
    }
}

status_t egsGeneratePicName(char *fileName)
{
    char timeStr[64] = {0};
    time_t now;
    struct tm tmNow;

    time(&now);
    localtime_r(&now, &tmNow);
    strftime(timeStr, sizeof(timeStr), "%Y-%m-%d-%H-%M-%S", &tmNow);
    snprintf(fileName, FILE_NAME_LEN_MAX, "%s_Snapshot.jpeg", timeStr);
}

STATIC status_t egsReport(egsReportType_e type, addr_t param)
{
    egsReportInfo_t reportInfo;
    int32_t snapshotMode = securityConfigIncludeSnapshotEnableGet();
    int32_t relayLogSeverType = securityConfigRelayLogSeverTypeGet();
    int32_t snapshotResult = ERROR;
    char fileName[FILE_NAME_LEN_MAX] = {0};
    int32_t facePictureDisplayMode = configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_FACE_SETTING, CONFIG_VSOT_FACE_PICTURE_DISPLAY_MODE);
    int32_t shouldTriggerSnapshot = FALSE;
    int32_t includeFaceRecognition = FALSE;
    if (NULL == param)
    {
        logError(egsMainLogName, "%s param error ! \n", __FUNCTION__); 
        return ERROR;
    }

    logDebug(egsMainLogName, "%s type=%s \n", __FUNCTION__, egsReportToString(type)); 

    memset(&reportInfo, 0, sizeof(egsReportInfo_t));
    reportInfo.type = type;
    switch(type)
    {
        case EGS_REPORT_STATUS_UPDATE:
        {
            memcpy(&reportInfo.u.statusInfo, param, sizeof(egsStatusReport_t));
            break;
        }
        case EGS_REPORT_KEYPAD_INPUT:
        {
            memcpy(&reportInfo.u.keypadInfo, param, sizeof(egsKeypadReport_t));
            break;
        }
        case EGS_REPORT_RELAY_OPEN:
        case EGS_REPORT_RELAY_CLOSE:
        {
            memcpy(&reportInfo.u.openInfo, param, sizeof(egsRelayOpenInfo_t));
            break;
        }
        case EGS_REPORT_CARD_ADD:
        case EGS_REPORT_CARD_DEL:
        case EGS_REPORT_CARD_NUMBER_INPUT:
        {
            memcpy(&reportInfo.u.cardInfo, param, sizeof(egsCardReport_t));
            break;
        }
        default:
            break;
    }

    //egsReportInfoShow(&reportInfo);

    includeFaceRecognition = (reportInfo.u.openInfo.type == RELAY_OPEN_TYPE_FACE || \
                              reportInfo.u.openInfo.type == RELAY_OPEN_TYPE_FACE_AND_CARD || \
                              reportInfo.u.openInfo.type == RELAY_OPEN_TYPE_FACE_AND_PWD);
    if ((snapshotMode & SECURITY_CONFIG_SNAPSHOT_SCENE_BIT) 
        && (EGS_LOG_SERVER_TYPE_HTTP_API == relayLogSeverType || EGS_LOG_SERVER_TYPE_FCMS == relayLogSeverType) 
        && type == EGS_REPORT_RELAY_OPEN)
    {
        if (!includeFaceRecognition || (includeFaceRecognition && facePictureDisplayMode == 0)) //人脸开门且开启显示模式有自己的抓图逻辑，不在此额外触发抓图
        {
            shouldTriggerSnapshot = TRUE;
        }
    }
    
    if(RELAY_OPEN_TYPE_REMOTEPWD == reportInfo.u.openInfo.type && 1 == configItemValueGetInteger(CONFIG_EGS_MODULE, "", CONFIG_EGS_REPORT_SIP_INFO_ENABLE))
    {
        egsReportDtmfResult(reportInfo.u.openInfo.result, reportInfo.u.openInfo.relayIndex);
    }

    if (shouldTriggerSnapshot && gEgsSnapshotFunc != NULL)
    {
        egsGeneratePicName(fileName);
        snapshotResult = gEgsSnapshotFunc(EGS_HTTP_SNAPSHOT_PATH, fileName);
        if(snapshotResult == OK)
        {
            memset(reportInfo.u.openInfo.extraSnapshotPicture, 0, sizeof(reportInfo.u.openInfo.extraSnapshotPicture));
            snprintf(reportInfo.u.openInfo.extraSnapshotPicture,sizeof(reportInfo.u.openInfo.extraSnapshotPicture), "%s/%s",EGS_HTTP_SNAPSHOT_PATH,fileName);
        }
        else
        {
            logError(egsMainLogName, "%s: snapshot failed ! \n", __FUNCTION__);
        }
    }

    uEventRaise(EGS_EVENT_REPORT, (int32_t *)&reportInfo, sizeof(egsReportInfo_t));

    if(type == EGS_REPORT_RELAY_OPEN && reportInfo.u.openInfo.result == RELAY_OPEN_SUCCESS)
    {
        liftControlOpenDoorMsgInfo_t liftControlOpenDoorMsg;
        uStrSafeCopy(liftControlOpenDoorMsg.ownerId, sizeof(liftControlOpenDoorMsg.ownerId), reportInfo.u.openInfo.userName);
        uStrSafeCopy(liftControlOpenDoorMsg.floorAccess, sizeof(liftControlOpenDoorMsg.floorAccess), reportInfo.u.openInfo.floorAccess);
        uEventRaise("LIFT_CONTROL_OPEN_DOOR_EVENT", (int32_t *)&liftControlOpenDoorMsg, sizeof(liftControlOpenDoorMsgInfo_t));
    }

    
    // uEventRaise(EGS_MQTT_AGENT_EVENT_REPORT, (int32_t *)&reportInfo, sizeof(egsReportInfo_t));
}

status_t egsReportDtmfResult(relayOpenResult_e result, relayIndex_e relayIndex)
{
    char sipInfo[8] = {0};
    snprintf(sipInfo, sizeof(sipInfo), "%s%d%d", EGS_SIPINFO_PREFIX, relayIndex, result);
    cfmCallSendInfo(gEgsContext.callChan, "text/plain", sipInfo);

    logDebug(egsMainLogName, "%s current chan is [%d], Report sipInfo is [%s]\n", __FUNCTION__, gEgsContext.callChan, sipInfo);

    return OK;
}

uint32_t egsMultiCheckQrStringRecv()
{
    return gEgsContext.qrStringTimerId;
}

egsStatus_e egsStatusGet()
{
    return gEgsContext.status;
}

bool_t egsStatusIsMultiCheck(egsStatus_e status)
{
    if (status>=EGS_STATUS_CHECK_START && status<=EGS_STATUS_CHECK_END)
    {
        return TRUE;
    }
    return FALSE;
}
STATIC status_t egsHealthCodeCheckIntervalTimer()
{
    egsRemoveIdCardInfoFile();
    
    gEgsContext.healtnCodeCheckStatus = TRUE;
    
    gEgsContext.healtnCodeTimerId = 0;

    return OK;
}

status_t egsStatusUpdate(egsStatus_e newStatus)
{
    egsStatusReport_t statusInfo;
    int32_t healthCodeRepeatSec = 0;

    logDebug(egsMainLogName, "%s curStatus=%s,newStatus=%s", 
        __FUNCTION__, egsStatusToString(gEgsContext.status), egsStatusToString(newStatus));

    if (newStatus == gEgsContext.status)
    {
        logDebug(egsMainLogName, "%s status same !\n", __FUNCTION__);
        return OK;
    }

    statusInfo.preStatus = gEgsContext.status;
    statusInfo.newStatus = newStatus;

    if (egsStatusIsMultiCheck(statusInfo.preStatus) && !egsStatusIsMultiCheck(statusInfo.newStatus))
    {
        memset(gEgsContext.openExtra,0,IM_EXTRA_DATA_LEN);
        if (gEgsContext.multiInfo)
        {
            if (gEgsContext.multiInfo->multiTimerId)
            {
                uTimerDel(gEgsContext.multiInfo->multiTimerId);
            }
            uFree(gEgsContext.multiInfo);
            gEgsContext.multiInfo = NULL;
        }

        if (statusInfo.preStatus == EGS_STATUS_CHECK_HEALTHCODE)
        {
            healthCodeRepeatSec = configItemValueGetInteger(CONFIG_UI_MODULE, "", CONFIG_UI_HEALTHCODE_DISPLAY_RESULT);
            if (healthCodeRepeatSec > 0)
            {
                gEgsContext.healtnCodeCheckStatus = FALSE;
                gEgsContext.healtnCodeTimerId = uTimerAddSec(egsHealthCodeCheckIntervalTimer, EGS_TIMER_HEALTHCODE_CHECK, healthCodeRepeatSec);
            }
            else
            {
                egsRemoveIdCardInfoFile();
            }
        }
        egsDtmfInputClear();
    }

    gEgsContext.status = newStatus;

    if (statusInfo.preStatus == EGS_STATUS_KEYPAD_INPUT || statusInfo.preStatus==EGS_STATUS_REMOTE_INPUT)
    {
        if (gEgsContext.dtmfTimerId > 0)
        {
            uTimerDel(gEgsContext.dtmfTimerId);
            gEgsContext.dtmfTimerId = 0;
        }

        if (strlen(gEgsContext.dtmfBuf) == 0 && statusInfo.preStatus == EGS_STATUS_KEYPAD_INPUT)
        {
            imRingToneStop(IM_TONE_TONE);
        }
        
        egsDtmfInputClear();
    }
    else if (statusInfo.preStatus == EGS_STATUS_CARD_ADD || statusInfo.preStatus==EGS_STATUS_CARD_DEL)
    {
        if (gEgsContext.cardTimerId > 0)
        {
            uTimerDel(gEgsContext.cardTimerId);
            gEgsContext.cardTimerId = 0;
        }
    }
    else if (statusInfo.preStatus == EGS_STATUS_CHECK_HEALTHCODE || statusInfo.preStatus==EGS_STATUS_CHECK_QRCODE)
    {
        if (gEgsContext.qrStringTimerId > 0)
        {
            uTimerDel(gEgsContext.qrStringTimerId);
            gEgsContext.qrStringTimerId = 0;
        }
    }

    egsReport(EGS_REPORT_STATUS_UPDATE, (addr_t)&statusInfo);

    return OK;
}

status_t egsFaceAdd(uint64_t faceId, char *picPath)
{
    if (gEgsFaceCtrlFunc.faceAdd)
    {
        return gEgsFaceCtrlFunc.faceAdd(faceId, picPath);
    }
    return ERROR;
}

status_t egsFaceDel(uint64_t faceId)
{
    if (gEgsFaceCtrlFunc.faceDel)
    {
        return gEgsFaceCtrlFunc.faceDel(faceId);
    }
    return ERROR;
}

status_t egsFaceSdkVersion(char* version, int size)
{
    if (gEgsFaceCtrlFunc.faceSdkVersion)
    {
        return gEgsFaceCtrlFunc.faceSdkVersion(version, size);
    }
    return ERROR;
}

status_t egsFaceDoubleCheck(char *pic1Path, char *pic2Path, egsXlVector_t *result)
{
    if (gEgsFaceCtrlFunc.faceDoubleCheck)
    {
        return gEgsFaceCtrlFunc.faceDoubleCheck(pic1Path, pic2Path, result);
    }
    return ERROR;
}

int32_t egsFaceTempGet()
{
    if (gEgsFaceCtrlFunc.faceTempGet)
    {
        return gEgsFaceCtrlFunc.faceTempGet();
    }
    return 0;
}
status_t egsFaceFeatureExtract(char *picPath, egsXlVector_t *result)
{
    if (gEgsFaceCtrlFunc.faceFeatureExtract)
    {
        return gEgsFaceCtrlFunc.faceFeatureExtract(picPath, &result);
    }
    return ERROR;
}

status_t egsFaceFeatureDestroy(egsXlVector_t *result)
{
    if (gEgsFaceCtrlFunc.faceFeatureDestroy)
    {
        return gEgsFaceCtrlFunc.faceFeatureDestroy(result);
    }
    return ERROR;
}
status_t egsFaceFeatureLoad(uint64_t faceId, char *path)
{
    if (NULL == path)
    {
        return ERROR;
    }
    if (gEgsFaceCtrlFunc.faceFeatureLoad)
    {
        return gEgsFaceCtrlFunc.faceFeatureLoad(faceId, path);
    }
    return ERROR;
}
int32_t egsFaceNumGet()
{
    if (gEgsFaceCtrlFunc.faceNumGet)
    {
        return gEgsFaceCtrlFunc.faceNumGet();
    }
    return -1;
}

status_t egsFacePictureSaveByImage(void *image, void *featurePoints, char* picPath, char* screenPath)
{
    if (gEgsFaceCtrlFunc.facePictureSave)
    {
        return gEgsFaceCtrlFunc.facePictureSave(image, featurePoints, picPath, screenPath);
    }
    return ERROR;   
}

status_t egsFaceImageFree(void **image, void **featurePoints)
{
    if (gEgsFaceCtrlFunc.faceImageFree)
    {
        return gEgsFaceCtrlFunc.faceImageFree(image, featurePoints);
    }
    return ERROR;   
}

status_t egswiegandModeSet(int32_t mode)
{
    if (gEgsWiegandCtrlFunc.modeSet)
    {
        return gEgsWiegandCtrlFunc.modeSet(mode);
    }
    return ERROR;
}

status_t egswiegandOutput(char *cardNumber, int32_t bits, int32_t cardFormat)
{
    if (gEgsWiegandCtrlFunc.output)
    {
        return gEgsWiegandCtrlFunc.output(cardNumber, bits, cardFormat);
    }
    return ERROR;
}

status_t egswiegandPwdOutput(char *password)
{
    if (gEgsWiegandCtrlFunc.pwdOutput)
    {
        return gEgsWiegandCtrlFunc.pwdOutput(password);
    }
    return ERROR;
}


/**
 * @brief 向主线程中的消息队列发送消息，异步处理
 * @param msg 消息结构体
 * @return OK/ERROR
 */
status_t egsMsgSend(egsMsgInfo_t *msg)
{
    if (!gEgsMsgQ)
    {
        logWarn(egsMainLogName, "msgQ is Null.\n");
        return ERROR;
    }
    
    return msgQSend(gEgsMsgQ, (char *)msg, sizeof(egsMsgInfo_t), NO_WAIT, MSG_PRI_NORMAL);;
}

bool_t egsIsDtmfCheck(vCoreKey_e key)
{
    switch(key)
    {
        case KEY_0:
        case KEY_1:
        case KEY_2:
        case KEY_3:
        case KEY_4:
        case KEY_5:
        case KEY_6:
        case KEY_7:
        case KEY_8:
        case KEY_9:
        case KEY_STAR:
        case KEY_POUND:
            return TRUE;
        default:
            return FALSE;
    }
}

STATIC status_t egsTimeOutInform(egsTimerType_e type)
{
    egsMsgInfo_t msg;
    
    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_TIMER;
    msg.u.timerExpire.type = type;
    
    egsMsgSend(&msg);

    return OK;
}

STATIC status_t egsRelayFollowTimeOut(egsRelayOpenInfo_t *followOpenInfo)
{
    logDebug(egsMainLogName, "%s !\n", __FUNCTION__);

    gEgsContext.relay2FollowTimerId = 0;
    
    if (NULL == followOpenInfo)
    {
        logError(egsMainLogName, "%s param error!\n", __FUNCTION__);
        return ERROR;
    }
    
    egsInformRelayOpen(followOpenInfo);
    uFree(followOpenInfo);

    return OK;
}


STATIC status_t egsRelayCtrl(relayIndex_e index, int on)
{
    imOutputStatus_e status;
        
    if (index<RELAY_1 && index>=RELAY_MAX)
    {
        logError(egsMainLogName, "%s index error !\n", __FUNCTION__);
        return ERROR;
    }
    if (on)
    {
        status = abs(1-outputConfigGetOutputDefaultState(index));
    }
    else
    {
        status = outputConfigGetOutputDefaultState(index);
    }

    return imDeviceOutputStatusSet(index+1, status);
}

egsLockStatus_e egsRelayStatus(relayIndex_e index)
{
    imOutputStatus_e status;
    egsLockStatus_e lockStatus;
    
    if (index<RELAY_1 && index>=RELAY_MAX)
    {
        logError(egsMainLogName, "%s index %d error !\n", __FUNCTION__, index);
        return EGS_LOCK_STAUS_INVALID;
    }

    //status = imDeviceOutputStatusGet(index+1);
    status = imSecurityOutputStateGet(index);
    if (status == IM_OUTPUT_STATE_UNAVAILABLE)
    {
        logError(egsMainLogName, "%s output %d get failed !\n", __FUNCTION__, index+1);
        lockStatus = EGS_LOCK_STAUS_INVALID;
    }
    else if (status == outputConfigGetOutputDefaultState(index))
    {
        lockStatus = EGS_LOCK_STAUS_CLOSED;
    }
    else
    {
        lockStatus = EGS_LOCK_STAUS_OPEN;
    }

    return lockStatus;
}

egsLockStatus_e egsDoorSensorStatus(relayIndex_e index)
{
    int32_t inputNums;
    int32_t i = 0;
    int32_t sensorIndex;
    imInputStatus_e status;
    egsLockStatus_e lockStatus = EGS_LOCK_STAUS_INVALID;
        
    if (index<RELAY_1 && index>=RELAY_MAX)
    {
        logError(egsMainLogName, "%s index %d error !\n", __FUNCTION__, index);
        return EGS_LOCK_STAUS_INVALID;
    }

    inputNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_NUMS);
    if (inputNums <= 0)
    {
        logInfo(egsMainLogName, "input number get error!\n");
        return EGS_LOCK_STAUS_INVALID;
    }

    while (i < inputNums)
    {
        sensorIndex = inputConfigCheckInputActionWithDoorSensorkey(i);
        if (sensorIndex>0 && sensorIndex==(index+1))
        {
            //status = imDeviceInputStatusGet(i+1);
            status = imSecurityInputStateGet(i);
            if (status == IM_INPUT_STATE_UNAVAILABLE)
            {
                logError(egsMainLogName, "%s input %d get failed !\n", __FUNCTION__, i+1);
                lockStatus = EGS_LOCK_STAUS_INVALID;
            }
            else if (status == inputConfigGetInputTriggerMode(i))
            {
                lockStatus = EGS_LOCK_STAUS_OPEN;
            }
            else
            {
                lockStatus = EGS_LOCK_STAUS_CLOSED;
            }
            break;
        }
        i++;
    }
    
    return lockStatus;
}

STATIC status_t egsRelayOpenTonePlay(relayOpenType_e type, relayOpenResult_e result, relayReason_e reason)
{
    char *ringTone=NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    char fileName[FILE_NAME_LEN_MAX];
    imToneType_e toneType;
    bool_t ringMp3WithNoEntry = FALSE;
    int32_t callState = cfmCallStateGet(currentCallGet());

    memset(fullPath, 0, sizeof(fullPath));
    memset(fileName, 0, sizeof(fileName));

    if (RELAY_REASON_TEMP_FAIL == reason)
    {
        ringMp3WithNoEntry = TRUE;
        ringTone=egsConfigTempAnomalyPromptingGet();
        if (NULL==ringTone || 0==strlen(ringTone))
        {
            logError(egsMainLogName, "%s reason=%d ringTone is error format!", __FUNCTION__, reason);
            return ERROR;
        }
        if(0 == strcmp(ringTone,"0"))
        {
            return OK;
        }
        else if(0 == strcmp(ringTone,"2"))
        {
            snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_TEMP_ANOMALY);
            imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
            imRingTonePlayWithReason(IM_TONE_TEMP_ANOMALY, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            sleep(1);
        }
        else
        {
            imRingTonePlayWithReason(IM_TONE_TEMP_ANOMALY, ringTone, NULL, 1, CFM_RING_REASON_MAX);
            sleep(1);
        }
    }
    else if (reason >= RELAY_REASON_HEALTH_CODE_YELLOW && reason <= RELAY_REASON_HEALTH_CODE_GRAY)
    {
        ringMp3WithNoEntry = TRUE;
        ringTone=egsConfigHealthAnomalyPromptingGet();
        if (NULL==ringTone || 0==strlen(ringTone))
        {
            logError(egsMainLogName, "%s reason=%d ringTone is error format!", __FUNCTION__, reason);
            return ERROR;
        }
        if(0 == strcmp(ringTone,"0"))
        {
            return OK;
        }
        else if(0 == strcmp(ringTone,"2"))
        {
            snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_HEALTH_ANOMALY);
            imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
            imRingTonePlayWithReason(IM_TONE_HEALTH_ANOMALY, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            usleep(1400000);
        }
        else
        {
            imRingTonePlayWithReason(IM_TONE_HEALTH_ANOMALY, ringTone, NULL, 1, CFM_RING_REASON_MAX);
            usleep(1200000);
        }
    }
    else if (RELAY_REASON_NUCLEIC_ACID_POSITIVE == reason || RELAY_REASON_NUCLEIC_ACID_INVALID == reason)
    {
        ringMp3WithNoEntry = TRUE;
        ringTone=egsConfigNucleicAcidAnomalyPromptingGet();
        if (NULL==ringTone || 0==strlen(ringTone))
        {
            logError(egsMainLogName, "%s reason=%d ringTone is error format!", __FUNCTION__, reason);
            return ERROR;
        }
        if(0 == strcmp(ringTone,"0"))
        {
            return OK;
        }
        else if(0 == strcmp(ringTone,"2"))
        {
            snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_NUCLEIC_ACID_ANOMALY);
            imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
            imRingTonePlayWithReason(IM_TONE_NUCLEIC_ACID_ANOMALY, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            usleep(1400000);
        }
        else
        {
            imRingTonePlayWithReason(IM_TONE_NUCLEIC_ACID_ANOMALY, ringTone, NULL, 1, CFM_RING_REASON_MAX);
            usleep(1200000);
        }

    }
    else if (reason == RELAY_REASON_VERIFICATION_FAIL)
    {
        ringMp3WithNoEntry = TRUE;
        ringTone=egsConfigVerificationAnomalyPromptingGet();
        if (NULL==ringTone || 0==strlen(ringTone))
        {
            logError(egsMainLogName, "%s reason=%d ringTone is error format!", __FUNCTION__, reason);
            return ERROR;
        }
        if(0 == strcmp(ringTone,"0"))
        {
            return OK;
        }
        else if(0 == strcmp(ringTone,"2"))
        {
            snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_VERIFICATION_FAIL);
            imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
            imRingTonePlayWithReason(IM_TONE_VERIFICATION_FAIL, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            usleep(1400000);
        }
        else
        {
            imRingTonePlayWithReason(IM_TONE_VERIFICATION_FAIL, ringTone, NULL, 1, CFM_RING_REASON_MAX);
            usleep(1200000);
        }
    }
    else if (RELAY_REASON_CHECK_HEALTH_CODE_TIMEOUT == reason || RELAY_REASON_CHECK_IDCARD_TIMEOUT == reason)
    {
        /*人证核验和健康码超时暂不播放提示音*/
        return OK;
    }
    else if (RELAY_REASON_HEALTH_CODE_INQUIRE_FAIL == reason)
    {
        snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_INQUIRE_FAIL);
        imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
        imRingTonePlayWithReason(IM_TONE_INQUIRE_FAIL, fileName, fullPath, 1, CFM_RING_REASON_MAX);
        return OK;
    }
    else if (RELAY_REASON_MASK_FAIL == reason)
    {
        ringTone=egsConfigMaskAnomalyPromptingGet();
        if (NULL==ringTone || 0==strlen(ringTone))
        {
            logError(egsMainLogName, "%s reason=%d ringTone is error format!", __FUNCTION__, reason);
            return ERROR;
        }
        if(0 == strcmp(ringTone,"0"))
        {
            return OK;
        }
        else if(0 == strcmp(ringTone,"2"))
        {
            snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_MASK_ANOMALY);
            imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
            imRingTonePlayWithReason(IM_TONE_MASK_ANOMALY, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            usleep(1200000);
        }
        else
        {
            imRingTonePlayWithReason(IM_TONE_MASK_ANOMALY, ringTone, NULL, 1, CFM_RING_REASON_MAX);
            usleep(1200000);
        }
    }
    else if (RELAY_REASON_CARD_TIMEOUT == reason || RELAY_REASON_FACE_TIMEOUT == reason || RELAY_REASON_PWD_TIMEOUT == reason)
    {
        /*刷脸超时和刷卡超时暂不播放提示音*/
        return OK;
    }
    
    if (RELAY_OPEN_SUCCESS == result)
    {
        ringTone=egsConfigOpenSuccessPromptingGet();

        if (NULL==ringTone || 0==strlen(ringTone))
        {
            logError(egsMainLogName, "%s success ringTone is error format!", __FUNCTION__);
            return ERROR;
        }

        if (0 == strcmp(ringTone,"1"))
        {
            imRingTonePlayWithReason(IM_TONE_DOOR_OPEN_OK, EGS_TONE_DOOR_OK, NULL, 1, CFM_RING_REASON_MAX);
        }
        else if(0 == strcmp(ringTone,"0"))
        {
            return OK;
        }
        else if(0 == strcmp(ringTone,"2"))
        {
            if (RELAY_OPEN_TYPE_FACE == type)
            {
                snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_PLEASE_PASS);
                imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
                imRingTonePlayWithReason(IM_TONE_PLEASE_PASS, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            }
            else
            {
                snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_DOOR_OK);
                imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
                imRingTonePlayWithReason(IM_TONE_DOOR_OPEN_OK, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            }
        }
        else
        {
            imRingTonePlayWithReason(IM_TONE_DOOR_OPEN_OK, ringTone, NULL, 1, CFM_RING_REASON_MAX);
        }
    }
    else if(RELAY_OPEN_FAILED == result)
    {
        ringTone=egsConfigOpenFailedPromptingGet();

        if (NULL==ringTone || 0==strlen(ringTone))
        {
            logError(egsMainLogName, "%s failed ringTone is error format!", __FUNCTION__);
            return ERROR;
        }

        if (0 == strcmp(ringTone,"1"))
        {
            imRingTonePlayWithReason(IM_TONE_DOOR_OPEN_ERROR, EGS_TONE_DOOR_ERR, NULL, 1, CFM_RING_REASON_MAX);
        }
        else if(0 == strcmp(ringTone,"0"))
        {
            return OK;
        }
        else if(0 == strcmp(ringTone,"2"))
        {
            if (FALSE == ringMp3WithNoEntry)
            {
                snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_DOOR_ERR);
                imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
                imRingTonePlayWithReason(IM_TONE_DOOR_OPEN_ERROR, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            }
            else
            {
                snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_NO_ENTRY);
                imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
                imRingTonePlayWithReason(IM_TONE_NO_ENTRY, fileName, fullPath, 1, CFM_RING_REASON_MAX);

            }
        }
        else
        {
            imRingTonePlayWithReason(IM_TONE_DOOR_OPEN_ERROR, ringTone, NULL, 1, CFM_RING_REASON_MAX);
        }
    }
    else
    {
        logError(egsMainLogName, "%s result is error !", __FUNCTION__);
        return ERROR;
    }    
}

STATIC status_t egsRelayCloseTonePlay()
{
    char *ringTone=NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    char fileName[FILE_NAME_LEN_MAX];
    int32_t callState = cfmCallStateGet(currentCallGet());

    memset(fullPath, 0, sizeof(fullPath));
    memset(fileName, 0, sizeof(fileName));

    ringTone=egsConfigCloseDoorPromptingGet();

    if (NULL==ringTone || 0==strlen(ringTone))
    {
        logError(egsMainLogName, "%s ringTone is error format!", __FUNCTION__);
        return ERROR;
    }

    if (0 == strcmp(ringTone,"1"))
    {
        imRingTonePlayWithReason(IM_TONE_DOOR_CLOSE, EGS_TONE_DOOR_ClOSE, NULL, 1, CFM_RING_REASON_MAX);
    }
    else if(0 == strcmp(ringTone,"0"))
    {
        return OK;
    }
    else if(0 == strcmp(ringTone,"2"))
    {
        snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_DOOR_ClOSE);
        imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
        imRingTonePlayWithReason(IM_TONE_DOOR_CLOSE, fileName, fullPath, 1, CFM_RING_REASON_MAX);
    }
    else
    {
        imRingTonePlayWithReason(IM_TONE_DOOR_CLOSE, ringTone, NULL, 1, CFM_RING_REASON_MAX);
    }    
}

STATIC status_t egsCardTonePlay(int32_t isAdd, egsCtrlResult_e result)
{
    char *cardTone=NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    char fileName[FILE_NAME_LEN_MAX];

    memset(fullPath, 0, sizeof(fullPath));
    memset(fileName, 0, sizeof(fileName));

    if (isAdd == 0)
    {
        if (EGS_CTRL_SUCCESS == result)
        {
            cardTone=egsConfigRevokeCardPromptingGet();

            if (NULL==cardTone || 0==strlen(cardTone))
            {
                logError(egsMainLogName, "%s ringTone is error format!", __FUNCTION__);
                return ERROR;
            }

            if (0 == strcmp(cardTone,"1"))
            {
                imRingTonePlayWithReason(IM_TONE_CARD_REVOKE, EGS_TONE_CARD_OK, NULL, 1, CFM_RING_REASON_MAX);
            }
            else if(0 == strcmp(cardTone,"0"))
            {
                return;
            }
            else if(0 == strcmp(cardTone,"2"))
            {
                snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_DLE_CARD_OK);
                imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
                imRingTonePlayWithReason(IM_TONE_CARD_REVOKE, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            }
            else
            {
                imRingTonePlayWithReason(IM_TONE_CARD_REVOKE, cardTone, NULL, 1, CFM_RING_REASON_MAX);
            }
        }
        else if (EGS_CTRL_FAILED == result)
        {
            cardTone=egsConfigRevokeCardFailedPromptingGet();

            if (NULL==cardTone || 0==strlen(cardTone))
            {
                logError(egsMainLogName, "%s ringTone is error format!", __FUNCTION__);
                return ERROR;
            }

            if (0 == strcmp(cardTone,"1"))
            {
                imRingTonePlayWithReason(IM_TONE_CARD_REVOKE,EGS_TONE_CARD_ERR,NULL, 1, CFM_RING_REASON_MAX);
            }
            else if(0 == strcmp(cardTone,"0"))
            {
                return;
            }
            else if(0 == strcmp(cardTone,"2"))
            {
                snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_DLE_CARD_ERR);
                imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
                imRingTonePlayWithReason(IM_TONE_CARD_REVOKE, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            }
            else
            {
                imRingTonePlayWithReason(IM_TONE_CARD_REVOKE, cardTone, NULL, 1, CFM_RING_REASON_MAX);
            }
        }
        else
        {
            logError(egsMainLogName, "%s result type is error format!", __FUNCTION__);
        }
    }
    else if(isAdd == 1)
    {
        if(EGS_CTRL_SUCCESS == result)
        {
            cardTone=egsConfigIssuingSuccessPromptingGet();

            if(NULL==cardTone || 0==strlen(cardTone))
            {
                logError(egsMainLogName,"%s issuingCard is error format!",__FUNCTION__);
                return ERROR;
            }

            if (0 == strcmp(cardTone,"1"))
            {
                imRingTonePlayWithReason(IM_TONE_CARD_OK, EGS_TONE_CARD_OK, NULL, 1, CFM_RING_REASON_MAX);
            }
            else if(0 == strcmp(cardTone,"0"))
            {
                return OK;
            }
            else if(0 == strcmp(cardTone,"2"))
            {
                snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_ADD_CARD_OK);
                imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
                imRingTonePlayWithReason(IM_TONE_CARD_OK, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            }
            else
            {
                imRingTonePlayWithReason(IM_TONE_CARD_OK, cardTone, NULL, 1, CFM_RING_REASON_MAX);
            }
        }
        else if(EGS_CTRL_FAILED == result)
        {
            cardTone=egsConfigIssuingFailedPromptingGet();

            if(NULL==cardTone || 0==strlen(cardTone))
            {
                logError(egsMainLogName,"%s issuingCard is error format!",__FUNCTION__);
                return ERROR;
            }

            if (0 == strcmp(cardTone,"1"))
            {
                imRingTonePlayWithReason(IM_TONE_CARD_ERROR, EGS_TONE_CARD_ERR, NULL, 1, CFM_RING_REASON_MAX);
            }
            else if(0 == strcmp(cardTone,"0"))
            {
                return OK;
            }
            else if(0 == strcmp(cardTone,"2"))
            {
                snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_ADD_CARD_ERR);
                imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
                imRingTonePlayWithReason(IM_TONE_CARD_ERROR, fileName, fullPath, 1, CFM_RING_REASON_MAX);
            }
            else
            {
                imRingTonePlayWithReason(IM_TONE_CARD_ERROR, cardTone, NULL, 1, CFM_RING_REASON_MAX);
            }
        }
        else
        {
            logError(egsMainLogName, "%s result type is error format!", __FUNCTION__);
        }
    }
    else
    {
        logError(egsMainLogName, "%s result type is error format!", __FUNCTION__);
        return;
    }
    return;
}

STATIC status_t egsDoorSensorTonePlay(imSensorEventType_e eventType)
{
    char *ringTone=NULL;
    char fullPath[FILE_PATH_LEN_MAX];
    char fileName[FILE_NAME_LEN_MAX];

    memset(fullPath, 0, sizeof(fullPath));
    memset(fileName, 0, sizeof(fileName));

    ringTone=egsConfigDoorSensorPromptingGet();

    if (NULL==ringTone || 0==strlen(ringTone))
    {
        logError(egsMainLogName, "%s ringTone is error format!", __FUNCTION__);
        return ERROR;
    }


    if (IM_SENSOR_EVENT_FORCED_OPEN == eventType)
    {
        snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_FORCE_ENTRY);
        imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
        imRingTonePlayWithReason(IM_TONE_DOOR_SENSON, fileName, fullPath, 0, CFM_RING_REASON_FORCE_ENTRY);
    }
    else
    {
        if (0 == strcmp(ringTone,"1"))
        {
            imRingTonePlayWithReason(IM_TONE_DOOR_SENSON, EGS_TONE_DOOR_SENSOR, NULL, 1, CFM_RING_REASON_MAX);
        }
        else if(0 == strcmp(ringTone,"0"))
        {
            return OK;
        }
        else if(0 == strcmp(ringTone,"2"))
        {
            snprintf(fileName, sizeof(fileName), "%s", EGS_VOICE_DOOR_SENSOR);
            imToneGetRingPathByCurrentLang(fileName, fullPath, sizeof(fullPath));
            imRingTonePlayWithReason(IM_TONE_DOOR_SENSON, fileName, fullPath, 1, CFM_RING_REASON_MAX);
        }
        else
        {
            imRingTonePlayWithReason(IM_TONE_DOOR_SENSON, ringTone, NULL, 1, CFM_RING_REASON_MAX);
        }   
    }

}



/*
type 多重认证类型
*/
STATIC void egsMultiCheckTonePlay(egsMultiCheck_e type)
{
    
}

STATIC void egsRelayCloseProcess(egsRelayOpenInfo_t *closeInfo)
{
    relayIndex_e relayIndex;
    relayIndex_e relayReport = RELAY_INVALID;
    relayIndex_e relaySign = RELAY_INVALID;

    if (NULL == closeInfo)
    {
        logDebug(egsMainLogName, "%s closeInfo error \n", __FUNCTION__);
        return ;
    }
    
    logDebug(egsMainLogName, "%s type=%s,index=%d Open=%d Index:%d\n", \
            __FUNCTION__, egsOpenTypeStrGet(closeInfo->type),closeInfo->relayIndex, gEgsContext.alwaysOpen, gEgsContext.alwaysIndex);
    
    if (closeInfo->relayIndex == RELAY_ALL)
    {
        egsRelayClose(closeInfo, RELAY_1, &relaySign, &relayReport);
        egsRelayClose(closeInfo, RELAY_2, &relaySign, &relayReport);
    }
    else if (closeInfo->relayIndex == RELAY_1)
    {
        egsRelayClose(closeInfo, RELAY_1, &relaySign, &relayReport);
    }
    else if (closeInfo->relayIndex == RELAY_2)
    {
        egsRelayClose(closeInfo, RELAY_2, &relaySign, &relayReport);
    }
    else
    {
        logDebug(egsMainLogName, "%s relayIndex error \n", __FUNCTION__);
        return;
    }

    logDebug(egsMainLogName, "%s relayReport = %d, relaySign = %d\n", __FUNCTION__, relayReport , relaySign);

    if (relayReport != RELAY_INVALID)
    {
        relayIndex = closeInfo->relayIndex;
        closeInfo->relayIndex = relayReport;
        egsReport(EGS_REPORT_RELAY_CLOSE, (addr_t)closeInfo);
        closeInfo->relayIndex = relayIndex;
        egsRelayCloseTonePlay();
    }

    if (relaySign != RELAY_INVALID)
    {
        relayIndex = closeInfo->relayIndex;
        closeInfo->relayIndex = relayReport;
        uEventRaise(IM_EVENT_RELAY_CLOSE, closeInfo, sizeof(egsRelayOpenInfo_t));
        closeInfo->relayIndex = relayIndex;
    }
}

STATIC void egsRelayClose(egsRelayOpenInfo_t *closeInfo, relayIndex_e relay, relayIndex_e *relaySign, relayIndex_e *relayReport)
{
    relayIndex_e relayIndex;
    relayIndex_e relayIndex2 = relay;

    if (gEgsContext.alwaysOpen && (gEgsContext.alwaysIndex == relayIndex2 || gEgsContext.alwaysIndex == RELAY_ALL))
    {
        logDebug(egsMainLogName, "%s relay%d is alwaysOpen", __FUNCTION__, relay+1);
        if (closeInfo->type == RELAY_OPEN_TYPE_MQTT || closeInfo->type == RELAY_OPEN_TYPE_WEB || closeInfo->type == RELAY_OPEN_TYPE_TIME_PLAN || closeInfo->type == RELAY_OPEN_TYPE_HTTP_API || closeInfo->type == RELAY_OPEN_TYPE_TR069)
        {
            logDebug(egsMainLogName, "%s %d relay%d close\n", __FUNCTION__, __LINE__, relayIndex2 + 1);

            if (gEgsContext.relayTimerId[relayIndex2] > 0)
            {
                uTimerDel(gEgsContext.relayTimerId[relayIndex2]);
                gEgsContext.relayTimerId[relayIndex2] = 0;
            }

            if (gEgsContext.doorSensorTimerId[relayIndex2] > 0)
            {
                uTimerDel(gEgsContext.doorSensorTimerId[relayIndex2]);
                gEgsContext.doorSensorTimerId[relayIndex2] = 0;
            }

            if (egsConfigEnableDoorSensorGet(relayIndex2))
            {
                gEgsContext.doorSensorTimerId[relayIndex2] = uTimerAddSec(egsTimeOutInform, (relayIndex2 == RELAY_1 ? EGS_TIMER_DOOR_SENSOR1 : EGS_TIMER_DOOR_SENSOR2), egsConfigDoorSensorDelayGet(relayIndex2));
            }

            if (gEgsContext.alwaysIndex == relayIndex2 || gEgsContext.alwaysIndex == RELAY_INVALID)
            {
                gEgsContext.alwaysOpen = 0;
                gEgsContext.alwaysIndex = RELAY_INVALID;
            }
            else
            {
                gEgsContext.alwaysIndex = RELAY_1;
            }

            *relayReport = (*relayReport == RELAY_INVALID || *relayReport == relayIndex2) ? relayIndex2 : RELAY_ALL;
            *relaySign = (*relaySign == RELAY_INVALID || *relaySign == relayIndex2) ? relayIndex2 : RELAY_ALL;
        }
    }
    else if (!gEgsContext.alwaysOpen || (gEgsContext.alwaysIndex != relayIndex2 && gEgsContext.alwaysIndex != RELAY_ALL))
    {
        logDebug(egsMainLogName, "%s %d relay%d close\n", __FUNCTION__, __LINE__, relayIndex2 + 1);

        if (gEgsContext.doorSensorTimerId[relayIndex2] > 0)
        {
            uTimerDel(gEgsContext.doorSensorTimerId[relayIndex2]);
            gEgsContext.doorSensorTimerId[relayIndex2] = 0;
        }

        if (gEgsContext.relayTimerId[relayIndex2] > 0)
        {
            uTimerDel(gEgsContext.relayTimerId[relayIndex2]);
            gEgsContext.relayTimerId[relayIndex2] = 0;
        }

        if (egsConfigEnableDoorSensorGet(relayIndex2))
        {
            gEgsContext.doorSensorTimerId[relayIndex2] = uTimerAddSec(egsTimeOutInform, (relayIndex2 == RELAY_1 ? EGS_TIMER_DOOR_SENSOR1 : EGS_TIMER_DOOR_SENSOR2), egsConfigDoorSensorDelayGet(relayIndex2));
        }

        if (gEgsContext.alwaysIndex == relayIndex2 || gEgsContext.alwaysIndex == RELAY_INVALID)
        {
            gEgsContext.alwaysOpen = 0;
            gEgsContext.alwaysIndex = RELAY_INVALID;
        }
        else if (gEgsContext.alwaysIndex == RELAY_ALL)
        {
            gEgsContext.alwaysIndex = (relayIndex2 == RELAY_1 ? RELAY_2 : RELAY_1);
        }

        if (gEgsContext.relayOpenedIndex == relayIndex2 || gEgsContext.relayOpenedIndex == RELAY_INVALID)
        {
            gEgsContext.relayOpenedIndex = RELAY_INVALID;
        }
        else if (gEgsContext.relayOpenedIndex == RELAY_ALL)
        {
            gEgsContext.relayOpenedIndex = (relayIndex2 == RELAY_1 ? RELAY_2 : RELAY_1);
        }

        *relayReport = (*relayReport == RELAY_INVALID || *relayReport == relayIndex2) ? relayIndex2 : RELAY_ALL;
        *relaySign = (*relaySign == RELAY_INVALID || *relaySign == relayIndex2) ? relayIndex2 : RELAY_ALL;
    }
}



status_t egsDetermineTargetRelay(egsRelayOpenInfo_t *openInfo)
{
    egsInterlockUnlockMethod_e interLockUnlockSource = EGS_INTERLOCK_UNLOCK_METHOD_NONE;
    int32_t i = 0;
    if (openInfo == NULL || openInfo->relayIndex != RELAY_ALL)
    {
        return ERROR;
    }
    switch (openInfo->type)
    {
        case RELAY_OPEN_TYPE_CARD:
        {
            if (openInfo->cardType == EGS_CARD_READER_WIEGAND)
            {
                interLockUnlockSource = EGS_INTERLOCK_UNLOCK_METHOD_WIEGAND_IN;
                break;
            }
        }
        case RELAY_OPEN_TYPE_LOCALPWD:
        case RELAY_OPEN_TYPE_FACE:
        case RELAY_OPEN_TYPE_BLUETOOTH:
        case RELAY_OPEN_TYPE_CARD_AND_PWD:
        case RELAY_OPEN_TYPE_FACE_AND_CARD:
        case RELAY_OPEN_TYPE_FACE_AND_PWD:
        {
            interLockUnlockSource = EGS_INTERLOCK_UNLOCK_METHOD_LOCAL;
            break;
        }
        default:
        {
            break;
        }
    }

    if (interLockUnlockSource != EGS_INTERLOCK_UNLOCK_METHOD_NONE)
    {
        for (i = RELAY_1; i < RELAY_ALL; i++)
        {
                if (egsConfigInterlockUnlockMethodGet(i) == interLockUnlockSource)
                {
                    openInfo->relayIndex = i;
                    return OK;
                }
        }
    }


    return OK;
}


STATIC void egsRelayOpenProcess(egsRelayOpenInfo_t *openInfo)
{
    int32_t saveLogs = 1;
    relayIndex_e relayIndex;
    relayIndex_e relaySign = RELAY_INVALID;
    relayIndex_e relayReport = RELAY_INVALID;
    relayFollowMode_e followMode;
    egsRelayOpenInfo_t *followOpenInfo = NULL;
    int32_t facePictureDisplayMode = 0;
    char picPath[FILE_PATH_LEN_MAX] = {0};
    char secenPicPath[FILE_PATH_LEN_MAX] = {0};

    if (NULL == openInfo)
    {
        logDebug(egsMainLogName, "%s openInfo error \n", __FUNCTION__);
        return ;
    }

    facePictureDisplayMode=configItemValueGetInteger(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_FACE_SETTING, CONFIG_VSOT_FACE_PICTURE_DISPLAY_MODE);

    logDebug(egsMainLogName, "%s always=%d,result=%d,type=%s,index=%d,name=%s,extra=%s\n",
             __FUNCTION__, openInfo->isAlways, openInfo->result, egsOpenTypeStrGet(openInfo->type), openInfo->relayIndex,
             openInfo->userName, openInfo->extra);


    if (openInfo->result == RELAY_OPEN_SUCCESS && imSecurityOutputInterlockRuleEnableCheck())
    {
        egsDetermineTargetRelay(openInfo);
        if (openInfo->relayIndex != RELAY_ALL && FALSE == imSecurityOutputCheckInterlock(openInfo->relayIndex))
        {
            vSotError(egsMainLogName, "Interlock rule check error,index=[%d]\n", openInfo->relayIndex);
            openInfo->result = RELAY_OPEN_FAILED;
            openInfo->reason = RELAY_REASON_INTERLOCK_RULE_ERROR;
        }
    }


    if (openInfo->result == RELAY_OPEN_SUCCESS)
    {
        if ((openInfo->type == RELAY_OPEN_TYPE_FACE || \
            openInfo->type == RELAY_OPEN_TYPE_FACE_AND_CARD || \
            openInfo->type == RELAY_OPEN_TYPE_FACE_AND_PWD)&& facePictureDisplayMode)  //开门成功，人脸识别成功，保存图片
        {
            egsPicNameGet(EGS_PICTURE_LOGS_SUCCESS_FACE_PATH, picPath, FILE_PATH_LEN_MAX);
            egsPicNameGet(EGS_SUCCESS_SCENE_LOGS_PATH, secenPicPath, FILE_PATH_LEN_MAX);
            
            uStrSafeCopy(openInfo->currentPic, FILE_PATH_LEN_MAX, picPath);
            uStrSafeCopy(openInfo->recordPic, FILE_PATH_LEN_MAX, secenPicPath);
            
            egsFacePictureSaveByImage(openInfo->image, openInfo->featurePoints, picPath, secenPicPath);
        }

        logDebug(egsMainLogName, "%s relay%d open success", __FUNCTION__, openInfo->relayIndex+1);
        if (openInfo->relayIndex == RELAY_ALL)
        {
            egsRelayOpenSuccess(openInfo, RELAY_1, &relaySign, &relayReport);
            egsRelayOpenSuccess(openInfo, RELAY_2, &relaySign, &relayReport);
        }
        else if (openInfo->relayIndex == RELAY_1)
        {
            egsRelayOpenSuccess(openInfo, RELAY_1, &relaySign, &relayReport);

            followMode = egsConfigRelay2FollowModeGet();
            if (followMode != RELAY_FOLLOW_MODE_INDEP)
            {
                if (followMode == RELAY_FOLLOW_MODE_SYNC)
                {
                    logDebug(egsMainLogName, "%s relay2 sync open\n", __FUNCTION__);
                    egsRelayOpenSuccess(openInfo, RELAY_2, &relaySign, &relayReport);
                }
                else
                {
                    logDebug(egsMainLogName, "%s relay2 async open\n", __FUNCTION__);
                    if (gEgsContext.relay2FollowTimerId > 0)
                    {
                        uTimerDel(gEgsContext.relay2FollowTimerId);
                        gEgsContext.relay2FollowTimerId = 0;
                    }
                    followOpenInfo = uMalloc(sizeof(egsRelayOpenInfo_t));
                    if (followOpenInfo)
                    {
                        memcpy(followOpenInfo, openInfo, sizeof(egsRelayOpenInfo_t));
                        followOpenInfo->relayIndex = RELAY_2;
                        gEgsContext.relay2FollowTimerId = uTimerAddSec(egsRelayFollowTimeOut, followOpenInfo, egsConfigRelay2DelayTimeGet());
                    }
                    else
                    {
                        logError(egsMainLogName, "%s followOpenInfo malloc error\n", __FUNCTION__);
                    }
                }
            }
        }
        else if (openInfo->relayIndex == RELAY_2)
        {
            egsRelayOpenSuccess(openInfo, RELAY_2, &relaySign, &relayReport);
        }
        else
        {
            logDebug(egsMainLogName, "%s relayIndex is error", __FUNCTION__);
            return;
        }

        if (relayReport != RELAY_INVALID)
        {
            relayIndex = openInfo->relayIndex;
            openInfo->relayIndex = relayReport;
            egsReport(EGS_REPORT_RELAY_OPEN, (addr_t)openInfo);
            openInfo->relayIndex = relayIndex;
            egsRelayOpenTonePlay(openInfo->type, RELAY_OPEN_SUCCESS, openInfo->reason);
        }

        if (relaySign != RELAY_INVALID)
        {
            relayIndex = openInfo->relayIndex;
            openInfo->relayIndex = relaySign;
            uEventRaise(IM_EVENT_RELAY_OPEN, openInfo, sizeof(egsRelayOpenInfo_t));
            openInfo->relayIndex = relayIndex;
        }
    }
    else
    {
        logDebug(egsMainLogName, "%s relay%d open failed", __FUNCTION__, openInfo->relayIndex+1);
        if ((openInfo->type == RELAY_OPEN_TYPE_FACE || \
            openInfo->type == RELAY_OPEN_TYPE_FACE_AND_CARD || \
            openInfo->type == RELAY_OPEN_TYPE_FACE_AND_PWD)&& facePictureDisplayMode) //开门失败,人脸识别失败，保存图片
        {
            egsPicNameGet(EGS_PICTURE_LOGS_FAIL_FACE_PATH, picPath, FILE_PATH_LEN_MAX);
            egsPicNameGet(EGS_FAIL_SCENE_LOGS_PATH, secenPicPath, FILE_PATH_LEN_MAX);

            uStrSafeCopy(openInfo->currentPic, FILE_PATH_LEN_MAX, picPath);
            uStrSafeCopy(openInfo->recordPic, FILE_PATH_LEN_MAX, secenPicPath);
            
            egsFacePictureSaveByImage(openInfo->image, openInfo->featurePoints, picPath, secenPicPath);

        }
        uEventRaise(IM_EVENT_RELAY_OPEN, openInfo, sizeof(egsRelayOpenInfo_t));
        egsReport(EGS_REPORT_RELAY_OPEN, (addr_t)openInfo);
        egsRelayOpenTonePlay(openInfo->type, RELAY_OPEN_FAILED, openInfo->reason);
    }
}

STATIC void egsRelayOpenSuccess(egsRelayOpenInfo_t *openInfo, relayIndex_e relay, relayIndex_e *relaySign, relayIndex_e *relayReport)
{
    relayIndex_e relayIndex;
    relayIndex_e relayIndex2 = relay;

    logDebug(egsMainLogName, "%s processing relay%d \n", __FUNCTION__, relayIndex2);

    if (openInfo->isAlways)
    {
        if (gEgsContext.alwaysOpen)
        {
            if (gEgsContext.alwaysIndex != relayIndex2)
            {
                gEgsContext.alwaysIndex = RELAY_ALL;
            }
        }
        else
        {
            gEgsContext.alwaysOpen = 1;
            gEgsContext.alwaysIndex = relayIndex2;
        }

        logDebug(egsMainLogName, "%s relay%d always open\n", __FUNCTION__, relayIndex2 + 1);

        if (gEgsContext.doorSensorTimerId[relayIndex2] > 0)
        {
            uTimerDel(gEgsContext.doorSensorTimerId[relayIndex2]);
            gEgsContext.doorSensorTimerId[relayIndex2] = 0;
        }

        if (gEgsContext.relayTimerId[relayIndex2] > 0)
        {
            uTimerDel(gEgsContext.relayTimerId[relayIndex2]);
            gEgsContext.relayTimerId[relayIndex2] = 0;
        }

        gEgsContext.relayOpenedIndex = (gEgsContext.relayOpenedIndex == RELAY_INVALID || gEgsContext.relayOpenedIndex == relayIndex2) ? relayIndex2 : RELAY_ALL;

        *relayReport = (*relayReport == RELAY_INVALID || *relayReport == relayIndex2) ? relayIndex2 : RELAY_ALL;
        *relaySign = (*relaySign == RELAY_INVALID || *relaySign == relayIndex2) ? relayIndex2 : RELAY_ALL;
    }
    else
    {
        if (!gEgsContext.alwaysOpen || gEgsContext.alwaysIndex != relayIndex2)
        {
            if (egsConfigRelaySwitchModeGet(relayIndex2) == RELAY_SWITCH_MODE_BISTABLE && egsRelayStatus(relayIndex2) == EGS_LOCK_STAUS_OPEN)
            {
                logDebug(egsMainLogName, "%s relay%d bisatble close\n", __FUNCTION__, relayIndex2 + 1);
                relayIndex = openInfo->relayIndex;
                openInfo->relayIndex = relayIndex2;
                egsRelayCloseProcess(openInfo);
                openInfo->relayIndex = relayIndex;
            }
            else
            {
                logDebug(egsMainLogName, "%s relay%d open\n", __FUNCTION__, relayIndex2 + 1);
                if (gEgsContext.doorSensorTimerId[relayIndex2] > 0)
                {
                    uTimerDel(gEgsContext.doorSensorTimerId[relayIndex2]);
                    gEgsContext.doorSensorTimerId[relayIndex2] = 0;
                }
                if (egsConfigRelaySwitchModeGet(relayIndex2) == RELAY_SWITCH_MODE_MONOSTABLE)
                {
                    if (gEgsContext.relayTimerId[relayIndex2] > 0)
                    {
                        uTimerRefreshSec(gEgsContext.relayTimerId[relayIndex2], outputConfigGetOutputDuration(relayIndex2));
                    }
                    else
                    {
                        gEgsContext.relayTimerId[relayIndex2] = uTimerAddSec(egsTimeOutInform, (relayIndex2 == RELAY_1 ? EGS_TIMER_RELAY_OPEN1 : EGS_TIMER_RELAY_OPEN2), outputConfigGetOutputDuration(relayIndex2));
                    }
                }
                else if (gEgsContext.relayTimerId[relayIndex2] > 0)
                {
                    uTimerDel(gEgsContext.relayTimerId[relayIndex2]);
                    gEgsContext.relayTimerId[relayIndex2] = 0;
                }

                gEgsContext.relayOpenedIndex = (gEgsContext.relayOpenedIndex == RELAY_INVALID || gEgsContext.relayOpenedIndex == relayIndex2) ? relayIndex2 : RELAY_ALL;

                *relayReport = (*relayReport == RELAY_INVALID || *relayReport == relayIndex2) ? relayIndex2 : RELAY_ALL;
                *relaySign = (*relaySign == RELAY_INVALID || *relaySign == relayIndex2) ? relayIndex2 : RELAY_ALL;
            }
        }
        else
        {
            *relayReport = (*relayReport == RELAY_INVALID || *relayReport == relayIndex2) ? relayIndex2 : RELAY_ALL;
            *relaySign = (*relaySign == RELAY_INVALID || *relaySign == relayIndex2) ? relayIndex2 : RELAY_ALL;
        }
    }
}

STATIC void egsGetIntValueFromObject(char *itemName, int64_t *value, cJSON *array)
{
    cJSON * item = NULL;
    
    if (NULL==itemName || NULL == value || NULL==array)
    {
        return ;
    }

    item = cJSON_GetObjectItem(array, itemName); 
    if (item && item->type == cJSON_Number)
    {
        *value = item->valueint;
    }

    return ;
}

STATIC void egsGetItemValueFromObject(char *itemName, char *value, int32_t length, cJSON *array)
{
    cJSON * item = NULL;
    
    if (NULL==itemName || NULL==value || NULL==array)
    {
        return ;
    }
    item = cJSON_GetObjectItem(array, itemName); 
    if (item && item->valuestring)
    {
        uStrSafeCopy(value, length, item->valuestring);
    }

    return ;
}

STATIC int16_t getHealthCodePermissionInfo()
{
    uint8_t total = 0, i;
    int16_t fd = -1;
    uint32_t readLen = 0;
    cJSON *root = NULL, *healthCode = NULL;
    char buf[EGS_BUFFER_LEN_256_BYTES] = {'\0'};

    egsHealthCodePermission_t healthCodeInfo;

    memset(&healthCodeInfo, 0, sizeof(egsHealthCodePermission_t));
    
    fd = curlClientReadOpen(EGS_HEALTH_CODE_PERMISSION_GET_URL, 10, NULL, NULL, NULL, NULL, NULL);
    if (fd >= 0)
    {
        readLen = uSocketReadNormalData(fd, buf, EGS_BUFFER_LEN_256_BYTES-1); 
        if (readLen > 0)
        {
            root = cJSON_Parse(buf);
            if (root)
            {
                egsGetIntValueFromObject("ret_code", &(healthCodeInfo.returnCode), root);
                egsGetItemValueFromObject("message", healthCodeInfo.message, sizeof(healthCodeInfo.message), root);
                egsGetIntValueFromObject("rate_limit", &(healthCodeInfo.rateLimit), root);
                healthCode = cJSON_GetObjectItem(root, "health_data");
                if (NULL == healthCode)
                {
                    cJSON_Delete(root);
                    return ERROR;
                }
                total = cJSON_GetArraySize(healthCode);
                for(i = 0; i < total; i++)
                {
                    cJSON *personObject = NULL;
                    personObject = cJSON_GetArrayItem(healthCode, i);
                    if(NULL == personObject)
                    {
                        cJSON_Delete(root);
                        return ERROR;
                    }
                    egsGetIntValueFromObject("data_type", &(healthCodeInfo.data[i].dataType), personObject);
                    egsGetIntValueFromObject("data_source", &(healthCodeInfo.data[i].dataSource), personObject);
                    egsGetIntValueFromObject("verification_type", &(healthCodeInfo.data[i].verificationType), personObject);
                }

                cJSON_Delete(root);
                root = NULL;
            }
            else
            {
                return ERROR;
            }
        }
        else
        {
            return ERROR;
        }

        close(fd);
        fd = 0;
    }
    else
    {
        return ERROR;
    }

    return OK;
}
/*
STATIC char *getHealthCodeDataByJson(char *idCardNumber, char *name)
{
    status_t ret = ERROR;
    char *strData = NULL;
    cJSON *getHealthCodeData = NULL;
    cJSON *deviceInfo = NULL;
    struct in_addr addr;
    char ip[32];
    char communityName[EGS_BUFFER_LEN_32_BYTES] = {'\0'};
    char dataSourceName[EGS_BUFFER_LEN_64_BYTES] = {'\0'};
    uint16_t dataSource = 0;

    if (NULL == idCardNumber || NULL == name)
    {
        return NULL;
    }

    getHealthCodeData = cJSON_CreateObject();
    deviceInfo = cJSON_CreateObject();

    if (NULL == getHealthCodeData || NULL == deviceInfo)
    {
        return NULL;
    }

    memset(ip, 0, sizeof(ip));
    addr.s_addr = nmGetActiveIp(NULL);
    inet_ntop(AF_INET, &addr, ip, sizeof(ip));

    ret = configItemValueGet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_COMMUNITY_NAME, communityName);
    if (OK == ret)
    {
        dataSource = atoi(communityName);
        if (dataSource >= EGS_HEALTH_CODE_SOURCE_MAX)
        {
            dataSource = EGS_HEALTH_CODE_SOURCE_UNKUOWN;
        }
    }
    egsHealthCodeSourceGet(dataSource, dataSourceName, sizeof(dataSourceName));
    uParaAddInt(&getHealthCodeData, "data_source", dataSource);
    uParaAddObject(&getHealthCodeData, "device_info", &deviceInfo);
    uParaAddString(&deviceInfo, "ip", ip);
    uParaAddString(&deviceInfo, "address", dataSourceName);
    uParaAddString(&deviceInfo, "latitude", "43");
    uParaAddString(&deviceInfo, "longitude", "100");

    uParaAddString(&getHealthCodeData, "id_card_number", idCardNumber);
    uParaAddString(&getHealthCodeData, "name", name);

    strData = cJSON_Print(getHealthCodeData);
    cJSON_Delete(getHealthCodeData);

    return strData;
}

STATIC char *getHealthCodeDataByQrCode(char *qrString)
{
    status_t ret = ERROR;
    char *strData = NULL;
    cJSON *getHealthCodeData = NULL;
    cJSON *deviceInfo = NULL;
    struct in_addr addr;
    char ip[32];
    char communityName[EGS_BUFFER_LEN_32_BYTES] = {'\0'};
    char dataSourceName[EGS_BUFFER_LEN_64_BYTES] = {'\0'};
    uint16_t dataSource = 0;

    if (NULL == qrString)
    {
        return NULL;
    }

    getHealthCodeData = cJSON_CreateObject();
    deviceInfo = cJSON_CreateObject();

    if (NULL == getHealthCodeData || NULL == deviceInfo)
    {
        return NULL;
    }

    memset(ip, 0, sizeof(ip));
    addr.s_addr = nmGetActiveIp(NULL);
    inet_ntop(AF_INET, &addr, ip, sizeof(ip));

    ret = configItemValueGet(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_COMMUNITY_NAME, communityName);
    if (OK == ret)
    {
        dataSource = atoi(communityName);
        if (dataSource >= EGS_HEALTH_CODE_SOURCE_MAX)
        {
            dataSource = EGS_HEALTH_CODE_SOURCE_UNKUOWN;
        }
    }
    egsHealthCodeSourceGet(dataSource, dataSourceName, sizeof(dataSourceName));
    uParaAddInt(&getHealthCodeData, "data_source", dataSource);
    uParaAddObject(&getHealthCodeData, "device_info", &deviceInfo);
    uParaAddString(&deviceInfo, "ip", ip);
    uParaAddString(&deviceInfo, "address", dataSourceName);
    uParaAddString(&deviceInfo, "latitude", "43");
    uParaAddString(&deviceInfo, "longitude", "100");

    uParaAddString(&getHealthCodeData, "qrcode", qrString);

    strData = cJSON_Print(getHealthCodeData);
    cJSON_Delete(getHealthCodeData);

    return strData;
}
*/
STATIC int32_t egsHealthCodeStatusUpdate(int32_t currStatus, int32_t reason)
{
    int32_t status;

    if (currStatus != reason && RELAY_REASON_NONE != currStatus)
    {
        status = RELAY_REASON_VERIFICATION_FAIL;
    }
    else
    {
        status = reason;
    }

    return status;
}

STATIC relayReason_e parseHealthCodeStringInfo(char *strInfo, char *content, int16_t contentLen, egsIdCardInfoTemp_t *idCardInfo, egsHealthStateInfoTemp_t *healthCodeInfo)
{
    cJSON *root = NULL;
    cJSON *payloadData = NULL;
    cJSON *healthCodeData = NULL;
    cJSON *vaccinationData = NULL;
    cJSON *nucleicAcidData = NULL;
    cJSON *antigenDectectionData = NULL;
    cJSON *tripData = NULL;
    char healthCodeStatus[NAME_LEN_MAX] = {'\0'};
    char nucleicAcidStatus[NAME_LEN_MAX] = {'\0'};
    char antigenDectectionStatus[NAME_LEN_MAX] = {'\0'};
    char idCard[NAME_LEN_MAX] = {'\0'};
    char name[NAME_LEN_MAX] = {'\0'};
    char address[EGS_BUFFER_LEN_256_BYTES] = {'\0'};
    time_t timestamp = 0;
    struct tm *timeInfo;
    time_t seconds;
    relayReason_e reason = RELAY_REASON_NONE;

    
    if (NULL == strInfo || NULL == content || NULL == idCardInfo || NULL == healthCodeInfo)
    {
        if (NULL != healthCodeInfo)
        {
            healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_FAIL;
            healthCodeInfo->passResult = EGS_PASS_FAILED;
        }
        return RELAY_REASON_VERIFICATION_FAIL;
    }

    root = cJSON_Parse(strInfo);
    if (root)
    {
        payloadData = cJSON_GetObjectItem(root, "payload");
        if (NULL == payloadData)
        {
            healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_FAIL;
            healthCodeInfo->passResult = EGS_PASS_FAILED;
            cJSON_Delete(root);
            return RELAY_REASON_VERIFICATION_FAIL;
        }

        healthCodeData = cJSON_GetObjectItem(payloadData, "1");
        vaccinationData = cJSON_GetObjectItem(payloadData, "2");
        nucleicAcidData = cJSON_GetObjectItem(payloadData, "3");
        antigenDectectionData = cJSON_GetObjectItem(payloadData, "4");
        //tripData = cJSON_GetObjectItem(payloadData, "5");
        healthCodeInfo->searchResultNums = 0;
        
        /*健康码*/
        if (NULL != healthCodeData)
        {
            healthCodeInfo->qRCodeInfo.qRCodeVisible = 1;
            healthCodeInfo->searchResultNums += 1;
            healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_SUCCESS;
            egsGetItemValueFromObject("id_card", idCard, sizeof(idCard), healthCodeData);
            egsGetItemValueFromObject("name", name, sizeof(name), healthCodeData);
            egsGetIntValueFromObject("timestamp", &timestamp, healthCodeData);
            egsGetItemValueFromObject("description", content, contentLen, healthCodeData);
            egsGetItemValueFromObject("address", address, sizeof(address), healthCodeData);
            egsGetItemValueFromObject("status", healthCodeStatus, sizeof(healthCodeStatus), healthCodeData);
            uStrSafeCopy(idCardInfo->idCardNum, sizeof(idCard), idCard);
            uStrSafeCopy(idCardInfo->name, sizeof(name), name);

            if (0 == strcmp(healthCodeStatus , EGS_HEALTH_CODE_STATUS_GREEN))
            {
                healthCodeInfo->qRCodeInfo.qRCodeState = EGS_HEALTH_CODE_STATE_NORMAL;
                uStrSafeCopy(healthCodeInfo->qRCodeInfo.qRCodeText, sizeof(healthCodeInfo->qRCodeInfo.qRCodeText), EGS_HEALTH_CODE_GREEN_RESULT);
            }
            else if (0 == strcmp(healthCodeStatus, EGS_HEALTH_CODE_STATUS_YELLOW))
            {
                healthCodeInfo->qRCodeInfo.qRCodeState = EGS_HEALTH_CODE_STATE_GENERAL;
                uStrSafeCopy(healthCodeInfo->qRCodeInfo.qRCodeText, sizeof(healthCodeInfo->qRCodeInfo.qRCodeText), EGS_HEALTH_CODE_YELLOW_RESULT);
                reason = RELAY_REASON_HEALTH_CODE_YELLOW;
            }
            else if (0 == strcmp(healthCodeStatus, EGS_HEALTH_CODE_STATUS_RED))
            {
                healthCodeInfo->qRCodeInfo.qRCodeState = EGS_HEALTH_CODE_STATE_BAD;
                uStrSafeCopy(healthCodeInfo->qRCodeInfo.qRCodeText, sizeof(healthCodeInfo->qRCodeInfo.qRCodeText), EGS_HEALTH_CODE_RED_RESULT);
                reason = RELAY_REASON_HEALTH_CODE_RED;
            }
            else if (0 == strcmp(healthCodeStatus, EGS_HEALTH_CODE_STATUS_GREY))
            {
                healthCodeInfo->qRCodeInfo.qRCodeState = EGS_HEALTH_CODE_STATE_GENERAL;
                uStrSafeCopy(healthCodeInfo->qRCodeInfo.qRCodeText, sizeof(healthCodeInfo->qRCodeInfo.qRCodeText), content);
                reason = RELAY_REASON_HEALTH_CODE_GRAY;
            }
            else
            {
                reason = RELAY_REASON_HEALTH_CODE_GRAY;
                healthCodeInfo->qRCodeInfo.qRCodeState = EGS_HEALTH_CODE_STATE_GENERAL;
                healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_FAIL;
                healthCodeInfo->passResult = EGS_PASS_FAILED;
            }

            timeInfo = localtime(&timestamp);
            strftime(healthCodeInfo->qRCodeInfo.qRCodeTime, sizeof(healthCodeInfo->qRCodeInfo.qRCodeTime), "%Y-%m-%d %H:%M:%S", timeInfo);
        }

        /*疫苗*/
        if (NULL != vaccinationData)
        {
            healthCodeInfo->vaccinationInfo.vaccinationVisible = 1;
            healthCodeInfo->searchResultNums += 1;
            egsGetItemValueFromObject("status", vaccinationData, sizeof(vaccinationData), vaccinationData);
            egsGetIntValueFromObject("timestamp", &timestamp, vaccinationData);
            
            if (0 == strcmp(vaccinationData , "0") )
            {
                healthCodeInfo->vaccinationInfo.vaccinationDose = EGS_HEALTH_CODE_STATE_NORMAL;
                uStrSafeCopy(healthCodeInfo->vaccinationInfo.vaccinationText, EGS_BUFFER_LEN_32_BYTES, "未检测");
            }
            else if (0 == strcmp(vaccinationData , "1"))
            {
                healthCodeInfo->vaccinationInfo.vaccinationDose = EGS_HEALTH_CODE_STATE_NORMAL;
                uStrSafeCopy(healthCodeInfo->vaccinationInfo.vaccinationText, EGS_BUFFER_LEN_32_BYTES, "已接种");
            }
            else if (0 == strcmp(vaccinationData , "2"))
            {
                healthCodeInfo->vaccinationInfo.vaccinationDose = EGS_HEALTH_CODE_STATE_NORMAL;
                uStrSafeCopy(healthCodeInfo->vaccinationInfo.vaccinationText, EGS_BUFFER_LEN_32_BYTES, "未接种");
            }

            timeInfo = localtime(&timestamp);
            strftime(healthCodeInfo->vaccinationInfo.vaccinationTime, sizeof(healthCodeInfo->vaccinationInfo.vaccinationTime), "%Y-%m-%d %H:%M:%S", timeInfo);
        }

        /*核酸*/
        if (NULL != nucleicAcidData)
        {
            healthCodeInfo->natInfo.natVisible = 1;
            healthCodeInfo->searchResultNums += 1;
            egsGetItemValueFromObject("status", nucleicAcidStatus, sizeof(nucleicAcidStatus), nucleicAcidData);
            egsGetIntValueFromObject("timestamp", &timestamp, nucleicAcidData);
            if (0 == strcmp(nucleicAcidStatus , "1") )
            {
                healthCodeInfo->natInfo.natState = EGS_HEALTH_CODE_STATE_NORMAL;
                uStrSafeCopy(healthCodeInfo->natInfo.natText, EGS_BUFFER_LEN_32_BYTES, "阴性");
            }
            else if (0 == strcmp(nucleicAcidStatus , "-1"))
            {
                healthCodeInfo->natInfo.natState = EGS_HEALTH_CODE_STATE_BAD;
                uStrSafeCopy(healthCodeInfo->natInfo.natText, EGS_BUFFER_LEN_32_BYTES, "阳性");
                reason = egsHealthCodeStatusUpdate(reason, RELAY_REASON_NUCLEIC_ACID_POSITIVE);
            }
            else {
                healthCodeInfo->natInfo.natState = EGS_HEALTH_CODE_STATE_GENERAL;
                uStrSafeCopy(healthCodeInfo->natInfo.natText, EGS_BUFFER_LEN_32_BYTES, "未检测");
                reason = egsHealthCodeStatusUpdate(reason, RELAY_REASON_NUCLEIC_ACID_INVALID);
            }

            if (healthCodeInfo->natInfo.natState != EGS_HEALTH_CODE_STATE_GENERAL && timestamp > 0)
            {
                timeInfo = localtime(&timestamp);
                strftime(healthCodeInfo->natInfo.natTime, sizeof(healthCodeInfo->natInfo.natTime), "%Y-%m-%d %H:%M:%S", timeInfo);
            }
            
            seconds = time(NULL);
            if ((seconds - timestamp) > (3600*egsNucleicAcidValidTimeGet()))
            {
                reason = egsHealthCodeStatusUpdate(reason, RELAY_REASON_NUCLEIC_ACID_INVALID);
                healthCodeInfo->natInfo.natState = EGS_HEALTH_CODE_STATE_GENERAL;
            }
        }
        /*抗原*/
        if (NULL != antigenDectectionData)
        {
            healthCodeInfo->antigenDetectionInfo.antigenDetectionVisible = 1;
            healthCodeInfo->searchResultNums += 1;
            egsGetItemValueFromObject("status", antigenDectectionStatus, sizeof(antigenDectectionStatus), antigenDectectionData);
            egsGetIntValueFromObject("timestamp", &timestamp, antigenDectectionData);

            
            if (0 == strcmp(antigenDectectionStatus , "1") )
            {
                healthCodeInfo->antigenDetectionInfo.antigenDetectionState = EGS_HEALTH_CODE_STATE_NORMAL;
                uStrSafeCopy(healthCodeInfo->antigenDetectionInfo.antigenDetectionText, EGS_BUFFER_LEN_32_BYTES, "阴性");
            }
            else if (0 == strcmp(antigenDectectionStatus , "-1"))
            {
                healthCodeInfo->antigenDetectionInfo.antigenDetectionState = EGS_HEALTH_CODE_STATE_BAD;
                uStrSafeCopy(healthCodeInfo->antigenDetectionInfo.antigenDetectionText, EGS_BUFFER_LEN_32_BYTES, "阳性");
                //reason = RELAY_REASON_ANTIGEN_POSITIVE;
            }
            else {
                healthCodeInfo->antigenDetectionInfo.antigenDetectionState = EGS_HEALTH_CODE_STATE_GENERAL;
                uStrSafeCopy(healthCodeInfo->antigenDetectionInfo.antigenDetectionText, EGS_BUFFER_LEN_32_BYTES, "未检测");
                //reason = RELAY_REASON_ANTIGEN_INVALID;
            }

            if (timestamp > 0)
            {
                timeInfo = localtime(&timestamp);
                strftime(healthCodeInfo->antigenDetectionInfo.antigenDetectionTime, sizeof(healthCodeInfo->antigenDetectionInfo.antigenDetectionTime), "%Y-%m-%d %H:%M:%S", timeInfo);
            }
        }
        /*行程码*/
        if (NULL != tripData)
        {
            healthCodeInfo->tripInfo.tripVisible = 1;
            healthCodeInfo->searchResultNums += 1;
            /*待补充*/
        }
        cJSON_Delete(root);
        return reason;
        
    }

    healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_FAIL;
    healthCodeInfo->passResult = EGS_PASS_FAILED;
    cJSON_Delete(root);
    return RELAY_REASON_VERIFICATION_FAIL;


}

STATIC relayReason_e parseHealthCodeStringForOCR(char *strInfo, egsIdCardInfoTemp_t *idCardInfo, egsHealthStateInfoTemp_t *healthCodeInfo)
{
    cJSON *root = NULL;
    cJSON *healthCodeData = NULL;
    char name[EGS_BUFFER_LEN_32_BYTES] = {'\0'};
    char idCardNumber[EGS_BUFFER_LEN_64_BYTES] = {'\0'};
    char timeString[EGS_BUFFER_LEN_32_BYTES] = {'\0'};
    char color[EGS_BUFFER_LEN_32_BYTES] = {'\0'};
    char vaccination[EGS_BUFFER_LEN_64_BYTES] = {'\0'};
    relayReason_e reason = RELAY_REASON_NONE;

    if (NULL == strInfo || NULL == idCardInfo || NULL == healthCodeInfo)
    {
        if (NULL != healthCodeInfo)
        {
            healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_FAIL;
        }
        return RELAY_REASON_VERIFICATION_FAIL;
    }
    
    healthCodeInfo->qRCodeInfo.qRCodeVisible = 1;
    healthCodeInfo->searchResultNums += 1;
    root = cJSON_Parse(strInfo);
    if (root)
    {
        healthCodeData = cJSON_GetObjectItem(root, "Response");
        if (NULL == healthCodeData)
        {
            cJSON_Delete(root);
            healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_FAIL;
            return RELAY_REASON_VERIFICATION_FAIL;
        }
        egsGetItemValueFromObject("Name", name, sizeof(name), healthCodeData);
        egsGetItemValueFromObject("IDNumber", idCardNumber, sizeof(idCardNumber), healthCodeData);
        egsGetItemValueFromObject("Time", timeString, sizeof(timeString), healthCodeData);
        egsGetItemValueFromObject("Color", color, sizeof(color), healthCodeData);
        egsGetItemValueFromObject("Vaccination", vaccination, sizeof(vaccination), healthCodeData);
        //TestingInterval
        //TestingResult
        //TestingTime
        //RequestId
        if (0 == strlen(color))
        {
            cJSON_Delete(root);
            healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_FAIL;
            return RELAY_REASON_VERIFICATION_FAIL;
        }
        uStrSafeCopy(idCardInfo->idCardNum, sizeof(idCardNumber), idCardNumber);
        uStrSafeCopy(idCardInfo->name, sizeof(name), name);
        uStrSafeCopy(healthCodeInfo->qRCodeInfo.qRCodeTime, sizeof(healthCodeInfo->qRCodeInfo.qRCodeTime), timeString);
        if (NULL != strstr(color , "绿"))
        {
            healthCodeInfo->qRCodeInfo.qRCodeState = EGS_HEALTH_CODE_STATE_NORMAL;
            uStrSafeCopy(healthCodeInfo->qRCodeInfo.qRCodeText, sizeof(healthCodeInfo->qRCodeInfo.qRCodeText), EGS_HEALTH_CODE_GREEN_RESULT);
        }
        else if (NULL != strstr(color , "红"))
        {
            healthCodeInfo->qRCodeInfo.qRCodeState = EGS_HEALTH_CODE_STATE_BAD;
            uStrSafeCopy(healthCodeInfo->qRCodeInfo.qRCodeText, sizeof(healthCodeInfo->qRCodeInfo.qRCodeText), EGS_HEALTH_CODE_RED_RESULT);
            reason = RELAY_REASON_HEALTH_CODE_RED;

        }
        else if (NULL != strstr(color , "黄"))
        {
            healthCodeInfo->qRCodeInfo.qRCodeState = EGS_HEALTH_CODE_STATE_GENERAL;
            uStrSafeCopy(healthCodeInfo->qRCodeInfo.qRCodeText, sizeof(healthCodeInfo->qRCodeInfo.qRCodeText), EGS_HEALTH_CODE_YELLOW_RESULT);
            reason = RELAY_REASON_HEALTH_CODE_YELLOW;
        }
        else
        {
            healthCodeInfo->qRCodeInfo.qRCodeState = EGS_HEALTH_CODE_STATE_GENERAL;
            uStrSafeCopy(healthCodeInfo->qRCodeInfo.qRCodeText, sizeof(healthCodeInfo->qRCodeInfo.qRCodeText), EGS_HEALTH_CODE_YELLOW_RESULT);
            reason = RELAY_REASON_HEALTH_CODE_GRAY;
            healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_FAIL;
        }
        healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_SUCCESS;
        cJSON_Delete(root);
        return reason;
    }
    
    healthCodeInfo->searchResultCode = EGS_GET_HEALTH_CODE_FAIL;
    return RELAY_REASON_VERIFICATION_FAIL;
}

STATIC int32_t egsMultiCheckProcess(egsRelayOpenInfo_t *openInfo)
{
    int32_t num = 0, i = 0, type;
    char itemArray[EGS_MULTI_MAX][NAME_LEN_MAX];
    char fullPath[FILE_PATH_LEN_MAX] = {0};
    char itemValue[DOMAIN_LEN_MAX];
    char *str=NULL, *curValue=NULL;
    relayIndex_e relay;

    if (gEgsContext.multiInfo == NULL)
    {
        logError(egsMainLogName, "%s param null \n", __FUNCTION__);
        return 0;
    }

    if (gEgsContext.multiInfo->relay != RELAY_INVALID && gEgsContext.multiInfo->relay != openInfo->relayIndex)
    {
        if (RELAY_ALL == openInfo->relayIndex)
        {
            openInfo->relayIndex = gEgsContext.multiInfo->relay;
        }
        else if (RELAY_ALL == gEgsContext.multiInfo->relay)
        {
            gEgsContext.multiInfo->relay = openInfo->relayIndex;
        }
        else
        {
            openInfo->result = RELAY_OPEN_FAILED;
            openInfo->relayIndex = gEgsContext.multiInfo->relay;
            return 0;
        }
    }
    else
    {
        gEgsContext.multiInfo->relay = openInfo->relayIndex;
    }
   
    memset(itemValue, 0, sizeof(itemValue));
    egsConfigRuleValueGet(gEgsContext.multiInfo->multiRuleIndex, itemValue, sizeof(itemValue));
    if (strlen(itemValue) == 0)
    {
        logError(egsMainLogName, "%s itemValue empty \n", __FUNCTION__);
        return 0;
    }

    num = uStrListGet(itemValue, itemArray, EGS_MULTI_MAX, NAME_LEN_MAX, ';');
    if (num > 1)
    {
        i = 0;
        while (i < num)
        {
            type = egsMultiCheckTypeGet(itemArray[i]);
            logDebug(egsMainLogName, "%s type=%d,itemArray[%d]=%s\n", __FUNCTION__, type, i, itemArray[i]);
            if (type != EGS_MULTI_MAX)
            {
                if (!gEgsContext.multiInfo->multiPass[type])
                {
                    if (EGS_MULTI_CARD == type)
                    {
                        if (!egsConfigCardReaderEnableGet(openInfo->relayIndex))
                        {
                            gEgsContext.multiInfo->multiPass[type] = TRUE;
                            openInfo->result = RELAY_OPEN_FAILED;
                            openInfo->reason = RELAY_REASON_CARD_NOT_SUPPORT;
                            if (EGS_STATUS_CHECK_PWD == gEgsContext.status)
                            {
                                openInfo->type = RELAY_OPEN_TYPE_CARD_AND_PWD;
                            }
                            else if (EGS_STATUS_CHECK_FACE == gEgsContext.status)
                            {
                                openInfo->type = RELAY_OPEN_TYPE_FACE_AND_CARD;
                            }
                            return 0;
                        }
                        
                        imToneGetRingPathByCurrentLang(EGS_VOICE_SLOT_CARD, fullPath, sizeof(fullPath));
                        imRingTonePlayWithReason(IM_TONE_RING, EGS_VOICE_SLOT_CARD, fullPath, 1, CFM_RING_REASON_MAX);
                        
                        egsStatusUpdate(EGS_STATUS_CHECK_CARD);
                        if (gEgsContext.multiInfo->multiTimerId > 0)
                        {
                            uTimerRefreshSec(gEgsContext.multiInfo->multiTimerId, EGS_MULTI_CHECK_TIMEOUT);
                        }
                        else
                        {
                            gEgsContext.multiInfo->multiTimerId = uTimerAddSec(egsTimeOutInform, EGS_TIMER_MULTI_CHECK, EGS_MULTI_CHECK_TIMEOUT);
                        }
                        return 1;
                    }
                    else if (EGS_MULTI_PWD == type)
                    {
                       if (!egsConfigPwdEnableGet(openInfo->relayIndex))
                        {
                            gEgsContext.multiInfo->multiPass[type] = TRUE;
                            openInfo->result = RELAY_OPEN_FAILED;
                            openInfo->reason = RELAY_REASON_PWD_NOT_SUPPORT;
                            if (EGS_STATUS_CHECK_CARD == gEgsContext.status)
                            {
                                openInfo->type = RELAY_OPEN_TYPE_CARD_AND_PWD;
                            }
                            else if (EGS_STATUS_CHECK_FACE == gEgsContext.status)
                            {
                                openInfo->type = RELAY_OPEN_TYPE_FACE_AND_PWD;
                            }
                            return 0;
                        }

                        imToneGetRingPathByCurrentLang(EGS_VOICE_ENTER_PWD, fullPath, sizeof(fullPath));
                        imRingTonePlayWithReason(IM_TONE_RING, EGS_VOICE_ENTER_PWD, fullPath, 1, CFM_RING_REASON_MAX);
                       
                        egsStatusUpdate(EGS_STATUS_CHECK_PWD);
                        
                        if (gEgsContext.multiInfo->multiTimerId > 0)
                        {
                            uTimerRefreshSec(gEgsContext.multiInfo->multiTimerId, EGS_MULTI_CHECK_TIMEOUT);
                        }
                        else
                        {
                            gEgsContext.multiInfo->multiTimerId = uTimerAddSec(egsTimeOutInform, EGS_TIMER_MULTI_CHECK, EGS_MULTI_CHECK_TIMEOUT);
                        }
                        return 1;
                    }
                    else if (EGS_MULTI_FACE == type)
                    {
                        if (!egsConfigFaceEnableGet(openInfo->relayIndex))
                        {
                            gEgsContext.multiInfo->multiPass[type] = TRUE;
                            openInfo->result = RELAY_OPEN_FAILED;
                            openInfo->reason = RELAY_REASON_FACE_NOT_SUPPORT;
                            if (EGS_STATUS_CHECK_CARD == gEgsContext.status)
                            {
                                openInfo->type = RELAY_OPEN_TYPE_FACE_AND_CARD;
                            }
                            else if (EGS_STATUS_CHECK_PWD == gEgsContext.status)
                            {
                                openInfo->type = RELAY_OPEN_TYPE_FACE_AND_PWD;
                            }
                            return 0;
                        }
                        egsStatusUpdate(EGS_STATUS_CHECK_FACE);
                        if (gEgsContext.multiInfo->multiTimerId > 0)
                        {
                            uTimerRefreshSec(gEgsContext.multiInfo->multiTimerId, EGS_MULTI_CHECK_TIMEOUT);
                        }
                        else
                        {
                            gEgsContext.multiInfo->multiTimerId = uTimerAddSec(egsTimeOutInform, EGS_TIMER_MULTI_CHECK, EGS_MULTI_CHECK_TIMEOUT);
                        }
                        return 1;
                    }
                    else if (EGS_MULTI_QR_CODE == type)
                    {
                        /*暂不处理*/
                        gEgsContext.multiInfo->multiPass[type] = TRUE;
                        i++;
                        continue;
                    }
                    else if (EGS_MULTI_ID_CARD == type)
                    {
                        char value[] = "read";
                        
                        if (!egsConfigIDCardEnableGet(openInfo->relayIndex))
                        {
                            gEgsContext.multiInfo->multiPass[type] = TRUE;
                            openInfo->result = RELAY_OPEN_FAILED;
                            openInfo->reason = RELAY_REASON_IDENTIFY_NOT_SUPPORT;
                            return 0;
                        }
                        egsRemoveIdCardInfoFile();

                        if (gEgsHealthCodeInfoFunc.idCardNoticeCb && EGS_LOW_FREQUENCY_CARD_OPEN == sysInfoLowFrequencyCardSupport())
                        {
                            gEgsHealthCodeInfoFunc.idCardNoticeCb(value);
                        }

                        gEgsContext.multiInfo->multiTimerId = uTimerAddSec(egsTimeOutInform, EGS_TIMER_MULTI_CHECK, EGS_MULTI_CHECK_TIMEOUT);
                        egsStatusUpdate(EGS_STATUS_CHECK_IDENTITY);
                        egsFaceFeatureDestroy(&(gEgsContext.faceFeatureResult));
                        egsFaceFeatureExtract(gEgsContext.multiInfo->facePath, &gEgsContext.faceFeatureResult);
                        egsMultiCheckTonePlay(EGS_MULTI_ID_CARD);
                        return 1;
                    }
                    else if (EGS_MULTI_TEMP == type)
                    {
                        char tempRange[IM_TEMP_VALUE_LEN];
                        char tempArray[2][IM_TEMP_VALUE_LEN];
                        int32_t tempNum;
                        char tempExtra[32] = {'\0'}; 
                        float temperature = (float)gEgsContext.multiInfo->temperature / 100;

                        if (!egsConfigTempEnableGet(openInfo->relayIndex))
                        {
                            gEgsContext.multiInfo->multiPass[type] = TRUE;
                            openInfo->result = RELAY_OPEN_FAILED;
                            openInfo->reason = RELAY_REASON_TEMP_NOT_SUPPORT;
                            return 0;
                        }

                        memset(tempRange, 0, sizeof(tempRange));
                        memset(&tempArray, 0, 2*IM_TEMP_VALUE_LEN);
                        snprintf(tempExtra, sizeof(tempExtra), "%.2f℃", temperature);
                        egsRelayExtraItemCopy(tempExtra, openInfo->extra, EGS_TEMPERATURE_HEADER, IM_EXTRA_DATA_LEN);
                        
                        egsMultiCheckPassItemCopy(EGS_TEMP_STR);
                        uStrSafeCopy(openInfo->multiCheckItem, sizeof(openInfo->multiCheckItem), gEgsContext.multiInfo->multiPassItem);
                        egsConfigFaceTempRangeGet(tempRange, IM_TEMP_VALUE_LEN);
                        tempNum = uStrListGet(tempRange, tempArray, 2, IM_TEMP_VALUE_LEN, '-');
                        gEgsContext.multiInfo->temperature = egsFaceTempGet();
                        if (tempNum!=2 || gEgsContext.multiInfo->temperature<atoi(tempArray[0]) || gEgsContext.multiInfo->temperature>atoi(tempArray[1]))
                        {
                            if (openInfo->reason == RELAY_REASON_NONE)
                            {
                                openInfo->reason = RELAY_REASON_TEMP_FAIL;
                            }
                            logDebug(egsMainLogName, "%s temp[%d] invalid \n", __FUNCTION__, gEgsContext.multiInfo->temperature); 
                            if (strcasecmp(itemArray[i], EGS_TEMP_N_STR) != 0)
                            {
                                openInfo->result = RELAY_OPEN_FAILED;
                                egsRelayOpenProcess(openInfo);
                                egsStatusUpdate(EGS_STATUS_NORMAL);
                                return 1;
                            }
                            else
                            {
                                gEgsContext.multiInfo->multiPass[type] = TRUE;
                            }
                        }
                    }
                    else if (EGS_MULTI_HEALTH_CODE == type)
                    {
                        char value[] = "read";
                        egsHealthCodeInfoGet_t healthCodeGet;
                    
                        if (!egsConfigHealthCodeEnableGet(openInfo->relayIndex))
                        {
                            gEgsContext.multiInfo->multiPass[type] = TRUE;
                            openInfo->result = RELAY_OPEN_FAILED;
                            openInfo->reason = RELAY_REASON_HEALTH_CODE_NOT_SUPPORT;
                            return 0;
                        }

                        memset(&healthCodeGet, 0, sizeof(egsHealthCodeInfoGet_t));

                        egsMultiCheckPassItemCopy(EGS_HEALTH_CODE_STR);
                        if (strlen(gEgsContext.multiInfo->IDCardNumber) > 0)
                        {
                            egsIdCardInfoTemp_t idCardInfo;
                            memset(&idCardInfo, 0, sizeof(egsIdCardInfoTemp_t));
                            
                            idCardInfo.searchResultCode = EGS_GET_HEALTH_CODE_ING;
                            uStrSafeCopy(idCardInfo.img, sizeof(idCardInfo.img), openInfo->recordPic);

                            if (gEgsHealthCodeInfoFunc.idCardInfoDisplayCb)
                            {
                                gEgsHealthCodeInfoFunc.idCardInfoDisplayCb(&idCardInfo);
                            }
                            healthCodeGet.type = EGS_GET_HEALTH_CODE_BY_IDCARD;
                            uStrSafeCopy(healthCodeGet.name, sizeof(healthCodeGet.name), gEgsContext.multiInfo->userName);
                            uStrSafeCopy(healthCodeGet.IDCardNumber, sizeof(healthCodeGet.IDCardNumber), gEgsContext.multiInfo->IDCardNumber);
                            uEventRaise(EGS_HEALTH_CODE_GET_EVENT, &healthCodeGet, sizeof(egsHealthCodeInfoGet_t));
                            /*
                            if (ERROR == egsHealthCodeProcess(openInfo, EGS_GET_HEALTH_CODE_BY_IDCARD, NULL))
                            {
                                if (strcasecmp(itemArray[i], EGS_HEALTH_CODE_N_STR) != 0)
                                {
                                    openInfo->result = RELAY_OPEN_FAILED;
                                    uStrSafeCopy(openInfo->multiCheckItem, sizeof(openInfo->multiCheckItem), gEgsContext.multiInfo->multiPassItem);
                                    egsRelayOpenProcess(openInfo);
                                    egsStatusUpdate(EGS_STATUS_NORMAL);
                                    return 1;
                                }
                            }*/
                            //gEgsContext.multiInfo->multiPass[type] = TRUE;
                            egsMultiCheckTonePlay(EGS_MULTI_HEALTH_CODE);
                            return 1;
                        }
                        else
                        {
                            egsRemoveIdCardInfoFile();
                            if (gEgsContext.multiInfo->multiTimerId > 0)
                            {
                                uTimerRefreshSec(gEgsContext.multiInfo->multiTimerId, EGS_MULTI_CHECK_TIMEOUT);
                            }
                            else
                            {
                                gEgsContext.multiInfo->multiTimerId = uTimerAddSec(egsTimeOutInform, EGS_TIMER_MULTI_CHECK, EGS_MULTI_CHECK_TIMEOUT);
                            }

                            if (gEgsHealthCodeInfoFunc.idCardNoticeCb && EGS_LOW_FREQUENCY_CARD_OPEN == sysInfoLowFrequencyCardSupport())
                            {
                                gEgsHealthCodeInfoFunc.idCardNoticeCb(value);
                            }
                            egsStatusUpdate(EGS_STATUS_CHECK_HEALTHCODE);
                            if (strlen(gEgsContext.multiInfo->facePath) > 0)
                            {
                                egsFaceFeatureDestroy(&(gEgsContext.faceFeatureResult));
                                egsFaceFeatureExtract(gEgsContext.multiInfo->facePath, &gEgsContext.faceFeatureResult);
                            }
                            egsMultiCheckTonePlay(EGS_MULTI_HEALTH_CODE);
                            return 1;
                        }
                    }
                    else if (EGS_MULTI_MASK == type)
                    {
                        if (!egsConfigMaskEnableGet(openInfo->relayIndex))
                        {
                            gEgsContext.multiInfo->multiPass[type] = TRUE;
                            openInfo->result = RELAY_OPEN_FAILED;
                            openInfo->reason = RELAY_REASON_MASK_NOT_SUPPORT;
                            return 0;
                        }
                        egsMultiCheckPassItemCopy(EGS_MASK_STR);
                        uStrSafeCopy(openInfo->multiCheckItem, sizeof(openInfo->multiCheckItem), gEgsContext.multiInfo->multiPassItem);
                        if (!gEgsContext.multiInfo->masks)
                        {
                            if (openInfo->reason == RELAY_REASON_NONE)
                            {
                                openInfo->reason = RELAY_REASON_MASK_FAIL;
                            }
                            logDebug(egsMainLogName, "%s masks[%d] invalid \n", __FUNCTION__, gEgsContext.multiInfo->masks); 
                            if (strcasecmp(itemArray[i], EGS_MASK_N_STR) != 0)
                            {
                                openInfo->result = RELAY_OPEN_FAILED;
                                egsRelayOpenProcess(openInfo);
                                egsStatusUpdate(EGS_STATUS_NORMAL);
                                return 1;
                            }
                            else
                            {
                                gEgsContext.multiInfo->multiPass[type] = TRUE;
                            }
                        }
                    }
                }
            }
            i++;
        }
    }

    return 0;
}

STATIC status_t egsDtmfReceivedProcess(egsDtmfEvent_t *dtmfInfo)
{
    imTableExecResult_e dbRes = IM_TABLE_ERROR;
    int32_t inputLen = 0;
    egsSummaryInfo_t info;
    egsProfileInfo_t profileInfo;
    relayOpenResult_e openResult = RELAY_OPEN_FAILED;
    egsRelayOpenInfo_t openInfo;
    bool_t periodCheck = FALSE;

    if (NULL == dtmfInfo)
    {
        logDebug(egsMainLogName, "%s empty info \n", __FUNCTION__);
        return ERROR;
    }

    logDebug(egsMainLogName, "%s dtmf=%c,chan=%d,number=%s\n", 
        __FUNCTION__, dtmfInfo->dtmf, dtmfInfo->chan, dtmfInfo->number);

    if (egsStatusIsMultiCheck(gEgsContext.status))
    {
        /*
        待后续扩展
        */
        logInfo(egsMainLogName, "%s multiple check do nothing.", __FUNCTION__);
        return ERROR;
    }
    
    memset(&info, 0, sizeof(egsSummaryInfo_t));
    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
    if (gEgsContext.dtmfTimerId > 0)
    {
        uTimerDel(gEgsContext.dtmfTimerId);
        gEgsContext.dtmfTimerId = 0;
    }
     
    if (dtmfInfo->chan != gEgsContext.callChan)
    {
        logDebug(egsMainLogName, "%s refresh \n", __FUNCTION__);
        egsDtmfInputClear();
        gEgsContext.callChan = dtmfInfo->chan;
        uStrSafeCopy(gEgsContext.number, E164_LEN_MAX, dtmfInfo->number);
    }

    if (egsStatusGet() != EGS_STATUS_REMOTE_INPUT)
    {
        egsStatusUpdate(EGS_STATUS_REMOTE_INPUT);
    }
     
    if ('#' == dtmfInfo->dtmf)
    {
        if (strlen(gEgsContext.dtmfBuf) == 0)
        {
            logDebug(egsMainLogName, "%s dtmfBuf is empty \n", __FUNCTION__);
            return ERROR;
        }
        else
        {
            logDebug(egsMainLogName, "%s Fixed character \n", __FUNCTION__);
            dbRes = IM_TABLE_ERROR;
        }
    }
    else
    {
        inputLen = strlen(gEgsContext.dtmfBuf);
        gEgsContext.dtmfBuf[inputLen] = dtmfInfo->dtmf;
        inputLen++;

        dbRes = egsRemotePwdInfoGet(gEgsContext.dtmfBuf, dtmfInfo->number, &info, -1);
        if (dbRes!=IM_TABLE_SUCCESS && inputLen<EGS_DTMF_MAX_LEN-1)
        {
            logDebug(egsMainLogName, "%s start timer \n", __FUNCTION__);
            gEgsContext.dtmfTimerId = uTimerAddSec((void*)egsTimeOutInform, EGS_TIMER_DTMF_REMOTE, EGS_DTMF_INPUT_TIMEOUT);
            return OK;
        }
    }
    
    logDebug(egsMainLogName, "%s dbRes=%d number is %s\n", __FUNCTION__, dbRes, info.number); 
    if (WIEGAND_MODE_OUT==egsConfigWiegandModeGet() && WIEGAND_OUTPUT_DISABLE!=egsConfigWiegandPwdOutputGet())
    {
        egswiegandPwdOutput(gEgsContext.dtmfBuf);
    }
    if (dbRes == IM_TABLE_SUCCESS)
    {
        if (info.status == EGS_TABLE_PERIOD)
        {
            if (TRUE == egsTimeProfileCheck(info.profile))
            {
            	openResult = RELAY_OPEN_SUCCESS;
            	if (info.times > 0)
            	{
            	    info.times--;
            	    if (info.times == 0)
            	    {
            		info.status = EGS_TABLE_DISABLE;
            	    }
            	}
            	egsSummaryInfoSetById(&info, info.id);
            }
            else
            {
            	openInfo.reason = RELAY_REASON_TIME_FAIL;
            }  
        }
        else if (info.status == EGS_TABLE_ENABLE)
        {
            openResult = RELAY_OPEN_SUCCESS;
            if (info.times > 0)
            {
                info.times--;
                if (info.times == 0)
                {
                    info.status = EGS_TABLE_DISABLE;
                }
                egsSummaryInfoSetById(&info, info.id);
            }
        }
        else
        {
            openInfo.reason = RELAY_REASON_DISABLE;
        }

        openInfo.result = openResult;
        openInfo.relayIndex = info.relay;
        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
        if (strlen(info.number) == 0)
        {
            egsRelayExtraItemCopy(dtmfInfo->number, openInfo.extra, EGS_SIP_NUMBER_HEADER, IM_EXTRA_DATA_LEN);
        }
        else
        {
            egsRelayExtraItemCopy(info.number, openInfo.extra, EGS_REMOTEPWD_HEADER, IM_EXTRA_DATA_LEN);
        }
        uStrSafeCopy(openInfo.refID, IM_EXTRA_DATA_LEN, info.refId);
    }
    else
    {
        openInfo.result = RELAY_OPEN_FAILED;
        openInfo.reason = RELAY_REASON_PWD_ERROR;
        openInfo.relayIndex = RELAY_1;
        egsRelayExtraItemCopy(dtmfInfo->number, openInfo.extra, EGS_SIP_NUMBER_HEADER, IM_EXTRA_DATA_LEN);
    }

    logDebug(egsMainLogName, "%s openResult %d \n", __FUNCTION__, openResult); 
    openInfo.type = RELAY_OPEN_TYPE_REMOTEPWD;
    egsRelayOpenProcess(&openInfo);
    egsDtmfInputClear();
    egsStatusUpdate(EGS_STATUS_NORMAL);
    return OK;
}

STATIC status_t egsKeypadInputReceivedProcess(egsKeypadInputEvent_t *keypadInfo)
{
    egsKeypadReport_t reportInfo;
    int32_t inputLen = 0, index;
    bool_t isDefaultTimer = FALSE;
    char itemValue[DOMAIN_LEN_MAX] = {'\0'};
    char enableOverTime[VSOT_VALUE_MAX_LEN] = {'\0'};
    char overTime[VSOT_VALUE_MAX_LEN] = {'\0'};
    int32_t customTimeOut = 0;
    int32_t curStatus = egsStatusGet();
    int32_t keypadMode = egsConfigKeypadModeGet();
    egspwdRecvInfo_t pwdRecvinfo;
    cfmDialedNumInfo_t numInfo;
    char dtmf;
    
    if (NULL == keypadInfo)
    {
        logDebug(egsMainLogName, "%s empty info \n", __FUNCTION__);
        return ERROR;
    }

    logDebug(egsMainLogName, "%s key=%d,curStatus=%d,keypadMode=%d\n", __FUNCTION__, keypadInfo->key, curStatus, keypadMode);

    
    if (keypadMode == KEYPAD_MODE_DISABLE)
    {
        logDebug(egsMainLogName, "%s %d do nothing\n", __FUNCTION__, __LINE__);
        return OK;
    }

    if (egsStatusIsMultiCheck(gEgsContext.status))
    {
        if (gEgsContext.dtmfTimerId > 0)
        {
            uTimerDel(gEgsContext.dtmfTimerId);
            gEgsContext.dtmfTimerId = 0;
        }

        if (gEgsContext.multiInfo->multiTimerId > 0)
        {
            uTimerRefreshSec(gEgsContext.multiInfo->multiTimerId, EGS_MULTI_CHECK_TIMEOUT);
        }

        if (!egsIsDtmfCheck(keypadInfo->key))
        {
            if (keypadInfo->key == KEY_LOCK)
            {
                if (strlen(gEgsContext.dtmfBuf))
                {
                    memset(&pwdRecvinfo, 0, sizeof(egspwdRecvInfo_t));
                    uStrSafeCopy(pwdRecvinfo.pwd, EGS_DTMF_MAX_LEN, gEgsContext.dtmfBuf);
                    egsPwdReceivedProcess(&pwdRecvinfo);
                }
            }
            else 
            {
                memset(&pwdRecvinfo, 0, sizeof(egspwdRecvInfo_t));
                pwdRecvinfo.result = TRUE;
                uStrSafeCopy(pwdRecvinfo.pwd, EGS_DTMF_MAX_LEN, gEgsContext.dtmfBuf);
                egsPwdReceivedProcess(&pwdRecvinfo);
            }
            return OK;
        }
        logInfo(egsMainLogName, "%s pwd multiple check.", __FUNCTION__);
    }
    else
    {
        if (keypadInfo->key == KEY_LOCK)
        {
            if (curStatus == EGS_STATUS_NORMAL)
            {
                egsStatusUpdate(EGS_STATUS_KEYPAD_INPUT);
                imTonePlay(TONE_DIALING);
                gEgsContext.dtmfTimerId = uTimerAddSec((void*)egsTimeOutInform, EGS_TIMER_DTMF_LOCAL, EGS_DTMF_INPUT_TIMEOUT);
            }
            else if (curStatus == EGS_STATUS_KEYPAD_INPUT)
            {
                if (gEgsContext.dtmfTimerId > 0)
                {
                    uTimerDel(gEgsContext.dtmfTimerId);
                    gEgsContext.dtmfTimerId = 0;
                }
                
                if (strlen(gEgsContext.dtmfBuf))
                {
                    memset(&pwdRecvinfo, 0, sizeof(egspwdRecvInfo_t));
                    uStrSafeCopy(pwdRecvinfo.pwd, EGS_DTMF_MAX_LEN, gEgsContext.dtmfBuf);
                    egsPwdReceivedProcess(&pwdRecvinfo);
                }
                else
                {
                    imRingToneStop(IM_TONE_TONE);
                    logInfo(egsMainLogName, "%s exit pwd input\n", __FUNCTION__);
                }

                index = egsConfigRuleIndexGetByItem(EGS_PWD_STR);
                if (index != -1)
                {
                    egsConfigRuleValueGet(index, itemValue, sizeof(itemValue));
                }

                if (!strlen(itemValue))
                {
                    egsStatusUpdate(EGS_STATUS_NORMAL);
                }
            }
            else
            {
                logDebug(egsMainLogName, "%s %d do nothing\n", __FUNCTION__, __LINE__);
            }
            return OK;
        }
        
        if (curStatus != EGS_STATUS_KEYPAD_INPUT)
        {
            if (curStatus!=EGS_STATUS_NORMAL)
            {
                logDebug(egsMainLogName, "%s %d do nothing\n", __FUNCTION__, __LINE__);
                return OK;
            }
            else
            {
                egsStatusUpdate(EGS_STATUS_KEYPAD_INPUT);
            }
        }
    }
        
    if (gEgsContext.dtmfTimerId > 0)
    {
        uTimerDel(gEgsContext.dtmfTimerId);
        gEgsContext.dtmfTimerId = 0;
    }
    gEgsContext.callChan = -1;

    dtmf = dmKeyToChar(keypadInfo->key);
    if (WIEGAND_MODE_OUT==egsConfigWiegandModeGet() && WIEGAND_OUTPUT_FREUND == egsConfigWiegandPwdOutputGet())
    {
        memset(&pwdRecvinfo, 0, sizeof(egspwdRecvInfo_t));
        pwdRecvinfo.pwd[0] = dtmf;
        pwdRecvinfo.pwd[1] = '\0';
        egsPwdReceivedProcess(&pwdRecvinfo);
    }
    else if ('#' == dtmf)
    {
        if (strlen(gEgsContext.dtmfBuf) == 0)
        {
            imRingToneStop(IM_TONE_TONE);
            logDebug(egsMainLogName, "%s dtmfBuf is empty \n", __FUNCTION__);
            if (egsStatusIsMultiCheck(gEgsContext.status))
            {
                memset(&pwdRecvinfo, 0, sizeof(egspwdRecvInfo_t));
                pwdRecvinfo.result = TRUE;
                egsPwdReceivedProcess(&pwdRecvinfo);
            }
        }
        else
        {
            logDebug(egsMainLogName, "%s Fixed character \n", __FUNCTION__);
            memset(&pwdRecvinfo, 0, sizeof(egspwdRecvInfo_t));
            uStrSafeCopy(pwdRecvinfo.pwd, EGS_DTMF_MAX_LEN, gEgsContext.dtmfBuf);
            egsPwdReceivedProcess(&pwdRecvinfo);
        }
        
        if (!egsStatusIsMultiCheck(gEgsContext.status))
        {
            egsStatusUpdate(EGS_STATUS_NORMAL);
        }
    }
    else
    {
        imTonePlay(TONE_DTMF0);
        taskDelay(10);
        inputLen = strlen(gEgsContext.dtmfBuf);
        gEgsContext.dtmfBuf[inputLen] = dtmf;
        inputLen++;
        if (inputLen >= EGS_DTMF_MAX_LEN-1)
        {
            memcpy(gEgsContext.dtmfBuf, gEgsContext.dtmfBuf+1, EGS_DTMF_MAX_LEN-1-1);
            gEgsContext.dtmfBuf[EGS_DTMF_MAX_LEN-1] = '\0';
        }
        gEgsContext.dtmfTimerId = uTimerAddSec((void*)egsTimeOutInform, EGS_TIMER_DTMF_LOCAL, EGS_DTMF_INPUT_TIMEOUT);
    }
    
    return OK;
}

STATIC status_t egsCardReceivedProcess(egsCardRecvInfo_t *recvInfo)
{
    imTableExecResult_e dbRes = 0;
    egsSummaryInfo_t info;
    int32_t doorIndex = 0;
    egsRelayOpenInfo_t openInfo;
    relayOpenResult_e openResult = RELAY_OPEN_FAILED;
    egsStatus_e egsStatus = egsStatusGet();
    egsCardReport_t reportInfo;
    int32_t multiIndex = -1;
    egsSummaryInfo_t faceInfo;
    if (NULL == recvInfo)
    {
        logDebug(egsMainLogName, "%s recvInfo error.", __FUNCTION__);
        return ERROR;
    }

    logDebug(egsMainLogName, "%s type=%d,cardId=%s,egsStatus=%s.", __FUNCTION__, recvInfo->type, recvInfo->cardId, egsStatusToString(egsStatus));

    if (egsConfigWiegandModeGet() == WIEGAND_MODE_OUT)
    {
        int32_t format = CARD_FORMAT_8H10D;
        
        logDebug(egsMainLogName, "%s wiegand out proces.", __FUNCTION__);
        if (recvInfo->type == EGS_CARD_READER_NFC || recvInfo->type == EGS_CARD_READER_RFID)
        {
            format = egsConfigRfidFormatGet();
        }
        else if (recvInfo->type == EGS_CARD_READER_WIEGAND)
        {
            format = egsConfigWiegandFormatGet();
        }

        egswiegandOutput(recvInfo->cardId, egsConfigWiegandBitsGet(), format);
        //return OK;  
    }

    if (!egsConfigCardReaderEnableGet(RELAY_ALL))
    {
        memset(&info, 0, sizeof(egsSummaryInfo_t));
        memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
        logInfo(egsMainLogName, "%s card reader disable.", __FUNCTION__);
        egsCardInfoGetByCardId(recvInfo->cardId, &info, -1);
        openInfo.relayIndex = info.relay;
        openInfo.type = RELAY_OPEN_TYPE_CARD;
        openInfo.result = RELAY_OPEN_FAILED;
        openInfo.reason = RELAY_REASON_CARD_NOT_SUPPORT;
        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
        egsReport(EGS_REPORT_RELAY_OPEN, (addr_t)&openInfo);
        egsRelayOpenProcess(&openInfo);
        egsStatusUpdate(EGS_STATUS_NORMAL);
        return OK;
    }
    
    if (gEgsContext.cardTimerId > 0)
    {
        uTimerDel(gEgsContext.cardTimerId);
        gEgsContext.cardTimerId = 0;
    }

    uEventRaise(IM_SECURITY_RECEIVE_CARD_TRIGGER, NULL, 0);

    memset(&info, 0, sizeof(egsSummaryInfo_t));
    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
    memset(&reportInfo, 0, sizeof(egsCardReport_t));
    openInfo.cardType = recvInfo->type;
    if (egsStatus == EGS_STATUS_CHECK_CARD && NULL != gEgsContext.multiInfo)
    {
        dbRes = egsSummaryInfoGetById(gEgsContext.multiInfo->id, &info);
        if (info.cardId != NULL && strlen(info.cardId) != 0)
        {
            dbRes = IM_TABLE_SAME_PERSON_CHECK;
        }
        else 
        {
            memset(&info, 0, sizeof(egsSummaryInfo_t));
            dbRes = egsCardInfoGetByCardId(recvInfo->cardId, &info, -1);
        }
    }
    else
    {
        dbRes = egsCardInfoGetByCardId(recvInfo->cardId, &info, -1);
    }

    if (egsStatus == EGS_STATUS_CARD_DEL)
    {
        if(EGS_CARD_DEL == info.cardType)
        {
            egsStatusUpdate(EGS_STATUS_NORMAL);
            imRingTonePlayWithReason(IM_TONE_CARD_ISSUE,EGS_TONE_ENTER_EXIT_CARD, NULL, 1, CFM_RING_REASON_MAX);
            return OK;
        }

        if (dbRes != IM_TABLE_SUCCESS)
        {
            logInfo(egsMainLogName, "%s card del fail.", __FUNCTION__);
            reportInfo.result = EGS_CTRL_FAILED;
        }
        else if (info.cardType != EGS_CARD_NORMAL)
        {
            logInfo(egsMainLogName, "%s admin card del fail.", __FUNCTION__);
            reportInfo.result = EGS_CTRL_FAILED;
        }
        else
        {
            logInfo(egsMainLogName, "%s card del success.", __FUNCTION__);
            egsSummaryInfoDelById(info.id);
            reportInfo.result = EGS_CTRL_SUCCESS;
        }

        egsCardTonePlay(0, reportInfo.result);
        
        reportInfo.type = recvInfo->type;
        uStrSafeCopy(reportInfo.cardNumber, EGS_CARD_NUMBER_MAX_LEN, recvInfo->cardId);
        egsReport(EGS_REPORT_CARD_DEL, (addr_t)&reportInfo);

        gEgsContext.cardTimerId = uTimerAddSec((void*)egsTimeOutInform, EGS_TIMER_CRAD, EGS_CARD_TIMEOUT);
    }
    else if (egsStatus == EGS_STATUS_CARD_ADD)
    {
        if (EGS_CARD_ADD == info.cardType)
        {
            egsStatusUpdate(EGS_STATUS_NORMAL);
            imRingTonePlayWithReason(IM_TONE_CARD_ISSUE,EGS_TONE_ENTER_EXIT_CARD, NULL, 1, CFM_RING_REASON_MAX);
            return OK;
        }
        if (IM_TABLE_SUCCESS == dbRes)
        {
            logInfo(egsMainLogName, "%s card add exist.", __FUNCTION__);
            reportInfo.result = EGS_CTRL_FAILED;
        }
        else
        {
            logInfo(egsMainLogName, "%s card add success.", __FUNCTION__);
            memset(&info, 0, sizeof(egsSummaryInfo_t));
            info.cardType = EGS_CARD_NORMAL;
            info.status = EGS_TABLE_ENABLE;
            time(&info.issuingTime);
            uStrSafeCopy(info.cardId, EGS_CARD_NUMBER_MAX_LEN, recvInfo->cardId);
            egsSummaryInfoAdd(&info);
            reportInfo.result = EGS_CTRL_SUCCESS;
        }
        egsCardTonePlay(1, reportInfo.result);
        
        reportInfo.type = recvInfo->type;
        uStrSafeCopy(reportInfo.cardNumber, EGS_CARD_NUMBER_MAX_LEN, recvInfo->cardId);
        egsReport(EGS_REPORT_CARD_ADD, (addr_t)&reportInfo);
        gEgsContext.cardTimerId = uTimerAddSec((void*)egsTimeOutInform, EGS_TIMER_CRAD, EGS_CARD_TIMEOUT);
    }
    else if (egsStatus == EGS_STATUS_CARD_INPUT)
    {
        logInfo(egsMainLogName, "%s card number input success.", __FUNCTION__);
        
        reportInfo.type = recvInfo->type;
        uStrSafeCopy(reportInfo.cardNumber, EGS_CARD_NUMBER_MAX_LEN, recvInfo->cardId);
        egsReport(EGS_REPORT_CARD_NUMBER_INPUT, (addr_t)&reportInfo);
    }
    else
    {
        if (gEgsContext.status != EGS_STATUS_CHECK_CARD && egsStatusIsMultiCheck(gEgsContext.status))
        {
            return OK;
        }

        if (IM_TABLE_SUCCESS == dbRes)
        {
            if (info.cardType == EGS_CARD_ADD)
            {
                logInfo(egsMainLogName, "%s enter add card.", __FUNCTION__);
                egsStatusUpdate(EGS_STATUS_CARD_ADD);

                imRingTonePlayWithReason(IM_TONE_CARD_ISSUE,EGS_TONE_ENTER_EXIT_CARD, NULL, 1, CFM_RING_REASON_MAX);
                gEgsContext.cardTimerId = uTimerAddSec((void*)egsTimeOutInform, EGS_TIMER_CRAD, EGS_CARD_TIMEOUT);
                return OK;
            }
            else if (info.cardType == EGS_CARD_DEL)
            {
                logInfo(egsMainLogName, "%s enter del card.", __FUNCTION__);
                egsStatusUpdate(EGS_STATUS_CARD_DEL);

                imRingTonePlayWithReason(IM_TONE_CARD_ISSUE,EGS_TONE_ENTER_EXIT_CARD, NULL, 1, CFM_RING_REASON_MAX);
                gEgsContext.cardTimerId = uTimerAddSec((void*)egsTimeOutInform, EGS_TIMER_CRAD, EGS_CARD_TIMEOUT);
                return OK;
            }
            else
            {
                if(egsConfigCardReaderEnableGet(info.relay))
                {
                    if (info.status == EGS_TABLE_PERIOD)
                    {           
                        if (TRUE == egsTimeProfileCheck(info.profile))
                        {
                            openResult = RELAY_OPEN_SUCCESS;
                            if (info.times > 0)
                            {
                                info.times--;
                                if (info.times == 0)
                                {
                                info.status = EGS_TABLE_DISABLE;
                                }
                            }
                            egsSummaryInfoSetById(&info, info.id);
                        }
                        else
                        {
                            openInfo.reason = RELAY_REASON_TIME_FAIL;
                        }  
                    }
                    else if (info.status == EGS_TABLE_ENABLE)
                    {
                        openResult = RELAY_OPEN_SUCCESS;
                        if (info.times > 0)
                        {
                            info.times--;
                            if (info.times == 0)
                            {
                                info.status = EGS_TABLE_DISABLE;
                            }
                            egsSummaryInfoSetById(&info, info.id);
                        }
                    }
                    else
                    {
                        openInfo.reason = RELAY_REASON_DISABLE;
                    }
                }
                else
                {
                    openInfo.reason = RELAY_REASON_CARD_NOT_SUPPORT;
                }
                openInfo.relayIndex = info.relay;
                uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
                uStrSafeCopy(openInfo.refID, IM_EXTRA_DATA_LEN, info.refId);
            }
       }
       else if (IM_TABLE_SAME_PERSON_CHECK == dbRes)
       {
            openInfo.relayIndex = info.relay;
            if (!egsConfigCardReaderEnableGet(info.relay))
            {
                openInfo.result = RELAY_OPEN_FAILED;
                openInfo.reason = RELAY_REASON_CARD_NOT_SUPPORT;
            }
            else if (strcmp(recvInfo->cardId, info.cardId) != 0)
            {
                openInfo.result = RELAY_OPEN_FAILED;
                openInfo.reason = RELAY_REASON_CARD_ERROR;
            }
            else 
            {
                openResult= RELAY_OPEN_SUCCESS;
                uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
            }
       }
       else
       {
           openInfo.reason = RELAY_REASON_CARD_ERROR;
       }
        openInfo.result = openResult;
        openInfo.type = RELAY_OPEN_TYPE_CARD;

        if(RELAY_ALL == openInfo.relayIndex)
        {
            openInfo.relayIndex = egsConfigEnableRelayGetByString(EGS_CARD_STR);
        }

        if (openInfo.result == RELAY_OPEN_SUCCESS)
        {
            multiIndex = egsConfigRuleIndexGetByItem(EGS_CARD_STR);
        }
        else
        {
            //do nothing
        }

        if (multiIndex != -1)
        {
            if (!gEgsContext.multiInfo)
            {
                gEgsContext.multiInfo = uMalloc(sizeof(egsMultiInfo_t));
                if(gEgsContext.multiInfo)
                {
                    gEgsContext.multiInfo->id = -1;
                    gEgsContext.multiInfo->relay = RELAY_INVALID;
                }
            }
            if (gEgsContext.multiInfo)
            {
                egsStatusUpdate(EGS_STATUS_CHECK_CARD);
                egsMultiCheckPassItemCopy(EGS_CARD_STR);
                egsRelayExtraItemCopy(recvInfo->cardId, gEgsContext.openExtra, EGS_CARD_HEADER, IM_EXTRA_DATA_LEN);
                uStrSafeCopy(gEgsContext.multiInfo->cardIdName,NAME_LEN_MAX,openInfo.userName);
                uStrSafeCopy(gEgsContext.multiInfo->card,NAME_LEN_MAX,info.cardId);
                gEgsContext.multiInfo->id = info.id;
                gEgsContext.multiInfo->multiPass[EGS_MULTI_CARD] = TRUE;
                gEgsContext.multiInfo->multiRuleIndex = multiIndex;
                openInfo.reason = RELAY_REASON_NONE;

                if (egsMultiCheckProcess(&openInfo))
                {
                    logDebug(egsMainLogName, "%s enter multiple check \n", __FUNCTION__); 
                    return OK;
                }
                else
                {
                    if(0 != gEgsContext.multiInfo->faceDBId)
                    {
                        memset(&faceInfo, 0, sizeof(egsSummaryInfo_t));
                        egsSummaryInfoGetById(gEgsContext.multiInfo->faceDBId, &faceInfo);
                        openInfo.type = RELAY_OPEN_TYPE_FACE_AND_CARD;
                        uStrSafeCopy(openInfo.currentPic,FILE_PATH_LEN_MAX,gEgsContext.multiInfo->facePath);
                        uStrSafeCopy(openInfo.recordPic,FILE_PATH_LEN_MAX,gEgsContext.multiInfo->scenePath);
                        uStrSafeCopy(openInfo.userName,NAME_LEN_MAX,gEgsContext.multiInfo->userName);
                        openInfo.faceSimilarity = gEgsContext.multiInfo->faceSimilarity;
                        openInfo.faceRect = gEgsContext.multiInfo->faceRect;
                        uStrSafeCopy(openInfo.refID, IM_EXTRA_DATA_LEN, faceInfo.refId);

                        uStrSafeCopy(openInfo.facePic, FILE_PATH_LEN_MAX, faceInfo.picturePath);
                    }
                    else if(0 != strlen(gEgsContext.multiInfo->pwd))
                    {
                        openInfo.type = RELAY_OPEN_TYPE_CARD_AND_PWD;
                    }
                    uStrSafeCopy(openInfo.extra,IM_EXTRA_DATA_LEN,gEgsContext.openExtra);
                }
                
            }
            else
            {
                logError(egsMainLogName, "%s multiInfo null \n", __FUNCTION__); 
            }
        }

        if(!egsStatusIsMultiCheck(gEgsContext.status))
        {
            egsRelayExtraItemCopy(recvInfo->cardId, openInfo.extra, EGS_CARD_HEADER, IM_EXTRA_DATA_LEN);
        }
        uStrSafeCopy(openInfo.floorAccess, EGS_FLOOR_ACCESS_MAX_LEN, info.floorAccess);
        uStrSafeCopy(openInfo.ownerId, EGS_NUMBER_MAX_LEN, info.ownerId);
        egsRelayOpenProcess(&openInfo);
   }
    
   if (EGS_STATUS_CARD_DEL != egsStatus && EGS_STATUS_CARD_ADD != egsStatus)
   {
        egsStatusUpdate(EGS_STATUS_NORMAL);
   }
   return OK;
}

STATIC status_t egsBluetoothInfoReceivedProcess(egsCardRecvInfo_t *recvInfo)
{
    imTableExecResult_e dbRes = 0;
    egsSummaryInfo_t info;
    int32_t doorIndex = 0;
    egsRelayOpenInfo_t openInfo;
    relayOpenResult_e openResult = RELAY_OPEN_FAILED;
    egsStatus_e egsStatus = egsStatusGet();
    int32_t multiIndex = -1;
    char fullPath[FILE_PATH_LEN_MAX];
    char fileName[FILE_NAME_LEN_MAX];

    if (NULL == recvInfo)
    {
        logDebug(egsMainLogName, "%s recvInfo error.", __FUNCTION__);
        if (gEgsBluetoothOpenDoorFunc)
        {
            gEgsBluetoothOpenDoorFunc(FALSE);
        }
        return ERROR;
    }

    memset(fullPath, 0, sizeof(fullPath));
    memset(fileName, 0, sizeof(fileName));
    logDebug(egsMainLogName, "%s type=%d,bluetoothUsrId=%s,egsStatus=%s.", __FUNCTION__, recvInfo->type, recvInfo->bluetoothUsrId, egsStatusToString(egsStatus));
    
    if (!egsConfigBluetoothEnableGet(RELAY_ALL))
    {
        memset(&info, 0, sizeof(egsSummaryInfo_t));
        memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
        logInfo(egsMainLogName, "%s bluetooth disable.", __FUNCTION__);
        if (gEgsBluetoothOpenDoorFunc)
        {
            gEgsBluetoothOpenDoorFunc(FALSE);
        }
        egsReportInfo_t reportInfo = {0};
        reportInfo.type = EGS_REPORT_RELAY_OPEN;
        reportInfo.u.openInfo.result = RELAY_OPEN_FAILED;
        reportInfo.u.openInfo.type =RELAY_OPEN_TYPE_BLUETOOTH;
        reportInfo.u.openInfo.reason = RELAY_REASON_BLUETOOTH_NOT_SUPPORT;
        uEventRaise(EGS_EVENT_REPORT, (int32_t *)&reportInfo, sizeof(egsReportInfo_t));

        egsBluetoothInfoGetById(recvInfo->bluetoothUsrId, &info, -1);
        openInfo.relayIndex = info.relay;
        openInfo.type = RELAY_OPEN_TYPE_BLUETOOTH;
        openInfo.result = RELAY_OPEN_FAILED;
        openInfo.reason = RELAY_REASON_BLUETOOTH_NOT_SUPPORT;
        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
        egsReport(EGS_REPORT_RELAY_OPEN, (addr_t)&openInfo);
        egsRelayOpenProcess(&openInfo);
        egsStatusUpdate(EGS_STATUS_NORMAL);
        return OK;
    }
    if (egsStatusIsMultiCheck(gEgsContext.status))
    {
        if (gEgsBluetoothOpenDoorFunc)
        {
            gEgsBluetoothOpenDoorFunc(FALSE);
        }
        return OK;
    }
    // if (gEgsContext.bluetoothTimerId > 0) /*后面可能会用到，用作异常连接的处理*/
    // {
    //     uTimerDel(gEgsContext.bluetoothTimerId);
    //     gEgsContext.bluetoothTimerId = 0;
    // }

    memset(&info, 0, sizeof(egsSummaryInfo_t));
    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));

    dbRes = egsBluetoothInfoGetById(recvInfo->bluetoothUsrId, &info, -1);
    if (IM_TABLE_SUCCESS == dbRes)
    {
        if (egsConfigBluetoothEnableGet(info.relay))
        {
            if (info.status == EGS_TABLE_PERIOD)
            {
                if (TRUE == egsTimeProfileCheck(info.profile))
                {
                    openResult = RELAY_OPEN_SUCCESS;
                    if (info.times > 0)
                    {
                        info.times--;
                        if (info.times == 0)
                        {
                            info.status = EGS_TABLE_DISABLE;
                        }
                        egsSummaryInfoSetById(&info, info.id);
                    }
                }
                else
                {
                    openInfo.reason = RELAY_REASON_TIME_FAIL;
                }
            }
            else if (info.status == EGS_TABLE_ENABLE)
            {
                openResult = RELAY_OPEN_SUCCESS;
                if (info.times > 0)
                {
                    info.times--;
                    if (info.times == 0)
                    {
                        info.status = EGS_TABLE_DISABLE;
                    }
                    egsSummaryInfoSetById(&info, info.id);
                }
            }
            else
            {
                openInfo.reason = RELAY_REASON_DISABLE;
            }
        }
        else
        {
            openInfo.reason = RELAY_REASON_BLUETOOTH_NOT_SUPPORT;
        }
        openInfo.relayIndex = info.relay;
        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
        uStrSafeCopy(openInfo.refID, IM_EXTRA_DATA_LEN, info.refId);
    }
    else
    {
        openInfo.reason = RELAY_REASON_BLUETOOTH_ID_ERROR;
    }
    openInfo.result = openResult;
    openInfo.type = RELAY_OPEN_TYPE_BLUETOOTH;

    if (RELAY_ALL == openInfo.relayIndex)
    {
        openInfo.relayIndex = egsConfigEnableRelayGetByString(EGS_BLUETOOTH_STR);
    }

    if (openInfo.result == RELAY_OPEN_SUCCESS)
    {
        multiIndex = egsConfigRuleIndexGetByItem(EGS_BLUETOOTH_STR);
        if (gEgsBluetoothOpenDoorFunc)
        {
            gEgsBluetoothOpenDoorFunc(TRUE);
        }
    }
    else
    {
        if (gEgsBluetoothOpenDoorFunc)
        {
            gEgsBluetoothOpenDoorFunc(FALSE);
        }
    }
    egsRelayOpenProcess(&openInfo);
   
    egsStatusUpdate(EGS_STATUS_NORMAL);
    
    return OK;
}
STATIC status_t egsFaceReceivedProcess(egsFaceRecvInfo_t *recvInfo)
{
    imTableExecResult_e dbRes = 0;
    egsSummaryInfo_t info;
    egsRelayOpenInfo_t openInfo;
    bool_t inTable = FALSE;
    int32_t multiIndex = -1;

    if (NULL == recvInfo)
    {
        logError(egsMainLogName, "recvInfo is NULL \n");
        return OK;
    }

    if (!egsConfigFaceEnableGet(RELAY_ALL))
    {
        memset(&info, 0, sizeof(egsSummaryInfo_t));
        memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
        logInfo(egsMainLogName, "%s face disable.", __FUNCTION__);

        egsReportInfo_t reportInfo;
        reportInfo.type = EGS_REPORT_RELAY_OPEN;
        reportInfo.u.openInfo.faceRect = recvInfo->faceRect;
        reportInfo.u.openInfo.type = RELAY_OPEN_TYPE_FACE;
        reportInfo.u.openInfo.result = RELAY_OPEN_FAILED;
        reportInfo.u.openInfo.reason = RELAY_REASON_FACE_NOT_SUPPORT;
        uEventRaise(EGS_EVENT_REPORT, (int32_t *)&reportInfo, sizeof(egsReportInfo_t));

        egsFaceImageFree(&recvInfo->image, &recvInfo->featurePoints);

        egsFaceInfoGetByFaceId(recvInfo->faceId, &info, -1);
        openInfo.relayIndex = info.relay;
        openInfo.type = RELAY_OPEN_TYPE_FACE;
        openInfo.result = RELAY_OPEN_FAILED;
        openInfo.reason = RELAY_REASON_FACE_NOT_SUPPORT;
        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
        egsReport(EGS_REPORT_RELAY_OPEN, (addr_t)&openInfo);
        egsRelayOpenProcess(&openInfo);
        egsStatusUpdate(EGS_STATUS_NORMAL);
        return OK;
    }
    logDebug(egsMainLogName, "%s faceId=%llu temperature=%d masks=%d", 
        __FUNCTION__, recvInfo->faceId, recvInfo->temperature, recvInfo->masks);

    memset(&info, 0, sizeof(egsSummaryInfo_t));
    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
    
    openInfo.type = RELAY_OPEN_TYPE_FACE;
    openInfo.result = RELAY_OPEN_FAILED;
    if (recvInfo->faceId != EGS_INVALID_FACE_ID && egsConfigFaceEnableGet(RELAY_ALL))
    {
        if (gEgsContext.status == EGS_STATUS_CHECK_FACE && NULL != gEgsContext.multiInfo)
        {
            dbRes = egsSummaryInfoGetById(gEgsContext.multiInfo->id, &info);
            if (info.faceId != EGS_INVALID_FACE_ID)
            {
                dbRes = IM_TABLE_SAME_PERSON_CHECK;
            }
            else 
            {
                memset(&info, 0, sizeof(egsSummaryInfo_t));
                dbRes = egsFaceInfoGetByFaceId(recvInfo->faceId, &info, -1);
            }
        }
        else
        {
            dbRes = egsFaceInfoGetByFaceId(recvInfo->faceId, &info, -1);
        }
        
        if (dbRes == IM_TABLE_SUCCESS)
        {
            inTable = TRUE;
            if (egsConfigFaceEnableGet(info.relay))
            {
                if (info.status == EGS_TABLE_PERIOD)
                {
                    if (TRUE == egsTimeProfileCheck(info.profile))
                    {
                        openInfo.result = RELAY_OPEN_SUCCESS;
                        if (info.times > 0)
                        {
                            info.times--;
                            if (info.times == 0)
                            {
                                info.status = EGS_TABLE_DISABLE;
                            }
                            egsSummaryInfoSetById(&info, info.id);
                        }
                    }
                    else
                    {
                        openInfo.reason = RELAY_REASON_TIME_FAIL;
                    }
                }
                else if (info.status == EGS_TABLE_ENABLE)
                {
                    openInfo.result = RELAY_OPEN_SUCCESS;
                    if (info.times > 0)
                    {
                        info.times--;
                        if (info.times == 0)
                        {
                            info.status = EGS_TABLE_DISABLE;
                        }
                        egsSummaryInfoSetById(&info, info.id);
                    }
                }
                else
                {
                    openInfo.reason = RELAY_REASON_DISABLE;
                }
            }
            else
            {
                openInfo.reason = RELAY_REASON_FACE_NOT_SUPPORT;
            }
            openInfo.relayIndex = info.relay;
            uStrSafeCopy(openInfo.refID, FILE_PATH_LEN_MAX, info.refId);
            uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
            uStrSafeCopy(openInfo.facePic, FILE_PATH_LEN_MAX, info.picturePath);
            openInfo.faceSimilarity = recvInfo->faceSimilarity;
            openInfo.faceRect = recvInfo->faceRect;
        }
        else if (IM_TABLE_SAME_PERSON_CHECK == dbRes)
        {
            openInfo.relayIndex = info.relay;
            if (!egsConfigFaceEnableGet(info.relay))
            {
                openInfo.result = RELAY_OPEN_FAILED;
                openInfo.reason = RELAY_REASON_FACE_NOT_SUPPORT;
            }
            else if (recvInfo->faceId != info.faceId)
            {
                openInfo.result = RELAY_OPEN_FAILED;
                openInfo.reason = RELAY_REASON_FACE_ERROR;
            }
            else 
            {
                openInfo.result = RELAY_OPEN_SUCCESS;
                uStrSafeCopy(openInfo.refID, FILE_PATH_LEN_MAX, info.refId);
                uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
                uStrSafeCopy(openInfo.facePic, FILE_PATH_LEN_MAX, info.picturePath);
                openInfo.faceSimilarity = recvInfo->faceSimilarity;
                openInfo.faceRect = recvInfo->faceRect;
            }
        }
        else
        {
            openInfo.reason = RELAY_REASON_FACE_ERROR;
            logError(egsMainLogName, "%s  egsFaceInfoGetByFaceId fail\n", __FUNCTION__); 
        }
    }
    if (openInfo.result == RELAY_OPEN_SUCCESS)
    {
        multiIndex = egsConfigRuleIndexGetByItem(EGS_FACE_STR);
    }
    else if (!inTable)
    {
        multiIndex = egsConfigRuleIndexGetByItem(EGS_FACE_N_STR);
    }

    if(RELAY_ALL == openInfo.relayIndex)
    {
        openInfo.relayIndex = egsConfigEnableRelayGetByString(EGS_FACE_STR);
    }

    if (multiIndex != -1)
    {
        if (!gEgsContext.multiInfo)
        {
            gEgsContext.multiInfo = uMalloc(sizeof(egsMultiInfo_t));
            if(gEgsContext.multiInfo)
            {
                gEgsContext.multiInfo->relay = RELAY_INVALID;
                gEgsContext.multiInfo->id = -1;
            }
        }
        
        if (gEgsContext.multiInfo)
        {
            egsStatusUpdate(EGS_STATUS_CHECK_FACE);
            uStrSafeCopy(gEgsContext.multiInfo->userName, FILE_PATH_LEN_MAX, info.name);
            egsMultiCheckPassItemCopy(EGS_FACE_STR);
            egsRelayExtraItemCopy(info.name, gEgsContext.openExtra, EGS_FACE_HEADER, IM_EXTRA_DATA_LEN);
            gEgsContext.multiInfo->id = info.id;
            gEgsContext.multiInfo->faceDBId = info.id;
            gEgsContext.multiInfo->temperature = recvInfo->temperature;
            gEgsContext.multiInfo->masks = recvInfo->masks;
            gEgsContext.multiInfo->multiRuleIndex = multiIndex;
            gEgsContext.multiInfo->multiPass[EGS_MULTI_FACE] = 1;
            gEgsContext.multiInfo->faceSimilarity = recvInfo->faceSimilarity;
            gEgsContext.multiInfo->faceRect = recvInfo->faceRect;
            openInfo.reason = RELAY_REASON_NONE;

            if (egsMultiCheckProcess(&openInfo))
            {
                logDebug(egsMainLogName, "%s enter multiple check \n", __FUNCTION__); 
                egsFaceImageFree(&recvInfo->image, &recvInfo->featurePoints);
                return OK;
            }
            else
            {
                if (0 != strlen(gEgsContext.multiInfo->card))
                {
                    openInfo.type = RELAY_OPEN_TYPE_FACE_AND_CARD;
                }
                else if (0 != strlen(gEgsContext.multiInfo->pwd))
                {
                    openInfo.type = RELAY_OPEN_TYPE_FACE_AND_PWD;
                }
                uStrSafeCopy(openInfo.extra,IM_EXTRA_DATA_LEN,gEgsContext.openExtra);
            }
        }
        else    
        {
            logError(egsMainLogName, "%s multiInfo null \n", __FUNCTION__); 
        }
    }

    openInfo.faceSimilarity = recvInfo->faceSimilarity;
    openInfo.faceRect = recvInfo->faceRect;
    uStrSafeCopy(openInfo.floorAccess, EGS_FLOOR_ACCESS_MAX_LEN, info.floorAccess);

    openInfo.image = recvInfo->image;
    openInfo.featurePoints = recvInfo->featurePoints;

    uStrSafeCopy(openInfo.ownerId, EGS_NUMBER_MAX_LEN, info.ownerId);
    egsRelayOpenProcess(&openInfo);

    egsStatusUpdate(EGS_STATUS_NORMAL);
    return OK;
}

STATIC status_t egsIdentifyReceivedProcess(egsIdentityRecvInfo_t *recvInfo)
{
    imTableExecResult_e dbRes = 0;
    egsRelayOpenInfo_t openInfo;
    egsSummaryInfo_t faceInfo;
    egsSummaryInfo_t cardInfo;
    int32_t ret = OK;
    char itemValue[DOMAIN_LEN_MAX];
    char idCardPicturePath[DOMAIN_LEN_MAX] = {'\0'};

    if (recvInfo == NULL)
    {
        egsRemoveIdCardInfoFile();
        logDebug(egsMainLogName, "%s recvInfo error !", __FUNCTION__);
        return ERROR;
    }

    if (!egsConfigIDCardEnableGet(RELAY_ALL) && !egsConfigHealthCodeEnableGet(RELAY_ALL))
    {
        memset(&cardInfo, 0, sizeof(egsSummaryInfo_t));
        memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
        logInfo(egsMainLogName, "%s face disable.", __FUNCTION__);
        remove(recvInfo->info->PicPath);
        egsRemoveIdCardInfoFile();

        egsCardInfoGetByCardId(recvInfo->info->IDCardNumber, &cardInfo, -1);
        openInfo.relayIndex = cardInfo.relay;
        openInfo.type = RELAY_OPEN_TYPE_FACE;
        openInfo.result = RELAY_OPEN_FAILED;
        openInfo.reason = RELAY_REASON_IDENTIFY_NOT_SUPPORT;
        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, cardInfo.name);
        egsReport(EGS_REPORT_RELAY_OPEN, (addr_t)&openInfo);
        egsRelayOpenProcess(&openInfo);
        egsStatusUpdate(EGS_STATUS_NORMAL);
        return OK;
    }
    
    logDebug(egsMainLogName, "%s \n", __FUNCTION__);

    if (gEgsContext.status != EGS_STATUS_CHECK_IDENTITY &&
        gEgsContext.status != EGS_STATUS_CHECK_HEALTHCODE)
    {
        if (-1 == egsConfigRuleIndexGetByItem(EGS_HEALTH_CODE_STR) &&
            -1 == egsConfigRuleIndexGetByItem(EGS_HEALTH_CODE_N_STR))
        {
            logInfo(egsMainLogName, "%s do nothing.", __FUNCTION__);
            remove(recvInfo->info->PicPath);
            egsRemoveIdCardInfoFile();
            return OK;
        }
        else
        {
            if (gEgsContext.healtnCodeCheckStatus == FALSE)
            {
                logInfo(egsMainLogName, "%s do nothing.", __FUNCTION__);
                remove(recvInfo->info->PicPath);
                return OK;
            }
            gEgsContext.status = EGS_STATUS_CHECK_HEALTHCODE;
        }
    }

    if (gEgsContext.multiInfo == NULL)
    {
        gEgsContext.multiInfo = uMalloc(sizeof(egsMultiInfo_t));

        if (!gEgsContext.multiInfo)
        {
            logError(egsMainLogName, "%s multiInfo null.", __FUNCTION__);        
            egsStatusUpdate(EGS_STATUS_NORMAL);
            remove(recvInfo->info->PicPath);
            egsRemoveIdCardInfoFile();
            return ERROR;
        }
    }

    if (gEgsContext.multiInfo->multiTimerId > 0)
    {
        uTimerDel(gEgsContext.multiInfo->multiTimerId);
        gEgsContext.multiInfo->multiTimerId = 0;
    }

    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
    openInfo.type = RELAY_OPEN_TYPE_FACE;
    if (gEgsContext.multiInfo->faceDBId > 0)
    {
        memset(&faceInfo, 0, sizeof(egsSummaryInfo_t));
        egsSummaryInfoGetById(gEgsContext.multiInfo->faceDBId, &faceInfo);
        openInfo.relayIndex = faceInfo.relay;
        uStrSafeCopy(openInfo.recordPic, FILE_PATH_LEN_MAX, faceInfo.picturePath);
    }

    uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, recvInfo->info->Name);

    egsRelayExtraItemCopy(recvInfo->info->IDCardNumber, openInfo.extra, EGS_IDCARD_HEADER, IM_EXTRA_DATA_LEN);

    uStrSafeCopy(openInfo.currentPic, FILE_PATH_LEN_MAX, gEgsContext.multiInfo->facePath);

    if (egsConfigRuleItemExist(gEgsContext.multiInfo->multiRuleIndex, EGS_ID_CARD_STR) ||
        egsConfigRuleItemExist(gEgsContext.multiInfo->multiRuleIndex, EGS_ID_CARD_I_STR))
    {
        ret = egsFaceDoubleCheck(gEgsContext.multiInfo->facePath, recvInfo->info->PicPath, &(gEgsContext.faceFeatureResult));
        if (ret == ERROR)
        {
            openInfo.result = RELAY_OPEN_FAILED;
            openInfo.reason = RELAY_REASON_IDENTIFY_ERROR;
            logInfo(egsMainLogName, "%s double check failed.", __FUNCTION__); 
        }
    }
    egsFaceFeatureDestroy(&(gEgsContext.faceFeatureResult));
    
    if (openInfo.result==RELAY_OPEN_SUCCESS && egsConfigRuleItemExist(gEgsContext.multiInfo->multiRuleIndex, EGS_ID_CARD_I_STR))
    {
        memset(&cardInfo, 0, sizeof(egsSummaryInfo_t));
        dbRes = egsCardInfoGetByCardId(recvInfo->info->IDCardNumber, &cardInfo, -1);
        if (dbRes != IM_TABLE_SUCCESS)
        {
            openInfo.result = RELAY_OPEN_FAILED;
            openInfo.reason = RELAY_REASON_IDENTIFY_ERROR;
            logInfo(egsMainLogName, "%s cardInfo get failed.", __FUNCTION__); 
        }
        else
        {
            if (egsConfigIDCardEnableGet(cardInfo.relay))
            {
                if (cardInfo.status == EGS_TABLE_PERIOD)
                {   
                    if (TRUE == egsTimeProfileCheck(cardInfo.profile))
                    {
                        openInfo.result = RELAY_OPEN_SUCCESS;
                        if (cardInfo.times > 0)
                        {
                            cardInfo.times--;
                            if (cardInfo.times == 0)
                            {
                                cardInfo.status = EGS_TABLE_DISABLE;
                            }
                        }
                        egsSummaryInfoSetById(&cardInfo, cardInfo.id);
                    }
                    else
                    {
                        openInfo.result = RELAY_OPEN_FAILED;
                        openInfo.reason = RELAY_REASON_TIME_FAIL;
                        logInfo(egsMainLogName, "%s timeProfile check failed.", __FUNCTION__); 
                    } 
                    
                }
                else if (cardInfo.status == EGS_TABLE_DISABLE)
                {
                    openInfo.result = RELAY_OPEN_FAILED;
                    openInfo.reason = RELAY_REASON_DISABLE;
                    logInfo(egsMainLogName, "%s card disable.", __FUNCTION__); 
                }
            }
            else
            {
                openInfo.reason = RELAY_REASON_IDENTIFY_NOT_SUPPORT;
            }
            openInfo.relayIndex = cardInfo.relay;
            uStrSafeCopy(openInfo.refID, IM_EXTRA_DATA_LEN, cardInfo.refId);
            uStrSafeCopy(openInfo.floorAccess, EGS_FLOOR_ACCESS_MAX_LEN, cardInfo.floorAccess);
        }
    }
    
    if (RELAY_ALL == openInfo.relayIndex)
    {
        openInfo.relayIndex = egsConfigEnableRelayGetByString(EGS_ID_CARD_STR);
    }

    egsMultiCheckPassItemCopy(EGS_ID_CARD_STR);
    if (OK == egsIdentityPictureSave(recvInfo->info))
    {
        snprintf(idCardPicturePath, sizeof(idCardPicturePath), "%s/%s.jpg", EGS_PICTURE_LOGS_SUCCESS_FACE_PATH, recvInfo->info->IDCardNumber);
        /*人像不在库时用身份证照片*/
        if (strlen(openInfo.recordPic) == 0)
        {
            uStrSafeCopy(openInfo.recordPic, sizeof(openInfo.recordPic), idCardPicturePath);
        }
    }
    uStrSafeCopy(gEgsContext.multiInfo->idCardPicPath, sizeof(gEgsContext.multiInfo->idCardPicPath), idCardPicturePath);

    if (openInfo.result == RELAY_OPEN_SUCCESS)
    {
        gEgsContext.multiInfo->multiPass[EGS_MULTI_ID_CARD] = 1;
        uStrSafeCopy(gEgsContext.multiInfo->IDCardNumber, SERIAL_NUMBER_LEN_MAX, recvInfo->info->IDCardNumber);
        uStrSafeCopy(gEgsContext.multiInfo->userName, EGS_BUFFER_LEN_32_BYTES, recvInfo->info->Name);
        if (egsMultiCheckProcess(&openInfo))
        {
            logDebug(egsMainLogName, "%s enter multiple check \n", __FUNCTION__); 
            return OK;
        }
    }
    
    uStrSafeCopy(openInfo.multiCheckItem, sizeof(openInfo.multiCheckItem), gEgsContext.multiInfo->multiPassItem);
    egsRelayOpenProcess(&openInfo);
    
    //egsIdentityInfoSave(recvInfo->info);
    egsStatusUpdate(EGS_STATUS_NORMAL);
}

STATIC status_t egsPwdReceivedProcess(egspwdRecvInfo_t *pwdInfo)
{
    imTableExecResult_e dbRes = IM_TABLE_ERROR;
    egsSummaryInfo_t info;
    relayOpenResult_e openResult = RELAY_OPEN_FAILED;
    egsRelayOpenInfo_t openInfo;
    int32_t multiIndex = -1;
    egsSummaryInfo_t faceInfo;
    
    if (NULL == pwdInfo)
    {
        logDebug(egsMainLogName, "%s empty info \n", __FUNCTION__);
        return ERROR;
    }

    if (WIEGAND_MODE_OUT==egsConfigWiegandModeGet() && WIEGAND_OUTPUT_DISABLE!=egsConfigWiegandPwdOutputGet())
    {
        egswiegandPwdOutput(pwdInfo->pwd);
        if (WIEGAND_OUTPUT_FREUND == egsConfigWiegandPwdOutputGet())
        {
            return OK;
        }
    }

    if (!egsConfigPwdEnableGet(RELAY_ALL))
    {
        memset(&info, 0, sizeof(egsSummaryInfo_t));
        memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
        egsReportInfo_t reportInfo = {0};
        reportInfo.type = EGS_REPORT_RELAY_OPEN;
        reportInfo.u.openInfo.result = RELAY_OPEN_FAILED;
        reportInfo.u.openInfo.type =RELAY_OPEN_TYPE_LOCALPWD;
        reportInfo.u.openInfo.reason = RELAY_REASON_PWD_NOT_SUPPORT;
        uEventRaise(EGS_EVENT_REPORT, (int32_t *)&reportInfo, sizeof(egsReportInfo_t));

        logInfo(egsMainLogName, "%s pwd disable.", __FUNCTION__);
        
        egsLocalPwdInfoGet(pwdInfo->pwd, &info, -1);
        openInfo.relayIndex = info.relay;
        openInfo.type = RELAY_OPEN_TYPE_LOCALPWD;
        openInfo.result = RELAY_OPEN_FAILED;
        openInfo.reason = RELAY_REASON_PWD_NOT_SUPPORT;
        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
        egsReport(EGS_REPORT_RELAY_OPEN, (addr_t)&openInfo);
        egsRelayOpenProcess(&openInfo);
        egsStatusUpdate(EGS_STATUS_NORMAL);
        return OK;
    }

    logDebug(egsMainLogName, "%s pwd=[%s] result is [ %d ]\n", __FUNCTION__, pwdInfo->pwd, pwdInfo->result);    
    if (duressAlarmConfigCheckPwd(pwdInfo->pwd))
    {
        memset(&openInfo, 0, sizeof(openInfo));
        openInfo.result = RELAY_OPEN_SUCCESS;
        openInfo.relayIndex = RELAY_ALL;
        openInfo.type = RELAY_OPEN_TYPE_LOCALPWD; 
        egsRelayOpenProcess(&openInfo);
        uEventRaise(IM_EVENT_DURESS_EVENT, NULL, 0);
        return OK;
    }

    if (gEgsContext.status != EGS_STATUS_CHECK_PWD && egsStatusIsMultiCheck(gEgsContext.status))
    {
        return OK;
    }

    memset(&info, 0, sizeof(egsSummaryInfo_t));
    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));

    if (!pwdInfo->result)
    {
        if (gEgsContext.status == EGS_STATUS_CHECK_PWD && NULL != gEgsContext.multiInfo)
        {
            dbRes = egsSummaryInfoGetById(gEgsContext.multiInfo->id, &info);
            if (info.pwd != NULL && strlen(info.pwd) != 0 && (info.pwdType == EGS_PWD_LOCAL 
                || info.pwdType == EGS_PWD_LOCAL_AND_REMOTE))
            {
                dbRes = IM_TABLE_SAME_PERSON_CHECK;
            }
            else 
            {
                memset(&info, 0, sizeof(egsSummaryInfo_t));
                dbRes = egsLocalPwdInfoGet(pwdInfo->pwd, &info, -1);
            }
        }
        else
        {
            dbRes = egsLocalPwdInfoGet(pwdInfo->pwd, &info, -1);
        }


        logDebug(egsMainLogName, "%s dbRes=%d \n", __FUNCTION__, dbRes);
        if (dbRes == IM_TABLE_SUCCESS)
        {
            openInfo.relayIndex = info.relay;
            if (egsConfigPwdEnableGet(info.relay))
            {
                if (info.status == EGS_TABLE_PERIOD)
                {
                    if (TRUE == egsTimeProfileCheck(info.profile))
                    {
                        openResult = RELAY_OPEN_SUCCESS;
                        if (info.times > 0)
                        {
                            info.times--;
                            if (info.times == 0)
                            {
                                info.status = EGS_TABLE_DISABLE;
                            }
                            egsSummaryInfoSetById(&info, info.id);
                        }
                    }
                    else
                    {
                        openInfo.reason = RELAY_REASON_TIME_FAIL;
                    }
                }
                else if (info.status == EGS_TABLE_ENABLE)
                {
                    openResult = RELAY_OPEN_SUCCESS;
                    if (info.times > 0)
                    {
                        info.times--;
                        if (info.times == 0)
                        {
                            info.status = EGS_TABLE_DISABLE;
                        }
                        egsSummaryInfoSetById(&info, info.id);
                    }
                }
                else
                {
                    openInfo.reason = RELAY_REASON_DISABLE;
                }
            }
            else
            {
                openInfo.reason = RELAY_REASON_PWD_NOT_SUPPORT;
            }
            openInfo.result = openResult;
            uStrSafeCopy(openInfo.floorAccess, EGS_FLOOR_ACCESS_MAX_LEN, info.floorAccess);
            uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
            uStrSafeCopy(openInfo.refID, IM_EXTRA_DATA_LEN, info.refId);
        }
        else if (IM_TABLE_SAME_PERSON_CHECK == dbRes)
        {
            openInfo.relayIndex = info.relay;
            if (!egsConfigPwdEnableGet(info.relay))
            {
                openInfo.reason = RELAY_REASON_PWD_NOT_SUPPORT;
                openInfo.result = RELAY_OPEN_FAILED;
            }
            else if (strcmp(pwdInfo->pwd, info.pwd) != 0)
            {
                openInfo.result = RELAY_OPEN_FAILED;
                openInfo.reason = RELAY_REASON_PWD_ERROR;
            }
            else 
            {
                openInfo.result = RELAY_OPEN_SUCCESS;
                uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
            }
        }
        else
        {
            openInfo.result = RELAY_OPEN_FAILED;
            openInfo.reason = RELAY_REASON_PWD_ERROR;
            openInfo.relayIndex = RELAY_1;
        }
    }
    else
    {
        openInfo.result = RELAY_OPEN_FAILED;
        openInfo.reason = RELAY_REASON_PWD_ERROR;
        openInfo.relayIndex = RELAY_1;
    }

    if(RELAY_ALL == openInfo.relayIndex)
    {
        openInfo.relayIndex = egsConfigEnableRelayGetByString(EGS_PWD_STR);
    }

    if (openInfo.result == RELAY_OPEN_SUCCESS)
    {
        multiIndex = egsConfigRuleIndexGetByItem(EGS_PWD_STR);
    }
    else
    {
        //do nothing
    }

    openInfo.type = RELAY_OPEN_TYPE_LOCALPWD;

    if (multiIndex != -1)
    {
        if (!gEgsContext.multiInfo)
        {
            gEgsContext.multiInfo = uMalloc(sizeof(egsMultiInfo_t));
            if(gEgsContext.multiInfo)
            {
                gEgsContext.multiInfo->relay = RELAY_INVALID;
                gEgsContext.multiInfo->id = -1;
            }
        }
        if (gEgsContext.multiInfo)
        {
            egsStatusUpdate(EGS_STATUS_CHECK_PWD);
            egsMultiCheckPassItemCopy(EGS_PWD_STR);
            uStrSafeCopy(gEgsContext.multiInfo->pwd,NAME_LEN_MAX,info.pwd);
            egsRelayExtraItemCopy(info.pwd, gEgsContext.openExtra, EGS_LOCALPWD_HEADER, IM_EXTRA_DATA_LEN);
            uStrSafeCopy(gEgsContext.multiInfo->pwdName,NAME_LEN_MAX,openInfo.userName);
            gEgsContext.multiInfo->id = info.id;
            gEgsContext.multiInfo->multiPass[EGS_MULTI_PWD] = TRUE;
            gEgsContext.multiInfo->multiRuleIndex = multiIndex;
            openInfo.reason = RELAY_REASON_NONE;
                
            if (egsMultiCheckProcess(&openInfo))
            {
                logDebug(egsMainLogName, "%s enter multiple check \n", __FUNCTION__); 
                return OK;
            }
            else
            {
                if(0 != gEgsContext.multiInfo->faceDBId)
                {
                    memset(&faceInfo, 0, sizeof(egsSummaryInfo_t));
                    egsSummaryInfoGetById(gEgsContext.multiInfo->faceDBId, &faceInfo);
                    openInfo.type = RELAY_OPEN_TYPE_FACE_AND_PWD;
                    uStrSafeCopy(openInfo.currentPic,FILE_PATH_LEN_MAX,gEgsContext.multiInfo->facePath);
                    uStrSafeCopy(openInfo.recordPic,FILE_PATH_LEN_MAX,gEgsContext.multiInfo->scenePath);
                    uStrSafeCopy(openInfo.userName,NAME_LEN_MAX,gEgsContext.multiInfo->userName);
                    openInfo.faceSimilarity = gEgsContext.multiInfo->faceSimilarity;
                    openInfo.faceRect = gEgsContext.multiInfo->faceRect;
                    uStrSafeCopy(openInfo.refID, IM_EXTRA_DATA_LEN, faceInfo.refId);

                    uStrSafeCopy(openInfo.facePic, FILE_PATH_LEN_MAX, faceInfo.picturePath);
                }
                else if (0 != strlen(gEgsContext.multiInfo->card))
                {
                    openInfo.type = RELAY_OPEN_TYPE_CARD_AND_PWD;
                    uStrSafeCopy(openInfo.userName,NAME_LEN_MAX,gEgsContext.multiInfo->cardIdName);
                }
                
                uStrSafeCopy(openInfo.extra,IM_EXTRA_DATA_LEN,gEgsContext.openExtra);
            }
            
        }
        else
        {
            logError(egsMainLogName, "%s multiInfo null \n", __FUNCTION__); 
        }
    }
    
    if(!egsStatusIsMultiCheck(gEgsContext.status))
    {
        egsRelayExtraItemCopy(info.pwd, openInfo.extra, EGS_LOCALPWD_HEADER, IM_EXTRA_DATA_LEN);
    }
    

    logDebug(egsMainLogName, "%s openResult %d \n", __FUNCTION__, openResult); 

    
    uStrSafeCopy(openInfo.ownerId, EGS_NUMBER_MAX_LEN, info.ownerId);
    egsRelayOpenProcess(&openInfo);

    egsStatusUpdate(EGS_STATUS_NORMAL);
    return OK;
}

static status_t egsStopRingIfNoForcedOpen()
{
    int32_t i = 0;
    for (i = RELAY_1; i < RELAY_ALL; i++)
    {
        if (gEgsDoorForcedOpenFlag[i])
        {
            return ERROR;                 // 还有门被强行打开了，不关音乐
        }
    }
    imRingToneStopWithReason(IM_TONE_DOOR_SENSON, CFM_RING_REASON_FORCE_ENTRY);
    return OK;
}


/**
 * @brief 处理输入口作为门磁
 *
 * @param inputIndex 从0开始的输入口索引
 * @param trigger 触发类型：1=触发（开门），0=复位（关门）
 * @return status_t
 */
STATIC status_t egsHandleDoorSensorTrigger(int32_t inputIndex, int32_t trigger)
{
    egsLockStatus_e lockStatus = EGS_LOCK_STAUS_INVALID; 
    egsLockStatus_e sensorStatus = EGS_LOCK_STAUS_INVALID;
    relayIndex_e relayIndex = 0;
    int32_t sensorDoorIndex = 0;
    imSensorRaiseInfo_t info = {0};

    sensorDoorIndex = inputConfigCheckInputActionWithDoorSensorkey(inputIndex);
    if (sensorDoorIndex <= 0)
    {
        return OK;
    }

    relayIndex = sensorDoorIndex - 1;

    if (1 == trigger)    // 触发开门
    {
        if (egsConfigEnableDoorSensorGet(relayIndex))
        {
            sensorStatus = egsDoorSensorStatus(relayIndex);
            lockStatus = egsRelayStatus(relayIndex);

            if (EGS_LOCK_STAUS_OPEN == sensorStatus && EGS_LOCK_STAUS_CLOSED == lockStatus) // 门磁触发（开门），但锁仍处于“关闭”状态 → 非法开门
            {
                memset(&info, 0, sizeof(imSensorRaiseInfo_t));
                info.trigger = 1;
                info.index = relayIndex + 1;
                info.eventType = IM_SENSOR_EVENT_FORCED_OPEN;
                uEventRaise(IM_SECURITY_DOOR_SENSOR_TRIGGER, (int32_t *)&info, sizeof(imSensorRaiseInfo_t));
                gEgsDoorForcedOpenFlag[relayIndex] = TRUE;
                logError(egsMainLogName, "%s: door get opened,but relay still close!\n", __FUNCTION__);
                egsDoorSensorTonePlay(info.eventType);
            }
            else
            {
                gEgsDoorForcedOpenFlag[relayIndex] = FALSE;
            }
        }
        else
        {
            gEgsDoorForcedOpenFlag[relayIndex] = FALSE;
        }
    }
    else if (0 == trigger) // 复位关门
    {
        gEgsDoorForcedOpenFlag[relayIndex] = FALSE;
        egsStopRingIfNoForcedOpen();
    }
    else
    {
        /* do nothing for invalid trigger value */
    }

    return OK;
}


int egsGzipDecompress(char *src, int srcLen, char *dst, int dstLen)
{
    z_stream strm;
    strm.zalloc=NULL;
    strm.zfree=NULL;
    strm.opaque=NULL;
    strm.avail_in = srcLen;
    strm.avail_out = dstLen;
    strm.next_in = (Bytef *)src;
    strm.next_out = (Bytef *)dst;

    int err=-1, ret=-1;
    err = inflateInit2(&strm, MAX_WBITS+16);
    if (err == Z_OK)
    {
        err = inflate(&strm, Z_FINISH);
        if (err == Z_STREAM_END)
        {
            ret = strm.total_out;
        }
        else
        {
            inflateEnd(&strm);
            return err;
        }
    }
    else
    {
        inflateEnd(&strm);
        return err;
    }

    inflateEnd(&strm);
    return err;
}

int egsStrlen(const char *in)
{
    int num = 0;

    if(in == NULL)
    {
        return 0;
    }

    while (!((*(in + num) == NULL) && (*(in + num + 1) == NULL) \
    && (*(in + num + 2) == NULL) && (*(in + num + 3) == NULL) \
    && (*(in + num + 4) == NULL)&& (*(in + num + 5) == NULL) \
    && (*(in + num + 6) == NULL)&& (*(in + num + 7) == NULL)))
    {
        num++;
    }

    return num;
}

int egsHexStringToByteArray(const char* in, unsigned int inLen, unsigned char* out)
{
    unsigned char nibble[2] = {0};
    unsigned int destlen = inLen / 2;
    unsigned int i, j;

    if (!in || !in[0] || inLen % 2 || !out)
    {
        return 0;
    }

    for (i = 0; i < destlen; i++)
    {
        nibble[0] = *in++;
        nibble[1] = *in++;
        for (j = 0; j < 2; j++)
        {
            if (nibble[j] >= 'A' && nibble[j] <= 'F')
            {
                nibble[j] = nibble[j] - 'A' + 10;
            }
            else if (nibble[j] >= 'a' && nibble[j] <= 'f')
            {
                nibble[j] = nibble[j] - 'a' + 10;
            }
            else if (nibble[j] >= '0' && nibble[j] <= '9')
            {
                nibble[j] = nibble[j] - '0';
            }
            else
            {
                return -1;
            }
        }
        out[i] = nibble[0] << 4;     // Set the high nibble
        out[i] |= nibble[1];         // Set the low nibble
    }
    return destlen;
}

char *egsBase64Decode(char *input, int length)
{
    BIO *b64 = NULL;
    BIO *bmem = NULL;
    char *buffer = NULL;
    buffer = (char *)malloc(length);
    if (buffer)
    {
        memset(buffer, 0, length);
        b64 = BIO_new(BIO_f_base64());
        BIO_set_flags(b64, BIO_FLAGS_BASE64_NO_NL);
        bmem = BIO_new_mem_buf(input, length);
        bmem = BIO_push(b64, bmem);
        BIO_read(bmem, buffer, length);
        BIO_free_all(bmem);
    }
    else
    {
        vSotDebug(egsMainLogName, "malloc error.");
    }

    return buffer;
}

int unpadPkcs5(unsigned char *pData, int *puiLen) 
{
    unsigned long Left;
    long ultLen = 0;//计算补位后的最终长度
    if(!pData || !puiLen)
    {
        return ERROR;
    }

    Left = pData[*puiLen - 1];
    ultLen = *puiLen - Left;
    if(ultLen <= 0 || Left <= 0 || *puiLen<= 0)
    {
        logError(egsMainLogName, "%s ultLen (%ld) Left (%ld) puiLen(%d)!", __FUNCTION__,ultLen,Left,*puiLen);
        return ERROR;
    }

    memset(pData + ultLen, 0, Left);
    *puiLen = ultLen;
    logDebug(egsMainLogName, "%s puiLen = %d\n", __FUNCTION__,*puiLen);
    return OK;
}

int egsAES128Decrypt(char *in, char *key, char *out)
{
    AES_KEY aes;
    int32_t len, en_len=0;

    if(!in || !key || !out)
    {
        return -1;
    }

    len = strlen(in);

    if(AES_set_decrypt_key((unsigned char*)key, 128, &aes) < 0)
    {
        return -1;
    }

    while(en_len<len)
    {
        AES_decrypt((unsigned char*)in, (unsigned char*)out, &aes);
        in+=AES_BLOCK_SIZE;
        out+=AES_BLOCK_SIZE;
        en_len+=AES_BLOCK_SIZE;
    }
    return 1;
}

char *egsQrcodeDecrypt(char *qrString)
{
    int len = -1;
    int ret = -1;
    char *strBase64Decrypt = NULL;
    char *compressed = NULL;
    char *unCompressed = NULL;
    char *strKey = "4CADB82095639211A1403639D91E9150";
    char *strAESDecrypt  = NULL;
    char hexKey[64] = {0};

    egsHexStringToByteArray(strKey, strlen(strKey), hexKey);

    compressed = (char *)uMalloc(strlen(qrString) + 1);
    if (!compressed)
    {
        vSotDebug(egsMainLogName, "malloc error for compressed.");
        return NULL;
    }
    memset(compressed, 0, strlen(qrString) + 1);


    sscanf(qrString,"%*[^/]//%[^ ]",compressed);

    if (strstr(qrString, "CIFI-Z://"))
    {
        unCompressed = (char *)uMalloc(strlen(qrString) * sizeof(char *) * 2);
        if (unCompressed)
        {
            memset(unCompressed, 0, strlen(qrString) * sizeof(char *) * 2);
            strBase64Decrypt = egsBase64Decode(compressed, strlen(compressed));
            if (strBase64Decrypt)
            {
                egsGzipDecompress(strBase64Decrypt, egsStrlen(strBase64Decrypt), unCompressed, strlen(qrString) * sizeof(char *));
                uFree(strBase64Decrypt);
                strBase64Decrypt = NULL;
            }
        }
        else
        {
            vSotDebug(egsMainLogName, "malloc error.");
        }
    }
    else if (strstr(qrString, "CIFI-A://"))
    {
        unCompressed = egsBase64Decode(compressed, strlen(compressed));
    }
    else
    {
        uFree(compressed);
        compressed = NULL;
        return NULL;
    }

    strAESDecrypt = (char *)uMalloc(strlen(compressed) * sizeof(char *));

    if (unCompressed && strAESDecrypt)
    {
        memset(strAESDecrypt,0,strlen(compressed) * sizeof(char *));
        if (egsAES128Decrypt(unCompressed, hexKey, strAESDecrypt) == 1)
        {
            len = strlen(strAESDecrypt);
            ret = unpadPkcs5(strAESDecrypt,&len);
            if(ret == OK)
            {
                uFree(unCompressed);
                unCompressed = NULL;
                uFree(compressed);
                compressed = NULL;
                return strAESDecrypt;
            }
        }
        uFree(strAESDecrypt);
        strAESDecrypt = NULL;
        uFree(unCompressed);
        unCompressed = NULL;
    }
    else
    {
        uFree(strAESDecrypt);
        strAESDecrypt = NULL;
        uFree(unCompressed);
        unCompressed = NULL;
        vSotDebug(egsMainLogName, "malloc error.");
    }
    uFree(compressed);
    compressed = NULL;
    return NULL;
}


STATIC status_t egsQrcodeReceivedProcess(egsQrcodeRecvInfo_t *info)
{
    egsRelayOpenInfo_t openInfo;
    int32_t multiIndex = -1;
    status_t result = ERROR;
    egsIdCardInfoTemp_t idCardInfo;
    char cardNumber[64] = {0};
    char validTime[64] = {0};
    uint64_t actualTime = 0;
    time_t currentTime = 0;
    char *strAESDecrypt = NULL;
    imTableExecResult_e dbRes = 0;
    egsSummaryInfo_t qrCodeInfo = {'\0'};

    if (NULL == info)
    {
        return ERROR;
    }

    if (egsStatusIsMultiCheck(gEgsContext.status))
    {
        if (gEgsContext.status != EGS_STATUS_CHECK_HEALTHCODE &&
            gEgsContext.status != EGS_STATUS_CHECK_QRCODE)
        {
            logInfo(egsMainLogName, "%s do nothing.", __FUNCTION__);
            return OK;
        }
    }

    logDebug(egsMainLogName, "%s recv qrcode string\n", __FUNCTION__);

    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
    memset(&idCardInfo, 0, sizeof(egsIdCardInfoTemp_t));
    openInfo.type = RELAY_OPEN_TYPE_FACE;
    egsHealthCodeInfoGet_t healthCodeGet;
    egsHealthCodeInfo_t healthCodeInfo;
    
    memset(&healthCodeGet, 0, sizeof(egsHealthCodeInfoGet_t));
    memset(&healthCodeInfo, 0, sizeof(egsHealthCodeInfo_t));

    if (EGS_QRCODE_MODE_HEALTH_CODE == info->mode || EGS_QRCODE_MODE_HEALTH_CODE_OCR == info->mode)
    {
        if (gEgsContext.healtnCodeCheckStatus == FALSE)
        {
            logDebug(egsMainLogName, "%s healtnCodeCheckStatus is FALSE!!!\n", __FUNCTION__);
            return ERROR;
        }
        gEgsContext.status = EGS_STATUS_CHECK_HEALTHCODE;
        gEgsContext.qrStringTimerId = uTimerAddSec(egsTimeOutInform, EGS_TIMER_MULTI_CHECK, EGS_MULTI_CHECK_TIMEOUT);;

        multiIndex = egsConfigRuleIndexGetByItem(EGS_HEALTH_CODE_STR);
        if (-1 == multiIndex)
        {
            logDebug(egsMainLogName, "%s no health code multi check!!!\n", __FUNCTION__);
            return ERROR;
        }

        if (!gEgsContext.multiInfo)
        {
            gEgsContext.multiInfo = uMalloc(sizeof(egsMultiInfo_t));
            if (!gEgsContext.multiInfo)
            {
                logDebug(egsMainLogName, "%s malloc gEgsContext.multiInfo failed!!\n", __FUNCTION__);
                if (gEgsContext.qrStringTimerId > 0)
                {
                    uTimerDel(gEgsContext.qrStringTimerId);
                    gEgsContext.qrStringTimerId = 0;
                }
                return ERROR;
            }
        }
        gEgsContext.status == EGS_STATUS_CHECK_HEALTHCODE;
        if (gEgsContext.multiInfo->multiTimerId > 0)
        {
            uTimerDel(gEgsContext.multiInfo->multiTimerId);
            gEgsContext.multiInfo->multiTimerId = 0;
        }
        
        idCardInfo.searchResultCode = EGS_GET_HEALTH_CODE_ING;
        if (gEgsHealthCodeInfoFunc.idCardInfoDisplayCb)
        {
            gEgsHealthCodeInfoFunc.idCardInfoDisplayCb(&idCardInfo);
        }
        
        
        if (EGS_QRCODE_MODE_HEALTH_CODE == info->mode)
        {
            healthCodeGet.type = EGS_GET_HEALTH_CODE_BY_QRCODE;
            uStrSafeCopy(healthCodeGet.qrCodeString, sizeof(healthCodeGet.qrCodeString), info->qrString);
            uEventRaise(EGS_HEALTH_CODE_GET_EVENT, &healthCodeGet, sizeof(egsHealthCodeInfoGet_t));
        }
        else if (EGS_QRCODE_MODE_HEALTH_CODE_OCR == info->mode)
        {
            healthCodeInfo.type = EGS_HEALTH_CODE_FORMAT_JSON_OCR;
            healthCodeInfo.state = EGS_GET_HEALTH_CODE_SUCCESS;
            healthCodeInfo.buffer = uMalloc(EGS_QR_STRING_BUFFER_LEN_BYTES+1);
            if (healthCodeInfo.buffer)
            {
                uStrSafeCopy(healthCodeInfo.buffer, (EGS_QR_STRING_BUFFER_LEN_BYTES+1), info->qrString);
            }
            
            uEventRaise(EGS_HEALTH_CODE_INFO_EVENT, &healthCodeInfo, sizeof(egsHealthCodeInfo_t));
        }
        else
        {

        }
        //result = egsHealthCodeProcess(&openInfo, EGS_GET_HEALTH_CODE_BY_QRCODE, info->qrString);
        return OK;
    }
    else if (EGS_QRCODE_MODE_OPEN_DOOR == info->mode)
    {
        strAESDecrypt = egsQrcodeDecrypt(info->qrString);

        if (strAESDecrypt == NULL)
        {
            openInfo.result = RELAY_OPEN_FAILED;
            openInfo.reason = RELAY_REASON_QR_CODE_FAIL;
            openInfo.type = RELAY_OPEN_TYPE_QR_CODE;
            egsRelayOpenProcess(&openInfo);

            return ERROR;
        }
        if(strstr(strAESDecrypt,"#"))
        {
            sscanf(strAESDecrypt, "%*[^#]#%[^#]",validTime);
            actualTime = strtoull(validTime, NULL, 0);
            sscanf(strAESDecrypt, "%[^#]",cardNumber);
            currentTime = time(NULL);
            
            dbRes = egsQrCodeInfoGetByCardNumber(cardNumber, &qrCodeInfo);
            if (IM_TABLE_SUCCESS == dbRes)
            {
                openInfo.relayIndex = qrCodeInfo.relay;

                if (actualTime > currentTime)
                {
                    if (qrCodeInfo.status == EGS_TABLE_PERIOD)
                    {
                        if (TRUE == egsTimeProfileCheck(qrCodeInfo.profile))
                        {
                            openInfo.result = RELAY_OPEN_SUCCESS;
                            if (qrCodeInfo.times > 0)
                            {
                                qrCodeInfo.times--;
                                if (qrCodeInfo.times == 0)
                                {
                                    qrCodeInfo.status = EGS_TABLE_DISABLE;
                                }
                                egsSummaryInfoSetById(&qrCodeInfo, qrCodeInfo.id);
                            }
                        }
                        else
                        {
                            openInfo.result = RELAY_OPEN_FAILED;
                            openInfo.reason = RELAY_REASON_TIME_FAIL;
                        }
                    }
                    else if (qrCodeInfo.status == EGS_TABLE_ENABLE)
                    {
                        openInfo.result = RELAY_OPEN_SUCCESS;
                        if (qrCodeInfo.times > 0)
                        {
                            qrCodeInfo.times--;
                            if (qrCodeInfo.times == 0)
                            {
                                qrCodeInfo.status = EGS_TABLE_DISABLE;
                            }
                            egsSummaryInfoSetById(&qrCodeInfo, qrCodeInfo.id);
                        }
                    }
                    else
                    {
                        openInfo.result = RELAY_OPEN_FAILED;
                        openInfo.reason = RELAY_REASON_DISABLE;
                    }
                }
                else
                {
                    openInfo.result = RELAY_OPEN_FAILED;
                    openInfo.reason = RELAY_REASON_TIME_FAIL;
                }

                openInfo.type = RELAY_OPEN_TYPE_QR_CODE;
                egsRelayExtraItemCopy(strAESDecrypt, openInfo.extra, EGS_QR_CODE_HEADER, IM_EXTRA_DATA_LEN);
                uStrSafeCopy(openInfo.refID, IM_EXTRA_DATA_LEN, qrCodeInfo.refId);
                uStrSafeCopy(openInfo.floorAccess, EGS_FLOOR_ACCESS_MAX_LEN, qrCodeInfo.floorAccess);
                egsRelayOpenProcess(&openInfo);
            }
            else
            {
                openInfo.result = RELAY_OPEN_FAILED;
                openInfo.reason = RELAY_REASON_CARD_ERROR;
                openInfo.type = RELAY_OPEN_TYPE_QR_CODE;
                egsRelayExtraItemCopy(strAESDecrypt, openInfo.extra, EGS_QR_CODE_HEADER, IM_EXTRA_DATA_LEN);
                egsRelayOpenProcess(&openInfo);
            }
        }
        else
        {
            dbRes = egsQrCodeInfoGetByCardNumber(strAESDecrypt, &qrCodeInfo);
            logDebug(egsMainLogName, "%s dbRes=%d \n", __FUNCTION__, dbRes); 

            if (dbRes == IM_TABLE_SUCCESS)
            {
                openInfo.relayIndex = qrCodeInfo.relay;

                if (qrCodeInfo.status == EGS_TABLE_PERIOD)
                {
                    if (TRUE == egsTimeProfileCheck(qrCodeInfo.profile))
                    {
                        openInfo.result = RELAY_OPEN_SUCCESS;
                        if (qrCodeInfo.times > 0)
                        {
                            qrCodeInfo.times--;
                            if (qrCodeInfo.times == 0)
                            {
                                qrCodeInfo.status = EGS_TABLE_DISABLE;
                            }
                            egsSummaryInfoSetById(&qrCodeInfo, qrCodeInfo.id);
                        }
                    }
                    else
                    {
                        openInfo.result = RELAY_OPEN_FAILED;
                        openInfo.reason = RELAY_REASON_TIME_FAIL;
                    }
                }
                else if (qrCodeInfo.status == EGS_TABLE_ENABLE)
                {
                    openInfo.result = RELAY_OPEN_SUCCESS;
                    if (qrCodeInfo.times > 0)
                    {
                        qrCodeInfo.times--;
                        if (qrCodeInfo.times == 0)
                        {
                            qrCodeInfo.status = EGS_TABLE_DISABLE;
                        }
                        egsSummaryInfoSetById(&qrCodeInfo, qrCodeInfo.id);
                    }
                }
                else
                {
                    openInfo.result = RELAY_OPEN_FAILED;
                    openInfo.reason = RELAY_REASON_DISABLE;
                }

                uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, qrCodeInfo.name);
                egsRelayExtraItemCopy(qrCodeInfo.qrNumber, openInfo.extra, EGS_QR_CODE_HEADER, IM_EXTRA_DATA_LEN);
                uStrSafeCopy(openInfo.refID, IM_EXTRA_DATA_LEN, qrCodeInfo.refId);
                uStrSafeCopy(openInfo.floorAccess, EGS_FLOOR_ACCESS_MAX_LEN, qrCodeInfo.floorAccess);
            }
            else
            {
                openInfo.result = RELAY_OPEN_FAILED;
                openInfo.reason = RELAY_REASON_QR_CODE_FAIL;
                openInfo.relayIndex = RELAY_1;
            }

            logDebug(egsMainLogName, "%s openResult %d \n", __FUNCTION__, openInfo.result); 
            openInfo.type = RELAY_OPEN_TYPE_QR_CODE;
            egsRelayOpenProcess(&openInfo);
        }

        uFree(strAESDecrypt);
        strAESDecrypt = NULL;
        return OK;
    }
    else
    {
        if (gEgsContext.qrStringTimerId > 0)
        {
            uTimerDel(gEgsContext.qrStringTimerId);
            gEgsContext.qrStringTimerId = 0;
        }
        return ERROR;
    }

    if (RELAY_ALL == openInfo.relayIndex)
    {
        openInfo.relayIndex = egsConfigEnableRelayGetByString(EGS_QR_CODE_STR);
    }

    if (gEgsContext.multiInfo)
    {
        if (gEgsContext.multiInfo->multiPassItem)
        {
            uStrSafeCopy(openInfo.multiCheckItem, sizeof(openInfo.multiCheckItem), gEgsContext.multiInfo->multiPassItem);
        }
        openInfo.faceSimilarity = gEgsContext.multiInfo->faceSimilarity;
        openInfo.faceRect = gEgsContext.multiInfo->faceRect;
    }
    egsInformRelayOpen(&openInfo);
    
    egsStatusUpdate(EGS_STATUS_NORMAL);
    
    if (gEgsContext.multiInfo)
    {
        uFree(gEgsContext.multiInfo);
        gEgsContext.multiInfo = NULL;
    }

    return OK;
}

static status_t egsHealthCodeEventHandleProcess(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    egsRelayOpenInfo_t openInfo;
    egsIdCardInfoTemp_t idCardInfo;
    egsHealthStateInfoTemp_t healthCodeInfo;
    egsHealthCodeInfo_t *healthCodeData;
    
    memset(&idCardInfo, 0, sizeof(egsIdCardInfoTemp_t));
    memset(&healthCodeInfo, 0, sizeof(egsHealthStateInfoTemp_t));
    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));

    if (NULL == eventParam)
    {
        return ERROR;
    }
    openInfo.type = RELAY_OPEN_TYPE_FACE;
    healthCodeData = (egsHealthCodeInfo_t *)eventParam;

    logDebug(egsMainLogName, "%s recv health code event\n", __FUNCTION__);

    if (gEgsContext.multiInfo == NULL)
    {
        uFree(healthCodeData->buffer);
        healthCodeData->buffer = NULL;
        return ERROR;
    }
    if (healthCodeData->state == EGS_GET_HEALTH_CODE_SUCCESS)
    {
        if (healthCodeData->type == EGS_HEALTH_CODE_FORMAT_JSON_UCLOUD)
        {
            openInfo.reason = parseHealthCodeStringInfo(healthCodeData->buffer, gEgsContext.multiInfo->healthCodeContent, 
                                                            sizeof(gEgsContext.multiInfo->healthCodeContent), &idCardInfo, &healthCodeInfo);
        }
        else if (healthCodeData->type == EGS_HEALTH_CODE_FORMAT_JSON_OCR)
        {
            openInfo.reason = parseHealthCodeStringForOCR(healthCodeData->buffer, &idCardInfo, &healthCodeInfo);
        }
        else
        {
            openInfo.result = RELAY_OPEN_FAILED;
            openInfo.reason = RELAY_REASON_HEALTH_CODE_INQUIRE_FAIL;
        }
        uFree(healthCodeData->buffer);
        healthCodeData->buffer = NULL;
    }
    else
    {
        openInfo.reason = RELAY_REASON_HEALTH_CODE_INQUIRE_FAIL;
        openInfo.result = RELAY_OPEN_FAILED;
        openInfo.reason = RELAY_REASON_HEALTH_CODE_INQUIRE_FAIL;
    }
    
    uStrSafeCopy(idCardInfo.img, sizeof(idCardInfo.img), gEgsContext.multiInfo->idCardPicPath);
    idCardInfo.temp = egsFaceTempGet();
    healthCodeInfo.searchResultCode = healthCodeData->state;
    if (openInfo.reason == 0)
    {
        healthCodeInfo.passResult = EGS_PASS_SUCCESS;
    }
    else
    {
        healthCodeInfo.passResult = EGS_PASS_FAILED;
    }

    if (gEgsHealthCodeInfoFunc.idCardInfoDisplayCb)
    {
        gEgsHealthCodeInfoFunc.idCardInfoDisplayCb(&idCardInfo);
    }

    /*ui显示健康码相关信息*/
    if (gEgsHealthCodeInfoFunc.healthCodeDisplayCb)
    {
        gEgsHealthCodeInfoFunc.healthCodeDisplayCb(&healthCodeInfo);
    }

    if (RELAY_REASON_NONE == openInfo.reason)
    {
        openInfo.result = RELAY_OPEN_SUCCESS;
    }
    else
    {
        openInfo.result = RELAY_OPEN_FAILED;
    }
    gEgsContext.multiInfo->multiPass[EGS_MULTI_HEALTH_CODE] = TRUE;

    egsMultiCheckPassItemCopy(EGS_HEALTH_CODE_STR);
    if (openInfo.result==RELAY_OPEN_SUCCESS)
    {
        if (egsMultiCheckProcess(&openInfo))
        {
            logDebug(egsMainLogName, "%s enter multiple check \n", __FUNCTION__); 
            return OK;
        }
    }

    egsRelayOpenProcess(&openInfo);
    egsStatusUpdate(EGS_STATUS_NORMAL);
    return OK;
}

status_t egsFacePictureSave(char *faceData,int32_t faceDataLen,char *picturePath)
{
    void *pic = NULL;
    int32_t length = 0;
    int32_t b64Len = 0;
    int fd = 0;

    if (NULL==picturePath || 0 == strlen(picturePath) || NULL==faceData || 0 == strlen(faceData))
    {
        return -1;
    }

    if (0 == strncasecmp(faceData, "data:image/", strlen("data:image/")))
    {
        b64Len = strlen(faceData);
        pic = uMalloc(b64Len);
        if(pic)
        {
            length = uB64_pton(faceData+strlen("data:image/jpeg;base64,"), (unsigned char *)pic, b64Len);

            fd = open(picturePath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
            write(fd, pic, length);
            close(fd);
            vSystem("sync");
            uFree(pic);
            pic = NULL;
            return 0;
        }
        
    }
    else
    {
        fd = open(picturePath, O_CREAT|O_APPEND|O_RDWR, S_IRWXU|S_IRWXG|S_IRWXO);
        write(fd, faceData, faceDataLen);
        close(fd);
        vSystem("sync");
        return 0;
    }

    return -1;
}

STATIC status_t egsStatusUpdateProcess(egsStatusRecvInfo_t *recvInfo)
{
    if (recvInfo == NULL)
    {
        logDebug(egsMainLogName, "%s recvInfo error !", __FUNCTION__);
        return ERROR;
    }
    
    egsStatusUpdate(recvInfo->status);
}

STATIC activeUriErr_e egsActiveUriProcess(egsUriRecvInfo_t *recvInfo)
{
    imTableExecResult_e dbRes = IM_TABLE_ERROR;
    char *keyValue = NULL;
    activeUriErr_e ret = ACTIVE_URI_OK;
    egsSummaryInfo_t info;
    relayOpenResult_e openResult = RELAY_OPEN_FAILED;
    egsRelayOpenInfo_t openInfo;

    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
    if (recvInfo==NULL || recvInfo->uriString==NULL)
    {
        logError(egsMainLogName, "%s recvInfo error !", __FUNCTION__);
        return ACTIVE_URI_FORMATING_ERROR;
    }
    memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
    logDebug(egsMainLogName, "%s string = [%s]\n", __FUNCTION__, recvInfo->uriString);

    keyValue = uParaUrlGetString(recvInfo->uriString, EGS_CTI_PARAM_KEY, NULL);
    if (keyValue)
    {
        if (0 == strcmp(keyValue, EGS_CTI_PARAM_VALUE_LOCK))
        {
            uFree(keyValue);
            keyValue = NULL;
            keyValue = uParaUrlGetString(recvInfo->uriString, EGS_CTI_PARAM_CODE, NULL);
            if (keyValue)
            {
                dbRes = egsRemotePwdInfoGet(keyValue, "", &info, -1);
                if (dbRes == IM_TABLE_SUCCESS)
                {
                    if (info.status == EGS_TABLE_PERIOD)
                    {
                        if (TRUE == egsTimeProfileCheck(info.profile))
                        {
                            openResult = RELAY_OPEN_SUCCESS;
                            if (info.times > 0)
                            {
                                info.times--;
                                if (info.times == 0)
                                {
                                    info.status = EGS_TABLE_DISABLE;
                                }
                            }
                            egsSummaryInfoSetById(&info, info.id);
                        }
                        else
                        {
                            openInfo.reason = RELAY_REASON_TIME_FAIL;
                        } 
                    }
                    else if (info.status == EGS_TABLE_ENABLE)
                    {
                        openResult = RELAY_OPEN_SUCCESS;
                        if (info.times > 0)
                        {
                            info.times--;
                            if (info.times == 0)
                            {
                                info.status = EGS_TABLE_DISABLE;
                            }
                        }
                        egsSummaryInfoSetById(&info, info.id);

                    }
                    else
                    {
                        openInfo.reason = RELAY_REASON_DISABLE;
                    }

                    openInfo.result = openResult;
                    openInfo.relayIndex = info.relay;
                    uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, info.name);
                }
                else
                {
                    openInfo.result = RELAY_OPEN_FAILED;
                    openInfo.reason = RELAY_REASON_PWD_ERROR;
                    openInfo.relayIndex = RELAY_1;
                }

                logDebug(egsMainLogName, "%s openResult %d \n", __FUNCTION__, openResult); 
                openInfo.type = RELAY_OPEN_TYPE_ACTIVE_URI;     
                egsRelayOpenProcess(&openInfo);
            }
        }
        else
        {
            ret = ACTIVE_URI_FORMATING_ERROR;
        }
        uFree(keyValue);
    }
    else
    {
        ret = ACTIVE_URI_FORMATING_ERROR;
    }

    if (openInfo.result == RELAY_OPEN_FAILED)
    {
        ret = ACTIVE_URI_EXECUTION_FAIL;
    }
        
    return ret;
}

STATIC status_t egsTimerExpireProcess(egsTimerEvent_t *expire)
{
    egsTimerType_e timerType;
    imSensorRaiseInfo_t info;

    if (NULL == expire)
    {
        return ERROR;
    }

    timerType = expire->type;
    logDebug(egsMainLogName, "%s timerType=%s !\n", __FUNCTION__, egsTimerTypeToString(timerType));

    switch (timerType)
    {
        case EGS_TIMER_DTMF_LOCAL:
        {
            egsKeypadInputEvent_t keypadInfo;
            
            gEgsContext.dtmfTimerId = 0;
            if (egsStatusGet() == EGS_STATUS_KEYPAD_INPUT)
            {
                if (strlen(gEgsContext.dtmfBuf) > 0)
                {
                    memset(&keypadInfo, 0, sizeof(egsKeypadInputEvent_t));                   
                    keypadInfo.key = KEY_LOCK;
                    egsKeypadInputReceivedProcess(&keypadInfo);
                }
                else
                {
                    imRingToneStop(IM_TONE_TONE);
                    egsStatusUpdate(EGS_STATUS_NORMAL);
                }
            }
            break;
        }
        case EGS_TIMER_DTMF_REMOTE:
        {
            egsDtmfEvent_t dtmfInfo;
            
            gEgsContext.dtmfTimerId = 0;
            if (egsStatusGet() == EGS_STATUS_REMOTE_INPUT)
            {
                if (strlen(gEgsContext.dtmfBuf) > 0)
                {
                    memset(&dtmfInfo, 0, sizeof(egsDtmfEvent_t));
                    dtmfInfo.chan = gEgsContext.callChan;
                    dtmfInfo.dtmf = dmKeyToChar(KEY_POUND);
                    uStrSafeCopy(dtmfInfo.number, E164_LEN_MAX, gEgsContext.number);
                    egsDtmfReceivedProcess(&dtmfInfo);
                }
                else
                {
                    egsDtmfInputClear();
                    egsStatusUpdate(EGS_STATUS_NORMAL);
                }
            }
            
            break;
        }
        case EGS_TIMER_RELAY_OPEN1:
        case EGS_TIMER_RELAY_OPEN2:
        {
            egsRelayOpenInfo_t closeInfo;
            int32_t relayIndex = RELAY_1;

            if (timerType==EGS_TIMER_RELAY_OPEN2)
            {
                relayIndex = RELAY_2;
            }
            gEgsContext.relayTimerId[relayIndex] = 0;

            memset(&closeInfo, 0, sizeof(egsRelayOpenInfo_t));
            closeInfo.type = RELAY_OPEN_TYPE_TIMEOUT;
            closeInfo.relayIndex = relayIndex;
            egsRelayCloseProcess(&closeInfo);
            break;
        }
        case EGS_TIMER_DOOR_SENSOR1:
        case EGS_TIMER_DOOR_SENSOR2:
        {
            int32_t relayIndex = RELAY_1;
            egsLockStatus_e lockStatus;

            if (timerType==EGS_TIMER_DOOR_SENSOR2)
            {
                relayIndex = RELAY_2;
            }
            gEgsContext.doorSensorTimerId[relayIndex] = 0;

            if (egsConfigEnableDoorSensorGet(relayIndex))
            {
                if (egsDoorSensorStatus(relayIndex) == EGS_LOCK_STAUS_OPEN)
                {
                    memset(&info, 0, sizeof(imSensorRaiseInfo_t));
                    info.trigger = 1;
                    info.index = relayIndex+1;
                    info.eventType = IM_SENSOR_EVENT_DOOR_NOT_CLOSED;
                    uEventRaise(IM_SECURITY_DOOR_SENSOR_TRIGGER, (int32_t *)&info, sizeof(imSensorRaiseInfo_t));

                    logInfo(egsMainLogName, "%s relayIndex %d Not closing \n", __FUNCTION__, relayIndex);
                    egsDoorSensorTonePlay(info.eventType);
                    gEgsContext.doorSensorTimerId[relayIndex] = uTimerAddSec(egsTimeOutInform, (void *)timerType, egsConfigDoorSensorDelayGet(relayIndex));

                }
                else
                {
                    memset(&info, 0, sizeof(imSensorRaiseInfo_t));
                    info.trigger = 0;
                    info.index = relayIndex+1;
                    info.eventType = IM_SENSOR_EVENT_DOOR_CLOSED;
                    uEventRaise(IM_SECURITY_DOOR_SENSOR_TRIGGER, (int32_t *)&info, sizeof(imSensorRaiseInfo_t));
                    logInfo(egsMainLogName, "%s relayIndex %d is closing \n", __FUNCTION__, relayIndex);
                }

            }
            
            break;
        }
        case EGS_TIMER_CRAD:
        {
            gEgsContext.cardTimerId = 0;
            if (egsStatusGet()==EGS_STATUS_CARD_ADD || egsStatusGet() == EGS_STATUS_CARD_DEL)
            {
                egsStatusUpdate(EGS_STATUS_NORMAL);
            }
            break;
        }
        case EGS_TIMER_MULTI_CHECK:
        {
            egsSummaryInfo_t faceInfo;
            egsRelayOpenInfo_t openInfo;
            char itemValue[DOMAIN_LEN_MAX];
            char close[] = "close";
            
            memset(itemValue, 0, sizeof(itemValue));

            if (gEgsContext.multiInfo)
            {
                gEgsContext.multiInfo->multiTimerId = 0;
                memset(&faceInfo, 0, sizeof(egsSummaryInfo_t));
                egsSummaryInfoGetById(gEgsContext.multiInfo->faceDBId, &faceInfo);
                memset(&openInfo, 0, sizeof(egsRelayOpenInfo_t));
                openInfo.type = RELAY_OPEN_TYPE_FACE;
                openInfo.result = RELAY_OPEN_FAILED;
                uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, faceInfo.name);
                if (gEgsContext.status == EGS_STATUS_CHECK_IDENTITY)
                {
                    openInfo.reason = RELAY_REASON_CHECK_IDCARD_TIMEOUT;
                }
                else if (gEgsContext.status == EGS_STATUS_CHECK_HEALTHCODE)
                {
                    openInfo.reason = RELAY_REASON_CHECK_HEALTH_CODE_TIMEOUT;
                }
                else if (gEgsContext.status == EGS_STATUS_CHECK_CARD)
                {
                    openInfo.reason = RELAY_REASON_CARD_TIMEOUT;
                    if (0 != gEgsContext.multiInfo->faceDBId)
                    {
                        openInfo.type = RELAY_OPEN_TYPE_FACE_AND_CARD;
                    }
                    else if (0 != strlen(gEgsContext.multiInfo->pwd))
                    {
                        openInfo.type = RELAY_OPEN_TYPE_CARD_AND_PWD;
                        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, gEgsContext.multiInfo->pwdName);
                    }
                }
                else if (gEgsContext.status == EGS_STATUS_CHECK_FACE)
                {
                    openInfo.reason = RELAY_REASON_FACE_TIMEOUT;
                    if (0 != strlen(gEgsContext.multiInfo->card))
                    {
                        openInfo.type = RELAY_OPEN_TYPE_FACE_AND_CARD;
                        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, gEgsContext.multiInfo->cardIdName);
                    }
                    else if (0 != strlen(gEgsContext.multiInfo->pwd))
                    {
                        openInfo.type = RELAY_OPEN_TYPE_FACE_AND_PWD;
                        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, gEgsContext.multiInfo->pwdName);
                    }
                }
                else if (gEgsContext.status == EGS_STATUS_CHECK_PWD)
                {
                    openInfo.reason = RELAY_REASON_PWD_TIMEOUT;
                    if (0 != gEgsContext.multiInfo->faceDBId)
                    {
                        openInfo.type = RELAY_OPEN_TYPE_FACE_AND_PWD;
                    }
                    else if (0 != strlen(gEgsContext.multiInfo->card))
                    {
                        openInfo.type = RELAY_OPEN_TYPE_CARD_AND_PWD;
                        uStrSafeCopy(openInfo.userName, NAME_LEN_MAX, gEgsContext.multiInfo->cardIdName);
                    }
                }
                else
                {
                    /*
                    待添加
                    */
                }
                if (gEgsHealthCodeInfoFunc.idCardNoticeCb && EGS_LOW_FREQUENCY_CARD_OPEN == sysInfoLowFrequencyCardSupport())
                {
                    gEgsHealthCodeInfoFunc.idCardNoticeCb(close);
                }

                egsRemoveIdCardInfoFile();

                egsConfigRuleValueGet(gEgsContext.multiInfo->multiRuleIndex, itemValue, sizeof(itemValue));
                if (strlen(itemValue) > 0)
                {
                    uStrSafeCopy(openInfo.multiCheckItem, DOMAIN_LEN_MAX, itemValue);
                }
                openInfo.relayIndex = faceInfo.relay;
                uStrSafeCopy(openInfo.currentPic, FILE_PATH_LEN_MAX, gEgsContext.multiInfo->facePath);
                uStrSafeCopy(openInfo.recordPic, FILE_PATH_LEN_MAX, faceInfo.picturePath);
                uStrSafeCat(openInfo.extra,IM_EXTRA_DATA_LEN,gEgsContext.openExtra);
                openInfo.faceSimilarity = gEgsContext.multiInfo->faceSimilarity;
                openInfo.faceRect = gEgsContext.multiInfo->faceRect;
                uStrSafeCopy(openInfo.refID, IM_EXTRA_DATA_LEN, faceInfo.refId);

                uStrSafeCopy(openInfo.facePic, FILE_PATH_LEN_MAX, faceInfo.picturePath);

                egsRelayOpenProcess(&openInfo);
            }
            egsStatusUpdate(EGS_STATUS_NORMAL);
            break;
        }
        default:
        {
            break;
        }
    }

    return OK;
}

STATIC status_t egsCallChangedProcess(egsCallEvent_t *callChanged)
{
    egsStatus_e egsStatus = egsStatusGet();
    if (NULL == callChanged)
    {
        return ERROR;
    }

    logDebug(egsMainLogName, "%s curChan=%d,chan=%d,state=%d,egsStatus=%s.", 
    __FUNCTION__, gEgsContext.callChan, callChanged->chan, callChanged->state, egsStatusToString(egsStatus));

    if (!egsStatusIsMultiCheck(egsStatus))
    {
        if (callChanged->state == CALL_STATE_IDLE)
        {
            egsStatusUpdate(EGS_STATUS_NORMAL);
        }
        else if (egsStatus == EGS_STATUS_KEYPAD_INPUT)
        {
            egsStatusUpdate(EGS_STATUS_NORMAL);
        }
    }
    
    return OK;
}

STATIC void egsTaskCenter()
{
    egsMsgInfo_t msg;

    while (TRUE)
    {
        memset(&msg, 0, sizeof(egsMsgInfo_t));
        msgQReceive(gEgsMsgQ, (char *)&msg, sizeof(egsMsgInfo_t), WAIT_FOREVER);
        logDebug(egsMainLogName, "receive msg type=[%s]\n", egsEventToString(msg.event));

        if (EGS_EVENT_TIMER == msg.event)
        {
            egsTimerExpireProcess(&(msg.u.timerExpire));
        }
        else if (EGS_EVENT_DTMF_RECV == msg.event)
        {
            egsDtmfReceivedProcess(&(msg.u.dtmfInfo));
        }
        else if (EGS_EVENT_KEYPAD_INPUT == msg.event)
        {
            egsKeypadInputReceivedProcess(&(msg.u.keypadInfo));
        }
        else if (EGS_EVENT_CALL_CHANGED == msg.event)
        {
            egsCallChangedProcess(&(msg.u.callChanged));
        }
        else if (EGS_EVENT_CARD_RECV == msg.event)
        {
            egsCardReceivedProcess(&msg.u.cardInfo);
        }
        else if (EGS_EVENT_RELAY_OPEN == msg.event)
        {
            egsRelayOpenProcess(&msg.u.openInfo);
        }
        else if (EGS_EVENT_RELAY_CLOSE == msg.event)
        {
            egsRelayCloseProcess(&msg.u.openInfo);
        }
        else if (EGS_EVENT_FACE_RECV == msg.event)
        {
            egsFaceReceivedProcess(&msg.u.faceInfo);
        }
        else if (EGS_EVENT_STATUS_UPDATE == msg.event)
        {
            egsStatusUpdateProcess(&msg.u.statusInfo);
        }
        else if (EGS_EVENT_ACTIVE_URI == msg.event)
        {
            egsActiveUriProcess(&msg.u.uriInfo);
            if (msg.u.uriInfo.uriString)
            {
                uFree(msg.u.uriInfo.uriString);
            }
        }
        else if (EGS_EVENT_IDENTITY_RECV == msg.event)
        {
            egsIdentifyReceivedProcess(&msg.u.identityInfo);
            uFree(msg.u.identityInfo.info);
        }
        else if (EGS_EVENT_PWD_RECV == msg.event)
        {
            egsPwdReceivedProcess(&msg.u.pwdInfo);
        }
        else if (EGS_EVENT_QRCODE_RECV == msg.event)
        {
            egsQrcodeReceivedProcess(&msg.u.qrCodeInfo);
        }
        else if (EGS_EVENT_BLUETOOTH_RECV == msg.event)
        {
            egsBluetoothInfoReceivedProcess(&msg.u.cardInfo);
        }
        else
        {
            logInfo(egsMainLogName, "event error");
        }
        
    }
}

STATIC status_t egsCardReceivedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    egsCardRecvInfo_t *info = NULL;

    info = (egsCardRecvInfo_t *)eventParam;
    if (NULL==info)
    {
        logWarn(egsMainLogName, "param invalid\n");
        return ERROR;
    }

    return egsInformCard(info->type, info->cardId);
}

STATIC status_t egsIdentityReceivedCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    idCardInfo_t *info = NULL;

    info = (idCardInfo_t *)eventParam;
    if (NULL==info)
    {
        logWarn(egsMainLogName, "param invalid\n");
        return ERROR;
    }

    return egsInformIdentityCard(info);
}

STATIC status_t egsRemoteDtmfReceivedCb(int32_t chan, vCoreKey_e dtmf)
{
    egsMsgInfo_t msg;
    char* p;
    cfmCallInfo_t *callInfo = NULL;
        
    logDebug(egsMainLogName, "%s chan=%d,dtmf=[%d]", __FUNCTION__, chan, dtmf);

    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_DTMF_RECV;
    msg.u.dtmfInfo.chan = chan;
    msg.u.dtmfInfo.dtmf = dmKeyToChar(dtmf);
    getCallInfo(chan, &callInfo);
    
    if (callInfo)
    {
        if (callInfo->callDirection == CALL_DIR_INCOMING)
        {
            if (0 > imNumberIsIp(callInfo->remoteNumber))
            { 
                uStrSafeCopy(msg.u.dtmfInfo.number, E164_LEN_MAX, callInfo->remoteNumber);
            }
            else 
            { 
                p = strchr(callInfo->remoteNumber, ':');
                if (p) 
                {
                    uStrnSafeCopy(msg.u.dtmfInfo.number, E164_LEN_MAX, callInfo->remoteNumber, p-callInfo->remoteNumber); 
                } 
                else 
                { 
                    uStrSafeCopy(msg.u.dtmfInfo.number, E164_LEN_MAX, callInfo->remoteNumber); 
                }
            }
        }
        else
        {
            if (0 > imNumberIsIp(callInfo->dialedNumInfo.dialedNumber))
            { 
                uStrSafeCopy(msg.u.dtmfInfo.number, E164_LEN_MAX, callInfo->dialedNumInfo.dialedNumber);
            }
            else 
            { 
                p = strchr(callInfo->dialedNumInfo.dialedNumber, ':');
                if (p) 
                {
                    uStrnSafeCopy(msg.u.dtmfInfo.number, E164_LEN_MAX, callInfo->dialedNumInfo.dialedNumber, p-callInfo->dialedNumInfo.dialedNumber); 
                } 
                else 
                { 
                    uStrSafeCopy(msg.u.dtmfInfo.number, E164_LEN_MAX, callInfo->dialedNumInfo.dialedNumber); 
                }
            }
        }
    }
    egsMsgSend(&msg);
    
    return OK;
}

STATIC status_t egsCallInfoChangedCb(int32_t chan, cfmCallInfo_t *callInfo)
{
    egsMsgInfo_t msg;
    
    logDebug(egsMainLogName, "%s chan=%d,status=%d", __FUNCTION__, chan, callInfo->callState); 
    
    if (callInfo->callState == CALL_STATE_IDLE)
    {
        releaseCall(chan, EGSCALL_REGISTER_CFM_NAME);
    }
    
    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_CALL_CHANGED;
    msg.u.callChanged.chan = chan;
    msg.u.callChanged.state = callInfo->callState;
    egsMsgSend(&msg);
    
    return OK;
}

STATIC status_t egsActiveUriCb(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    egsMsgInfo_t msg;
    char *queryString;
    status_t ret = ERROR;

    queryString = (char *)eventParam;
    if (NULL == queryString)
    {
        logError(egsMainLogName, "%s param error\n", __FUNCTION__);
        return ERROR;    
    }
    
    memset(&msg, 0, sizeof(egsMsgInfo_t));
    msg.event = EGS_EVENT_ACTIVE_URI;
    msg.u.uriInfo.uriString = uStrGetCopy(queryString);
    ret = egsMsgSend(&msg);
    if (ERROR == ret)
    {
        uFree(msg.u.uriInfo.uriString);
        msg.u.uriInfo.uriString = NULL;
    }
    return ret;
}


STATIC status_t egsCallRegisterToCfm()
{
    cfmUiCbRegistry_t egsRegistry;

    memset(&egsRegistry, 0, sizeof(egsRegistry));
    strcpy(egsRegistry.moduleName, EGSCALL_REGISTER_CFM_NAME);
    egsRegistry.onDTMFReceived = egsRemoteDtmfReceivedCb;
    egsRegistry.onCallInfoChanged = egsCallInfoChangedCb;
    return cfmUiCbRegister(&egsRegistry);
}

status_t egsFaceDeviceRegister(egsFaceCtrlFunc_t *ctrl)
{
    gEgsFaceCtrlFunc.faceAdd = ctrl->faceAdd;
    gEgsFaceCtrlFunc.faceDel = ctrl->faceDel;
    gEgsFaceCtrlFunc.faceSdkVersion = ctrl->faceSdkVersion;
    gEgsFaceCtrlFunc.faceDoubleCheck = ctrl->faceDoubleCheck;
    gEgsFaceCtrlFunc.faceTempGet = ctrl->faceTempGet;
    gEgsFaceCtrlFunc.faceFeatureExtract = ctrl->faceFeatureExtract;
    gEgsFaceCtrlFunc.faceFeatureLoad = ctrl->faceFeatureLoad;
    gEgsFaceCtrlFunc.faceNumGet = ctrl->faceNumGet;
    gEgsFaceCtrlFunc.facePictureSave = ctrl->facePictureSave;
    gEgsFaceCtrlFunc.faceImageFree = ctrl->faceImageFree;
}

status_t egsWiegandDeviceRegister(egsWiegandCtrlFunc_t *ctrl)
{
    gEgsWiegandCtrlFunc.modeSet = ctrl->modeSet;
    gEgsWiegandCtrlFunc.output = ctrl->output;
    gEgsWiegandCtrlFunc.pwdOutput = ctrl->pwdOutput;
}

status_t egsHealthCodeDeviceRegister(egsHealthCodeInfoFunc_t *ctrl)
{
    gEgsHealthCodeInfoFunc.idCardInfoDisplayCb = ctrl->idCardInfoDisplayCb;
    gEgsHealthCodeInfoFunc.healthCodeDisplayCb = ctrl->healthCodeDisplayCb;
    gEgsHealthCodeInfoFunc.idCardNoticeCb = ctrl->idCardNoticeCb;
    return OK;
}

status_t egsBluetoothOpenDoorRegister(egsBluetoothOpenDoorCb ctrl)
{
    int8_t ret = ERROR;
    if (NULL != ctrl)
    {
        gEgsBluetoothOpenDoorFunc = ctrl;
        ret = OK;
    }
    
    return ret;
}

status_t egsSnapshotCallbackRegister(egsSnapshotCallback callback)
{
    if(NULL != callback)
    {
        gEgsSnapshotFunc = callback;
        return OK;
    }
    return ERROR;

}

STATIC int32_t egsEventResetPhoneProcess(const char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    storageResetType_e resetType;
    char cmd[256];

    resetType = (storageResetType_e)eventParam;
    
    logInfo(egsMainLogName, "%s: resetType=%d.", __FUNCTION__, resetType);
    
    if (resetType == STORAGE_RESET_ALL)
    {
        egsDeleteDatabase();

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "rm -rf %s", EGS_PICTURE_FACE_PATH);
        vSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "rm -rf %s", EGS_PICTURE_LOGS_PATH);
        vSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "rm -rf %s", EGS_FEATURE_PATH);
        vSystem(cmd);
        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "rm -rf %s", EGS_FEATURE_ORIGN_PATH);
        vSystem(cmd);

        memset(cmd, 0, sizeof(cmd));
        sprintf(cmd, "rm -rf %s", EGS_IDENTITY_PATH);
        vSystem(cmd);
    }
    return 0;
}

STATIC status_t egsTimePlanOpenStart(int32_t uniqueId, char *timePlanParam, void *param)
{
    egsRelayOpenInfo_t info;
    char *pStr = NULL;
    int32_t relayIndex = RELAY_INVALID;
    int32_t i = 0;

    if (NULL==timePlanParam || strlen(timePlanParam)==0)
    {
        logError(egsMainLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }
    
    memset(&info, 0, sizeof(egsRelayOpenInfo_t));
    pStr = strcasestr(timePlanParam, "relay=");
    if (pStr)
    {
        info.isAlways = 1;
        info.result = RELAY_OPEN_SUCCESS;
        info.type = RELAY_OPEN_TYPE_TIME_PLAN;
        pStr += strlen("relay=");
        if (strcasecmp(pStr, "all") == 0)
        {
            relayIndex = RELAY_ALL;
            while (i < RELAY_MAX)
            {
                egsAutoOpenCount[i]++;
                if (egsAutoOpenCount[i] == 1)
                {
                    info.relayIndex = i;
                    logDebug(egsMainLogName, "%s: relay %d open.", __FUNCTION__, i+1);
                    egsInformRelayOpen(&info);
                }
                i++;
            }
        }
        else
        {
            relayIndex = atoi(pStr)-1;
            egsAutoOpenCount[relayIndex]++;
            if (egsAutoOpenCount[relayIndex] == 1)
            {
                info.relayIndex = relayIndex;
                logDebug(egsMainLogName, "%s: relay %d open.", __FUNCTION__, relayIndex+1);
                egsInformRelayOpen(&info);
            }
        }
    }
    else
    {
        logError(egsMainLogName, "%s: param [%s] format error .", __FUNCTION__, timePlanParam);
        return ERROR;
    }
    return OK;
}

STATIC status_t egsTimePlanOpenEnd(int32_t uniqueId, char *timePlanParam, void *param)
{
    egsRelayOpenInfo_t info;
    char *pStr = NULL;
    int32_t relayIndex = RELAY_INVALID;
    int32_t i = 0;

    if (NULL==timePlanParam || strlen(timePlanParam)==0)
    {
        logError(egsMainLogName, "%s: param error.", __FUNCTION__);
        return ERROR;
    }
    
    memset(&info, 0, sizeof(egsRelayOpenInfo_t));
    pStr = strcasestr(timePlanParam, "relay=");
    if (pStr)
    {
        info.type = RELAY_OPEN_TYPE_TIME_PLAN;
        pStr += strlen("relay=");
        if (strcasecmp(pStr, "all") == 0)
        {
            relayIndex = RELAY_ALL;
            while (i < RELAY_MAX)
            {
                egsAutoOpenCount[i]--;
                if (egsAutoOpenCount[i] <= 0)
                {
                    info.relayIndex = i;
                    logDebug(egsMainLogName, "%s: relay %d close.", __FUNCTION__, i+1);
                    egsInformRelayClose(&info);
                }
                i++;
            }
        }
        else
        {
            relayIndex = atoi(pStr)-1;
            egsAutoOpenCount[relayIndex]--;
            if (egsAutoOpenCount[relayIndex] <= 0)
            {
                info.relayIndex = relayIndex;
                logDebug(egsMainLogName, "%s: relay %d close.", __FUNCTION__, relayIndex+1);
                egsInformRelayClose(&info);
            }
        }
    }
    else
    {
        logError(egsMainLogName, "%s: param [%s] format error .", __FUNCTION__, timePlanParam);
        return ERROR;
    }
    return OK;
}

STATIC char gControllerValue[NAME_LEN_MAX];
/*
门状态：
0 -关门
1 -开门
2 -持续开门

门编号：
0 -全部门
1 -第一个门
2 -第二个门

*/
TRX_STATUS egsSetAccessController (const char *value)
{
    egsRelayOpenInfo_t info;
    char actionArray[RELAY_MAX][NAME_LEN_MAX];
    char itemArray[2][4];
    int32_t actionNum,itemNum,action,index,i;
    int32_t relayCtrl[RELAY_MAX+1] = {-1,-1,-1};

    logDebug(egsMainLogName, "%s: value=[%s] .", __FUNCTION__, value?value:"null");
    
    if (NULL == value)
    {
        logError(egsMainLogName, "%s: value null .", __FUNCTION__);
        return TRX_ERR;
    }

    actionNum = uStrListGet(value, actionArray, RELAY_MAX, NAME_LEN_MAX, ';');
    if (actionNum < 1)
    {
        logError(egsMainLogName, "%s: value[%s] format error .", __FUNCTION__, value);
        return TRX_ERR;
    }

    i = 0;
    while (i < actionNum)
    {
        itemNum = uStrListGet(actionArray[i], itemArray, 2, 4, ',');
        if (itemNum < 2)
        {
            logError(egsMainLogName, "%s: actionArray[%d][%s] format error .", __FUNCTION__, i, actionArray[i]);
            return TRX_ERR;
        }
        else
        {
            index = atoi(itemArray[0]);
            action = atoi(itemArray[1]);
            if (index > RELAY_MAX || index < 0)
            {
                logError(egsMainLogName, "%s: index %d error .", __FUNCTION__, index);
                return TRX_ERR;
            }

            if (index == 0)
            {
                relayCtrl[RELAY_ALL] = action;
            }
            else
            {
                relayCtrl[index-1] = action;
            }
        }
        
        i++;
    }

    uStrSafeCopy(gControllerValue, NAME_LEN_MAX, value);
    
    i = 0;
    while (i <= RELAY_MAX)
    {
        if (relayCtrl[i] != -1)
        {
            memset(&info, 0, sizeof(egsRelayOpenInfo_t));
            info.type = RELAY_OPEN_TYPE_TR069;
            info.result = RELAY_OPEN_SUCCESS;
            info.relayIndex = i;
            if (relayCtrl[i] > 0)
            {
                if (relayCtrl[i] == 2)
                {
                    info.isAlways = 1;
                }
                egsInformRelayOpen(&info);
            }
            else
            {
                egsInformRelayClose(&info);
            }
        }
        i++;
    }
    
    return TRX_OK;  
}

TRX_STATUS egsGetAccessController (char **value)
{
    *value = uStrGetCopy(gControllerValue);
    return TRX_OK;
}

TRxObjNode DoorPhoneInstanceDesc[] = {
    {"AccessController",{{tString,64,0}},
      egsSetAccessController,
      egsGetAccessController,
      NULL,NULL},
    {NULL, {{tUnknown, 0, 0}}, NULL, NULL, NULL, NULL}
};

STATIC status_t egsTr069SpecificInit(TRxObjNode *node)
{
    if (NULL == node)
    {
        logError(egsMainLogName, "%s: node error!\n", __FUNCTION__);
        return ERROR;
    }

    node->name = "DoorPhone";
    node->paramAttrib.attrib.etype = tObject;
    node->objDetail = DoorPhoneInstanceDesc;

    return OK;
}

STATIC status_t egsNumConvert(const char *number, char *dst, int32_t size, int chan)
{
    char callForward[EGS_ALLNUMBER_MAX_LEN];
    char allNumber[EGS_ALLNUMBER_MAX_LEN];
    char numList[EGS_NUMBER_MAX_NUM][EGS_NUMBER_MAX_LEN];
    int32_t num, i, offset = 0;

    memset(callForward, 0, EGS_ALLNUMBER_MAX_LEN);	
    memset(allNumber, 0, sizeof(allNumber));
    memset(numList, 0, EGS_ALLNUMBER_MAX_LEN);
    if (NULL==number || strlen(number)==0 || NULL==dst)
    {
        logError(egsMainLogName, "%s param error \n", __FUNCTION__);
        return ERROR;
    }

    if (egsPwdNumberGet(number, allNumber, EGS_ALLNUMBER_MAX_LEN) != IM_TABLE_SUCCESS)
    {
        logInfo(egsMainLogName, "%s not found\n", __FUNCTION__);
        return ERROR;
    }

    num = uStrListGet(allNumber, numList, EGS_NUMBER_MAX_NUM, EGS_NUMBER_MAX_LEN, '|');
    for(i = 0; i < num; i++)
    {
        if (0 != strlen(numList[i]))
        {
            if (0 != strlen(dst))
            {
                if (offset == 0)
                {
                    offset += snprintf(offset+callForward, sizeof(callForward) ,"%s", numList[i]);
                }
                else
                {
                    offset += snprintf(offset+callForward, sizeof(callForward)-offset ,",%s", numList[i]);
                }
            }
            else 
            {
                snprintf(dst, size, "%s", numList[i]);
            }
        }
    } 

    if (0 != strlen(callForward))
    {
        cfmOrderDialListSet(chan, callForward, TRUE);
    }
    logDebug(egsMainLogName, "%s %s convert %s %s\n", __FUNCTION__, number, dst, callForward);
    return OK;
}


int egsDataHttpExport(int32_t socket, const char *clientIp, char *query)
{
    ulist_t *queryList = NULL;
    char listType[40] = {0};
    char listMode[40] = {0};
    char listSelect[EGS_BUFFER_LEN_64_BYTES] = {0};
    
    if (NULL==query)
    {
        return -1;
    }
    
    queryList = uParaUrlQuery(query);
    if (NULL == queryList)
    {
        return -1;
    }
    
    memset(listMode, 0, sizeof(listMode));
    memset(listType, 0, sizeof(listType));
    memset(listSelect, 0, sizeof(listSelect));
    uParaQueryValueGet(queryList, "type", listType, sizeof(listType));
    uParaQueryValueGet(queryList, "mode", listMode, sizeof(listMode));
    uParaQueryValueGet(queryList, "selectItem", listSelect, sizeof(listSelect));
    
    uParaUrlQueryListDestroy(queryList);

    if (0 == strcasecmp("person", listType))
    {
        if(0 == strlen(listSelect))
        {
            return egsSummaryHttpExport(socket, clientIp, listMode);
        }
        else
        {
            return egsSummaryHttpSelectExport(socket, clientIp, listMode,listSelect);
        }
    }
    #if 0  //T69961 数据库整表优化
    else if (0==strcasecmp("password", listType))
    {
        return egsPwdHttpExport(socket, clientIp, listMode);
    }
    else if (0==strcasecmp("card", listType))
    {
        return egsCardHttpExport(socket, clientIp, listMode);
    }
    else if (0==strcasecmp("face", listType))
    {
        memset(listSelect, 0, sizeof(listSelect));
        uParaQueryValueGet(queryList, "selectItem", listSelect, sizeof(listSelect));
        if(0 == strlen(listSelect))
        {
            return egsFaceHttpExport(socket, clientIp, listMode);
        }
        else
        {
            return egsFaceHttpSelectExport(socket, clientIp, listMode,listSelect);
        }
    }
    #endif
    else if (0==strcasecmp("profile", listType))
    {
        return egsProfileHttpExport(socket, clientIp, listMode);
    }
    else if (0==strcasecmp("doorLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, RELAY_LOGS_NORMAL_TABLE);
    }
    else if (0==strcasecmp("passLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, RELAY_LOGS_PASS_TABLE);
    }
    else if (0==strcasecmp("strangerLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, RELAY_LOGS_STRANGER_TABLE);
    }
    else if (0==strcasecmp("aiDetectLogs", listType))
    {
        return relayLogsHttpExport(socket, clientIp, listMode, RELAY_AI_DETECT_TABLE);
    }
    else
    {
        logError(egsMainLogName, "%s: listType=[%s] not support.", __FUNCTION__, listType);
    }
    
    return 0;
    
}

STATIC status_t egsInfoDoorSensorStatusNumber(char *dotName, char *buf, int32_t size)
{
    if (buf)
    {
        configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS, buf, size);
        return OK;
    }

    return ERROR;
}

STATIC status_t egsInfoDoorSensorStatus(char *dotName, char *buf, int32_t size)
{
    int32_t i =0;
    int32_t num = 0; 
    int32_t doorNums = 0;
    char doorNum[5] = {0};
    egsLockStatus_e doorSensorStatus = EGS_LOCK_STAUS_INVALID;

    doorNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    
    for(i=1; i<=doorNums; i++)
    {
        snprintf(doorNum, sizeof(doorNum), "%d", i);
        if (NULL != uStrCaseStr(dotName, doorNum))
        {
            num = atoi(doorNum);
        }
    }
    doorSensorStatus = egsDoorSensorStatus(num - 1);

    switch (doorSensorStatus)
    {
        case EGS_LOCK_STAUS_CLOSED:
        {
            uStrSafeCopy(buf, size, "close");
            break;
        }
        case EGS_LOCK_STAUS_OPEN:
        {
            uStrSafeCopy(buf, size, "open");
            break;
        }
        default:
        {
            uStrSafeCopy(buf, size, "fail");
            break;
        }
     }

    return OK;
}

STATIC status_t egsRelayOpenProcessCb(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    egsRelayOpenInfo_t *info = NULL;

    info = (egsRelayOpenInfo_t*)eventParam;
    if (NULL==info)
    {
        logWarn(egsMainLogName, "param invalid\n");
        return ERROR;
    }

    egsInformRelayOpen(info);
}

STATIC status_t egsRelayCloseProcessCb(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    egsRelayOpenInfo_t *info = NULL;

    info = (egsRelayOpenInfo_t*)eventParam;
    if (NULL==info)
    {
        logWarn(egsMainLogName, "param invalid\n");
        return ERROR;
    }

    egsInformRelayClose(info);
}

STATIC status_t egsSummaryInfoDelAllProcessCb(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    egsSummaryInfoDelAll();
    return OK;
}

STATIC status_t egsSummaryInfoDelSourceFcmsProcessCb(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
{
    deleteCondition_t delCond;
    subDelCondition_t subCond;
    imTableExecResult_e ret = IM_TABLE_ERROR;

    memset(&delCond, 0, sizeof(delCond));
    memset(&subCond, 0, sizeof(subCond));

    delCond.type = TYPE_EQUAL;
    uStrSafeCopy(delCond.column, sizeof(delCond.column), EGS_ITEM_PERSON_SOURCE);
    snprintf(delCond.columnValue, sizeof(delCond.columnValue), "%d", (int)EGS_SOURCE_MANUAL_FCMS);

    subCond.subType = SUB_TYPE_AND;
    subCond.type = TYPE_NOT_EQUAL;
    uStrSafeCopy(subCond.column, sizeof(subCond.column), EGS_ITEM_PERSON_REF_ID);
    subCond.columnValue[0] = '\0';

    delCond.subCondition = &subCond;

    if (1 == sysInfoGetFaceSupport())
    {
        egsFacePicRemoveSourceServer();
    }

    ret = egsSummaryInfoDelWithConditions(delCond);
    if (IM_TABLE_SUCCESS != ret)
    {
        logError(egsMainLogName, "%s: egsSummaryInfoDelWithConditions ret=%d.", __FUNCTION__, (int)ret);
        return ERROR;
    }

    logInfo(egsMainLogName, "[%s] OK.", __FUNCTION__);
    return OK;
}


/**
 * @brief 删除默认门禁密码
 * @param void
 * @return 返回执行结果
 */
imTableExecResult_e egsSummaryInfoDelDefaultPwd()
{
    imTableExecResult_e execResult;
    egsSummaryInfo_t info;
    int i = 0;

    for(i=1; i <= 2; i++)
    {
        if(IM_TABLE_SUCCESS == egsSummaryInfoGetById(i, &info))
        {
            if((1 == i && strcmp(info.pwd, "6789") == 0) || (2 == i && strcmp(info.pwd, "*")==0))
            {
                execResult = egsSummaryInfoDelById(i);
                if(IM_TABLE_SUCCESS != execResult)
                {
                    logWarn(egsMainLogName, "[%s] egsSummaryInfoDelById fail, execResult = [%d]", __FUNCTION__, execResult);
                }
            }
        }      
    }

    return IM_TABLE_SUCCESS;
}


// STATIC status_t egsSummaryInfoInitProcessCb(char* eventName, void* handle, int32_t* eventParam, size_t  paramSize)
// {
//     egsSummaryInfoInit();
//     return OK;
// }




STATIC status_t egsGetInputTriggerProcessCb(char *eventName, void *handle, int32_t *eventParam, size_t paramSize)
{
    imInputRaiseInfo_t *inputInfo = NULL;
    int32_t inputIndex = 0;
    int32_t trigger = 0;

    if (NULL == eventParam)
    {
        return ERROR;
    }

    inputInfo = (imInputRaiseInfo_t *)eventParam;

    if (0 >= inputInfo->index || inputConfigGetInputNums() < inputInfo->index)
    {
        return ERROR;
    }

    inputIndex = inputInfo->index - 1;  // 转换为从0开始的数组索引
    trigger = inputInfo->trigger;

    egsHandleDoorSensorTrigger(inputIndex, trigger);

    return OK;
}

STATIC status_t egsAccessLogsHttpExport(int32_t socket, const char *clientIp, char *query)
{
    DIR *dir = NULL;
    struct dirent *ptr = NULL;
    FILE *file = NULL;
    char data[512];
    char filePath[FILE_PATH_LEN_MAX];
    int len,tempNum,maxNum=-1;
    
    logDebug(egsMainLogName, "%s start.", __FUNCTION__);
    
    memset(filePath, 0, sizeof(filePath));
    strcpy(filePath, "/userdata/etc/user/syslog");
    dir = opendir(filePath);
    if (!dir) 
    {
        logError(egsMainLogName, "%s: open [%s] directory error.", __FUNCTION__, filePath); 
        return ERROR;
    }

    memset(data, 0, sizeof(data));
    sprintf(data, "Content-Disposition: attachment; filename=egsAccessLogs.txt");
    HTTP11_RESP_SendMsgHdr(socket, NULL, "application/octet-stream", NULL, data);

    while ((ptr = readdir(dir)))
    {
        if (strcmp(ptr->d_name, ".")!=0 && strcmp(ptr->d_name, "..")!=0)
        {
            if (strncmp(ptr->d_name, "accessCtrl_", 11) == 0)
            {
                tempNum = atoi(ptr->d_name+11);
                maxNum = MAX(tempNum, maxNum);
            }
        }
    }
    closedir(dir);

    maxNum++;
    
    while (maxNum >= 0)
    {
        memset(filePath, 0, sizeof(filePath));
        if (maxNum == 0)
        {
            sprintf(filePath, "/userdata/etc/user/syslog/accessCtrl.log");
        }
        else
        {
            sprintf(filePath, "/userdata/etc/user/syslog/accessCtrl_%d.log", maxNum-1);
        }
        file = fopen(filePath, "r");
        if (file == NULL)
        {
            logError(egsMainLogName, "%s: file %s open error.", __FUNCTION__, filePath);
            maxNum--;
            continue;
        }
        logDebug(egsMainLogName, "%s file %s open success.", __FUNCTION__, filePath);
        len = fread(data, 1, 256, file);
        while (len > 0)
        {
            mtHttpSendMsgBody(socket, data, len);
            len = fread(data, 1, 256, file);
        }
        fclose(file);
        maxNum--;
    }

    mtHttpSendMsgBody(socket, "0", strlen("0"));

    logDebug(egsMainLogName, "%s finish .", __FUNCTION__);
    return OK;
}

STATIC status_t egsInfoRealyNumber(char *dotName, char *buf, int32_t size)
{
    if (buf)
    {
        configItemValueGetWithLen(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_OUTPUT_NUMS, buf, size);
    }
    return OK;
}

STATIC status_t egsInfoRelayStatus(char *dotName, char *buf, int32_t size)
{
    int32_t i =0;
    int32_t num = 0;
    int32_t relayNums = 0;
    char relayNum[5] = {0};
    egsLockStatus_e relayStatue = -1;

    if (NULL == buf || NULL == dotName)
    {
        return ERROR;
    }

    relayNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_OUTPUT_NUMS);
    
    for(i=0; i<=relayNums; i++)
    {
        sprintf(relayNum, "%d", i);
        if (NULL != uStrCaseStr(dotName, relayNum))
        {
            num = atoi(relayNum);
        }
    }

    relayStatue = egsRelayStatus(num-1);
    switch(relayStatue)
    {
        case EGS_LOCK_STAUS_OPEN:
        {
            uStrSafeCopy(buf, size, "open");
            break;
        }
        case EGS_LOCK_STAUS_CLOSED:
        {
            uStrSafeCopy(buf, size, "close");
            break;
        }
        default:
        {
            uStrSafeCopy(buf, size, "fail");
            break;
        }
    }
    return OK;
}

/**
 * @brief egs模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t egsMoudleInit()
{
    int32_t doorNum = 0;
    pfmTimePlanProc_t proc;
    imCtiGetCbRegister_t infoCb;
    mqttCbRegistry_t mqttInfo;
    
    doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    if (doorNum <= 0)
    {
        logError(egsMainLogName, "%s: doorNum=[%d] not support door!\n", __FUNCTION__, doorNum);
        return ERROR;
    }
    
    if (TRUE == gEgsInitialized)
    {
        logInfo(egsMainLogName, "egs already init!\n");
        return OK;
    }

    webModuleInitRegister(egsWebModuleInit);/*mmiModuleInit 调用要在 egsMoudleInit 之后*/

    egsConfigInit();
    if (sysInfoGetWiegandOutSupport() == 2)/*in和out复用，需要设置当前模式*/
    {
        if (egsConfigWiegandModeGet() == WIEGAND_MODE_IN)
        {
            egswiegandModeSet(WIEGAND_MODE_IN);
        }
        else
        {
            egswiegandModeSet(WIEGAND_MODE_OUT);
        }
    }

    memset(&gEgsContext, 0, sizeof(egsContext_t));
    gEgsContext.relayOpenedIndex = RELAY_INVALID;
    gEgsContext.alwaysIndex = RELAY_INVALID;
    gEgsContext.healtnCodeCheckStatus = TRUE;

    egsOpenDatabase();

    gEgsMsgQ = msgQCreate(EGS_MSG_NUM_MAX, sizeof(egsMsgInfo_t), MSG_Q_FIFO);

    taskSpawn(EGS_TASK_NAME, EGS_TASK_PRIORITY, 0, EGS_TASK_STACK_SIZE, (FUNCPTR)egsTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    egsCallRegisterToCfm();
    
    imCoreKeyCbRegister(egsInformKey);
    
    uEventCare("EGS_CARD_INFORM", (EVENTPROCESS)egsCardReceivedCb, NULL);

    uEventCare(ID_CARD_EVENT_READ_INFORM, (EVENTPROCESS)egsIdentityReceivedCb, NULL);

    egsUpdateRegister();

    uEventCare(EGS_EVENT_ACTIVE_URI_EVENT, (EVENTPROCESS)egsActiveUriCb, NULL);
    
    //mtAddHttpGetFunc(NULL,EGS_CARD_EXPORT,(FUNCPTR)egsCardHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    //mtAddHttpGetFunc(NULL,EGS_PWD_EXPORT,(FUNCPTR)egsPwdHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    mtAddHttpGetFunc(NULL,ESG_TIME_PROFILE_EXPORT,(FUNCPTR)egsProfileHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    mtAddHttpGetFunc(NULL,ESG_DATA_EXPORT,(FUNCPTR)egsDataHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);

    mtAddHttpGetFunc(NULL,ESG_ACCESS_LOGS_EXPORT,(FUNCPTR)egsAccessLogsHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    
    uEventCare(STORAGE_RESET_EVENT_NAME, egsEventResetPhoneProcess, NULL);

    uEventCare(EGS_HEALTH_CODE_INFO_EVENT, egsHealthCodeEventHandleProcess, NULL);

    uEventCare(EGS_EVENT_RELAY_OPEN_REPORT, (EVENTPROCESS)egsRelayOpenProcessCb, NULL);
    uEventCare(EGS_EVENT_RELAY_CLOSE_REPORT, (EVENTPROCESS)egsRelayCloseProcessCb, NULL);
    uEventCare(EGS_SUMMARY_INFO_DELALL_DB, (EVENTPROCESS)egsSummaryInfoDelAllProcessCb, NULL);
    uEventCare(EGS_SUMMARY_INFO_DEL_FCMS_SOURCE_DB, (EVENTPROCESS)egsSummaryInfoDelSourceFcmsProcessCb, NULL);
    uEventCare(EGS_SUMMARY_INFO_DEL_DEFAULT_PWD_DB, (EVENTPROCESS)egsSummaryInfoDelDefaultPwd, NULL);
    uEventCare(IM_SECURITY_INPUT_TRIGGER, (EVENTPROCESS)egsGetInputTriggerProcessCb, NULL);

    //uEventCare(EGS_SUMMARY_INFO_INIT_DB, (EVENTPROCESS)egsSummaryInfoInitProcessCb, NULL);

    memset(&proc, 0, sizeof(pfmTimePlanProc_t));
    proc.planType = PFM_TIMEPLAN_AUTO_OPEN_DOOR;
    proc.startCb = egsTimePlanOpenStart;
    proc.endCb = egsTimePlanOpenEnd;
    pfmTimePlanFuncRegister(&proc);

    memset(&infoCb, 0, sizeof(imCtiGetCbRegister_t));
    infoCb.egsOpenCb = egsActiveUriProcess;
    infoCb.relayStatusCb = egsRelayStatus;
    infoCb.doorSensorGetCb = egsConfigEnableDoorSensorGet;
    infoCb.sensorStatusCb = egsDoorSensorStatus;
    propImCtiGetRegisterCb(&infoCb);

    memset(&mqttInfo, 0, sizeof(mqttCbRegistry_t));
    mqttInfo.onEgsProfileGetIDByRefId = egsProfileGetIDByRefId;
    mqttInfo.onEgsProfileInfoDelById = egsProfileInfoDelById;
    mqttInfo.onEgsProfileInfoSetById = egsProfileInfoSetById;
    mqttInfo.onEgsProfileInfoAdd = egsProfileInfoAdd;

    mqttInfo.onEgsSummaryGetIDByRefId = egsSummaryGetIDByRefId;
    mqttInfo.onEgsSummaryInfoSetById = egsSummaryInfoSetById;
    mqttInfo.onEgsSummaryInfoDelById = egsSummaryInfoDelById;
    mqttInfo.onEgsSummaryInfoAdd = egsSummaryInfoAdd;
    mqttInfo.onEgsSummaryInfoDelWithConditions = egsSummaryInfoDelWithConditions;

    mqttInfo.onEgsBluetoothInfoGetById = egsBluetoothInfoGetById;
    mqttInfo.onEgsFacePicRemove = egsFacePicRemove;
    mqttInfo.onEgsFacePictureSave = egsFacePictureSave;
    #ifdef __MQTT_SUPPORT__
    mqttSetEgsCbRegister(&mqttInfo);
    #endif

    tr069GetVendorObjFuncRegister(egsTr069SpecificInit);

    cfmNumConvertFuncRegister(egsNumConvert);
    gEgsInitialized = TRUE;
    infoNcRegister("info.io.DoorSensorCheck.$N", egsInfoDoorSensorStatusNumber);
    infoNcRegister("info.io.DoorSensorCheck.$N.Status", egsInfoDoorSensorStatus);
    infoNcRegister("info.io.DoorLook.$N", egsInfoRealyNumber);
    infoNcRegister("info.io.DoorLook.$N.Status", egsInfoRelayStatus);

    doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    if (doorNum > 0)
    {
        // ncRegisterExecElement("rpc.sys.uploadEgsCard", "status_t egsCardUploadByUrl(char *url, char *username, char *password)", egsCardUploadByUrl);
        // ncRegisterExecElement("rpc.sys.uploadEgsPassword", "status_t egsPwdUploadByUrl(char *url, char *username, char *password)", egsPwdUploadByUrl);
        // ncRegisterExecElement("rpc.sys.uploadEgsFaceImage", "status_t egsFaceUploadByUrl(char *url, char *username, char *password)", egsFaceUploadByUrl);      
        ncRegisterExecElement("rpc.sys.uploadEgsTimeProfile", "status_t egsProfileUploadByUrl(char *url, char *username, char *password)", egsProfileUploadByUrl);
        ncRegisterExecElement("rpc.sys.uploadEgsPerson", "status_t egsSummaryUploadByUrl(char *url, char *username, char *password)", egsSummaryUploadByUrl);
    }

    egsApiProductHttpInit();


    logInfo(egsMainLogName, "egs init finished.");
    return OK;
}

/**
 * @brief egs模块的初始化(asr)
 * @param void
 * @param OK/ERROR
 */
status_t egsMoudleInitKeyProcessAsr()
{
    int32_t doorNum = 0;
    pfmTimePlanProc_t proc;
    imCtiGetCbRegister_t infoCb;
    mqttCbRegistry_t mqttInfo;

    doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    if (doorNum <= 0)
    {
        logError(egsMainLogName, "%s: doorNum=[%d] not support door!\n", __FUNCTION__, doorNum);
        return ERROR;
    }
    
    if (TRUE == gEgsInitialized)
    {
        logInfo(egsMainLogName, "egs already init!\n");
        return OK;
    }

    //webModuleInitRegister(egsWebModuleInit);

    egsConfigInit();
    if (sysInfoGetWiegandOutSupport() == 2)/*in和out复用，需要设置当前模式*/
    {
        if (egsConfigWiegandModeGet() == WIEGAND_MODE_IN)
        {
            egswiegandModeSet(WIEGAND_MODE_IN);
        }
        else
        {
            egswiegandModeSet(WIEGAND_MODE_OUT);
        }
    }

    memset(&gEgsContext, 0, sizeof(egsContext_t));
    gEgsContext.relayOpenedIndex = RELAY_INVALID;
    gEgsContext.alwaysIndex = RELAY_INVALID;
    gEgsContext.healtnCodeCheckStatus = TRUE;

    egsOpenDatabase();

    gEgsMsgQ = msgQCreate(EGS_MSG_NUM_MAX, sizeof(egsMsgInfo_t), MSG_Q_FIFO);

    taskSpawn(EGS_TASK_NAME, EGS_TASK_PRIORITY, 0, EGS_TASK_STACK_SIZE, (FUNCPTR)egsTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);

    egsCallRegisterToCfm();
    
    // imCoreKeyCbRegister(egsInformKey);
    
    uEventCare("EGS_CARD_INFORM", (EVENTPROCESS)egsCardReceivedCb, NULL);

    uEventCare(ID_CARD_EVENT_READ_INFORM, (EVENTPROCESS)egsIdentityReceivedCb, NULL);

    egsUpdateRegister();

    uEventCare(EGS_EVENT_ACTIVE_URI_EVENT, (EVENTPROCESS)egsActiveUriCb, NULL);
    
    //mtAddHttpGetFunc(NULL,EGS_CARD_EXPORT,(FUNCPTR)egsCardHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    //mtAddHttpGetFunc(NULL,EGS_PWD_EXPORT,(FUNCPTR)egsPwdHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    mtAddHttpGetFunc(NULL,ESG_TIME_PROFILE_EXPORT,(FUNCPTR)egsProfileHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    mtAddHttpGetFunc(NULL,ESG_DATA_EXPORT,(FUNCPTR)egsDataHttpExport,MT_HTTP_GET_SYNC_SELF_RSP);
    
    uEventCare(STORAGE_RESET_EVENT_NAME, egsEventResetPhoneProcess, NULL);

    uEventCare(EGS_HEALTH_CODE_INFO_EVENT, egsHealthCodeEventHandleProcess, NULL);

    uEventCare(EGS_EVENT_RELAY_OPEN_REPORT, (EVENTPROCESS)egsRelayOpenProcessCb, NULL);
    uEventCare(EGS_EVENT_RELAY_CLOSE_REPORT, (EVENTPROCESS)egsRelayCloseProcessCb, NULL);
    uEventCare(EGS_SUMMARY_INFO_DELALL_DB, (EVENTPROCESS)egsSummaryInfoDelAllProcessCb, NULL);
    uEventCare(EGS_SUMMARY_INFO_DEL_FCMS_SOURCE_DB, (EVENTPROCESS)egsSummaryInfoDelSourceFcmsProcessCb, NULL);
    uEventCare(EGS_SUMMARY_INFO_DEL_DEFAULT_PWD_DB, (EVENTPROCESS)egsSummaryInfoDelDefaultPwd, NULL);
    //uEventCare(EGS_SUMMARY_INFO_INIT_DB, (EVENTPROCESS)egsSummaryInfoInitProcessCb, NULL);
    uEventCare(IM_SECURITY_INPUT_TRIGGER, (EVENTPROCESS)egsGetInputTriggerProcessCb, NULL);

    memset(&mqttInfo, 0, sizeof(mqttCbRegistry_t));
    mqttInfo.onEgsProfileGetIDByRefId = egsProfileGetIDByRefId;
    mqttInfo.onEgsProfileInfoDelById = egsProfileInfoDelById;
    mqttInfo.onEgsProfileInfoSetById = egsProfileInfoSetById;
    mqttInfo.onEgsProfileInfoAdd = egsProfileInfoAdd;

    mqttInfo.onEgsSummaryGetIDByRefId = egsSummaryGetIDByRefId;
    mqttInfo.onEgsSummaryInfoSetById = egsSummaryInfoSetById;
    mqttInfo.onEgsSummaryInfoDelById = egsSummaryInfoDelById;
    mqttInfo.onEgsSummaryInfoAdd = egsSummaryInfoAdd;
    mqttInfo.onEgsSummaryInfoDelWithConditions = egsSummaryInfoDelWithConditions;

    mqttInfo.onEgsBluetoothInfoGetById = egsBluetoothInfoGetById;
    mqttInfo.onEgsFacePicRemove = egsFacePicRemove;
    mqttInfo.onEgsFacePictureSave = egsFacePictureSave;
    #ifdef __MQTT_SUPPORT__
    mqttSetEgsCbRegister(&mqttInfo);
    #endif
    memset(&proc, 0, sizeof(pfmTimePlanProc_t));
    proc.planType = PFM_TIMEPLAN_AUTO_OPEN_DOOR;
    proc.startCb = egsTimePlanOpenStart;
    proc.endCb = egsTimePlanOpenEnd;
    pfmTimePlanFuncRegister(&proc);

    memset(&infoCb, 0, sizeof(imCtiGetCbRegister_t));
    infoCb.egsOpenCb = egsActiveUriProcess;
    infoCb.relayStatusCb = egsRelayStatus;
    infoCb.doorSensorGetCb = egsConfigEnableDoorSensorGet;
    infoCb.sensorStatusCb = egsDoorSensorStatus;
    propImCtiGetRegisterCb(&infoCb);

    tr069GetVendorObjFuncRegister(egsTr069SpecificInit);

    cfmNumConvertFuncRegister(egsNumConvert);
    
    doorNum = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_DOOR_NUMS);
    if (doorNum > 0)
    {
        // ncRegisterExecElement("rpc.sys.uploadEgsCard", "status_t egsCardUploadByUrl(char *url, char *username, char *password)", egsCardUploadByUrl);
        // ncRegisterExecElement("rpc.sys.uploadEgsPassword", "status_t egsPwdUploadByUrl(char *url, char *username, char *password)", egsPwdUploadByUrl);
        // ncRegisterExecElement("rpc.sys.uploadEgsFaceImage", "status_t egsFaceUploadByUrl(char *url, char *username, char *password)", egsFaceUploadByUrl);
        ncRegisterExecElement("rpc.sys.uploadEgsTimeProfile", "status_t egsProfileUploadByUrl(char *url, char *username, char *password)", egsProfileUploadByUrl);
        ncRegisterExecElement("rpc.sys.uploadEgsPerson", "status_t egsSummaryUploadByUrl(char *url, char *username, char *password)", egsSummaryUploadByUrl);
    }

    egsApiProductHttpInit();
    gEgsInitialized = TRUE;
    logInfo(egsMainLogName, "egs init finished.");

    return OK;
}

status_t doorStateInitAsr()
{
    infoNcRegister("info.io.DoorSensorCheck.$N", egsInfoDoorSensorStatusNumber);
    infoNcRegister("info.io.DoorSensorCheck.$N.Status", egsInfoDoorSensorStatus);
    infoNcRegister("info.io.DoorLook.$N", egsInfoRealyNumber);
    infoNcRegister("info.io.DoorLook.$N.Status", egsInfoRelayStatus);
    
    return OK;
}

/**
 * @brief egs模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t egsMoudleUnInit()
{
    if (FALSE == gEgsInitialized)
    {
        logInfo(egsMainLogName, "egs already uninit!\n");
        return OK;
    }

    gEgsInitialized = FALSE;
    logInfo(egsMainLogName, "egs uninit finished!\n");
    
    return OK;
}

