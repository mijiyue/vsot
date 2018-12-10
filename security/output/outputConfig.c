/**
 * @file outputConfig.c
 * @brief output模块配置相关的处理
 * @author Candy 2018-12-05
 */

#include "securityApi.h"
#include "outputApi.h"
#include "outputConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "dmApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>


#define OUTPUT_CONFIG_DURATION_MIN  1   /*单位秒*/
#define OUTPUT_CONFIG_DURATION_MAX  600 /*单位秒*/
#define OUTPUT_CONFIG_DURATION_DEFAULT  5 /*单位秒*/
#define OUTPUT_TRIGGER_RING_DEFAULT  "default"
#define OUTPUT_TRIGGER_SMS_CODE_DEFAULT   "OUT1_SOS"
#define OUTPUT_TRIGGER_SMS_RESET_DEFAULT  "OUT1_CLR"
#define OUTPUT_TRIGGER_DTMF_CODE_DEFAULT  "1234"
#define OUTPUT_TRIGGER_DTMF_RESET_DEFAULT "4321"

typedef struct 
{
    int32_t outputEnable;       /**< 是否启用输出口触发*/
    dmOutputStatus_e outputState;  /**< 输出口默认状态*/
    int32_t outputDuration;     /**< 输出口状态变化持续时间*/
    int32_t dtmfEnable;         /**< 是否启用DTMF触发*/
    int32_t uriEnable;          /**< 是否启用Active URI触发*/
    int32_t smsEnable;          /**< 是否启用短消息触发*/
    char inputNo[OUTPUT_TRIGGER_VALUE_MAX];     /**< 使用哪一个输入口触发，空字符串表示没，如果有多个用,号分割*/
    char callState[OUTPUT_TRIGGER_VALUE_MAX];   /**< 使用哪种通话状态触发, 空字符串表示没有，如果有多个用,号分割*/
    char dtmfCode[OUTPUT_TRIGGER_CODE_MAX];     /**< DTMF触发码*/
    char dtmfReset[OUTPUT_TRIGGER_CODE_MAX];    /**< DTMF复位码*/
    char dtmfRing[OUTPUT_TRIGGER_CODE_MAX];     /**< DTMF触发时的铃声类型*/
    char uriCode[OUTPUT_TRIGGER_CODE_MAX];      /**< Active URI触发码*/
    char uriReset[OUTPUT_TRIGGER_CODE_MAX];     /**< Active URI复位码*/
    char uriRing[OUTPUT_TRIGGER_CODE_MAX];      /**< Active URI触发时的铃声类型*/
    char smsCode[OUTPUT_TRIGGER_CODE_MAX];      /**< 短消息触发码*/
    char smsReset[OUTPUT_TRIGGER_CODE_MAX];     /**< 短消息复位码*/
    char smsRing[OUTPUT_TRIGGER_CODE_MAX];      /**< 短消息触发时的铃声类型*/
    char inputRing[OUTPUT_TRIGGER_CODE_MAX];    /**< 输入口触发时的铃声类型*/
    
}vSotOutputConfig_t;


STATIC configErrNo_e outputStateErrorCheckCB(const char *value);
STATIC configErrNo_e outputDurationErrorCheckCB(const char *value);
STATIC configErrNo_e outputTriggerCodeErrorCheckCB(const char *value);
STATIC configErrNo_e outputTriggerValueErrorCheckCB(const char *value);


STATIC char *outputConfigLogName = "vsot.output.config";

STATIC vSotOutputConfig_t gOutputConfig[OUTPUT_NUMS_MAX];
STATIC int32_t gOutputConfDateTotalNum = 1;
STATIC configItem_t gOutputConfigTable[] = 
{
           /*name                                 address                               type                      length                         level                   error check                 dscp         group id  */
{CONFIG_VSOT_OUTPUT_ENABLE,         (addr_t)&gOutputConfig[0].outputEnable,     CONFIG_ITEM_DATA_INT32,             8,                CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_STATE,          (addr_t)&gOutputConfig[0].outputState,      CONFIG_ITEM_DATA_INT32,             8,                CONFIG_ITEM_ACCESS_NORMAL,   outputStateErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_DURATION,       (addr_t)&gOutputConfig[0].outputDuration,   CONFIG_ITEM_DATA_INT32,             8,                CONFIG_ITEM_ACCESS_NORMAL,   outputDurationErrorCheckCB,        NULL,          0},
{CONFIG_VSOT_OUTPUT_DTMF_ENABLE,    (addr_t)&gOutputConfig[0].dtmfEnable,       CONFIG_ITEM_DATA_INT32,             8,                CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_DTMF_TRIGGER,   (addr_t)gOutputConfig[0].dtmfCode,          CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_DTMF_RING,      (addr_t)gOutputConfig[0].dtmfRing,          CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_DTMF_RESET,     (addr_t)gOutputConfig[0].dtmfReset,         CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_URI_ENABLE,     (addr_t)&gOutputConfig[0].uriEnable,        CONFIG_ITEM_DATA_INT32,             8,                CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_URI_TRIGGER,    (addr_t)gOutputConfig[0].uriCode,           CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_URI_RING,       (addr_t)gOutputConfig[0].uriRing,           CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_URI_RESET,      (addr_t)gOutputConfig[0].uriReset,          CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_SMS_ENABLE,     (addr_t)&gOutputConfig[0].smsEnable,        CONFIG_ITEM_DATA_INT32,             8,                CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_SMS_TRIGGER,    (addr_t)gOutputConfig[0].smsCode,           CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_SMS_RING,       (addr_t)gOutputConfig[0].smsRing,           CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_SMS_RESET,      (addr_t)gOutputConfig[0].smsReset,          CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},       
{CONFIG_VSOT_OUTPUT_CALL_ENABLE,    (addr_t)gOutputConfig[0].callState,         CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_VALUE_MAX,  CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerValueErrorCheckCB,    NULL,          0},
{CONFIG_VSOT_OUTPUT_IN_ENABLE,      (addr_t)gOutputConfig[0].inputNo,           CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_VALUE_MAX,  CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerValueErrorCheckCB,    NULL,          0},
{CONFIG_VSOT_OUTPUT_IN_RING,        (addr_t)gOutputConfig[0].inputRing,         CONFIG_ITEM_DATA_CHAR,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
};

STATIC configErrNo_e outputStateErrorCheckCB(const char *value)
{
    if ((atoi(value)>=DM_OUTPUT_STATE_LOW) && (atoi(value)<=DM_OUTPUT_STATE_HIGH))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}
STATIC configErrNo_e outputDurationErrorCheckCB(const char *value)
{
    if ((atoi(value)>=OUTPUT_CONFIG_DURATION_MIN) && (atoi(value)<=OUTPUT_CONFIG_DURATION_MAX))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e outputTriggerCodeErrorCheckCB(const char *value)
{
    if (strlen(value) >= OUTPUT_TRIGGER_CODE_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e outputTriggerValueErrorCheckCB(const char *value)
{
    if (strlen(value) >= OUTPUT_TRIGGER_VALUE_MAX)
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC status_t outputConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t outputConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t outputConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return OK;
}


STATIC configGroup_t outputConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)outputConfigGroupModifyCb, 
    (configGroupPreModifyCb)outputConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)outputConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};


STATIC void outputConfigInitByDefault()
{
    int32_t i = 0;
    
    memset(&gOutputConfig, 0, (OUTPUT_NUMS_MAX*sizeof(vSotOutputConfig_t)));

    for (i=0; i<OUTPUT_NUMS_MAX; i++)
    {
        gOutputConfig[i].outputDuration = OUTPUT_CONFIG_DURATION_DEFAULT;
        uStrSafeCopy(gOutputConfig[i].dtmfCode, sizeof(gOutputConfig[i].dtmfCode), OUTPUT_TRIGGER_DTMF_CODE_DEFAULT);
        uStrSafeCopy(gOutputConfig[i].dtmfReset, sizeof(gOutputConfig[i].dtmfReset), OUTPUT_TRIGGER_DTMF_RESET_DEFAULT);
        uStrSafeCopy(gOutputConfig[i].dtmfRing, sizeof(gOutputConfig[i].dtmfRing), OUTPUT_TRIGGER_RING_DEFAULT);
        uStrSafeCopy(gOutputConfig[i].inputRing, sizeof(gOutputConfig[i].inputRing), OUTPUT_TRIGGER_RING_DEFAULT);
        uStrSafeCopy(gOutputConfig[i].smsCode, sizeof(gOutputConfig[i].smsCode), OUTPUT_TRIGGER_SMS_CODE_DEFAULT);
        uStrSafeCopy(gOutputConfig[i].smsReset, sizeof(gOutputConfig[i].smsReset), OUTPUT_TRIGGER_SMS_RESET_DEFAULT);
        uStrSafeCopy(gOutputConfig[i].smsRing, sizeof(gOutputConfig[i].smsRing), OUTPUT_TRIGGER_RING_DEFAULT);
        uStrSafeCopy(gOutputConfig[i].uriRing, sizeof(gOutputConfig[i].uriRing), OUTPUT_TRIGGER_RING_DEFAULT);
        uStrSafeCopy(gOutputConfig[i].uriCode, sizeof(gOutputConfig[i].uriCode), OUTPUT_TRIGGER_SMS_CODE_DEFAULT);
        uStrSafeCopy(gOutputConfig[i].uriReset, sizeof(gOutputConfig[i].uriReset), OUTPUT_TRIGGER_SMS_RESET_DEFAULT);
        uStrSafeCopy(gOutputConfig[i].callState, sizeof(gOutputConfig[i].callState), "talking");
        uStrSafeCopy(gOutputConfig[i].inputNo, sizeof(gOutputConfig[i].inputNo), "input1");
    }
    
}

status_t outputConfigModuleInit(int32_t nums)
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    gOutputConfDateTotalNum = nums;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_OUTPUT_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_OUTPUT_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_OUTPUT_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), CONFIG_VSOT_OUTPUT_PREFIX);
    
    registry.dataTable = (addr_t)&gOutputConfig[0];
    registry.dataTableSize = sizeof(vSotOutputConfig_t);
    registry.dataTableTotal = &gOutputConfDateTotalNum;
    registry.itemTable = gOutputConfigTable;
    registry.itemTotal = sizeof(gOutputConfigTable)/sizeof(configItem_t);
    registry.groupTable = outputConfigGroupTable;
    registry.groupTotal = sizeof(outputConfigGroupTable)/sizeof(configGroup_t); ;
    registry.initByDefault = outputConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(outputConfigLogName, "output config register error!\n");
        return ERROR;
    }
	
    return OK;
}

status_t outputConfigModuleUnInit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST);
}

/**
 * @brief 获取输出口的数量
 */
int32_t outputConfigGetOutputNums()
{
    return gOutputConfDateTotalNum;
}

/**
 * @brief 获取是否启用了指定的输出口
 */
int32_t outputConfigGetOutputEnable(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    return gOutputConfig[index].outputEnable;
}

/**
 * @brief 没有配置表示不启用
 */
int32_t outputConfigGetOutputCallEnable(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    if (0==strlen(gOutputConfig[index].callState))
    {
        return 0;
    }

    return 1;
}

/**
 * @brief 获取指定的输出口是否启用了指定的通话状态触发
 */
bool_t outputConfigCheckOutputCallState(int32_t index, char *state)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return FALSE;
    }

    if (NULL==state || 0==strlen(state))
    {
        return FALSE;
    }

    if (0==strlen(gOutputConfig[index].callState))
    {
        return FALSE;
    }
    
    if (strstr(gOutputConfig[index].callState, state))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

/**
 * @brief 没有配置表示不启用
 */
int32_t outputConfigGetOutputByInputEnable(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    if (0==strlen(gOutputConfig[index].inputNo))
    {
        return 0;
    }

    return 1;
}

/**
 * @brief 获取指定的输出口是否启用了指定的输入口触发
 */
bool_t outputConfigCheckOutputByInput(int32_t index, char *input)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return FALSE;
    }

    if (NULL==input || 0==strlen(input))
    {
        return FALSE;
    }

    if (0==strlen(gOutputConfig[index].inputNo))
    {
        return FALSE;
    }
    
    if (strstr(gOutputConfig[index].inputNo, input))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

/**
 * @brief 获取指定的输出口是否启用了短消息触发
 */
int32_t outputConfigGetOutputSmsEnable(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    return gOutputConfig[index].smsEnable;
}

bool_t outputConfigCheckOutputSmsCode(int32_t index, char *code)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return FALSE;
    }

    if (NULL==code || 0==strlen(code))
    {
        return FALSE;
    }

    if (0 == strcasecmp(gOutputConfig[index].smsCode, code))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

bool_t outputConfigCheckOutputSmsReset(int32_t index, char *code)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return FALSE;
    }

    if (NULL==code || 0==strlen(code))
    {
        return FALSE;
    }

    if (0 == strcasecmp(gOutputConfig[index].smsReset, code))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

/**
 * @brief 获取指定的输出口是否启用了URI触发
 */
int32_t outputConfigGetOutputUriEnable(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    return gOutputConfig[index].uriEnable;
}

bool_t outputConfigCheckOutputUriCode(int32_t index, char *code)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return FALSE;
    }

    if (NULL==code || 0==strlen(code))
    {
        return FALSE;
    }

    if (0 == strcasecmp(gOutputConfig[index].uriCode, code))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

bool_t outputConfigCheckOutputUriReset(int32_t index, char *code)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return FALSE;
    }

    if (NULL==code || 0==strlen(code))
    {
        return FALSE;
    }

    if (0 == strcasecmp(gOutputConfig[index].uriReset, code))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

/**
 * @brief 获取指定的输出口是否启用了DTMF触发
 */
int32_t outputConfigGetOutputDtmfEnable(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    return gOutputConfig[index].dtmfEnable;
}

char *outputConfigGetOutputDtmfRing(char *ringName, int32_t maxLen)
{
    return NULL;
}

bool_t outputConfigCheckOutputDtmfCode(int32_t index, char *code)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return FALSE;
    }

    if (NULL==code || 0==strlen(code))
    {
        return FALSE;
    }

    if (0 == strcasecmp(gOutputConfig[index].dtmfCode, code))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

bool_t outputConfigCheckOutputDtmfReset(int32_t index, char *code)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return FALSE;
    }

    if (NULL==code || 0==strlen(code))
    {
        return FALSE;
    }

    if (0 == strcasecmp(gOutputConfig[index].dtmfReset, code))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

