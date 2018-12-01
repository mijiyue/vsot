/**
 * @file  sysInfoConfig.c
 * @brief system property config module
 * @author Candy 2018-12-03
 */

#include "sysInfoApi.h"
#include "configApi.h"
#include "configItemDefine.h"
#include "vSotBaseDefs.h"
#include "uString.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define VSOT_SYSINFO_MODULE_ALIAS         "sysInfo"
#define CONFIG_VSOT_MODULE_SYSINFO        "<PRODUCT CONFIG MODULE>"
#define CONFIG_VSOT_SYSINFO_INPUT_NUMS    "Input Nums        :"
#define CONFIG_VSOT_SYSINFO_OUTPUT_NUMS   "Output Nums       :"
#define CONFIG_VSOT_SYSINFO_TAMPER        "Support Tamper    :"
#define CONFIG_VSOT_SYSINFO_CARDREADER    "CardReader Nums   :"
#define CONFIG_VSOT_SYSINFO_DOOR_NUMS     "Door Nums         :"

typedef struct 
{
    int32_t supportInputNuns;   /**< 支持输入口的个数*/
    int32_t supportOutputNums;  /**< 支持输出口的个数*/
    int32_t supportTamper;      /**< 是否支持防拆*/
    int32_t supportCardReaderNums;  /**< 支持的读卡器的个数*/
    int32_t supportDoorNums;        /**< 支持的门锁的个数*/
}productConfig_t;

STATIC char *sysInfoConfigLogName = "vsot.sysInfo.config";
STATIC bool_t gSysInfoInitialized = FALSE; 

STATIC productConfig_t gSysInfoConfig;
STATIC int gSysInfoConfDateTotalNum = 1;
STATIC configItem_t gPropConfigTable[] = 
{
             /*name                        address                                            type             length                level                error check      dscp          group id  */
{CONFIG_VSOT_SYSINFO_INPUT_NUMS,     (addr_t)&gSysInfoConfig.supportInputNuns,        CONFIG_ITEM_DATA_INT32,     8,   CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_OUTPUT_NUMS,    (addr_t)&gSysInfoConfig.supportOutputNums,       CONFIG_ITEM_DATA_INT32,     8,   CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_TAMPER,         (addr_t)&gSysInfoConfig.supportTamper,           CONFIG_ITEM_DATA_INT32,     8,   CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_CARDREADER,     (addr_t)&gSysInfoConfig.supportCardReaderNums,   CONFIG_ITEM_DATA_INT32,     8,   CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
{CONFIG_VSOT_SYSINFO_DOOR_NUMS,      (addr_t)&gSysInfoConfig.supportDoorNums,         CONFIG_ITEM_DATA_INT32,     8,   CONFIG_ITEM_ACCESS_ONLY_IMPORT,       NULL,          NULL,          0},
};

#define SYSINFO_CONFIG_ITEM_NUM  (sizeof(gPropConfigTable) / sizeof(configItem_t))

STATIC void sysInfoConfigInitByDefault()
{
    memset(&gSysInfoConfig, 0, sizeof(productConfig_t));
	
    gSysInfoConfig.supportInputNuns = 0;
    gSysInfoConfig.supportOutputNums = 0;
    gSysInfoConfig.supportTamper = 0;
    gSysInfoConfig.supportCardReaderNums = 0;
    gSysInfoConfig.supportDoorNums = 0;
    
}

STATIC status_t sysInfoConfigInit()
{
	moduleConfigRegistry_t propRegistry;
    moduleAliasInfo_t moduleAlias;

    memset(&propRegistry, 0, sizeof(moduleConfigRegistry_t));
    
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_VSOT_MODULE_SYSINFO);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", VSOT_SYSINFO_MODULE_ALIAS);
    addModuleAlias(&moduleAlias);
    
    uStrSafeCopy(propRegistry.moduleName, sizeof(propRegistry.moduleName), CONFIG_VSOT_MODULE_SYSINFO);
    uStrSafeCopy(propRegistry.subModuleName, sizeof(propRegistry.subModuleName), "");
    uStrSafeCopy(propRegistry.prefix, sizeof(propRegistry.prefix), "");
    
    propRegistry.dataTable = (addr_t) &gSysInfoConfig;
    propRegistry.dataTableSize = sizeof(productConfig_t);
    propRegistry.dataTableTotal = &gSysInfoConfDateTotalNum;
    
    propRegistry.itemTable = gPropConfigTable;
    propRegistry.itemTotal = SYSINFO_CONFIG_ITEM_NUM;
    
    propRegistry.groupTable = NULL;
    propRegistry.groupTotal = 0;
    
    propRegistry.initByDefault = sysInfoConfigInitByDefault;
    propRegistry.initState = MODULE_CONFIG_INIT_NONE;
    
    if (moduleConfigRegister(&propRegistry) != OK)
    {
        vSotInfo(sysInfoConfigLogName, "sysInfo config register error!\n");
        return ERROR;
    }
	
    return OK;
}

STATIC status_t sysInfoConfigUninit()
{
    return moduleConfigUnregister(CONFIG_VSOT_MODULE_SYSINFO, "");
}

/**
 * @brief 获取系统支持的输入口的个数
 * @param void
 * @return 返回支持的输入口的个数
 */
int32_t sysInfoGetInputNums()
{
    return gSysInfoConfig.supportInputNuns;
}

/**
 * @brief 获取产品支持的输出口的个数
 * @param void
 * @return 返回产品支持的输出口的个数
 */
int32_t sysInfoGetOutputNums()
{
    return gSysInfoConfig.supportOutputNums;
}

/**
 * @brief 判断是否支持放错
 * @param void
 * @return 返回0不支持防拆，1支持防拆
 */
int32_t sysInfoGetTamperNums()
{
    return gSysInfoConfig.supportTamper;
}

/**
 * @brief 获取支持的读卡器的个数
 * @param void
 * @return 返回读卡器的个数
 */
int32_t sysInfoGetCardReaderNums()
{
    return gSysInfoConfig.supportCardReaderNums;
}

/**
 * @brief 获取支持的门锁的个数
 * @param void
 * @return 返回支持的门锁的个数
 */
int32_t sysInfoGetDoorNums()
{
    return gSysInfoConfig.supportDoorNums;
}

/**
 * @brief sysInfo模块初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoModuleInit()
{
    if (TRUE == gSysInfoInitialized)
    {
        vSotInfo(sysInfoConfigLogName, "sysInfo already init!\n");
        return OK;
    }

    sysInfoConfigInit();
    gSysInfoInitialized = TRUE;
    
    vSotDebug(sysInfoConfigLogName, "sysInfo init finished!\n");
    
    return OK;
}

/**
 * @brief sysInfo模块取消初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoModuleUnInit()
{
    if (FALSE == gSysInfoInitialized)
    {
        vSotInfo(sysInfoConfigLogName, "sysInfo already Uninit!\n");
        return OK;
    }

    sysInfoConfigUninit();
    gSysInfoInitialized = FALSE;
    
    vSotDebug(sysInfoConfigLogName, "sysInfo Uninit finished!\n");
    
    return OK;
}


