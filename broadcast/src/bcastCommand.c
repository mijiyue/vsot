#include "bcastCommand.h"
#include "logApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *bcastCmdLogName = "bcast.cmd";

status_t bcastCommandRecvProcess(char *code)
{
    int num = bcastConfCommandNumGet();
    int i = 1;
    bcastCommandConf_t * cmdInfo;
    char *tempCode;

    if (!bcastConfigCommandEnableGet())
    {
        logInfo(bcastCmdLogName, "%s disable \n", __FUNCTION__);
        return OK;
    }

    if (!code || strncasecmp(code, BCAST_CMD_DODE_PREFIX, strlen(BCAST_CMD_DODE_PREFIX)))
    {
        logInfo(bcastCmdLogName, "%s code [%s] error \n", __FUNCTION__, code?code:"");
        return ERROR;
    }

    tempCode = code+strlen(BCAST_CMD_DODE_PREFIX);

    while (i <= num)
    {
        cmdInfo = bcastConfCommandInfoGetByIndex(i, NULL);
        if (cmdInfo && cmdInfo->Enable && strcasecmp(tempCode, cmdInfo->url)==0)
        {
            logInfo(bcastCmdLogName, "%s  i=%d,action=%d,dir=%d,dest=%d,pattern=%d \n", 
                __FUNCTION__, i, cmdInfo->action, cmdInfo->direction, cmdInfo->destIndex, cmdInfo->patternIndex);
            
            if (cmdInfo->action == BC_ACTION_PLAY) /*play*/
            {
                if (!cmdInfo->patternIndex)
                {
                    logWarn(bcastCmdLogName, "%s i=%d pattern index fail \n", __FUNCTION__, i);
                    return ERROR;
                }
                
                if (cmdInfo->direction!=BCAST_DIR_LOCAL && !cmdInfo->destIndex)
                {
                    logWarn(bcastCmdLogName, "%s i=%d dest index fail \n", __FUNCTION__, i);
                    return ERROR;
                }
                
                logInfo(bcastCmdLogName, "%s play index %d \n", __FUNCTION__, i);
                bcastMediaAction(BCAST_SOURCE_COMMOND, BCAST_SOURCE_COMMOND, 1, i, NULL);
            }
            else if (cmdInfo->action == BC_ACTION_STOP) /*stop*/
            {
                logInfo(bcastCmdLogName, "%s stop index %d \n", __FUNCTION__, i);
                bcastMediaAction(BCAST_SOURCE_COMMOND, BCAST_SOURCE_COMMOND, 0, i, NULL);
            }
            else if (cmdInfo->action == BC_ACTION_LINEIN_ON) /*linein start*/
            {
                if (cmdInfo->direction!=BCAST_DIR_LOCAL && !cmdInfo->destIndex)
                {
                    logWarn(bcastCmdLogName, "%s dest index fail index %d \n", __FUNCTION__, i);
                    return ERROR;
                }
                
                logInfo(bcastCmdLogName, "%s linein start index %d \n", __FUNCTION__, i);
                bcastLineinCtrl(1, BCAST_SOURCE_COMMOND, i);
            }
            else if (cmdInfo->action == BC_ACTION_LINEIN_OFF) /*linein stop*/
            {
                logInfo(bcastCmdLogName, "%s linein stop index %d \n", __FUNCTION__, i);
                bcastLineinCtrl(0, BCAST_SOURCE_COMMOND, i);
            }
            else
            {
                logInfo(bcastCmdLogName, "%s action not support %d \n", __FUNCTION__, i);
            }
            
            return OK;
        }
        i++;
    }

    logInfo(bcastCmdLogName, "%s code [%s] not exist %d \n", __FUNCTION__, tempCode);
    return OK;
}


