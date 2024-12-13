/**
 * @file imCtiActiveUri.c
 * @brief imCti模块收到外部请求的处理模块
 * @author Shawn 2019-01-17
 */

#include "imCtiActiveUri.h"
#include "imCtiApi.h"
#include "imCtiConfig.h"
#include "vSotBaseDefs.h"
#include "uMem.h"
#include "uEvent.h"
#include "uParaUrl.h"
#include "uString.h"
#include "ctiApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define IM_CTI_IRCUT_ON    1
#define IM_CTI_IRCUT_OFF   0

STATIC status_t imCtiActiveUriParse(char *queryString, char *result, int32_t resultLen);

STATIC char *imCtiActiveUriLogName = "vsot.imCti.activeUri";

/*
* @brief imCti active uri模块初始化
* @param none
* @return OK/ERROR
*/
status_t imCtiActiveUriInit()
{
    ctiActiveUriProcessFuncWithErrnoRegister(imCtiActiveUriParse);
    return OK; 
}

status_t imCtiActiveUriUnInit()
{
    ctiActiveUriProcessFuncWithErrnoUnregister(imCtiActiveUriParse);
    return OK; 
}

STATIC activeUriErr_e imCtiActiveUriParse(char *queryString, char *result, int32_t resultLen)
{
    int32_t len = 0;
    int32_t ircutValue = 0;
    activeUriErr_e ret = ACTIVE_URI_UNCOMPLETED;
    char *keyValue = NULL;
    char string[MAX_IMCTI_URL_LEN];
    
    if (NULL == queryString)
    {
        return ERROR;    
    }
    
    vSotDebug(imCtiActiveUriLogName, "queryString = [%s]\n", queryString);

    memset(string, 0, sizeof(string));
    keyValue = uParaUrlGetString(queryString, IM_CTI_PARAM_KEY, NULL);

    if (keyValue)
    {
        if (0 == strcmp(keyValue, IM_CTI_PARAM_VALUE_LOCK))
        {
            imCtiUriRecvInfo_t info;
            info.uriString = uStrGetCopy(queryString);
            
            if (OK ==imCtiEgsOpen(&info))
            {
                strcpy(result, "success");
            }
            else
            {
                strcpy(result, "fail");
            }
            uFree(info.uriString);
            ret = ACTIVE_URI_OK;
        }
        else if (0 == strcmp(keyValue, IM_CTI_PARAM_IRCUT_ON))
        {
            ircutValue = IM_CTI_IRCUT_ON;
            uEventRaise("IM_VIDEO_IRCUT_DAYNIGHT_STATE", (int32_t *)&ircutValue, sizeof(int32_t));
            ret = ACTIVE_URI_OK;
        }
        else if (0 == strcmp(keyValue, IM_CTI_PARAM_IRCUT_OFF))
        {
            ircutValue = IM_CTI_IRCUT_OFF;
            uEventRaise("IM_VIDEO_IRCUT_DAYNIGHT_STATE", (int32_t *)&ircutValue, sizeof(int32_t));
            ret = ACTIVE_URI_OK;
        }
        goto RET_FREE;
    }

    len = strlen(IM_CTI_PARAM_EGS);
    
    if (0 == strncasecmp(queryString, IM_CTI_PARAM_EGS, len))
    {
        snprintf(string, sizeof(string), "%s", queryString+len);

        if (0 == strncasecmp(queryString+len, IM_CTI_PARAM_DOOR_OPEN, strlen(IM_CTI_PARAM_DOOR_OPEN)))
        {
            /* 通知doorCore开门 */
            ret = ACTIVE_URI_UNCOMPLETED;
        }
        else
        {
            ret = imCtiOutputTrigger(string);
        }
        
        goto RET_FREE;
    }
    
    RET_FREE:
        uFree(keyValue);
        return ret;
}

