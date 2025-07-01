#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include "coreBaseDefs.h"
#include "configApi.h"
#include "uTimer.h"


#define FRPC_CONFIG_PATH    "/userdata/frpc.ini"
#define FRPC_BIN_NAME       "xfrpc"

STATIC char *frpLogName = "frp";

typedef struct
{
    int32_t mode;  //0:关闭 1:开启 2:已开启
    char subdomain[128];
}ipFrpInfo_t;

STATIC status_t ipFrpcIniSubdomainGet(const char* file_path, char* result, size_t result_size)
{
    FILE* file = NULL;
    char line[256];

    file = fopen(file_path, "r");
    if (!file) 
    {
        logError(frpLogName, "open file failed!");
        return ERROR;
    }

    memset(line, 0, sizeof(line));
    while (fgets(line, sizeof(line), file))
    {
        // 跳过行首的空白字符
        char* ptr = line;
        while(*ptr == ' ' || *ptr == '\t')
        {
            ptr++;
        }

        if(strncmp(ptr, "subdomain", 9) == 0)
        {
            // 找到第一个 '='
            char* value_start = strchr(ptr, '=');
            if (value_start)
            {
                value_start++;  // 跳过 '='
                // 去掉值开头的空白字符
                while (*value_start == ' ' || *value_start == '\t')
                {
                    value_start++;
                }
                // 去掉值末尾的空白字符
                size_t value_length = strcspn(value_start, "\n\r ");
                strncpy(result, value_start, result_size - 1);
                result[value_length] = '\0';

                if(NULL != file)
                {
                    fclose(file);
                    file = NULL;
                }

                return OK;
            }
        }
    }

    if(NULL != file)
    {
        fclose(file);
        file = NULL;
    }

    return ERROR;
}

STATIC status_t ipFrpcProcessRunningStatusGet(const char *process_name)
{
    char cmd[256];
    char line[128];
    FILE *fp = NULL;
    int ret = FALSE;
    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "pgrep \"%s\"", process_name);

    fp = popen(cmd, "r");
    if(fp == NULL)
    {
        logError(frpLogName, "pgrep run failed!");
        return FALSE;
    }

    memset(line, 0, sizeof(line));
    if(fgets(line, sizeof(line), fp) != NULL) 
    {
        ret = TRUE;
    }
    else
    {
        ret = FALSE;
    }

    if(NULL != fp)
    {
        pclose(fp);
        fp = NULL;
    }

    return ret;
}

status_t ipFrpcStartProcess()
{
    char cmd[512];
    int ret = ERROR;

    memset(cmd,0,sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "%s -c %s &", FRPC_BIN_NAME, FRPC_CONFIG_PATH); 

    ret = vSystem(cmd);
    if(ERROR == ret)
    {
        logError(frpLogName, "xfrpc start failed!");
    }

    logDebug(frpLogName, "xfrpc start!");

    return ret;
}

status_t ipFrpcStopProcess(const char *process_name)
{
    char cmd[256];
    int ret = ERROR;
    ipFrpInfo_t info;

    memset(cmd,0,sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "killall -q \"%s\"", FRPC_BIN_NAME);

    ret = vSystem(cmd);
    if(ERROR == ret)
    {
        logError(frpLogName, "xfrpc stop failed!");
        return ERROR;
    }

    memset(&info, 0, sizeof(ipFrpInfo_t));
    info.mode = 0;
    uEventRaise("FRP_CLINET_BASE_INFO_EVENT", (int32_t *)&info, sizeof(ipFrpInfo_t));

    logDebug(frpLogName, "xfrpc stop!");

    return TRUE;
}

void ipFrpcWebTimeOutExit()
{
    logDebug(frpLogName, "xfrpc time out, exit!");
    ipFrpcStopProcess(FRPC_BIN_NAME);
}

STATIC status_t ipFrpcPayloadUpdate(char* payload)
{
    FILE* fp = NULL;
    int len = -1;

    fp = fopen(FRPC_CONFIG_PATH, "w");
    if(!fp)
    {
        return ERROR;
    }
    
    if(fwrite(payload, 1, strlen(payload), fp) != strlen(payload))
    {
        if(NULL != fp)
        {
            fclose(fp);
            fp = NULL;
        }

        logError(frpLogName, "xfrpc wirte ini failed!");

        return ERROR;
    }

    if(NULL != fp)
    {
        fclose(fp);
        fp = NULL;
    }

    return OK;
}

STATIC status_t ipFrpcUpdateProcess(char* payload)
{
    ipFrpInfo_t info;

    memset(&info, 0, sizeof(ipFrpInfo_t));

    if(TRUE == ipFrpcProcessRunningStatusGet(FRPC_BIN_NAME))
    {
        info.mode = 2;
        ipFrpcIniSubdomainGet(FRPC_CONFIG_PATH, info.subdomain, sizeof(info.subdomain));
        uTimerAddSec((void*)ipFrpcWebTimeOutExit, NULL, 10);
    }
    else
    {
        info.mode = 1;
        ipFrpcPayloadUpdate(payload);
        ipFrpcIniSubdomainGet(FRPC_CONFIG_PATH, info.subdomain, sizeof(info.subdomain));
        ipFrpcStartProcess();
    }

    uEventRaise("FRP_CLINET_BASE_INFO_EVENT", (int32_t *)&info, sizeof(ipFrpInfo_t));

    return OK;
}

status_t ipFrpcModuleInit()
{
    frpStatusCbRegister(ipFrpcUpdateProcess);

    return OK;
}
