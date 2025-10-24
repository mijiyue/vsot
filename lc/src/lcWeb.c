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
    sprintf(pOutputBuf,"%d",getIndoorLiftControlLiftEnable(liftListIndex));
}

void elevatorSetupIconRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",getIndoorLiftControlLiftIcon(liftListIndex));
}

void elevatorSetupNameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *tmp;
    if ((tmp = getIndoorLiftControlLiftLable(liftListIndex)) != NULL)
    {
        sprintf(pOutputBuf,"%s",tmp);
    }
}


void elevatorSetupCmdRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char *tmp;
    if ((tmp = getIndoorLiftControlLiftHttpUrl(liftListIndex)) != NULL)
    {
        sprintf(pOutputBuf,"%s",tmp);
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


void elevatorSetupLift1IpRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%s",getLiftControlServer1Ip());
}

void elevatorSetupLift2IpRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%s",getLiftControlServer2Ip());
}


void elevatorSetupLift1PortRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",getLiftControlServer1Port());
}

void elevatorSetupLift2PortRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",getLiftControlServer2Port());
}

void elevatorSetupLift1EnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",getLiftControlLift1Enable());
}

void elevatorSetupLift2EnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",getLiftControlLift2Enable());
}

void elevatorSetupLift1UsernameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%s",getLiftControlLift1UserName());
}

void elevatorSetupLift2UsernameRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%s",getLiftControlLift2UserName());
}

void elevatorSetupLift1PasswordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%s",getLiftControlLift1Passwd());
}

void elevatorSetupLift2PasswordRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%s",getLiftControlLift2Passwd());
}

RLSTATUS elevatorSetupLift1IpWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_SERVER1_IP, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupLift2IpWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_SERVER2_IP, (char *)pInputBuf);
    return OK;
}


RLSTATUS elevatorSetupLift1PortWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_SERVER1_PORT, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupLift2PortWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_SERVER2_PORT, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupLift1EnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_LIFT1_ENABLE, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupLift2EnableWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_LIFT2_ENABLE, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupLift1UsernameWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_LIFT1_USERNAME, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupLift2UsernameWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_LIFT2_USERNAME, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupLift1PasswordWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_LIFT1_PASSWD, (char *)pInputBuf);
    return OK;
}

RLSTATUS elevatorSetupLift2PasswordWrite(environment *pEnv, void *pDest, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_LC_MODULE, CONFIG_LC_PREFIX, CONFIG_LC_LIFT2_PASSWD, (char *)pInputBuf);
    return OK;
}

void elevatorSetupFloorNoParameterRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%s",getLiftControlFloorNoParameter());
}

void elevatorSetupUrlToTrigerSpecificFloorRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%s",getLiftControlUrlToTrigerSpecificFloor());
}

void elevatorSetupUrlToTrigerAllFloorsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%s",getLiftControlUrlToTrigerAllFloors());
}

void elevatorSetupUrlToCloseAllFloorsRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%s",getLiftControlUrlToCloseAllFloors());
}

void elevatorSetupDeviceLocationRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    sprintf(pOutputBuf,"%d",getLiftControlDeviceLocation());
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

    DB_CreateEntry("ElevatorSetup_Lift1Ip_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLift1IpRead, elevatorSetupLift1IpWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Lift1Port_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLift1PortRead, elevatorSetupLift1PortWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Lift1Enable_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLift1EnableRead, elevatorSetupLift1EnableWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Lift1Username_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLift1UsernameRead, elevatorSetupLift1UsernameWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Lift1Password_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLift1PasswordRead, elevatorSetupLift1PasswordWrite, NULL, 0);
    
    DB_CreateEntry("ElevatorSetup_Lift2Ip_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLift2IpRead, elevatorSetupLift2IpWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Lift2Port_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLift2PortRead, elevatorSetupLift2PortWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Lift2Enable_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLift2EnableRead, elevatorSetupLift2EnableWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Lift2Username_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLift2UsernameRead, elevatorSetupLift2UsernameWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_Lift2Password_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupLift2PasswordRead, elevatorSetupLift2PasswordWrite, NULL, 0);

    DB_CreateEntry("ElevatorSetup_FloorNoParameter_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupFloorNoParameterRead, elevatorSetupFloorNoParameterWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_UrlToTrigerSpecificFloor_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupUrlToTrigerSpecificFloorRead, elevatorSetupUrlToTrigerSpecificFloorWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_UrlToTrigerAllFloors_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupUrlToTrigerAllFloorsRead, elevatorSetupUrlToTrigerAllFloorsWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_UrlToCloseAllFloors_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupUrlToCloseAllFloorsRead, elevatorSetupUrlToCloseAllFloorsWrite, NULL, 0);
    DB_CreateEntry("ElevatorSetup_DeviceLocation_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, elevatorSetupDeviceLocationRead, elevatorSetupDeviceLocationWrite, NULL, 0);
    return OK;
}
