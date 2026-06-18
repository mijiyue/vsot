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
#include "imDeviceApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>


#define OUTPUT_CONFIG_DURATION_MIN  0   /*单位秒*/
#define OUTPUT_CONFIG_DURATION_MAX  600 /*单位秒*/
#define OUTPUT_CONFIG_WAITING_TIME_MAX  900 /*单位秒*/
#define OUTPUT_CONFIG_DURATION_DEFAULT  5 /*单位秒*/
#define OUTPUT_CONFIG_INPUT_ALWAYS  "always"
#define OUTPUT_TRIGGER_DTMF_CODE_DEFAULT  "1234"
#define OUTPUT_TRIGGER_DTMF_RESET_DEFAULT "4321"
#define OUTPUT_TRIGGER_CALL_STATE_DEFAULT "Calling,Ringing,Talking(Calling),Talking(Called),Talking(Intercom),Talking(Mcast),"
#define OUTPUT_TRIGGER_INPUT_DEFAULT      "input1"
#define OUTPUT_TRIGGER_DSSKEY_DEFAULT     "None"
#define OUTPUT_TRIGGER_SMART_HOME_NAME_DEFAULT "Relay"

typedef struct 
{
    int32_t outputEnable;       /**< 是否启用输出口触发*/
    imOutputStatus_e outputState;  /**< 输出口默认状态*/
    int32_t outputDuration;     /**< 输出口状态变化持续时间*/
    int32_t hangupEnable;       /**< 输出口触发后挂机*/
    int32_t hangupDelay;        /**< 挂机延迟时间*/
    int32_t dtmfEnable;         /**< 是否启用DTMF触发*/
    outputDtmfResetBy_e dtmfMode; /**< DTMF触发后的重置方式*/
    int32_t uriEnable;          /**< 是否启用Active URI触发*/
    int32_t smsEnable;          /**< 是否启用短消息触发*/
    int32_t callEnable;         /**< 是否启用通话状态触发*/
    int32_t keywordEnable;      /**< 是否启用关键字触发*/
    imOutputPowerMode_e outputPowerMode;        /**< 输出口供电模式*/
    outputDsskeyCondition_e dsskeyCondition;      /**< Dssskey触发条件*/
    char *inputNo;      /**< 使用哪一个输入口触发，空字符串表示没，如果有多个用,号分割*/
    char *callState;    /**< 使用哪种通话状态触发, 空字符串表示没有，如果有多个用,号分割*/
    char *dsskey;       /**< 使用哪个dsskey触发, 空字符串表示没有*/
    char *dtmfCode;     /**< DTMF触发码*/
    char *dtmfReset;     /**< DTMF复位码*/
    char *uriCode;      /**< Active URI触发码*/
    char *uriReset;     /**< Active URI复位码*/
    char *smsCode;      /**< 短消息触发码*/
    char *smsReset;     /**< 短消息复位码*/
    int32_t humanoidEnable;          /**< 是否启用人形触发*/
    int32_t interlockEnable;          /**< 是否启用互锁*/
    int32_t sipRegisterFail;    /**< sip是否注册失败 */
    char *lines;        /**< line线 */
    int32_t waitingTime;    /**< sip注册检测时间 */
    outputSipRegisterRestMode_e resetMode;     /**< sip注册失败 复位方式 */
    int32_t smartHomeEnable;    /* 智能家居继电器是否启用 */
    char * smartHomeName;       /* 智能家居继电器名字 */
    int32_t smartHomeType;      /* 智能家居继电器类型 */
    char * smartCustomName;     /* 智能家居自定义类型名字 */

}vSotOutputConfig_t;


STATIC configErrNo_e outputStateErrorCheckCB(const char *value);
STATIC configErrNo_e outputDurationErrorCheckCB(const char *value);
STATIC configErrNo_e outputTriggerCodeErrorCheckCB(const char *value);
STATIC configErrNo_e outputTriggerValueErrorCheckCB(const char *value);
STATIC configErrNo_e outputDtmfResetModeErrorCheckCB(const char *value);
STATIC configErrNo_e outputDsskeyConditionErrorCheckCB(const char *value);
STATIC configErrNo_e outputSipRestModeErrorCheckCB(const char *value);
STATIC configErrNo_e outputSipLinesErrorCheckCB(const char *value);
STATIC configErrNo_e outputSipWaitingTimeErrorCheckCB(const char *value);
STATIC configErrNo_e outputSmartHomeTypeErrorCheckCB(const char *value);

STATIC char *outputConfigLogName = "vsot.output.config";
STATIC bool_t gOutputEnableChanged[OUTPUT_NUMS_MAX];
STATIC bool_t gOutputStateChanged[OUTPUT_NUMS_MAX];
STATIC bool_t gOutputDurationChanged[OUTPUT_NUMS_MAX];
STATIC bool_t gOutputByCallChanged[OUTPUT_NUMS_MAX];
STATIC bool_t gOutputByInputChanged[OUTPUT_NUMS_MAX];
STATIC bool_t gOutputByDsskeyChanged[OUTPUT_NUMS_MAX];
STATIC bool_t gOutputPowerModeChanged[OUTPUT_NUMS_MAX];

/*sip line*/
STATIC bool_t gOutputEnableSipLineChanged[OUTPUT_NUMS_MAX];
STATIC bool_t gOutputSipLineChanged[OUTPUT_NUMS_MAX];
STATIC bool_t gOutputWaitingTimeChanged[OUTPUT_NUMS_MAX];
STATIC bool_t gOutputResetCodeChanged[OUTPUT_NUMS_MAX];

STATIC vSotOutputConfig_t gOutputConfig[OUTPUT_NUMS_MAX];
STATIC int32_t gOutputConfDateTotalNum = OUTPUT_NUMS_MAX;
STATIC configItem_t gOutputConfigTable[] = 
{
           /*name                                 address                                 type                     length                         level                   error check                    dscp         group id  */
{CONFIG_VSOT_OUTPUT_ENABLE,         (addr_t)&gOutputConfig[0].outputEnable,       CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_STATE,          (addr_t)&gOutputConfig[0].outputState,        CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   outputStateErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_DURATION,       (addr_t)&gOutputConfig[0].outputDuration,     CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   outputDurationErrorCheckCB,        NULL,          0},
{CONFIG_VSOT_OUTPUT_HANGUP_ENABLE,  (addr_t)&gOutputConfig[0].hangupEnable,       CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,     checkBoxErrorCheckCB,            NULL,          0},
{CONFIG_VSOT_OUTPUT_HANGUP_DELAY,   (addr_t)&gOutputConfig[0].hangupDelay,        CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   outputDurationErrorCheckCB,        NULL,          0},
{CONFIG_VSOT_OUTPUT_DTMF_ENABLE,    (addr_t)&gOutputConfig[0].dtmfEnable,         CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_DTMF_TRIGGER,   (addr_t)&gOutputConfig[0].dtmfCode,           CONFIG_ITEM_DATA_STRING,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_DTMF_RESET,     (addr_t)&gOutputConfig[0].dtmfReset,          CONFIG_ITEM_DATA_STRING,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_DTMF_MODE,      (addr_t)&gOutputConfig[0].dtmfMode,           CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   outputDtmfResetModeErrorCheckCB,   NULL,          0},
{CONFIG_VSOT_OUTPUT_URI_ENABLE,     (addr_t)&gOutputConfig[0].uriEnable,          CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_URI_TRIGGER,    (addr_t)&gOutputConfig[0].uriCode,            CONFIG_ITEM_DATA_STRING,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_URI_RESET,      (addr_t)&gOutputConfig[0].uriReset,           CONFIG_ITEM_DATA_STRING,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_SMS_ENABLE,     (addr_t)&gOutputConfig[0].smsEnable,          CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_SMS_TRIGGER,    (addr_t)&gOutputConfig[0].smsCode,            CONFIG_ITEM_DATA_STRING,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_SMS_RESET,      (addr_t)&gOutputConfig[0].smsReset,           CONFIG_ITEM_DATA_STRING,     OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerCodeErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_CALL_STATE,     (addr_t)&gOutputConfig[0].callState,          CONFIG_ITEM_DATA_STRING,     OUTPUT_TRIGGER_VALUE_MAX,  CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerValueErrorCheckCB,    NULL,          0},
{CONFIG_VSOT_OUTPUT_IN_ENABLE,      (addr_t)&gOutputConfig[0].inputNo,            CONFIG_ITEM_DATA_STRING,     OUTPUT_TRIGGER_VALUE_MAX,  CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerValueErrorCheckCB,    NULL,          0},
{CONFIG_VSOT_OUTPUT_DSSKEY_ENABLE,  (addr_t)&gOutputConfig[0].dsskey,             CONFIG_ITEM_DATA_STRING,     OUTPUT_TRIGGER_VALUE_MAX,  CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerValueErrorCheckCB,    NULL,          0},
{CONFIG_VSOT_OUTPUT_DSSKEY_CONDITION,  (addr_t)&gOutputConfig[0].dsskeyCondition, CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   outputDsskeyConditionErrorCheckCB, NULL,          0},
{CONFIG_VSOT_OUTPUT_CALL_ENABLE,    (addr_t)&gOutputConfig[0].callEnable,         CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_POWER_MODE,     (addr_t)&gOutputConfig[0].outputPowerMode,    CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   outputStateErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_HUMANOID_ENABLE, (addr_t)&gOutputConfig[0].humanoidEnable,    CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_KEYWORD_ENABLE, (addr_t)&gOutputConfig[0].keywordEnable,      CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
{CONFIG_VSOT_OUTPUT_ENABLE_INTERLOCK,(addr_t)&gOutputConfig[0].interlockEnable,   CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,      checkBoxErrorCheckCB,           NULL,          0},
/*SIP 注册失败*/
{CONFIG_VSOT_OUTPUT_SIP_REGISTER_FAIL,(addr_t)&gOutputConfig[0].sipRegisterFail,  CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,              NULL,          0},
{CONFIG_VSOT_OUTPUT_LINES,          (addr_t)&gOutputConfig[0].lines,              CONFIG_ITEM_DATA_STRING,    OUTPUT_TRIGGER_CODE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputSipLinesErrorCheckCB,        NULL,          0},
{CONFIG_VSOT_OUTPUT_WAITING_TIME,   (addr_t)&gOutputConfig[0].waitingTime,        CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   outputSipWaitingTimeErrorCheckCB,  NULL,          0},
{CONFIG_VSOT_OUTPUT_RESET_MODE,     (addr_t)&gOutputConfig[0].resetMode,          CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   outputSipRestModeErrorCheckCB,     NULL,          0},
/*Smart Home*/
{CONFIG_VSOT_OUTPUT_SMART_HOME_ENABLE, (addr_t)&gOutputConfig[0].smartHomeEnable, CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,               NULL,          0},
{CONFIG_VSOT_OUTPUT_SMART_HOME_NAME,   (addr_t)&gOutputConfig[0].smartHomeName,   CONFIG_ITEM_DATA_STRING,    OUTPUT_TRIGGER_VALUE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerValueErrorCheckCB,     NULL,          0},
{CONFIG_VSOT_OUTPUT_SMART_HOME_TYPE,   (addr_t)&gOutputConfig[0].smartHomeType,   CONFIG_ITEM_DATA_INT32,             8,                  CONFIG_ITEM_ACCESS_NORMAL,   outputSmartHomeTypeErrorCheckCB,    NULL,          0},
{CONFIG_VSOT_OUTPUT_SMART_CUSTOM_NAME, (addr_t)&gOutputConfig[0].smartCustomName, CONFIG_ITEM_DATA_STRING,    OUTPUT_TRIGGER_VALUE_MAX,   CONFIG_ITEM_ACCESS_NORMAL,   outputTriggerValueErrorCheckCB,     NULL,          0},
};

//URI、SMS Trigger默认配置
STATIC char *sOutputTriggerSMSDefault[OUTPUT_NUMS_MAX] = 
{
     "ALERT=OUT1_SOS",
     "ALERT=OUT2_SOS",
     "ALERT=OUT3_SOS",
     "ALERT=OUT4_SOS",
     "ALERT=OUT5_SOS"
};
STATIC char *sOutputTriggerSMSResetDefault[OUTPUT_NUMS_MAX] = 
{
    "ALERT=OUT1_CLR",
    "ALERT=OUT2_CLR",
    "ALERT=OUT3_CLR",
    "ALERT=OUT4_CLR",
    "ALERT=OUT5_CLR"
};
STATIC char *sOutputTriggerUriDefault[OUTPUT_NUMS_MAX] = 
{
    "OUT1_SOS",
    "OUT2_SOS",
    "OUT3_SOS",
    "OUT4_SOS",
    "OUT5_SOS"
};
STATIC char *sOutputTriggerUriResetDefault[OUTPUT_NUMS_MAX] = 
{
    "OUT1_CLR",
    "OUT2_CLR",
    "OUT3_CLR",
    "OUT4_CLR",
    "OUT5_CLR"
};
STATIC configErrNo_e outputStateErrorCheckCB(const char *value)
{
    if ((atoi(value)>=IM_OUTPUT_STATE_LOW) && (atoi(value)<=IM_OUTPUT_STATE_HIGH))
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

STATIC configErrNo_e outputSipRestModeErrorCheckCB(const char *value)
{
    if ((atoi(value)>=OUTPUT_SIP_RESET_BY_LINE) && (atoi(value)<=OUTPUT_SIP_RESET_BY_MAX))
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e outputSmartHomeTypeErrorCheckCB(const char *value)
{
    if ((atoi(value) >= OUTPUT_SMART_HOME_TYPE_NONE) && (atoi(value) < OUTPUT_SMART_HOME_TYPE_MAX))
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e outputSipLinesErrorCheckCB(const char *value)
{
    if (strlen(value) > OUTPUT_CONFIG_DURATION_MIN)
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC configErrNo_e outputSipWaitingTimeErrorCheckCB(const char *value)
{
    if ((atoi(value)>OUTPUT_CONFIG_DURATION_MIN) && (atoi(value)<OUTPUT_CONFIG_WAITING_TIME_MAX))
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

STATIC configErrNo_e outputDsskeyConditionErrorCheckCB(const char *value)
{
    if ((atoi(value)>=OUTPUT_DSSKEY_TRIGGER_BY_NONE) && (atoi(value)<OUTPUT_DSSKEY_TRIGGER_MAX))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}


STATIC configErrNo_e outputDtmfResetModeErrorCheckCB(const char *value)
{
    if ((atoi(value)>=OUTPUT_DTMF_RESET_BY_DURATION) && (atoi(value)<=OUTPUT_DTMF_RESET_BY_CALL))
    {
        return CONF_OK;
    }
    
    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC status_t outputConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t outputConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    imOutputStatus_e outputState = IM_OUTPUT_STATE_UNAVAILABLE;
    imOutputPowerMode_e outputPowerMode = IM_OUTPUT_EXTERNAL_MODE;
    imOutputLineRegConfigEvent_t lineConfig;

    if (dataTableIndex<0 || dataTableIndex>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    outputState = outputConfigGetOutputDefaultState(dataTableIndex);
    
    if (TRUE==gOutputEnableChanged[dataTableIndex])
    {
        if (gOutputConfig[dataTableIndex].outputEnable)
        {
            imSecurityOutputStateChangedProcess(outputState, dataTableIndex);
        }
        else
        {
        }
    }

    if (TRUE==gOutputStateChanged[dataTableIndex])
    {
        imDeviceOutputStatusSet(dataTableIndex+1, outputState);
        
        if (gOutputConfig[dataTableIndex].outputEnable)
        {
            imSecurityOutputStateChangedProcess(outputState, dataTableIndex);
        }
        else
        {
        }
    }

    if (TRUE==gOutputPowerModeChanged[dataTableIndex])
    {
        outputPowerMode = outputConfigGetOutputDefaultPowerMode(dataTableIndex);
        imDeviceOutputPowerModeSet(dataTableIndex+1, outputPowerMode);
    }

    if (TRUE==gOutputByCallChanged[dataTableIndex])
    {
    }
    if (TRUE==gOutputByInputChanged[dataTableIndex])
    {
    }
    if (TRUE==gOutputDurationChanged[dataTableIndex])
    {
    }
    if (TRUE==gOutputByDsskeyChanged[dataTableIndex])
    {
    }

    if (TRUE==gOutputEnableSipLineChanged[dataTableIndex] || TRUE==gOutputSipLineChanged[dataTableIndex]
      || TRUE==gOutputWaitingTimeChanged[dataTableIndex] || TRUE==gOutputResetCodeChanged[dataTableIndex])
    {
        memset(&lineConfig, 0, sizeof(imOutputLineRegConfigEvent_t));
        lineConfig.index = dataTableIndex;
        lineConfig.enableSipLineChanged = gOutputEnableSipLineChanged[dataTableIndex];
        lineConfig.sipLineChanged = gOutputSipLineChanged[dataTableIndex];
        lineConfig.waitingTimeChanged = gOutputWaitingTimeChanged[dataTableIndex];
        lineConfig.resetCodeChanged = gOutputResetCodeChanged[dataTableIndex];

        imSecurityOutputLineConfigChangeProcess(lineConfig);
    }

    
    return OK;
}

STATIC status_t outputConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    char *callState = NULL, *inputNo = NULL, *dsskey = NULL;
    vSotOutputConfig_t *group = (vSotOutputConfig_t *)groupCacheAddr;

    if (dataTableIndex<0 || dataTableIndex>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    if (NULL == group)
    {
        vSotInfo(outputConfigLogName, "param error!\n");
        return ERROR;
    }
    
    gOutputEnableChanged[dataTableIndex] = FALSE;
    gOutputStateChanged[dataTableIndex] = FALSE;
    gOutputDurationChanged[dataTableIndex] = FALSE;
    gOutputByCallChanged[dataTableIndex] = FALSE;
    gOutputByInputChanged[dataTableIndex] = FALSE;
    gOutputByDsskeyChanged[dataTableIndex] = FALSE;
    gOutputPowerModeChanged[dataTableIndex] = FALSE;
    gOutputEnableSipLineChanged[dataTableIndex] = FALSE;
    gOutputSipLineChanged[dataTableIndex] = FALSE;
    gOutputWaitingTimeChanged[dataTableIndex] = FALSE;
    gOutputResetCodeChanged[dataTableIndex] = FALSE;

    callState = (group->callState != NULL) ? group->callState : "";
    inputNo = (group->inputNo != NULL) ? group->inputNo : "";
    dsskey = (group->dsskey != NULL) ? group->dsskey : "";

    if (group->outputEnable != gOutputConfig[dataTableIndex].outputEnable)
    {
        gOutputEnableChanged[dataTableIndex] = TRUE;
    }
    if (group->outputState != gOutputConfig[dataTableIndex].outputState)
    {
        gOutputStateChanged[dataTableIndex] = TRUE;
    }
    if (group->outputDuration != gOutputConfig[dataTableIndex].outputDuration)
    {
        gOutputDurationChanged[dataTableIndex] = TRUE;
    }
    if (NULL!=gOutputConfig[dataTableIndex].callState && 0!=strcasecmp(callState, gOutputConfig[dataTableIndex].callState))
    {
        gOutputByCallChanged[dataTableIndex] = TRUE;
    }
    if (NULL!=gOutputConfig[dataTableIndex].inputNo && 0!=strcasecmp(inputNo, gOutputConfig[dataTableIndex].inputNo))
    {
        gOutputByInputChanged[dataTableIndex] = TRUE;
    }
    if (NULL!=gOutputConfig[dataTableIndex].dsskey && 0!=strcasecmp(dsskey, gOutputConfig[dataTableIndex].dsskey))
    {
        gOutputByDsskeyChanged[dataTableIndex] = TRUE;
    }
    if (group->outputPowerMode != gOutputConfig[dataTableIndex].outputPowerMode)
    {
        gOutputPowerModeChanged[dataTableIndex] = TRUE;
    }
    if (group->sipRegisterFail != gOutputConfig[dataTableIndex].sipRegisterFail)
    {
        gOutputEnableSipLineChanged[dataTableIndex] = TRUE;
    }
    if (group->waitingTime != gOutputConfig[dataTableIndex].waitingTime)
    {
        gOutputWaitingTimeChanged[dataTableIndex] = TRUE;
    }
    if (NULL!=gOutputConfig[dataTableIndex].lines && 0!=strcasecmp(group->lines, gOutputConfig[dataTableIndex].lines))
    {
        gOutputSipLineChanged[dataTableIndex] = TRUE;
    }
    if (group->resetMode != gOutputConfig[dataTableIndex].resetMode)
    {
        gOutputResetCodeChanged[dataTableIndex] = TRUE;
    }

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
        char smartHomeName[32] = {0};

        gOutputConfig[i].outputEnable = 1;
        gOutputConfig[i].outputDuration = OUTPUT_CONFIG_DURATION_DEFAULT;
        gOutputConfig[i].hangupEnable = 0;
        gOutputConfig[i].hangupDelay = 5;
        gOutputConfig[i].dtmfEnable = 1;
        gOutputConfig[i].uriEnable = 1;
        gOutputConfig[i].smsEnable = 1;
        gOutputConfig[i].callEnable = 0;
        gOutputConfig[i].humanoidEnable = 0;
        gOutputConfig[i].keywordEnable = 0;
        gOutputConfig[i].dsskeyCondition = OUTPUT_DSSKEY_TRIGGER_BY_NONE;
        gOutputConfig[i].sipRegisterFail = 0;
        gOutputConfig[i].waitingTime = 3;
        gOutputConfig[i].resetMode = OUTPUT_SIP_RESET_BY_LINE;


        gOutputConfig[i].lines = uStrGetCopy("1");
        gOutputConfig[i].dtmfCode = uStrGetCopy(OUTPUT_TRIGGER_DTMF_CODE_DEFAULT);
        gOutputConfig[i].dtmfReset = uStrGetCopy(OUTPUT_TRIGGER_DTMF_RESET_DEFAULT);
        gOutputConfig[i].smsCode = uStrGetCopy(sOutputTriggerSMSDefault[i]);
        gOutputConfig[i].smsReset = uStrGetCopy(sOutputTriggerSMSResetDefault[i]);
        gOutputConfig[i].uriCode = uStrGetCopy(sOutputTriggerUriDefault[i]);
        gOutputConfig[i].uriReset = uStrGetCopy(sOutputTriggerUriResetDefault[i]);
        gOutputConfig[i].callState = uStrGetCopy(OUTPUT_TRIGGER_CALL_STATE_DEFAULT);
        gOutputConfig[i].inputNo = uStrGetCopy(OUTPUT_TRIGGER_INPUT_DEFAULT);
        gOutputConfig[i].dsskey = uStrGetCopy(OUTPUT_TRIGGER_DSSKEY_DEFAULT);
        gOutputConfig[i].interlockEnable = 0;
        gOutputConfig[i].smartHomeEnable = 0;
        gOutputConfig[i].smartHomeType = OUTPUT_SMART_HOME_TYPE_NONE;
        snprintf(smartHomeName, sizeof(smartHomeName), "%s%d", OUTPUT_TRIGGER_SMART_HOME_NAME_DEFAULT, i + 1);
        gOutputConfig[i].smartHomeName = uStrGetCopy(smartHomeName);
        gOutputConfig[i].smartCustomName = uStrGetCopy("");

    }

    memset(gOutputEnableChanged, 0, sizeof(gOutputEnableChanged));
    memset(gOutputStateChanged, 0, sizeof(gOutputStateChanged));
    memset(gOutputDurationChanged, 0, sizeof(gOutputDurationChanged));
    memset(gOutputByCallChanged, 0, sizeof(gOutputByCallChanged));
    memset(gOutputByInputChanged, 0, sizeof(gOutputByInputChanged));
    memset(gOutputByDsskeyChanged, 0, sizeof(gOutputByDsskeyChanged));
    memset(gOutputPowerModeChanged, 0, sizeof(gOutputPowerModeChanged));
    memset(gOutputEnableSipLineChanged, 0, sizeof(gOutputEnableSipLineChanged));
    memset(gOutputSipLineChanged, 0, sizeof(gOutputSipLineChanged));
    memset(gOutputWaitingTimeChanged, 0, sizeof(gOutputWaitingTimeChanged));
    memset(gOutputResetCodeChanged, 0, sizeof(gOutputResetCodeChanged));
}

STATIC addr_t outputConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotOutputConfig_t *dataTable = NULL;

    if (index>=0 && index<OUTPUT_NUMS_MAX)
    {
        dataTable = (vSotOutputConfig_t *)uMalloc(sizeof(vSotOutputConfig_t));
        if (NULL != dataTable)
        {
            *dataTable = gOutputConfig[index];
            dataTable->dtmfCode = uStrGetCopy(gOutputConfig[index].dtmfCode);
            dataTable->dtmfReset = uStrGetCopy(gOutputConfig[index].dtmfReset);
            dataTable->uriCode = uStrGetCopy(gOutputConfig[index].uriCode);
            dataTable->uriReset = uStrGetCopy(gOutputConfig[index].uriReset);
            dataTable->smsCode = uStrGetCopy(gOutputConfig[index].smsCode);
            dataTable->smsReset = uStrGetCopy(gOutputConfig[index].smsReset);
            dataTable->callState = uStrGetCopy(gOutputConfig[index].callState);
            dataTable->inputNo = uStrGetCopy(gOutputConfig[index].inputNo);
            dataTable->dsskey = uStrGetCopy(gOutputConfig[index].dsskey);
            dataTable->lines = uStrGetCopy(gOutputConfig[index].lines);
            dataTable->smartHomeName = uStrGetCopy(gOutputConfig[index].smartHomeName);
            dataTable->smartCustomName = uStrGetCopy(gOutputConfig[index].smartCustomName);
        }
    }

    return (addr_t)dataTable;
}

STATIC void outputConfigTableDestroyCb(addr_t dataTable)
{
    vSotOutputConfig_t *tmp;

    tmp = (vSotOutputConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->dtmfCode);
        uFree(tmp->dtmfReset);
        uFree(tmp->uriCode);
        uFree(tmp->uriReset);
        uFree(tmp->smsCode);
        uFree(tmp->smsReset);
        uFree(tmp->callState);
        uFree(tmp->inputNo);
        uFree(tmp->dsskey);
        uFree(tmp->lines);
        uFree(tmp->smartHomeName);
        uFree(tmp->smartCustomName);
        uFree(tmp);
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

    registry.groupTable = &outputConfigGroupTable[0];
    registry.groupTotal = sizeof(outputConfigGroupTable)/sizeof(configGroup_t)  ;
    registry.initByDefault = outputConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = outputConfigTableCopyCb;
    registry.dataTableDestoryCb = outputConfigTableDestroyCb;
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

imOutputStatus_e outputConfigGetOutputDefaultState(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }

    return gOutputConfig[index].outputState;
}

imOutputPowerMode_e outputConfigGetOutputDefaultPowerMode(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }

    return gOutputConfig[index].outputPowerMode;
}

int32_t outputConfigGetOutputDuration(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    return gOutputConfig[index].outputDuration;
}

int32_t outputConfigGetOutputHangupEnable(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    return gOutputConfig[index].hangupEnable;
}

int32_t outputConfigGetOutputHangupDelay(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    return gOutputConfig[index].hangupDelay;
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
    
    if (0==gOutputConfig[index].callEnable)
    {
        return 0;
    }

    return 1;
}

char *outputConfigGetOutputCallState(int32_t index, char *state, int32_t maxLen)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return "";
    }

    if (state)
    {
        uStrSafeCopy(state, maxLen, (NULL!=gOutputConfig[index].callState) ? gOutputConfig[index].callState : "");
    }

    return gOutputConfig[index].callState;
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
    
    if (uStrCaseStr(gOutputConfig[index].callState, state))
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
    
    if (NULL==gOutputConfig[index].inputNo || 0==strlen(gOutputConfig[index].inputNo))
    {
        return 0;
    }

    return 1;
}

/**
 * @brief 没有配置表示不启用
 */
int32_t outputConfigGetOutputByHumanoidEnable(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }

    return gOutputConfig[index].humanoidEnable;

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

    if (NULL==gOutputConfig[index].inputNo || 0==strlen(gOutputConfig[index].inputNo))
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

bool_t outputConfigCheckOutputByInputAlways(int32_t index, char *input)
{
    char inputStr[32];

    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return FALSE;
    }

    if (NULL==input || 0==strlen(input))
    {
        return FALSE;
    }

    if (NULL==gOutputConfig[index].inputNo || 0==strlen(gOutputConfig[index].inputNo))
    {
        return FALSE;
    }

    memset(inputStr, 0, sizeof(inputStr));
    snprintf(inputStr, sizeof(inputStr), "%s-%s", input, OUTPUT_CONFIG_INPUT_ALWAYS);

    if (strstr(gOutputConfig[index].inputNo, inputStr))
    {
        return TRUE;
    }

    return FALSE;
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

    if (NULL != gOutputConfig[index].smsCode && 0 == strcasecmp(gOutputConfig[index].smsCode, code))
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

    if (NULL != gOutputConfig[index].smsReset && 0 == strcasecmp(gOutputConfig[index].smsReset, code))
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

    if (NULL != gOutputConfig[index].uriCode && 0 == strcasecmp(gOutputConfig[index].uriCode, code))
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

    if (NULL != gOutputConfig[index].uriReset && 0 == strcasecmp(gOutputConfig[index].uriReset, code))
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

    if (NULL != gOutputConfig[index].dtmfCode && 0 == strcasecmp(gOutputConfig[index].dtmfCode, code))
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

    if (NULL != gOutputConfig[index].dtmfReset && 0 == strcasecmp(gOutputConfig[index].dtmfReset, code))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

outputDtmfResetBy_e outputConfigGetOutputDtmfResetMode(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return OUTPUT_DTMF_RESET_BY_DURATION;
    }

    return gOutputConfig[index].dtmfMode;
}

outputDsskeyCondition_e outputConfigGetDsskeyCondition(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return OUTPUT_DTMF_RESET_BY_DURATION;
    }

    return gOutputConfig[index].dsskeyCondition;
}

/**
 * @brief 获取指定的输出口是否启用了指定的dsskey触发
 */
bool_t outputConfigCheckOutputByDsskey(int32_t index, char *dsskeyStr)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return FALSE;
    }

    if (NULL == dsskeyStr)
    {
        vSotInfo(outputConfigLogName, "param error\n", index);
        return FALSE;
    }

    if (NULL == gOutputConfig[index].dsskey || 0 == strlen(gOutputConfig[index].dsskey))
    {
        return FALSE;
    }
    
    if (0 == strcmp(gOutputConfig[index].dsskey, dsskeyStr))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
    
}

/**
 * @brief 获取指定的输出口是否启用了关键字触发
 */
int32_t outputConfigGetOutputByKeywordEnable(int32_t index)
{
    if (0 > index || index >= gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }

    return gOutputConfig[index].keywordEnable;
}

/**
 * @brief 获取指定的输出口是否启用互锁
 */
int32_t outputConfigGetOutputByInterlockEnable(int32_t index)
{
    if (0 > index || index >= gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }

    return gOutputConfig[index].interlockEnable;
}

int32_t outputConfigGetSipRegisterFailEnable(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    return gOutputConfig[index].sipRegisterFail;
}

int32_t outputConfigGetWaitingTime(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    return gOutputConfig[index].waitingTime;
}

char* outputConfigCheckOutputBySipLine(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return NULL;
    }
    
    return gOutputConfig[index].lines;
}

outputSipRegisterRestMode_e outputConfigGetResetMode(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }
    
    return gOutputConfig[index].resetMode;
}

int32_t outputConfigGetOutputSmartHomeEnable(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return 0;
    }

    return gOutputConfig[index].smartHomeEnable;
}

char *outputConfigGetOutputSmartHomeName(int32_t index, char *name, int32_t maxLen)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return "";
    }

    if (name)
    {
        uStrSafeCopy(name, maxLen, (NULL!=gOutputConfig[index].smartHomeName) ? gOutputConfig[index].smartHomeName : "");
    }

    return gOutputConfig[index].smartHomeName;
}

int32_t outputConfigGetOutputSmartHomeType(int32_t index)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return OUTPUT_SMART_HOME_TYPE_NONE;
    }

    return gOutputConfig[index].smartHomeType;
}

char *outputConfigGetOutputSmartCustomName(int32_t index, char *name, int32_t maxLen)
{
    if (0>index || index>=gOutputConfDateTotalNum)
    {
        vSotInfo(outputConfigLogName, "index=[%d] error\n", index);
        return "";
    }

    if (name)
    {
        uStrSafeCopy(name, maxLen, (NULL!=gOutputConfig[index].smartCustomName) ? gOutputConfig[index].smartCustomName : "");
    }

    return gOutputConfig[index].smartCustomName;
}
