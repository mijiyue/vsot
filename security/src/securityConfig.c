/**
 * @file securityConfig.c
 * @brief security模块配置相关的处理
 * @author Candy 2018-12-05
 */

#include "securityApi.h"
#include "securityConfig.h"
#include "inputConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "coreKeyDefs.h"
#include "uString.h"
#include "dmApi.h"
#include "coreBaseDefs.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define VMD_TRIGGER_VALUE_MAX     104
#define VMD_TRIGGER_RANGE_MAX     180 /*单位cm*/
#define VMD_TRIGGER_RANGE_MIN     10 /*单位cm*/
#define VMD_TRIGGER_DISABLE       0 /*单位cm*/
#define OUTPUT_CONFIG_RING_DURATION_MIN  1   /*单位秒*/
#define OUTPUT_CONFIG_RING_DURATION_MAX  600 /*单位秒*/
#define OUTPUT_CONFIG_VMD_DURATION_MIN  0    /*单位秒*/
#define OUTPUT_CONFIG_VMD_DURATION_MAX  3600 /*单位秒*/
#define OUTPUT_CONFIG_RING_DURATION_DEFAULT  5 /*单位秒*/
#define OUTPUT_CONFIG_RING_DEFAULT  "None"
#define SECURITY_CONFIG_ALARM_MSG_DEFAULT  "Alarm_Info:Description=$model;SIP User=$active_user;Mac=$mac;IP=$ip;port=$trigger,Name=$triggerName"
#define RELAY_LOG_CONFIG_SERVER_INFO       "<8>door$index:$result,$time,$name,$number,$type,$mac"
#define RELAY_LOG_CONFIG_SERVER_ADDR       "0.0.0.0"
#define SECURITY_CONFIG_PASSWD_DEFAULT     "1234"
#define SECURITY_CONFIG_INPUT_ALARM_RING_DURATION_MIN  0   /*单位秒*/
#define SECURITY_CONFIG_INPUT_ALARM_RING_DURATION_MAX  600 /*单位秒*/
#define SECURITY_CONFIG_INPUT_ALARM_RING_DURATION_DEFAULT  5 /*单位秒*/
#define SECURITY_CONFIG_SNAPSHOT_MODE_VALUE_MIN  SECURITY_CONFIG_SNAPSHOT_NONE
#define SECURITY_CONFIG_SNAPSHOT_MODE_VALUE_MAX  SECURITY_CONFIG_SNAPSHOT_ALL_BITS   //三种抓图都开启



// STATIC int32_t gPreVDMConfig = 0;
STATIC imAlarmMode_e gAlarmZoneMode = IM_ALARM_MODE_NONE;

typedef struct 
{
    int32_t enableLogs;
    int32_t enableInputLogs;
    int32_t logsServerType;
    char *logsServerAddr;
    char *logsFormat;
    int32_t enableVmdAlarm;
    int32_t vmdSpaceRange;   /*最短的有效触发间隔距离*/
    int32_t vmdDuration;
    char *vmdAction;   /*触发的动作，可以是NONE, sms, dsskeyN*/
    char *vmdRing;     /**< 铃声名字*/
    int32_t ringDuration;  /**< 报警铃声持续时间，单位秒*/
    char *alarmServer;   /**< 报警的服务器地址*/
    char *dtmfRing;
    char *uriRing;
    char *smsRing;
    char *dsskeyRing;
    char *alarmInfoMsg;
    int32_t relayLogExportEnable;
    int32_t relayLogSeverPort;
    int32_t relayLogSeverType;
    char *relayLogSeverAddr;
    char *relayLogSeverInfo;
    char securityPasswd[PASSWORD_LEN_MAX];
    int32_t relayLogSnapshotEnable;  /*上报抓图模式,第一位控制场景图，第二位控制场景中的人脸图，第三位控制人脸识别图*/
    int32_t inputAlarmRingDuration;   /**< 报警铃声持续时间，单位秒，只针对504 506报警输入*/
    imAlarmMode_e inputAlarmMode;                     /**< 报警模式设置*/
}vSotSecurityConfig_t;


STATIC configErrNo_e securityServerAddrErrorCheckCB(const char *value);
STATIC configErrNo_e securityRingDurationErrorCheckCB(const char *value);
STATIC configErrNo_e securityRingNameErrorCheckCB(const char *value);
STATIC configErrNo_e securityAlarmInfoMsgErrorCheckCB(const char *value);
STATIC configErrNo_e securityVmdMaxErrorCheckCB(const char *value);
STATIC configErrNo_e securityVmdDurationMaxErrorCheckCB(const char *value);
STATIC configErrNo_e securityInputAlarmModeErrorCheckCB(const char *value);

STATIC configErrNo_e securityinputAlarmRingDurationErrorCheckCB(const char *value);
STATIC configErrNo_e securitySnapshotModeErrorCheckCB(const char *value);

STATIC char *securityConfigLogName = "vsot.security.config";

STATIC vSotSecurityConfig_t gSecurityConfig;
STATIC int32_t gSecurityConfDateTotalNum = 1;
STATIC configItem_t gsecurityConfigTable[] = 
{
           /*name                              address                                   type                      length                           level                      error check                    dscp         group id  */
{CONFIG_VSOT_SECURITY_ENABLE_LOGS,      (addr_t)&gSecurityConfig.enableLogs,     CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,                  NULL,          0},
{CONFIG_VSOT_LOGS_SERVER_TYPE,          (addr_t)&gSecurityConfig.logsServerType, CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,                  NULL,          0},    
{CONFIG_VSOT_LOGS_SERVER_ADDR,          (addr_t)&gSecurityConfig.logsServerAddr,  CONFIG_ITEM_DATA_STRING,    SECURITY_SERVER_ADDR_LEN,    CONFIG_ITEM_ACCESS_NORMAL,   securityServerAddrErrorCheckCB,        NULL,          0},
{CONFIG_VSOT_LOGS_SERVER_FORMAT,        (addr_t)&gSecurityConfig.logsFormat,      CONFIG_ITEM_DATA_STRING,    IM_EXTRA_DATA_LEN,           CONFIG_ITEM_ACCESS_NORMAL,                   NULL,                  NULL,          0},
{CONFIG_VSOT_SECURITY_ENABLE_VMD,       (addr_t)&gSecurityConfig.enableVmdAlarm, CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,                  NULL,          0},
{CONFIG_VSOT_SECURITY_VMD_RANGE,        (addr_t)&gSecurityConfig.vmdSpaceRange,  CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,   securityVmdMaxErrorCheckCB,            NULL,          0},
{CONFIG_VSOT_SECURITY_VMD_DURATION,     (addr_t)&gSecurityConfig.vmdDuration,    CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL, securityVmdDurationMaxErrorCheckCB,      NULL,          0},
{CONFIG_VSOT_SECURITY_VMD_ACTION,       (addr_t)&gSecurityConfig.vmdAction,       CONFIG_ITEM_DATA_STRING,    VMD_TRIGGER_VALUE_MAX,       CONFIG_ITEM_ACCESS_NORMAL,                   NULL,                  NULL,          0},
{CONFIG_VSOT_SECURITY_VMD_RING,         (addr_t)&gSecurityConfig.vmdRing,         CONFIG_ITEM_DATA_STRING,    FILE_NAME_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,   securityRingNameErrorCheckCB,          NULL,          0},
{CONFIG_VSOT_SECURITY_RING_DURATION,    (addr_t)&gSecurityConfig.ringDuration,   CONFIG_ITEM_DATA_INT32,             8,                    CONFIG_ITEM_ACCESS_NORMAL,   securityRingDurationErrorCheckCB,      NULL,          0},
{CONFIG_VSOT_SECURITY_ALARM_SERVER,     (addr_t)&gSecurityConfig.alarmServer,     CONFIG_ITEM_DATA_STRING,    SECURITY_SERVER_ADDR_LEN,    CONFIG_ITEM_ACCESS_NORMAL,   securityServerAddrErrorCheckCB,        NULL,          0},
{CONFIG_VSOT_OUTPUT_DTMF_RING,          (addr_t)&gSecurityConfig.dtmfRing,        CONFIG_ITEM_DATA_STRING,    FILE_NAME_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,   securityRingNameErrorCheckCB,          NULL,          0},
{CONFIG_VSOT_OUTPUT_URI_RING,           (addr_t)&gSecurityConfig.uriRing,         CONFIG_ITEM_DATA_STRING,    FILE_NAME_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,   securityRingNameErrorCheckCB,          NULL,          0},
{CONFIG_VSOT_OUTPUT_SMS_RING,           (addr_t)&gSecurityConfig.smsRing,         CONFIG_ITEM_DATA_STRING,    FILE_NAME_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,   securityRingNameErrorCheckCB,          NULL,          0},
{CONFIG_VSOT_OUTPUT_DSSKEY_RING,        (addr_t)&gSecurityConfig.dsskeyRing,      CONFIG_ITEM_DATA_STRING,    FILE_NAME_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,   securityRingNameErrorCheckCB,          NULL,          0},
{CONFIG_VSOT_SECURITY_ALARM_MESSAGE,    (addr_t)&gSecurityConfig.alarmInfoMsg,    CONFIG_ITEM_DATA_STRING,    SECURITY_MSG_CONFIG_LEN,     CONFIG_ITEM_ACCESS_NORMAL,   securityAlarmInfoMsgErrorCheckCB,      NULL,          0},
{CONFIG_VSOT_RELAY_LOG_EXPORT_ENABLE,   (addr_t)&gSecurityConfig.relayLogExportEnable, CONFIG_ITEM_DATA_INT32,       8,                    CONFIG_ITEM_ACCESS_NORMAL,                   NULL,                  NULL,          0},
{CONFIG_VSOT_RELAY_SERVER_PORT,         (addr_t)&gSecurityConfig.relayLogSeverPort,    CONFIG_ITEM_DATA_INT32,       8,                    CONFIG_ITEM_ACCESS_NORMAL,                   NULL,                  NULL,          0},
{CONFIG_VSOT_RELAY_SERVER_ADDR,         (addr_t)&gSecurityConfig.relayLogSeverAddr,     CONFIG_ITEM_DATA_STRING,  FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_RELAY_SERVER_TYPE,         (addr_t)&gSecurityConfig.relayLogSeverType,    CONFIG_ITEM_DATA_INT32,       8,                    CONFIG_ITEM_ACCESS_NORMAL,                   NULL,                  NULL,          0},
{CONFIG_VSOT_RELAY_INFO,                (addr_t)&gSecurityConfig.relayLogSeverInfo,     CONFIG_ITEM_DATA_STRING,  FILE_NAME_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,        securityRingNameErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_RELAY_LOG_SNAPSHOT_ENABLE,(addr_t)&gSecurityConfig.relayLogSnapshotEnable, CONFIG_ITEM_DATA_INT32,      8,                    CONFIG_ITEM_ACCESS_NORMAL,    securitySnapshotModeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_INPUT_ENABLE_INPUT_LOGS,   (addr_t)&gSecurityConfig.enableInputLogs,     CONFIG_ITEM_DATA_INT32,        8,                    CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,                  NULL,          0},
{CONFIG_VSOT_SECURITY_PASSWD,           (addr_t)gSecurityConfig.securityPasswd,        CONFIG_ITEM_DATA_PASSWD, PASSWORD_LEN_MAX,         CONFIG_ITEM_ACCESS_NORMAL,                   NULL,                  NULL,          0},
{CONFIG_VSOT_SECURITY_INPUT_ALARM_RINGTONE,(addr_t)&gSecurityConfig.inputAlarmRingDuration,CONFIG_ITEM_DATA_INT32,   8,                    CONFIG_ITEM_ACCESS_NORMAL,   securityinputAlarmRingDurationErrorCheckCB, NULL,     0},
{CONFIG_VSOT_INPUT_ALARM_MODE,(addr_t)&gSecurityConfig.inputAlarmMode,CONFIG_ITEM_DATA_INT32,   8,                    CONFIG_ITEM_ACCESS_NORMAL,   securityInputAlarmModeErrorCheckCB, NULL,     0},

};

STATIC configErrNo_e securityServerAddrErrorCheckCB(const char *value)
{
    if (strlen(value) >= SECURITY_SERVER_ADDR_LEN)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e securityVmdMaxErrorCheckCB(const char *value)
{
    if (VMD_TRIGGER_DISABLE == atoi(value) ||((atoi(value)>=VMD_TRIGGER_RANGE_MIN) && (atoi(value)<=VMD_TRIGGER_RANGE_MAX)))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e securityVmdDurationMaxErrorCheckCB(const char *value)
{
    if ((atoi(value)>=OUTPUT_CONFIG_VMD_DURATION_MIN) && (atoi(value)<=OUTPUT_CONFIG_VMD_DURATION_MAX))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e securityRingDurationErrorCheckCB(const char *value)
{
    if ((atoi(value)>=OUTPUT_CONFIG_RING_DURATION_MIN) && (atoi(value)<=OUTPUT_CONFIG_RING_DURATION_MAX))
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e securityinputAlarmRingDurationErrorCheckCB(const char *value)
{
    if ((atoi(value)>=SECURITY_CONFIG_INPUT_ALARM_RING_DURATION_MIN) && (atoi(value)<=SECURITY_CONFIG_INPUT_ALARM_RING_DURATION_MAX))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}


STATIC configErrNo_e securityInputAlarmModeErrorCheckCB(const char *value)
{
    if ((atoi(value) >= IM_ALARM_MODE_DISARMED) && (atoi(value) < IM_ALARM_MODE_MAX))
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}


STATIC configErrNo_e securityRingNameErrorCheckCB(const char *value)
{
    if (strlen(value) >= FILE_NAME_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e securityAlarmInfoMsgErrorCheckCB(const char *value)
{
    if (strlen(value) >= SECURITY_MSG_CONFIG_LEN)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e securitySnapshotModeErrorCheckCB(const char *value)
{
    if ((atoi(value)>=SECURITY_CONFIG_SNAPSHOT_MODE_VALUE_MIN) && (atoi(value)<=SECURITY_CONFIG_SNAPSHOT_MODE_VALUE_MAX)) 
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}
STATIC status_t securityConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    // gPreVDMConfig = securityConfigGetEnableVdm();
    gAlarmZoneMode = securityConfigGetInputAlarmMode();
    return OK;
}

STATIC status_t securityConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    int status = 0;
    int enableVdm = 0;
    imAlarmMode_e alarmZoneMode = securityConfigGetInputAlarmMode();

    enableVdm = securityConfigGetEnableVdm();

    // if(enableVdm == gPreVDMConfig)
    // {
    //     //do nothing
    // }
    // else
    // {
    //     dmKeyGenerateJob(KEY_REBOOT);
    // }

    if((alarmZoneMode == gAlarmZoneMode))
    {
        //do nothing
    }
    else
    {
        securityAlarmZoneChangeProcess(alarmZoneMode);
        inputModuleArmedDelayTimeUpdate();
    }

    return OK;
}

STATIC status_t securityConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}


STATIC configGroup_t securityConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)securityConfigGroupModifyCb, 
    (configGroupPreModifyCb)securityConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)securityConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};


STATIC void securityConfigInitByDefault(int32_t groupId)
{
    memset(&gSecurityConfig, 0, sizeof(vSotSecurityConfig_t));
    gSecurityConfig.enableLogs = 0;
    gSecurityConfig.enableInputLogs = 0;
    gSecurityConfig.enableVmdAlarm = FALSE;
    gSecurityConfig.vmdSpaceRange = VMD_TRIGGER_RANGE_MAX;
    gSecurityConfig.vmdDuration = 3;
    gSecurityConfig.relayLogExportEnable = 0;
    gSecurityConfig.relayLogSeverPort = 514;
    gSecurityConfig.relayLogSeverType = 0;
    gSecurityConfig.ringDuration = OUTPUT_CONFIG_RING_DURATION_DEFAULT;

    gSecurityConfig.vmdRing = uStrGetCopy(OUTPUT_CONFIG_RING_DEFAULT);
    gSecurityConfig.uriRing = uStrGetCopy(OUTPUT_CONFIG_RING_DEFAULT);
    gSecurityConfig.smsRing = uStrGetCopy(OUTPUT_CONFIG_RING_DEFAULT);
    gSecurityConfig.dtmfRing = uStrGetCopy(OUTPUT_CONFIG_RING_DEFAULT);
    gSecurityConfig.dsskeyRing = uStrGetCopy(OUTPUT_CONFIG_RING_DEFAULT);
    gSecurityConfig.alarmInfoMsg = uStrGetCopy(SECURITY_CONFIG_ALARM_MSG_DEFAULT);
    gSecurityConfig.relayLogSeverAddr = uStrGetCopy(RELAY_LOG_CONFIG_SERVER_ADDR);
    gSecurityConfig.relayLogSeverInfo = uStrGetCopy(RELAY_LOG_CONFIG_SERVER_INFO);
    gSecurityConfig.relayLogSnapshotEnable = 0;
    gSecurityConfig.inputAlarmRingDuration = SECURITY_CONFIG_INPUT_ALARM_RING_DURATION_DEFAULT;
    gSecurityConfig.inputAlarmMode = IM_ALARM_MODE_NONE;

    uStrSafeCopy(gSecurityConfig.securityPasswd, sizeof(gSecurityConfig.securityPasswd), SECURITY_CONFIG_PASSWD_DEFAULT);

}

STATIC addr_t securityConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotSecurityConfig_t *dataTable;

    dataTable = (vSotSecurityConfig_t *)uMalloc(sizeof(vSotSecurityConfig_t));
    if (dataTable)
    {
        *dataTable = gSecurityConfig;
        dataTable->logsServerAddr = uStrGetCopy(gSecurityConfig.logsServerAddr);
        dataTable->logsFormat = uStrGetCopy(gSecurityConfig.logsFormat);
        dataTable->vmdAction = uStrGetCopy(gSecurityConfig.vmdAction);
        dataTable->vmdRing = uStrGetCopy(gSecurityConfig.vmdRing);
        dataTable->alarmServer = uStrGetCopy(gSecurityConfig.alarmServer);
        dataTable->dtmfRing = uStrGetCopy(gSecurityConfig.dtmfRing);
        dataTable->uriRing = uStrGetCopy(gSecurityConfig.uriRing);
        dataTable->smsRing = uStrGetCopy(gSecurityConfig.smsRing);
        dataTable->dsskeyRing = uStrGetCopy(gSecurityConfig.dsskeyRing);
        dataTable->alarmInfoMsg = uStrGetCopy(gSecurityConfig.alarmInfoMsg);
        dataTable->relayLogSeverAddr = uStrGetCopy(gSecurityConfig.relayLogSeverAddr);
        dataTable->relayLogSeverInfo = uStrGetCopy(gSecurityConfig.relayLogSeverInfo);
    }

    return (addr_t)dataTable;
}

STATIC void securityConfigTableDestroyCb(addr_t dataTable)
{
    vSotSecurityConfig_t *tmp;

    tmp = (vSotSecurityConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->logsServerAddr);
        uFree(tmp->logsFormat);
        uFree(tmp->vmdAction);
        uFree(tmp->vmdRing);
        uFree(tmp->alarmServer);
        uFree(tmp->dtmfRing);
        uFree(tmp->uriRing);
        uFree(tmp->smsRing);
        uFree(tmp->dsskeyRing);
        uFree(tmp->alarmInfoMsg);
        uFree(tmp->relayLogSeverAddr);
        uFree(tmp->relayLogSeverInfo);
        uFree(tmp);
    }
}

status_t securityConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_SECURITY_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_SECURITY_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    
    registry.dataTable = (addr_t)&gSecurityConfig;
    registry.dataTableSize = sizeof(vSotSecurityConfig_t);
    registry.dataTableTotal = &gSecurityConfDateTotalNum;
    registry.itemTable = gsecurityConfigTable;
    registry.itemTotal = sizeof(gsecurityConfigTable)/sizeof(configItem_t);
    registry.groupTable = securityConfigGroupTable;
    registry.groupTotal = sizeof(securityConfigGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = securityConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = securityConfigTableCopyCb;
    registry.dataTableDestoryCb = securityConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(securityConfigLogName, "security config register error!\n");
        return ERROR;
    }

    if (gSecurityConfig.vmdSpaceRange == 1)
    {
        configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, "", CONFIG_VSOT_SECURITY_VMD_RANGE, "180");
        configApply();
    }
    return OK;
}

status_t securityConfigModuleUnInit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, "");
}

char *securityConfigGetServerAddr(char *addr, int32_t addrLen)
{
    if (addr)
    {
        uStrSafeCopy(addr, addrLen, (NULL!=gSecurityConfig.alarmServer) ? gSecurityConfig.alarmServer : "");
    }

    return gSecurityConfig.alarmServer;
}

int32_t securityConfigGetEnableLogs()
{
    return gSecurityConfig.enableLogs;
}

int32_t securityConfigGetInputEnableLogs()
{
    return gSecurityConfig.enableInputLogs;
}

int32_t securityConfigGetRingToneDuration()
{
    return gSecurityConfig.ringDuration;
}

int32_t securityConfigGetInputAlarmRingToneDuration()
{
    return gSecurityConfig.inputAlarmRingDuration;
}

int32_t securityConfigGetInputAlarmMode()
{
    return gSecurityConfig.inputAlarmMode;
}

char *securityConfigGetOutputDtmfRingName(char *ringName, int32_t maxLen)
{
    if (ringName)
    {
        uStrSafeCopy(ringName, maxLen, (NULL!=gSecurityConfig.dtmfRing) ? gSecurityConfig.dtmfRing : "");
    }
    
    return gSecurityConfig.dtmfRing;
}

char *securityConfigGetOutputSmsRingName(char *ringName, int32_t maxLen)
{
    if (ringName)
    {
        uStrSafeCopy(ringName, maxLen, (NULL!=gSecurityConfig.smsRing) ? gSecurityConfig.smsRing : "");
    }
    
    return gSecurityConfig.smsRing;
}


char *securityConfigGetOutputUriRingName(char *ringName, int32_t maxLen)
{
    if (ringName)
    {
        uStrSafeCopy(ringName, maxLen, (NULL!=gSecurityConfig.uriRing) ? gSecurityConfig.uriRing : "");
    }
    
    return gSecurityConfig.uriRing;
}

char *securityConfigGetOutputDsskeyRingName(char *ringName, int32_t maxLen)
{
    if (ringName)
    {
        uStrSafeCopy(ringName, maxLen, (NULL!=gSecurityConfig.dsskeyRing) ? gSecurityConfig.dsskeyRing : "");
    }
    
    return gSecurityConfig.dsskeyRing;
}

char *securityConfigGetAlarmInfoMsg(char *msg, int32_t msgLen)
{
    if (msg)
    {
        uStrSafeCopy(msg, msgLen, (NULL!=gSecurityConfig.alarmInfoMsg) ? gSecurityConfig.alarmInfoMsg : "");
    }

    return gSecurityConfig.alarmInfoMsg;
}

int32_t securityConfigGetEnableVdm()
{
    return gSecurityConfig.enableVmdAlarm;
}

int32_t securityConfigGetVdmDur()
{
    return gSecurityConfig.vmdDuration;
}

int32_t securityConfigCheckVdmActionWithDsskey()
{
    char *ptr = NULL;

    if (NULL == gSecurityConfig.vmdAction || 0 == strlen(gSecurityConfig.vmdAction))
    {
        vSotDebug(securityConfigLogName, "not enable.");
        return -1;
    }
    
    ptr = strstr(gSecurityConfig.vmdAction, "dsskey");
    if (ptr)
    {
        ptr += strlen("dsskey");
        if (NULL != ptr)
        {
            return atoi(ptr);
        }
        else
        {
            return -1;
        }
    }
    else
    {
        return -1;
    }
    
}

bool_t securityConfigCheckVdmActionWithSms()
{
    if (NULL == gSecurityConfig.vmdAction || 0 == strlen(gSecurityConfig.vmdAction))
    {
        vSotDebug(securityConfigLogName, "not enable.");
        return FALSE;
    }

    if (strstr(gSecurityConfig.vmdAction, "sms"))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}

char *securityConfigGetVmdRingName(char *ringName, int32_t maxLen)
{
    if (ringName)
    {
        uStrSafeCopy(ringName, maxLen, (NULL!=gSecurityConfig.vmdRing) ? gSecurityConfig.vmdRing : "");
    }

    return gSecurityConfig.vmdRing;
}

int32_t securityConfigRelayLogExportEnableGet()
{
    return gSecurityConfig.relayLogExportEnable;
}

char* securityConfigRelayLogSeverAddrGet()
{
    return (NULL!=gSecurityConfig.relayLogSeverAddr) ? gSecurityConfig.relayLogSeverAddr : "";
}

int32_t securityConfigRelayLogSeverPortGet()
{
    return gSecurityConfig.relayLogSeverPort;
}

int32_t securityConfigRelayLogSeverTypeGet()
{
    return gSecurityConfig.relayLogSeverType;
}

char* securityConfigRelayLogSeverInfoGet()
{
    return (NULL!=gSecurityConfig.relayLogSeverInfo) ? gSecurityConfig.relayLogSeverInfo : "";
}

int32_t securityConfigIncludeSnapshotEnableGet()
{
    return gSecurityConfig.relayLogSnapshotEnable;
}
