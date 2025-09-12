#include <stdio.h>

#include "cJSON.h"
#include "pfmSms.h"
#include "securityApi.h"
#include "vSotBaseDefs.h"
#include "outputApi.h"

STATIC char *imOutputJsonLogName = "vsot.output.cJson";

STATIC void outputSendSmsResult(int32_t line, char* number, char* sessionId, cJSON* data)
{
    char msgLenStr[256] = {0}; //平台数组大小 512
    cJSON *responseData = NULL;
    char *strData = NULL;
    cJSON *dataCopy  = NULL;
    if (!data || !sessionId || !number)
    {
        vSotError(imOutputJsonLogName,"param is NULL !\n");
        return ;
    }

    responseData = cJSON_CreateObject();
    if (NULL == responseData)
    {
        return;
    }
    
    uParaAddString(&responseData, "type", "response");
    uParaAddString(&responseData, "sessionId", sessionId);
    uParaAddString(&responseData, "command", "relayCtrl");
    dataCopy = cJSON_Duplicate(data, 1);  // 拷贝一份，data谁申请的谁释放
    uParaAddObject(&responseData, "data", &dataCopy);

    strData = cJSON_Print(responseData);
    
    if (strData == NULL)
    {
        cJSON_Delete(responseData);
        return ;
    }
    
    memset(msgLenStr, 0, sizeof(msgLenStr));
    snprintf(msgLenStr, sizeof(msgLenStr), "%s", strData);

    vSotDebug(imOutputJsonLogName,"msgLenStr is [ %s ]\n", msgLenStr);

    pfmSmsSendRequest(0, line, number, msgLenStr);

    cJSON_Delete(responseData);
    uFree(strData);
}

cJSON *outputRelayCtrlByJson(cJSON *data)
{
    cJSON *array = NULL;
    cJSON *responseData = NULL;
    cJSON *relayObject = NULL;
    cJSON *relayItem = NULL;
    cJSON *resultItem = NULL;
    int32_t total = 0, i = 0;
    char relay[5] = {0};
    char action[8] = {0};
    char code[40] = {0};
    char mode[8] = {0};
    bool_t alwaysOpen = FALSE;
    status_t ret = ERROR;

    if (!data)
    {
        return responseData;
    }

    responseData = cJSON_CreateObject();
    array = cJSON_GetObjectItem(data, "relays");
    relayItem = cJSON_CreateArray();
    if (responseData && array && relayItem)
    {
        cJSON_AddItemToObject(responseData, "relays", relayItem);

        total = cJSON_GetArraySize(array);
        for (i = 0; i < total; i++)
        {
            relayObject = cJSON_GetArrayItem(array, i);
            if(NULL == relayObject)
            {
                cJSON_Delete(responseData);
                return NULL;
            }

            alwaysOpen = FALSE;
            memset(relay, 0, sizeof(relay));
            memset(action, 0, sizeof(action));
            memset(code, 0, sizeof(code));
            memset(mode, 0, sizeof(mode));

            imGetItemValueFromObject("index", relay, sizeof(relay),  relayObject);
            imGetItemValueFromObject("smsCode", code, sizeof(code),  relayObject);
            imGetItemValueFromObject("action", action, sizeof(action),  relayObject);
            imGetItemValueFromObject("mode", mode, sizeof(mode), relayObject);
            if (0 == strcmp(action, "on"))
            {
                if (0 == strcmp(mode, "long"))
                {
                    alwaysOpen = TRUE;
                }

                ret = imSecurityOutputTriggerBySmsWithIndex(atoi(relay)-1, code, alwaysOpen);
                resultItem = cJSON_CreateObject();
                cJSON_AddStringToObject(resultItem, "index", relay);
                if (ret == OK)
                {
                    cJSON_AddStringToObject(resultItem, "result", "success");
                }
                else
                {
                    cJSON_AddStringToObject(resultItem, "result", "failed");
                }
                cJSON_AddItemToArray(relayItem, resultItem);                
            }
            else if (0 == strcmp(action, "off"))
            {
                ret = imSecurityOutputResetBySms(atoi(relay)-1, code);
                resultItem = cJSON_CreateObject();
                cJSON_AddStringToObject(resultItem, "index", relay);
                if (ret == OK)
                {
                    cJSON_AddStringToObject(resultItem, "result", "success");
                }
                else
                {
                    cJSON_AddStringToObject(resultItem, "result", "failed");
                }
                cJSON_AddItemToArray(relayItem, resultItem);
            }
        }
    }

    return responseData;
}

status_t outputSmsJsonProcess(imSecuritySmsEvent_t param)
{
    cJSON * root = NULL;
    cJSON * data = NULL;
    cJSON *strInfo = NULL;
    char cmdStr[64] = {0};
    char sessionID[64] = {0};
    char command[64] = {0};
    int32_t ret = ERROR;

    if (NULL == param.content || 0 == strlen(param.content) || NULL == param.number || 0 == strlen(param.number))
    {
        vSotError(imOutputJsonLogName, "data is NULL ! \n");
        return ret;
    }

    root = cJSON_Parse(param.content);
    if (NULL == root)
    {
        vSotDebug(imOutputJsonLogName, "root apply is NULL ! \n");
        goto cleanup;
    }

    imGetItemValueFromObject("type", cmdStr, sizeof(cmdStr), root);
    imGetItemValueFromObject("sessionId", sessionID, sizeof(sessionID), root);
    imGetItemValueFromObject("command", command, sizeof(command), root);
    vSotDebug (imOutputJsonLogName,"type is [ %s ] sessionId is [ %s ], command is [ %s ]\n", cmdStr, sessionID, command);

    if (strcmp(command, "relayCtrl") != 0 || 0 == strlen(sessionID) || strcmp(cmdStr, "request") != 0)
    {
        vSotDebug(imOutputJsonLogName, "request is error ! \n");
        ret = OK;
        goto cleanup;
    }

    if (strcmp(command, "relayCtrl") == 0)
    {
        data = cJSON_GetObjectItem(root, "data");

        strInfo = outputRelayCtrlByJson(data);
        outputSendSmsResult(param.line, param.number, sessionID, strInfo);
    }

cleanup:  
    if (root) {
        cJSON_Delete(root);  
    }
    if (strInfo) {
        cJSON_Delete(strInfo);
    }

    return ret;
}
