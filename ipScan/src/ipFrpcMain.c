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
#define FRPC_XFRPC_NETSTAT_CMD       "netstat -ntp 2>/dev/null | grep \"ESTABLISHED.*xfrpc\""

#define FRPC_CMD_CONNECT_TIMEOUT 900  //frp无访问超时时间
#define FRPC_INTERVAL_CHECK_TIME 60  //frp检测周期

#define FRPC_START_CHECK_TASK_NAME              "frpcStartCheckTask"
#define FRPC_START_CHECK_TASK_PRIORITY          104
#define FRPC_START_CHECK_TASK_STACK_SIZE        4*1024
#define FRPC_START_CHECK_MAX_COUNT              5

STATIC int32_t gFrpcDurationCheckTimerId = -1;
STATIC int32_t gFrpcTimeOutCloseTimerId = -1;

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

STATIC int ipFrpcNetstatConnectNumGet()
{
    FILE *fp = NULL;
    char line[1024];
    int line_count = 0;

    fp = popen(FRPC_XFRPC_NETSTAT_CMD, "r");
    if (fp == NULL)
    {
        perror("Failed to run command");
        return 0;
    }

    while(fgets(line, sizeof(line), fp) != NULL)
    {
        line_count++;
    }

    if(fp)
    {
        pclose(fp);
        fp = NULL;
    }

    logDebug(frpLogName, "xfrpc connect socket num = [%d]", line_count);

    return line_count;
}

STATIC status_t ipFrpcProcessRunningStatusGet(const char *process_name)
{
    char cmd[256];
    char line[128];
    FILE *fp = NULL;
    int ret = FALSE;
    memset(cmd, 0, sizeof(cmd));
    snprintf(cmd, sizeof(cmd), "ps | grep \"%s\" | grep -v grep", process_name);

    fp = popen(cmd, "r");
    if(fp == NULL)
    {
        logError(frpLogName, "grep or ps run failed!");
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

STATIC void ipFrpcStopTimeoutCb()
{
    if(0 < gFrpcDurationCheckTimerId)
    {
        uTimerDel(gFrpcDurationCheckTimerId);
        gFrpcDurationCheckTimerId = 0;
    }
    else
    {
        /*do nothing*/
    }

    if(0 < gFrpcTimeOutCloseTimerId)
    {
        uTimerDel(gFrpcTimeOutCloseTimerId);
        gFrpcTimeOutCloseTimerId = 0;
    }
    else
    {
        /*do nothing*/
    }

    logDebug(frpLogName, "xfrpc time out exit!");

    ipFrpcStopProcess(FRPC_BIN_NAME);
}

void ipFrpcDurationTimeoutCb()
{
    int num = -1;

    if(0 < gFrpcDurationCheckTimerId)
    {
        uTimerDel(gFrpcDurationCheckTimerId);
        gFrpcDurationCheckTimerId = 0;
    }
    else
    {
        /*do nothing*/
    }

    num = ipFrpcNetstatConnectNumGet();
    if(0 >= num)
    {
        ipFrpcStopTimeoutCb();

        return;
    }
    else if(1 == num)
    {
        if(0 < gFrpcTimeOutCloseTimerId)
        {
            /*do nothing*/
        }
        else
        {
            gFrpcTimeOutCloseTimerId = uTimerAddSec((void*)ipFrpcStopTimeoutCb, NULL, FRPC_CMD_CONNECT_TIMEOUT);
        }
    }
    else
    {
        if(0 < gFrpcTimeOutCloseTimerId)
        {
            uTimerRefreshSec(gFrpcTimeOutCloseTimerId, FRPC_CMD_CONNECT_TIMEOUT);
        }
        else
        {
            /*do nothing*/
        }
    }

    gFrpcDurationCheckTimerId = uTimerAddSec((void*)ipFrpcDurationTimeoutCb, NULL, FRPC_INTERVAL_CHECK_TIME);

    return;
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

    gFrpcDurationCheckTimerId = uTimerAddSec((void*)ipFrpcDurationTimeoutCb, NULL, 3);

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

STATIC void frpcStartCheckTask()
{
    int32_t num = 0;
    int32_t count = 0;
    ipFrpInfo_t info = {0};

    logDebug(frpLogName, "[%s][%d]xfrpc start!",__FUNCTION__,__LINE__);
    while (count < FRPC_START_CHECK_MAX_COUNT)
    {
        sleep(1);
        num = ipFrpcNetstatConnectNumGet();
        if(0 < num)
        {
            logDebug(frpLogName, "[%s][%d]xfrpc start ok!",__FUNCTION__,__LINE__);
            info.mode = 1;
            break;
        }
        count++;
    }

    ipFrpcIniSubdomainGet(FRPC_CONFIG_PATH, info.subdomain, sizeof(info.subdomain));
    uEventRaise("FRP_CLINET_BASE_INFO_EVENT", (int32_t *)&info, sizeof(ipFrpInfo_t));
    return;
}

STATIC status_t ipFrpcUpdateProcess(char* payload)
{
    ipFrpInfo_t info;

    memset(&info, 0, sizeof(ipFrpInfo_t));

    if(TRUE == ipFrpcProcessRunningStatusGet(FRPC_BIN_NAME))
    {
        info.mode = 2;
        ipFrpcIniSubdomainGet(FRPC_CONFIG_PATH, info.subdomain, sizeof(info.subdomain));
        uEventRaise("FRP_CLINET_BASE_INFO_EVENT", (int32_t *)&info, sizeof(ipFrpInfo_t));
    }
    else
    {
        ipFrpcPayloadUpdate(payload);
        ipFrpcStartProcess();
        taskSpawn(FRPC_START_CHECK_TASK_NAME, FRPC_START_CHECK_TASK_PRIORITY, 0, FRPC_START_CHECK_TASK_STACK_SIZE, 
                    (FUNCPTR)frpcStartCheckTask, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
    }

    return OK;
}

status_t ipFrpcModuleInit()
{
    #ifdef __MQTT_SUPPORT__
    frpStatusCbRegister(ipFrpcUpdateProcess);
    #endif

    return OK;
}
