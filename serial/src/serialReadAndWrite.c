#include "serialApi.h"
#include "serialConfig.h"
#include "serialUtils.h"
#include "osaTask.h"
#include "logApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h> 
#include <unistd.h>

STATIC char *imSerialReadLogName = "vsot.serial.read";
STATIC bool_t gReadTaskRunning = FALSE;
STATIC bool_t gWriteTaskRunning = FALSE;
STATIC taskId_t gSerialReadTaskId = -1;
STATIC taskId_t gSerialWriteTaskId = -1;

STATIC void imSerialReadTask()
{
    char* data = NULL;
    int32_t len = 0;
    status_t ret = ERROR;
    
    while (1)
    {
        ret = serialReadDataWithWait(&data, &len); /*阻塞获取函数，不进行usleep休眠*/
        if (OK == ret)
        {
            if (0 == len || NULL == data)
            {
                if (NULL != data)
                {
                    serialReadDataRelease(&data);
                }
                continue;
            }

            imSerialSendInfoProcess(data, len);
            serialReadDataRelease(&data);
        }
    }
}

STATIC void imSerialWriteTask()
{
    char data[1024];
    int32_t len = 0;
    status_t ret = ERROR;
    
    while (1)
    {
        memset(data, 0, sizeof(data));
        ret = imSerialRecv(data, sizeof(data), &len);
        if (OK == ret && len > 0)
        {
            serialWriteDataByLen(data, len);
        }
    }
}


status_t imSerialReadProcess()
{
    if (TRUE == gReadTaskRunning)
    {
        logInfo(imSerialReadLogName, "%s :serial read task is running. gSerialReadTaskId [ %d ]\n", __FUNCTION__, gSerialReadTaskId);
        return OK;
    }

    gSerialReadTaskId = taskSpawn("imSerialReadTask", 100, 0, 1024, imSerialReadTask, 0, 0, 0, 0, 0, 0, 0, 0,0,0);
    gReadTaskRunning = TRUE;

    logInfo(imSerialReadLogName, "%s :serial read task start , gSerialReadTaskId %d\n", __FUNCTION__, gSerialReadTaskId);
}

status_t imSerialWriteProcess()
{
    if (TRUE == gWriteTaskRunning)
    {
        logInfo(imSerialReadLogName, "%s :serial write task is running. gSerialWriteTaskId [ %d ]\n", __FUNCTION__, gSerialWriteTaskId);
        return OK;
    }

    if (OK != imSerialRecvInit())
    {
        return ERROR;
    }

    gSerialWriteTaskId = taskSpawn("imSerialWriteTask", 101, 0, 1024, imSerialWriteTask, 0, 0, 0, 0, 0, 0, 0, 0,0,0);
    gWriteTaskRunning = TRUE;
    
    logInfo(imSerialReadLogName, "%s :serial write task start , gSerialWriteTaskId %d\n", __FUNCTION__, gSerialWriteTaskId);
}

status_t imSerialWriteTaskStop()
{
    if (TRUE == gWriteTaskRunning)
    {
        taskDelete(gSerialWriteTaskId);
        gWriteTaskRunning = FALSE;
        gSerialWriteTaskId = -1;
    }

    imSerialRecvUnInit();

    return OK;
}   

status_t imSerialTaskStop()
{
    if (TRUE == gReadTaskRunning)
    {
        taskDelete(gSerialReadTaskId);
        gReadTaskRunning = FALSE;
        gSerialReadTaskId = -1;
    }

    imSerialWriteTaskStop();
    
    return OK;
}

