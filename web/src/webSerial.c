#include "webUnit.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "webSerial.h"
#include "rc_database.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebSerialLogName = "vsot.web.serial";

void webEnableTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_TYPE_MODE);
 
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }

}

RLSTATUS webEnableTypeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_TYPE_MODE, (char *)pInputBuf);
    return OK;
}

void webBaudRateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_BAUD_RATE);
 
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }
}

RLSTATUS webBaudRateWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_BAUD_RATE, (char *)pInputBuf);
    return OK;
}

void webIntervalRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_INTERVAL, (char *)pOutputBuf);
}

RLSTATUS webIntervalWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_INTERVAL, (char *)pInputBuf);
    return OK;
}
