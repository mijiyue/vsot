#include "avRecordConfig.h"
#include "avRecordMain.h"
#include "coreBaseDefs.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "uMem.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define AV_RECORD_ENABLE 1
#define AV_RECORD_DISABLE 0
#define AV_RECORD_PRE_TRIGGER_TIME_DEFAULT 5 /*单位秒*/
#define AV_RECORD_PRE_TRIGGER_TIME_MIN 0 /*单位秒*/
#define AV_RECORD_PRE_TRIGGER_TIME_MAX 30 /*单位秒*/
#define AV_RECORD_TRIGGER_TIME_DEFAULT 10 /*单位秒*/
#define AV_RECORD_TRIGGER_TIME_MIN 5 /*单位秒*/
#define AV_RECORD_TRIGGER_TIME_MAX 60 /*单位秒*/

STATIC configErrNo_e avRecordEnableMaxErrorCheckCB(const char *value);
STATIC configErrNo_e avRecordSaveTypeMaxErrorCheckCB(const char *value);
STATIC configErrNo_e avRecordPreTriggerTimeMaxErrorCheckCB(const char *value);
STATIC configErrNo_e avRecordTriggerTimeMaxErrorCheckCB(const char *value);
STATIC configErrNo_e avRecordFormatMaxErrorCheckCB (const char *value);
STATIC configErrNo_e avRecordFileTypeMaxErrorCheckCB (const char *value);

STATIC char *avRecordConfigLogName = "vsot.avRecord.config";

STATIC bool_t avRecordConfigEnableChanged = FALSE;
STATIC bool_t avRecordConfigServerChanged = FALSE;
STATIC bool_t avRecordConfigFormatChanged = FALSE;
STATIC bool_t avRecordConfigSaveTypeChanged = FALSE;

STATIC avRecordConfig_t gAvRecordConfig;
STATIC int32_t gAvRecordConfDateTotalNum = 1;
STATIC configItem_t gAvRecordConfigTable[] = 
{
           /*name                              address                                   type                      length                           level                      error check                    dscp         group id  */
{CONFIG_AV_RECORD_ENABLE,           (addr_t)&gAvRecordConfig.enable,            CONFIG_ITEM_DATA_INT32,             8,                       CONFIG_ITEM_ACCESS_NORMAL,  avRecordEnableMaxErrorCheckCB,         NULL,          0},
{CONFIG_AV_RECORD_SAVE_TYPE,        (addr_t)&gAvRecordConfig.saveType,          CONFIG_ITEM_DATA_INT32,             8,                       CONFIG_ITEM_ACCESS_NORMAL,  avRecordSaveTypeMaxErrorCheckCB,       NULL,          0},
{CONFIG_AV_RECORD_FORMAT,           (addr_t)&gAvRecordConfig.format,            CONFIG_ITEM_DATA_INT32,             8,                       CONFIG_ITEM_ACCESS_NORMAL,  avRecordFormatMaxErrorCheckCB,         NULL,          0},
{CONFIG_AV_RECORD_FILE_TYPE,        (addr_t)&gAvRecordConfig.recordFileType,    CONFIG_ITEM_DATA_INT32,             8,                       CONFIG_ITEM_ACCESS_NORMAL,  avRecordFileTypeMaxErrorCheckCB,       NULL,          0},
{CONFIG_AV_RECORD_SERVER_URL,       (addr_t)&gAvRecordConfig.serverUrl,         CONFIG_ITEM_DATA_STRING,        URL_LEN_MAX,                 CONFIG_ITEM_ACCESS_NORMAL,           NULL,                         NULL,          0},
{CONFIG_AV_RECORD_SERVER_USER,      (addr_t)&gAvRecordConfig.ServerUser,        CONFIG_ITEM_DATA_STRING,   AV_RECORD_SNAP_USER_PWD_MAX,      CONFIG_ITEM_ACCESS_NORMAL,           NULL,                         NULL,          0},
{CONFIG_AV_RECORD_SERVER_PASSWORD,  (addr_t)&gAvRecordConfig.serverPassword,    CONFIG_ITEM_DATA_STRING,   AV_RECORD_SNAP_USER_PWD_MAX,      CONFIG_ITEM_ACCESS_NORMAL,           NULL,                         NULL,          0},
{CONFIG_AV_RECORD_INPUT_NO,         (addr_t)&gAvRecordConfig.recordInputNo,     CONFIG_ITEM_DATA_STRING,   AV_RECORD_TRIGGER_VALUE_MAX,      CONFIG_ITEM_ACCESS_NORMAL,           NULL,                         NULL,          0},
{CONFIG_AV_RECORD_OUTPUT_NO,        (addr_t)&gAvRecordConfig.recordOutputNo,    CONFIG_ITEM_DATA_STRING,   AV_RECORD_TRIGGER_VALUE_MAX,      CONFIG_ITEM_ACCESS_NORMAL,           NULL,                         NULL,          0},
{CONFIG_AV_RECORD_PERSON_DETECT,    (addr_t)&gAvRecordConfig.recordPersonDetect, CONFIG_ITEM_DATA_INT32,             8,                      CONFIG_ITEM_ACCESS_NORMAL,           NULL,                         NULL,          0},
{CONFIG_AV_RECORD_KEYWORD_NO,       (addr_t)&gAvRecordConfig.recordKeywordNo,   CONFIG_ITEM_DATA_STRING,   AV_RECORD_TRIGGER_VALUE_MAX,      CONFIG_ITEM_ACCESS_NORMAL,           NULL,                         NULL,          0},
{CONFIG_AV_RECORD_CALL_NO,          (addr_t)&gAvRecordConfig.recordCallNo,      CONFIG_ITEM_DATA_STRING,   AV_RECORD_TRIGGER_VALUE_MAX,      CONFIG_ITEM_ACCESS_NORMAL,           NULL,                         NULL,          0},
{CONFIG_AV_RECORD_PRE_TRIGGER_TIME, (addr_t)&gAvRecordConfig.preTriggerTime,    CONFIG_ITEM_DATA_INT32,              8,                      CONFIG_ITEM_ACCESS_NORMAL,  avRecordPreTriggerTimeMaxErrorCheckCB, NULL,          0},
{CONFIG_AV_RECORD_TRIGGER_TIME,     (addr_t)&gAvRecordConfig.triggerTime,       CONFIG_ITEM_DATA_INT32,              8,                      CONFIG_ITEM_ACCESS_NORMAL,  avRecordTriggerTimeMaxErrorCheckCB,    NULL,          0},
};

STATIC configErrNo_e avRecordEnableMaxErrorCheckCB(const char *value)
{
    if (atoi(value) == AV_RECORD_ENABLE || atoi(value) == AV_RECORD_DISABLE)
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e avRecordSaveTypeMaxErrorCheckCB(const char *value)
{
    if (atoi(value) > AV_RECORD_SAVE_TYPE_INVILD && atoi(value) < AV_RECORD_SAVE_TYPE_MAX)
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e avRecordPreTriggerTimeMaxErrorCheckCB(const char *value)
{
    if (atoi(value) >= AV_RECORD_PRE_TRIGGER_TIME_MIN && atoi(value) <= AV_RECORD_PRE_TRIGGER_TIME_MAX)
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}   

STATIC configErrNo_e avRecordTriggerTimeMaxErrorCheckCB(const char *value)
{
    if (atoi(value) >= AV_RECORD_TRIGGER_TIME_MIN && atoi(value) <= AV_RECORD_TRIGGER_TIME_MAX)
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e avRecordFormatMaxErrorCheckCB (const char *value)
{
    if (atoi(value) >= RECORD_AUDIO_AND_VIDEO && atoi(value) <= RECORD_VIDEO)
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e avRecordFileTypeMaxErrorCheckCB (const char *value)
{
    if (atoi(value) >= RECORD_FILE_MKV && atoi(value) <= RECORD_FILE_WAV)
    {
        return CONF_OK;
    }
}

STATIC status_t avRecordConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t avRecordConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    avRecordConfigChangeInfo_t avRecordConfigChangeInfo;

    if (dataTableIndex < 0 || dataTableIndex >= gAvRecordConfDateTotalNum)
    {
        vSotInfo(avRecordConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    /* 这里可以添加一些后处理逻辑，比如重新加载配置等 */
    // if (avRecordConfigEnableChanged || avRecordConfigServerChanged || avRecordConfigFormatChanged || avRecordConfigSaveTypeChanged)
    if (avRecordConfigEnableChanged)
    {
        memset(&avRecordConfigChangeInfo, 0, sizeof(avRecordConfigChangeInfo_t));
        avRecordConfigChangeInfo.avRecordEnableChanged = avRecordConfigEnableChanged;   
        // avRecordConfigChangeInfo.avRecordServerChanged = avRecordConfigServerChanged;
        // avRecordConfigChangeInfo.avRecordFormatChanged = avRecordConfigFormatChanged;
        // avRecordConfigChangeInfo.avRecordSaveTypeChanged = avRecordConfigSaveTypeChanged;

        avRecordConfigChange(&avRecordConfigChangeInfo);
    }
    return OK;
}

STATIC status_t avRecordConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    avRecordConfig_t *group = (avRecordConfig_t *)groupCacheAddr;

    if (dataTableIndex < 0 || dataTableIndex >= gAvRecordConfDateTotalNum)
    {
        vSotInfo(avRecordConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    if (NULL == group)
    {
        vSotInfo(avRecordConfigLogName, "param error!\n");
        return ERROR;
    }

    avRecordConfigEnableChanged = FALSE;
    avRecordConfigServerChanged = FALSE;
    avRecordConfigFormatChanged = FALSE;
    avRecordConfigSaveTypeChanged = FALSE;

    if (group->enable != gAvRecordConfig.enable)
    {
        avRecordConfigEnableChanged = TRUE;
    }

    if (group->format != gAvRecordConfig.format)
    {
        avRecordConfigFormatChanged = TRUE;
    }

    if (group->saveType != gAvRecordConfig.saveType)
    {
        avRecordConfigSaveTypeChanged = TRUE;
    }

    if ((group->serverUrl && gAvRecordConfig.serverUrl && strcmp(group->serverUrl, gAvRecordConfig.serverUrl) != 0)
        || (group->ServerUser && gAvRecordConfig.ServerUser && strcmp(group->ServerUser, gAvRecordConfig.ServerUser) != 0)
        || (group->serverPassword && gAvRecordConfig.serverPassword && strcmp(group->serverPassword, gAvRecordConfig.serverPassword) != 0))
    {
        avRecordConfigServerChanged = TRUE;
    }

    return OK;
}

STATIC configGroup_t avRecordConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)avRecordConfigGroupModifyCb, 
    (configGroupPreModifyCb)avRecordConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)avRecordConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

bool_t avRecordConfigRecordByInputEnable()
{
    if (gAvRecordConfig.recordInputNo && 
        strlen(gAvRecordConfig.recordInputNo) > 0)
    {
        return TRUE; /*启用AV录制并且有输入口触发*/
    }

    return FALSE; /*没有找到匹配的输入口*/
}

bool_t avRecordConfigRecordByOutputEnable()
{
    if (gAvRecordConfig.recordOutputNo && 
        strlen(gAvRecordConfig.recordOutputNo) > 0)
    {
        return TRUE; /*启用AV录制并且有输出口触发*/
    }

    return FALSE; /*没有找到匹配的输出口*/
}

bool_t avRecordConfigRecordByKeywordEnable()
{
    if (gAvRecordConfig.recordKeywordNo && 
        strlen(gAvRecordConfig.recordKeywordNo) > 0)
    {
        return TRUE; /*启用AV录制并且有关键词触发*/
    }

    return FALSE; /*没有找到匹配的关键词*/
}

bool_t avRecordConfigRecordByCallEnable()
{
    if (gAvRecordConfig.recordCallNo && 
        strlen(gAvRecordConfig.recordCallNo) > 0)
    {
        return TRUE; /*启用AV录制并且有通话触发*/
    }

    return FALSE; /*没有找到匹配的通话*/
}

bool_t avRecordConfigRecordByPersonDetectEnable()
{
    if (gAvRecordConfig.recordPersonDetect == AV_RECORD_ENABLE)
    {
        return TRUE; /*启用AV录制并且有人形检测触发*/
    }
    
    return FALSE; /*没有找到匹配的人形检测*/
}

bool_t avRecordConfigCheckByInput(char *inputStr)
{
    if (NULL == inputStr || strlen(inputStr) <= 0)
    {
        vSotDebug(avRecordConfigLogName, "inputStr is NULL.\n");
        return FALSE; /*没有找到匹配的输入口*/
    }
    
    if (NULL == gAvRecordConfig.recordInputNo)
    {
        vSotDebug(avRecordConfigLogName, "gAvRecordConfig is NULL.\n");
        return FALSE; /*没有找到匹配的输入口*/
    }

    if (strstr(gAvRecordConfig.recordInputNo, inputStr) != NULL)
    {
        return TRUE; /*找到匹配的输入口*/
    }

    return FALSE; /*没有找到匹配的输入口*/
}

bool_t avRecordConfigCheckByOutput(char *outputStr)
{
    if (NULL == outputStr || strlen(outputStr) <= 0)
    {
        vSotDebug(avRecordConfigLogName, "outputStr is NULL.\n");
        return FALSE; /*没有找到匹配的输出口*/
    }

    if (NULL == gAvRecordConfig.recordOutputNo)
    {
        vSotDebug(avRecordConfigLogName, "gAvRecordConfig is NULL.\n");
        return FALSE; /*没有找到匹配的输出口*/
    }       
    
    if (strstr(gAvRecordConfig.recordOutputNo, outputStr) != NULL)
    {
        return TRUE; /*找到匹配的输出口*/
    }  
    
    return FALSE; /*没有找到匹配的输出口*/
}

bool_t avRecordConfigCheckByKeyword(char *keywordStr)
{
    if (NULL == keywordStr || strlen(keywordStr) <= 0)
    {
        vSotDebug(avRecordConfigLogName, "keywordStr is NULL.\n");
        return FALSE; /*没有找到匹配的关键词*/
    }
    
    if (gAvRecordConfig.recordKeywordNo == NULL)
    {
        vSotDebug(avRecordConfigLogName, "gAvRecordConfig is NULL.\n");
        return FALSE; /*没有找到匹配的关键词*/
    }
    
    if (strstr(gAvRecordConfig.recordKeywordNo, keywordStr) != NULL)
    {
        return TRUE; /*找到匹配的关键词*/
    }  
    
    return FALSE; /*没有找到匹配的关键词*/
}

bool_t avRecordConfigCheckByCall(char *callStateStr)
{
    if (NULL == callStateStr || strlen(callStateStr) <= 0)
    {
        vSotDebug(avRecordConfigLogName, "callStateStr is NULL.\n");
        return FALSE; /*没有找到匹配的通话*/
    }

    if (gAvRecordConfig.recordCallNo == NULL)
    {
        vSotDebug(avRecordConfigLogName, "gAvRecordConfig is NULL.\n");
        return FALSE; /*没有找到匹配的通话*/
    }
    
    if (strstr(gAvRecordConfig.recordCallNo, callStateStr) != NULL)
    {
        return TRUE; /*找到匹配的通话*/
    }  
    
    return FALSE; /*没有找到匹配的通话*/
}

int32_t avRecordConfigEnableGet()
{
    return gAvRecordConfig.enable;
}

avRecordSaveType_e avRecordConfigSaveTypeGet()
{
    return gAvRecordConfig.saveType;
}

char *avRecordConfigServerUrlGet()
{
    return gAvRecordConfig.serverUrl;
}

char *avRecordConfigServerUserGet()
{
    return gAvRecordConfig.ServerUser;
}

char *avRecordConfigServerPasswordGet()
{
    return gAvRecordConfig.serverPassword;
}

int32_t avRecordConfigPreTriggerTimeGet()
{
    return gAvRecordConfig.preTriggerTime;
}

int32_t avRecordConfigTriggerTimeGet()
{
    return gAvRecordConfig.triggerTime;
}

cfmRecordType_e avRecordConfigFormatGet()
{
    return gAvRecordConfig.format;
}

cfmRecordFileType_e avRecordConfigFileTypeGet()
{
    return gAvRecordConfig.recordFileType;
}

STATIC void avRecordConfigInitByDefault(int32_t groupId)
{
    memset(&gAvRecordConfig, 0, sizeof(avRecordConfig_t));
    gAvRecordConfig.enable = AV_RECORD_DISABLE;
    gAvRecordConfig.saveType = AV_RECDRD_SAVE_TYPE_SDCARD;
    gAvRecordConfig.format = RECORD_AUDIO_AND_VIDEO;
    gAvRecordConfig.recordFileType = RECORD_FILE_MKV;
    gAvRecordConfig.preTriggerTime = AV_RECORD_PRE_TRIGGER_TIME_DEFAULT;
    gAvRecordConfig.triggerTime = AV_RECORD_TRIGGER_TIME_DEFAULT;
    gAvRecordConfig.recordPersonDetect = 0; /*默认不启用人形检测*/
}

STATIC addr_t avRecordConfigTableCopyCb(int32_t groupId, int32_t index)
{
    avRecordConfig_t *dataTable;

    dataTable = (avRecordConfig_t *)uMalloc(sizeof(avRecordConfig_t));
    if (dataTable)
    {
        *dataTable = gAvRecordConfig;
        dataTable->serverUrl = uStrGetCopy(gAvRecordConfig.serverUrl);
        dataTable->ServerUser = uStrGetCopy(gAvRecordConfig.ServerUser);
        dataTable->serverPassword = uStrGetCopy(gAvRecordConfig.serverPassword);
        dataTable->recordInputNo = uStrGetCopy(gAvRecordConfig.recordInputNo);
        dataTable->recordOutputNo = uStrGetCopy(gAvRecordConfig.recordOutputNo);
        dataTable->recordKeywordNo = uStrGetCopy(gAvRecordConfig.recordKeywordNo);
        dataTable->recordCallNo = uStrGetCopy(gAvRecordConfig.recordCallNo);    
    }

    return (addr_t)dataTable;
}

STATIC void avRecordConfigTableDestroyCb(addr_t dataTable)
{
    avRecordConfig_t *tmp;

    tmp = (avRecordConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->serverUrl);
        uFree(tmp->ServerUser);
        uFree(tmp->serverPassword);
        uFree(tmp->recordInputNo);
        uFree(tmp->recordOutputNo);
        uFree(tmp->recordKeywordNo);
        uFree(tmp->recordCallNo);
        uFree(tmp);
    }
}

status_t avRecordConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias; 

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_AV_RECORD_MODE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_AV_RECORD_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_AV_RECORD_MODE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    
    registry.dataTable = (addr_t)&gAvRecordConfig;
    registry.dataTableSize = sizeof(avRecordConfig_t);
    registry.dataTableTotal = &gAvRecordConfDateTotalNum;
    registry.itemTable = gAvRecordConfigTable;
    registry.itemTotal = sizeof(gAvRecordConfigTable)/sizeof(configItem_t);
    registry.groupTable = avRecordConfigGroupTable;
    registry.groupTotal = sizeof(avRecordConfigGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = avRecordConfigInitByDefault;
    registry.dataTableCopyCb = avRecordConfigTableCopyCb;
    registry.dataTableDestoryCb = avRecordConfigTableDestroyCb; 
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(avRecordConfigLogName, "avRecord config register error!\n");
        return ERROR;
    }
    
    return OK;
}

status_t avRecordConfigModuleUninit()
{
    return moduleConfigUnregister(CONFIG_AV_RECORD_MODE, "");
}