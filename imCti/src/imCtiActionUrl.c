/**
 * @file imCtiActionUrl.c
 * @brief action url处理模块，根据action url配置，生成对应的url发出去
 * @author Shawn 2019-01-17
 */

#include "imCtiConfig.h"
#include "vSotBaseDefs.h"
#include "uEvent.h"
#include "uMem.h"
#include "ctiApi.h"
#include "cfmActionUrlVar.h"
#include "vSotConfigItem.h"
#include "outputApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC char *imCtiActionUrlLogName = "vsot.imCti.actionUrl";

status_t imUrlVarReplaceProcess(char *url, imCtiActionUrlType_e type ,char *nameBuf)
{
    char temp[FILE_NAME_LEN_MAX];
    char itemName[FILE_NAME_LEN_MAX];
    int index = 0;
    memset(itemName, 0, sizeof(itemName));
    memset(temp, 0, sizeof(temp));

    if(NULL == url || NULL == nameBuf)
    {
        vSotDebug(imCtiActionUrlLogName, "url or nameBuf is NULL\n");
        return ERROR;
    }

    if(0 != strcmp(nameBuf, "alerm") && strlen(nameBuf) > 0)
    {
        snprintf(temp, sizeof(temp), "%s", nameBuf);
    }
    else
    {
        if(VSOT_ACTION_URL_RST_INPUT1 == type || VSOT_ACTION_URL_INPUT1 == type)
        {
            index = 1;
        }
        else if(VSOT_ACTION_URL_RST_INPUT2 == type ||  VSOT_ACTION_URL_INPUT2 == type)
        {
            index = 2;
        }
        else if (VSOT_ACTION_URL_RST_INPUT3 == type || VSOT_ACTION_URL_INPUT3 == type)
        {
            index = 3;
        }
        else
        {
            vSotDebug(imCtiActionUrlLogName, "Input type is not exist\n");
        }
        snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_INPUT_PREFIX, index, CONFIG_VSOT_INPUT_ACTION);
        configItemValueGet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_INPUT_LIST, itemName, temp);  

        if(0 != strncmp(temp,"switch",6) &&  0 != strncmp(temp,"sensor",6))
        {
            memset(temp, 0, sizeof(temp));
            sprintf(temp, "%s%d", CONFIG_VSOT_INPUT_PREFIX, index);
        }
    }

    uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$trigger", temp);

    if(0 != strcmp(nameBuf, "alerm"))
    {
        if(VSOT_ACTION_URL_OUTPUT1 == type || VSOT_ACTION_URL_OUTPUT2 == type || \
                VSOT_ACTION_URL_INPUT1 == type || VSOT_ACTION_URL_INPUT2 == type || VSOT_ACTION_URL_INPUT3 == type)
        {
            if(0 == strncmp(temp, "Input", 5))
            {
                uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$status", "trigger");
            }
            else
            {
                uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$status", "open");
            }
        }
        else if(VSOT_ACTION_URL_RST_OUTPUT1 == type || VSOT_ACTION_URL_RST_OUTPUT2 == type ||\
                    VSOT_ACTION_URL_RST_INPUT1 == type || VSOT_ACTION_URL_RST_INPUT2 == type || VSOT_ACTION_URL_RST_INPUT3 == type)
        {
            if(0 == strncmp(temp, "Input", 5))
            {                
                uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$status", "reset");
            }
            else
            {                
                uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$status", "close");
            }
        }
        else
        {
            vSotDebug(imCtiActionUrlLogName, "Failed to get trigger\n");
        }
    }
    else if(0 == strcmp(nameBuf, "alerm"))
    {
        uStrReplaceKey(url, MAX_IMCTI_URL_LEN - 1, "$status", nameBuf);
    }
    else
    {
        vSotDebug(imCtiActionUrlLogName, "Failed to get nameBuf\n");
        return ERROR;
    }

    return OK;
}

char *imOutputModeEventToString(outputTriggerMode_e outputMode)
{
    switch(outputMode)
    {
        case OUTPUT_TRIGGER_BY_SMS:
        {
            return "SMS";
        }
        case OUTPUT_TRIGGER_BY_DTMF:
        {            
            return "DTMF";
        }
        case OUTPUT_TRIGGER_BY_URI:
        {
            return "URL";
        }
        case OUTPUT_TRIGGER_BY_INPUT:
        {
            return "INPUT";
        }
        case OUTPUT_TRIGGER_BY_CALL:
        {
            return "CALL";
        }
        case OUTPUT_TRIGGER_BY_ATE:
        {
            return "ATE";
        }
        case OUTPUT_TRIGGER_BY_DSSKEY:
        {
            return "DSSKEY";
        }
        case OUTPUT_TRIGGER_BY_EGS:
        {
            return "EGS";
        }

        default:
            vSotDebug(imCtiActionUrlLogName, "no such output type = [%d]\n", outputMode);
            return "";
    }
}

/*
* @brief 负责将action 事件发送给cti线程
* @param type action url的类型
* @return 无
*/
void imCtiActionUrlMsgSendByType(imCtiActionUrlType_e type, int32_t outputMode)
{
    char url[MAX_IMCTI_URL_LEN] = {'\0'};
    char newUrl[MAX_IMCTI_URL_LEN] = {'\0'};
    char temp[NAME_LEN_MAX];
    imCtiActionUrlType_e tempType = type;
    int inputNum = 0;
    int inputIndex = 0;
    int sensorIndex = 0;

    memset(temp, 0 ,sizeof(temp));
    
    if( VSOT_ACTION_URL_SENSOR1 == tempType || VSOT_ACTION_URL_SENSOR2 == tempType)
    {
        inputNum = sysInfoGetInputNums();
        for(inputIndex = 0; inputIndex < inputNum; inputIndex++)
        {
            sensorIndex = inputConfigCheckInputActionWithDoorSensorkey(inputIndex);
            if(1 == sensorIndex && VSOT_ACTION_URL_SENSOR1 == tempType)
            {
                sprintf(temp, "%s", "alerm");
                break;
            }
            else if(2 == sensorIndex && VSOT_ACTION_URL_SENSOR2 == tempType)
            {
                sprintf(temp, "%s", "alerm");
                break;
            }
        }

        if(0 == inputIndex)
        {
            tempType = VSOT_ACTION_URL_INPUT1;
        }
        else if(1 == inputIndex)
        {
            tempType = VSOT_ACTION_URL_INPUT2;
        }
        else if(2 == inputIndex)
        {
            tempType = VSOT_ACTION_URL_INPUT3;
        }
        else
        {
            /*do nothing*/
        }
    }

    imCtiConfigActionUrlGet(tempType, url, MAX_IMCTI_URL_LEN-1);

    if(!strlen(temp))
    {
        uStrSafeCopy(temp, NAME_LEN_MAX-1, imOutputModeEventToString(outputMode));
    }

    if(type != VSOT_ACTION_URL_TAMPER && type != VSOT_ACTION_URL_RST_TAMPER)
    {
        imUrlVarReplaceProcess(url, tempType, temp);
    }

    if (strlen(url) <= 0)
    {
        vSotWarn(imCtiActionUrlLogName, "get action url error!\n");
        return;
    }

    cfmActionUrlVarParseUrl(url, newUrl, MAX_IMCTI_URL_LEN-1, -1, 0, "", TRUE);
    ctiActionUrlWithoutParseMsgSend(newUrl);

    vSotDebug(imCtiActionUrlLogName, "action url message send.\n");
}


