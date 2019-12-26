/**
 * @file onvifServer.c
 * @brief onvif server 相关接口实现
 * @author Candy 2019-08-28
 */

#include "cameraApi.h"
#include "onvifServer.h"
#include "onvifApi.h"
#include "stdsoap2.h"
#include "soapStub.h"
#include "coreBaseTypes.h"
#include "vcoreReboot.h"
#include "vSotBaseDefs.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "vSotConfigItem.h"

#include "logApi.h"
#include "uMap.h"
#include "uString.h"
#include "ulist.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>


STATIC char *onvifServerlogName = "onvif.server";

STATIC status_t onvifServerGetInterfacesInfo(onvifInterfaceInfo_t *info)
{
    u_long localIp = 0;
    
    if (NULL == info)
    {
        return ERROR;
    }
    
    nmGetMacAddress(info->mac, 0);
    uStrSafeCopy(info->name, sizeof(info->name), nmGetActiveInterfaceName());
    uStrSafeCopy(info->token, sizeof(info->token), info->name);

    if (configItemValueGetInteger(NET_MODULE_HEAD, "", NET_DHCP_ENABLED))
    {
        info->ipv4.mode = ONVIF_NET_DHCP;
    }
    else
    {
        info->ipv4.mode = ONVIF_NET_MANUAL;
    }

    localIp = nmGetActiveNonVirtualIp(NULL);
    uStrSafeCopy(info->ipv4.address, sizeof(info->ipv4.address), inet_ntoa(*((struct in_addr *)&localIp)));

    info->ipv4.PrefixLength = 24;

    return OK;
}

STATIC soap_status onvifSvrWsddProbeFunc(struct soap *soap, wsdd__ProbeType *request, wsdd__ProbeMatchesType *ProbeMatches)
{
    char ipStr[ONVIF_UUID_LEN] = {0};
    char magId[ONVIF_UUID_LEN] = {0};
    onvifInterfaceInfo_t interfaceInfo;

    onvifLog("onvifSvrWsddProbeFunc.\n");

    if (NULL==soap || NULL==request || NULL==ProbeMatches)
    {
        return SOAP_OK;
    }
    
    ProbeMatches->ProbeMatch = (struct wsdd__ProbeMatchType *)soap_malloc(soap, sizeof(struct wsdd__ProbeMatchType));
    if (ProbeMatches->ProbeMatch)
    {
        memset(&interfaceInfo, 0, sizeof(interfaceInfo));
        onvifServerGetInterfacesInfo(&interfaceInfo);
        
        memset(magId, 0, sizeof(magId));
        snprintf(magId, sizeof(magId), "urn:uuid:2419d68a-2dd2-21b2-a205-%s", interfaceInfo.mac);
        onvifLog("%s.\n", magId);

        snprintf(ipStr, sizeof(ipStr), "http://%s:%d/onvif/device_service", interfaceInfo.ipv4.address, ONVIF_SERVER_PORT);
        onvifLog("%s.\n", ipStr);

        ProbeMatches->__sizeProbeMatch = 1;
        ProbeMatches->ProbeMatch->XAddrs = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        ProbeMatches->ProbeMatch->Types = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        ProbeMatches->ProbeMatch->Scopes = (struct wsdd__ScopesType*)soap_malloc(soap, sizeof(struct wsdd__ScopesType));

        ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceProperties = (struct wsa__ReferencePropertiesType*)soap_malloc(soap,sizeof(struct wsa__ReferencePropertiesType));
        ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceParameters = (struct wsa__ReferenceParametersType*)soap_malloc(soap,sizeof(struct wsa__ReferenceParametersType));
        ProbeMatches->ProbeMatch->wsa__EndpointReference.ServiceName = (struct wsa__ServiceNameType*)soap_malloc(soap,sizeof(struct wsa__ServiceNameType));
        ProbeMatches->ProbeMatch->wsa__EndpointReference.PortType = (char **)soap_malloc(soap, sizeof(char *) * ONVIF_INFO_LENGTH);
        ProbeMatches->ProbeMatch->wsa__EndpointReference.__any = (char **)soap_malloc(soap, sizeof(char*) * ONVIF_INFO_LENGTH);
        ProbeMatches->ProbeMatch->wsa__EndpointReference.__anyAttribute = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        ProbeMatches->ProbeMatch->wsa__EndpointReference.Address = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        
        if (ProbeMatches->ProbeMatch->Scopes)
        {
            ProbeMatches->ProbeMatch->Scopes->__item = (char *)soap_malloc(soap, 1024);
            memset(ProbeMatches->ProbeMatch->Scopes->__item, 0, sizeof(ProbeMatches->ProbeMatch->Scopes->__item));
            //Scopes MUST BE
            strcat(ProbeMatches->ProbeMatch->Scopes->__item, "onvif://www.onvif.org/type/NetworkVideoTransmitter");
            ProbeMatches->ProbeMatch->Scopes->MatchBy = NULL;
        }
        
        strcpy(ProbeMatches->ProbeMatch->XAddrs, ipStr);

        strcpy(ProbeMatches->ProbeMatch->Types, request->Types);
        onvifLog("wsdd__Probe->Types=%s\n",request->Types);

        ProbeMatches->ProbeMatch->MetadataVersion = 1;

        //ws-discovery规定 为可选项
        ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceProperties->__size = 0;
        ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceProperties->__any = NULL;
        ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceParameters->__size = 0;
        ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceParameters->__any = NULL;

        ProbeMatches->ProbeMatch->wsa__EndpointReference.PortType[0] = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        //ws-discovery规定 为可选项
        strcpy(ProbeMatches->ProbeMatch->wsa__EndpointReference.PortType[0], "ttl");
        ProbeMatches->ProbeMatch->wsa__EndpointReference.ServiceName->__item = NULL;
        ProbeMatches->ProbeMatch->wsa__EndpointReference.ServiceName->PortName = NULL;
        ProbeMatches->ProbeMatch->wsa__EndpointReference.ServiceName->__anyAttribute = NULL;
        ProbeMatches->ProbeMatch->wsa__EndpointReference.__any[0] = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        strcpy(ProbeMatches->ProbeMatch->wsa__EndpointReference.__any[0], "Any");
        strcpy(ProbeMatches->ProbeMatch->wsa__EndpointReference.__anyAttribute, "Attribute");
        ProbeMatches->ProbeMatch->wsa__EndpointReference.__size = 0;
        strcpy(ProbeMatches->ProbeMatch->wsa__EndpointReference.Address, magId);
        
    }
    
    if (soap->header)
    {
        soap->header->wsa__To = "http://schemas.xmlsoap.org/ws/2004/08/addressing/role/anonymous";
        soap->header->wsa__Action = "http://schemas.xmlsoap.org/ws/2005/04/discovery/ProbeMatches";
        soap->header->wsa__RelatesTo = (struct wsa__Relationship*)soap_malloc(soap, sizeof(struct wsa__Relationship));

        if (soap->header->wsa__MessageID)
        {
            onvifLog("onvifSvrWsddProbeFunc [%s].\n", soap->header->wsa__MessageID);
        }

        if (soap->header->wsa__RelatesTo)
        {
            soap->header->wsa__RelatesTo->__item = soap->header->wsa__MessageID;
            soap->header->wsa__RelatesTo->RelationshipType = NULL;
            soap->header->wsa__RelatesTo->__anyAttribute = NULL;
        }

        soap->header->wsa__MessageID =(char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        uStrSafeCopy(soap->header->wsa__MessageID, ONVIF_INFO_LENGTH, magId+4);
    }
    
    return SOAP_OK; 
    

}

STATIC soap_status onvifServerSetSystemDateAndTimeProcess(struct soap *soap, struct _tds__SetSystemDateAndTime *request, struct _tds__SetSystemDateAndTimeResponse *response)
{
    int32_t value = 0;
    int32_t timeZoneMun =0;
    int tzValue;
    char tzStr[40];
    
    memset(tzStr, 0, sizeof(tzStr));
    
    if (NULL == request || NULL == soap)
    {
        return SOAP_OK;
    }
    onvifLog("onvifSetSystemDateAndTime.\n");
    
    if (tt__SetDateTimeType__NTP == request->DateTimeType)
    {
        onvifLog("ntp.\n");
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_ENABLE, "1");
    }
    else
    {
        onvifLog("manual.\n");
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_ENABLE, "0");
        if (NULL == request->UTCDateTime)
        {
            onvifLog("param error!\n");
            return SOAP_ERR;
        }
        else
        {
            tmSettingTimeManual(request->UTCDateTime->Date->Year, (request->UTCDateTime->Date->Month)-1, request->UTCDateTime->Date->Day, request->UTCDateTime->Time->Hour, request->UTCDateTime->Time->Minute, 0, 0);
        }
    }
    
    if (xsd__boolean__true_ == request->DaylightSavings)
    {
        onvifLog("enable dls.\n");
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_TYPE, "1");
    }
    else
    {
        onvifLog("disabled dls.\n");
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_TYPE, "0");
    }
    
    if (NULL == request->TimeZone)
    {
        onvifLog("param error!\n");
        return SOAP_ERR;
    }
    else
    {
        for(timeZoneMun = 0 ; timeZoneMun<41; timeZoneMun++)
        {
            tzValue = tmTzValueGetTzIndex(timeZoneMun);
            tmTzDescGet(tzValue, tzStr, sizeof(tzStr));
            if (0 == STRCMP(tzStr, request->TimeZone->TZ))
            {
                onvifLog("tzStr is %s.\n", tzStr);
                configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_TIME_ZONE_NAME, request->TimeZone->TZ);
            }
            else
            {
                onvifLog("Parameters not supported.\n");
            }
        }
    }
    
#if 0
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_SERVER, request->);
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SECOND_SNTP_SERVER, request->);
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_TIMEOUT, request->);
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_MIN_OFFSET, request->);
    
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_LOCATION, request->); 0 1 2 3 4
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_RULE_MODE, request->); 1 2  0是置灰的
    
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_START_MON, request->);0-11
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_START_WEEK, request->);0-6
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_START_WDAY, request->);0-6
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_START_HOUR, request->);0-23
    
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_END_MON, request->);0-11
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_END_WEEK, request->);0-6
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_END_WDAY, request->);0-6
    configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_END_HOUR, request->);0-23
        
#endif
    configApplySave();
    return SOAP_OK;

}

STATIC void getDateTime(struct tm *tmVal, struct tt__Date *date, struct tt__Time *time)
{
    vSotInfo(onvifServerlogName, "in getDateTime\n");

    if (NULL == tmVal)
    {
        return;
    }

    if (NULL != date)
    {
        date->Year  = tmVal->tm_year + 1900;
        date->Month = tmVal->tm_mon + 1;
        date->Day   = tmVal->tm_mday;
        vSotInfo(onvifServerlogName, "year %d\n",date->Year);
        vSotInfo(onvifServerlogName, "month %d\n",date->Month);
        vSotInfo(onvifServerlogName, "day %d\n",date->Day);

    }

    if (NULL != time)
    {
        time->Hour   = tmVal->tm_hour;
        time->Minute = tmVal->tm_min;
        time->Second = tmVal->tm_sec;
        vSotInfo(onvifServerlogName, "Hour %d\n",time->Hour);
        vSotInfo(onvifServerlogName, "Minute %d\n",time->Minute);
        vSotInfo(onvifServerlogName, "Second %d\n",time->Second);
    }
}

STATIC status_t getSystemDateTime(struct soap *soap, struct tt__DateTime *utcDateTime, struct tt__DateTime *localDateTime)
{
    time_t rawTime;
    struct tm newTime;

    rawTime = time(NULL);
    vSotInfo(onvifServerlogName, "in getSystemDateTime\n");

    if (NULL != utcDateTime)
    {
        gmtime_r(&rawTime, &newTime);

        utcDateTime->Time = (struct tt__Time *)soap_malloc(soap, sizeof(struct tt__Time));
        if (NULL == utcDateTime->Time)
        {
            return ERROR;
        }

        soap_default_tt__Time(soap, utcDateTime->Time);

        utcDateTime->Date = (struct tt__Date *)soap_malloc(soap, sizeof(struct tt__Date));
        if (NULL == utcDateTime->Date)
        {
            return ERROR;
        }

        soap_default_tt__Date(soap, utcDateTime->Date);

        getDateTime(&newTime, utcDateTime->Date, utcDateTime->Time);
    }

    if (NULL != localDateTime)
    {
        localtime_r(&rawTime, &newTime);

        localDateTime->Time = (struct tt__Time *)soap_malloc(soap, sizeof(struct tt__Time));
        if (NULL == localDateTime->Time)
        {
            return ERROR;
        }

        soap_default_tt__Time(soap, localDateTime->Time);

        localDateTime->Date = (struct tt__Date *)soap_malloc(soap, sizeof(struct tt__Date));
        if (NULL == localDateTime->Date)
        {
            return ERROR;
        }

        soap_default_tt__Date(soap, localDateTime->Date);

        getDateTime(&newTime, localDateTime->Date, localDateTime->Time);
    }

    return OK;
}

STATIC status_t onvifTimeZoneGet(char *tz, int32_t tzLen)
{
    int32_t index = 0;
    char itemName[VSOT_ITEM_NAME_MAX_LEN];

    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_PFM_TIME_ZONE_NAME, index, CONFIG_PFM_TIME_ZONE_NAME);
    configItemValueGetWithLen(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, itemName, tz, tzLen);

    return OK;
}

STATIC onvifDateTimeType_e onvifTimeTypeGet()
{
    if ((configItemValueGetInteger(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_ENABLE)))
    {
        return ONVIF_DATE_TIME_TYPE_NTP;
    }
    else
    {
        return ONVIF_DATE_TIME_TYPE_MANUAL;
    }

}

STATIC bool_t onvifDaylightSavingsGet()
{
    int32_t num = 0;

    num = configItemValueGetInteger(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_TYPE);
    if (0 == num)
    {
        return 0;
    }
    else 
    {
        return 1;
    }
}

STATIC soap_status onvifServerGetSystemDateAndTimeProcess(struct soap *soap, struct _tds__GetSystemDateAndTime *request, struct _tds__GetSystemDateAndTimeResponse *response)
{
    time_t currentTime;
    struct tm tm;
    char tz[40];
    
    if (NULL == response || NULL == soap)
    {
        onvifLog("onvifServerGetSystemDateAndTimeProcess param error.\n");
        return SOAP_ERR;
    }

    onvifLog("onvifServerGetSystemDateAndTimeProcess .\n");
    memset(tz, 0, sizeof(tz));
    onvifTimeZoneGet(tz, sizeof(tz));
    
    response->SystemDateAndTime = (struct tt__SystemDateTime *)soap_malloc(soap, sizeof(struct tt__SystemDateTime));
    if (NULL == response->SystemDateAndTime)
    {
        onvifLog("error .\n");
        return soap->error;
    }

    soap_default_tt__SystemDateTime(soap, response->SystemDateAndTime);

    if (ONVIF_DATE_TIME_TYPE_MANUAL == onvifTimeTypeGet())
    {
        onvifLog("tt__SetDateTimeType__Manual .\n");
        response->SystemDateAndTime->DateTimeType = tt__SetDateTimeType__Manual;
    }
    else
    {
        onvifLog("tt__SetDateTimeType__NTP .\n");
        response->SystemDateAndTime->DateTimeType = tt__SetDateTimeType__NTP;
    }

    if (FALSE == onvifDaylightSavingsGet())
    {
        onvifLog("xsd__boolean__false_ .\n");
        response->SystemDateAndTime->DaylightSavings = xsd__boolean__false_;
    }
    else
    {
        onvifLog("xsd__boolean__true_ .\n");
        response->SystemDateAndTime->DaylightSavings = xsd__boolean__true_;
    }

    response->SystemDateAndTime->TimeZone = (struct tt__TimeZone *)soap_malloc(soap, sizeof(struct tt__TimeZone));
    if (NULL == response->SystemDateAndTime->TimeZone)
    {
        return soap->error;
    }

    response->SystemDateAndTime->TimeZone->TZ = (char *)soap_malloc(soap, ONVIF_TOKEN_LEN);
    if (NULL == response->SystemDateAndTime->TimeZone->TZ)
    {
        return soap->error;
    }

    snprintf(response->SystemDateAndTime->TimeZone->TZ, ONVIF_TOKEN_LEN, "%s", tz);
    onvifLog("TZ= %s .\n",tz);

    response->SystemDateAndTime->UTCDateTime = (struct tt__DateTime *)soap_malloc(soap, sizeof(struct tt__DateTime));
    if (NULL == response->SystemDateAndTime->UTCDateTime)
    {
        return soap->error;
    }

    soap_default_tt__DateTime(soap, response->SystemDateAndTime->UTCDateTime);

    response->SystemDateAndTime->LocalDateTime = (struct tt__DateTime *)soap_malloc(soap, sizeof(struct tt__DateTime));
    if (NULL == response->SystemDateAndTime->LocalDateTime)
    {
        return soap->error;
    }

    soap_default_tt__DateTime(soap, response->SystemDateAndTime->LocalDateTime);

    if (ERROR == getSystemDateTime(soap, response->SystemDateAndTime->UTCDateTime, response->SystemDateAndTime->LocalDateTime))
    {
        return soap->error;
    }

    return SOAP_OK;

}

STATIC soap_status onvifServerSystemRebootProcess(struct soap *soap, struct _tds__SystemReboot *request, struct _tds__SystemRebootResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        onvifLog("onvifServerSystemRebootProcess param error.\n");
        return SOAP_ERR;
    }
        onvifLog("SystemReboot .\n");
        vcoreReboot(VCORE_REBOOT_PROCESS);

    return SOAP_OK;
}

STATIC status_t onvifServerAddrConvert(char *src, char *newIP, char *dest, int32_t destLen)
{
    char *ptr = NULL;
    char *addr = NULL;

    if (NULL == src || NULL == dest)
    {
        return ERROR;
    }
    
    if (NULL == newIP || 0 == strlen(newIP))
    {
        uStrSafeCopy(dest, destLen, src);
        
        return ERROR;
    }
    
    ptr = strstr(src, "http://");
    if (NULL == ptr)
    {
        uStrSafeCopy(dest, destLen, src);
        
        return ERROR;
    }
    else
    {
        addr = ptr + strlen("http://");
        
        ptr = strstr(addr, "/");
        if (NULL == ptr)
        {
            snprintf(dest, destLen, "http://%s", newIP);
        }
        else
        {
            snprintf(dest, destLen, "http://%s%s", newIP, ptr);
        }
    }

    return OK;
    
}

STATIC status_t onvifServerGetDeviceInfo(onvifProbeInfo_t *probeInfo)
{
    status_t res = OK;
    
    return res;
}

STATIC soap_status onvifServerGetCapabilitiesProcess(struct soap *soap, struct _tds__GetCapabilities *request, struct _tds__GetCapabilitiesResponse *response)
{
    struct _tds__GetCapabilitiesResponse *res = NULL;
    struct _tds__GetCapabilities newRequest;
    struct soap *newSoap = NULL;
    enum xsd__boolean flag = xsd__boolean__false_;
    onvifProbeInfo_t probeInfo;

    onvifLog("onvifServerGetCapabilitiesProcess.\n");

    if (NULL == response || NULL == soap)
    {
        onvifLog("onvifServerGetCapabilitiesProcess param error.\n");
        return SOAP_OK;
    }
    
    memset(&probeInfo, 0, sizeof(probeInfo));
    if (ERROR == onvifServerGetDeviceInfo(&probeInfo))
    {
        return SOAP_OK;
    }

    response->Capabilities = (struct tt__Capabilities *)soap_malloc(soap, sizeof(struct tt__Capabilities));
    soap_default_tt__Capabilities(soap, response->Capabilities);
    
    response->Capabilities->Analytics = (struct tt__AnalyticsCapabilities*)soap_malloc(soap, sizeof(struct tt__AnalyticsCapabilities));
    soap_default_tt__AnalyticsCapabilities(soap, response->Capabilities->Analytics);
    response->Capabilities->Analytics->AnalyticsModuleSupport = xsd__boolean__false_;
    response->Capabilities->Analytics->RuleSupport = xsd__boolean__false_;
    response->Capabilities->Analytics->XAddr = (char *) soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
    uStrSafeCopy(response->Capabilities->Analytics->XAddr, ONVIF_INFO_LENGTH, probeInfo.analyticsAddr);
    
    response->Capabilities->Device = (struct tt__DeviceCapabilities *)soap_malloc(soap, sizeof(struct tt__DeviceCapabilities));
    soap_default_tt__DeviceCapabilities(soap, response->Capabilities->Device);
    response->Capabilities->Device->XAddr = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
    uStrSafeCopy(response->Capabilities->Device->XAddr, ONVIF_INFO_LENGTH, probeInfo.deviceAddr);

    response->Capabilities->Device->Network = (struct tt__NetworkCapabilities *)soap_malloc(soap, sizeof(struct tt__NetworkCapabilities));
    response->Capabilities->Device->Network->IPFilter = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
    *(response->Capabilities->Device->Network->IPFilter) = xsd__boolean__false_;
    response->Capabilities->Device->Network->ZeroConfiguration = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
    *(response->Capabilities->Device->Network->ZeroConfiguration) = xsd__boolean__false_;
    response->Capabilities->Device->Network->IPVersion6 = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
    *(response->Capabilities->Device->Network->IPVersion6) = xsd__boolean__false_;
    response->Capabilities->Device->Network->DynDNS = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
    *(response->Capabilities->Device->Network->DynDNS) = xsd__boolean__false_;
    response->Capabilities->Device->Network->Extension = NULL;
    
    response->Capabilities->Device->System = (struct tt__SystemCapabilities *)soap_malloc(soap, sizeof(struct tt__SystemCapabilities));
    response->Capabilities->Device->System->DiscoveryResolve = xsd__boolean__false_;
    response->Capabilities->Device->System->DiscoveryBye = xsd__boolean__false_;
    response->Capabilities->Device->System->RemoteDiscovery = xsd__boolean__false_;
    response->Capabilities->Device->System->SystemBackup = xsd__boolean__false_;
    response->Capabilities->Device->System->SystemLogging = xsd__boolean__false_;
    response->Capabilities->Device->System->FirmwareUpgrade = xsd__boolean__false_;
    response->Capabilities->Device->System->__sizeSupportedVersions = 0;
    response->Capabilities->Device->System->SupportedVersions = (struct tt__OnvifVersion *)soap_malloc(soap, sizeof(struct tt__OnvifVersion));
    response->Capabilities->Device->System->SupportedVersions->Major = 0;
    response->Capabilities->Device->System->SupportedVersions->Minor = 0;
    response->Capabilities->Device->System->Extension = NULL;
    
    response->Capabilities->Device->IO = (struct tt__IOCapabilities *)soap_malloc(soap, sizeof(struct tt__IOCapabilities));
    response->Capabilities->Device->IO->InputConnectors = (int *)soap_malloc(soap, sizeof(int));
    *(response->Capabilities->Device->IO->InputConnectors) = 0;
    response->Capabilities->Device->IO->RelayOutputs = (int *)soap_malloc(soap, sizeof(int));
    *(response->Capabilities->Device->IO->RelayOutputs) = 0;
    response->Capabilities->Device->IO->Extension = NULL;

    response->Capabilities->Device->Security = (struct tt__SecurityCapabilities *)soap_malloc(soap, sizeof(struct tt__SecurityCapabilities));
    response->Capabilities->Device->Security->TLS1_x002e1 = xsd__boolean__false_;
    response->Capabilities->Device->Security->TLS1_x002e2 = xsd__boolean__false_;
    response->Capabilities->Device->Security->OnboardKeyGeneration = xsd__boolean__false_;
    response->Capabilities->Device->Security->AccessPolicyConfig = xsd__boolean__false_;
    response->Capabilities->Device->Security->X_x002e509Token = xsd__boolean__false_;
    response->Capabilities->Device->Security->SAMLToken = xsd__boolean__false_;
    response->Capabilities->Device->Security->KerberosToken = xsd__boolean__false_;
    response->Capabilities->Device->Security->RELToken = xsd__boolean__false_;
    response->Capabilities->Device->Security->Extension = NULL;
    response->Capabilities->Device->Extension = NULL;
    
    response->Capabilities->Events = (struct tt__EventCapabilities *)soap_malloc(soap, sizeof(struct tt__EventCapabilities));
    soap_default_tt__EventCapabilities(soap, response->Capabilities->Events);
    response->Capabilities->Events->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    uStrSafeCopy(response->Capabilities->Events->XAddr, ONVIF_INFO_LENGTH, probeInfo.eventAddr);

    response->Capabilities->Events->WSSubscriptionPolicySupport = xsd__boolean__false_;
    response->Capabilities->Events->WSPullPointSupport = xsd__boolean__false_;
    response->Capabilities->Events->WSPausableSubscriptionManagerInterfaceSupport = xsd__boolean__false_;

    response->Capabilities->Imaging = (struct tt__ImagingCapabilities *)soap_malloc(soap, sizeof(struct tt__ImagingCapabilities));
    soap_default_tt__ImagingCapabilities(soap, response->Capabilities->Imaging);
    response->Capabilities->Imaging->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    uStrSafeCopy(response->Capabilities->Imaging->XAddr, ONVIF_INFO_LENGTH, probeInfo.imagingAddr);

    response->Capabilities->Media = (struct tt__MediaCapabilities*)soap_malloc(soap, sizeof(struct tt__MediaCapabilities));
    soap_default_tt__MediaCapabilities(soap, response->Capabilities->Media);
    response->Capabilities->Media->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    uStrSafeCopy(response->Capabilities->Media->XAddr, ONVIF_INFO_LENGTH, probeInfo.mediaAddr);
    
    response->Capabilities->Media->StreamingCapabilities = (struct tt__RealTimeStreamingCapabilities *)soap_malloc(soap, sizeof(struct tt__RealTimeStreamingCapabilities));
    response->Capabilities->Media->StreamingCapabilities->RTPMulticast = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
    *(response->Capabilities->Media->StreamingCapabilities->RTPMulticast) = flag;
    response->Capabilities->Media->StreamingCapabilities->RTP_USCORETCP = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
    *(response->Capabilities->Media->StreamingCapabilities->RTP_USCORETCP) = flag;
    response->Capabilities->Media->StreamingCapabilities->RTP_USCORERTSP_USCORETCP = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
    *(response->Capabilities->Media->StreamingCapabilities->RTP_USCORERTSP_USCORETCP) = flag;
    response->Capabilities->Media->Extension = NULL;

    response->Capabilities->PTZ = (struct tt__PTZCapabilities *)soap_malloc(soap, sizeof(struct tt__PTZCapabilities));
    soap_default_tt__PTZCapabilities(soap, response->Capabilities->PTZ);
    response->Capabilities->PTZ->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    uStrSafeCopy(response->Capabilities->PTZ->XAddr, ONVIF_INFO_LENGTH, probeInfo.ptzAddr);
    
    response->Capabilities->Extension = NULL;

    onvifLog("onvifServerGetCapabilitiesProcess OK.\n");
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetNetworkInterfacesProcess(struct soap *soap, struct _tds__GetNetworkInterfaces *request, struct _tds__GetNetworkInterfacesResponse *response)
{
    struct soap *newSoap = NULL;
    onvifInterfaceInfo_t interfaceInfo;
    onvifProbeInfo_t probeInfo;
    int32_t mtu = 1500;

    onvifLog("onvifServerGetNetworkInterfacesProcess.\n");

    if (NULL==response || NULL==soap)
    {
        return SOAP_OK;
    }


    memset(&interfaceInfo, 0, sizeof(interfaceInfo));
    if (ERROR == onvifServerGetInterfacesInfo(&interfaceInfo))
    {
        return SOAP_OK;
    }
    
    response->NetworkInterfaces = (struct tt__NetworkInterface *)soap_malloc(soap, sizeof(struct tt__NetworkInterface));
    if (response->NetworkInterfaces)
    {
        soap_default_tt__NetworkInterface(soap, response->NetworkInterfaces);
        response->__sizeNetworkInterfaces = 1;
        response->NetworkInterfaces->token = (char *)soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);
        if (response->NetworkInterfaces->token)
        {
            uStrSafeCopy(response->NetworkInterfaces->token, ONVIF_TOKEN_LEN, interfaceInfo.token);
        }
        response->NetworkInterfaces->Enabled = xsd__boolean__true_;

        response->NetworkInterfaces->Info = (struct tt__NetworkInterfaceInfo *)soap_malloc(soap, sizeof(struct tt__NetworkInterfaceInfo));
        if (response->NetworkInterfaces->Info)
        {
            response->NetworkInterfaces->Info->HwAddress = (char *) soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);
            uStrSafeCopy(response->NetworkInterfaces->Info->HwAddress, ONVIF_TOKEN_LEN, interfaceInfo.mac);
            response->NetworkInterfaces->Info->Name = (char *) soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);
            uStrSafeCopy(response->NetworkInterfaces->Info->Name, ONVIF_TOKEN_LEN, interfaceInfo.name);
            
            response->NetworkInterfaces->Info->MTU = (int *)soap_malloc(soap, sizeof(int));
            if (response->NetworkInterfaces->Info->MTU)
            {
                *(response->NetworkInterfaces->Info->MTU) = interfaceInfo.mtu;
            }
        }

        response->NetworkInterfaces->Link = (struct tt__NetworkInterfaceLink *)soap_malloc(soap, sizeof(struct tt__NetworkInterfaceLink));
        if (response->NetworkInterfaces->Link)
        {
            response->NetworkInterfaces->Link->AdminSettings = (struct tt__NetworkInterfaceConnectionSetting *)soap_malloc(soap, sizeof(struct tt__NetworkInterfaceConnectionSetting));
            if (response->NetworkInterfaces->Link->AdminSettings)
            {
                response->NetworkInterfaces->Link->AdminSettings->AutoNegotiation = xsd__boolean__false_;
                response->NetworkInterfaces->Link->AdminSettings->Duplex = tt__Duplex__Full;
                response->NetworkInterfaces->Link->AdminSettings->Speed = 100;
            }
            response->NetworkInterfaces->Link->OperSettings = (struct tt__NetworkInterfaceConnectionSetting *)soap_malloc(soap, sizeof(struct tt__NetworkInterfaceConnectionSetting));
            if (response->NetworkInterfaces->Link->OperSettings)
            {
                response->NetworkInterfaces->Link->OperSettings->AutoNegotiation = xsd__boolean__false_;
                response->NetworkInterfaces->Link->OperSettings->Duplex = tt__Duplex__Full;
                response->NetworkInterfaces->Link->OperSettings->Speed = 100;
            }
            
            response->NetworkInterfaces->Link->InterfaceType = 6;
        }
        
        response->NetworkInterfaces->IPv4 = (struct tt__IPv4NetworkInterface *)soap_malloc(soap, sizeof(struct tt__IPv4NetworkInterface));
        if (response->NetworkInterfaces->IPv4)
        {
            response->NetworkInterfaces->IPv4->Enabled = xsd__boolean__true_;
            response->NetworkInterfaces->IPv4->Config = (struct tt__IPv4Configuration *)soap_malloc(soap, sizeof(struct tt__IPv4Configuration));
            if (response->NetworkInterfaces->IPv4->Config)
            {
                if (ONVIF_NET_DHCP == interfaceInfo.ipv4.mode)
                {
                    response->NetworkInterfaces->IPv4->Config->__sizeManual = 0;
                    response->NetworkInterfaces->IPv4->Config->FromDHCP = (struct tt__PrefixedIPv4Address *)soap_malloc(soap, sizeof(struct tt__PrefixedIPv4Address));
                    if (response->NetworkInterfaces->IPv4->Config->FromDHCP)
                    {
                        response->NetworkInterfaces->IPv4->Config->FromDHCP->Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                        uStrSafeCopy(response->NetworkInterfaces->IPv4->Config->FromDHCP->Address, ONVIF_INFO_LENGTH, interfaceInfo.ipv4.address);
                        response->NetworkInterfaces->IPv4->Config->FromDHCP->PrefixLength = interfaceInfo.ipv4.PrefixLength;
                    }
                    response->NetworkInterfaces->IPv4->Config->Manual = NULL;
                    response->NetworkInterfaces->IPv4->Config->DHCP = xsd__boolean__true_;
                }
                else
                {
                    response->NetworkInterfaces->IPv4->Config->__sizeManual = 1;
                    response->NetworkInterfaces->IPv4->Config->Manual = (struct tt__PrefixedIPv4Address *)soap_malloc(soap, sizeof(struct tt__PrefixedIPv4Address));
                    if (response->NetworkInterfaces->IPv4->Config->Manual)
                    {
                        response->NetworkInterfaces->IPv4->Config->Manual->Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                        uStrSafeCopy(response->NetworkInterfaces->IPv4->Config->Manual->Address, ONVIF_INFO_LENGTH, interfaceInfo.ipv4.address);
                        response->NetworkInterfaces->IPv4->Config->Manual->PrefixLength = interfaceInfo.ipv4.PrefixLength;
                    }
                    
                    response->NetworkInterfaces->IPv4->Config->FromDHCP = NULL;

                    response->NetworkInterfaces->IPv4->Config->DHCP = xsd__boolean__false_;
                }
                
                response->NetworkInterfaces->IPv4->Config->LinkLocal = (struct tt__PrefixedIPv4Address *)soap_malloc(soap, sizeof(struct tt__PrefixedIPv4Address));
                if (response->NetworkInterfaces->IPv4->Config->LinkLocal)
                {
                    response->NetworkInterfaces->IPv4->Config->LinkLocal->Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    response->NetworkInterfaces->IPv4->Config->LinkLocal->PrefixLength = 0;
                }
                
            }
        }
        
        response->NetworkInterfaces->IPv6 = (struct tt__IPv6NetworkInterface *)soap_malloc(soap, sizeof(struct tt__IPv6NetworkInterface));
        if (response->NetworkInterfaces->IPv6)
        {
            response->NetworkInterfaces->IPv6->Enabled = xsd__boolean__false_;

            response->NetworkInterfaces->IPv6->Config = (struct tt__IPv6Configuration *)soap_malloc(soap, sizeof(struct tt__IPv6Configuration));
            if (response->NetworkInterfaces->IPv6->Config)
            {
                response->NetworkInterfaces->IPv6->Config->AcceptRouterAdvert = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->NetworkInterfaces->IPv6->Config->AcceptRouterAdvert)
                {
                    *response->NetworkInterfaces->IPv6->Config->AcceptRouterAdvert = xsd__boolean__false_;
                }
                response->NetworkInterfaces->IPv6->Config->DHCP = xsd__boolean__false_;
                response->NetworkInterfaces->IPv6->Config->__sizeManual = 1;
                response->NetworkInterfaces->IPv6->Config->Manual = (struct tt__PrefixedIPv6Address *)soap_malloc(soap, sizeof(struct tt__PrefixedIPv6Address));
                if (response->NetworkInterfaces->IPv6->Config->Manual)
                {
                    response->NetworkInterfaces->IPv6->Config->Manual->Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    response->NetworkInterfaces->IPv6->Config->Manual->PrefixLength = 0;
                }
                response->NetworkInterfaces->IPv6->Config->__sizeLinkLocal = 1;
                response->NetworkInterfaces->IPv6->Config->LinkLocal = (struct tt__PrefixedIPv6Address *)soap_malloc(soap, sizeof(struct tt__PrefixedIPv6Address));
                if (response->NetworkInterfaces->IPv6->Config->LinkLocal)
                {
                    response->NetworkInterfaces->IPv6->Config->LinkLocal->Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    response->NetworkInterfaces->IPv6->Config->LinkLocal->PrefixLength = 0;
                }
                response->NetworkInterfaces->IPv6->Config->__sizeFromDHCP = 0;
                response->NetworkInterfaces->IPv6->Config->__sizeFromRA = 2;
                response->NetworkInterfaces->IPv6->Config->FromRA = (struct tt__PrefixedIPv6Address *)soap_malloc(soap, sizeof(struct tt__PrefixedIPv6Address));
                if (response->NetworkInterfaces->IPv6->Config->FromRA)
                {
                    response->NetworkInterfaces->IPv6->Config->FromRA->Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    response->NetworkInterfaces->IPv6->Config->FromRA->PrefixLength = 0;
                }
                
            }
            
        }
    }
    
    return SOAP_OK;

}

STATIC status_t onvifServerPrefix2Netmask(int32_t prefixlen, char *netmask, int32_t len)
{
    if (NULL == netmask)
    {
        return ERROR;
    }
    
    switch(prefixlen)
    {
        case 32:
        {
            uStrSafeCopy(netmask, len, "255.255.255.255");
            break;
        }
        case 24:
        {
            uStrSafeCopy(netmask, len, "255.255.255.0");
            break;
        }
        case 16:
        {
            uStrSafeCopy(netmask, len, "255.255.0.0");
            break;
        }
        default:
        {
            uStrSafeCopy(netmask, len, "255.0.0.0");
            break;
        }
        
    }

    return OK;
    
}

STATIC soap_status onvifServerSetNetworkInterfacesProcess(struct soap *soap, struct _tds__SetNetworkInterfaces *request, struct _tds__SetNetworkInterfacesResponse *response)
{
    char value[VSOT_ITEM_NAME_MAX_LEN];

    if (NULL==request || NULL==soap)
    {
        return SOAP_OK;
    }

    onvifLog("onvifSetNetworkInterfaces.\n");

    if (xsd__boolean__true_ == *(request->NetworkInterface->IPv4->Enabled))
    {
        configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_TYPE, "0");
        if (xsd__boolean__true_ == *(request->NetworkInterface->IPv4->DHCP))
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_DHCP_ENABLED, "1");
            configItemValueSet(NET_MODULE_HEAD, "", NET_PPPOE_ENABLE, "0");
        }
        else
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_DHCP_ENABLED, "0");
            configItemValueSet(NET_MODULE_HEAD, "", NET_PPPOE_ENABLE, "0");
            configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_IP, request->NetworkInterface->IPv4->Manual->Address);
            memset(value, 0, sizeof(value));
            onvifServerPrefix2Netmask(request->NetworkInterface->IPv4->Manual->PrefixLength, value, sizeof(value));
            configItemValueSet(NET_MODULE_HEAD, "", NET_SUBNET_MASK, value);
        }
    }

    if (xsd__boolean__true_ == *(request->NetworkInterface->IPv6->Enabled))
    {
        if (xsd__boolean__true_ == *(request->NetworkInterface->IPv4->Enabled))
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_TYPE, "2");
        }
        else
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_TYPE, "1");
        }
        
        if (xsd__boolean__true_ == *(request->NetworkInterface->IPv6->DHCP))
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_IPV6_DHCP_ENABLED, "1");
        }
        else
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_IPV6_DHCP_ENABLED, "0");
            configItemValueSet(NET_MODULE_HEAD, "", NET_IPV6_WAN_IP, (char *)request->NetworkInterface->IPv6->Manual->Address);
            memset(value, 0, sizeof(value));
            snprintf(value, sizeof(value), "%d", request->NetworkInterface->IPv6->Manual->PrefixLength);
            configItemValueSet(NET_MODULE_HEAD, "", NET_IPV6_PREFIX, value);
        }
    }
    
    configApplySave();
    
    return SOAP_OK;

}

STATIC soap_status onvifServerCreateProfileProcess(struct soap *soap, struct _trt__CreateProfile *request, struct _trt__CreateProfileResponse *response)
{
    return SOAP_OK;
}

STATIC status_t onvifServerGetProfileByCameraConfInfo(int32_t index, onvifProfilesInfo_t *profileInfo)
{
    return OK;
}

STATIC soap_status onvifServerGetProfilesProcess(struct soap *soap, struct _trt__GetProfiles *request, struct _trt__GetProfilesResponse *response)
{
    struct tt__Profile *profilesPtr = NULL;
    onvifProfilesInfo_t profiles;
    int32_t size = 0;
    int32_t i = 0;

    onvifLog("onvifServerGetProfilesProcess.\n");

    if (NULL==response || NULL==soap)
    {
        return SOAP_OK;
    }
    
    size = configGroupTotalNumberGet(CONFIG_VSOT_CAMM_MODULE, CONFIG_VSOT_CAMERA_LIST);
    if (size <= 0)
    {
        return SOAP_OK;
    }
    
    response->__sizeProfiles = size;
    response->Profiles = (struct tt__Profile *)soap_malloc(soap, (sizeof(struct tt__Profile)*size));
    profilesPtr = response->Profiles;
    for (i=0; i<size; i++)
    {
        if (NULL == profilesPtr)
        {
            break;
        }
        
        memset(&profiles, 0, sizeof(profiles));
        if (OK != onvifServerGetProfileByCameraConfInfo(i, &profiles))
        {
            continue;
        }
        
        profilesPtr->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        uStrSafeCopy(profilesPtr->Name, ONVIF_INFO_LENGTH, profiles.name);

        profilesPtr->VideoSourceConfiguration = (struct tt__VideoSourceConfiguration *)soap_malloc(soap, sizeof(struct tt__VideoSourceConfiguration));
        if (profilesPtr->VideoSourceConfiguration)
        {
            profilesPtr->VideoSourceConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->VideoSourceConfiguration->Name, ONVIF_INFO_LENGTH, profiles.videoSource.name);

            profilesPtr->VideoSourceConfiguration->UseCount = profiles.videoSource.useCount;

            profilesPtr->VideoSourceConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->VideoSourceConfiguration->token, ONVIF_INFO_LENGTH, profiles.videoSource.token);

            profilesPtr->VideoSourceConfiguration->SourceToken = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->VideoSourceConfiguration->SourceToken, ONVIF_INFO_LENGTH, profiles.videoSource.sourceToken);

            profilesPtr->VideoSourceConfiguration->Bounds = (struct tt__IntRectangle *)soap_malloc(soap, sizeof(struct tt__IntRectangle));;
            if (profilesPtr->VideoSourceConfiguration->Bounds)
            {
                profilesPtr->VideoSourceConfiguration->Bounds->x = profiles.videoSource.boundX;
                profilesPtr->VideoSourceConfiguration->Bounds->y = profiles.videoSource.boundY;
                profilesPtr->VideoSourceConfiguration->Bounds->width = profiles.videoSource.boundW;
                profilesPtr->VideoSourceConfiguration->Bounds->height = profiles.videoSource.boundH;
            }
            profilesPtr->VideoSourceConfiguration->Extension = NULL;
            profilesPtr->VideoSourceConfiguration->ViewMode = NULL;
        }
        
        profilesPtr->AudioSourceConfiguration = NULL;

        profilesPtr->VideoEncoderConfiguration = (struct tt__VideoEncoderConfiguration *)soap_malloc(soap, sizeof(struct tt__VideoEncoderConfiguration));
        if (profilesPtr->VideoEncoderConfiguration)
        {
            profilesPtr->VideoEncoderConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->VideoEncoderConfiguration->Name, ONVIF_INFO_LENGTH, profiles.videoEncoder.name);

            profilesPtr->VideoEncoderConfiguration->UseCount = profiles.videoEncoder.useCount;

            profilesPtr->VideoEncoderConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->VideoEncoderConfiguration->token, ONVIF_INFO_LENGTH, profiles.videoEncoder.token);

            profilesPtr->VideoEncoderConfiguration->Encoding = profiles.videoEncoder.encoding;

            profilesPtr->VideoEncoderConfiguration->Resolution = (struct tt__VideoResolution *)soap_malloc(soap, sizeof(struct tt__VideoResolution));
            if (profilesPtr->VideoEncoderConfiguration->Resolution)
            {
                profilesPtr->VideoEncoderConfiguration->Resolution->Width = profiles.videoEncoder.resolutionWidth;
                profilesPtr->VideoEncoderConfiguration->Resolution->Height = profiles.videoEncoder.resolutionHeight;
            }
            
            profilesPtr->VideoEncoderConfiguration->Quality = profiles.videoEncoder.quality;
            profilesPtr->VideoEncoderConfiguration->RateControl = (struct tt__VideoRateControl *)soap_malloc(soap, sizeof(struct tt__VideoRateControl));
            if (profilesPtr->VideoEncoderConfiguration->RateControl)
            {
                profilesPtr->VideoEncoderConfiguration->RateControl->FrameRateLimit = profiles.videoEncoder.frameRateLimit;
                profilesPtr->VideoEncoderConfiguration->RateControl->EncodingInterval = profiles.videoEncoder.encodingInterval;
                profilesPtr->VideoEncoderConfiguration->RateControl->BitrateLimit = profiles.videoEncoder.bitrateLimit;
            }

            if (ONVIF_CODEC_H264 == profiles.videoEncoder.encoding)
            {
                profilesPtr->VideoEncoderConfiguration->MPEG4 = NULL;
                
                profilesPtr->VideoEncoderConfiguration->H264 = (struct tt__H264Configuration *)soap_malloc(soap, sizeof(struct tt__H264Configuration));
                if (profilesPtr->VideoEncoderConfiguration->H264)
                {
                    profilesPtr->VideoEncoderConfiguration->H264->GovLength = profiles.videoEncoder.govLength;
                    profilesPtr->VideoEncoderConfiguration->H264->H264Profile = profiles.videoEncoder.profile;
                }
            }
            else if (ONVIF_CODEC_MPEG4 == profiles.videoEncoder.encoding)
            {
                profilesPtr->VideoEncoderConfiguration->MPEG4 = (struct tt__Mpeg4Configuration *)soap_malloc(soap, sizeof(struct tt__Mpeg4Configuration));
                if (profilesPtr->VideoEncoderConfiguration->MPEG4)
                {
                    profilesPtr->VideoEncoderConfiguration->MPEG4->GovLength = profiles.videoEncoder.govLength;
                    profilesPtr->VideoEncoderConfiguration->MPEG4->Mpeg4Profile = profiles.videoEncoder.profile;
                }

                profilesPtr->VideoEncoderConfiguration->H264 = NULL;
            }
            else
            {
                profilesPtr->VideoEncoderConfiguration->MPEG4 = NULL;
                profilesPtr->VideoEncoderConfiguration->H264 = NULL;
            }
            
            profilesPtr->VideoEncoderConfiguration->Multicast = NULL;
            profilesPtr->VideoEncoderConfiguration->SessionTimeout = 0;
            
        }
        
        profilesPtr->AudioEncoderConfiguration = NULL;
        profilesPtr->VideoAnalyticsConfiguration = NULL;
        profilesPtr->PTZConfiguration = NULL;
        profilesPtr->MetadataConfiguration = NULL;
        profilesPtr->Extension = NULL;
        
        profilesPtr->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        uStrSafeCopy(profilesPtr->token, ONVIF_INFO_LENGTH, profiles.token);
        
        profilesPtr->fixed = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
        *(profilesPtr->fixed) = xsd__boolean__false_;

        profilesPtr++;
        
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerAddVideoEncoderConfigurationProcess(struct soap *soap, struct _trt__AddVideoEncoderConfiguration *request, struct _trt__AddVideoEncoderConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerAddVideoSourceConfigurationProcess(struct soap *soap, struct _trt__AddVideoSourceConfiguration *request, struct _trt__AddVideoSourceConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerRemoveVideoEncoderConfigurationProcess(struct soap *soap, struct _trt__RemoveVideoEncoderConfiguration *request, struct _trt__RemoveVideoEncoderConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerRemoveVideoSourceConfigurationProcess(struct soap *soap, struct _trt__RemoveVideoSourceConfiguration *request, struct _trt__RemoveVideoSourceConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerDeleteProfileProcess(struct soap *soap, struct _trt__DeleteProfile *request, struct _trt__DeleteProfileResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetVideoSourceConfigurationsProcess(struct soap *soap, struct _trt__GetVideoSourceConfigurations *request, struct _trt__GetVideoSourceConfigurationsResponse *response)
{
    return SOAP_OK;
}

STATIC status_t onvifServerGetProfileByVideoConfInfo(int32_t dev, int32_t index, onvifVideoEncoderInfo_t *profileInfo)
{
    return OK;
}

STATIC soap_status onvifServerGetVideoEncoderConfigurationsProcess(struct soap *soap, struct _trt__GetVideoEncoderConfigurations *request, struct _trt__GetVideoEncoderConfigurationsResponse *response)
{
    struct tt__VideoEncoderConfiguration *configurations = NULL;
    onvifVideoEncoderInfo_t profiles;
    int32_t size = 0;
    int32_t i = 0;

    onvifLog("onvifServerGetVideoEncoderConfigurationsProcess.\n");

    if (NULL == soap ||  NULL == response)
    {
        return SOAP_OK;
    }

    size = configGroupTotalNumberGet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST);
    if (size <= 0)
    {
        return SOAP_OK;
    }
    
    response->__sizeConfigurations = size;
    response->Configurations = (struct tt__VideoEncoderConfiguration *)soap_malloc(soap, (size * sizeof(struct tt__VideoEncoderConfiguration)));
    configurations = response->Configurations;
    for(i=0; i<size; i++)
    {
        if (NULL == configurations)
        {
            break;
        }
        
        memset(&profiles, 0, sizeof(profiles));
        if (OK != onvifServerGetProfileByVideoConfInfo(0, i, &profiles))
        {
            continue;
        }

        configurations->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        uStrSafeCopy(configurations->Name, ONVIF_INFO_LENGTH, profiles.name);

        configurations->UseCount = profiles.useCount;

        configurations->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        uStrSafeCopy(configurations->token, ONVIF_INFO_LENGTH, profiles.token);

        configurations->Encoding = profiles.encoding;

        configurations->Resolution = (struct tt__VideoResolution *)soap_malloc(soap, sizeof(struct tt__VideoResolution));
        if (configurations->Resolution)
        {
            configurations->Resolution->Height = profiles.resolutionHeight;
            configurations->Resolution->Width = profiles.resolutionWidth;
        }
        
        configurations->Quality = (float)profiles.quality;

        configurations->RateControl = (struct tt__VideoRateControl *)soap_malloc(soap, sizeof(struct tt__VideoRateControl));
        if (configurations->RateControl)
        {
            configurations->RateControl->FrameRateLimit = profiles.frameRateLimit;
            configurations->RateControl->BitrateLimit = profiles.bitrateLimit;
            configurations->RateControl->EncodingInterval = profiles.encodingInterval;
        }

        if (ONVIF_CODEC_H264 == profiles.encoding)
        {
            configurations->MPEG4 = NULL;
            
            configurations->H264 = (struct tt__H264Configuration *)soap_malloc(soap, sizeof(struct tt__H264Configuration));
            if (configurations->H264)
            {
                configurations->H264->GovLength = profiles.govLength;
                configurations->H264->H264Profile = profiles.profile;
            }
        }
        else
        {
            configurations->MPEG4 = (struct tt__Mpeg4Configuration *)soap_malloc(soap, sizeof(struct tt__Mpeg4Configuration));
            if (configurations->MPEG4)
            {
                configurations->MPEG4->GovLength = profiles.govLength;
                configurations->MPEG4->Mpeg4Profile = profiles.profile;
            }
            
            configurations->H264 = NULL;
        }

        configurations->Multicast = NULL;

        configurations++;
        
    }
 
    return SOAP_OK;
}

STATIC soap_status onvifServerSetVideoSourceConfigurationProcess(struct soap *soap, struct _trt__SetVideoSourceConfiguration *request, struct _trt__SetVideoSourceConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerSetVideoEncoderConfigurationProcess(struct soap *soap, struct _trt__SetVideoEncoderConfiguration *request, struct _trt__SetVideoEncoderConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetVideoSourceConfigurationOptionsProcess(struct soap *soap, struct _trt__GetVideoSourceConfigurationOptions *request, struct _trt__GetVideoSourceConfigurationOptionsResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetVideoEncoderConfigurationOptionsProcess(struct soap *soap, struct _trt__GetVideoEncoderConfigurationOptions *request, struct _trt__GetVideoEncoderConfigurationOptionsResponse *response)
{
    onvifProfilesInfo_t *profiles = NULL;
    ulist_t *profilesInfoList = NULL;
    struct tt__VideoResolution *resolutionPtr = NULL;
    int32_t size = 0;
    int32_t i = 0;

    onvifLog("onvifServerGetVideoEncoderConfigurationOptionsProcess.\n");

    if (NULL == soap ||  NULL == response)
    {
        return SOAP_OK;
    }
    
    size = uListSize(profilesInfoList);

    if (request && request->ProfileToken && strlen(request->ProfileToken))
    {
        for (i=0; i<size; i++)
        {
            profiles = (onvifProfilesInfo_t *)uListGet(profilesInfoList, i);
            if (NULL == profiles)
            {
                continue;
            }

            if (0==strcmp(profiles->token, request->ProfileToken))
            {
                break;
            }

            profiles = NULL;
        }
        
    }

    if (NULL == profiles)
    {
        profiles = (onvifProfilesInfo_t *)uListGet(profilesInfoList, 0);
        if (NULL == profiles)
        {
            return SOAP_OK;
        }
    }

    response->Options = (struct tt__VideoEncoderConfigurationOptions *)soap_malloc(soap, sizeof(struct tt__VideoEncoderConfigurationOptions));
    if (response->Options)
    {
        response->Options->QualityRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
        if (response->Options->QualityRange)
        {
            response->Options->QualityRange->Min = profiles->videoOptions.qualityRangeMin;
            response->Options->QualityRange->Max = profiles->videoOptions.qualityRangeMax;
        }

        response->Options->JPEG = NULL;

        response->Options->MPEG4 = NULL;

        response->Options->H264 = (struct tt__H264Options *)soap_malloc(soap, sizeof(struct tt__H264Options));
        if (response->Options->H264)
        {
            enum tt__H264Profile *profilePtr = NULL;
            
            size = profiles->videoOptions.h264.sizeResolution;
            response->Options->H264->__sizeResolutionsAvailable = size;
            
            response->Options->H264->ResolutionsAvailable = (struct tt__VideoResolution *)soap_malloc(soap, (size*sizeof(struct tt__VideoResolution)));
            resolutionPtr = response->Options->H264->ResolutionsAvailable;
            for (i=0; i<size; i++)
            {
                if (resolutionPtr)
                {
                    //ipcVideoResolution2Integer(profiles->videoOptions.h264.resolutions[i], &(resolutionPtr->Width), &(resolutionPtr->Height));
                }
                
                resolutionPtr++;
            }

            response->Options->H264->GovLengthRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
            if (response->Options->H264->GovLengthRange)
            {
                response->Options->H264->GovLengthRange->Min = profiles->videoOptions.h264.govLengthRangeMin;
                response->Options->H264->GovLengthRange->Max = profiles->videoOptions.h264.govLengthRangeMax;
            }

            response->Options->H264->FrameRateRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
            if (response->Options->H264->FrameRateRange)
            {
                response->Options->H264->FrameRateRange->Min = profiles->videoOptions.h264.frameRateRangeMin;
                response->Options->H264->FrameRateRange->Max = profiles->videoOptions.h264.frameRateRangeMax;
            }

            response->Options->H264->EncodingIntervalRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
            if (response->Options->H264->EncodingIntervalRange)
            {
                response->Options->H264->EncodingIntervalRange->Min = profiles->videoOptions.h264.encodingIntervalMin;
                response->Options->H264->EncodingIntervalRange->Max = profiles->videoOptions.h264.encodingIntervalMax;
            }

            size = profiles->videoOptions.h264.sizeProfile;
            response->Options->H264->__sizeH264ProfilesSupported = size;
            response->Options->H264->H264ProfilesSupported = (enum tt__H264Profile *)soap_malloc(soap, (size*sizeof(enum tt__H264Profile)));
            profilePtr = response->Options->H264->H264ProfilesSupported;

            for (i=0; i<size; i++)
            {
                if (profilePtr)
                {
                    *(profilePtr) = (enum tt__H264Profile)(profiles->videoOptions.h264.profiles[i]);
                    profilePtr++;
                }
            }
            
        }
        
        response->Options->Extension = NULL;
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetStreamUriProcess(struct soap *soap, struct _trt__GetStreamUri *request, struct _trt__GetStreamUriResponse *response)
{
    char uri[ONVIF_INFO_LENGTH];
    
    if (NULL == soap || NULL == response || NULL == request)
    {
        return SOAP_OK;
    }

    response->MediaUri = (struct tt__MediaUri *)soap_malloc(soap, sizeof(struct tt__MediaUri));
    if (response->MediaUri)
    {
        response->MediaUri->Uri = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->MediaUri->Uri)
        {
            memset(uri, 0, sizeof(uri));
            //if (OK == ipcGetStreamUriByToken(request->ProfileToken, uri, ONVIF_INFO_LENGTH))
            {
                uStrSafeCopy(response->MediaUri->Uri, ONVIF_INFO_LENGTH, uri);
            }
        }
        
        response->MediaUri->InvalidAfterConnect = xsd__boolean__false_;
        response->MediaUri->InvalidAfterReboot = xsd__boolean__false_;
        response->MediaUri->Timeout = -1;
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetOSDsProcess(struct soap *soap, struct _trt__GetOSDs *request, struct _trt__GetOSDsResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetOSDOptionsProcess(struct soap *soap, struct _trt__GetOSDOptions *request, struct _trt__GetOSDOptionsResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerSetOSDProcess(struct soap *soap, struct _trt__SetOSD *request, struct _trt__SetOSDResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerCreateOSDProcess(struct soap *soap, struct _trt__CreateOSD *request, struct _trt__CreateOSDResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerDeleteOSDProcess(struct soap *soap, struct _trt__DeleteOSD *request, struct _trt__DeleteOSDResponse *response)
{
    return SOAP_OK;
}

STATIC status_t onvifServerCbRegister()
{
    onvifSvrWsddProbeFuncRegister((onvifSvrWsddProbeFuncPtr)onvifSvrWsddProbeFunc);
    onvifSvrTdsSetSystemDateAndTimeFuncRegister((onvifSvrTdsSetSystemDateAndTimeFuncPtr) onvifServerSetSystemDateAndTimeProcess);
    onvifSvrTdsGetSystemDateAndTimeFuncRegister((onvifSvrTdsGetSystemDateAndTimeFuncPtr)onvifServerGetSystemDateAndTimeProcess);
    onvifSvrTdsSystemRebootFuncRegister((onvifSvrTdsSystemRebootFuncPtr)onvifServerSystemRebootProcess);
    onvifSvrTdsGetCapabilitiesFuncRegister((onvifSvrTdsGetCapabilitiesFuncPtr)onvifServerGetCapabilitiesProcess);
    onvifSvrTdsGetNetworkInterfacesFuncRegister((onvifSvrTdsGetNetworkInterfacesFuncPtr)onvifServerGetNetworkInterfacesProcess);
    onvifSvrTdsSetNetworkInterfacesFuncRegister((onvifSvrTdsSetNetworkInterfacesFuncPtr)onvifServerSetNetworkInterfacesProcess);
    onvifSvrTrtCreateProfileFuncRegister((onvifSvrTrtCreateProfileFuncPtr)onvifServerCreateProfileProcess);
    onvifSvrTrtGetProfilesFuncRegister((onvifSvrTrtGetProfilesFuncPtr)onvifServerGetProfilesProcess);
    onvifSvrTrtAddVideoEncoderConfigurationFuncRegister((onvifSvrTrtAddVideoEncoderConfigurationFuncPtr)onvifServerAddVideoEncoderConfigurationProcess);
    onvifSvrTrtAddVideoSourceConfigurationFuncRegister((onvifSvrTrtAddVideoSourceConfigurationFuncPtr)onvifServerAddVideoSourceConfigurationProcess);
    onvifSvrTrtRemoveVideoEncoderConfigurationFuncRegister((onvifSvrTrtRemoveVideoEncoderConfigurationFuncPtr)onvifServerRemoveVideoEncoderConfigurationProcess);
    onvifSvrTrtRemoveVideoSourceConfigurationFuncRegister((onvifSvrTrtRemoveVideoSourceConfigurationFuncPtr)onvifServerRemoveVideoSourceConfigurationProcess);
    onvifSvrTrtDeleteProfileFuncRegister((onvifSvrTrtDeleteProfileFuncPtr)onvifServerDeleteProfileProcess);
    onvifSvrTrtGetVideoSourceConfigurationsFuncRegister((onvifSvrTrtGetVideoSourceConfigurationsFuncPtr)onvifServerGetVideoSourceConfigurationsProcess);
    onvifSvrTrtGetVideoEncoderConfigurationsFuncRegister((onvifSvrTrtGetVideoEncoderConfigurationsFuncPtr)onvifServerGetVideoEncoderConfigurationsProcess);
    onvifSvrTrtSetVideoSourceConfigurationFuncRegister((onvifSvrTrtSetVideoSourceConfigurationFuncPtr)onvifServerSetVideoSourceConfigurationProcess);
    onvifSvrTrtSetVideoEncoderConfigurationFuncRegister((onvifSvrTrtSetVideoEncoderConfigurationFuncPtr)onvifServerSetVideoEncoderConfigurationProcess);
    onvifSvrTrtGetVideoSourceConfigurationOptionsFuncRegister((onvifSvrTrtGetVideoSourceConfigurationOptionsFuncPtr)onvifServerGetVideoSourceConfigurationOptionsProcess);
    onvifSvrTrtGetVideoEncoderConfigurationOptionsFuncRegister((onvifSvrTrtGetVideoEncoderConfigurationOptionsFuncPtr)onvifServerGetVideoEncoderConfigurationOptionsProcess);
    onvifSvrTrtGetStreamUriFuncRegister((onvifSvrTrtGetStreamUriFuncPtr)onvifServerGetStreamUriProcess);
    onvifSvrTrtGetOSDsFuncRegister((onvifSvrTrtGetOSDsFuncPtr)onvifServerGetOSDsProcess);
    onvifSvrTrtGetOSDOptionsFuncRegister((onvifSvrTrtGetOSDOptionsFuncPtr)onvifServerGetOSDOptionsProcess);
    onvifSvrTrtSetOSDFuncRegister((onvifSvrTrtSetOSDFuncPtr)onvifServerSetOSDProcess);
    onvifSvrTrtCreateOSDFuncRegister((onvifSvrTrtCreateOSDFuncPtr)onvifServerCreateOSDProcess);
    onvifSvrTrtDeleteOSDFuncRegister((onvifSvrTrtDeleteOSDFuncPtr)onvifServerDeleteOSDProcess);

    return OK;

}

STATIC status_t onvifServerCbUnRegister()
{
    return OK;
}

status_t onvifServerModuleInit()
{
    onvifServerCbRegister();
    onvifServerTaskStart(ONVIF_SERVER_CONN_MAX, ONVIF_SERVER_PORT);
    
    onvifLog("onvifServerModuleInit... OK.\n");

    return OK;
}

status_t onvifServerModuleUnInit()
{
    onvifServerTaskStop();
    onvifServerCbUnRegister();
    
    onvifLog("onvifServerEndProcess.\n");
    
    return OK;
}

