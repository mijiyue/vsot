#include "webUnit.h"
#include "vSotBaseDefs.h"
#include "vSotConfigItem.h"
#include "webSerial.h"
#include "serialApi.h"
#include "imCtiApi.h"
#include "rc_database.h"
#include "configItemDefine.h"
#include <arpa/inet.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebSerialLogName = "vsot.web.serial";

void webEnableTypeRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_TYPE_MODE);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }

}

RLSTATUS webEnableTypeWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_TYPE_MODE, (char *)pInputBuf);
    return OK;
}

void webBaudRateRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_BAUD_RATE);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }
}

RLSTATUS webBaudRateWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_BAUD_RATE, (char *)pInputBuf);
    return OK;
}

void webIntervalRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_INTERVAL, (char *)pOutputBuf);
}

RLSTATUS webIntervalWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_SERIAL_MODE, "", CONFIG_SERIAL_INTERVAL, (char *)pInputBuf);
    return OK;
}


RLSTATUS webSerialUrlInfoWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    char type[8];
    char ip[16];
    char port[8];
    char itemName[MAX_IMCTI_URL_LEN];
    char info[MAX_IMCTI_URL_LEN];
    struct sockaddr_in sa;
    int32_t offset = 0;

    memset(type, 0, 8);
    memset(itemName, 0, 256);
    memset(ip, 0, 16);
    memset(port, 0, 8);

    CgiLookup(pEnv, "VSOT_SerialAgreement_R", type, 8);
    if (atoi(type) == 1)
    {
        offset += snprintf(itemName, MAX_IMCTI_URL_LEN, "%s", IM_SERIAL_MODE_HTTP);
    }
    else if (atoi(type) == 2)
    {
        offset += snprintf(itemName, MAX_IMCTI_URL_LEN, "%s", IM_SERIAL_MODE_TCP);
    }
    else if (atoi(type) == 3)
    {
        offset += snprintf(itemName, MAX_IMCTI_URL_LEN, "%s", IM_SERIAL_MODE_UDP);
    }
    else if (atoi(type) == 0)//none直接清空配置
    {
        configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_UART_URL, "");
        return OK;
    }
    else
    {
        return ERROR;
    }

    CgiLookup(pEnv, "VSOT_SerialIP_R", ip, 16);
    if (0 > strlen(ip) || (inet_pton(AF_INET, ip, &(sa.sin_addr)) != 1))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -17, NULL);
        return ERROR;
    }
    offset += snprintf(itemName + offset, MAX_IMCTI_URL_LEN - offset, "%s", ip);

    CgiLookup(pEnv, "VSOT_SerialPort_R", port , 8);
    if (0 > strlen(port) || 0 > atoi(port)  || 65535 < atoi(port))
    {
        VD_ERROR_ClearError("IP");
        VD_ERROR_RegisterError("IP", -127, NULL);
        return ERROR;
    }
    offset += snprintf(itemName + offset, MAX_IMCTI_URL_LEN - offset, ":%s", port);

    if (atoi(type) == 1)
    {
        CgiLookup(pEnv, "VSOT_SerialHttpInfo_R", info, MAX_IMCTI_URL_LEN); 
        snprintf(itemName + offset, MAX_IMCTI_URL_LEN - offset, "/%s", info);
    }

    configItemValueSet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_UART_URL, itemName);

    return OK;
}

int32_t webSerialAgreementTypeGet(const char* pUrl)
{
    if (0 == strncmp(pUrl, IM_SERIAL_MODE_HTTP, strlen(IM_SERIAL_MODE_HTTP)))
    {
        return 1;
    }
    else if (0 == strncmp(pUrl, IM_SERIAL_MODE_TCP, strlen(IM_SERIAL_MODE_TCP)))
    {
        return 2;
    }
    else if (0 == strncmp(pUrl, IM_SERIAL_MODE_UDP, strlen(IM_SERIAL_MODE_UDP)))
    {
        return 3;
    }

    return 0;
}

void webSerialAgreementRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[MAX_IMCTI_URL_LEN];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;
    
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_UART_URL, itemName);
    num = webSerialAgreementTypeGet(itemName);

    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';
        
        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTstring);
    }   
}

void webSerialIpRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[MAX_IMCTI_URL_LEN];
    char *info = NULL;
    char *ip = NULL;
    
    memset(itemName, 0, MAX_IMCTI_URL_LEN);
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_UART_URL, itemName);
    if (0 == strncmp(itemName, IM_SERIAL_MODE_HTTP, strlen(IM_SERIAL_MODE_HTTP)))
    {
        info = itemName+strlen(IM_SERIAL_MODE_HTTP);
    }
    else if (0 == strncmp(itemName, IM_SERIAL_MODE_TCP, strlen(IM_SERIAL_MODE_TCP)))
    {
        info = itemName+strlen(IM_SERIAL_MODE_TCP);
    }
    else if (0 == strncmp(itemName, IM_SERIAL_MODE_UDP, strlen(IM_SERIAL_MODE_UDP)))
    {
        info = itemName+strlen(IM_SERIAL_MODE_UDP);
    }
    else
    {
        return ;
    }
    
    ip = strtok(info, ":");
    sprintf((char *)pOutputBuf, "%s", ip);
}

void webSerialPortRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{   
    char itemName[MAX_IMCTI_URL_LEN];
    char *info = NULL;
    char *portStr = NULL;
    int32_t size = 0;

    memset(itemName, 0, MAX_IMCTI_URL_LEN);
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_UART_URL, itemName);
    if (0 == strncmp(itemName, IM_SERIAL_MODE_HTTP, strlen(IM_SERIAL_MODE_HTTP)))
    {
        info = itemName+strlen(IM_SERIAL_MODE_HTTP);
    }
    else if (0 == strncmp(itemName, IM_SERIAL_MODE_TCP, strlen(IM_SERIAL_MODE_TCP)))
    {
        info = itemName+strlen(IM_SERIAL_MODE_TCP);
    }
    else if (0 == strncmp(itemName, IM_SERIAL_MODE_UDP, strlen(IM_SERIAL_MODE_UDP)))
    {
        info = itemName+strlen(IM_SERIAL_MODE_UDP);
    }
    else
    {
        return ;
    }

    portStr = strstr(info, ":");
    if (NULL != portStr)
    {
        portStr = portStr+1;
        if (NULL != strstr(portStr, "/"))
        {
            size = strstr(portStr, "/") - portStr + 1;
            snprintf((char *)pOutputBuf, size, "%s", portStr);
        }
        else
        {
            sprintf((char *)pOutputBuf, "%s", portStr);
        }
    }
}

void webSerialHttpInfoRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[MAX_IMCTI_URL_LEN];
    char *info = NULL;
    char *httpInfo = NULL;
    
    memset(itemName, 0, MAX_IMCTI_URL_LEN);
    configItemValueGet(CONFIG_MODULE_CTI, CONFIG_VSOT_IMCTI_LIST, CONFIG_VSOT_UART_URL, itemName);
    if (0 == strncmp(itemName, IM_SERIAL_MODE_HTTP, strlen(IM_SERIAL_MODE_HTTP)))
    {
        info = itemName+strlen(IM_SERIAL_MODE_HTTP);
        httpInfo = strstr(info, "/")+1;
        if (NULL != httpInfo)
        {
            sprintf((char *)pOutputBuf, "%s", httpInfo);
        }
    }
}


RLSTATUS webServerToSerialEnableWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_SERIAL_MODE, "", CONFIG_SERVER_TO_SERIAL_ENABLE, (char *)pInputBuf);
    return OK;
}

void webServerToSerialEnableRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_SERIAL_MODE, "", CONFIG_SERVER_TO_SERIAL_ENABLE);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }
}

RLSTATUS webServerToSerialPortWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_SERIAL_MODE, "", CONFIG_SERVER_TO_SERIAL_PORT, (char *)pInputBuf);
    return OK;
}

void webServerToSerialPortRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    configItemValueGet(CONFIG_SERIAL_MODE, "", CONFIG_SERVER_TO_SERIAL_PORT, (char *)pOutputBuf);
}

RLSTATUS webServerToSerialProtocolWrite(environment *pEnv, void *pObject, void *pInputBuf, sbyte *pArgs)
{
    configItemValueSet(CONFIG_SERIAL_MODE, "", CONFIG_SERVER_TO_SERIAL_PROTOCOL, (char *)pInputBuf);
    return OK;
}

void webServerToSerialProtocolRead(environment *pEnv, void *pOutputBuf, void *pObject, sbyte *pArgs)
{
    char itemName[40];
    sbyte4 receivedOption;
    char pTempString[32];
    int32_t num = 0;
    
    num = configItemValueGetInteger(CONFIG_SERIAL_MODE, "", CONFIG_SERVER_TO_SERIAL_PROTOCOL);
    if (OK == WCTOOLS_RetrieveArgument(pArgs, 0, pTempString, 32))
    {
        receivedOption = atoi( pTempString );
        *((sbyte *)pOutputBuf) = '\0';

        if (receivedOption == num)
        {
            sprintf((char *)pOutputBuf, "%s", kVD_SelectedString);
        }
    }
    else
    {
        CONVERT_ToStr(pObject, pOutputBuf, kDTinteger);
    }
}