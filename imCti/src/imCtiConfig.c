/**
 * @file imCtiConfig.c
 * @brief imCti模块配置相关处理
 * @author Shawn 2019-01-16
 */

#include "imCtiApi.h"
#include "imCtiConfig.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "uString.h"
#include "uMem.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC configErrNo_e imCtiConfigUrlErrorCheckCb(const char *url);
STATIC addr_t imCtiConfigTableCopy(int32_t groupId, int32_t index);
STATIC void imCtiConfigTableDestroy(addr_t dataTable);

STATIC char *imCtiConfigLogName = "vsot.imCti.config";
STATIC imCtiConfig_t gImCtiConfig;
STATIC int32_t gImCtiConfDateTotalNum = 1;
STATIC bool_t gImCtiUartUrlChanged = FALSE;

STATIC configItem_t gImCtiConfigTable[] =
{
    /*name                                   address                          type                       length                         level                    error check                dscp         group id  */
    {CONFIG_VSOT_INPUT1_URL,        (addr_t)&gImCtiConfig.input[0],        CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_INPUT2_URL,        (addr_t)&gImCtiConfig.input[1],        CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_INPUT3_URL,        (addr_t)&gImCtiConfig.input[2],        CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_INPUT1_RST_URL,        (addr_t)&gImCtiConfig.rstInput[0],        CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_INPUT2_RST_URL,        (addr_t)&gImCtiConfig.rstInput[1],        CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_INPUT3_RST_URL,        (addr_t)&gImCtiConfig.rstInput[2],        CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_OUTPUT1_URL,       (addr_t)&gImCtiConfig.output[0],       CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_OUTPUT2_URL,       (addr_t)&gImCtiConfig.output[1],       CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_OUTPUT1_RST_URL,   (addr_t)&gImCtiConfig.rstOutput[0],    CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_OUTPUT2_RST_URL,   (addr_t)&gImCtiConfig.rstOutput[1],    CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_TAMPER_URL,        (addr_t)&gImCtiConfig.tamper,          CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_UART_URL,          (addr_t)&gImCtiConfig.uart,            CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_DSSKEY_URL,        (addr_t)&gImCtiConfig.dsskey,            CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_FLASH_LEVEL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_NOISE_URL,        (addr_t)&gImCtiConfig.noise,            CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_VMD_URL,           (addr_t)&gImCtiConfig.vmd,             CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_PERSON_DETECT_URL, (addr_t)&gImCtiConfig.personDetect,    CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
    {CONFIG_VSOT_KEYWORD_URL,       (addr_t)&gImCtiConfig.keyword,         CONFIG_ITEM_DATA_STRING,   MAX_IMCTI_URL_LEN,      CONFIG_ITEM_ACCESS_NORMAL,   imCtiConfigUrlErrorCheckCb,    NULL,          0},
};
#define IM_CTI_CONFIG_ITEM_NUM (sizeof(gImCtiConfigTable)/sizeof(configItem_t))

STATIC configErrNo_e imCtiConfigUrlErrorCheckCb(const char *url)
{
    return CONF_OK;
}

STATIC status_t imCtiConfigGroupPreModifyCb(int32_t dataTableIndex)
{
    return OK;
}

STATIC status_t imCtiConfigGroupPostModifyCb(int32_t dataTableIndex)
{
    if (dataTableIndex<0 || dataTableIndex>=gImCtiConfDateTotalNum)
    {
        vSotInfo(imCtiConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    if (TRUE == gImCtiUartUrlChanged)
    {
        uEventRaise(IM_EVENT_UART_URL_CHANGE_EVENT, NULL, NULL);
    }

    return OK;
}

STATIC status_t imCtiConfigGroupModifyCb(int32_t dataTableIndex, addr_t groupCacheAddr, addr_t result)
{
    imCtiConfig_t *group = (imCtiConfig_t *)groupCacheAddr;

    if (dataTableIndex<0 || dataTableIndex>=gImCtiConfDateTotalNum)
    {
        vSotInfo(imCtiConfigLogName, "index=[%d] error.", dataTableIndex);
        return ERROR;
    }

    if (NULL == group)
    {
        vSotInfo(imCtiConfigLogName, "param error!\n");
        return ERROR;
    }

    gImCtiUartUrlChanged = FALSE;

    if (NULL!=group->uart && NULL!=gImCtiConfig.uart && 0!=strcasecmp(group->uart, gImCtiConfig.uart))
    {
        gImCtiUartUrlChanged = TRUE;
    }

    return OK;
}

STATIC configGroup_t imCtiConfigGroupTable[] = 
{
    {0, FALSE, 
    (configGroupModifyCb)imCtiConfigGroupModifyCb, 
    (configGroupPreModifyCb)imCtiConfigGroupPreModifyCb, 
    (configGroupPostModifyCb)imCtiConfigGroupPostModifyCb, 
    NULL,
    NULL,
    NULL,
    NULL,
    },
};


status_t imCtiConfigModuleInit()
{
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;
    char configName[CONFIG_ITEM_VALUE_LEN_MAX] = {0};

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_IMCTI_LIST);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_VSOT_IMCTI_ALIAS);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_MODULE_CTI);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_VSOT_IMCTI_LIST);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    
    registry.dataTable = (addr_t)&gImCtiConfig;
    registry.dataTableSize = sizeof(imCtiConfig_t);
    registry.dataTableTotal = &gImCtiConfDateTotalNum;
    registry.itemTable = gImCtiConfigTable;
    registry.itemTotal = IM_CTI_CONFIG_ITEM_NUM;
    registry.groupTable = imCtiConfigGroupTable;
    registry.groupTotal = sizeof(imCtiConfigGroupTable)/sizeof(configGroup_t);

    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = imCtiConfigTableCopy;
    registry.dataTableDestoryCb = imCtiConfigTableDestroy;
    
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(imCtiConfigLogName, "imCti config register error!\n");
        return ERROR;
    }

    if(NULL != gImCtiConfig.dsskey && 0<strlen(gImCtiConfig.dsskey))
    {
        configItemValueSet(CONFIG_MODULE_CTI, "", CONFIG_CTI_KEY_TRIGGER_URL, gImCtiConfig.dsskey);
        configApply();
    }

    return OK;
}

status_t imCtiConfigModuleUninit()
{
    return moduleConfigUnregister(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST);
}

STATIC addr_t imCtiConfigTableCopy(int32_t groupId, int32_t index)
{
    int32_t inputNums = 0;
    int32_t outputNums = 0;
    imCtiConfig_t *dataTable = NULL;

    inputNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_INPUT_NUMS);
    outputNums = configItemValueGetInteger(CONFIG_VSOT_MODULE_SYSINFO, "", CONFIG_VSOT_SYSINFO_OUTPUT_NUMS);

    if (inputNums<0 || outputNums<0)
    {
        return NULL;
    }

    inputNums = (inputNums>IMCTI_INPUT_NUMS_MAX ? IMCTI_INPUT_NUMS_MAX : inputNums);
    outputNums = (outputNums>IMCTI_OUTPUT_NUMS_MAX ? IMCTI_OUTPUT_NUMS_MAX : outputNums);
    
    dataTable = (imCtiConfig_t *)uMalloc(sizeof(imCtiConfig_t));
    if (NULL == dataTable)
    {
        return NULL;
    }

    while (inputNums)
    {
        dataTable->input[inputNums-1] = uStrGetCopy(gImCtiConfig.input[inputNums-1]);
        dataTable->rstInput[inputNums-1] = uStrGetCopy(gImCtiConfig.rstInput[inputNums-1]);
        inputNums--;
    }

    while (outputNums)
    {
        dataTable->output[outputNums-1] = uStrGetCopy(gImCtiConfig.output[outputNums-1]);
        dataTable->rstOutput[outputNums-1] = uStrGetCopy(gImCtiConfig.rstOutput[outputNums-1]);
        outputNums--;
    }
    
    dataTable->tamper = uStrGetCopy(gImCtiConfig.tamper);
    dataTable->uart   = uStrGetCopy(gImCtiConfig.uart);
    dataTable->dsskey   = uStrGetCopy(gImCtiConfig.dsskey);
    dataTable->noise   = uStrGetCopy(gImCtiConfig.noise);
    dataTable->vmd   = uStrGetCopy(gImCtiConfig.vmd);
    dataTable->personDetect   = uStrGetCopy(gImCtiConfig.personDetect);
    dataTable->keyword = uStrGetCopy(gImCtiConfig.keyword);
    return (addr_t)dataTable;    
}

STATIC void imCtiConfigTableDestroy(addr_t dataTable)
{
    int32_t index = 0;
    imCtiConfig_t *tmp = NULL;

    tmp = (imCtiConfig_t *)dataTable;

    if (NULL != tmp)
    {
        for (index = 0; index<IMCTI_INPUT_NUMS_MAX; index++)
        {
            uFree(tmp->input[index]);
            uFree(tmp->rstInput[index]);
        }

        for (index = 0; index<IMCTI_OUTPUT_NUMS_MAX; index++)
        {
            uFree(tmp->output[index]);
            uFree(tmp->rstOutput[index]);
        }
        
        uFree(tmp->tamper);
        uFree(tmp->uart);
        uFree(tmp->dsskey);
        uFree(tmp->noise);
        uFree(tmp->vmd);
        uFree(tmp->personDetect);
        uFree(tmp->keyword);
        uFree(tmp);
    }
}

status_t imCtiConfigActionUrlGet(imCtiActionUrlType_e type, char *url, int32_t maxLen)
{    
    if (NULL==url)
    {
        return ERROR;
    }

    switch(type)
    {
        case VSOT_ACTION_URL_INPUT1:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.input[0]);
            break;
        }
        case VSOT_ACTION_URL_INPUT2:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.input[1]);
            break;
        }
        case VSOT_ACTION_URL_INPUT3:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.input[2]);
            break;
        }
        case VSOT_ACTION_URL_RST_INPUT1:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.rstInput[0]);
            break;
        }
        case VSOT_ACTION_URL_RST_INPUT2:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.rstInput[1]);
            break;
        }
        case VSOT_ACTION_URL_RST_INPUT3:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.rstInput[2]);
            break;
        }
        case VSOT_ACTION_URL_OUTPUT1:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.output[0]);
            break;
        }
        case VSOT_ACTION_URL_OUTPUT2:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.output[1]);
            break;
        }
        case VSOT_ACTION_URL_RST_OUTPUT1:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.rstOutput[0]);
            break;
        } 
        case VSOT_ACTION_URL_RST_OUTPUT2:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.rstOutput[1]);
            break;
        }
        case VSOT_ACTION_URL_TAMPER:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.tamper);
            break;
        }
        case VSOT_ACTION_URL_UART:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.uart);
            break;
        }
        case VSOT_ACTION_URL_NOISE:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.noise);
            break;
        }
        case VSOT_ACTION_URL_VMD:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.vmd);
            break;
        }
        case VSOT_ACTION_URL_PERSON_DETECT:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.personDetect);
            break;
        }
        case VSOT_ACTION_URL_KEYWORD:
        {
            uStrSafeCopy(url, maxLen, gImCtiConfig.keyword);
            break;
        }
        default:
            vSotDebug(imCtiConfigLogName, "no such action type = [%d]\n", type);
            return ERROR;
    }

    vSotDebug(imCtiConfigLogName, "type = [%d], url = [%s].\n", type, url);
    
    return OK;
}

