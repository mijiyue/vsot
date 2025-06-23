#include "bcastKey.h"
#include "logApi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pfmSoftkey.h"
#include "coreKeyDefs.h"

STATIC char *bcastKeyLogName = "bcast.key";

status_t bcastKeyRecvProcess(vCoreKey_e keyType, vCoreKeyStatus_e status)
{
    int32_t num = bcastKeyConfigTotalNumberGet();
    int32_t i = 1;
    bcastKeyConfig_t *keyInfo = NULL;
    bool_t matched = FALSE;
    bool_t gPlayRingState = FALSE;

    for (i = 1; i <= num; i++)
    {
        keyInfo = bcastConfKeyInfoGetByIndex(i, NULL);
        if (!keyInfo)
        {
            logWarn(bcastKeyLogName, "%s Failed to get key info at index %d",__FUNCTION__, i);
            continue;
        }
        if(keyInfo->key != keyType)
        {
            continue;
        }
        matched = TRUE;
        break;
    }
    if(matched == TRUE)
    {
        if (!keyInfo->patternIndex)
        {
            logWarn(bcastKeyLogName, "%s i=%d pattern index fail \n", __FUNCTION__, i);
            return ERROR;
        }
        if(keyInfo->triggerMode == BC_KEY_TRIGGER_LEVEL)
        {
            if(status == KEY_STATUS_RELEASED || status == KEY_STATUS_LONG_RELEASED)
            {
                logInfo(bcastKeyLogName, "%s level trigger stop index %d \n", __FUNCTION__, i);
                bcastMediaAction(BCAST_SOURCE_KEY, BCAST_SOURCE_KEY, 0, i, NULL);
            }
            else if(status == KEY_STATUS_PRESSED)
            {
                logInfo(bcastKeyLogName, "%s level trigger play index %d \n", __FUNCTION__, i);
                bcastMediaAction(BCAST_SOURCE_KEY, BCAST_SOURCE_KEY, 1, i, NULL);
            }
            else
            {
                /* do nothing */
            }
        }
        else
        {
            if(status == KEY_STATUS_RELEASED || status == KEY_STATUS_LONG_RELEASED)
            {
                gPlayRingState = bcastPlayRingStateGet(BCAST_SOURCE_KEY,i);
                if(gPlayRingState == TRUE)
                {
                    logInfo(bcastKeyLogName, "%s already play index %d \n", __FUNCTION__, i);
                    bcastMediaAction(BCAST_SOURCE_KEY, BCAST_SOURCE_KEY, 0, i, NULL);
                }
                else
                {
                    logInfo(bcastKeyLogName, "%s edge trigger play index %d \n", __FUNCTION__, i);
                    bcastMediaAction(BCAST_SOURCE_KEY, BCAST_SOURCE_KEY, 1, i, NULL);
                }
            }
            else
            {
                /* do nothing */
            }
        }
    }
    else
    {
        logDebug(bcastKeyLogName, "%s No matching config for key = %d status = %d", __FUNCTION__, keyType,status);
    }
    return OK;
}

