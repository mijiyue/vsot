/**
 * @file tamperMain.c
 * @brief tamper模块主处理函数
 * @author Candy 2018-12-05
 */

#include "tamperApi.h"
#include "securityApi.h"
#include "tamperConfig.h"
#include "vSotConfigItem.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"
#include "imUtils.h"
#include "cfmApi.h"
#include "imDeviceApi.h"
#include "imApi.h"
#include "tamperLogsApi.h"
#include "mqttApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct
{
    int32_t tamperStatus;
    bool_t isRing;
    
}imTamperContext_t;

#define IM_SECURITY_TAMPER_URI_PREFIX    "tamper"
#define IM_SECURITY_TAMPER_URI_RESET     "Tamper_Reset"  

STATIC char *tamperLogName = "vsot.tamper.main";
STATIC bool_t gTamperInitialized = FALSE;
STATIC imTamperContext_t gTamperInfo;

STATIC status_t imSecurityTamperTriggerSendSms()
{
    char code[TAMPER_CODE_MAX];
    char number[TAMPER_CODE_MAX];
    int32_t line = 0;

    memset(number, 0, sizeof(number));
    securityConfigGetServerAddr(number, sizeof(number));
    if (0==strlen(number))
    {
        vSotDebug(tamperLogName, "addr not enable\n");
        return OK;
    }

    memset(code, 0, sizeof(code));
    tamperConfigGetTamperCode(code, sizeof(code));
    if (0==strlen(code))
    {
        vSotDebug(tamperLogName, "cmd not enable\n");
        return OK;
    }

    if (-1 == imNumberIsIp(number))
    {
        line = cfmFirstVaildLineGet();
    }
    else
    {
        line = 0;
    }
    
    return imSecuritySmsSendRequest(code, line, number, NULL);
    
}

#ifdef __MQTT_SUPPORT__
STATIC status_t imSecurityTamperTriggerSendMqtt()
{
    mqttAlarmReportInfo_t alarmReportInfo = {0};

    alarmReportInfo.type = MQTT_AlARM_REPORT_TYPE_TAMPER;
    alarmReportInfo.index = 0;
    uStrSafeCopy(alarmReportInfo.desc,sizeof(alarmReportInfo.desc),"TAMPER_STATE_ON");
    alarmReportInfo.alarmTime = time(NULL);
    return mqttClientAlarmReportSend(&alarmReportInfo);
}

STATIC status_t imSecurityTamperResetSendMqtt()
{
    mqttAlarmReportInfo_t alarmReportInfo = {0};

    alarmReportInfo.type = MQTT_AlARM_REPORT_TYPE_TAMPER;
    alarmReportInfo.index = 0;
    uStrSafeCopy(alarmReportInfo.desc,sizeof(alarmReportInfo.desc),"TAMPER_STATE_OFF");
    alarmReportInfo.alarmTime = time(NULL);
    return mqttClientAlarmResetSend(&alarmReportInfo);
}
#endif

STATIC status_t imSecurityTamperTriggerProcess()
{
    char ringName[40];
    char fullPath[40];
    int32_t trigger = 1;
    tamperLogInfo_t logsInfo;

    memset(ringName, 0, sizeof(ringName));
    tamperConfigGetTamperRing(ringName, sizeof(ringName));
    if (TRUE == imSecurityCheckRingNameIsValid(ringName))
    {
        /*start ring*/
        // imRingTonePlay(IM_TONE_TAMPER_TRIGGER, ringName, NULL);
        // imRingTonePlayWithReason(IM_TONE_TAMPER_TRIGGER, ringName, NULL,0,CFM_RING_REASON_TAMPER);
        pfmRingNameCheck(ringName, fullPath);
        cfmPlayRingWithReason(fullPath,0,CFM_RING_REASON_TAMPER);
        gTamperInfo.isRing = TRUE;
    }
    else
    {
        vSotDebug(tamperLogName, "ringName=[%s] not play\n", ringName);
    }
    #ifdef __MQTT_SUPPORT__
    imSecurityTamperTriggerSendMqtt();
    #endif
    imSecurityTamperTriggerSendSms();
    ctiAlarmSendPreventTamperAlarmEvent(TRUE);
    uEventRaise(IM_SECURITY_TAMPER_TRIGGER, (int32_t *)&trigger, sizeof(int32_t));

    if (securityConfigGetEnableLogs())
    {
        memset(&logsInfo, 0, sizeof(tamperLogInfo_t));
        logsInfo.trigger = 1;
        logsInfo.type = 0;
        logsInfo.issuingTime = time(NULL);
        tamperLogsInfoAdd(&logsInfo);
        tamperLogsInfoAddToDB(&logsInfo);
    }
}

STATIC status_t imSecurityTamperResetProcess()
{
    int32_t trigger = 0;

    if (IM_TAMPER_STATE_ON != gTamperInfo.tamperStatus)
    {
        vSotDebug(tamperLogName, "not in tamper\n");
        return OK;
    }
    
    gTamperInfo.tamperStatus = IM_TAMPER_STATE_OFF;

    vSotInfo(tamperLogName, "tamper reset process");

    /*stop ring*/
    if (TRUE==gTamperInfo.isRing)
    {
        // imRingToneStop(IM_TONE_TAMPER_TRIGGER);
        // imRingToneStopWithReason(IM_TONE_TAMPER_TRIGGER,CFM_RING_REASON_TAMPER);
        cfmStopRingWithReason(CFM_RING_REASON_TAMPER);
        gTamperInfo.isRing = FALSE;
    }

    #ifdef __MQTT_SUPPORT__
    imSecurityTamperResetSendMqtt();
    #endif

    ctiAlarmSendPreventTamperAlarmEvent(FALSE);
    /*action url 通知*/
    uEventRaise(IM_SECURITY_TAMPER_TRIGGER, (int32_t *)&trigger, sizeof(int32_t));

    return OK;
}

status_t imSecurityTamperStateChangedProcess(imTamperStatus_e state)
{
    vSotInfo(tamperLogName, "state=[%d]\n", state);
    
    if (state == gTamperInfo.tamperStatus)
    {
        vSotDebug(tamperLogName, "state=[%d] not changed\n", state);
        return OK;
    }
    
    gTamperInfo.tamperStatus = state;

    if (IM_TAMPER_STATE_ON== state)
    {
        imSecurityTamperTriggerProcess();
    }
    else if (IM_TAMPER_STATE_OFF == state)
    {
        imSecurityTamperResetProcess();
    }
    else
    {
        vSotInfo(tamperLogName, "state=[%d] not process\n", state);
    }
    
    return OK;
}

status_t imSecurityTamperResetBySmsProcess(char *message)
{
    if (NULL==message || 0==strlen(message))
    {
        vSotDebug(tamperLogName, "param error");
        return ERROR;
    }
     
    if (tamperConfigGetTamperEnable())
    {
        if (TRUE == tamperConfigCheckTamperReset(message))
        {
            imSecurityTamperResetRequest();
        }
        else
        {
            vSotDebug(tamperLogName, "message=[%s] not process.", message);
        }
    }
    else
    {
        vSotDebug(tamperLogName, "tamper not enable");
    }

    return OK;
    
}

/**
 * @brief 按键,web等模块请求防拆复位
 */
status_t imSecurityTamperResetRequest()
{
    /*stop Tone*/
    return imSecurityTamperResetProcess();
}

status_t imSecurityTamperResetByUriProcess(char *message)
{
    char *ptr = NULL;
    char *pMsg = NULL;
   
    if (NULL==message || 0==strlen(message))
    {
        vSotDebug(tamperLogName, "param error");
        return ERROR;
    }

    ptr = strstr(message, IM_SECURITY_TAMPER_URI_PREFIX);
    if (NULL == ptr)
    {
        vSotInfo(tamperLogName, "message parse error");
        return ERROR;
    }

    pMsg = strchr(ptr, '=');
    if (NULL==pMsg)
    {
        vSotInfo(tamperLogName, "message value parse error");
        return ERROR;
    }
    
    if (TRUE == tamperConfigCheckTamperReset(pMsg+1))
    {
       imSecurityTamperResetProcess();
    }
    else
    {
       vSotDebug(tamperLogName, "message=[%s] not process", pMsg); 
    }
    return OK;
}

status_t imSecurityTamperStateUpdate(imTamperStatus_e state)
{
    gTamperInfo.tamperStatus = state;

    return OK;
}

imTamperStatus_e imSecurityTamperStateGet(void)
{
    return gTamperInfo.tamperStatus;
}

/**
 * @brief tamper模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t tamperModuleInit()
{
    int32_t tamperNums = 0;
    
    if (TRUE == gTamperInitialized)
    {
        vSotDebug(tamperLogName, "tamper already init!\n");
        return OK;
    }
    
    tamperNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_TAMPER);
    if (0 > tamperNums)
    {
        vSotInfo(tamperLogName, "tamper number get error!\n");
        return OK;
    }
    else if (0 == tamperNums)
    {
        vSotInfo(tamperLogName, "no tamper !\n");
        return OK;
    }
    else
    {
        memset(&gTamperInfo, 0, sizeof(imTamperContext_t));
        gTamperInfo.tamperStatus = IM_TAMPER_STATE_OFF;
        
        tamperConfigModuleInit();
        
        tamperLogsOpenDatabase();

        gTamperInitialized = TRUE;

        #ifdef __MQTT_SUPPORT__
        tamperHandleResetCbRegister(imSecurityTamperResetRequest);
        #endif

        vSotDebug(tamperLogName, "tamper init finished.");

        return OK;
    }
    
}

/**
 * @brief tamper模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t tamperModuleUnInit()
{
    if (FALSE == gTamperInitialized)
    {
        vSotDebug(tamperLogName, "tamper already uninit!\n");
        return OK;
    }
    
    tamperConfigModuleUnInit();

    #ifdef __MQTT_SUPPORT__
    tamperHandleResetCbRegister(NULL);
    #endif
    
    gTamperInitialized = FALSE;
    vSotDebug(tamperLogName, "tamper uninit finished!\n");
    
    return OK;
}

