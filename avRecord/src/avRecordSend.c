#include "avRecordMain.h"
#include "avRecordApi.h"
#include "avRecordUtils.h"
#include "avRecordSend.h"

#include "vSotBaseDefs.h"
#include "sysInfoApi.h"
#include "storageApi.h"
#include "uMem.h"
#include "uString.h"
#include "logApi.h"
#include "curl_client.h"
#include "uSocket.h"
#include "osaSystem.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <signal.h>


STATIC char *avRecordSendOrSaveLogName = "vsot.avRecord.sendOrSave";

/*异步调用函数，用于发送录制文件到服务器
注：本地保存完毕后，在发送到服务器，只上传服务器类型，需要上传完毕后，删除本地文件*/
status_t avRecordServerFdOpen(avRecordSendContext_t *sendContext)
{
    char serverUrl[128] = {0};
    char filePath[128] = {0};
    char *url = avRecordConfigServerUrlGet();
    char *username = avRecordConfigServerUserGet();
    char *password = avRecordConfigServerPasswordGet();
    char tempBuf[512] = {0};
    char cmdBuf[256] = {0};
    int32_t serverFd = 0;
    FILE *clientFd = NULL;
    int add =0;
    int len =0;
    avRecordSaveType_e saveType = AV_RECORD_SAVE_TYPE_INVILD;
    status_t ret = OK;

    if (sendContext == NULL)
    {
        vSotWarn(avRecordSendOrSaveLogName, "sendContext is null.");
        goto ERROR_EXIT;
    }

    if (NULL == url || strlen(url) == 0)
    {
        vSotWarn(avRecordSendOrSaveLogName, "url error.");
        goto ERROR_EXIT;
    }
    
    memset(serverUrl, 0, sizeof(serverUrl));
    snprintf(serverUrl, sizeof(serverUrl), "%s/%s", url, sendContext->fileName);
    snprintf(filePath, sizeof(filePath), "%s", sendContext->localPath);
    saveType = sendContext->saveType;

    clientFd = fopen(filePath, "r+");
    if(NULL == clientFd)
    {
        ret = ERROR;
        goto ERROR_EXIT;
    }

    serverFd = curlClientWriteOpen(serverUrl, 20, username, password, NULL, NULL, NULL, NULL);
    if (serverFd < 0)
    {
        vSotInfo(avRecordSendOrSaveLogName, "%s: serverFd error.", __FUNCTION__);
        fclose(clientFd);
        ret = ERROR;
        goto ERROR_EXIT;
    }

    signal(SIGPIPE, SIG_IGN);
    
    while((len = fread(tempBuf, 1, sizeof(tempBuf), clientFd)) > 0)
    {
        add = uSocketSafeWriteData(serverFd, tempBuf, len);
        if(add<=0)
        {
            close(serverFd);
            fclose(clientFd);
            ret = ERROR;
            goto ERROR_EXIT;
        }
        memset(tempBuf, 0, sizeof(tempBuf));
    }

    close(serverFd);
    fclose(clientFd);

ERROR_EXIT:
    if (AV_RECORD_SAVE_TYPE_SERVER == saveType)
    {
        snprintf(cmdBuf, sizeof(cmdBuf), "rm -rf %s", filePath);
        vSystem(cmdBuf);
    }

    return ret;
}