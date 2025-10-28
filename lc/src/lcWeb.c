#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "egsDbApi.h"
#include "egsApi.h"
#include "imUtils.h"
#include "rc_options.h"
#include "rc_environ.h"
#include "rc_database.h"
#include "rcw_post.h"
#include "webUnit.h"
#include "configItemDefine.h"
#include "lcConfig.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *vsotEgsWebName = "vsot.liftcontrol.web";

STATIC int32_t liftListIndex = 1;

void elevatorSetupNumsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d", 2);
}

void elevatorSetupTbinit(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    liftListIndex = 1;
}

void elevatorSetupIndexPlus(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    liftListIndex++;
}


void elevatorSetupStatusRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf(pOutputBuf, kMagicMarkupBufferSize, "%d",getIndoorLiftControlLiftEnable(liftListIndex));
}

void elevatorSetupIconRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf(pOutputBuf, kMagicMarkupBufferSize,"%d",getIndoorLiftControlLiftIcon(liftListIndex));
}

void elevatorSetupNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *tmp;
    if ((tmp = getIndoorLiftControlLiftLable(liftListIndex)) != NULL)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",tmp);
    }
}


void elevatorSetupCmdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *tmp;
    if ((tmp = getIndoorLiftControlLiftHttpUrl(liftListIndex)) != NULL)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",tmp);
    }
}


RLSTATUS elevatorSetupStatusWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_ENABLE);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, (char *)pInputBuf);
    }

    return OK;
}


RLSTATUS elevatorSetupIconWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_ICON);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, (char *)pInputBuf);
    }

    return OK;
}


RLSTATUS elevatorSetupNameWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_LABLE);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, (char *)pInputBuf);
    }
    return OK;
}


RLSTATUS elevatorSetupHttpCommandWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_INDOOR_LIFT_HTTP_URL);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_INDOOR_PREFIX, itemName, (char *)pInputBuf);
    }
    return OK;
}


void elevatorSetupLiftIpRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if(liftListIndex == 1)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",getLiftControlServer1Ip());
    }
    else if(liftListIndex == 2)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",getLiftControlServer2Ip());
    }
}


void elevatorSetupLiftPortRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if(liftListIndex == 1)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%d",getLiftControlServer1Port());
    }
    else if(liftListIndex == 2)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%d",getLiftControlServer2Port());
    }
    
}


void elevatorSetupLiftEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if(liftListIndex == 1)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%d",getLiftControlLift1Enable());
    }
    else if(liftListIndex == 2)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%d",getLiftControlLift2Enable());
    }
}


void elevatorSetupLiftUsernameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if(liftListIndex == 1)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",getLiftControlLift1UserName());
    }
    else if(liftListIndex == 2)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",getLiftControlLift2UserName());
    }
}


void elevatorSetupLiftPasswordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    if(liftListIndex == 1)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",getLiftControlLift1Passwd());
    }
    else if(liftListIndex == 2)
    {
        snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",getLiftControlLift2Passwd());
    }
}


RLSTATUS elevatorSetupLiftIpWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_IP);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, (char *)pInputBuf);
    }
    return OK;
}


RLSTATUS elevatorSetupLiftPortWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_PORT);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, (char *)pInputBuf);
    }
    return OK;
}


RLSTATUS elevatorSetupLiftEnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_ENABLE);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, (char *)pInputBuf);
    }
    return OK;
}


RLSTATUS elevatorSetupLiftUsernameWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_USERNAME);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, (char *)pInputBuf);
    }
    return OK;
}


RLSTATUS elevatorSetupLiftPasswordWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    char itemName[64];
    int32_t index = 1;
    if (sscanf(pArgs, "(%d)", &index) == 1) {
        memset(itemName, 0, sizeof(itemName));
        snprintf(itemName, sizeof(itemName), "%s%d %s", LIFT_CONTROL_PREFIX, index, CONFIG_LC_PASSWD);
        configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, itemName, (char *)pInputBuf);
    }
    return OK;
}


void elevatorSetupFloorNoParameterRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",getLiftControlFloorNoParameter());
}

void elevatorSetupUrlToTrigerSpecificFloorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",getLiftControlUrlToTrigerSpecificFloor());
}

void elevatorSetupUrlToTrigerAllFloorsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",getLiftControlUrlToTrigerAllFloors());
}

void elevatorSetupUrlToCloseAllFloorsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf(pOutputBuf, kMagicMarkupBufferSize,"%s",getLiftControlUrlToCloseAllFloors());
}

void elevatorSetupDeviceLocationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    snprintf(pOutputBuf, kMagicMarkupBufferSize,"%d",getLiftControlDeviceLocation());
}

RLSTATUS elevatorSetupFloorNoParameterWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_FLOOR_NO_PARAMETER, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupUrlToTrigerSpecificFloorWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_URL_TO_TRIGER_SPECIFIC_FLOOR, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupUrlToTrigerAllFloorsWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_URL_TO_TRIGER_ALL_FLOORS, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupUrlToCloseAllFloorsWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_URL_TO_CLOSE_ALL_FLOORS, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupDeviceLocationWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, "", CONFIG_LC_DEVICE_LOCATION, (char *)pInputBuf);
    return OK;
}


/**
 * @brief egs web 模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t lcWebModuleInit()
{   
    /*lift list*/

    DB_CreateEntry("ElevatorSetup_TableInit", NULL, kDTstring, kReadAccess, 0, 0, NULL, elevatorSetupTbinit, NULL, NULL, 0);
    DB_CreateEntry("ElevatorSetup_NUMS_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, elevatorSetupNumsRead, NULL, NULL, 0);
    DB_CreateEntry("ElevatorSetup_IndexPlusPlus", NULL, kDTstring, kReadAccess, 0, 0, NULL, elevatorSetupIndexPlus, NULL, NULL, 0);

    DB_CreateEntry("ElevatorSetup_Status_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupStatusRead, elevatorSetupStatusWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Icon_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupIconRead, elevatorSetupIconWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Name_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupNameRead, elevatorSetupNameWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_HttpCommand_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupCmdRead, elevatorSetupHttpCommandWrite, NULL, 0);

    DB_CreateEntry("ElevatorSetup_LiftIp_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLiftIpRead, elevatorSetupLiftIpWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_LiftPort_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLiftPortRead, elevatorSetupLiftPortWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_LiftEnable_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLiftEnableRead, elevatorSetupLiftEnableWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_LiftUsername_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLiftUsernameRead, elevatorSetupLiftUsernameWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_LiftPassword_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLiftPasswordRead, elevatorSetupLiftPasswordWrite, NULL, 0);

    DB_CreateEntry("ElevatorSetup_FloorNoParameter_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupFloorNoParameterRead, elevatorSetupFloorNoParameterWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_UrlToTrigerSpecificFloor_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupUrlToTrigerSpecificFloorRead, elevatorSetupUrlToTrigerSpecificFloorWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_UrlToTrigerAllFloors_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupUrlToTrigerAllFloorsRead, elevatorSetupUrlToTrigerAllFloorsWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_UrlToCloseAllFloors_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupUrlToCloseAllFloorsRead, elevatorSetupUrlToCloseAllFloorsWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_DeviceLocation_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupDeviceLocationRead, elevatorSetupDeviceLocationWrite, NULL, 0);
    return OK;
}
