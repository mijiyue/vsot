#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/wait.h>

#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"

#include "coreBaseDefs.h"
#include "configApi.h"
#include "uTimer.h"


#define FRPC_CONFIG_PATH    "/userdata/frpc.ini"
#define FRPC_BIN_NAME       "xfrpc"
//#define FRPC_XFRPC_NETSTAT_CMD       "netstat -ntp 2>/dev/null | grep \"ESTABLISHED.*xfrpc\""

#define FRPC_CMD_CONNECT_TIMEOUT 900  //frp无访问超时时间
#define FRPC_INTERVAL_CHECK_TIME 60  //frp检测周期
#define MAX_FIELDS               32  //解析 /proc/net/ 等文件时的最大字段数，防止数组越界
#define MAX_LINE_LEN             1024

#define FRPC_START_CHECK_TASK_NAME              "frpcStartCheckTask"
#define FRPC_START_CHECK_TASK_PRIORITY          104
#define FRPC_START_CHECK_TASK_STACK_SIZE        4*1024
#define FRPC_START_CHECK_MAX_COUNT              5
#define TCP_ESTABLISHED                         0x01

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
                snprintf(result, result_size, "%.*s", (int)value_length, value_start);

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

// 获取进程 PID（使用 pidof）
static pid_t get_pid_by_name(const char *process_name) {
    if (!process_name) return -1;

    char command[256];
    snprintf(command, sizeof(command), "pidof %s", process_name);
    FILE *fp = popen(command, "r");
    if (!fp) return -1;

    char buffer[64] = {0};
    pid_t pid = -1;
    if (fgets(buffer, sizeof(buffer), fp) != NULL) {
        pid = (pid_t)atoi(buffer);
    }
    pclose(fp);
    return pid;
}

// 根据 inode 查询 /proc/net/tcp 中的 TCP 状态
static int get_tcp_state_by_inode(unsigned long target_inode, unsigned int *state) {
    const char *files[] = { "/proc/net/tcp", "/proc/net/tcp6" };
    size_t num_files = sizeof(files) / sizeof(files[0]);

    size_t i = 0;
    
    for (i = 0; i < num_files; i++) {
        FILE *fp = fopen(files[i], "r");
        if (!fp) continue;

        char line[MAX_LINE_LEN];
        fgets(line, sizeof(line), fp); // skip header

        while (fgets(line, sizeof(line), fp)) {
            char *fields[MAX_FIELDS];
            int n = 0;
            char *p = strtok(line, " \t\n");
            while (p && n < MAX_FIELDS) {
                fields[n++] = p;
                p = strtok(NULL, " \t\n");
            }

            if (n < 10) continue; // inode at index 9

            unsigned long inode = strtoul(fields[9], NULL, 10);
            if (inode == target_inode) {
                unsigned int st = (unsigned int)strtoul(fields[3], NULL, 16);
                *state = st;
                fclose(fp);
                return 0;
            }
        }
        fclose(fp);
    }
    return -1; 
}

// 统计指定 PID 的 ESTABLISHED TCP 连接数
static int count_established_connections(pid_t pid) {
    if (pid <= 0) return -1;

    char fd_path[64];
    snprintf(fd_path, sizeof(fd_path), "/proc/%d/fd", (int)pid);
    DIR *dir = opendir(fd_path);
    if (!dir) {
        logError(frpLogName,"opendir failed");
        return -1;
    }

    struct dirent *entry;
    int count = 0;

    while ((entry = readdir(dir)) != NULL) {
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
            continue;

        char link_path[128];
        snprintf(link_path, sizeof(link_path), "%s/%s", fd_path, entry->d_name);
		
        char link_target[128] = {0};
        ssize_t len = readlink(link_path, link_target, sizeof(link_target) - 1);
        if (len <= 0) continue;
        link_target[len] = '\0';
        // 判断是否为 socket
        if (strncmp(link_target, "socket:[", 8) == 0) {
            char *inode_str = link_target + 8;
            char *end = strchr(inode_str, ']');
            if (!end) continue;
            *end = '\0';
            if (!isdigit((unsigned char)*inode_str)) continue;

            unsigned long inode = strtoul(inode_str, NULL, 10);
            unsigned int state;
            //统计 ESTABLISHED TCP
            if (get_tcp_state_by_inode(inode, &state) == 0 && state == TCP_ESTABLISHED) {
                count++;
            }
             
        }
    }

    closedir(dir);
    return count;
}

// 获取 xfrpc 进程的 ESTABLISHED 连接数
STATIC int ipFrpcNetstatConnectNumGet() 
{
    pid_t pid = get_pid_by_name(FRPC_BIN_NAME);
    if (pid == -1) {
        logError(frpLogName, "Process '%s' not found.pid:%d\n", FRPC_BIN_NAME,pid);
        return 0;
    }
    int line_count = count_established_connections(pid);
    if (line_count < 0) {
        logError(frpLogName, "Failed to get TCP connections for pid %d\n", (int)pid);
        return 0;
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
