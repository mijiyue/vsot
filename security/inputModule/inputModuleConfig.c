/**
 * @file inputModuleConfig.c
 * @brief inputModule模块配置相关的处理
 * @author hongzhou.chen 2024-11-22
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
#include "inputModuleConfig.h"


#include <stdlib.h>
#include <string.h>
#include <stdio.h>


typedef struct 
{
    imAlarmStatus_e inputModuleEnable;                            /**< 是否启用输入口触发*/
    int32_t inputModuleAlarmDelay;                        /**< 延迟报警时间*/
    int32_t inputModuleArmedDelay;                        /**< 布防延迟时间*/
}vSotInputModuleConfig_t;

typedef struct
{
    vSotInputModuleConfig_t inputModuleConfig[IM_SECURITY_MODE_NUM][INPUT_NUMS_MAX];
}vSotInputModuleData_t;

/**
 * @brief input mode 配置合法性检查
 */
STATIC configErrNo_e inputModuleAlarmDelayErrorCheckCB(const char *value);

STATIC char *inputModuleConfigLogName = "vsot.inputModule.config";
STATIC bool_t inputModuleEnableChanged[IM_SECURITY_MODE_NUM][INPUT_NUMS_MAX];
STATIC struct timespec gInputModuleArmedTime[INPUT_NUMS_MAX] = {0};/*更新Alarm Mode模式或者更新布防延迟时间的时间戳*/

STATIC SEM_ID gInputModuleSem = NULL;
STATIC vSotInputModuleData_t inputModuleData;
STATIC int32_t inputModuleConfDateTotalNum = 1;
STATIC configItem_t inputModuleConfigTable0[] = 
{
    /*name                        address                                type                       length                         level                    error check                dscp         group id  */
    {CONFIG_VSOT_INPUTMODULE_ENABLE,      (addr_t)&inputModuleData.inputModuleConfig[0][0].inputModuleEnable,     CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,           NULL,          0},
    {CONFIG_VSOT_INPUTMODULE_DEVICE_ALARM_DELAY, (addr_t)&inputModuleData.inputModuleConfig[0][0].inputModuleAlarmDelay, CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   inputModuleAlarmDelayErrorCheckCB,     NULL,          0},
    {CONFIG_VSOT_INPUTMODULE_DEVICE_ARMED_DELAY, (addr_t)&inputModuleData.inputModuleConfig[0][0].inputModuleArmedDelay, CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   inputModuleAlarmDelayErrorCheckCB,     NULL,          0},
};

STATIC configItem_t inputModuleConfigTable1[] = 
{
    {CONFIG_VSOT_INPUTMODULE_ENABLE,      (addr_t)&inputModuleData.inputModuleConfig[1][0].inputModuleEnable,     CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,           NULL,          1},
    {CONFIG_VSOT_INPUTMODULE_DEVICE_ALARM_DELAY, (addr_t)&inputModuleData.inputModuleConfig[1][0].inputModuleAlarmDelay, CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   inputModuleAlarmDelayErrorCheckCB,     NULL,          1},
    {CONFIG_VSOT_INPUTMODULE_DEVICE_ARMED_DELAY, (addr_t)&inputModuleData.inputModuleConfig[1][0].inputModuleArmedDelay, CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   inputModuleAlarmDelayErrorCheckCB,     NULL,          1},
};

STATIC configItem_t inputModuleConfigTable2[] = 
{
    {CONFIG_VSOT_INPUTMODULE_ENABLE,      (addr_t)&inputModuleData.inputModuleConfig[2][0].inputModuleEnable,     CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,           NULL,          2},
    {CONFIG_VSOT_INPUTMODULE_DEVICE_ALARM_DELAY, (addr_t)&inputModuleData.inputModuleConfig[2][0].inputModuleAlarmDelay, CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   inputModuleAlarmDelayErrorCheckCB,     NULL,          2},
    {CONFIG_VSOT_INPUTMODULE_DEVICE_ARMED_DELAY, (addr_t)&inputModuleData.inputModuleConfig[2][0].inputModuleArmedDelay, CONFIG_ITEM_DATA_INT32,              8,                   CONFIG_ITEM_ACCESS_NORMAL,   inputModuleAlarmDelayErrorCheckCB,     NULL,          2},
};


STATIC configErrNo_e inputModuleAlarmDelayErrorCheckCB(const char *value)
{
    if ((atoi(value) >= 0) && (atoi(value) <= 3600))
    {
        return CONF_OK;
    }

    return CONF_EVAL_OUT_OF_RANGE;
}

STATIC status_t inputModuleConfigGroupPreModifyCb(imAlarmMode_e mode, int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t inputModuleConfigGroupPostModifyCb(imAlarmMode_e mode, int32_t dataTableIndex)
{
    if (mode < IM_ALARM_MODE_DISARMED || mode > IM_ALARM_MODE_NIGHT || dataTableIndex < 0 || dataTableIndex >= inputModuleConfDateTotalNum)
    {
        vSotInfo(inputModuleConfigLogName,"index = [%d] error.", dataTableIndex);
        return ERROR;
    }

    if (TRUE == inputModuleEnableChanged[mode][dataTableIndex])
    {
        /*原先是关的，现在开了，需要检查是否是输入口触发*/
        if (inputModuleData.inputModuleConfig[mode][dataTableIndex].inputModuleEnable)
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
    return OK;
}

STATIC status_t inputModuleConfigGroupModifyCb(imAlarmMode_e mode, int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    vSotInputModuleConfig_t *group = (vSotInputModuleConfig_t *)groupCacheAddr;

    if (mode < IM_ALARM_MODE_DISARMED || mode > IM_ALARM_MODE_NIGHT || dataTableIndex < 0 || dataTableIndex >= inputModuleConfDateTotalNum)
    {
        vSotInfo(inputModuleConfigLogName,"%s: index = [%d] error.", __FUNCTION__, dataTableIndex);
        return ERROR;
    }

    if (NULL == group)
    {
        vSotInfo(inputModuleConfigLogName,"param error!");
        return ERROR;
    }
    
    inputModuleEnableChanged[mode][dataTableIndex] = FALSE;
    if (group->inputModuleEnable != inputModuleData.inputModuleConfig[mode][dataTableIndex].inputModuleEnable)
    {
        inputModuleEnableChanged[mode][dataTableIndex] = TRUE;
    }

    if (group->inputModuleArmedDelay != inputModuleData.inputModuleConfig[mode][dataTableIndex].inputModuleArmedDelay)
    {
        struct timespec startTime = {0};

        clock_gettime(CLOCK_MONOTONIC, &startTime);
        inputModuleSetArmedDelayTime(dataTableIndex, startTime);
    }
    return OK;
}

STATIC status_t inputModuleConfigGroupZeroPreModifyCb(int32_t dataTableIndex)
{
    return inputModuleConfigGroupPreModifyCb(0, dataTableIndex);
}

STATIC status_t inputModuleConfigGroupZeroPostModifyCb(int32_t dataTableIndex)
{
    return inputModuleConfigGroupPostModifyCb(0, dataTableIndex);
}

STATIC status_t inputModuleConfigGroupZeroModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return inputModuleConfigGroupModifyCb(0, dataTableIndex, groupCacheAddr, result);
}

STATIC status_t inputModuleConfigGroupOnePreModifyCb(int32_t dataTableIndex)
{
    return inputModuleConfigGroupPreModifyCb(1, dataTableIndex);
}

STATIC status_t inputModuleConfigGroupOnePostModifyCb(int32_t dataTableIndex)
{
    return inputModuleConfigGroupPostModifyCb(1, dataTableIndex);
}

STATIC status_t inputModuleConfigGroupOneModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return inputModuleConfigGroupModifyCb(1, dataTableIndex, groupCacheAddr, result);
}

STATIC status_t inputModuleConfigGroupSecondPreModifyCb(int32_t dataTableIndex)
{
    return inputModuleConfigGroupPreModifyCb(2, dataTableIndex);
}

STATIC status_t inputModuleConfigGroupSecondPostModifyCb(int32_t dataTableIndex)
{
    return inputModuleConfigGroupPostModifyCb(2, dataTableIndex);
}

STATIC status_t inputModuleConfigGroupSecondModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    return inputModuleConfigGroupModifyCb(2, dataTableIndex, groupCacheAddr, result);
}

STATIC configGroup_t inputModuleConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)inputModuleConfigGroupZeroModifyCb, 
    (configGroupPreModifyCb)inputModuleConfigGroupZeroPreModifyCb, 
    (configGroupPostModifyCb)inputModuleConfigGroupZeroPostModifyCb,
    NULL,
    NULL,
    NULL,
    NULL,
    },

    {1, FALSE, 
    (configGroupModifyCb)inputModuleConfigGroupOneModifyCb, 
    (configGroupPreModifyCb)inputModuleConfigGroupOnePreModifyCb, 
    (configGroupPostModifyCb)inputModuleConfigGroupOnePostModifyCb,
    NULL,
    NULL,
    NULL,
    NULL,
    },

    {2, FALSE, 
    (configGroupModifyCb)inputModuleConfigGroupSecondModifyCb, 
    (configGroupPreModifyCb)inputModuleConfigGroupSecondPreModifyCb, 
    (configGroupPostModifyCb)inputModuleConfigGroupSecondPostModifyCb,
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC void inputModuleConfigInitByDefault(int i)
{
    int32_t j = 0;

    if (i < 0 || i >= IM_SECURITY_MODE_NUM)
    {
        i = 0;
    }

    for (j = 0; j < inputModuleConfDateTotalNum; j++)
    {
        inputModuleData.inputModuleConfig[i][j].inputModuleEnable = 1;
        inputModuleData.inputModuleConfig[i][j].inputModuleAlarmDelay = 90;
        inputModuleData.inputModuleConfig[i][j].inputModuleArmedDelay = 90;
    }

    memset(inputModuleEnableChanged, 0, sizeof(inputModuleEnableChanged));
}

status_t inputModuleConfigModuleInit(int32_t nums)
{
    int i = 0;
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    inputModuleConfDateTotalNum = nums;

    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_INPUTMODULE_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_INPUTMODULE_ALIAS);
    addModuleAlias(&moduleAlias);

    for (i = 0; i < IM_SECURITY_MODE_NUM; i++)
    {
        configItem_t* currentTable = NULL;
        switch(i) {
            case 0: currentTable = inputModuleConfigTable0; break;
            case 1: currentTable = inputModuleConfigTable1; break;
            case 2: currentTable = inputModuleConfigTable2; break;
        }

        memset(&registry, 0, sizeof(moduleConfigRegistry_t));
        uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_VSOT_SECURITY_MODULE);
        snprintf(registry.subModuleName, sizeof(registry.subModuleName), "--InputModule List%d--:", i+1);
        uStrSafeCopy(registry.prefix, sizeof(registry.prefix), CONFIG_VSOT_INPUTMODULE_PREFIX);

        registry.itemTable = currentTable;
        registry.itemTotal = sizeof(inputModuleConfigTable0)/sizeof(configItem_t); // 每个表固定2项
        registry.dataTable = (addr_t)&inputModuleData.inputModuleConfig[i][0];
        registry.dataTableTotal = &inputModuleConfDateTotalNum;
        registry.dataTableSize = sizeof(vSotInputModuleConfig_t);
        registry.groupTable = &inputModuleConfigGroupTable[i];
        registry.groupTotal = 1;
        registry.initState = MODULE_CONFIG_INIT_NONE;
        registry.initByDefault = inputModuleConfigInitByDefault;
        registry.configModuleLockCb = inputModuleConfigModuleLockCb;
        registry.configModuleUnlockCb = inputModuleConfigModuleUnlockCb;

        moduleConfigRegister(&registry);
    }

    inputModuleArmedDelayTimeUpdate();
    return OK;
}

void inputModuleConfigModuleLockCb(void)
{
    if (NULL != gInputModuleSem)
    {
        semTake(gInputModuleSem, WAIT_FOREVER);
    }
}

void inputModuleConfigModuleUnlockCb(void)
{
    if (NULL != gInputModuleSem)
    {
        semGive(gInputModuleSem);
    }
}

status_t inputModuleConfigModuleUnInit()
{
    return moduleConfigUnregister(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUTMODULE_LIST);
}

status_t inputModuleConfigGetInputNums()
{
    return inputModuleConfDateTotalNum;
}

status_t inputModuleConfigGetInputEnable(imAlarmMode_e mode, int32_t index)
{
    if (mode < IM_ALARM_MODE_DISARMED || mode > IM_ALARM_MODE_NIGHT || index < 0 || index > inputModuleConfDateTotalNum)
    {
        vSotInfo(inputModuleConfigLogName,"%s: mode = %d, index = [%d] error.", __FUNCTION__, mode, index);
        return 0;
    }
    return inputModuleData.inputModuleConfig[mode][index].inputModuleEnable;
}

int32_t inputModuleConfigGetAlarmDelay(imAlarmMode_e mode, int32_t index)
{
    if (mode < IM_ALARM_MODE_DISARMED || mode > IM_ALARM_MODE_NIGHT || index < 0 || index > inputModuleConfDateTotalNum)
    {
        vSotInfo(inputModuleConfigLogName,"%s: mode = %d, index = %d error.", __FUNCTION__, mode, index);
        return 0;
    }
    return inputModuleData.inputModuleConfig[mode][index].inputModuleAlarmDelay;
}

void inputModuleConfigModuleSemInit(void)
{
    if (NULL == gInputModuleSem)
    {
        gInputModuleSem = semMCreate(SEM_Q_FIFO);
    }
}

void inputModuleConfigModuleSemUninit(void)
{
    if (NULL != gInputModuleSem)
    {
        semDelete(gInputModuleSem);
        gInputModuleSem = NULL;
    }
}

int32_t inputModuleConfigGetArmedDelay(imAlarmMode_e mode, int32_t index)
{
    if (mode < IM_ALARM_MODE_DISARMED || mode > IM_ALARM_MODE_NIGHT || index < 0 || index > inputModuleConfDateTotalNum)
    {
        vSotInfo(inputModuleConfigLogName,"%s: mode = %d, index = %d error.", __FUNCTION__, mode, index);
        return 0;
    }

    return inputModuleData.inputModuleConfig[mode][index].inputModuleArmedDelay;
}

status_t inputModuleSetArmedDelayTime(int32_t index, struct timespec startTime)
{
    if (index < 0 || index > inputModuleConfDateTotalNum)
    {
        vSotInfo(inputModuleConfigLogName,"%s: index = %d error.", __FUNCTION__, index);
        return ERROR;
    }

    gInputModuleArmedTime[index] = startTime;
    return 0;
}

status_t imSecurityArmedDelayHdl(imAlarmMode_e mode, int32_t index)
{
    if (mode < IM_ALARM_MODE_DISARMED || mode > IM_ALARM_MODE_NIGHT || index < 0 || index > inputModuleConfDateTotalNum)
    {
        vSotInfo(inputModuleConfigLogName,"%s: mode = %d, index = %d error.", __FUNCTION__, mode, index);
        return ERROR;
    }

    struct timespec endTime = {0};
    int32_t inputModuleArmedmDelay = inputModuleConfigGetArmedDelay(mode, index);

    clock_gettime(CLOCK_MONOTONIC, &endTime);
    if((endTime.tv_sec - gInputModuleArmedTime[index].tv_sec) < inputModuleArmedmDelay)
    {
        return ERROR;
    }

    return OK;
}

status_t inputModuleArmedDelayTimeUpdate()
{
    int i = 0;
    struct timespec startTime;

    clock_gettime(CLOCK_MONOTONIC, &startTime);

    for(i = 0; i < INPUT_NUMS_MAX; i ++)
    {
        inputModuleSetArmedDelayTime(i, startTime);
    }

    return OK;
}