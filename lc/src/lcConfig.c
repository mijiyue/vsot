/**
 * @file lcConfig.c
 * @brief lift Control模块配置相关的处理
 * @author lwq 2025-9-13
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
#include "logApi.h"
#include "mmiApi.h"
#include "nmApi.h"
#include "propApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <stddef.h>

#include "lcApi.h"
#include "lcConfig.h"

STATIC char *liftControlConfigLogName = "vsot.liftControl.config";

STATIC SEM_ID gliftControlConfigModuleSem = NULL;

STATIC configErrNo_e liftControlServerIpErrorCheckCB(const char *value);
STATIC configErrNo_e liftControlServerPortErrorCheckCB(const char *value);
STATIC configErrNo_e liftControlUsernameErrorCheckCB(const char *value);
STATIC configErrNo_e liftControlPasswdErrorCheckCB(const char *value);
STATIC configErrNo_e liftControlFloorNoParameterErrorCheckCB(const char *value);
STATIC configErrNo_e liftControlUrlCheckCB(const char *value);
STATIC configErrNo_e liftControlFloorCheckCB(const char *value);
STATIC configErrNo_e liftControlOpenTimeCheckCB(const char *value);
STATIC configErrNo_e liftControlLiftEnableErrorCheckCB(const char *value);

STATIC int32_t liftControlListNum = 1;       
STATIC vSotLiftControlConfig_t gLiftControlConfig;
STATIC configItem_t gliftControlConfigTable[] = 
{
           /*name                                     address                                                        type                    length                           level                       error check        dscp         group id  */
{CONFIG_LC_SERVER1_IP,                  (addr_t)&gLiftControlConfig.server1Ip,               CONFIG_ITEM_DATA_STRING,        IP_LEN_MAX,                CONFIG_ITEM_ACCESS_NORMAL,   liftControlServerIpErrorCheckCB,        NULL,          0},    
{CONFIG_LC_SERVER1_PORT,                (addr_t)&gLiftControlConfig.server1Port,             CONFIG_ITEM_DATA_INT32,         8,                         CONFIG_ITEM_ACCESS_NORMAL,   liftControlServerPortErrorCheckCB,      NULL,          0},
{CONFIG_LC_LIFT1_ENABLE,                (addr_t)&gLiftControlConfig.enableLift1,             CONFIG_ITEM_DATA_INT32,         8,                         CONFIG_ITEM_ACCESS_NORMAL,   liftControlLiftEnableErrorCheckCB,      NULL,          0},    
{CONFIG_LC_LIFT1_USERNAME,              (addr_t)&gLiftControlConfig.lift1UserName,           CONFIG_ITEM_DATA_STRING,        USERNAME_LEN_MAX,          CONFIG_ITEM_ACCESS_NORMAL,   liftControlUsernameErrorCheckCB,        NULL,          0},
{CONFIG_LC_LIFT1_PASSWD,                (addr_t)&gLiftControlConfig.lift1Passwd,             CONFIG_ITEM_DATA_STRING,        PASSWORD_LEN_MAX,          CONFIG_ITEM_ACCESS_NORMAL,   liftControlPasswdErrorCheckCB,          NULL,          0},
{CONFIG_LC_SERVER2_IP,                  (addr_t)&gLiftControlConfig.server2Ip,               CONFIG_ITEM_DATA_STRING,        IP_LEN_MAX,                CONFIG_ITEM_ACCESS_NORMAL,   liftControlServerIpErrorCheckCB,        NULL,          0},    
{CONFIG_LC_SERVER2_PORT,                (addr_t)&gLiftControlConfig.server2Port,             CONFIG_ITEM_DATA_INT32,         8,                         CONFIG_ITEM_ACCESS_NORMAL,   liftControlServerPortErrorCheckCB,      NULL,          0},
{CONFIG_LC_LIFT2_ENABLE,                (addr_t)&gLiftControlConfig.enableLift2,             CONFIG_ITEM_DATA_INT32,         8,                         CONFIG_ITEM_ACCESS_NORMAL,   liftControlLiftEnableErrorCheckCB,      NULL,          0},    
{CONFIG_LC_LIFT2_USERNAME,              (addr_t)&gLiftControlConfig.lift2UserName,           CONFIG_ITEM_DATA_STRING,        USERNAME_LEN_MAX,          CONFIG_ITEM_ACCESS_NORMAL,   liftControlUsernameErrorCheckCB,        NULL,          0},
{CONFIG_LC_LIFT2_PASSWD,                (addr_t)&gLiftControlConfig.lift2Passwd,             CONFIG_ITEM_DATA_STRING,        PASSWORD_LEN_MAX,          CONFIG_ITEM_ACCESS_NORMAL,   liftControlPasswdErrorCheckCB,          NULL,          0},
{CONFIG_LC_FLOOR_NO_PARAMETER,          (addr_t)&gLiftControlConfig.floorNoParameter,        CONFIG_ITEM_DATA_STRING,        FLOOR_NO_PARAMETER_LEN_MAX,CONFIG_ITEM_ACCESS_NORMAL,   liftControlFloorNoParameterErrorCheckCB,NULL,          0},
{CONFIG_LC_URL_TO_TRIGER_SPECIFIC_FLOOR,(addr_t)&gLiftControlConfig.urlToTrigerSpecificFloor,CONFIG_ITEM_DATA_STRING,        LIFT_URL_LEN_MAX,          CONFIG_ITEM_ACCESS_NORMAL,   liftControlUrlCheckCB,                  NULL,          0},
{CONFIG_LC_URL_TO_TRIGER_ALL_FLOORS,    (addr_t)&gLiftControlConfig.urlToTrigerAllFloors,    CONFIG_ITEM_DATA_STRING,        LIFT_URL_LEN_MAX,          CONFIG_ITEM_ACCESS_NORMAL,   liftControlUrlCheckCB,                  NULL,          0},
{CONFIG_LC_URL_TO_CLOSE_ALL_FLOORS,     (addr_t)&gLiftControlConfig.urlToCloseAllFloors,     CONFIG_ITEM_DATA_STRING,        LIFT_URL_LEN_MAX,          CONFIG_ITEM_ACCESS_NORMAL,   liftControlUrlCheckCB,                  NULL,          0},
{CONFIG_LC_BEGIN_FLOOR,                 (addr_t)&gLiftControlConfig.beginFloor,              CONFIG_ITEM_DATA_INT32,         8,                         CONFIG_ITEM_ACCESS_NORMAL,   liftControlFloorCheckCB,                NULL,          0},
{CONFIG_LC_OPEN_TIME,                   (addr_t)&gLiftControlConfig.openTime,                CONFIG_ITEM_DATA_INT32,         8,                         CONFIG_ITEM_ACCESS_NORMAL,   liftControlOpenTimeCheckCB,             NULL,          0},
};


STATIC configErrNo_e liftControlIndoorEnableCheckCB(const char *value);
STATIC configErrNo_e liftControlIndoorIconCheckCB(const char *value);
STATIC configErrNo_e liftControlIndoorLableCheckCB(const char *value);
STATIC configErrNo_e liftControlIndoorUrlCheckCB(const char *value);

STATIC int32_t liftControlIndoorLiftNum = LIFT_CONTROL_LIFT_MAX;
STATIC vSotLiftControlIndoorConfig_t gLiftControlIndoorConfig[LIFT_CONTROL_LIFT_MAX];
STATIC configItem_t gliftControlIndoorConfigTable[] = 
{
           /*name                                     address                                                type                   length                           level                       error check                      dscp         group id  */
{CONFIG_LC_INDOOR_LIFT_ENABLE,           (addr_t)&gLiftControlIndoorConfig[0].liftEnable,           CONFIG_ITEM_DATA_INT32,         8,                           CONFIG_ITEM_ACCESS_NORMAL,   liftControlIndoorEnableCheckCB,        NULL,          0},    
{CONFIG_LC_INDOOR_LIFT_ICON,             (addr_t)&gLiftControlIndoorConfig[0].liftIcon,             CONFIG_ITEM_DATA_INT32,         8,                           CONFIG_ITEM_ACCESS_NORMAL,   liftControlIndoorIconCheckCB,          NULL,          0},
{CONFIG_LC_INDOOR_LIFT_LABLE,            (addr_t)&gLiftControlIndoorConfig[0].liftLable,            CONFIG_ITEM_DATA_STRING,        LIFT_LABLE_LEN_MAX,          CONFIG_ITEM_ACCESS_NORMAL,   liftControlIndoorLableCheckCB,         NULL,          0},    
{CONFIG_LC_INDOOR_LIFT_HTTP_URL,         (addr_t)&gLiftControlIndoorConfig[0].liftHttpUrl,          CONFIG_ITEM_DATA_STRING,        LIFT_HTTP_URL_LEN_MAX,       CONFIG_ITEM_ACCESS_NORMAL,   liftControlIndoorUrlCheckCB,           NULL,          0},    
};

STATIC vSotLiftControlCommonConfig_t gLiftControlCommonConfig;

STATIC configItem_t gliftControlCommomConfigTable[] = 
{
           /*name                                     address                                                type                    length                              level                       error check                      dscp         group id  */
{CONFIG_LC_DEVICE_LOCATION,              (addr_t)&gLiftControlCommonConfig.deviceLocation,           CONFIG_ITEM_DATA_INT32,         8,                           CONFIG_ITEM_ACCESS_NORMAL,   liftControlFloorCheckCB,               NULL,          0},
{CONFIG_LC_LIFT_POSITION,                (addr_t)&gLiftControlCommonConfig.liftPosition,             CONFIG_ITEM_DATA_INT32,         8,                           CONFIG_ITEM_ACCESS_NORMAL,   checkBoxErrorCheckCB,            NULL,          0},
};


STATIC configErrNo_e liftControlBrandErrorCheckCB(const char *value)
{
    if (value == NULL) 
    {
        return CONF_EVAL_ILLEGAL;
    }

    if (strlen(value) >= BRAND_NAME_LEN_MAX)
    {
        return CONF_EVAL_TOO_LONG;
    }

    return CONF_OK;
}

STATIC configErrNo_e liftControlServerIpErrorCheckCB(const char *value)
{
    if (value == NULL) 
    {
        return CONF_EVAL_ILLEGAL;
    }
    
    if (strlen(value) >= IP_LEN_MAX)
    {
        return CONF_EVAL_TOO_LONG;
    }

    return CONF_OK;
}

STATIC configErrNo_e liftControlLiftEnableErrorCheckCB(const char *value)
{
    if (value == NULL) {
        return CONF_EVAL_ILLEGAL;
    }

    if (strcmp(value, "0") == 0 ||
        strcmp(value, "1") == 0) {
        return CONF_OK;
    }

    return CONF_EVAL_INVALID;
}

STATIC configErrNo_e liftControlServerPortErrorCheckCB(const char *value)
{
    int i;
    if (value == NULL) {
        return CONF_EVAL_ILLEGAL;
    }

    int len = strlen(value);
    if (len == 0 || len > 5) {
        return CONF_EVAL_INVALID;
    }

    for (i = 0; i < len; i++) {
        if (!isdigit((unsigned char)value[i])) {
            return CONF_EVAL_INVALID;
        }
    }

    char *endptr;
    long port = strtol(value, &endptr, 10);
    if (*endptr != '\0') {  // 确保没有多余字符
        return CONF_EVAL_INVALID;
    }

    if (port < 1 || port > 65535) {  // 建议排除 0
        return CONF_EVAL_OUT_OF_RANGE;
    }
    return CONF_OK;
}

STATIC configErrNo_e liftControlUsernameErrorCheckCB(const char *value)
{
    if (value == NULL) {
        return CONF_EVAL_ILLEGAL;
    }

    if (strlen(value) >= USERNAME_LEN_MAX)
    {
        return CONF_EVAL_TOO_LONG;
    }
    
    return CONF_OK;
}

STATIC configErrNo_e liftControlPasswdErrorCheckCB(const char *value)
{
    if (value == NULL) {
        return CONF_EVAL_ILLEGAL;
    }

    if (strlen(value) >= PASSWORD_LEN_MAX)
    {
        return CONF_EVAL_TOO_LONG;
    }

    return CONF_OK;
}

STATIC configErrNo_e liftControlFloorNoParameterErrorCheckCB(const char *value)
{
    if (value == NULL) {
        return CONF_EVAL_ILLEGAL;
    }

    if (strlen(value) >= FLOOR_NO_PARAMETER_LEN_MAX)
    {
        return CONF_EVAL_TOO_LONG;
    }

    return CONF_OK;
}

STATIC configErrNo_e liftControlUrlCheckCB(const char *value)
{
    if (value == NULL) {
        return CONF_EVAL_ILLEGAL;
    }

    if (strlen(value) >= URL_LEN_MAX)
    {
        return CONF_EVAL_TOO_LONG;
    }

    return CONF_OK;
}

STATIC configErrNo_e liftControlFloorCheckCB(const char *value)
{
    if (!value || !*value) return CONF_EVAL_ILLEGAL;  // 空指针或空串

    char *endptr;
    long num = strtol(value, &endptr, 10);

    // 检查整个字符串都被解析
    if (*endptr != '\0') return CONF_EITEM_NOT_FOUND;

    if (!(num >= -10 && num <= 128))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e liftControlOpenTimeCheckCB(const char *value)
{
    if (!value || !*value) return CONF_EVAL_ILLEGAL;  // 空指针或空串

    char *endptr;
    long num = strtol(value, &endptr, 10);

    // 检查整个字符串都被解析
    if (*endptr != '\0') return CONF_EITEM_NOT_FOUND;

    if (!(num >= 1 && num <= 65535))
    {
        return CONF_EVAL_OUT_OF_RANGE;
    }

    return CONF_OK;
}

STATIC configErrNo_e liftControlIndoorEnableCheckCB(const char *value)
{
    if (value == NULL) {
        return CONF_EVAL_ILLEGAL;
    }

    if (strcmp(value, "0") == 0 ||
        strcmp(value, "1") == 0) {
        return CONF_OK;
    }

    return CONF_EVAL_INVALID;
}

STATIC configErrNo_e liftControlIndoorIconCheckCB(const char *value)
{
    if (value == NULL) {
        return CONF_EVAL_ILLEGAL;
    }

    char *endptr = NULL;
    long val = strtol(value, &endptr, 10);

    if (*endptr != '\0') {
        return CONF_EVAL_INVALID;
    }

    if (val >= 0 && val <= 2) {
        return CONF_OK;
    }

    return CONF_EVAL_INVALID;
}

STATIC configErrNo_e liftControlIndoorLableCheckCB(const char *value)
{
    if (value == NULL) {
        return CONF_EVAL_ILLEGAL;
    }

    if (strlen(value) >= LIFT_LABLE_LEN_MAX)
    {
        return CONF_EVAL_TOO_LONG;
    }

    return CONF_OK;
}

addr_t getLiftControlServer1Ip()
{
    if (gLiftControlConfig.server1Ip == NULL) 
    {
        return "";
    }
    return gLiftControlConfig.server1Ip;
}

addr_t getLiftControlServer2Ip()
{
    if (gLiftControlConfig.server2Ip == NULL) 
    {
        return "";
    }
    return gLiftControlConfig.server2Ip;
}

int32_t getLiftControlServer1Port()
{
    return gLiftControlConfig.server1Port;
}

int32_t getLiftControlServer2Port()
{
    return gLiftControlConfig.server2Port;
}

int32_t getLiftControlLift1Enable()
{
    return gLiftControlConfig.enableLift1;
}

int32_t getLiftControlLift2Enable()
{
    return gLiftControlConfig.enableLift2;
}

addr_t getLiftControlLift1UserName()
{
    if (gLiftControlConfig.lift1UserName == NULL) 
    {
        return "";
    }
    return gLiftControlConfig.lift1UserName;
}

addr_t getLiftControlLift2UserName()
{
    if (gLiftControlConfig.lift2UserName == NULL) 
    {
        return "";
    }
    return gLiftControlConfig.lift2UserName;
}

addr_t getLiftControlLift1Passwd()
{
    if (gLiftControlConfig.lift1Passwd == NULL) 
    {
        return "";
    }
    return gLiftControlConfig.lift1Passwd;
}

addr_t getLiftControlLift2Passwd()
{
    if (gLiftControlConfig.lift2Passwd == NULL) 
    {
        return "";
    }
    return gLiftControlConfig.lift2Passwd;
}

addr_t getLiftControlFloorNoParameter()
{
    if (gLiftControlConfig.floorNoParameter == NULL) 
    {
        return "";
    }
    return gLiftControlConfig.floorNoParameter;
}

addr_t getLiftControlUrlToTrigerSpecificFloor()
{
    if (gLiftControlConfig.urlToTrigerSpecificFloor == NULL) 
    {
        return "";
    }
    return gLiftControlConfig.urlToTrigerSpecificFloor;
}

addr_t getLiftControlUrlToTrigerAllFloors()
{
    if (gLiftControlConfig.urlToTrigerAllFloors == NULL) 
    {
        return "";
    }
    return gLiftControlConfig.urlToTrigerAllFloors;
}

addr_t getLiftControlUrlToCloseAllFloors()
{
    if (gLiftControlConfig.urlToCloseAllFloors == NULL) 
    {
        return "";
    }
    return gLiftControlConfig.urlToCloseAllFloors;
}

int32_t getLiftControlBeginFloor()
{
    return gLiftControlConfig.beginFloor;
}

int32_t getLiftControlDeviceLocation()
{
    return gLiftControlCommonConfig.deviceLocation;
}

int32_t getLiftControlPosition()
{
    return gLiftControlCommonConfig.liftPosition;
}

int32_t getLiftControlOpenTime()
{
    return gLiftControlConfig.openTime;
}

int32_t getIndoorLiftControlLiftEnable(int32_t index)
{
    index -=1;
    if(index >= 0 && index < LIFT_CONTROL_LIFT_MAX)
    {
        return gLiftControlIndoorConfig[index].liftEnable;
    }
    else
    {
        return ERROR;
    }
}

int32_t getIndoorLiftControlLiftIcon(int32_t index)
{
    index -=1;
    if(index >= 0 && index < LIFT_CONTROL_LIFT_MAX)
    {
        return gLiftControlIndoorConfig[index].liftIcon;
    }
    else
    {
        return ERROR;
    }

}

addr_t getIndoorLiftControlLiftLable(int32_t index)
{
    index -=1;
    if(index >= 0 && index < LIFT_CONTROL_LIFT_MAX)
    {
        if (gLiftControlIndoorConfig[index].liftLable == NULL) 
        {
            return "";
        }
        return gLiftControlIndoorConfig[index].liftLable;
    }
    else
    {
        return "";
    }
}

addr_t getIndoorLiftControlLiftHttpUrl(int32_t index)
{
    index -=1;
    if(index >= 0 && index < LIFT_CONTROL_LIFT_MAX)
    {
        if (gLiftControlIndoorConfig[index].liftHttpUrl == NULL) 
        {
            return "";
        }
        return gLiftControlIndoorConfig[index].liftHttpUrl;
    }
    else
    {
        return "";
    }
}

STATIC configErrNo_e liftControlIndoorUrlCheckCB(const char *value)
{
    if (value == NULL) {
        return CONF_EVAL_ILLEGAL;
    }

    if (strlen(value) >= LIFT_HTTP_URL_LEN_MAX)
    {
        return CONF_EVAL_TOO_LONG;
    }
    
    return CONF_OK;
}

STATIC status_t liftControlIndoorDataTableInit()
{
    memset(&gLiftControlIndoorConfig, 0, sizeof(vSotLiftControlIndoorConfig_t) * LIFT_CONTROL_LIFT_MAX);
    return OK;
}


STATIC status_t liftControlDataTableInit()
{
    memset(&gLiftControlConfig, 0, sizeof(gLiftControlConfig));
    return OK;
}

STATIC configGroup_t liftControlConfigGroupTable[] = 
{
    {0, FALSE, NULL, NULL ,NULL ,
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC configGroup_t liftControlIndoorConfigGroupTable[] = 
{
    {0, FALSE, NULL, NULL ,NULL ,
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC configGroup_t liftControlCommonConfigGroupTable[] = 
{
    {0, FALSE, NULL, NULL ,NULL ,
    NULL,
    NULL,
    NULL,
    NULL,
    },
};

STATIC addr_t liftControlConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotLiftControlConfig_t *dataTable;

    dataTable = (vSotLiftControlConfig_t *)uMalloc(sizeof(vSotLiftControlConfig_t));
    if (NULL == dataTable)
    {
        logDebug(liftControlConfigLogName, "%s dataTable uMalloc fail!\n", __FUNCTION__);
        return NULL;
    }

    *dataTable = gLiftControlConfig;
    dataTable->lift1UserName = uStrGetCopy(gLiftControlConfig.lift1UserName);
    dataTable->lift1Passwd = uStrGetCopy(gLiftControlConfig.lift1Passwd);
    dataTable->lift2UserName = uStrGetCopy(gLiftControlConfig.lift2UserName);
    dataTable->lift2Passwd = uStrGetCopy(gLiftControlConfig.lift2Passwd);
    dataTable->server1Ip = uStrGetCopy(gLiftControlConfig.server1Ip);
    dataTable->server2Ip = uStrGetCopy(gLiftControlConfig.server2Ip);
    dataTable->floorNoParameter = uStrGetCopy(gLiftControlConfig.floorNoParameter);
    dataTable->urlToCloseAllFloors = uStrGetCopy(gLiftControlConfig.urlToCloseAllFloors);
    dataTable->urlToTrigerAllFloors = uStrGetCopy(gLiftControlConfig.urlToTrigerAllFloors);
    dataTable->urlToTrigerSpecificFloor = uStrGetCopy(gLiftControlConfig.urlToTrigerSpecificFloor);
    return (addr_t)dataTable;  
}


STATIC addr_t liftControlIndoorConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotLiftControlIndoorConfig_t *dataTable;

    dataTable = (vSotLiftControlIndoorConfig_t *)uMalloc(sizeof(vSotLiftControlIndoorConfig_t));
    if (!dataTable) {
        logDebug(liftControlConfigLogName, "%s dataTable uMalloc fail!\n", __FUNCTION__);
        return NULL;
    }

    if (index>=0 && index < liftControlIndoorLiftNum)
    {
        *dataTable = gLiftControlIndoorConfig[index];
        dataTable->liftLable = uStrGetCopy(gLiftControlIndoorConfig[index].liftLable);
        dataTable->liftHttpUrl = uStrGetCopy(gLiftControlIndoorConfig[index].liftHttpUrl);
    }
    return (addr_t)dataTable;
}

STATIC addr_t liftControlCommonConfigTableCopyCb(int32_t groupId, int32_t index)
{
    vSotLiftControlCommonConfig_t *dataTable;

    dataTable = (vSotLiftControlCommonConfig_t *)uMalloc(sizeof(vSotLiftControlCommonConfig_t));
    if (!dataTable) {
        logDebug(liftControlConfigLogName, "%s dataTable uMalloc fail!\n", __FUNCTION__);
        return NULL;
    }
    *dataTable = gLiftControlCommonConfig;

    return (addr_t)dataTable;
}


STATIC void liftControlConfigTableDestroyCb(addr_t dataTable)
{
    vSotLiftControlConfig_t *tmp;
    tmp = (vSotLiftControlConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->lift1UserName);
        uFree(tmp->lift1Passwd);
        uFree(tmp->lift2UserName);
        uFree(tmp->lift2Passwd);
        uFree(tmp->server1Ip);
        uFree(tmp->server2Ip);
        uFree(tmp->floorNoParameter);
        uFree(tmp->urlToCloseAllFloors);
        uFree(tmp->urlToTrigerAllFloors);
        uFree(tmp->urlToTrigerSpecificFloor);
        uFree(tmp);
    }
}

STATIC void liftControlIndoorConfigTableDestroyCb(addr_t dataTable)
{
    vSotLiftControlIndoorConfig_t *tmp;
    tmp = (vSotLiftControlIndoorConfig_t *)dataTable;
    if (NULL != tmp)
    {
        uFree(tmp->liftLable);
        uFree(tmp->liftHttpUrl);
        uFree(tmp);
    }
}

STATIC void liftControlCommonConfigTableDestroyCb(addr_t dataTable)
{
    vSotLiftControlCommonConfig_t *tmp;
    tmp = (vSotLiftControlCommonConfig_t *)dataTable;
}

STATIC void liftControlConfigInitByDefault(int32_t groupId)
{
    memset(&gLiftControlConfig, 0, sizeof(vSotLiftControlConfig_t));
    gLiftControlConfig.server1Port = LIFT_CONTROL_SERVER_PORT_DEFAULT;
    gLiftControlConfig.server2Port = LIFT_CONTROL_SERVER_PORT_DEFAULT;
    gLiftControlConfig.enableLift1 = LIFT_CONTROL_LIFT_ENABLE_DEFAULT;
    gLiftControlConfig.enableLift2 = LIFT_CONTROL_LIFT_ENABLE_DEFAULT;
    gLiftControlConfig.beginFloor  = LIFT_CONTROL_BEGIN_FLOOR_DEFAULT;
    gLiftControlConfig.openTime = LIFT_CONTROL_OPEN_ACCESS_TIME_DEFAULT;

    gLiftControlConfig.server1Ip = uStrGetCopy(LIFT_CONTROL_SERVER_IP_DEFAULT);
    gLiftControlConfig.server2Ip = uStrGetCopy(LIFT_CONTROL_SERVER_IP_DEFAULT);
    gLiftControlConfig.lift1UserName = uStrGetCopy(LIFT_CONTROL_USERNAME_DEFAULT);
    gLiftControlConfig.lift1Passwd = uStrGetCopy(LIFT_CONTROL_PASSWD_DEFAULT);
    gLiftControlConfig.lift2UserName = uStrGetCopy(LIFT_CONTROL_USERNAME_DEFAULT);
    gLiftControlConfig.lift2Passwd = uStrGetCopy(LIFT_CONTROL_PASSWD_DEFAULT);
    gLiftControlConfig.floorNoParameter = uStrGetCopy(LIFT_CONTROL_FLOOR_NO_PARAMETER_DEFAULT);
    gLiftControlConfig.urlToTrigerAllFloors = uStrGetCopy(LIFT_CONTROL_URL_TRIGER_ALL_FLOORS_DEFAULT);  
    gLiftControlConfig.urlToTrigerSpecificFloor = uStrGetCopy(LIFT_CONTROL_URL_TRIGER_SPECIFIC_FLOOR_DEFAULT);
    gLiftControlConfig.urlToCloseAllFloors = uStrGetCopy(LIFT_CONTROL_URL_CLOSE_ALL_FLOORS_DEFAULT);

    return;
}

STATIC void liftControlIndoorConfigInitByDefault(int32_t groupId)
{
    memset(&gLiftControlIndoorConfig, 0, sizeof(vSotLiftControlIndoorConfig_t) * LIFT_CONTROL_LIFT_MAX);

    gLiftControlIndoorConfig[0].liftEnable = LIFT_CONTROL_INDOOR_LIFT_ENABLE_DEFAULT;
    gLiftControlIndoorConfig[0].liftIcon   = LIFT_DIR_BOTH;
    gLiftControlIndoorConfig[0].liftLable =  uMalloc(LIFT_LABLE_LEN_MAX);
    gLiftControlIndoorConfig[0].liftHttpUrl = uStrGetCopy(LIFT_CONTROL_INDOOR_LIFT1_URL_DEFAULT);
    if (!gLiftControlIndoorConfig[0].liftLable)
    {
        logError(liftControlConfigLogName, "%s liftLable uMalloc fail!\n", __FUNCTION__);
    }

    gLiftControlIndoorConfig[1].liftEnable = LIFT_CONTROL_INDOOR_LIFT_ENABLE_DEFAULT;
    gLiftControlIndoorConfig[1].liftIcon = LIFT_DIR_BOTH;
    gLiftControlIndoorConfig[1].liftLable =  uMalloc(LIFT_LABLE_LEN_MAX);
    gLiftControlIndoorConfig[1].liftHttpUrl = uStrGetCopy(LIFT_CONTROL_INDOOR_LIFT2_URL_DEFAULT);
    if (!gLiftControlIndoorConfig[1].liftLable)
    {
        logError(liftControlConfigLogName, "%s liftLable uMalloc fail!\n", __FUNCTION__);
    }
    return;
}

STATIC void liftControlICommonConfigInitByDefault(int32_t groupId)
{
    memset(&gLiftControlCommonConfig, 0, sizeof(vSotLiftControlCommonConfig_t));
    gLiftControlCommonConfig.deviceLocation = LIFT_CONTROL_DEVICE_LOCATION_DEFAULT;
    gLiftControlCommonConfig.liftPosition =  LIFT_CONTROL_POSITION_DEFAULT;
    return;
}


void liftControlConfigModuleLockCb(void)
{
    if (NULL != gliftControlConfigModuleSem)
    {
        semTake(gliftControlConfigModuleSem, WAIT_FOREVER);
    }
}

void liftControlConfigModuleUnlockCb(void)
{
    if (NULL != gliftControlConfigModuleSem)
    {
        semGive(gliftControlConfigModuleSem);
    }
}

void liftControlConfigModuleSemInit(void)
{
    if (NULL == gliftControlConfigModuleSem)
    {
        gliftControlConfigModuleSem = semMCreate(SEM_Q_FIFO);
    }
}

void liftControlConfigModuleSemUnInit(void)
{
    if (NULL != gliftControlConfigModuleSem)
    {
        semDelete(gliftControlConfigModuleSem);
        gliftControlConfigModuleSem = NULL;
    }
}

status_t liftControlConfigModuleInit()
{
    liftControlDataTableInit();
    moduleConfigRegistry_t registry;
    moduleAliasInfo_t moduleAlias;

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_LC_MODULE);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_LC_ALIAS);
    addModuleAlias(&moduleAlias);

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_LC_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), "");
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), "");
    registry.dataTable = (addr_t)&gLiftControlCommonConfig;
    registry.dataTableSize = sizeof(vSotLiftControlCommonConfig_t);
    registry.dataTableTotal = &liftControlListNum;
    registry.itemTable = gliftControlCommomConfigTable;
    registry.itemTotal = sizeof(gliftControlCommomConfigTable)/sizeof(configItem_t);
    registry.groupTable = liftControlCommonConfigGroupTable;
    registry.groupTotal = sizeof(liftControlCommonConfigGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = liftControlICommonConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = liftControlCommonConfigTableCopyCb;
    registry.dataTableDestoryCb = liftControlCommonConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(liftControlConfigLogName, "lift control config register error!\n");
        return ERROR;
    }

    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_LC_PREFIX);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_LC_LIST_PREFIX);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_LC_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_LC_PREFIX);
    snprintf(registry.prefix, sizeof(registry.prefix), "%s", "");
    
    registry.dataTable = (addr_t)&gLiftControlConfig;
    registry.dataTableSize = sizeof(vSotLiftControlConfig_t);
    registry.dataTableTotal = &liftControlListNum;
    registry.itemTable = gliftControlConfigTable;
    registry.itemTotal = sizeof(gliftControlConfigTable)/sizeof(configItem_t);
    registry.groupTable = liftControlConfigGroupTable;
    registry.groupTotal = sizeof(liftControlConfigGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = liftControlConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = liftControlConfigTableCopyCb;
    registry.dataTableDestoryCb = liftControlConfigTableDestroyCb;

    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(liftControlConfigLogName, "lift control config register error!\n");
        return ERROR;
    }

    memset(&registry, 0, sizeof(moduleConfigRegistry_t));
    memset(&moduleAlias, 0, sizeof(moduleAliasInfo_t));
    snprintf(moduleAlias.moduleName, sizeof(moduleAlias.moduleName), "%s", CONFIG_LC_INDOOR_PREFIX);
    snprintf(moduleAlias.aliasName, sizeof(moduleAlias.aliasName), "%s", CONFIG_LC_INDOOR_LIST_PREFIX);
    addModuleAlias(&moduleAlias);

    uStrSafeCopy(registry.moduleName, sizeof(registry.moduleName), CONFIG_LC_MODULE);
    uStrSafeCopy(registry.subModuleName, sizeof(registry.subModuleName), CONFIG_LC_INDOOR_PREFIX);
    uStrSafeCopy(registry.prefix, sizeof(registry.prefix), LIFT_CONTROL_PREFIX);
    
    registry.dataTable = (addr_t)&gLiftControlIndoorConfig[0];
    registry.dataTableSize = sizeof(vSotLiftControlIndoorConfig_t);
    registry.dataTableTotal = &liftControlIndoorLiftNum;
    registry.itemTable = gliftControlIndoorConfigTable;
    registry.itemTotal = sizeof(gliftControlIndoorConfigTable)/sizeof(configItem_t);
    registry.groupTable = liftControlIndoorConfigGroupTable;
    registry.groupTotal = sizeof(liftControlIndoorConfigGroupTable)/sizeof(configGroup_t);
    registry.initByDefault = liftControlIndoorConfigInitByDefault;
    registry.initState = MODULE_CONFIG_INIT_NONE;
    registry.dataTableCopyCb = liftControlIndoorConfigTableCopyCb;
    registry.dataTableDestoryCb = liftControlIndoorConfigTableDestroyCb;
    if (OK != moduleConfigRegister(&registry))
    {
        vSotInfo(liftControlConfigLogName, "lift control config register error!\n");
        return ERROR;
    }

    // webModuleInitRegister(lcWebModuleInit);
    // char macStr[64];
    // nmGetMacAddress(macStr, NM_MAC_ADDR_CHAR_WITHOUT_COLON);

    // if (OK != liftControlMoudleInit())
    // {
    //     vSotInfo(liftControlConfigLogName, "lift control Moudle Init error!\n");
    //     return ERROR;
    // }

    return OK;
}

