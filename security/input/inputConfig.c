/**
 * @file inputConfig.c
 * @brief input模块配置相关的处理
 * @author Candy 2018-12-04
 */

#include "securityApi.h"
#include "inputApi.h"
#include "inputConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "imDeviceApi.h"
#include "coreBaseDefs.h"
#include "sysInfoApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define INPUT_TRIGGER_VALUE_MAX 100
#define INPUT_TRIGGER_RING_DEFAULT  "None"
#define INPUT_DUATION_DEFAULT  "0.00"
#define IM_INPUT_DURATION_MAX 3600
#define IM_INPUT_DURATION_MIN 0
#define INPUT_DEVICE_NAME_LEN 128
#define INPUT_DEVICE_RESETCODE_LEN 40
#define INPUT_DURATION_LEN_MAX 8
#define INPUT_TRIGGER_RESET_DEFAULT "1234"


typedef struct 
{
    int32_t inputEnable;         /**< 是否启用输入口触发*/
    char *inputDuration;       /**< 输入信号持续时间*/
    imInputStatus_e inputMode;   /**< 输入口触发方式*/
    char *inputAction;   /*触发的动作，可以是NONE, sms, dsskeyN*/
    char *inputRing;     /**< 铃声名字*/
    char *deviceName;     /**< 设备名字*/
    char *resetCode;   /**< 复位码 */
    imInputZoneType_e inputType;    /**< 传感器类型*/
    imAlarmStatus_e inputAlarm;    /**< 报警设置*/
}vSotInputConfig_t;

/**
 * @brief input mode 配置合法性检查
 */
STATIC configErrNo_e inputModeErrorCheckCB(const char *value);
STATIC configErrNo_e inputActionErrorCheckCB(const char *value);
STATIC configErrNo_e inputRingErrorCheckCB(const char *value);
STATIC configErrNo_e inputDurationErrorCheckCB(const char *value);
STATIC configErrNo_e inputNameErrorCheckCB(const char *value);
STATIC configErrNo_e inputResetCodeErrorCheckCB(const char *value);
STATIC configErrNo_e inputAlarmErrorCheckCB(const char *value);
STATIC configErrNo_e inputTypeErrorCheckCB(const char *value);


STATIC char *inputConfigLogName = "vsot.input.config";
STATIC bool_t gInputEnableChanged[INPUT_NUMS_MAX];
STATIC bool_t gInputModeChanged[INPUT_NUMS_MAX];
STATIC bool_t gInputActionChanged[INPUT_NUMS_MAX];

STATIC vSotInputConfig_t gInputConfig[INPUT_NUMS_MAX];
STATIC int32_t gInputConfDateTotalNum = INPUT_NUMS_MAX;
STATIC configItem_t gInputConfigTable[] = 
{
           /*name                              address                                type                       length                         level                    error check                dscp         group id  */
  {CONFIG_VSOT_INPUT_ENABLE,         (addr_t)&gInputConfig[0].inputEnable,     CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,           NULL,          0},
  {CONFIG_VSOT_INPUT_MODE,           (addr_t)&gInputConfig[0].inputMode,       CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   inputModeErrorCheckCB,          NULL,          0},
  {CONFIG_VSOT_INPUT_DURATION,       (addr_t)&gInputConfig[0].inputDuration,   CONFIG_ITEM_DATA_STRING,     INPUT_DURATION_LEN_MAX,      CONFIG_ITEM_ACCESS_NORMAL,   inputDurationErrorCheckCB,      NULL,          0},
  {CONFIG_VSOT_INPUT_ACTION,         (addr_t)&gInputConfig[0].inputAction,     CONFIG_ITEM_DATA_STRING,     INPUT_TRIGGER_VALUE_MAX,     CONFIG_ITEM_ACCESS_NORMAL,   inputActionErrorCheckCB,        NULL,          0},
  {CONFIG_VSOT_INPUT_RING,           (addr_t)&gInputConfig[0].inputRing,       CONFIG_ITEM_DATA_STRING,     FILE_NAME_LEN_MAX,           CONFIG_ITEM_ACCESS_NORMAL,   inputRingErrorCheckCB,          NULL,          0},
  {CONFIG_VSOT_INPUT_DEVICE_NAME,    (addr_t)&gInputConfig[0].deviceName,      CONFIG_ITEM_DATA_STRING,     INPUT_DEVICE_NAME_LEN,       CONFIG_ITEM_ACCESS_NORMAL,   inputNameErrorCheckCB,          NULL,          0},
  {CONFIG_VSOT_INPUT_DEVICE_RES_CODE,(addr_t)&gInputConfig[0].resetCode,       CONFIG_ITEM_DATA_STRING,     INPUT_DEVICE_RESETCODE_LEN,  CONFIG_ITEM_ACCESS_NORMAL,   inputResetCodeErrorCheckCB,     NULL,          0},
  {CONFIG_VSOT_INPUT_DEVICE_ALARM,     (addr_t)&gInputConfig[0].inputAlarm,      CONFIG_ITEM_DATA_INT32,              8,                       CONFIG_ITEM_ACCESS_NORMAL,  inputAlarmErrorCheckCB,         NULL,          0},
  {CONFIG_VSOT_INPUT_DEVICE_ZONE,      (addr_t)&gInputConfig[0].inputType,       CONFIG_ITEM_DATA_INT32,              8,                       CONFIG_ITEM_ACCESS_NORMAL,  inputTypeErrorCheckCB,          NULL,          0},

};

STATIC configErrNo_e inputModeErrorCheckCB(const char *value)
{
    if ((atoi(value)>=IM_INPUT_STATE_LOW) && (atoi(value)<=IM_INPUT_STATE_HIGH))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e inputActionErrorCheckCB(const char *value)
{
    if (strlen(value) >= INPUT_TRIGGER_VALUE_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e inputRingErrorCheckCB(const char *value)
{
    if (strlen(value) >= FILE_NAME_LEN_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}


STATIC configErrNo_e inputDurationErrorCheckCB(const char *value)
{
    double interval = 0;
    char *ptr = NULL;
    char tempValue[INPUT_DURATION_LEN_MAX] = {'\0'};
     
    if (FALSE == uStrIsDigit(value))
    {
        ptr = strchr(value, '.');
        if (NULL == ptr)
        {
            return CONF_EVAL_FORMAT_ERROR;
        }
        uStrnSafeCopy(tempValue, INPUT_DURATION_LEN_MAX, value, ptr-value);
        if (FALSE==uStrIsDigit(tempValue) || FALSE==uStrIsDigit(ptr+1))
        {
            return CONF_EVAL_FORMAT_ERROR;
        }        
        //只支持到小数点后2位
        if (strlen(ptr+1) > 2)
        {
            return CONF_EVAL_FORMAT_ERROR;
        }
    }        
    interval = atof(value);
    if (IM_INPUT_DURATION_MIN > interval || interval > IM_INPUT_DURATION_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e inputNameErrorCheckCB(const char *value)
{
    if (NULL==value || strlen(value) >= INPUT_DEVICE_NAME_LEN)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e inputResetCodeErrorCheckCB(const char *value)
{
    if (NULL==value || strlen(value) >= INPUT_DEVICE_RESETCODE_LEN)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e inputAlarmErrorCheckCB(const char *value)
{
    if ((atoi(value) >= IM_ALARM_DISABLE) && (atoi(value) < IM_ALARM_MAX_SET ))
    {
       return CONF_OK;
    }
   
   return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e inputTypeErrorCheckCB(const char * value)
{
    if ((atoi(value)>=ZONE_TYPE_SMOKE) && (atoi(value)<=ZONE_TYPE_DOOR))
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

imAlarmStatus_e inputConfigGetAlarm(int32_t index)
{
    if (index < 0 || index >= gInputConfDateTotalNum)
    {
        vSotError(inputConfigLogName,"index=%d error.", __FUNCTION__, index);
        return 0;
    }

    return gInputConfig[index].inputAlarm;
}

STATIC status_t inputConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t inputConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    int i = 0;
    char itemName[40];
    char inputList[40];
    imAlarmStatus_e inputAlarmJudge = IM_ALARM_UNAVAILABLE;

    if (dataTableIndex<0 || dataTableIndex>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    memset(itemName, 0, sizeof(itemName));
    memset(inputList, 0, sizeof(inputList));

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, dataTableIndex+1, CONFIG_VSOT_INPUT_DEVICE_ALARM);
    inputAlarmJudge = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName);

    if (inputAlarmJudge < IM_ALARM_MAX_SET || inputAlarmJudge > IM_ALARM_UNAVAILABLE)
    {
        for (i = 0; i < IM_SECURITY_MODE_NUM; i++)
        {
            memset(itemName, 0, sizeof(itemName));
            snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUTMODULE_PREFIX, dataTableIndex, CONFIG_VSOT_INPUTMODULE_ENABLE);
            snprintf(inputList, sizeof(inputList), "%s%d%s", CONFIG_VSOT_INPUTMODULE_LIST, i+1, CONFIG_VSOT_INPUTMODULE_LIST_END);

            if(IM_ALARM_ENABLE == inputAlarmJudge)
            {
                configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, inputList, itemName, "1");
            }
            else if( IM_ALARM_DISABLE == inputAlarmJudge)
            {
                configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, inputList, itemName, "0");
            }
        }
        configApplySave();
    }

    if (TRUE==gInputEnableChanged[dataTableIndex])
    {
        /*原先是关的，现在开了，需要检查是否是输入口触发*/
        if (gInputConfig[dataTableIndex].inputEnable)
        {
            if (0/*gInputConfig[dataTableIndex].inputMode == dmInputStatusGet(dataTableIndex+1)*/)
            {
                /*立即触发*/
            }
            else
            {
                /* do nothing*/
            }
        }
        else
        {
            /*原先是开的，现在关了，不知道要干啥?*/
            /*do nothing 或者 stop ring*/
        }
    }
    if (TRUE == gInputModeChanged[dataTableIndex])
    {
        if (0/*gInputConfig[dataTableIndex].inputMode == dmInputStatusGet(dataTableIndex+1)*/)
        {
            /*立即执行触发动作*/
        }
        else
        {
            /*触发状态，改了触发方式，原先的触发行为要不要复原?*/
            /*do nothing 或者 stop ring*/
        }
    }
    if (TRUE == gInputActionChanged[dataTableIndex])
    {
        if (0/*gInputConfig[dataTableIndex].inputMode == dmInputStatusGet(dataTableIndex+1)*/)
        {
            /*当前是触发状态，重新更新触发行为*/
        }
        else
        {
            /*do nothing*/
        }
    }
    
    return OK;
}

STATIC status_t inputConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    char *inputAction = NULL;
    vSotInputConfig_t *group = (vSotInputConfig_t *)groupCacheAddr;

    if (dataTableIndex<0 || dataTableIndex>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    if (NULL == group)
    {
        vSotInfo(inputConfigLogName, "param error!\n");
        return ERROR;
    }
    
    gInputEnableChanged[dataTableIndex] = FALSE;
    gInputModeChanged[dataTableIndex] = FALSE;
    gInputActionChanged[dataTableIndex] = FALSE;

    inputAction = (group->inputAction != NULL) ? group->inputAction : "";

    if (group->inputEnable != gInputConfig[dataTableIndex].inputEnable)
    {
        gInputEnableChanged[dataTableIndex] = TRUE;
    }
    if (group->inputMode != gInputConfig[dataTableIndex].inputMode)
    {
        gInputModeChanged[dataTableIndex] = TRUE;
    }
    if (NULL!=gInputConfig[dataTableIndex].inputAction && 0!=strcasecmp(inputAction, gInputConfig[dataTableIndex].inputAction))
    {
        gInputActionChanged[dataTableIndex] = TRUE;
    }

    return OK;
}


STATIC configGroup_t inputConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)inputConfigGroupModifyCb, 
    (configGroupPreModifyCb)inputConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)inputConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};


STATIC void inputConfigInitByDefault(int32_t groupId)
{
    int32_t i = 0;
    char inputName[E164_LEN_MAX];

    memset(&gInputConfig, 0, (INPUT_NUMS_MAX*sizeof(vSotInputConfig_t)));
    for (i=0; i<INPUT_NUMS_MAX; i++)
    {
        gInputConfig[i].inputEnable = 1;
        gInputConfig[i].inputAlarm = IM_ALARM_ENABLE;

        gInputConfig[i].inputDuration = uStrGetCopy(INPUT_DUATION_DEFAULT);
        gInputConfig[i].inputRing = uStrGetCopy(INPUT_TRIGGER_RING_DEFAULT);
        gInputConfig[i].resetCode = uStrGetCopy(INPUT_TRIGGER_RESET_DEFAULT);

        memset(inputName, 0, sizeof(inputName));
        if (i < sysInfoGetInputNums() - sysInfoGetAlarmInputNums())
        {
            snprintf(inputName, sizeof(inputName), "Input%d", i + 1);
        }
        else
        {
            snprintf(inputName, sizeof(inputName), "Alarm Input%d", i + 1 - (sysInfoGetInputNums() - sysInfoGetAlarmInputNums()));
        }
        gInputConfig[i].deviceName = uStrGetCopy(inputName);
    }

    memset(gInputEnableChanged, 0, sizeof(gInputEnableChanged));
    memset(gInputModeChanged, 0, sizeof(gInputModeChanged));
    memset(gInputActionChanged, 0, sizeof(gInputActionChanged));
}

STATIC addr_t inputConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotInputConfig_t *dataTable = NULL;

    if (index>=0 && index<INPUT_NUMS_MAX)
    {
        dataTable = (vSotInputConfig_t *)uMalloc(sizeof(vSotInputConfig_t));
        if (NULL != dataTable)
        {
            *dataTable = gInputConfig[index];
            dataTable->inputAction = uStrGetCopy(gInputConfig[index].inputAction);
            dataTable->inputRing = uStrGetCopy(gInputConfig[index].inputRing);
            dataTable->deviceName = uStrGetCopy(gInputConfig[index].deviceName);
            dataTable->resetCode = uStrGetCopy(gInputConfig[index].resetCode); 
            dataTable->inputDuration = uStrGetCopy(gInputConfig[index].inputDuration); 
        }
    }

    return (addr_t)dataTable;
}

STATIC void inputConfigTableDestroyCb(addr_t dataTable)
{
    vSotInputConfig_t *tmp;

    tmp = (vSotInputConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->inputAction);
        uFree(tmp->inputRing);
        uFree(tmp->deviceName);
        uFree(tmp->resetCode);
        uFree(tmp->inputDuration);
        uFree(tmp);
    }
}

status_t inputConfigModuleInit(int32_t nums)
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    gInputConfDateTotalNum = nums;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_INPUT_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_INPUT_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_INPUT_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), CONFIG_VSOT_INPUT_PREFIX);

    registry.dataTable = (addr_t)&gInputConfig[0];
    registry.dataTableSize = sizeof(vSotInputConfig_t);
    registry.dataTableTotal = &gInputConfDateTotalNum;
    registry.itemTable = gInputConfigTable;
    registry.itemTotal = sizeof(gInputConfigTable)/sizeof(configItem_t);
    registry.groupTable = &inputConfigGroupTable[0];
    registry.groupTotal = sizeof(inputConfigGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = inputConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = inputConfigTableCopyCb;
    registry.dataTableDestoryCb = inputConfigTableDestroyCb;
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(inputConfigLogName, "input config register error!\n");
        return ERROR;
    }
	
    return OK;
}

status_t inputConfigModuleUnInit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST);
}

int32_t inputConfigGetInputNums()
{
    return gInputConfDateTotalNum;
}

int32_t inputConfigGetInputEnable(int32_t index)
{
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return 0;
    }
    
    return gInputConfig[index].inputEnable;
}

imInputStatus_e inputConfigGetInputTriggerMode(int32_t index)
{
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return 0;
    }
    
    return gInputConfig[index].inputMode;
}

/**
 * @brief 判断input是否转义成dsskey键
 * @return 返回dsskey的编号
 */
int32_t inputConfigCheckInputActionWithDsskey(int32_t index)
{
    char *ptr = NULL;
    
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return -1;
    }
    
    if (NULL == gInputConfig[index].inputAction || 0 == strlen(gInputConfig[index].inputAction))
    {
        vSotDebug(inputConfigLogName, "index=[%d] not enable.", index);
        return -1;
    }
    
    ptr = strstr(gInputConfig[index].inputAction, "dsskey");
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

bool_t inputConfigCheckInputActionWithSms(int32_t index)
{
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return FALSE;
    }
    
    if (NULL == gInputConfig[index].inputAction || 0 == strlen(gInputConfig[index].inputAction))
    {
        vSotDebug(inputConfigLogName, "index=[%d] not enable.", index);
        return FALSE;
    }

    uStrStripCrlf(gInputConfig[index].inputAction);
    if (0==strncasecmp(gInputConfig[index].inputAction, "sms", strlen("sms")))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

int32_t inputConfigCheckInputActionWithSwitchkey(int32_t index)
{
    char *ptr = NULL;
    
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return -1;
    }
    
    if (NULL == gInputConfig[index].inputAction || 0 == strlen(gInputConfig[index].inputAction))
    {
        vSotDebug(inputConfigLogName, "index=[%d] not enable.", index);
        return -1;
    }
    
    ptr = strstr(gInputConfig[index].inputAction, "switch");
    if (ptr)
    {
        ptr += strlen("switch");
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

int32_t inputConfigCheckInputActionWithDoorSensorkey(int32_t index)
{
    char *ptr = NULL;
    
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return -1;
    }
    
    if (NULL == gInputConfig[index].inputAction || 0 == strlen(gInputConfig[index].inputAction))
    {
        vSotDebug(inputConfigLogName, "index=[%d] not enable.", index);
        return -1;
    }
    
    ptr = strstr(gInputConfig[index].inputAction, "sensor");
    if (ptr)
    {
        ptr += strlen("sensor");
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

char *inputConfigGetInputRingName(int32_t index, char *name, int32_t maxLen)
{
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return NULL;
    }

    if (name)
    {
        uStrSafeCopy(name, maxLen, (NULL!=gInputConfig[index].inputRing) ? gInputConfig[index].inputRing : "");
    }
    
    return gInputConfig[index].inputRing;
}

int32_t inputConfigGetInputDuration(int32_t index)
{
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        vSotInfo(inputConfigLogName, "index=[%d] error.", index);
        return 0;
    }
    return (atof(gInputConfig[index].inputDuration))*1000;
}

char *inputConfigGetInputDeviceName(int32_t index, char *name, int32_t maxLen)
{
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        logInfo(inputConfigLogName, "index=[%d] error.", index);
        return NULL;
    }

    if (name)
    {
        uStrSafeCopy(name, maxLen, (NULL!=gInputConfig[index].deviceName) ? gInputConfig[index].deviceName : "");
    }
    
    return gInputConfig[index].deviceName;
}

char *inputConfigGetInputResetCode(int32_t index, char *resetCode, int32_t maxLen)
{
    if (index<0 || index>=gInputConfDateTotalNum)
    {
        logInfo(inputConfigLogName, "index=[%d] error.", index);
        return NULL;
    }

    if (resetCode)
    {
        uStrSafeCopy(resetCode, maxLen, (NULL!=gInputConfig[index].resetCode) ? gInputConfig[index].resetCode : "");
    }
    
    return gInputConfig[index].resetCode;
}

imInputZoneType_e inputZoneConfigGetInputZoneType(int32_t index)
{
    if (index < 0 || index >= gInputConfDateTotalNum)
    {
        vSotError(inputConfigLogName,"%s: index = [%d] error.", __FUNCTION__, index);
        return 0;
    }

    return gInputConfig[index].inputType;
}

