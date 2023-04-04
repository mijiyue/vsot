/**
 * @file mqttWeb.c
 *
 * @brief mqtt 模块网页接口
 *
 * @author ying.chen 2023-3-13
 */

#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "mqttConfig.h"
#include "rc_options.h"
#include "rc_environ.h"
#include "rc_database.h"
#include "rcw_post.h"
#include "webUnit.h"
#include "configItemDefine.h"
#include "ulist.h"
#include "vSotBaseDefs.h"
#include "pfmRing.h"
#include "storageApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *mqttWebLogName = "mqtt.web";
STATIC int32_t gWebCurrentTopicIndex = 0;
STATIC int32_t gWebMqqttAlarmRingIndex = 0;

void mqttTopicNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t num = 0;
    
    sprintf((char *)pOutputBuf, "%d", MQTT_TOPIC_NUMS_MAX);
}

void mqttTopicIndexInit()
{
    gWebCurrentTopicIndex = 0;
}

void mqttTopicIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", (gWebCurrentTopicIndex+1));
}

void mqttTopicIndexPlus()
{
    gWebCurrentTopicIndex++;
}

void mqttEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (mqttConfigEnableGet())
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }
}

RLSTATUS mqttEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_ENABLE, "1");
    }
    else
    {
        configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_ENABLE, "0");
    }
    return OK;
}

void mqttClientStateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf((char *)pOutputBuf, "%d", mqttClientStateGet());
}

void mqttServerRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%s", mqttConfigServerAddrGet(NULL, 0));
}

RLSTATUS mqttServerWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_SERVER, pInputBuf);
    return OK;
}


void mqttServerTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == mqttConfigServerTypeGet())
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}

RLSTATUS mqttServerTypeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_TYPE, pInputBuf);
    
    return OK;
}

void mqttServerUserRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%s", mqttConfigServerUserGet(NULL, 0));
}

RLSTATUS mqttServerUserWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_USER, pInputBuf);
    
    return OK;
}

void mqttServerPwdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%s", mqttConfigServerPwdGet(NULL, 0));
}

RLSTATUS mqttServerPwdWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_PWD, pInputBuf);
    
    return OK;
}

void mqttServerPortRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%d", mqttConfigServerPortGet(NULL, 0));
}

RLSTATUS mqttServerPortWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_PORT, pInputBuf);
    
    return OK;
}

void mqttServerIntervalRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%d", mqttConfigIntervalGet(NULL, 0));
}

RLSTATUS mqttServerIntervalWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_INTERVAL, pInputBuf);
    
    return OK;
}


void mqttTopicNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%s", mqttTopicConfigNameGet(gWebCurrentTopicIndex, NULL, 0));
}

RLSTATUS mqttTopicNameWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_MQTT_TOPIC_PREFIX, index, CONFIG_MQTT_TOPIC_NAME);
    configItemValueSet(CONFIG_MQTT_MODULE, CONFIG_MQTT_TOPIC_LIST, itemName, (char *)pInputBuf);

    return OK;
}

void mqttTopicFilterRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%s", mqttTopicConfigFilterGet(gWebCurrentTopicIndex, NULL, 0));
}

RLSTATUS mqttTopicFilterWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_MQTT_TOPIC_PREFIX, index, CONFIG_MQTT_TOPIC_FILTER);
    configItemValueSet(CONFIG_MQTT_MODULE, CONFIG_MQTT_TOPIC_LIST, itemName, (char *)pInputBuf);

    return OK;
}

void mqttTopicQosRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sbyte4 receivedOption;
    char pTempString[40];

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = ATOI(pTempString);
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == mqttTopicConfigQosGet(gWebCurrentTopicIndex))
            STRCPY((sbyte *)pOutputBuf, kVD_SelectedString);
    }
}


RLSTATUS mqttTopicQosWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_MQTT_TOPIC_PREFIX, index, CONFIG_MQTT_TOPIC_QOS);
    configItemValueSet(CONFIG_MQTT_MODULE, CONFIG_MQTT_TOPIC_LIST, itemName, (char *)pInputBuf);

    return OK;
}

void mqttTopicAlarmMsgRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%s", mqttTopicConfigAlarmMsgGet(gWebCurrentTopicIndex, NULL, 0));
}

RLSTATUS mqttTopicAlarmMsgWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_MQTT_TOPIC_PREFIX, index, CONFIG_MQTT_TOPIC_ALARM_MSG);
    configItemValueSet(CONFIG_MQTT_MODULE, CONFIG_MQTT_TOPIC_LIST, itemName, (char *)pInputBuf);

    return OK;
}

void mqttTopicResetMsgRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf, "%s", mqttTopicConfigResetMsgGet(gWebCurrentTopicIndex, NULL, 0));
}

RLSTATUS mqttTopicResetMsgWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    sbyte pTempString[32];
    int32_t index = 1;
    char itemName[40];

    memset(pTempString, 0, sizeof(pTempString));
    memset(itemName, 0, sizeof(itemName));
    
    if ( OK == WCTOOLS_RetrieveArgument ( pArgs, 0, pTempString, 32))
    {
        index = atoi( pTempString );
    }
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_MQTT_TOPIC_PREFIX, index, CONFIG_MQTT_TOPIC_RESET_MSG);
    configItemValueSet(CONFIG_MQTT_MODULE, CONFIG_MQTT_TOPIC_LIST, itemName, (char *)pInputBuf);

    return OK;
}


void mqttAlarmRingTabInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gWebMqqttAlarmRingIndex = 0;
}

void mqttAlarmRingNumberRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    ulist_t *fileList = NULL;
    int32_t num = 0;
    
    fileList = pfmRingListGet();
    if (fileList)
    {
        num = uListSize(fileList);
        if (0 <= num)
        {
            sprintf((char *)pOutputBuf, "%d", num);
        }
        else
        {
            vSotInfo(mqttWebLogName, "%s:get ring number falied!\n", __FUNCTION__);
            sprintf((char *)pOutputBuf, "%d", 0);
            return;
        }
    }
    else
    {
        vSotInfo(mqttWebLogName, "%s:get ring filelist falied!\n", __FUNCTION__);
        return;
    }
}

RLSTATUS mqttAlarmRingTypeSelectWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_ALARM_RING, pInputBuf);
    return OK;
}

void mqttAlarmRingTypeSelectRead( environment *pEnv, void *pOutputBuf, void *pObject, char *pArgs )
{
    char *fileName = NULL;
    char temp[FILE_NAME_LEN_MAX];
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    memset(temp, 0, sizeof(temp));
    mqttConfigAlarmRingGet(temp, FILE_NAME_LEN_MAX);
        
    fileName = uListGet(fileList, gWebMqqttAlarmRingIndex);
    if(fileName)
    {
        if (0 == strcmp(fileName, temp))
        {
            snprintf((char *)pOutputBuf, kMagicMarkupBufferSize, "%s", kVD_SelectedString);
        }
        else
        {
            *((sbyte *)pOutputBuf) = '\0';
        }
    }
    else
    {
        vSotInfo(mqttWebLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }   
}

void mqttAlarmRingNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *fileName = NULL;
    ulist_t *fileList = NULL;

    fileList = pfmRingListGet();
    
    fileName = uListGet(fileList, gWebMqqttAlarmRingIndex);
    
    if (fileName)
    {
        sprintf((char *)pOutputBuf, "%s", fileName);
    }
    else
    {
        vSotInfo(mqttWebLogName, "%s:get ring name falied!\n", __FUNCTION__);
    }   
}
void mqttAlarmRingIndexPlus()
{
    gWebMqqttAlarmRingIndex++;
}

void mqttLogsEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if (mqttConfigLogsEnableGet())
    {
        sprintf((char *)pOutputBuf, "%s", kVD_CheckBoxChecked);
    }
    else
    {
        sprintf((char *)pOutputBuf, "%s", "\0");
    }
}

RLSTATUS mqttLogsEnableWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    int8_t pValue[8];
    memset(pValue, 0, sizeof(pValue));

    if (0 == STRCMP((sbyte *)pInputBuf, kVD_CheckBoxOn))
    {
        sprintf(pValue, "%s", "1");
    }
    else
    {
        sprintf(pValue, "%s", "0");
    }

    configItemValueSet(CONFIG_MQTT_MODULE, NULL, CONFIG_MQTT_LOGS_ENABLE, pValue);

    return OK;
}


RLSTATUS mqttDefaultLoadWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    return OK;
}

RLSTATUS mqttDefaultDeleteAllWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    char value[40];

    if (strcmp(pInputBuf, "MqttLogDelete")==0)
    {
        mqttLogsInfoDelAll();
    }

    return OK;
}

/************************************************ MQTT Log ************************************/

#define MQTT_LOG_PER_PAGE_NUM    10
STATIC int32_t gMqttLogCurPageIndex = 1;
STATIC int32_t gMqttLogMaxPageIndex = 1;
STATIC int32_t gMqttLogTotalNumber = 0;
STATIC sDbResult_t *gWebMqttLogSearchResult = NULL;

static void mqttLogRefresh()
{
    sDbResult_t *result;
    int32_t offset = 0;

    if (gWebMqttLogSearchResult)
    {
        mqttLogsSearchResultFree(gWebMqttLogSearchResult);
        gWebMqttLogSearchResult = NULL;
    }
    
    offset = (gMqttLogCurPageIndex-1)*MQTT_LOG_PER_PAGE_NUM;
    result = mqttLogsInfoSearch(SORT_DESC, MQTT_LOG_PER_PAGE_NUM, offset);
    if (result == NULL)
    {
        logWarn(mqttWebLogName, "log search falied!\n");
        return ;
    }
    gWebMqttLogSearchResult = result;
}

void mqttLogInit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    gMqttLogTotalNumber = mqttLogsListTotalGet();
    if (gMqttLogTotalNumber > 0)
    {
        if (gMqttLogTotalNumber%MQTT_LOG_PER_PAGE_NUM == 0)
        {
            gMqttLogMaxPageIndex = gMqttLogTotalNumber/MQTT_LOG_PER_PAGE_NUM;
        }
        else
        {
            gMqttLogMaxPageIndex = (gMqttLogTotalNumber/MQTT_LOG_PER_PAGE_NUM)+1;
        }
    }
    else
    {
        gMqttLogMaxPageIndex = 1;
    }

    if (gMqttLogCurPageIndex > gMqttLogMaxPageIndex)
    {
        gMqttLogCurPageIndex = 1;
    }

    mqttLogRefresh();
    
}


void mqttLogTotalNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gMqttLogTotalNumber);
}

void mqttLogPageNumRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gMqttLogMaxPageIndex);
}

void mqttLogPageIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",gMqttLogCurPageIndex);
}

RLSTATUS mqttLogPageIndexWrite(environment *pEnv,void *pObject,  void *pInputBuf, sbyte *pArgs)
{
    gMqttLogCurPageIndex = atoi(pInputBuf);
    return OK;
}

extern void mqttLogTabLen(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int logNumber;

    if (gMqttLogTotalNumber > MQTT_LOG_PER_PAGE_NUM)
    {
        if ((gMqttLogTotalNumber-(gMqttLogCurPageIndex-1)*MQTT_LOG_PER_PAGE_NUM) < MQTT_LOG_PER_PAGE_NUM)
        {
            logNumber = (gMqttLogTotalNumber-(gMqttLogCurPageIndex-1)*MQTT_LOG_PER_PAGE_NUM);
        }
        else
        {
            logNumber = MQTT_LOG_PER_PAGE_NUM;
        }

    }
    else
    {
        logNumber = gMqttLogTotalNumber;
    }
    sprintf(pOutputBuf,"%d",logNumber);
    
}


extern void mqttLogIndexRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int num;

    num = (gMqttLogCurPageIndex-1)*MQTT_LOG_PER_PAGE_NUM+index;
    sprintf(pOutputBuf, "%d", num);
}

extern void mqttLogTimeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    char timeStr[80];
    int32_t i;

    if(gWebMqttLogSearchResult==NULL || index > gWebMqttLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebMqttLogSearchResult->column);
    imTimetoStr(timeStr, atoi(gWebMqttLogSearchResult->result[i+4]), 80);
    sprintf(pOutputBuf, "%s", timeStr);
}

extern void mqttLogNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebMqttLogSearchResult==NULL || index > gWebMqttLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebMqttLogSearchResult->column);
    sprintf(pOutputBuf, "%s", gWebMqttLogSearchResult->result[i+1]);
}

extern void mqttLogDataRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    int32_t index = MACRO_GetIndexEx(pEnv,0,pArgs);
    int32_t i;

    if(gWebMqttLogSearchResult==NULL || index > gWebMqttLogSearchResult->row)
    {
        return;
    }

    i = index*(gWebMqttLogSearchResult->column);
    sprintf(pOutputBuf, "%s", gWebMqttLogSearchResult->result[i+2]);
}

status_t mqttWebModuleInit()
{   
    printf("->  %s ========================================\n", __FUNCTION__);
    DB_CreateEntry("mqttDefaultLoad", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, mqttDefaultLoadWrite, NULL, 0);
    DB_CreateEntry("mqttDefaultDeleteAll", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, mqttDefaultDeleteAllWrite, NULL, 0);
    DB_CreateEntry("MQTT_LogInit_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttLogInit, NULL, NULL, 0);
    DB_CreateEntry("MQTT_LogCount_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttLogTotalNumRead, NULL, NULL, 0);
    DB_CreateEntry("MQTT_LogPageNum_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttLogPageNumRead, NULL, NULL, 0);
    DB_CreateEntry("MQTT_LogPageIndex", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttLogPageIndexRead, mqttLogPageIndexWrite, NULL, 0);
    DB_CreateEntry("MQTT_LogTabLen_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, mqttLogTabLen, NULL, NULL, 0);
    DB_CreateEntry("MQTT_LogIndex_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, mqttLogIndexRead, NULL, NULL, 0);
    DB_CreateEntry("MQTT_LogTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, mqttLogTimeRead, NULL, NULL, 0);
    DB_CreateEntry("MQTT_LogName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, mqttLogNameRead, NULL, NULL, 0);
    DB_CreateEntry("MQTT_LogData_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, mqttLogDataRead, NULL, NULL, 0);
    
    DB_CreateEntry("MQTT_EN_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttEnableRead, mqttEnableWrite, NULL, 0);
    DB_CreateEntry("MQTT_CLIENT_STATE_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttClientStateRead, NULL, NULL, 0);
    DB_CreateEntry("MQTT_LOGS_EN_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttLogsEnableRead, mqttLogsEnableWrite, NULL, 0);
    DB_CreateEntry("MQTT_SERVER_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttServerRead, mqttServerWrite, NULL, 0);
    DB_CreateEntry("MQTT_SERVER_TYPE_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttServerTypeRead, mqttServerTypeWrite, NULL, 0);
    DB_CreateEntry("MQTT_PORT_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttServerPortRead, mqttServerPortWrite, NULL, 0);
    DB_CreateEntry("MQTT_USER_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttServerUserRead, mqttServerUserWrite, NULL, 0);
    DB_CreateEntry("MQTT_PWD_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttServerPwdRead, mqttServerPwdWrite, NULL, 0);
    DB_CreateEntry("MQTT_INTERVAL_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttServerIntervalRead, mqttServerIntervalWrite, NULL, 0);

    DB_CreateEntry("MQTT_AlarmRingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, mqttAlarmRingTabInit, NULL, NULL, 0);
    DB_CreateEntry("MQTT_AlarmRingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, mqttAlarmRingNumberRead, NULL, NULL, 0);
    DB_CreateEntry("MQTT_AlarmRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, mqttAlarmRingTypeSelectRead, mqttAlarmRingTypeSelectWrite, NULL, 0);
    DB_CreateEntry("MQTT_AlarmRingName_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, mqttAlarmRingNameRead, NULL, NULL, 0);
    DB_CreateEntry("MQTT_AlarmRingIndexPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL,  mqttAlarmRingIndexPlus, NULL, NULL, 0);

    DB_CreateEntry("MQTT_TOPIC_TabInit", NULL, kDTstring, kReadAccess, 0, 0, NULL, mqttTopicIndexInit, NULL, NULL, 0);
    DB_CreateEntry("MQTT_TOPOC_Num_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, mqttTopicNumsRead, NULL, NULL, 0);
    DB_CreateEntry("MQTT_TOPIC_TabIndexPlusPlus", NULL, kDTstring, kReadAccess, 0, 0, NULL, mqttTopicIndexPlus, NULL, NULL, 0);
    DB_CreateEntry("MQTT_TOPIC_IndexShow", NULL, kDTstring, kReadAccess, 0, 0, NULL, mqttTopicIndexRead, NULL, NULL, 0);
    DB_CreateEntry("MQTT_TOPIC_Name", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttTopicNameRead, mqttTopicNameWrite, NULL, 0);
    DB_CreateEntry("MQTT_TOPIC_FILTER", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttTopicFilterRead, mqttTopicFilterWrite, NULL, 0);
    DB_CreateEntry("MQTT_TOPIC_QOS", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttTopicQosRead, mqttTopicQosWrite, NULL, 0);  
    DB_CreateEntry("MQTT_TOPIC_ALARM", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttTopicAlarmMsgRead, mqttTopicAlarmMsgWrite, NULL, 0);
    DB_CreateEntry("MQTT_TOPIC_RESET", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, mqttTopicResetMsgRead, mqttTopicResetMsgWrite, NULL, 0);
    return OK;
}

