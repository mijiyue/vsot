/**
 * @file onvifServer.c
 * @brief onvif server 相关接口实现
 * @author Candy 2019-08-28
 */

#include "cameraApi.h"
#include "onvifServer.h"
#include "onvifConfig.h"
#include "onvifMain.h"

#include "mmDefs.h"
#include "coreBaseTypes.h"
#include "vcoreReboot.h"
#include "vSotBaseDefs.h"
#include "configItemDefine.h"
#include "configApi.h"
#include "vSotConfigItem.h"
#include "propApi.h"

#include "sysInfoApi.h"
#include "logApi.h"
#include "uMap.h"
#include "uString.h"
#include "ulist.h"
#include "nmApi.h"
#include "uEvent.h"
#include "tmApi.h"

#include "onvifApi.h"
#include "stdsoap2.h"
#include "soapStub.h"
#include "soapH.h"
#include "rtspMainApi.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define ONVIF_STREAM_TOKEN "VideoEncoderToken_"
#define ONVIF_PROFILE_TOKEN "Profile_"
#define ONVIF_VIDEO_SOURCE_TOKEN "VideoSource_"
#define ONVIF_AUDIO_SOURCE_TOKEN "AudioSourceToken_"
#define ONVIF_AUDIO_ENCODER_TOKEN "AudioEncoderToken_"

#define ONVIF_AUDIO_STREAM_NUM   1

typedef struct
{
    char *clientAddr;
}onvifClientInfo_t;

STATIC onvifClientInfo_t gOnvifClientInfo;
STATIC int32_t gOnvifServerState = 0;
STATIC char *onvifServerlogName = "onvif.server";
STATIC onvifScopesInfo_t gOnvifScopesInfo;

char *onvifServerGetClientAddr()
{
    return gOnvifClientInfo.clientAddr;
}

int32_t onvifServerVMDEventProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{
    int32_t on = 0;

    if(NULL == eventParam)
    {
        return ERROR;
    }

    on = *eventParam;

    if(onvifServerGetClientAddr())
    {
        onvifClientSendBaseEventPostRequest(on ,1);
    }
    
    return on;
}

void onvifServerBaseEventInitSendPorcess()
{
    if(onvifServerGetClientAddr())
    {
        onvifClientSendBaseEventPostRequest(0,0);
        
        uEventCare("IM_SECURITY_VMD_TRIGGER", (EVENTPROCESS)onvifServerVMDEventProcess, NULL);
    }
}

STATIC int32_t onvifServerSetAuthInfo(struct soap *soap)
{
    char username[64];
    char password[64];
    int32_t accountNum = 0;
    int32_t i = 1;
    int32_t level = 0;
    _wsse__Security *wsse = NULL;
    struct _wsse__UsernameToken *token = NULL;

    if (1==imOnvifEnableOnvifAuth())
    {
        if (soap->header)
        {
            if (soap->header->wsse__Security)
            {
                wsse = soap->header->wsse__Security;
                if (wsse->UsernameToken)
                {
                    token = wsse->UsernameToken;
                    
                    if (NULL == imOnvifServerUser() && NULL == imOnvifServerPasswd())
                    {
                        configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_SERVER_USER, username, sizeof(username)); 
                        configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_SERVER_PASSWD, password, sizeof(password)); 
                    }
                    else
                    {
                        uStrSafeCopy(username, sizeof(username), imOnvifServerUser());
                        uStrSafeCopy(password, sizeof(password), imOnvifServerPasswd());
                    }

                    if (0 == strcmp(token->Username, username))
                    {
                        return soap_wsse_verify_Password(soap, password);
                    }

                    return soap_wsse_fault(soap, wsse__FailedAuthentication, NULL);
                }
            }
        }
        soap_wsse_fault(soap, wsse__FailedAuthentication, NULL);
        return soap_wsse_fault(soap, wsse__FailedAuthentication, NULL);
    }
    else
    {
        return SOAP_OK;
    }
}

STATIC int32_t onvifServerNetmask2PrefixLen(char *netmask)
{
    int32_t prefixlen = 0;
    unsigned int ip_num = 0;
    unsigned char c1,c2,c3,c4;
    int32_t i = 0;

    if (NULL == netmask)
    {
        return -1;
    }
 
    sscanf(netmask, "%hhu.%hhu.%hhu.%hhu", &c1, &c2, &c3, &c4);
    ip_num = c1<<24 | c2<<16 | c3<<8 | c4;
 
    for (i = 0; i < 32; i++)
    {
        if ((ip_num<<i) & 0x80000000)
        {
            prefixlen++;
        }
        else
        {
            break;
        }
    }
    
    return prefixlen;
    
}

STATIC status_t onvifServerPrefix2Netmask(int32_t prefixlen, char *netmask, int32_t len)
{
    unsigned int ip_num = 0;
    int32_t i = 0;
    int32_t j = 0;
    
    if (NULL == netmask || prefixlen > 32)
    {
        return ERROR;
    }
    
    for (i = prefixlen, j = 31; i > 0; i--, j--)
    {
        ip_num += (1<<j);
    }

    snprintf(netmask, len, "%hhu.%hhu.%hhu.%hhu", 
        (ip_num>>24)&0xff, (ip_num>>16)&0xff, (ip_num>>8)&0xff, ip_num&0xff);
    
    return OK;
    
}

STATIC status_t onvifServerGetInterfacesInfo(onvifInterfaceInfo_t *info)
{
    uint32_t activeNetmask = 0;
    uint32_t localIp = 0;
    int32_t temp = 0;
    
    if (NULL == info)
    {
        return ERROR;
    }
    
    nmGetMacAddress(info->mac, NM_MAC_ADDR_CHAR_WITH_COLON);
    uStrSafeCopy(info->name, sizeof(info->name), nmGetActiveInterfaceName());
    uStrSafeCopy(info->token, sizeof(info->token), info->name);

    temp = configItemValueGetInteger(NET_MODULE_HEAD, "", NET_WAN_TYPE);
    if (NM_IPV4_ONLY==temp || NM_IPV4_AND_IPV6==temp)
    {
        info->ipV4.enable = 1;
        
        if (configItemValueGetInteger(NET_MODULE_HEAD, "", NET_DHCP_ENABLED))
        {
            info->ipV4.mode = ONVIF_NET_DHCP;
        }
        else
        {
            info->ipV4.mode = ONVIF_NET_MANUAL;
        }

        localIp = nmGetActiveNonVirtualIp(&activeNetmask);
        uStrSafeCopy(info->ipV4.address, sizeof(info->ipV4.address), inet_ntoa(*((struct in_addr *)&localIp)));
        
        info->ipV4.PrefixLength = onvifServerNetmask2PrefixLen(inet_ntoa(*((struct in_addr *)&activeNetmask)));
    }

    if (NM_IPV6_ONLY==temp || NM_IPV4_AND_IPV6==temp)
    {
        sockIpAddr_t sockIpAddr;
        sockInAddr_t *sockInAddr;
        int32_t prefixLen = 0;
        
        info->ipV6.enable = 1;
        if (configItemValueGetInteger(NET_MODULE_HEAD, "", NET_IPV6_DHCP_ENABLED))
        {
            info->ipV6.mode = ONVIF_NET_DHCP;
        }
        else
        {
            info->ipV6.mode = ONVIF_NET_MANUAL;
        }

        sockInAddr = nmGetActiveNonVirtualIpv6(&prefixLen);
        if (sockInAddr)
        {
            sockIpAddr.ver = IPVER_IPV6;
            memcpy(&(sockIpAddr.addr), sockInAddr, sizeof(sockInAddr_t));
            sockIpAddrNtop(&sockIpAddr, info->ipV6.address, sizeof(info->ipV6.address));
            info->ipV6.PrefixLength = prefixLen;
        }
    }
    
    info->mtu = configItemValueGetInteger(NET_MODULE_HEAD, "", NET_MTU_VALUE);

    return OK;
}

STATIC soap_status onvifSvrWsddProbeFunc(struct soap *soap, wsdd__ProbeType *request, wsdd__ProbeMatchesType *ProbeMatches)
{
    char ipStr[ONVIF_UUID_LEN] = {0};
    char magId[ONVIF_UUID_LEN] = {0};
    onvifInterfaceInfo_t interfaceInfo;

    //onvifLog("onvifSvrWsddProbeFunc.\n");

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

        memset(ipStr, 0, sizeof(ipStr));
        snprintf(ipStr, sizeof(ipStr), "http://%s:%d/onvif/device_service", interfaceInfo.ipV4.address, ONVIF_SERVER_PORT);

        ProbeMatches->__sizeProbeMatch = 1;
        ProbeMatches->ProbeMatch->XAddrs = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        if (ProbeMatches->ProbeMatch->XAddrs)
        {
            uStrSafeCopy(ProbeMatches->ProbeMatch->XAddrs, ONVIF_INFO_LENGTH, ipStr);
        }

        ProbeMatches->ProbeMatch->Types = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        if (ProbeMatches->ProbeMatch->Types)
        {
            uStrSafeCopy(ProbeMatches->ProbeMatch->Types, ONVIF_INFO_LENGTH, request->Types);
        }

        ProbeMatches->ProbeMatch->Scopes = (struct wsdd__ScopesType*)soap_malloc(soap, sizeof(struct wsdd__ScopesType));
        if (ProbeMatches->ProbeMatch->Scopes)
        {
            ProbeMatches->ProbeMatch->Scopes->__item = (char *)soap_malloc(soap, 1024);
            if (ProbeMatches->ProbeMatch->Scopes->__item)
            {
                memset(ProbeMatches->ProbeMatch->Scopes->__item, 0, sizeof(ProbeMatches->ProbeMatch->Scopes->__item));
                //Scopes MUST BE
                strcat(ProbeMatches->ProbeMatch->Scopes->__item, "onvif://www.onvif.org/type/NetworkVideoTransmitter");
            }
            ProbeMatches->ProbeMatch->Scopes->MatchBy = NULL;
        }

        ProbeMatches->ProbeMatch->MetadataVersion = 1;
        ProbeMatches->ProbeMatch->wsa__EndpointReference.__size = 0;     

        ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceProperties = (struct wsa__ReferencePropertiesType*)soap_malloc(soap,sizeof(struct wsa__ReferencePropertiesType));
        if (ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceProperties)
        {
            //ws-discovery规定 为可选项
            ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceProperties->__size = 0;
            ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceProperties->__any = NULL;
        }

        ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceParameters = (struct wsa__ReferenceParametersType*)soap_malloc(soap,sizeof(struct wsa__ReferenceParametersType));
        if (ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceParameters)
        {
            ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceParameters->__size = 0;
            ProbeMatches->ProbeMatch->wsa__EndpointReference.ReferenceParameters->__any = NULL;
        }

        ProbeMatches->ProbeMatch->wsa__EndpointReference.ServiceName = (struct wsa__ServiceNameType*)soap_malloc(soap,sizeof(struct wsa__ServiceNameType));
        if (ProbeMatches->ProbeMatch->wsa__EndpointReference.ServiceName)
        {
            ProbeMatches->ProbeMatch->wsa__EndpointReference.ServiceName->__item = NULL;
            ProbeMatches->ProbeMatch->wsa__EndpointReference.ServiceName->PortName = NULL;
            ProbeMatches->ProbeMatch->wsa__EndpointReference.ServiceName->__anyAttribute = NULL;
        }

        ProbeMatches->ProbeMatch->wsa__EndpointReference.PortType = (char **)soap_malloc(soap, sizeof(char *) * ONVIF_INFO_LENGTH);
        if (ProbeMatches->ProbeMatch->wsa__EndpointReference.PortType)
        {
            ProbeMatches->ProbeMatch->wsa__EndpointReference.PortType[0] = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
            if(ProbeMatches->ProbeMatch->wsa__EndpointReference.PortType[0])
            {
                //ws-discovery规定 为可选项
                strcpy(ProbeMatches->ProbeMatch->wsa__EndpointReference.PortType[0], "ttl");
            }
        }

        ProbeMatches->ProbeMatch->wsa__EndpointReference.__any = (char **)soap_malloc(soap, sizeof(char*) * ONVIF_INFO_LENGTH);
        if (ProbeMatches->ProbeMatch->wsa__EndpointReference.__any)
        {
            ProbeMatches->ProbeMatch->wsa__EndpointReference.__any[0] = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
            if (ProbeMatches->ProbeMatch->wsa__EndpointReference.__any[0])
            {
                strcpy(ProbeMatches->ProbeMatch->wsa__EndpointReference.__any[0], "Any");
            }
        }

        ProbeMatches->ProbeMatch->wsa__EndpointReference.__anyAttribute = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        if (ProbeMatches->ProbeMatch->wsa__EndpointReference.__anyAttribute)
        {
            strcpy(ProbeMatches->ProbeMatch->wsa__EndpointReference.__anyAttribute, "Attribute");
        }

        ProbeMatches->ProbeMatch->wsa__EndpointReference.Address = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        if (ProbeMatches->ProbeMatch->wsa__EndpointReference.Address)
        {
            strcpy(ProbeMatches->ProbeMatch->wsa__EndpointReference.Address, magId);
        }
    }
    
    if (soap->header)
    {
        soap->header->wsa__To = (char*)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        if (soap->header->wsa__To)
        {
            uStrSafeCopy(soap->header->wsa__To, ONVIF_INFO_LENGTH, "http://schemas.xmlsoap.org/ws/2004/08/addressing/role/anonymous");
        }

        soap->header->wsa__Action = (char*)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        if (soap->header->wsa__Action)
        {
            uStrSafeCopy(soap->header->wsa__Action, ONVIF_INFO_LENGTH, "http://schemas.xmlsoap.org/ws/2005/04/discovery/ProbeMatches");
        }

        if (soap->header->wsa__MessageID)
        {
            //onvifLog("onvifSvrWsddProbeFunc [%s].\n", soap->header->wsa__MessageID);
        }

        soap->header->wsa__RelatesTo = (struct wsa__Relationship*)soap_malloc(soap, sizeof(struct wsa__Relationship));
        if (soap->header->wsa__RelatesTo)
        {
            soap->header->wsa__RelatesTo->__item = soap->header->wsa__MessageID;
            soap->header->wsa__RelatesTo->RelationshipType = NULL;
            soap->header->wsa__RelatesTo->__anyAttribute = NULL;
        }

        /*if (soap->header->wsa__MessageID)
        {
            SOAP_FREE(soap, soap->header->wsa__MessageID);
        }*/

        soap->header->wsa__MessageID = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
        if (soap->header->wsa__MessageID)
        {
            uStrSafeCopy(soap->header->wsa__MessageID, ONVIF_INFO_LENGTH, magId+4);
        }
    }
    
    return SOAP_OK; 
    
}

STATIC status_t onvifServerGetDeviceServicesInfo(onvifProbeInfo_t *probeInfo)
{
    char strIp[64];
    struct in_addr addr;

    if (NULL == probeInfo)
    {
        return ERROR;
    }

    memset(strIp, 0, sizeof(strIp));
    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = nmGetActiveNonVirtualIp(NULL);
    inet_ntoa_b(addr, strIp);
    
    snprintf(probeInfo->deviceAddr, sizeof(probeInfo->deviceAddr), "http://%s:%d/onvif/device_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->analyticsAddr, sizeof(probeInfo->analyticsAddr), "http://%s:%d/onvif/analytics_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->imagingAddr, sizeof(probeInfo->imagingAddr), "http://%s:%d/onvif/imaging_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->mediaAddr, sizeof(probeInfo->mediaAddr), "http://%s:%d/onvif/media_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->eventAddr, sizeof(probeInfo->eventAddr), "http://%s:%d/onvif/event_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->ioAddr, sizeof(probeInfo->ioAddr), "http://%s:%d/onvif/deviceIO_service", strIp, ONVIF_SERVER_PORT);

    return OK;
}

STATIC soap_status onvifServerGetServicesProcess(struct soap *soap, struct _tds__GetServices *request, struct _tds__GetServicesResponse *response)
{
    struct tds__Service *tempPtr = NULL;
    onvifProbeInfo_t probeInfo;
    int32_t size = 6;
    char buffer[256] = {0};
    
    if (NULL==response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetServicesProcess.\n");
    memset(&probeInfo, 0, sizeof(onvifProbeInfo_t));
    onvifServerGetDeviceServicesInfo(&probeInfo);

    response->__sizeService = size;
    response->Service = (struct tds__Service *)soap_malloc(soap, (size * sizeof(struct tds__Service)));
    tempPtr = response->Service;
    if (tempPtr)
    {
        tempPtr->Namespace = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Namespace)
        {
            uStrSafeCopy(tempPtr->Namespace, ONVIF_INFO_LENGTH, "http://www.onvif.org/ver20/analytics/wsdl");
        }

        tempPtr->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->XAddr)
        {
            uStrSafeCopy(tempPtr->XAddr, ONVIF_INFO_LENGTH, probeInfo.analyticsAddr);
        }
       
        tempPtr->Version = (struct tt__OnvifVersion *)soap_malloc(soap, sizeof(struct tt__OnvifVersion));
        if (tempPtr->Version)
        {
            tempPtr->Version->Major = 2;
            tempPtr->Version->Minor = 40;
        }
        tempPtr->Capabilities = NULL;
        if (request->IncludeCapability == xsd__boolean__true_)
        {
            tempPtr->Capabilities = (struct _tds__Service_Capabilities *)soap_malloc(soap, sizeof(struct _tds__Service_Capabilities));
            if (tempPtr->Capabilities)
            {
                tempPtr->Capabilities->__any =  soap_strdup(soap, "<tt:Analytics RuleSupport=\"true\" AnalyticsModuleSupport=\"true\" />");
            }
        }
        tempPtr->__size = 0;
        tempPtr->__any = NULL;
        tempPtr->__anyAttribute = NULL;
        tempPtr++;
    }
    if (tempPtr)
    {
        tempPtr->Namespace = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Namespace)
        {
            uStrSafeCopy(tempPtr->Namespace, ONVIF_INFO_LENGTH, "http://www.onvif.org/ver10/device/wsdl");
        }

        tempPtr->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->XAddr)
        {
            uStrSafeCopy(tempPtr->XAddr, ONVIF_INFO_LENGTH, probeInfo.deviceAddr);
        }
        tempPtr->Version = (struct tt__OnvifVersion *)soap_malloc(soap, sizeof(struct tt__OnvifVersion));
        if (tempPtr->Version)
        {
            tempPtr->Version->Major = 2;
            tempPtr->Version->Minor = 40;
        }
        tempPtr->Capabilities = NULL;
        if (request->IncludeCapability == xsd__boolean__true_)
        {
            tempPtr->Capabilities = (struct _tds__Service_Capabilities *)soap_malloc(soap, sizeof(struct _tds__Service_Capabilities));
            if (tempPtr->Capabilities)
            {
                tempPtr->Capabilities->__any = soap_strdup(soap, "<tds:Capabilities> \
                                                                        <tds:Network IPFilter=\"false\" ZeroConfiguration=\"false\" IPVersion6=\"false\" DynDNS=\"false\" Dot11Configuration=\"false\" Dot1XConfigurations=\"0\" HostnameFromDHCP=\"false\" NTP=\"0\" DHCPv6=\"false\" /> \
                                                                        <tds:Security TLS1.0=\"false\" TLS1.1=\"false\" TLS1.2=\"false\" OnboardKeyGeneration=\"false\" AccessPolicyConfig=\"false\" DefaultAccessPolicy=\"false\" Dot1X=\"false\" RemoteUserHandling=\"false\" X.509Token=\"false\" SAMLToken=\"false\" KerberosToken=\"false\" UsernameToken=\"false\" HttpDigest=\"false\" RELToken=\"false\" SupportedEAPMethods=\"0\" MaxUsers=\"1\" MaxUserNameLength=\"10\" MaxPasswordLength=\"10\" /> \
                                                                        <tds:System DiscoveryResolve=\"false\" DiscoveryBye=\"false\" RemoteDiscovery=\"false\" SystemBackup=\"false\" SystemLogging=\"false\" FirmwareUpgrade=\"false\" /> \
                                                                        </tds:Capabilities>");
            }
        }
        tempPtr->__size = 0;
        tempPtr->__any = NULL;
        tempPtr->__anyAttribute = NULL;
        tempPtr++;
    }

    if (tempPtr)
    {
        tempPtr->Namespace = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Namespace)
        {
            uStrSafeCopy(tempPtr->Namespace, ONVIF_INFO_LENGTH, "http://www.onvif.org/ver20/imaging/wsdl");
        }

        tempPtr->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->XAddr)
        {
            uStrSafeCopy(tempPtr->XAddr, ONVIF_INFO_LENGTH, probeInfo.imagingAddr);
        }
        tempPtr->Version = (struct tt__OnvifVersion *)soap_malloc(soap, sizeof(struct tt__OnvifVersion));
        if (tempPtr->Version)
        {
            tempPtr->Version->Major = 2;
            tempPtr->Version->Minor = 40;
        }
        tempPtr->Capabilities = NULL;
        if (request->IncludeCapability == xsd__boolean__true_)
        {
            tempPtr->Capabilities = (struct _tds__Service_Capabilities *)soap_malloc(soap, sizeof(struct _tds__Service_Capabilities));
            if (tempPtr->Capabilities)
            {
                tempPtr->Capabilities->__any = soap_strdup(soap, "<timg:Capabilities ImageStabilization=\"false\" Presets=\"false\"></timg:Capabilities>");
            }
        }
        tempPtr->__size = 0;
        tempPtr->__any = NULL;
        tempPtr->__anyAttribute = NULL;
        tempPtr++;
    }
    if (tempPtr)
    {
        tempPtr->Namespace = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Namespace)
        {
            uStrSafeCopy(tempPtr->Namespace, ONVIF_INFO_LENGTH, "http://www.onvif.org/ver10/media/wsdl");
        }

        tempPtr->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->XAddr)
        {
            uStrSafeCopy(tempPtr->XAddr, ONVIF_INFO_LENGTH, probeInfo.mediaAddr);
        }

        tempPtr->Version = (struct tt__OnvifVersion *)soap_malloc(soap, sizeof(struct tt__OnvifVersion));
        if (tempPtr->Version)
        {
            tempPtr->Version->Major = 2;
            tempPtr->Version->Minor = 40;
        }
        tempPtr->Capabilities = NULL;
        if (request->IncludeCapability == xsd__boolean__true_)
        {
            tempPtr->Capabilities = (struct _tds__Service_Capabilities *)soap_malloc(soap, sizeof(struct _tds__Service_Capabilities));
            if (tempPtr->Capabilities)
            {
                tempPtr->Capabilities->__any = soap_strdup(soap, "<trt:Capabilities \
                    SnapshotUri=\"true\" Rotation=\"true\" VideoSourceMode=\"true\" OSD=\"false\" TemporaryOSDText=\"false\" EXICompression=\"false\"> \
                    <trt:ProfileCapabilities MaximumNumberOfProfiles=\"2\" /> \
                    <trt:StreamingCapabilities RTPMulticast=\"false\" RTP_TCP=\"true\" RTP_RTSP_TCP=\"true\" NonAggregateControl=\"false\" NoRTSPStreaming=\"false\" /></trt:Capabilities>");
            }
        }
        tempPtr->__size = 0;
        tempPtr->__any = NULL;
        tempPtr->__anyAttribute = NULL;
        tempPtr++;
    }

    if (tempPtr)
    {
        tempPtr->Namespace = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Namespace)
        {
            uStrSafeCopy(tempPtr->Namespace, ONVIF_INFO_LENGTH, "http://www.onvif.org/ver10/events/wsdl");
        }

        tempPtr->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->XAddr)
        {
            uStrSafeCopy(tempPtr->XAddr, ONVIF_INFO_LENGTH, probeInfo.eventAddr);
        }

        tempPtr->Version = (struct tt__OnvifVersion *)soap_malloc(soap, sizeof(struct tt__OnvifVersion));
        if (tempPtr->Version)
        {
            tempPtr->Version->Major = 2;
            tempPtr->Version->Minor = 40;
        }
        tempPtr->Capabilities = NULL;
        if (request->IncludeCapability == xsd__boolean__true_)
        {
            tempPtr->Capabilities = (struct _tds__Service_Capabilities *)soap_malloc(soap, sizeof(struct _tds__Service_Capabilities));
            if (tempPtr->Capabilities)
            {
                tempPtr->Capabilities->__any = soap_strdup(soap, "<tev:Capabilities WSSubscriptionPolicySupport=\"true\" WSPullPointSupport=\"false\" \
                    WSPausableSubscriptionManagerInterfaceSupport=\"false\" MaxNotificationProducers=\"10\" MaxPullPoints=\"10\" PersistentNotificationStorage=\"false\" />");
            }
        }
        tempPtr->__size = 0;
        tempPtr->__any = NULL;
        tempPtr->__anyAttribute = NULL;
        tempPtr++;
    }
    if (tempPtr)
    {
        tempPtr->Namespace = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Namespace)
        {
            uStrSafeCopy(tempPtr->Namespace, ONVIF_INFO_LENGTH, "http://www.onvif.org/ver10/deviceIO/wsdl");
        }
        
        tempPtr->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->XAddr)
        {
            uStrSafeCopy(tempPtr->XAddr, ONVIF_INFO_LENGTH, probeInfo.ioAddr);
        }

        tempPtr->Version = (struct tt__OnvifVersion *)soap_malloc(soap, sizeof(struct tt__OnvifVersion));
        if (tempPtr->Version)
        {
            tempPtr->Version->Major = 2;
            tempPtr->Version->Minor = 21;
        }
        tempPtr->Capabilities = NULL;
        if (request->IncludeCapability == xsd__boolean__true_)
        {
            tempPtr->Capabilities = (struct _tds__Service_Capabilities *)soap_malloc(soap, sizeof(struct _tds__Service_Capabilities));
            if (tempPtr->Capabilities)
            {
                memset(buffer, 0, sizeof(buffer));
                snprintf(buffer, sizeof(buffer), "<tt:DeviceIOCapabilities VideoSources=\"1\" VideoOutputs=\"0\" AudioSources=\"1\" AudioOutputs=\"1\" RelayOutputs=\"%d\" />", sysInfoGetOutputNums());
                tempPtr->Capabilities->__any = soap_strdup(soap, buffer);
            }
        }
        tempPtr->__size = 0;
        tempPtr->__any = NULL;
        tempPtr->__anyAttribute = NULL;
    }
    return SOAP_OK;
}

STATIC soap_status onvifServerGetServiceCapabilitiesProcess(struct soap *soap, struct _tds__GetServiceCapabilities *request, struct _tds__GetServiceCapabilitiesResponse *response)
{
    if (NULL==response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetServiceCapabilitiesProcess.\n");

    response->Capabilities = (struct tds__DeviceServiceCapabilities *)soap_malloc(soap, sizeof(struct tds__DeviceServiceCapabilities));
    if (response->Capabilities)
    {
        memset(response->Capabilities, 0, sizeof(struct tds__DeviceServiceCapabilities));
        response->Capabilities->Network = (struct tds__NetworkCapabilities *)soap_malloc(soap, sizeof(struct tds__NetworkCapabilities));
        if (response->Capabilities->Network)
        {
            response->Capabilities->Network->IPFilter = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Network->IPFilter)
            {
                *(response->Capabilities->Network->IPFilter) = xsd__boolean__false_;
            }

            response->Capabilities->Network->ZeroConfiguration = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Network->ZeroConfiguration)
            {
                *(response->Capabilities->Network->ZeroConfiguration) = xsd__boolean__false_;
            }

            response->Capabilities->Network->IPVersion6 = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Network->IPVersion6)
            {
                *(response->Capabilities->Network->IPVersion6) = xsd__boolean__false_;
            }

            response->Capabilities->Network->DynDNS = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Network->DynDNS)
            {
                *(response->Capabilities->Network->DynDNS) = xsd__boolean__false_;
            }

            response->Capabilities->Network->Dot11Configuration = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Network->Dot11Configuration)
            {
                *(response->Capabilities->Network->Dot11Configuration) = xsd__boolean__false_;
            }

            response->Capabilities->Network->Dot1XConfigurations = (int *)soap_malloc(soap, sizeof(int));
            if (response->Capabilities->Network->Dot1XConfigurations)
            {
                *(response->Capabilities->Network->Dot1XConfigurations) = 0;
            }

            response->Capabilities->Network->HostnameFromDHCP = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Network->HostnameFromDHCP)
            {
                *(response->Capabilities->Network->HostnameFromDHCP) = xsd__boolean__false_;
            }

            response->Capabilities->Network->NTP = (int *)soap_malloc(soap, sizeof(int));
            if (response->Capabilities->Network->NTP)
            {
                *(response->Capabilities->Network->NTP) = 0;
            }

            response->Capabilities->Network->DHCPv6 = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Network->DHCPv6)
            {
                *(response->Capabilities->Network->DHCPv6) = xsd__boolean__false_;
            }
            
        }

        response->Capabilities->Security = (struct tds__SecurityCapabilities *)soap_malloc(soap, sizeof(struct tds__SecurityCapabilities));
        if (response->Capabilities->Security)
        {
            response->Capabilities->Security->TLS1_x002e0 = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->TLS1_x002e0)
            {
                *(response->Capabilities->Security->TLS1_x002e0) = xsd__boolean__false_;
            }
            response->Capabilities->Security->TLS1_x002e1 = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->TLS1_x002e1)
            {
                *(response->Capabilities->Security->TLS1_x002e1) = xsd__boolean__false_;
            }
            response->Capabilities->Security->TLS1_x002e2 = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->TLS1_x002e2)
            {
                *(response->Capabilities->Security->TLS1_x002e2) = xsd__boolean__false_;
            }
            response->Capabilities->Security->OnboardKeyGeneration = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->OnboardKeyGeneration)
            {
                *(response->Capabilities->Security->OnboardKeyGeneration) = xsd__boolean__false_;
            }
            response->Capabilities->Security->AccessPolicyConfig = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->AccessPolicyConfig)
            {
                *(response->Capabilities->Security->AccessPolicyConfig) = xsd__boolean__false_;
            }
            response->Capabilities->Security->DefaultAccessPolicy = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->DefaultAccessPolicy)
            {
                *(response->Capabilities->Security->DefaultAccessPolicy) = xsd__boolean__false_;
            }
            response->Capabilities->Security->Dot1X = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->Dot1X)
            {
                *(response->Capabilities->Security->Dot1X) = xsd__boolean__false_;
            }
            response->Capabilities->Security->RemoteUserHandling = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->RemoteUserHandling)
            {
                *(response->Capabilities->Security->RemoteUserHandling) = xsd__boolean__false_;
            }
            response->Capabilities->Security->X_x002e509Token = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->X_x002e509Token)
            {
                *(response->Capabilities->Security->X_x002e509Token) = xsd__boolean__false_;
            }
            response->Capabilities->Security->SAMLToken = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->SAMLToken)
            {
                *(response->Capabilities->Security->SAMLToken) = xsd__boolean__false_;
            }
            response->Capabilities->Security->KerberosToken = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->KerberosToken)
            {
                *(response->Capabilities->Security->KerberosToken) = xsd__boolean__false_;
            }
            response->Capabilities->Security->UsernameToken = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->UsernameToken)
            {
                *(response->Capabilities->Security->UsernameToken) = xsd__boolean__false_;
            }
            response->Capabilities->Security->HttpDigest = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->HttpDigest)
            {
                *(response->Capabilities->Security->HttpDigest) = xsd__boolean__false_;
            }
            response->Capabilities->Security->RELToken = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Security->RELToken)
            {
                *(response->Capabilities->Security->RELToken) = xsd__boolean__false_;
            }

            response->Capabilities->Security->SupportedEAPMethods = (char *)soap_malloc(soap, (10*sizeof(char)));
            if (response->Capabilities->Security->SupportedEAPMethods)
            {
                memset(response->Capabilities->Security->SupportedEAPMethods, 0, 10);
            }
            response->Capabilities->Security->MaxUsers = (int *)soap_malloc(soap, sizeof(int));
            if (response->Capabilities->Security->MaxUsers)
            {
                *(response->Capabilities->Security->MaxUsers) = 1;
            }
            response->Capabilities->Security->MaxUserNameLength = (int *)soap_malloc(soap, sizeof(int));
            if (response->Capabilities->Security->MaxUserNameLength)
            {
                *(response->Capabilities->Security->MaxUserNameLength) = 10;
            }
            response->Capabilities->Security->MaxPasswordLength = (int *)soap_malloc(soap, sizeof(int));
            if (response->Capabilities->Security->MaxPasswordLength)
            {
                *(response->Capabilities->Security->MaxPasswordLength) = 10;
            }
            
        }

        response->Capabilities->System = (struct tds__SystemCapabilities *)soap_malloc(soap, sizeof(struct tds__SystemCapabilities));
        if (response->Capabilities->System)
        {
            memset(response->Capabilities->System, 0, sizeof(struct tds__SystemCapabilities));
            response->Capabilities->System->DiscoveryResolve = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->System->DiscoveryResolve)
            {
                *(response->Capabilities->System->DiscoveryResolve) = xsd__boolean__false_;
            }
            response->Capabilities->System->DiscoveryBye = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->System->DiscoveryBye)
            {
                *(response->Capabilities->System->DiscoveryBye) = xsd__boolean__false_;
            }
            response->Capabilities->System->RemoteDiscovery = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->System->RemoteDiscovery)
            {
                *(response->Capabilities->System->RemoteDiscovery) = xsd__boolean__false_;
            }
            response->Capabilities->System->SystemBackup = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->System->SystemBackup)
            {
                *(response->Capabilities->System->SystemBackup) = xsd__boolean__false_;
            }
            response->Capabilities->System->SystemLogging = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->System->SystemLogging)
            {
                *(response->Capabilities->System->SystemLogging) = xsd__boolean__false_;
            }
            response->Capabilities->System->FirmwareUpgrade = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->System->FirmwareUpgrade)
            {
                *(response->Capabilities->System->FirmwareUpgrade) = xsd__boolean__false_;
            }
            response->Capabilities->System->HttpFirmwareUpgrade = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->System->HttpFirmwareUpgrade)
            {
                *(response->Capabilities->System->HttpFirmwareUpgrade) = xsd__boolean__false_;
            }
            
        }

        response->Capabilities->Misc = NULL;
        #if 0
        response->Capabilities->Misc = (struct tds__MiscCapabilities *)soap_malloc(soap, sizeof(struct tds__MiscCapabilities));
        if (response->Capabilities->Misc)
        {
            response->Capabilities->Misc->AuxiliaryCommands = (char *)soap_malloc(soap, (10*sizeof(char)));
            uStrSafeCopy(response->Capabilities->Misc->AuxiliaryCommands, 10, "");
        }
        #endif
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetDeviceInformationProcess(struct soap *soap, struct _tds__GetDeviceInformation *request, struct _tds__GetDeviceInformationResponse *response)
{
    if (NULL==response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetDeviceInformationProcess.\n");
    
    response->Manufacturer = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (response->Manufacturer)
    {
        uStrSafeCopy(response->Manufacturer, ONVIF_INFO_LENGTH, propGetDeviceVendor());
    }

    response->Model = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (response->Model)
    {
        uStrSafeCopy(response->Model, ONVIF_INFO_LENGTH, propGetDeviceModel());
    }
    
    response->FirmwareVersion = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (response->FirmwareVersion)
    {
        uStrSafeCopy(response->FirmwareVersion, ONVIF_INFO_LENGTH, propGetSoftwareVersion());
    }
    
    response->SerialNumber = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (response->SerialNumber)
    {
        uStrSafeCopy(response->SerialNumber, ONVIF_INFO_LENGTH, propGetSerialNumber());
    }

    response->HardwareId = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (response->HardwareId)
    {
        uStrSafeCopy(response->HardwareId, ONVIF_INFO_LENGTH, propGetHardwareVersion());
    }
    
    return SOAP_OK;
}

STATIC status_t onvifServerTimeZoneSet(char *timeServer)
{
    char indexBuf[64];
    int32_t tzTotal = 0;
    status_t ret = ERROR;

    ret = tmDhcpTimeOptionRultGet(timeServer, &tzTotal, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL);
    if (ret == OK)
    {
        memset(indexBuf, 0, sizeof(indexBuf));
        snprintf(indexBuf, sizeof(indexBuf), "%d", tzTotal);
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_TIME_ZONE, indexBuf);
    }

    return OK;
}

STATIC soap_status onvifServerSetSystemDateAndTimeProcess(struct soap *soap, struct _tds__SetSystemDateAndTime *request, struct _tds__SetSystemDateAndTimeResponse *response)
{
    int32_t enableSetTime = -1;
    if (NULL == request || NULL == soap)
    {
        return SOAP_OK;
    }
    
    enableSetTime = imOnvifEnableOnvifSetTime();
    if (enableSetTime != 1)
    {
        return SOAP_OK;
    }
    //onvifLog("onvifSetSystemDateAndTime.\n");
    
    if (tt__SetDateTimeType__NTP == request->DateTimeType)
    {
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_ENABLE, "1");
    }
    else
    {
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_ENABLE, "0");
        
        if (request->UTCDateTime && request->UTCDateTime->Date && request->UTCDateTime->Time)
        {
            tmSettingTimeManual(request->UTCDateTime->Date->Year, (request->UTCDateTime->Date->Month)-1, 
                request->UTCDateTime->Date->Day, request->UTCDateTime->Time->Hour, 
                request->UTCDateTime->Time->Minute, request->UTCDateTime->Time->Second, 36*25*tmCfgTzValueGet());
        }
    }
    
    if (xsd__boolean__true_ == request->DaylightSavings)
    {
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_TYPE, "1");
    }
    else
    {
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_DST_TYPE, "0");
    }
    
    if (request->TimeZone && request->TimeZone->TZ)
    {
        onvifServerTimeZoneSet(request->TimeZone->TZ);
        configItemValueSet(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_TIME_ZONE_NAME, request->TimeZone->TZ);
    }
    
    configApply();
    
    return SOAP_OK;

}

STATIC void onvifGetDateTime(struct tm *tmVal, struct tt__Date *date, struct tt__Time *time)
{
    if (NULL == tmVal)
    {
        return;
    }

    if (NULL != date)
    {
        date->Year  = tmVal->tm_year + 1900;
        date->Month = tmVal->tm_mon + 1;
        date->Day   = tmVal->tm_mday;
    }

    if (NULL != time)
    {
        time->Hour   = tmVal->tm_hour;
        time->Minute = tmVal->tm_min;
        time->Second = tmVal->tm_sec;
    }
    
}

STATIC status_t onvifGetSystemDateTime(struct soap *soap, struct tt__DateTime *utcDateTime, struct tt__DateTime *localDateTime)
{
    time_t rawTime;
    struct tm newTime;

    rawTime = time(NULL);
    if (NULL != utcDateTime)
    {
        gmtime_r(&rawTime, &newTime);
        utcDateTime->Time = (struct tt__Time *)soap_malloc(soap, sizeof(struct tt__Time));
        utcDateTime->Date = (struct tt__Date *)soap_malloc(soap, sizeof(struct tt__Date));
        if (utcDateTime->Date && utcDateTime->Time)
        {
            onvifGetDateTime(&newTime, utcDateTime->Date, utcDateTime->Time);
        }
    }

    if (NULL != localDateTime)
    {
        localtime_r(&rawTime, &newTime);
        localDateTime->Time = (struct tt__Time *)soap_malloc(soap, sizeof(struct tt__Time));
        localDateTime->Date = (struct tt__Date *)soap_malloc(soap, sizeof(struct tt__Date));
        if (localDateTime->Time && localDateTime->Date)
        {
            onvifGetDateTime(&newTime, localDateTime->Date, localDateTime->Time);
        }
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
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetSystemDateAndTimeProcess .\n");
    
    response->SystemDateAndTime = (struct tt__SystemDateTime *)soap_malloc(soap, sizeof(struct tt__SystemDateTime));
    if (NULL == response->SystemDateAndTime)
    {
        return soap->error;
    }
    
    if (ONVIF_DATE_TIME_TYPE_MANUAL == onvifTimeTypeGet())
    {
        response->SystemDateAndTime->DateTimeType = tt__SetDateTimeType__Manual;
    }
    else
    {
        response->SystemDateAndTime->DateTimeType = tt__SetDateTimeType__NTP;
    }

    if (FALSE == onvifDaylightSavingsGet())
    {
        response->SystemDateAndTime->DaylightSavings = xsd__boolean__false_;
    }
    else
    {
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

    memset(tz, 0, sizeof(tz));
    onvifTimeZoneGet(tz, sizeof(tz));
    snprintf(response->SystemDateAndTime->TimeZone->TZ, ONVIF_TOKEN_LEN, "%s", tz);

    response->SystemDateAndTime->UTCDateTime = (struct tt__DateTime *)soap_malloc(soap, sizeof(struct tt__DateTime));
    if (NULL == response->SystemDateAndTime->UTCDateTime)
    {
        return soap->error;
    }

    response->SystemDateAndTime->LocalDateTime = (struct tt__DateTime *)soap_malloc(soap, sizeof(struct tt__DateTime));
    if (NULL == response->SystemDateAndTime->LocalDateTime)
    {
        return soap->error;
    }
    
    if (ERROR == onvifGetSystemDateTime(soap, response->SystemDateAndTime->UTCDateTime, response->SystemDateAndTime->LocalDateTime))
    {
        return soap->error;
    }

    response->SystemDateAndTime->Extension = NULL;
    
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

    configApplySave();

    vcoreReboot(VCORE_REBOOT_SYS);    

    return SOAP_OK;
}

STATIC soap_status onvifServerSetScopesProcess(struct soap *soap, struct _tds__SetScopes *request, struct _tds__SetScopesResponse *response)
{
    int i = 0;
    char *ptr = NULL;

    if (NULL == request || NULL == soap)
    {
        return SOAP_OK;
    }
    
    if(request)
    {
        i = request->__sizeScopes - 1;
        if(request->Scopes)
        {
            while(i >= 0)
            {
                if(NULL !=  strstr(*(request->Scopes + i), "odm:location:"))
                {
                    ptr = strstr(*(request->Scopes + i), "odm:location:") + strlen("odm:location:");
                    memset(&gOnvifScopesInfo.location, 0, sizeof(gOnvifScopesInfo.location));
                    uStrSafeCopy(gOnvifScopesInfo.location, sizeof(gOnvifScopesInfo.location), ptr);
                }
                else if(NULL != strstr(*(request->Scopes + i), "odm:name:"))
                {
                    ptr = strstr(*(request->Scopes + i), "odm:name:") + strlen("odm:name:");
                    memset(&gOnvifScopesInfo.name, 0, sizeof(gOnvifScopesInfo.name));
                    uStrSafeCopy(gOnvifScopesInfo.name, sizeof(gOnvifScopesInfo.name), ptr);
                }
                else
                {
                    /*do nothing*/
                }

                i --;
            }
        }
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetScopesProcess(struct soap *soap, struct _tds__GetScopes *request, struct _tds__GetScopesResponse *response)
{
    struct tt__Scope *tempPtr = NULL;
    int32_t size = 7;
    
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetScopesProcess .\n");
    
    response->__sizeScopes = size;
    response->Scopes = (struct tt__Scope *)soap_malloc(soap, (size*sizeof(struct tt__Scope)));
    tempPtr = response->Scopes;
    if (tempPtr)
    {
        tempPtr->ScopeDef = tt__ScopeDefinition__Fixed;
        tempPtr->ScopeItem = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->ScopeItem)
        {
            snprintf(tempPtr->ScopeItem, ONVIF_INFO_LENGTH, "onvif://www.onvif.org/location/%s", gOnvifScopesInfo.location);
        }
        tempPtr++;
    }
    if (tempPtr)
    {
        tempPtr->ScopeDef = tt__ScopeDefinition__Fixed;
        tempPtr->ScopeItem = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->ScopeItem)
        {
            snprintf(tempPtr->ScopeItem, ONVIF_INFO_LENGTH, "onvif://www.onvif.org/name/%s", gOnvifScopesInfo.name);
        }
        tempPtr++;
    }
    if (tempPtr)
    {
        tempPtr->ScopeDef = tt__ScopeDefinition__Fixed;
        tempPtr->ScopeItem = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->ScopeItem)
        {
            snprintf(tempPtr->ScopeItem, ONVIF_INFO_LENGTH, "onvif://www.onvif.org/hardware/%s", propGetDeviceVendor());
        }
        tempPtr++;
    }
    if (tempPtr)
    {
        tempPtr->ScopeDef = tt__ScopeDefinition__Fixed;
        tempPtr->ScopeItem = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->ScopeItem)
        {
            snprintf(tempPtr->ScopeItem, ONVIF_INFO_LENGTH, "onvif://www.onvif.org/Profile/Streaming");
        }
        tempPtr++;
    }
    if (tempPtr)
    {
        tempPtr->ScopeDef = tt__ScopeDefinition__Fixed;
        tempPtr->ScopeItem = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->ScopeItem)
        {        
            snprintf(tempPtr->ScopeItem, ONVIF_INFO_LENGTH, "onvif://www.onvif.org/type/Network_Video_Transmitter");
        }
        tempPtr++;
    }
    if (tempPtr)
    {
        tempPtr->ScopeDef = tt__ScopeDefinition__Fixed;
        tempPtr->ScopeItem = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->ScopeItem)
        {
            snprintf(tempPtr->ScopeItem, ONVIF_INFO_LENGTH, "onvif://www.onvif.org/extension/unique_identifier");
        }
        tempPtr++;
    }
    if (tempPtr)
    {
        tempPtr->ScopeDef = tt__ScopeDefinition__Fixed;
        tempPtr->ScopeItem = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->ScopeItem)
        {
            snprintf(tempPtr->ScopeItem, ONVIF_INFO_LENGTH, "onvif://www.onvif.org/Profile/Q/Operational");
        }
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetDiscoveryModeProcess(struct soap *soap, struct _tds__GetDiscoveryMode *request, struct _tds__GetDiscoveryModeResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetDiscoveryModeProcess .\n");

    response->DiscoveryMode = tt__DiscoveryMode__Discoverable;
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetUsersProcess(struct soap *soap, struct _tds__GetUsers *request, struct _tds__GetUsersResponse *response)
{
    char itemName[60];
    int32_t size = 1;
    
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetUsersProcess .\n");

    response->__sizeUser = size;
    response->User = (struct tt__User *)soap_malloc(soap, sizeof(struct tt__User));
    if (response->User)
    {
        response->User->Username = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        response->User->Password = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);

        if (NULL == imOnvifServerUser() && NULL == imOnvifServerPasswd())
        {
            if (response->User->Username)
            {
                configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_SERVER_USER, response->User->Username,  ONVIF_INFO_LENGTH); 
                
            }
            if (response->User->Password)
            {
                configItemValueGetWithLen(CONFIG_VSOT_RTSP_SERVER_MODULE, "", CONFIG_VSOT_RTSP_SERVER_PASSWD, response->User->Password,  ONVIF_INFO_LENGTH); 
            }
        }
        else
        {
            if (response->User->Username)
            {
                uStrSafeCopy(response->User->Username, ONVIF_INFO_LENGTH, imOnvifServerUser());
            }
            if (response->User->Password)
            {
                uStrSafeCopy(response->User->Password, ONVIF_INFO_LENGTH, imOnvifServerPasswd());
            }
        }
        
        response->User->UserLevel = tt__UserLevel__Administrator;
        response->User->Extension = NULL;
    }
    
    return SOAP_OK;
}

STATIC status_t onvifServerGetDeviceInfo(onvifProbeInfo_t *probeInfo)
{
    char strIp[64];
    struct in_addr addr;

    if (NULL == probeInfo)
    {
        return ERROR;
    }

    memset(strIp, 0, sizeof(strIp));
    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = nmGetActiveNonVirtualIp(NULL);
    inet_ntoa_b(addr, strIp);

    snprintf(probeInfo->analyticsAddr, sizeof(probeInfo->analyticsAddr), "http://%s:%d/onvif/analytics_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->mediaAddr, sizeof(probeInfo->mediaAddr), "http://%s:%d/onvif/media_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->eventAddr, sizeof(probeInfo->eventAddr), "http://%s:%d/onvif/event_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->deviceAddr, sizeof(probeInfo->deviceAddr), "http://%s:%d/onvif/device_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->imagingAddr, sizeof(probeInfo->imagingAddr), "http://%s:%d/onvif/imaging_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->ptzAddr, sizeof(probeInfo->ptzAddr), "http://%s:%d/onvif/ptz_service", strIp, ONVIF_SERVER_PORT);
    snprintf(probeInfo->ioAddr, sizeof(probeInfo->ioAddr), "http://%s:%d/onvif/DeviceIO_service", strIp, ONVIF_SERVER_PORT);
    
    return OK;
}

STATIC soap_status onvifServerGetCapabilitiesProcess(struct soap *soap, struct _tds__GetCapabilities *request, struct _tds__GetCapabilitiesResponse *response)
{
    struct _tds__GetCapabilitiesResponse *res = NULL;
    struct _tds__GetCapabilities newRequest;
    struct soap *newSoap = NULL;
    enum xsd__boolean flag = xsd__boolean__false_;
    onvifProbeInfo_t probeInfo;
    struct tt__OnvifVersion *tempPtr = NULL;
    int32_t size = 0;

    //onvifLog("onvifServerGetCapabilitiesProcess.\n");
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
    if (response->Capabilities)
    {
        soap_default_tt__Capabilities(soap, response->Capabilities);
        
        response->Capabilities->Analytics = (struct tt__AnalyticsCapabilities*)soap_malloc(soap, sizeof(struct tt__AnalyticsCapabilities));
        if (response->Capabilities->Analytics)
        {
            soap_default_tt__AnalyticsCapabilities(soap, response->Capabilities->Analytics);
            response->Capabilities->Analytics->AnalyticsModuleSupport = xsd__boolean__true_;
            response->Capabilities->Analytics->RuleSupport = xsd__boolean__true_;
            response->Capabilities->Analytics->XAddr = (char *) soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
            if (response->Capabilities->Analytics->XAddr)
            {
                uStrSafeCopy(response->Capabilities->Analytics->XAddr, ONVIF_INFO_LENGTH, probeInfo.analyticsAddr);
            }
        }

        response->Capabilities->Device = (struct tt__DeviceCapabilities *)soap_malloc(soap, sizeof(struct tt__DeviceCapabilities));
        if (response->Capabilities->Device)
        {
            soap_default_tt__DeviceCapabilities(soap, response->Capabilities->Device);
            response->Capabilities->Device->XAddr = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
            if (response->Capabilities->Device->XAddr)
            {
                uStrSafeCopy(response->Capabilities->Device->XAddr, ONVIF_INFO_LENGTH, probeInfo.deviceAddr);
            }

            response->Capabilities->Device->Network = (struct tt__NetworkCapabilities *)soap_malloc(soap, sizeof(struct tt__NetworkCapabilities));
            if (response->Capabilities->Device->Network)
            {
                response->Capabilities->Device->Network->IPFilter = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->Device->Network->IPFilter)
                {
                    *(response->Capabilities->Device->Network->IPFilter) = xsd__boolean__true_;
                }
                response->Capabilities->Device->Network->ZeroConfiguration = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->Device->Network->ZeroConfiguration)
                {
                    *(response->Capabilities->Device->Network->ZeroConfiguration) = xsd__boolean__false_;
                }
                response->Capabilities->Device->Network->IPVersion6 = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->Device->Network->IPVersion6)
                {
                    *(response->Capabilities->Device->Network->IPVersion6) = xsd__boolean__true_;
                }
                response->Capabilities->Device->Network->DynDNS = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->Device->Network->DynDNS)
                {
                    *(response->Capabilities->Device->Network->DynDNS) = xsd__boolean__true_;
                }
                response->Capabilities->Device->Network->Extension = (struct tt__NetworkCapabilitiesExtension *)soap_malloc(soap, sizeof(struct tt__NetworkCapabilitiesExtension));
                if (response->Capabilities->Device->Network->Extension)
                {
                    response->Capabilities->Device->Network->Extension->Dot11Configuration = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                    if (response->Capabilities->Device->Network->Extension->Dot11Configuration)
                    {
                        *(response->Capabilities->Device->Network->Extension->Dot11Configuration) = xsd__boolean__true_;
                    }
                    response->Capabilities->Device->Network->Extension->Extension = NULL;
                }
            }

            response->Capabilities->Device->System = (struct tt__SystemCapabilities *)soap_malloc(soap, sizeof(struct tt__SystemCapabilities));
            if (response->Capabilities->Device->System)
            {
                response->Capabilities->Device->System->DiscoveryResolve = xsd__boolean__false_;
                response->Capabilities->Device->System->DiscoveryBye = xsd__boolean__false_;
                response->Capabilities->Device->System->RemoteDiscovery = xsd__boolean__false_;
                response->Capabilities->Device->System->SystemBackup = xsd__boolean__false_;
                response->Capabilities->Device->System->SystemLogging = xsd__boolean__false_;
                response->Capabilities->Device->System->FirmwareUpgrade = xsd__boolean__false_;
                size = 4;
                response->Capabilities->Device->System->__sizeSupportedVersions = size;
                response->Capabilities->Device->System->SupportedVersions = (struct tt__OnvifVersion *)soap_malloc(soap, (size*sizeof(struct tt__OnvifVersion)));
                if(response->Capabilities->Device->System->SupportedVersions)
                {
                    tempPtr = response->Capabilities->Device->System->SupportedVersions;
                }
            }
            if (tempPtr)
            {
                tempPtr->Major = 2;
                tempPtr->Minor = 40;
                tempPtr++;
            }

            if (tempPtr)
            {
                tempPtr->Major = 2;
                tempPtr->Minor = 20;
                tempPtr++;
            }

            if (tempPtr)
            {
                tempPtr->Major = 2;
                tempPtr->Minor = 10;
                tempPtr++;
            }
        }
    }

    if (tempPtr)
    {
        soap_default_tt__Capabilities(soap, response->Capabilities);
        
        response->Capabilities->Analytics = (struct tt__AnalyticsCapabilities*)soap_malloc(soap, sizeof(struct tt__AnalyticsCapabilities));
        if (response->Capabilities->Analytics)
        {
            soap_default_tt__AnalyticsCapabilities(soap, response->Capabilities->Analytics);
            response->Capabilities->Analytics->AnalyticsModuleSupport = xsd__boolean__true_;
            response->Capabilities->Analytics->RuleSupport = xsd__boolean__true_;
            response->Capabilities->Analytics->XAddr = (char *) soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
            if (response->Capabilities->Analytics->XAddr)
            {
                uStrSafeCopy(response->Capabilities->Analytics->XAddr, ONVIF_INFO_LENGTH, probeInfo.analyticsAddr);
            }
        }
        
        response->Capabilities->Device = (struct tt__DeviceCapabilities *)soap_malloc(soap, sizeof(struct tt__DeviceCapabilities));
        if (response->Capabilities->Device)
        {
            soap_default_tt__DeviceCapabilities(soap, response->Capabilities->Device);
            response->Capabilities->Device->XAddr = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
            if (response->Capabilities->Device->XAddr)
            {
                uStrSafeCopy(response->Capabilities->Device->XAddr, ONVIF_INFO_LENGTH, probeInfo.deviceAddr);
            }
        }

        response->Capabilities->Device->Network = (struct tt__NetworkCapabilities *)soap_malloc(soap, sizeof(struct tt__NetworkCapabilities));
        if (response->Capabilities->Device->Network)
        {
            response->Capabilities->Device->Network->IPFilter = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Device->Network->IPFilter)
            {
                *(response->Capabilities->Device->Network->IPFilter) = xsd__boolean__true_;
            }
            response->Capabilities->Device->Network->ZeroConfiguration = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Device->Network->ZeroConfiguration)
            {
                *(response->Capabilities->Device->Network->ZeroConfiguration) = xsd__boolean__true_;
            }
            response->Capabilities->Device->Network->IPVersion6 = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Device->Network->IPVersion6)
            {
                *(response->Capabilities->Device->Network->IPVersion6) = xsd__boolean__true_;
            }
            response->Capabilities->Device->Network->DynDNS = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Device->Network->DynDNS)
            {
                *(response->Capabilities->Device->Network->DynDNS) = xsd__boolean__true_;
            }
            response->Capabilities->Device->Network->Extension = (struct tt__NetworkCapabilitiesExtension *)soap_malloc(soap, sizeof(struct tt__NetworkCapabilitiesExtension));
            if (response->Capabilities->Device->Network->Extension)
            {
                response->Capabilities->Device->Network->Extension->Dot11Configuration = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->Device->Network->Extension->Dot11Configuration)
                {
                    *(response->Capabilities->Device->Network->Extension->Dot11Configuration) = xsd__boolean__true_;
                }
                response->Capabilities->Device->Network->Extension->Extension = NULL;
            }
        }
        
        response->Capabilities->Device->System = (struct tt__SystemCapabilities *)soap_malloc(soap, sizeof(struct tt__SystemCapabilities));
        if (response->Capabilities->Device->System)
        {
            response->Capabilities->Device->System->DiscoveryResolve = xsd__boolean__false_;
            response->Capabilities->Device->System->DiscoveryBye = xsd__boolean__false_;
            response->Capabilities->Device->System->RemoteDiscovery = xsd__boolean__false_;
            response->Capabilities->Device->System->SystemBackup = xsd__boolean__false_;
            response->Capabilities->Device->System->SystemLogging = xsd__boolean__false_;
            response->Capabilities->Device->System->FirmwareUpgrade = xsd__boolean__false_;
            size = 4;
            response->Capabilities->Device->System->__sizeSupportedVersions = size;
            response->Capabilities->Device->System->SupportedVersions = (struct tt__OnvifVersion *)soap_malloc(soap, (size*sizeof(struct tt__OnvifVersion)));
            tempPtr = response->Capabilities->Device->System->SupportedVersions;
            if (tempPtr)
            {
                tempPtr->Major = 2;
                tempPtr->Minor = 40;
            }
            tempPtr++;
            if (tempPtr)
            {
                tempPtr->Major = 2;
                tempPtr->Minor = 20;
            }
            tempPtr++;
            if (tempPtr)
            {
                tempPtr->Major = 2;
                tempPtr->Minor = 10;
            }
            tempPtr++;
            if (tempPtr)
            {
                tempPtr->Major = 2;
                tempPtr->Minor = 0;
            }
            response->Capabilities->Device->System->Extension = NULL;
        }

        response->Capabilities->Device->IO = (struct tt__IOCapabilities *)soap_malloc(soap, sizeof(struct tt__IOCapabilities));
        if (response->Capabilities->Device->IO)
        {
            response->Capabilities->Device->IO->InputConnectors = (int *)soap_malloc(soap, sizeof(int));
            if (response->Capabilities->Device->IO->InputConnectors)
            {
                *(response->Capabilities->Device->IO->InputConnectors) = sysInfoGetInputNums();
            }
            response->Capabilities->Device->IO->RelayOutputs = (int *)soap_malloc(soap, sizeof(int));
            if (response->Capabilities->Device->IO->RelayOutputs)
            {
                *(response->Capabilities->Device->IO->RelayOutputs) = sysInfoGetOutputNums();
            }
            response->Capabilities->Device->IO->Extension = NULL;
        }
        
        response->Capabilities->Device->Security = (struct tt__SecurityCapabilities *)soap_malloc(soap, sizeof(struct tt__SecurityCapabilities));
        if (response->Capabilities->Device->Security)
        {
            response->Capabilities->Device->Security->TLS1_x002e1 = xsd__boolean__true_;
            response->Capabilities->Device->Security->TLS1_x002e2 = xsd__boolean__true_;
            response->Capabilities->Device->Security->OnboardKeyGeneration = xsd__boolean__false_;
            response->Capabilities->Device->Security->AccessPolicyConfig = xsd__boolean__false_;
            response->Capabilities->Device->Security->X_x002e509Token = xsd__boolean__false_;
            response->Capabilities->Device->Security->SAMLToken = xsd__boolean__false_;
            response->Capabilities->Device->Security->KerberosToken = xsd__boolean__false_;
            response->Capabilities->Device->Security->RELToken = xsd__boolean__false_;
            response->Capabilities->Device->Security->Extension = NULL;
            response->Capabilities->Device->Extension = NULL;   
        }

        response->Capabilities->Events = NULL;
        response->Capabilities->Events = (struct tt__EventCapabilities *)soap_malloc(soap, sizeof(struct tt__EventCapabilities));
        if (response->Capabilities->Events)
        {
            soap_default_tt__EventCapabilities(soap, response->Capabilities->Events);
            response->Capabilities->Events->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (response->Capabilities->Events->XAddr)
            {
                uStrSafeCopy(response->Capabilities->Events->XAddr, ONVIF_INFO_LENGTH, probeInfo.eventAddr);
                response->Capabilities->Events->WSSubscriptionPolicySupport = xsd__boolean__true_;                  //订阅管理
                response->Capabilities->Events->WSPullPointSupport = xsd__boolean__true_;
                response->Capabilities->Events->WSPausableSubscriptionManagerInterfaceSupport = xsd__boolean__false_;  //暂停订阅管理
            }
        }
        response->Capabilities->Imaging = NULL;
        //response->Capabilities->Imaging = (struct tt__ImagingCapabilities *)soap_malloc(soap, sizeof(struct tt__ImagingCapabilities));
        //soap_default_tt__ImagingCapabilities(soap, response->Capabilities->Imaging);
        //response->Capabilities->Imaging->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        //uStrSafeCopy(response->Capabilities->Imaging->XAddr, ONVIF_INFO_LENGTH, probeInfo.imagingAddr);
        
        response->Capabilities->Media = (struct tt__MediaCapabilities*)soap_malloc(soap, sizeof(struct tt__MediaCapabilities));
        if (response->Capabilities->Media)
        {
            soap_default_tt__MediaCapabilities(soap, response->Capabilities->Media);
            response->Capabilities->Media->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (response->Capabilities->Media->XAddr)
            {
                uStrSafeCopy(response->Capabilities->Media->XAddr, ONVIF_INFO_LENGTH, probeInfo.mediaAddr);
            }

            response->Capabilities->Media->StreamingCapabilities = (struct tt__RealTimeStreamingCapabilities *)soap_malloc(soap, sizeof(struct tt__RealTimeStreamingCapabilities));
            if (response->Capabilities->Media->StreamingCapabilities)
            {
                response->Capabilities->Media->StreamingCapabilities->RTPMulticast = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->Media->StreamingCapabilities->RTPMulticast)
                {
                    *(response->Capabilities->Media->StreamingCapabilities->RTPMulticast) = xsd__boolean__false_;
                }
                response->Capabilities->Media->StreamingCapabilities->RTP_USCORETCP = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->Media->StreamingCapabilities->RTP_USCORETCP)
                {
                    *(response->Capabilities->Media->StreamingCapabilities->RTP_USCORETCP) = xsd__boolean__true_;
                }
                response->Capabilities->Media->StreamingCapabilities->RTP_USCORERTSP_USCORETCP = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->Media->StreamingCapabilities->RTP_USCORERTSP_USCORETCP)
                {
                    *(response->Capabilities->Media->StreamingCapabilities->RTP_USCORERTSP_USCORETCP) = xsd__boolean__true_;
                }
            }
            response->Capabilities->Media->Extension = NULL;
        }

        response->Capabilities->PTZ = NULL;
        response->Capabilities->PTZ = (struct tt__PTZCapabilities *)soap_malloc(soap, sizeof(struct tt__PTZCapabilities));
        if (response->Capabilities->PTZ)
        {
            soap_default_tt__PTZCapabilities(soap, response->Capabilities->PTZ);
            response->Capabilities->PTZ->XAddr = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (response->Capabilities->PTZ->XAddr)
            {
                uStrSafeCopy(response->Capabilities->PTZ->XAddr, ONVIF_INFO_LENGTH, probeInfo.ptzAddr);
            }
        }
        
        response->Capabilities->Extension = NULL;
    }
    //onvifLog("onvifServerGetCapabilitiesProcess OK.\n");
    return SOAP_OK;
}

STATIC soap_status onvifServerGetHostnameProcess(struct soap *soap, struct _tds__GetHostname *request, struct _tds__GetHostnameResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetHostnameProcess .\n");

    response->HostnameInformation = (struct tt__HostnameInformation *)soap_malloc(soap, sizeof(struct tt__HostnameInformation));
    if (response->HostnameInformation)
    {
        response->HostnameInformation->FromDHCP = xsd__boolean__false_;
        response->HostnameInformation->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->HostnameInformation->Name)
        {
            configItemValueGetWithLen(NET_MODULE_HEAD, "", NET_DOMAIN_NAME, response->HostnameInformation->Name, ONVIF_INFO_LENGTH);
        }
        response->HostnameInformation->Extension = NULL;
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetDNSProcess(struct soap *soap, struct _tds__GetDNS *request, struct _tds__GetDNSResponse *response)
{
    struct tt__IPAddress *tempPtr = NULL;
    char itemValue[64];
    int32_t size = 2;
    
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetDNSProcess .\n");

    response->DNSInformation = (struct tt__DNSInformation *)soap_malloc(soap, sizeof(struct tt__DNSInformation));
    if (response->DNSInformation)
    {
        memset(itemValue, 0, sizeof(itemValue));
        configItemValueGetWithLen(NET_MODULE_HEAD, "", NET_DHCP_AUTO_DNS, itemValue, sizeof(itemValue));
        if (0==atoi(itemValue))
        {
            response->DNSInformation->FromDHCP = xsd__boolean__false_;
            response->DNSInformation->__sizeDNSFromDHCP = 0;
            response->DNSInformation->__sizeSearchDomain = 0;
            response->DNSInformation->__sizeDNSManual = size;
            response->DNSInformation->DNSManual = (struct tt__IPAddress *)soap_malloc(soap, size*sizeof(struct tt__IPAddress));
            tempPtr = response->DNSInformation->DNSManual;
            response->DNSInformation->Extension = NULL;

        }
        else
        {
            response->DNSInformation->FromDHCP = xsd__boolean__true_;
            response->DNSInformation->__sizeDNSManual = 0;
            response->DNSInformation->__sizeSearchDomain = 0;
            response->DNSInformation->__sizeDNSFromDHCP = size;
            response->DNSInformation->DNSFromDHCP = (struct tt__IPAddress *)soap_malloc(soap, size*sizeof(struct tt__IPAddress));
            tempPtr = response->DNSInformation->DNSFromDHCP;
            response->DNSInformation->Extension = NULL;
        }

        if (tempPtr)
        {
            tempPtr->Type = tt__IPType__IPv4;
            tempPtr->IPv4Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_TOKEN_LEN);
            if (tempPtr->IPv4Address)
            {
                nmGetGetPrimerDns(NM_NET_TYPE_NONE, tempPtr->IPv4Address, ONVIF_TOKEN_LEN);
            }
            tempPtr->IPv6Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_TOKEN_LEN);
            if (tempPtr->IPv6Address)
            {
                memset(tempPtr->IPv6Address, 0, ONVIF_TOKEN_LEN);
            }
            tempPtr++;
        }
        if (tempPtr)
        {
            tempPtr->Type = tt__IPType__IPv4;
            tempPtr->IPv4Address = (char *)soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);
            if (tempPtr->IPv4Address)
            {
                nmGetSecondaryDns(NM_NET_TYPE_NONE, tempPtr->IPv4Address, ONVIF_TOKEN_LEN);
            }
            tempPtr->IPv6Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_TOKEN_LEN);
            if (tempPtr->IPv6Address)
            {
                memset(tempPtr->IPv6Address, 0, ONVIF_TOKEN_LEN);
            }
        }
    }
    return SOAP_OK;
}

STATIC soap_status onvifServerGetNTPProcess(struct soap *soap, struct _tds__GetNTP *request, struct _tds__GetNTPResponse *response)
{
    struct tt__NetworkHost *tempPtr = NULL;
    char itemValue[64];
    
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetNTPProcess .\n");

    response->NTPInformation = (struct tt__NTPInformation *)soap_malloc(soap, sizeof(struct tt__NTPInformation));
    if (response->NTPInformation)
    {
        memset(itemValue, 0, sizeof(itemValue));
        configItemValueGetWithLen(NET_MODULE_HEAD, "", NET_DHCP_AUTO_TIME, itemValue, sizeof(itemValue));
        if (0==atoi(itemValue))
        {
            response->NTPInformation->FromDHCP = xsd__boolean__false_;
            response->NTPInformation->__sizeNTPFromDHCP = 0;
            response->NTPInformation->NTPFromDHCP = NULL;
            response->NTPInformation->__sizeNTPManual = 1;
            response->NTPInformation->NTPManual = (struct tt__NetworkHost *)soap_malloc(soap, sizeof(struct tt__NetworkHost));
            tempPtr = response->NTPInformation->NTPManual;
        }
        else
        {
            response->NTPInformation->FromDHCP = xsd__boolean__true_;
            response->NTPInformation->__sizeNTPManual = 0;
            response->NTPInformation->NTPManual = NULL;
            response->NTPInformation->__sizeNTPFromDHCP = 1;
            response->NTPInformation->NTPFromDHCP = (struct tt__NetworkHost *)soap_malloc(soap, sizeof(struct tt__NetworkHost));
            tempPtr = response->NTPInformation->NTPFromDHCP;
        }

        if (tempPtr)
        {
            tempPtr->Type = tt__NetworkHostType__DNS;
            tempPtr->DNSname = (char *)soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);
            if (tempPtr->DNSname)
            {
                configItemValueGetWithLen(CONFIG_PFM_MODULE, CONFIG_PFM_DATE_TIME, CONFIG_PFM_SNTP_SERVER, tempPtr->DNSname, ONVIF_TOKEN_LEN);
            }
            tempPtr->IPv4Address = NULL;
            tempPtr->IPv6Address = NULL;
            tempPtr->Extension = NULL;
        }

        response->NTPInformation->Extension = NULL;
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetNetworkInterfacesProcess(struct soap *soap, struct _tds__GetNetworkInterfaces *request, struct _tds__GetNetworkInterfacesResponse *response)
{
    struct soap *newSoap = NULL;
    onvifInterfaceInfo_t interfaceInfo;
    onvifProbeInfo_t probeInfo;
    int32_t mtu = 1500;

    //onvifLog("onvifServerGetNetworkInterfacesProcess.\n");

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
            if (response->NetworkInterfaces->Info->HwAddress)
            {
                uStrSafeCopy(response->NetworkInterfaces->Info->HwAddress, ONVIF_TOKEN_LEN, interfaceInfo.mac);
            }
            response->NetworkInterfaces->Info->Name = (char *) soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);
            if (response->NetworkInterfaces->Info->Name)
            {
                uStrSafeCopy(response->NetworkInterfaces->Info->Name, ONVIF_TOKEN_LEN, interfaceInfo.name);
            }
            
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
                response->NetworkInterfaces->Link->AdminSettings->Speed = 10;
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
                if (ONVIF_NET_DHCP == interfaceInfo.ipV4.mode)
                {
                    response->NetworkInterfaces->IPv4->Config->__sizeManual = 0;
                    response->NetworkInterfaces->IPv4->Config->FromDHCP = (struct tt__PrefixedIPv4Address *)soap_malloc(soap, sizeof(struct tt__PrefixedIPv4Address));
                    if (response->NetworkInterfaces->IPv4->Config->FromDHCP)
                    {
                        response->NetworkInterfaces->IPv4->Config->FromDHCP->Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                        if (response->NetworkInterfaces->IPv4->Config->FromDHCP->Address)
                        {
                            uStrSafeCopy(response->NetworkInterfaces->IPv4->Config->FromDHCP->Address, ONVIF_INFO_LENGTH, interfaceInfo.ipV4.address);
                        }
                        response->NetworkInterfaces->IPv4->Config->FromDHCP->PrefixLength = interfaceInfo.ipV4.PrefixLength;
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
                        if (response->NetworkInterfaces->IPv4->Config->Manual->Address)
                        {
                            uStrSafeCopy(response->NetworkInterfaces->IPv4->Config->Manual->Address, ONVIF_INFO_LENGTH, interfaceInfo.ipV4.address);
                        }
                        response->NetworkInterfaces->IPv4->Config->Manual->PrefixLength = interfaceInfo.ipV4.PrefixLength;
                    }
                    
                    response->NetworkInterfaces->IPv4->Config->FromDHCP = NULL;

                    response->NetworkInterfaces->IPv4->Config->DHCP = xsd__boolean__false_;
                }
                response->NetworkInterfaces->IPv4->Config->LinkLocal = NULL;
                /*
                response->NetworkInterfaces->IPv4->Config->LinkLocal = (struct tt__PrefixedIPv4Address *)soap_malloc(soap, sizeof(struct tt__PrefixedIPv4Address));
                if (response->NetworkInterfaces->IPv4->Config->LinkLocal)
                {
                    response->NetworkInterfaces->IPv4->Config->LinkLocal->Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    response->NetworkInterfaces->IPv4->Config->LinkLocal->PrefixLength = 0;
                }
                */
            }
        }
#if 0    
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
#endif
    }
    
    return SOAP_OK;

}

STATIC soap_status onvifServerSetNetworkInterfacesProcess(struct soap *soap, struct _tds__SetNetworkInterfaces *request, struct _tds__SetNetworkInterfacesResponse *response)
{
    char value[VSOT_ITEM_NAME_MAX_LEN];
    int ip1 = 0, ip2 = 0, ip3 = 0, ip4 =0;

    if (NULL==request || NULL==soap)
    {
        return SOAP_OK;
    }

    if (NULL == request->NetworkInterface)
    {
        return SOAP_OK;
    }
    
    //onvifLog("onvifSetNetworkInterfaces.\n");

    if (request->NetworkInterface->IPv4 && request->NetworkInterface->IPv4->Enabled
        && xsd__boolean__true_ == *(request->NetworkInterface->IPv4->Enabled))
    {
        configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_TYPE, "0");
        if (request->NetworkInterface->IPv4->DHCP 
            && xsd__boolean__true_ == *(request->NetworkInterface->IPv4->DHCP))
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_DHCP_ENABLED, "1");
            configItemValueSet(NET_MODULE_HEAD, "", NET_PPPOE_ENABLE, "0");
        }
        else if (request->NetworkInterface->IPv4->__sizeManual>0 &&
            request->NetworkInterface->IPv4->Manual && request->NetworkInterface->IPv4->Manual->Address)
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_DHCP_ENABLED, "0");
            configItemValueSet(NET_MODULE_HEAD, "", NET_PPPOE_ENABLE, "0");
            configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_IP, request->NetworkInterface->IPv4->Manual->Address);

            if(request->NetworkInterface->IPv4->Manual->Address)
            {
                memset(value, 0, sizeof(value));
                sscanf(request->NetworkInterface->IPv4->Manual->Address, "%d.%d.%d.%d", &ip1, &ip2, &ip3, &ip4);
                sprintf(value, "%d.%d.%d.1", ip1, ip2, ip3);
                configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_GATEWAY, value);
            }
            memset(value, 0, sizeof(value));
            onvifServerPrefix2Netmask(request->NetworkInterface->IPv4->Manual->PrefixLength, value, sizeof(value));
            configItemValueSet(NET_MODULE_HEAD, "", NET_SUBNET_MASK, value);
        }
    }

    if (request->NetworkInterface->IPv6 && request->NetworkInterface->IPv6->Enabled
        && xsd__boolean__true_ == *(request->NetworkInterface->IPv6->Enabled))
    {
        if (request->NetworkInterface->IPv4 && request->NetworkInterface->IPv4->Enabled \
            && xsd__boolean__true_ == *(request->NetworkInterface->IPv4->Enabled))
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_TYPE, "2");
        }
        else
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_TYPE, "1");
        }
        
        if (request->NetworkInterface->IPv6->DHCP && xsd__boolean__true_ == *(request->NetworkInterface->IPv6->DHCP))
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_IPV6_DHCP_ENABLED, "1");
        }
        else if (request->NetworkInterface->IPv6->__sizeManual>0 && request->NetworkInterface->IPv6->Manual
            && request->NetworkInterface->IPv6->Manual->Address)
        {
            configItemValueSet(NET_MODULE_HEAD, "", NET_IPV6_DHCP_ENABLED, "0");
            configItemValueSet(NET_MODULE_HEAD, "", NET_IPV6_WAN_IP, (char *)request->NetworkInterface->IPv6->Manual->Address);
            memset(value, 0, sizeof(value));
            snprintf(value, sizeof(value), "%d", request->NetworkInterface->IPv6->Manual->PrefixLength);
            configItemValueSet(NET_MODULE_HEAD, "", NET_IPV6_PREFIX, value);
        }
    }

    if (request->NetworkInterface->MTU)
    {
        memset(value, 0, sizeof(value));
        snprintf(value, sizeof(value), "%d", *(request->NetworkInterface->MTU));
        configItemValueSet(NET_MODULE_HEAD, "", NET_MTU_VALUE, value);
    }
    
    //configApplySave();  //不能直接保存 保存后ip地址改变收不到重启的事件
    
    return SOAP_OK;

}

STATIC soap_status onvifServerGetNetworkProtocolsProcess(struct soap *soap, struct _tds__GetNetworkProtocols *request, struct _tds__GetNetworkProtocolsResponse *response)
{
    struct tt__NetworkProtocol *tempPtr = NULL;
    char itemValue[48];
    int32_t port = 0;
    int32_t size = 2;
    
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetNetworkProtocolsProcess .\n");

    response->__sizeNetworkProtocols = size;
    response->NetworkProtocols = (struct tt__NetworkProtocol *)soap_malloc(soap, size*sizeof(struct tt__NetworkProtocol));
    tempPtr = response->NetworkProtocols;
    if (tempPtr)
    {
        if (0 == configItemValueGetInteger(MMI_CONF_TABLE_HEAD, "", MMI_WEB_SERVER_TYPE))
        {
            tempPtr->Name = tt__NetworkProtocolType__HTTP;
            tempPtr->Enabled = xsd__boolean__true_;
            tempPtr->__sizePort = 1;
            tempPtr->Port = (int *)soap_malloc(soap, sizeof(int));
            if (tempPtr->Port)
            {
                memset(itemValue, 0, sizeof(itemValue));
                configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, "", MMI_WEB_PORT, itemValue, sizeof(itemValue));
                *(tempPtr->Port) = atoi(itemValue);
            }
            tempPtr->Extension = NULL;
        }
        else
        {
            tempPtr->Name = tt__NetworkProtocolType__HTTPS;
            tempPtr->Enabled = xsd__boolean__true_;
            tempPtr->__sizePort = 1;
            tempPtr->Port = (int *)soap_malloc(soap, sizeof(int));
            if (tempPtr->Port)
            {
                memset(itemValue, 0, sizeof(itemValue));
                configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, "", MMI_HTTPS_WEB_PORT, itemValue, sizeof(itemValue));
                *(tempPtr->Port) = atoi(itemValue);
            }
            tempPtr->Extension = NULL;
        }
    }

    tempPtr++;
    if (tempPtr)
    {
        tempPtr->Name = tt__NetworkProtocolType__RTSP;
        tempPtr->Enabled = xsd__boolean__true_;
        tempPtr->__sizePort = 1;
        tempPtr->Port = (int *)soap_malloc(soap, sizeof(int));
        if (tempPtr->Port)
        {
            *(tempPtr->Port) = 554;
        }
        tempPtr->Extension = NULL;
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetNetworkDefaultGatewayProcess(struct soap *soap, struct _tds__GetNetworkDefaultGateway *request, struct _tds__GetNetworkDefaultGatewayResponse *response)
{
    char itemValue[48];
    int32_t size = 1;
    
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetNetworkDefaultGatewayProcess .\n");

    response->NetworkGateway = (struct tt__NetworkGateway *)soap_malloc(soap, sizeof(struct tt__NetworkGateway));
    if (response->NetworkGateway)
    {
        size = 1;
        response->NetworkGateway->__sizeIPv4Address = size;
        response->NetworkGateway->IPv4Address = (char **)soap_malloc(soap, sizeof(char*)*size);
        if (response->NetworkGateway->IPv4Address)
        {
            response->NetworkGateway->IPv4Address[0] = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (response->NetworkGateway->IPv4Address[0])
            {
                memset(itemValue, 0, sizeof(itemValue));
                configItemValueGetWithLen(NET_MODULE_HEAD, "", NET_WAN_GATEWAY, itemValue, sizeof(itemValue));
                uStrSafeCopy(response->NetworkGateway->IPv4Address[0], ONVIF_INFO_LENGTH, itemValue);
            }
        }
        response->NetworkGateway->__sizeIPv6Address = 0;
        response->NetworkGateway->IPv6Address = NULL;
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetCertificatesProcess(struct soap *soap, struct _tds__GetCertificates *request, struct _tds__GetCertificatesResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    onvifLog("onvifServerGetCertificatesProcess .\n");

    response->__sizeNvtCertificate = 0;
    
    return SOAP_OK;
}

STATIC soap_status onvifServerSetSynchronizationPointProcess(struct soap *soap, struct _tev__SetSynchronizationPoint *request, struct _tev__SetSynchronizationPointResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }
    
    //onvifLog("onvifSetSynchronizationPointProcess .\n");
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetRulesProcess(struct soap *soap, struct _tan__GetRules *request, struct _tan__GetRulesResponse *response)
{
    if (NULL == soap || NULL == request)
    {
        return SOAP_OK;
    }
    struct _tt__ItemList_SimpleItem *tmpPtr = NULL;

    response->__sizeRule = 1;
    response->Rule = (struct tt__Config *)soap_malloc(soap, sizeof(struct tt__Config));
    if(response->Rule)
    {
        response->Rule->Name = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
        if (response->Rule->Name)
        {
            uStrSafeCopy(response->Rule->Name, ONVIF_INFO_LENGTH, "MyMotionDetectorRule");
        }
        response->Rule->Type = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
        if (response->Rule->Type)
        {
            uStrSafeCopy(response->Rule->Type, ONVIF_INFO_LENGTH, "tt:CellMotionDetector");
        }

        response->Rule->Parameters = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
        if(response->Rule->Parameters)
        {
            response->Rule->Parameters->__sizeElementItem = 0;
            response->Rule->Parameters->ElementItem = NULL;
            response->Rule->Parameters->Extension = NULL;

            response->Rule->Parameters->__sizeSimpleItem = 4;

            response->Rule->Parameters->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem)*4);
            tmpPtr = response->Rule->Parameters->SimpleItem;
            if(tmpPtr)
            {
                tmpPtr->Name = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (tmpPtr->Name)
                {
                    uStrSafeCopy(tmpPtr->Name, ONVIF_INFO_LENGTH, "MinCount");
                }
                tmpPtr->Value = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (tmpPtr->Value)
                {
                    uStrSafeCopy(tmpPtr->Value, ONVIF_INFO_LENGTH, "1");
                }
                tmpPtr ++;
            }

            if(tmpPtr)
            {
                tmpPtr->Name = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (tmpPtr->Name)
                {
                    uStrSafeCopy(tmpPtr->Name, ONVIF_INFO_LENGTH, "AlarmOnDelay");
                }
                tmpPtr->Value = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (tmpPtr->Value)
                {
                    uStrSafeCopy(tmpPtr->Value, ONVIF_INFO_LENGTH, "100");
                }
                tmpPtr ++;
            }


            if(tmpPtr)
            {
                tmpPtr->Name = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (tmpPtr->Name)
                {
                    uStrSafeCopy(tmpPtr->Name, ONVIF_INFO_LENGTH, "AlarmOffDelay");
                }
                tmpPtr->Value = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (tmpPtr->Value)
                {
                    uStrSafeCopy(tmpPtr->Value, ONVIF_INFO_LENGTH, "100");
                }
                tmpPtr ++;
            }

            if(tmpPtr)
            {
                tmpPtr->Name = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (tmpPtr->Name)
                {
                    uStrSafeCopy(tmpPtr->Name, ONVIF_INFO_LENGTH, "ActiveCells");
                }
                tmpPtr->Value = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (tmpPtr->Value)
                {
                    uStrSafeCopy(tmpPtr->Value, ONVIF_INFO_LENGTH, "0P8A8A==");
                }
            }
        }
    }

    return SOAP_OK;
}

STATIC soap_status onvifServerGetAnalyticsModulesProcess(struct soap *soap, struct _tan__GetAnalyticsModules *request, struct _tan__GetAnalyticsModulesResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    response->__sizeAnalyticsModule = 1;
    response->AnalyticsModule = (struct tt__Config *)soap_malloc(soap, sizeof(struct tt__Config));
    if(response->AnalyticsModule)
    {
        response->AnalyticsModule->Name = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
        if (response->AnalyticsModule->Name)
        {
            uStrSafeCopy(response->AnalyticsModule->Name, ONVIF_INFO_LENGTH, "MyMotionDetectorRule");
        }

        response->AnalyticsModule->Type = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
        if (response->AnalyticsModule->Type)
        {
            uStrSafeCopy(response->AnalyticsModule->Type, ONVIF_INFO_LENGTH, "tt:CellMotionDetector");
        }
        
        response->AnalyticsModule->Parameters = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
        if(response->AnalyticsModule->Parameters)
        {
            response->AnalyticsModule->Parameters->__sizeSimpleItem = 1;
            response->AnalyticsModule->Parameters->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
            if(response->AnalyticsModule->Parameters->SimpleItem)
            {
                response->AnalyticsModule->Parameters->SimpleItem->Name = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (response->AnalyticsModule->Parameters->SimpleItem->Name)
                {
                    uStrSafeCopy(response->AnalyticsModule->Parameters->SimpleItem->Name, ONVIF_INFO_LENGTH, "Sensitivity");
                }
                response->AnalyticsModule->Parameters->SimpleItem->Value = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (response->AnalyticsModule->Parameters->SimpleItem->Value)
                {
                    uStrSafeCopy(response->AnalyticsModule->Parameters->SimpleItem->Value, ONVIF_INFO_LENGTH, "52");
                }
            }

            response->AnalyticsModule->Parameters->__sizeElementItem = 1;
            response->AnalyticsModule->Parameters->ElementItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
            if(response->AnalyticsModule->Parameters->ElementItem)
            {
                response->AnalyticsModule->Parameters->ElementItem->Name = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                if (response->AnalyticsModule->Parameters->ElementItem->Name)
                {
                    uStrSafeCopy(response->AnalyticsModule->Parameters->ElementItem->Name, ONVIF_INFO_LENGTH, "Layout");
                }
                response->AnalyticsModule->Parameters->ElementItem->Value = NULL;
            }

            response->AnalyticsModule->Parameters->Extension = NULL;
        }
    }

    //onvifLog("onvifServerGetAnalyticsModulesProcess .\n");

    return SOAP_OK;
}


STATIC soap_status onvifServerGetCertificatesStatusProcess(struct soap *soap, struct _tds__GetCertificatesStatus *request, struct _tds__GetCertificatesStatusResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    onvifLog("onvifServerGetCertificatesStatusProcess .\n");

    response->__sizeCertificateStatus = 0;
    
    return SOAP_OK;
}

/************************************************************************
**函数：onvifServerTevGetServiceCapabilitiesProcess
**功能：获取信息进程
**参数：
**返回：
        0表明成功，非0表明失败
************************************************************************/
STATIC soap_status onvifServerTevPullMessagesProcess(struct soap *soap, struct _tev__PullMessages *request, struct _tev__PullMessagesResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    response->CurrentTime = time(NULL);
    response->TerminationTime = response->CurrentTime + 60;
    response->__sizeNotificationMessage = 1;
    response->wsnt__NotificationMessage = (struct wsnt__NotificationMessageHolderType *)soap_malloc(soap, sizeof(struct wsnt__NotificationMessageHolderType));
    if (response->wsnt__NotificationMessage)
    {
        memset(response->wsnt__NotificationMessage, 0, sizeof(struct wsnt__NotificationMessageHolderType));
        response->wsnt__NotificationMessage->Topic = (struct wsnt__TopicExpressionType *)soap_malloc(soap, sizeof(struct wsnt__TopicExpressionType));
        if(response->wsnt__NotificationMessage->Topic)
        {
            response->wsnt__NotificationMessage->Topic->Dialect = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
            if (response->wsnt__NotificationMessage->Topic->Dialect)
            {
                uStrSafeCopy(response->wsnt__NotificationMessage->Topic->Dialect, ONVIF_INFO_LENGTH, "http://www.onvif.org/ver10/tet/topicExpression/ConcreteSet");
            }

            response->wsnt__NotificationMessage->Topic->__mixed = (char *)soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
            if (response->wsnt__NotificationMessage->Topic->__mixed)
            {
                uStrSafeCopy(response->wsnt__NotificationMessage->Topic->__mixed , ONVIF_INFO_LENGTH, "tns1:RuleEngine/CellMotionDetector/Motion");
            }
        }
        
        {
            response->wsnt__NotificationMessage->Message.tt__Message = (struct _tt__Message *)soap_malloc(soap, sizeof(struct _tt__Message));
            if(response->wsnt__NotificationMessage->Message.tt__Message)
            {
                response->wsnt__NotificationMessage->Message.tt__Message->Data = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                if(response->wsnt__NotificationMessage->Message.tt__Message->Data)
                {
                    response->wsnt__NotificationMessage->Message.tt__Message->Data->ElementItem = (struct _tt__ItemList_ElementItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_ElementItem));
                    if (response->wsnt__NotificationMessage->Message.tt__Message->Data->ElementItem)
                    {
                        response->wsnt__NotificationMessage->Message.tt__Message->Data->ElementItem->Name = (char *) soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                        if (response->wsnt__NotificationMessage->Message.tt__Message->Data->ElementItem->Name)
                        {
                            uStrSafeCopy(response->wsnt__NotificationMessage->Message.tt__Message->Data->ElementItem->Name, ONVIF_INFO_LENGTH, "Motion");
                        }
                    }

                    response->wsnt__NotificationMessage->Message.tt__Message->Data->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                    if (response->wsnt__NotificationMessage->Message.tt__Message->Data->SimpleItem)
                    {
                        response->wsnt__NotificationMessage->Message.tt__Message->Data->SimpleItem->Name = (char *) soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                        if (response->wsnt__NotificationMessage->Message.tt__Message->Data->SimpleItem->Name)
                        {
                            uStrSafeCopy(response->wsnt__NotificationMessage->Message.tt__Message->Data->SimpleItem->Name, ONVIF_INFO_LENGTH, "IsMotion");
                        }
                        response->wsnt__NotificationMessage->Message.tt__Message->Data->SimpleItem->Value = (char *) soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                        if (response->wsnt__NotificationMessage->Message.tt__Message->Data->SimpleItem->Value)
                        {
                            uStrSafeCopy(response->wsnt__NotificationMessage->Message.tt__Message->Data->SimpleItem->Value, ONVIF_INFO_LENGTH, "false");
                        }
                    }
                }

                response->wsnt__NotificationMessage->Message.tt__Message->Source = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                if(response->wsnt__NotificationMessage->Message.tt__Message->Source)
                {
                    response->wsnt__NotificationMessage->Message.tt__Message->Source->ElementItem = (struct _tt__ItemList_ElementItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_ElementItem));
                    if (response->wsnt__NotificationMessage->Message.tt__Message->Source->ElementItem)
                    {
                        response->wsnt__NotificationMessage->Message.tt__Message->Source->ElementItem->Name = (char *) soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                        if (response->wsnt__NotificationMessage->Message.tt__Message->Source->ElementItem->Name)
                        {
                            uStrSafeCopy(response->wsnt__NotificationMessage->Message.tt__Message->Source->ElementItem->Name, ONVIF_INFO_LENGTH, "Motion");
                        }
                    }

                    response->wsnt__NotificationMessage->Message.tt__Message->Source->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                    if (response->wsnt__NotificationMessage->Message.tt__Message->Source->SimpleItem)
                    {
                        response->wsnt__NotificationMessage->Message.tt__Message->Source->SimpleItem->Name = (char *) soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                        if (response->wsnt__NotificationMessage->Message.tt__Message->Source->SimpleItem->Name)
                        {
                            uStrSafeCopy(response->wsnt__NotificationMessage->Message.tt__Message->Source->SimpleItem->Name, ONVIF_INFO_LENGTH, "VideoSourceConfigurationToken");
                        }

                        response->wsnt__NotificationMessage->Message.tt__Message->Source->SimpleItem->Value = (char *) soap_malloc(soap, sizeof(char) *ONVIF_INFO_LENGTH);
                        if (response->wsnt__NotificationMessage->Message.tt__Message->Source->SimpleItem->Value)
                        {
                            uStrSafeCopy(response->wsnt__NotificationMessage->Message.tt__Message->Source->SimpleItem->Value, ONVIF_INFO_LENGTH, "MyMotionDetectorRule");
                        }
                    }
                }


                response->wsnt__NotificationMessage->Message.tt__Message->PropertyOperation = (enum tt__PropertyOperation *)soap_malloc(soap, sizeof(enum tt__PropertyOperation));
                if (response->wsnt__NotificationMessage->Message.tt__Message->PropertyOperation)
                {
                    *(response->wsnt__NotificationMessage->Message.tt__Message->PropertyOperation) = Changed;
                }
                response->wsnt__NotificationMessage->Message.tt__Message->UtcTime = time(NULL) + 28800;
            }
            

        }
        //订阅引用
        //response->wsnt__NotificationMessage->SubscriptionReference;
        //订阅参考
        //response->wsnt__NotificationMessage->ProducerReference;
    }

    onvifLog("onvifServerTevPullMessagesProcess .\n");
    
    return SOAP_OK;
}

STATIC soap_status onvifServerTevGetServiceCapabilitiesProcess(struct soap *soap, struct _tev__GetServiceCapabilities *request, struct _tev__GetServiceCapabilitiesResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    if (!response->Capabilities)
    {
        response->Capabilities = (struct tev__Capabilities *)soap_malloc(soap, sizeof(struct tev__Capabilities));
        if (response->Capabilities)
        {

            response->Capabilities->WSPullPointSupport = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->WSPullPointSupport)
            {
                *(response->Capabilities->WSPullPointSupport) = xsd__boolean__false_;
            }
            
        
    
            response->Capabilities->WSSubscriptionPolicySupport = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->WSSubscriptionPolicySupport)
            {
                *(response->Capabilities->WSSubscriptionPolicySupport) = xsd__boolean__true_;
            }
            
        
    
            response->Capabilities->WSPausableSubscriptionManagerInterfaceSupport = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->WSPausableSubscriptionManagerInterfaceSupport)
            {
                *(response->Capabilities->WSPausableSubscriptionManagerInterfaceSupport) = xsd__boolean__false_;
            }
                
            
            response->Capabilities->MaxNotificationProducers = (int *)soap_malloc(soap, sizeof(int));
            if (response->Capabilities->MaxNotificationProducers)
            {
                *(response->Capabilities->MaxNotificationProducers) = 0;
            }
            response->Capabilities->MaxPullPoints = (int *)soap_malloc(soap, sizeof(int));
            if (response->Capabilities->MaxPullPoints)
            {
                *(response->Capabilities->MaxPullPoints) = 0;
            }
            response->Capabilities->PersistentNotificationStorage = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->PersistentNotificationStorage)
            {
                *(response->Capabilities->PersistentNotificationStorage) = xsd__boolean__false_;
            }

        }
    }
    onvifLog("onvifServerTevGetServiceCapabilitiesProcess .\n");
    
    return SOAP_OK;
}
STATIC soap_status onvifServerTrtGetServiceCapabilitiesProcess(struct soap *soap, struct _trt__GetServiceCapabilities *request, struct _trt__GetServiceCapabilitiesResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }
    
    if (!response->Capabilities)
    {
        response->Capabilities = (struct trt__Capabilities *)soap_malloc(soap, sizeof(struct trt__Capabilities));
        if (response->Capabilities)
        {

            response->Capabilities->ProfileCapabilities = (struct trt__ProfileCapabilities *)soap_malloc(soap, sizeof(struct trt__ProfileCapabilities));
            if (response->Capabilities->ProfileCapabilities)
            {
                response->Capabilities->ProfileCapabilities->MaximumNumberOfProfiles = (int *)soap_malloc(soap, sizeof(int));
                if (response->Capabilities->ProfileCapabilities->MaximumNumberOfProfiles)
                {
                    *(response->Capabilities->ProfileCapabilities->MaximumNumberOfProfiles) = 2;
                }
            }

            response->Capabilities->StreamingCapabilities = (struct trt__StreamingCapabilities *)soap_malloc(soap, sizeof(struct trt__StreamingCapabilities));
            if (response->Capabilities->StreamingCapabilities)
            {
                response->Capabilities->StreamingCapabilities->RTPMulticast = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->StreamingCapabilities->RTPMulticast)
                {
                    *(response->Capabilities->StreamingCapabilities->RTPMulticast) = xsd__boolean__false_;
                }
                

                response->Capabilities->StreamingCapabilities->RTP_USCORETCP = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->StreamingCapabilities->RTP_USCORETCP)
                {
                    *(response->Capabilities->StreamingCapabilities->RTP_USCORETCP) = xsd__boolean__true_;
                }
                
                response->Capabilities->StreamingCapabilities->RTP_USCORERTSP_USCORETCP = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->StreamingCapabilities->RTP_USCORERTSP_USCORETCP)
                {
                    *(response->Capabilities->StreamingCapabilities->RTP_USCORERTSP_USCORETCP) = xsd__boolean__true_;
                }
                
                response->Capabilities->StreamingCapabilities->NonAggregateControl = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
                if (response->Capabilities->StreamingCapabilities->NonAggregateControl)
                {
                    *(response->Capabilities->StreamingCapabilities->NonAggregateControl) = xsd__boolean__false_;
                }
                
                response->Capabilities->StreamingCapabilities->NoRTSPStreaming = NULL;

            }

            response->Capabilities->SnapshotUri = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->SnapshotUri)
            {
                *(response->Capabilities->SnapshotUri) = xsd__boolean__true_;
            }
            response->Capabilities->Rotation = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->Rotation)
            {
                *(response->Capabilities->Rotation) = xsd__boolean__true_;
            }
            response->Capabilities->VideoSourceMode = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->VideoSourceMode)
            {
                *(response->Capabilities->VideoSourceMode) = xsd__boolean__true_;
            }
            response->Capabilities->OSD = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->OSD)
            {
                *(response->Capabilities->OSD) = xsd__boolean__false_;
            }
            response->Capabilities->TemporaryOSDText = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->TemporaryOSDText)
            {
                *(response->Capabilities->TemporaryOSDText) = xsd__boolean__false_;
            }
            response->Capabilities->EXICompression = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Capabilities->EXICompression)
            {
                *(response->Capabilities->EXICompression) = xsd__boolean__false_;
            }

        }
    }
    onvifLog("onvifServerTrtGetServiceCapabilitiesProcess .\n");
    
    return SOAP_OK;
}
/************************************************************************
**函数：onvifServerTevCreatePullPointSubscriptionProcess
**功能：使用Pull-Point方式订阅事件
**参数：
**返回：
        0表明成功，非0表明失败
************************************************************************/
STATIC soap_status onvifServerTevCreatePullPointSubscriptionProcess(struct soap *soap, struct _tev__CreatePullPointSubscription *request, struct _tev__CreatePullPointSubscriptionResponse *response)
{
    char strIp[64];
    char ipStr[ONVIF_UUID_LEN] = {0};
    struct in_addr addr;
    
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    memset(strIp, 0, sizeof(strIp));
    memset(ipStr, 0, sizeof(ipStr));
    memset(&addr, 0, sizeof(struct in_addr));

    addr.s_addr = nmGetActiveNonVirtualIp(NULL);
    inet_ntoa_b(addr, strIp);
    
    response->SubscriptionReference.Address = (char *)soap_malloc(soap, sizeof(char) * 128);
    snprintf(ipStr, sizeof(ipStr), "http://%s:%d/onvif/device_service/Event_12345678", strIp, ONVIF_SERVER_PORT);
    if (response->SubscriptionReference.Address)
    {
        uStrSafeCopy(response->SubscriptionReference.Address, 128, ipStr);
    }
    response->wsnt__CurrentTime = time(NULL);
    response->wsnt__TerminationTime = response->wsnt__CurrentTime + 115200;

    onvifLog("onvifServerTevCreatePullPointSubscriptionProcess .\n");
    
    return SOAP_OK;
}

/************************************************************************
**函数：onvifServerTevGetEventPropertiesProcess
**功能：事件属性进程
**参数：
**返回：
        0表明成功，非0表明失败
************************************************************************/
STATIC soap_status onvifServerTevGetEventPropertiesProcess(struct soap *soap, struct _tev__GetEventProperties *request, struct _tev__GetEventPropertiesResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    response->__sizeTopicNamespaceLocation = 1;
    response->wsnt__FixedTopicSet = xsd__boolean__true_;

    response->TopicNamespaceLocation = (char **)soap_malloc(soap, sizeof(char*)*1);
    if (response->TopicNamespaceLocation )
    {
        response->TopicNamespaceLocation[0] = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->TopicNamespaceLocation[0])
        {
            uStrSafeCopy(response->TopicNamespaceLocation[0], ONVIF_INFO_LENGTH, "http://www.onvif.org/onvif/ver10/topics/topicns.xml");
        }
    }

    response->__sizeTopicExpressionDialect = 2;
    response->wsnt__TopicExpressionDialect = (char **)soap_malloc(soap, sizeof(char*)*2);
    if (response->wsnt__TopicExpressionDialect)
    {
        response->wsnt__TopicExpressionDialect[0] = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->wsnt__TopicExpressionDialect[0])
        {
            uStrSafeCopy(response->wsnt__TopicExpressionDialect[0], ONVIF_INFO_LENGTH, "http://www.onvif.org/ver10/tev/topicExpression/ConcreteSet");
        }
        
        response->wsnt__TopicExpressionDialect[1] = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->wsnt__TopicExpressionDialect[1])
        {
            uStrSafeCopy(response->wsnt__TopicExpressionDialect[1], ONVIF_INFO_LENGTH, "http://docs.oasis-open.org/wsn/t-1/TopicExpression/Concrete");
        }
    }
    
    response->__sizeMessageContentFilterDialect = 1;
    response->MessageContentFilterDialect = (char **)soap_malloc(soap, sizeof(char*)*1);
    if (response->MessageContentFilterDialect)
    {
        response->MessageContentFilterDialect[0] = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->MessageContentFilterDialect[0])
        {
            uStrSafeCopy(response->MessageContentFilterDialect[0], ONVIF_INFO_LENGTH, "http://www.onvif.org/ver10/tev/messageContentFilter/ItemFilter");
        }
    }
    
    response->__sizeMessageContentSchemaLocation = 1;
    response->MessageContentSchemaLocation = (char **)soap_malloc(soap, sizeof(char*)*1);
    if (response->MessageContentSchemaLocation)
    {
        response->MessageContentSchemaLocation[0] = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->MessageContentSchemaLocation[0])
        {
            uStrSafeCopy(response->MessageContentSchemaLocation[0], ONVIF_INFO_LENGTH, "http://www.onvif.org/onvif/ver10/schema/onvif.xsd");
        }
    }

    response->wstop__TopicSet = (struct wstop__TopicSetType *)soap_malloc(soap, sizeof(struct wstop__TopicSetType));
    if(response->wstop__TopicSet)
    {
        response->wstop__TopicSet->documentation = (struct wstop__Documentation *)soap_malloc(soap, sizeof(struct wstop__Documentation));
        if(response->wstop__TopicSet->documentation)
        {        
            response->wstop__TopicSet->documentation->__mixed = (char *) soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (response->wstop__TopicSet->documentation->__mixed )
            {
                uStrSafeCopy(response->wstop__TopicSet->documentation->__mixed, ONVIF_INFO_LENGTH, "Event");
            }
        }
        
        response->wstop__TopicSet->__anyAttribute = (char *)soap_malloc(soap, sizeof(char)*ONVIF_TOPIC_INFO_LENGTH);
        if(response->wstop__TopicSet->__anyAttribute)
        {
            uStrSafeCopy(response->wstop__TopicSet->__anyAttribute, ONVIF_TOPIC_INFO_LENGTH,"<tns1:RuleEngine wstop:topic=\"false\"><CellMotionDetector wstop:topic=\"false\"><Motion wstop:topic=\"true\"><tt:MessageDescription IsProperty=\"true\"><tt:Source><tt:SimpleItemDescription Name=\"VideoSourceConfigurationToken\" Type=\"tt:ReferenceToken\"/><tt:SimpleItemDescription Name=\"VideoAnalyticsConfigurationToken\" Type=\"tt:ReferenceToken\"/><tt:SimpleItemDescription Name=\"Rule\" Type=\"xs:string\"/></tt:Source><tt:Data><tt:SimpleItemDescription Name=\"IsMotion\" Type=\"xs:boolean\"/></tt:Data></tt:MessageDescription></Motion></CellMotionDetector></tns1:RuleEngine>");
        }

        //response->wstop__TopicSet->__size = 1;
        //response->wstop__TopicSet->__any = (char *)soap_malloc(soap, sizeof(char)*ONVIF_TOPIC_INFO_LENGTH);
        //uStrSafeCopy(response->wstop__TopicSet->__any, ONVIF_TOPIC_INFO_LENGTH, "<tns1:RuleEngine><CellMotionDetector><Motion wstop:topic='true'><tt:MessageDescription IsProperty='true'><tt:Source><tt:SimpleItemDescription Name='VideoSourceConfigurationToken' Type='tt:ReferenceToken'/><tt:SimpleItemDescription Name='VideoAnalyticsConfigurationToken' Type='tt:ReferenceToken'/><tt:SimpleItemDescription Name='Rule' Type='xs:string'/></tt:Source><tt:Data><tt:SimpleItemDescription Name='IsMotion' Type='xs:boolean'/></tt:Data></tt:MessageDescription></Motion></CellMotionDetector><TamperDetector><Tamper wstop:topic='true'><tt:MessageDescription IsProperty='true'><tt:Source><tt:SimpleItemDescription Name='VideoSourceConfigurationToken' Type='tt:ReferenceToken'/><tt:SimpleItemDescription Name='TamperWindowIndex' Type='xs:string'/></tt:Source><tt:Data><tt:SimpleItemDescription Name='IsTamper' Type='xs:string'/></tt:Data></tt:MessageDescription></Tamper></TamperDetector></tns1:RuleEngine>");
    }

    onvifLog("onvifServerTevGetEventPropertiesProcess .\n");
    
    return SOAP_OK;
}

/************************************************************************
**函数：onvifServerGetRelayProcess
**功能：relay  属性获取进程
**参数：
**返回：
        0表明成功，非0表明失败
************************************************************************/
STATIC soap_status onvifServerGetRelayProcess(struct soap *soap, struct _tds__GetRelayOutputs *request, struct _tds__GetRelayOutputsResponse *response)
{
    int i = 0;
    int32_t value = 0;
    char relayName[ONVIF_TOKEN_LEN];
    char delayTime[ONVIF_TOKEN_LEN];
    char itemName[VSOT_ITEM_NAME_MAX_LEN];
    struct tt__RelayOutput *relay = NULL;

    if (NULL == soap || NULL == request)
    {
        return SOAP_OK;
    }

    if(response)
    {
        response->__sizeRelayOutputs = sysInfoGetOutputNums(); 
        response->RelayOutputs = (struct tt__RelayOutput *)soap_malloc(soap, sizeof(struct tt__RelayOutput)*sysInfoGetOutputNums());
        relay = response->RelayOutputs;

        for(i = 0; i < response->__sizeRelayOutputs; i++)
        {
            relay += i; 
            if(relay)
            {
                relay->token =(char *)soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);
                if (relay->token)
                {
                    memset(relayName,0,sizeof(relayName));
                    snprintf(relayName, sizeof(relayName), "RELAY_%d", i+1);
                    uStrSafeCopy(relay->token, ONVIF_TOKEN_LEN, relayName);
                }
                relay->Properties = (struct tt__RelayOutputSettings *)soap_malloc(soap, sizeof(struct tt__RelayOutputSettings));
                if(relay->Properties)
                {
                    relay->Properties->DelayTime =(char *)soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);

                    memset(delayTime,0,sizeof(delayTime));
                    memset(itemName, 0, sizeof(itemName));
                    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, i+1, CONFIG_VSOT_OUTPUT_DURATION);
                    value = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
                    if(0 == i)
                    {
                        snprintf(delayTime, sizeof(delayTime), "PT%dS", value);
                    }
                    else if(1 == i)
                    {
                        snprintf(delayTime, sizeof(delayTime), "PT%dS", value);
                    }
                    else
                    {
                        snprintf(delayTime, sizeof(delayTime), "PT0S");
                    }
                    if (relay->Properties->DelayTime)
                    {
                        uStrSafeCopy(relay->Properties->DelayTime, ONVIF_TOKEN_LEN, delayTime);
                    }

                    relay->Properties->Mode =  0;
 
                    memset(itemName, 0, sizeof(itemName));
                    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, i+1, CONFIG_VSOT_OUTPUT_STATE);
                    value = configItemValueGetInteger(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName);
                    relay->Properties->IdleState = value;
                }
            }

        }
    }
    
    return SOAP_OK;
}

STATIC int onvifServerGetRelayIndexByToken(char *relayOutputToken)
{    
    char *ptr = NULL;
    int index = 0;

    if(relayOutputToken)
    {
        ptr = uStrCaseStr(relayOutputToken, "RELAY_");
        if(ptr && strlen(ptr) > strlen("RELAY_"))
        {
            ptr += strlen("RELAY_");
            index = atoi(ptr);
        }
        else
        {
            return ERROR;
        }
    }
    return index;
}


/************************************************************************
**函数：onvifServerSetRelayProcess
**功能：relay  set
**参数：
**返回：
        0表明成功，非0表明失败
************************************************************************/
STATIC soap_status onvifServerSetRelayProcess(struct soap *soap, struct _tds__SetRelayOutputSettings *request, struct _tds__SetRelayOutputSettingsResponse *response)
{
    char itemName[VSOT_ITEM_NAME_MAX_LEN];    
    char value[16];    
    int32_t relayOutputIndex = 0;
    int32_t relayOutputDelayTime = 0;
    
    if (NULL == soap || NULL == request)
    {
        return SOAP_OK;
    }
    
    sscanf(request->Properties->DelayTime,"PT%dS", &relayOutputDelayTime);
    relayOutputIndex = onvifServerGetRelayIndexByToken(request->RelayOutputToken);

    memset(value, 0, sizeof(value));
    memset(itemName, 0, sizeof(itemName));
    snprintf(value, sizeof(value), "%d", request->Properties->IdleState);
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, relayOutputIndex, CONFIG_VSOT_OUTPUT_STATE);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName, value);
    
    memset(value, 0, sizeof(value));
    memset(itemName, 0, sizeof(itemName));
    snprintf(value, sizeof(value), "%d",relayOutputDelayTime);
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, relayOutputIndex, CONFIG_VSOT_OUTPUT_DURATION);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName,value);

    /*
    //单双稳态处理
    memset(value, 0, sizeof(value));
    memset(itemName, 0, sizeof(itemName));
    snprintf(value, sizeof(value), "%d",request->Properties->Mode);
    snprintf(itemName, sizeof(itemName), "%s%d %s", CONFIG_VSOT_OUTPUT_PREFIX, relayOutputIndex, CONFIG_VSOT_OUTPUT_MODE);
    configItemValueSet(CONFIG_VSOT_SECURITY_MODULE, CONFIG_VSOT_OUTPUT_LIST, itemName,value);
    */
    configApplySave();

    return SOAP_OK;
}


/************************************************************************
**函数：onvifServerSetRelayProcess
**功能：relay  set
**参数：
**返回：
        0表明成功，非0表明失败
************************************************************************/
STATIC soap_status onvifServerSetRelayStatusProcess(struct soap *soap, struct _tds__SetRelayOutputState *request, struct _tds__SetRelayOutputStateResponse *response)
{
    int32_t relayOutputIndex = 0;
    onvifRelayStatusInfo_t info;

    if (NULL == soap || NULL == request)
    {
        return SOAP_OK;
    }

    relayOutputIndex = onvifServerGetRelayIndexByToken(request->RelayOutputToken);

    memset(&info, 0, sizeof(onvifRelayStatusInfo_t));
    
    info.relayIndex = relayOutputIndex;
    info.relayStatus = request->LogicalState;
    
    if(request->LogicalState)
    {
        uEventRaise("IM_EVENT_ONVIF_EVENT", &info, sizeof(onvifRelayStatusInfo_t));
    }
    else
    {
        uEventRaise("IM_EVENT_ONVIF_EVENT", &info, sizeof(onvifRelayStatusInfo_t));
    }

    return SOAP_OK;
}


STATIC soap_status onvifServerTevRenewProcess(struct soap *soap, struct _wsnt__Renew *wsnt__Renew, struct _wsnt__RenewResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    response->CurrentTime = NULL;
    response->TerminationTime = time(NULL)+60;

    onvifLog("onvifServerTevRenewProcess .\n");
    
    return SOAP_OK;
}

STATIC soap_status onvifServerTevUnsubscribeProcess(struct soap *soap, struct _wsnt__Unsubscribe *wsnt__Unsubscribe, struct _wsnt__UnsubscribeResponse *response)
{
    if(gOnvifClientInfo.clientAddr)
    {
        uFree(gOnvifClientInfo.clientAddr);
        gOnvifClientInfo.clientAddr = NULL;
    }

    onvifLog("onvifServerTevUnsubscribeProcess .\n");
    
    return SOAP_OK;
}

STATIC soap_status onvifServerTevSubscribeProcess(struct soap *soap, struct _wsnt__Subscribe *wsnt__Subscribe, struct _wsnt__SubscribeResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    char strIp[64];
    char value[16];    
    char ipStr[ONVIF_UUID_LEN] = {0};
    struct in_addr addr;
    
    memset(value, 0, sizeof(value));
    memset(strIp, 0, sizeof(strIp));
    memset(ipStr, 0, sizeof(ipStr));
    memset(&addr, 0, sizeof(struct in_addr));

    addr.s_addr = nmGetActiveNonVirtualIp(NULL);
    inet_ntoa_b(addr, strIp);
    
    snprintf(value, sizeof(value), "%d", time(NULL));
    response->CurrentTime =  (time_t *)soap_malloc(soap, sizeof(time_t));
    if (response->CurrentTime)
    {
        uStrSafeCopy(response->CurrentTime, sizeof(time_t), value);
    }
    
    response->TerminationTime = (time_t *)soap_malloc(soap, sizeof(time_t));
    memset(value, 0, sizeof(value));
    snprintf(value, sizeof(value), "%d", time(NULL)+115200);
    if (response->TerminationTime)
    {
        uStrSafeCopy(response->TerminationTime, sizeof(time_t), value);
    }
    
    response->SubscriptionReference.Address = (char *)soap_malloc(soap, sizeof(char) * ONVIF_INFO_LENGTH);
    snprintf(ipStr, sizeof(ipStr), "http://%s:%d/onvif/device_service/Event_12345678", strIp, ONVIF_SERVER_PORT);
    if (response->SubscriptionReference.Address)
    {
        uStrSafeCopy(response->SubscriptionReference.Address, ONVIF_INFO_LENGTH, ipStr);
    }

    if(wsnt__Subscribe->ConsumerReference.Address)
    {
        if (soap->header)
        {
            /*if (soap->header->wsa__To)
            {
                 SOAP_FREE(soap, soap->header->wsa__To);
                 soap->header->wsa__To = NULL;
            }*/
            
            soap->header->wsa__To = (char*)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if(soap->header->wsa__To)
            {                
                uStrSafeCopy(soap->header->wsa__To, ONVIF_INFO_LENGTH, wsnt__Subscribe->ConsumerReference.Address);
            }

            if(NULL == gOnvifClientInfo.clientAddr)
            {
                if(wsnt__Subscribe->ConsumerReference.Address)
                {
                     gOnvifClientInfo.clientAddr = uStrGetCopy(wsnt__Subscribe->ConsumerReference.Address);
                
                     uTimerAddSec((void*)onvifServerBaseEventInitSendPorcess, NULL, 2);
                }
            }
            else
            {
                if(wsnt__Subscribe->ConsumerReference.Address)
                {
                    if(0 != strcmp(gOnvifClientInfo.clientAddr, wsnt__Subscribe->ConsumerReference.Address))
                    {
                        if(gOnvifClientInfo.clientAddr)
                        {
                            uFree(gOnvifClientInfo.clientAddr);
                            gOnvifClientInfo.clientAddr = NULL;
                        }
                        gOnvifClientInfo.clientAddr = uStrGetCopy(wsnt__Subscribe->ConsumerReference.Address);
                    
                        uTimerAddSec((void*)onvifServerBaseEventInitSendPorcess, NULL, 2);
                    }
                }
            }
        }
    }
    else
    {
        if(gOnvifClientInfo.clientAddr)
        {
            uFree(gOnvifClientInfo.clientAddr);
            gOnvifClientInfo.clientAddr = NULL;
        }
    }

    onvifLog("onvifServerTevSubscribeProcess .\n");
    
    return SOAP_OK;
}

STATIC soap_status onvifServerTevGetCurrentMessageProcess(struct soap *soap, struct _wsnt__GetCurrentMessage *wsnt__GetCurrentMessage, struct _wsnt__GetCurrentMessageResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    onvifLog("onvifServerTevGetCurrentMessageProcess .\n");
    
    return SOAP_OK;
}

STATIC soap_status onvifServerTevNotifyProcess(struct soap *soap, struct _wsnt__Notify *wsnt__Notify)
{
    onvifLog("onvifServerTevNotifyProcess .\n");

    return SOAP_OK;
}

STATIC soap_status onvifServerTevGetMessagesProcess(struct soap *soap, struct _wsnt__GetMessages *wsnt__GetMessages, struct _wsnt__GetMessagesResponse *response)
{
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    onvifLog("onvifServerTevGetMessagesProcess .\n");
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetVideoSourcesProcess(struct soap *soap, struct _trt__GetVideoSources *request, struct _trt__GetVideoSourcesResponse *response)
{
    struct tt__VideoSource *tempPtr = NULL;
    int32_t size = 1;
    
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetVideoSourcesProcess .\n");

    response->__sizeVideoSources = size;
    response->VideoSources = (struct tt__VideoSource *)soap_malloc(soap, (sizeof(struct tt__VideoSource)*size));
    tempPtr = response->VideoSources;
    if (tempPtr)
    {
        tempPtr->token = (char *)soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);
        if (tempPtr->token)
        {
            snprintf(tempPtr->token, ONVIF_TOKEN_LEN, "%s%d", ONVIF_VIDEO_SOURCE_TOKEN, 1);
        }
        tempPtr->Framerate = 25;
        tempPtr->Resolution = (struct tt__VideoResolution *)soap_malloc(soap, sizeof(struct tt__VideoResolution));
        if (tempPtr->Resolution)
        {
            tempPtr->Resolution->Height = 720;
            tempPtr->Resolution->Width = 1280;
        }
        tempPtr->Imaging = (struct tt__ImagingSettings *)soap_malloc(soap, sizeof(struct tt__ImagingSettings));
        if (tempPtr->Imaging)
        {
            tempPtr->Imaging->BacklightCompensation = (struct tt__BacklightCompensation *)soap_malloc(soap, sizeof(struct tt__BacklightCompensation));
            if (tempPtr->Imaging->BacklightCompensation)
            {
                tempPtr->Imaging->BacklightCompensation->Mode = tt__BacklightCompensationMode__OFF;
                tempPtr->Imaging->BacklightCompensation->Level = 0;
            }
            
            tempPtr->Imaging->Brightness = (float *)soap_malloc(soap, sizeof(float));
            if (tempPtr->Imaging->Brightness)
            {
                *(tempPtr->Imaging->Brightness) = 50;
            }
            tempPtr->Imaging->ColorSaturation = (float *)soap_malloc(soap, sizeof(float));
            if (tempPtr->Imaging->ColorSaturation)
            {
                *(tempPtr->Imaging->ColorSaturation) = 50;
            }
            tempPtr->Imaging->Contrast = (float *)soap_malloc(soap, sizeof(float));
            if (tempPtr->Imaging->Contrast)
            {
                *(tempPtr->Imaging->Contrast) = 50;
            }
            tempPtr->Imaging->Exposure = (struct tt__Exposure *)soap_malloc(soap, sizeof(struct tt__Exposure));
            if (tempPtr->Imaging->Exposure)
            {
                tempPtr->Imaging->Exposure->Mode = tt__ExposureMode__AUTO;
                tempPtr->Imaging->Exposure->Priority = tt__ExposurePriority__LowNoise;
                tempPtr->Imaging->Exposure->Window = (struct tt__Rectangle *)soap_malloc(soap, sizeof(struct tt__Rectangle));
                if (tempPtr->Imaging->Exposure->Window)
                {
                    tempPtr->Imaging->Exposure->Window->bottom = (float *)soap_malloc(soap, sizeof(float));
                    if (tempPtr->Imaging->Exposure->Window->bottom)
                    {
                        *(tempPtr->Imaging->Exposure->Window->bottom) = 0;
                    }
                    tempPtr->Imaging->Exposure->Window->top = (float *)soap_malloc(soap, sizeof(float));
                    if (tempPtr->Imaging->Exposure->Window->top)
                    {
                        *(tempPtr->Imaging->Exposure->Window->top) = 0;
                    }
                    tempPtr->Imaging->Exposure->Window->right = (float *)soap_malloc(soap, sizeof(float));
                    if (tempPtr->Imaging->Exposure->Window->right)
                    {
                        *(tempPtr->Imaging->Exposure->Window->right) = 0;
                    }
                    tempPtr->Imaging->Exposure->Window->left = (float *)soap_malloc(soap, sizeof(float));
                    if (tempPtr->Imaging->Exposure->Window->left)
                    {
                        *(tempPtr->Imaging->Exposure->Window->left) = 0;
                    }
                }
                tempPtr->Imaging->Exposure->MinExposureTime = 10;
                tempPtr->Imaging->Exposure->MaxExposureTime = 40000;
                tempPtr->Imaging->Exposure->MinGain = 0;
                tempPtr->Imaging->Exposure->MaxGain = 100;
                tempPtr->Imaging->Exposure->MinIris = 0;
                tempPtr->Imaging->Exposure->MaxIris = 0;
                tempPtr->Imaging->Exposure->ExposureTime = 40000;
                tempPtr->Imaging->Exposure->Gain = 100;
                tempPtr->Imaging->Exposure->Iris = 0;
            }
            tempPtr->Imaging->Focus = (struct tt__FocusConfiguration *)soap_malloc(soap, sizeof(struct tt__FocusConfiguration));
            if (tempPtr->Imaging->Focus)
            {
                tempPtr->Imaging->Focus->AutoFocusMode = tt__AutoFocusMode__AUTO;
                tempPtr->Imaging->Focus->DefaultSpeed = 0;
                tempPtr->Imaging->Focus->NearLimit = 0;
                tempPtr->Imaging->Focus->FarLimit = 0;
            }
            tempPtr->Imaging->IrCutFilter = (enum tt__IrCutFilterMode *)soap_malloc(soap, sizeof(enum tt__IrCutFilterMode));
            if (tempPtr->Imaging->IrCutFilter)
            {
                *(tempPtr->Imaging->IrCutFilter) = tt__IrCutFilterMode__ON;
            }
            tempPtr->Imaging->Sharpness = (float *)soap_malloc(soap, sizeof(float));
            if (tempPtr->Imaging->Sharpness)
            {
                *(tempPtr->Imaging->Sharpness) = 50;
            }
            tempPtr->Imaging->WideDynamicRange = (struct tt__WideDynamicRange *)soap_malloc(soap, sizeof(struct tt__WideDynamicRange));
            if (tempPtr->Imaging->WideDynamicRange)
            {
                tempPtr->Imaging->WideDynamicRange->Mode = tt__WideDynamicMode__OFF;
                tempPtr->Imaging->WideDynamicRange->Level = 0;
            }
            tempPtr->Imaging->WhiteBalance = (struct tt__WhiteBalance *)soap_malloc(soap, sizeof(struct tt__WhiteBalance));
            if (tempPtr->Imaging->WhiteBalance)
            {
                tempPtr->Imaging->WhiteBalance->Mode = tt__WhiteBalanceMode__AUTO;
                tempPtr->Imaging->WhiteBalance->CrGain = 0;
                tempPtr->Imaging->WhiteBalance->CbGain = 0;
            }
            tempPtr->Imaging->Extension = NULL; 
        }
        tempPtr->Extension = NULL;
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerCreateProfileProcess(struct soap *soap, struct _trt__CreateProfile *request, struct _trt__CreateProfileResponse *response)
{
    if (NULL==response || NULL==request || NULL==soap)
    {
        return SOAP_OK;
    }

    response->Profile = (struct tt__Profile *)soap_malloc(soap, (sizeof(struct tt__Profile)));
    if (response->Profile)
    {
        response->Profile->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->Profile->Name)
        {
            uStrSafeCopy(response->Profile->Name, ONVIF_INFO_LENGTH, request->Name);
        }
        response->Profile->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->Profile->token)
        {
            uStrSafeCopy(response->Profile->token, ONVIF_INFO_LENGTH, request->Token);
        }
        response->Profile->VideoSourceConfiguration = NULL;
        response->Profile->AudioSourceConfiguration = NULL;
        response->Profile->VideoEncoderConfiguration = NULL;
        response->Profile->AudioEncoderConfiguration = NULL;
        response->Profile->VideoAnalyticsConfiguration = NULL;
        response->Profile->PTZConfiguration = NULL;
        response->Profile->MetadataConfiguration = NULL;
        response->Profile->Extension = NULL;
        response->Profile->fixed = NULL;
    }
    return SOAP_OK;
}

STATIC status_t onvifServerGetVideoEncoderProfile(int32_t index, onvifVideoEncoderInfo_t *videoEncoder)
{
    mmVideoResolution_e resolution = MM_VIDEO_RESOLUTION_VGA;
    mmVideoSize_t vSize;
    int32_t enableOnvifRotaion = 0;

    enableOnvifRotaion = imOnvifEnableOnvifRotaion();
    if (0 > enableOnvifRotaion)
    {
        enableOnvifRotaion = 0;
        onvifLog("onvif video rotaion config get error!\n");
    }
    snprintf(videoEncoder->token, sizeof(videoEncoder->token), "VideoEncoderToken_%d", index+1);
    snprintf(videoEncoder->name, sizeof(videoEncoder->name), "VideoEncoder_%d", index+1);
    videoEncoder->encoding = onvifVideoStreamCodecGet(index);
    resolution = onvifVideoStreamResolutionGet(index);
    memset(&vSize, 0, sizeof(mmVideoSize_t));
    onvifConvertResolutionToVsize(resolution, &vSize);
    if (1 == enableOnvifRotaion)
    {
        videoEncoder->resolutionHeight = vSize.width;
        videoEncoder->resolutionWidth = vSize.height;
    }
    else
    {
        videoEncoder->resolutionHeight = vSize.height;
        videoEncoder->resolutionWidth = vSize.width;
    }

    videoEncoder->quality = onvifGetH264LevelByVideoResolution(resolution);
    videoEncoder->frameRateLimit = onvifVideoStreamFrameRateGet(index);
    videoEncoder->bitrateLimit = (onvifVideoStreamBitrateGet(index))/1024;
    videoEncoder->encodingInterval = onvifVideoStreamIFrameIntervalGet(index);
    videoEncoder->govLength = 35;
    videoEncoder->profile = onvifH264ProfileLevelGet(onvifVideoStreamProfileGet(index));
    videoEncoder->useCount = 1;
    
    return OK;
    
}
#if 0
STATIC status_t onvifServerGetAudioEncoderProfile(int32_t index, onvifAudioEncoderInfo_t *audioEncoder)
{

    if (!audioEncoder)
    {
        return ERROR;
    }
    snprintf(audioEncoder->token, sizeof(audioEncoder->token), "AudioEncoderToken_%d", index+1);
    snprintf(audioEncoder->name, sizeof(audioEncoder->name), "AudioEncoder_%d", index+1);
    snprintf(audioEncoder->sourceToken, sizeof(audioEncoder->sourceToken), "AudioEncoderSource_%d", index+1);
    audioEncoder->Bitrate = 64;
    audioEncoder->SampleRate = 8;
    audioEncoder->useCount = 1;
    return OK;
    
}
#else
STATIC status_t onvifServerGetAudioEncoderProfile(int32_t index, onvifAudioEncoderInfo_t *audioEncoder)
{

    if (!audioEncoder)
    {
        return ERROR;
    }
    snprintf(audioEncoder->token, sizeof(audioEncoder->token), "AudioEncoderToken_1");
    snprintf(audioEncoder->name, sizeof(audioEncoder->name), "AudioEncoder_1");
    snprintf(audioEncoder->sourceToken, sizeof(audioEncoder->sourceToken), "AudioEncoderSource_1");
    audioEncoder->Bitrate = 64;
    audioEncoder->SampleRate = 8;
    audioEncoder->useCount = 2;
    return OK;
    
}
#endif
STATIC status_t onvifServerGetVideoSourceProfile(int32_t index, onvifVideoSourceInfo_t *videoSource)
{
    snprintf(videoSource->name, sizeof(videoSource->name), "VideoSourceConfig");
    snprintf(videoSource->token, sizeof(videoSource->token), "VideoSourceToken");
    snprintf(videoSource->sourceToken, sizeof(videoSource->sourceToken), "VideoSource_1");
    videoSource->boundX = 0;
    videoSource->boundY = 0;
    videoSource->boundW = 1280;
    videoSource->boundH = 720;
    videoSource->useCount = 2;

    return OK;
}
#if 0
STATIC status_t onvifServerGetAudioSourceProfile(int32_t index, onvifAudioSourceInfo_t *audioSource)
{
    snprintf(audioSource->name, sizeof(audioSource->name), "%s%d", "AudioSourceConfig_", index+1);
    snprintf(audioSource->token, sizeof(audioSource->token), "%s%d","AudioSourceToken_", index+1);
    snprintf(audioSource->sourceToken, sizeof(audioSource->sourceToken), "%s%d", "AudioSource_", index+1);
    audioSource->UseCount = 1;
    return OK;
}
#else
STATIC status_t onvifServerGetAudioSourceProfile(int32_t index, onvifAudioSourceInfo_t *audioSource)
{
    snprintf(audioSource->name, sizeof(audioSource->name), "%s", "AudioSourceConfig_1");
    snprintf(audioSource->token, sizeof(audioSource->token), "%s","AudioSourceToken_1");
    snprintf(audioSource->sourceToken, sizeof(audioSource->sourceToken), "%s", "AudioSource_1");
    audioSource->UseCount = 2;
    return OK;
}
#endif
STATIC status_t onvifServerGetProfileByVideoConfInfo(int32_t index, onvifProfilesInfo_t *profileInfo)
{
    if (NULL == profileInfo)
    {
        return ERROR;
    }

    snprintf(profileInfo->token, sizeof(profileInfo->token), "%s%d", ONVIF_PROFILE_TOKEN, index+1);
    snprintf(profileInfo->name, sizeof(profileInfo->name), "Stream_%d", index+1);
    onvifServerGetVideoSourceProfile(index, &profileInfo->videoSource);
    onvifServerGetVideoEncoderProfile(index, &profileInfo->videoEncoder);
    onvifServerGetAudioSourceProfile(index, &profileInfo->audioSource);
    onvifServerGetAudioEncoderProfile(index, &profileInfo->audioEncoder);
    
    return OK;
}
STATIC soap_status onvifServerGetProfilesProcess(struct soap *soap, struct _trt__GetProfiles *request, struct _trt__GetProfilesResponse *response)
{
    struct tt__Profile *profilesPtr = NULL;
    onvifProfilesInfo_t profiles;
    int32_t size = 0;
    int32_t i = 0;

    //onvifLog("onvifServerGetProfilesProcess.\n");
    if (NULL==response || NULL==soap)
    {
        return SOAP_OK;
    }
    
    // size = configGroupTotalNumberGet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST);
    // if (size <= 0)
    // {
    //     return SOAP_OK;
    // }

    if(4 >= size)
    {
        //默认不起用h265 
        size = 2;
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
        if (OK != onvifServerGetProfileByVideoConfInfo(i, &profiles))
        {
            continue;
        }
        
        profilesPtr->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (profilesPtr->Name)
        {
            uStrSafeCopy(profilesPtr->Name, ONVIF_INFO_LENGTH, profiles.name);
        }

        profilesPtr->VideoSourceConfiguration = (struct tt__VideoSourceConfiguration *)soap_malloc(soap, sizeof(struct tt__VideoSourceConfiguration));
        if (profilesPtr->VideoSourceConfiguration)
        {
            profilesPtr->VideoSourceConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoSourceConfiguration->Name)
            {
                uStrSafeCopy(profilesPtr->VideoSourceConfiguration->Name, ONVIF_INFO_LENGTH, profiles.videoSource.name);
            }

            profilesPtr->VideoSourceConfiguration->UseCount = profiles.videoSource.useCount;

            profilesPtr->VideoSourceConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoSourceConfiguration->token)
            {
                uStrSafeCopy(profilesPtr->VideoSourceConfiguration->token, ONVIF_INFO_LENGTH, profiles.videoSource.token);
            }

            profilesPtr->VideoSourceConfiguration->SourceToken = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoSourceConfiguration->SourceToken)
            {
                uStrSafeCopy(profilesPtr->VideoSourceConfiguration->SourceToken, ONVIF_INFO_LENGTH, profiles.videoSource.sourceToken);
            }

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
        

        profilesPtr->AudioSourceConfiguration = (struct tt__AudioSourceConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioSourceConfiguration));
        if (profilesPtr->AudioSourceConfiguration)
        {
            profilesPtr->AudioSourceConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->AudioSourceConfiguration->Name)
            {
                uStrSafeCopy(profilesPtr->AudioSourceConfiguration->Name, ONVIF_INFO_LENGTH, profiles.audioSource.name);
            }
    
            profilesPtr->AudioSourceConfiguration->UseCount = profiles.audioSource.UseCount;
    
            profilesPtr->AudioSourceConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->AudioSourceConfiguration->token)
            {
                uStrSafeCopy(profilesPtr->AudioSourceConfiguration->token, ONVIF_INFO_LENGTH, profiles.audioSource.token);
            }
            profilesPtr->AudioSourceConfiguration->SourceToken = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->AudioSourceConfiguration->SourceToken)
            {
                uStrSafeCopy(profilesPtr->AudioSourceConfiguration->SourceToken, ONVIF_INFO_LENGTH, profiles.audioSource.sourceToken);
            }
        }

        
        profilesPtr->VideoEncoderConfiguration = (struct tt__VideoEncoderConfiguration *)soap_malloc(soap, sizeof(struct tt__VideoEncoderConfiguration));
        if (profilesPtr->VideoEncoderConfiguration)
        {
            profilesPtr->VideoEncoderConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoEncoderConfiguration->Name)
            {
                uStrSafeCopy(profilesPtr->VideoEncoderConfiguration->Name, ONVIF_INFO_LENGTH, profiles.videoEncoder.name);
            }

            profilesPtr->VideoEncoderConfiguration->UseCount = profiles.videoEncoder.useCount;

            profilesPtr->VideoEncoderConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoEncoderConfiguration->token)
            {
                uStrSafeCopy(profilesPtr->VideoEncoderConfiguration->token, ONVIF_INFO_LENGTH, profiles.videoEncoder.token);
            }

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

            // profilesPtr->VideoEncoderConfiguration->Multicast = NULL;
            #if 1
            profilesPtr->VideoEncoderConfiguration->Multicast = (struct tt__MulticastConfiguration *)soap_malloc(soap, sizeof(struct tt__MulticastConfiguration));
            if (profilesPtr->VideoEncoderConfiguration->Multicast)
            {
                profilesPtr->VideoEncoderConfiguration->Multicast->Address = (struct tt__IPAddress *)soap_malloc(soap, sizeof(struct tt__IPAddress));
                if (profilesPtr->VideoEncoderConfiguration->Multicast->Address)
                {
                    profilesPtr->VideoEncoderConfiguration->Multicast->Address->Type = tt__IPType__IPv4;
                    profilesPtr->VideoEncoderConfiguration->Multicast->Address->IPv4Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    uStrSafeCopy(profilesPtr->VideoEncoderConfiguration->Multicast->Address->IPv4Address, ONVIF_INFO_LENGTH, "0.0.0.0");
                    profilesPtr->VideoEncoderConfiguration->Multicast->Address->IPv6Address = NULL;
                }
                profilesPtr->VideoEncoderConfiguration->Multicast->Port = 8860;
                profilesPtr->VideoEncoderConfiguration->Multicast->TTL = 1;
                profilesPtr->VideoEncoderConfiguration->Multicast->AutoStart = xsd__boolean__false_;
            }
            #endif
            profilesPtr->VideoEncoderConfiguration->SessionTimeout = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoEncoderConfiguration->SessionTimeout)
            {
                uStrSafeCopy( profilesPtr->VideoEncoderConfiguration->SessionTimeout, ONVIF_INFO_LENGTH, "PT0S");
            }
        }
        
        // profilesPtr->AudioEncoderConfiguration = NULL;

            profilesPtr->AudioEncoderConfiguration = (struct tt__AudioEncoderConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioEncoderConfiguration));
            if (profilesPtr->AudioEncoderConfiguration)
            {
                profilesPtr->AudioEncoderConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                if ( profilesPtr->AudioEncoderConfiguration->Name)
                {
                    uStrSafeCopy( profilesPtr->AudioEncoderConfiguration->Name, ONVIF_INFO_LENGTH, profiles.audioEncoder.name);
                }
        
                profilesPtr->AudioEncoderConfiguration->UseCount = profiles.audioEncoder.useCount;
        
                profilesPtr->AudioEncoderConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                if ( profilesPtr->AudioEncoderConfiguration->token)
                {
                    uStrSafeCopy( profilesPtr->AudioEncoderConfiguration->token, ONVIF_INFO_LENGTH, profiles.audioEncoder.token);
                }
                profilesPtr->AudioEncoderConfiguration->Encoding = tt__AudioEncoding__G711;
                profilesPtr->AudioEncoderConfiguration->Bitrate = profiles.audioEncoder.Bitrate;
                profilesPtr->AudioEncoderConfiguration->SampleRate = profiles.audioEncoder.SampleRate;
                profilesPtr->AudioEncoderConfiguration->SessionTimeout = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                if ( profilesPtr->AudioEncoderConfiguration->SessionTimeout)
                {
                    uStrSafeCopy( profilesPtr->AudioEncoderConfiguration->SessionTimeout, ONVIF_INFO_LENGTH, "PT0S");
                }
                // profilesPtr->AudioEncoderConfiguration->Multicast = NULL;
                profilesPtr->AudioEncoderConfiguration->Multicast = (struct tt__MulticastConfiguration *)soap_malloc(soap, sizeof(struct tt__MulticastConfiguration));
                if (profilesPtr->AudioEncoderConfiguration->Multicast)
                {
                    profilesPtr->AudioEncoderConfiguration->Multicast->Address = (struct tt__IPAddress *)soap_malloc(soap, sizeof(struct tt__IPAddress));
                    if (profilesPtr->AudioEncoderConfiguration->Multicast->Address)
                    {
                        profilesPtr->AudioEncoderConfiguration->Multicast->Address->Type = tt__IPType__IPv4;
                        profilesPtr->AudioEncoderConfiguration->Multicast->Address->IPv4Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                        uStrSafeCopy(profilesPtr->AudioEncoderConfiguration->Multicast->Address->IPv4Address, ONVIF_INFO_LENGTH, "0.0.0.0");
                        profilesPtr->AudioEncoderConfiguration->Multicast->Address->IPv6Address = NULL;
                    }
                    profilesPtr->AudioEncoderConfiguration->Multicast->Port = 0;
                    profilesPtr->AudioEncoderConfiguration->Multicast->TTL = 0;
                    profilesPtr->AudioEncoderConfiguration->Multicast->AutoStart = xsd__boolean__false_;
                }
            }

        
        profilesPtr->VideoAnalyticsConfiguration = NULL;

        #if 0
        profilesPtr->VideoAnalyticsConfiguration = (struct tt__VideoAnalyticsConfiguration *)soap_malloc(soap, sizeof(struct tt__VideoAnalyticsConfiguration));
        if (profilesPtr->VideoAnalyticsConfiguration)
        {
            struct tt__AnalyticsEngineConfiguration *tempAnaly = NULL;
            struct tt__RuleEngineConfiguration *tempRule = NULL;
            
            profilesPtr->VideoAnalyticsConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoAnalyticsConfiguration->Name)
            {
                uStrSafeCopy(profilesPtr->VideoAnalyticsConfiguration->Name, ONVIF_INFO_LENGTH, "VideoAnalyticsName");
            }
            profilesPtr->VideoAnalyticsConfiguration->UseCount = 2;
            profilesPtr->VideoAnalyticsConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoAnalyticsConfiguration->token)
            {
                uStrSafeCopy(profilesPtr->VideoAnalyticsConfiguration->token, ONVIF_INFO_LENGTH, "VideoAnalyticsToken");
            }

            profilesPtr->VideoAnalyticsConfiguration->AnalyticsEngineConfiguration = (struct tt__AnalyticsEngineConfiguration *)soap_malloc(soap, sizeof(struct tt__AnalyticsEngineConfiguration));
            tempAnaly = profilesPtr->VideoAnalyticsConfiguration->AnalyticsEngineConfiguration;
            if (tempAnaly)
            {
                tempAnaly->__sizeAnalyticsModule = 1;
                tempAnaly->AnalyticsModule = (struct tt__Config *)soap_malloc(soap, sizeof(struct tt__Config));
                if (tempAnaly->AnalyticsModule)
                {
                    tempAnaly->AnalyticsModule->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    if (tempAnaly->AnalyticsModule->Name)
                    {
                        uStrSafeCopy(tempAnaly->AnalyticsModule->Name, ONVIF_INFO_LENGTH, "MyCellMotionModule");
                    }
                    tempAnaly->AnalyticsModule->Type = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    if (tempAnaly->AnalyticsModule->Type)
                    {
                        uStrSafeCopy(tempAnaly->AnalyticsModule->Type, ONVIF_INFO_LENGTH, "tt:CellMotionEngine");
                    }
                    tempAnaly->AnalyticsModule->Parameters = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                    if (tempAnaly->AnalyticsModule->Parameters)
                    {
                        tempAnaly->AnalyticsModule->Parameters->__sizeSimpleItem = 1;
                        tempAnaly->AnalyticsModule->Parameters->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                        if (tempAnaly->AnalyticsModule->Parameters->SimpleItem)
                        {
                            tempAnaly->AnalyticsModule->Parameters->SimpleItem->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            if (tempAnaly->AnalyticsModule->Parameters->SimpleItem->Name)
                            {
                                uStrSafeCopy(tempAnaly->AnalyticsModule->Parameters->SimpleItem->Name, ONVIF_INFO_LENGTH, "Sensitivity");
                            }
                            tempAnaly->AnalyticsModule->Parameters->SimpleItem->Value = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            if (tempAnaly->AnalyticsModule->Parameters->SimpleItem->Value )
                            {
                                uStrSafeCopy(tempAnaly->AnalyticsModule->Parameters->SimpleItem->Value, ONVIF_INFO_LENGTH, "60");
                            }
                        }
                        tempAnaly->AnalyticsModule->Parameters->__sizeElementItem = 1;
                        tempAnaly->AnalyticsModule->Parameters->ElementItem = (struct _tt__ItemList_ElementItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_ElementItem));
                        if (tempAnaly->AnalyticsModule->Parameters->ElementItem)
                        {
                            tempAnaly->AnalyticsModule->Parameters->ElementItem->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            if (tempAnaly->AnalyticsModule->Parameters->ElementItem->Name)
                            {
                                uStrSafeCopy(tempAnaly->AnalyticsModule->Parameters->ElementItem->Name, ONVIF_INFO_LENGTH, "Layout");
                            }
                            tempAnaly->AnalyticsModule->Parameters->ElementItem->Value = NULL;
                        }
                        tempAnaly->AnalyticsModule->Parameters->Extension = NULL;
                    }
                }
                tempAnaly->Extension = NULL;
            }
            
            profilesPtr->VideoAnalyticsConfiguration->RuleEngineConfiguration = (struct tt__RuleEngineConfiguration *)soap_malloc(soap, sizeof(struct tt__RuleEngineConfiguration));
            tempRule = profilesPtr->VideoAnalyticsConfiguration->RuleEngineConfiguration;
            if (tempRule)
            {
                tempRule->__sizeRule = 1;
                tempRule->Rule = (struct tt__Config *)soap_malloc(soap, sizeof(struct tt__Config));
                if (tempRule->Rule)
                {
                    tempRule->Rule->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    if (tempRule->Rule->Name)
                    {
                        uStrSafeCopy(tempRule->Rule->Name, ONVIF_INFO_LENGTH, "Region1");
                    }
                    tempRule->Rule->Type = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    if (tempRule->Rule->Type)
                    {
                        uStrSafeCopy(tempRule->Rule->Type, ONVIF_INFO_LENGTH, "tt:CellMotionDetector");
                    }
                    tempRule->Rule->Parameters = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                    if (tempRule->Rule->Parameters)
                    {
                        tempRule->Rule->Parameters->__sizeSimpleItem = 1;
                        tempRule->Rule->Parameters->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                        if (tempRule->Rule->Parameters->SimpleItem)
                        {
                            tempRule->Rule->Parameters->SimpleItem->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            if (tempRule->Rule->Parameters->SimpleItem->Name)
                            {
                                uStrSafeCopy(tempRule->Rule->Parameters->SimpleItem->Name, ONVIF_INFO_LENGTH, "MinCount");
                            }
                            tempRule->Rule->Parameters->SimpleItem->Value = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            if (tempRule->Rule->Parameters->SimpleItem->Value)
                            {
                                uStrSafeCopy(tempRule->Rule->Parameters->SimpleItem->Value, ONVIF_INFO_LENGTH, "4");
                            }
                        }
                        tempRule->Rule->Parameters->__sizeElementItem = 1;
                        tempRule->Rule->Parameters->ElementItem = (struct _tt__ItemList_ElementItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_ElementItem));
                        if (tempRule->Rule->Parameters->ElementItem)
                        {
                            tempRule->Rule->Parameters->ElementItem->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            if (tempRule->Rule->Parameters->ElementItem->Name)
                            {
                                uStrSafeCopy(tempRule->Rule->Parameters->ElementItem->Name, ONVIF_INFO_LENGTH, "MyTamperDetector");
                            }
                        }
                        tempRule->Rule->Parameters->Extension = NULL;
                    }
                }
                tempRule->Extension = NULL;
            }
        }
        #endif
        profilesPtr->PTZConfiguration = NULL;
        profilesPtr->MetadataConfiguration = NULL;
        #if 0
        profilesPtr->MetadataConfiguration = (struct tt__MetadataConfiguration *)soap_malloc(soap, sizeof(struct tt__MetadataConfiguration));
        if (profilesPtr->MetadataConfiguration)
        {
            profilesPtr->MetadataConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->MetadataConfiguration->Name, ONVIF_INFO_LENGTH, profiles.videoEncoder.name);
            profilesPtr->MetadataConfiguration->UseCount = profiles.videoEncoder.useCount;
            profilesPtr->MetadataConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->MetadataConfiguration->token, ONVIF_INFO_LENGTH, profiles.videoEncoder.token);
            profilesPtr->MetadataConfiguration->PTZStatus = (struct tt__PTZFilter *)soap_malloc(soap, sizeof(struct tt__PTZFilter));
            if (profilesPtr->MetadataConfiguration->PTZStatus)
            {
                profilesPtr->MetadataConfiguration->PTZStatus->Position = xsd__boolean__false_;
                profilesPtr->MetadataConfiguration->PTZStatus->Status = xsd__boolean__false_;
            }
            profilesPtr->MetadataConfiguration->Events = NULL;
            profilesPtr->MetadataConfiguration->Analytics = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            *(profilesPtr->MetadataConfiguration->Analytics) = xsd__boolean__true_;
            profilesPtr->MetadataConfiguration->Multicast = NULL;
            profilesPtr->MetadataConfiguration->SessionTimeout = NULL;
            profilesPtr->MetadataConfiguration->AnalyticsEngineConfiguration = NULL;
            profilesPtr->MetadataConfiguration->Extension = NULL;
            profilesPtr->MetadataConfiguration->CompressionType = NULL;
            profilesPtr->MetadataConfiguration->GeoLocation = NULL;
            
        }
        #endif
        profilesPtr->Extension = NULL;
        
        profilesPtr->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (profilesPtr->token)
        {
            uStrSafeCopy(profilesPtr->token, ONVIF_INFO_LENGTH, profiles.token);
        }
        
        profilesPtr->fixed = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
        if (profilesPtr->fixed)
        {
            *(profilesPtr->fixed) = xsd__boolean__true_;
        }

        profilesPtr++;
        
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetProfileProcess(struct soap *soap, struct _trt__GetProfile *request, struct _trt__GetProfileResponse *response)
{
    struct tt__Profile *profilesPtr = NULL;
    onvifProfilesInfo_t profiles;
    char *tempPtr = NULL;
    int32_t index = 0;

    //onvifLog("onvifServerGetProfileProcess.\n");

    if (NULL==response || NULL==request || NULL==soap)
    {
        return SOAP_OK;
    }

    if (NULL == request->ProfileToken)
    {
        return SOAP_OK;
    }

    tempPtr = strstr(request->ProfileToken, ONVIF_PROFILE_TOKEN);
    if (NULL == tempPtr)
    {
        return SOAP_OK;
    }

    tempPtr += strlen(ONVIF_PROFILE_TOKEN);
    index = atoi(tempPtr);
    if (index<=0 )
    {
        return SOAP_OK;
    }
    
    memset(&profiles, 0, sizeof(profiles));
    if (OK != onvifServerGetProfileByVideoConfInfo(index-1, &profiles))
    {
        return SOAP_OK;
    }

    response->Profile = (struct tt__Profile *)soap_malloc(soap, (sizeof(struct tt__Profile)));
    profilesPtr = response->Profile;

    if (profilesPtr)
    {
        profilesPtr->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (profilesPtr->Name)
        {
            uStrSafeCopy(profilesPtr->Name, ONVIF_INFO_LENGTH, profiles.name);
        }

        profilesPtr->VideoSourceConfiguration = (struct tt__VideoSourceConfiguration *)soap_malloc(soap, sizeof(struct tt__VideoSourceConfiguration));
        if (profilesPtr->VideoSourceConfiguration)
        {
            profilesPtr->VideoSourceConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoSourceConfiguration->Name)
            {
                uStrSafeCopy(profilesPtr->VideoSourceConfiguration->Name, ONVIF_INFO_LENGTH, profiles.videoSource.name);
            }

            profilesPtr->VideoSourceConfiguration->UseCount = profiles.videoSource.useCount;

            profilesPtr->VideoSourceConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoSourceConfiguration->token)
            {
                uStrSafeCopy(profilesPtr->VideoSourceConfiguration->token, ONVIF_INFO_LENGTH, profiles.videoSource.token);
            }

            profilesPtr->VideoSourceConfiguration->SourceToken = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoSourceConfiguration->SourceToken)
            {
                uStrSafeCopy(profilesPtr->VideoSourceConfiguration->SourceToken, ONVIF_INFO_LENGTH, profiles.videoSource.sourceToken);
            }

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
        
        // profilesPtr->AudioSourceConfiguration = NULL;
        profilesPtr->AudioSourceConfiguration = (struct tt__AudioSourceConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioSourceConfiguration));
        if (profilesPtr->AudioSourceConfiguration)
        {
            profilesPtr->AudioSourceConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->AudioSourceConfiguration->Name)
            {
                uStrSafeCopy(profilesPtr->AudioSourceConfiguration->Name, ONVIF_INFO_LENGTH, profiles.audioSource.name);
            }
    
            profilesPtr->AudioSourceConfiguration->UseCount = profiles.audioSource.UseCount;
    
            profilesPtr->AudioSourceConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->AudioSourceConfiguration->token)
            {
                uStrSafeCopy(profilesPtr->AudioSourceConfiguration->token, ONVIF_INFO_LENGTH, profiles.audioSource.token);
            }
            profilesPtr->AudioSourceConfiguration->SourceToken = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->AudioSourceConfiguration->SourceToken)
            {
                uStrSafeCopy(profilesPtr->AudioSourceConfiguration->SourceToken, ONVIF_INFO_LENGTH, profiles.audioSource.sourceToken);
            }
        }

        profilesPtr->VideoEncoderConfiguration = (struct tt__VideoEncoderConfiguration *)soap_malloc(soap, sizeof(struct tt__VideoEncoderConfiguration));
        if (profilesPtr->VideoEncoderConfiguration)
        {
            profilesPtr->VideoEncoderConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoEncoderConfiguration->Name)
            {
                uStrSafeCopy(profilesPtr->VideoEncoderConfiguration->Name, ONVIF_INFO_LENGTH, profiles.videoEncoder.name);
            }

            profilesPtr->VideoEncoderConfiguration->UseCount = profiles.videoEncoder.useCount;

            profilesPtr->VideoEncoderConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoEncoderConfiguration->token)
            {
                uStrSafeCopy(profilesPtr->VideoEncoderConfiguration->token, ONVIF_INFO_LENGTH, profiles.videoEncoder.token);
            }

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
            #if 1
            profilesPtr->VideoEncoderConfiguration->Multicast = (struct tt__MulticastConfiguration *)soap_malloc(soap, sizeof(struct tt__MulticastConfiguration));
            if (profilesPtr->VideoEncoderConfiguration->Multicast)
            {
                profilesPtr->VideoEncoderConfiguration->Multicast->Address = (struct tt__IPAddress *)soap_malloc(soap, sizeof(struct tt__IPAddress));
                if (profilesPtr->VideoEncoderConfiguration->Multicast->Address)
                {
                    profilesPtr->VideoEncoderConfiguration->Multicast->Address->Type = tt__IPType__IPv4;
                    profilesPtr->VideoEncoderConfiguration->Multicast->Address->IPv4Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    uStrSafeCopy(profilesPtr->VideoEncoderConfiguration->Multicast->Address->IPv4Address, ONVIF_INFO_LENGTH, "0.0.0.0");
                    profilesPtr->VideoEncoderConfiguration->Multicast->Address->IPv6Address = NULL;
                }
                profilesPtr->VideoEncoderConfiguration->Multicast->Port = 8860;
                profilesPtr->VideoEncoderConfiguration->Multicast->TTL = 1;
                profilesPtr->VideoEncoderConfiguration->Multicast->AutoStart = xsd__boolean__false_;
            }
            #endif
            profilesPtr->VideoEncoderConfiguration->SessionTimeout = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (profilesPtr->VideoEncoderConfiguration->SessionTimeout)
            {
                uStrSafeCopy( profilesPtr->VideoEncoderConfiguration->SessionTimeout, ONVIF_INFO_LENGTH, "PT0S");
            }
        }
        
        profilesPtr->AudioEncoderConfiguration = (struct tt__AudioEncoderConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioEncoderConfiguration));
        if (profilesPtr->AudioEncoderConfiguration)
        {
            profilesPtr->AudioEncoderConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if ( profilesPtr->AudioEncoderConfiguration->Name)
            {
                uStrSafeCopy( profilesPtr->AudioEncoderConfiguration->Name, ONVIF_INFO_LENGTH, profiles.audioEncoder.name);
            }
    
            profilesPtr->AudioEncoderConfiguration->UseCount = profiles.audioEncoder.useCount;
    
            profilesPtr->AudioEncoderConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if ( profilesPtr->AudioEncoderConfiguration->token)
            {
                uStrSafeCopy( profilesPtr->AudioEncoderConfiguration->token, ONVIF_INFO_LENGTH, profiles.audioEncoder.token);
            }
            profilesPtr->AudioEncoderConfiguration->Encoding = tt__AudioEncoding__G711;
            profilesPtr->AudioEncoderConfiguration->Bitrate = 64;
            profilesPtr->AudioEncoderConfiguration->SampleRate = 8;
            profilesPtr->AudioEncoderConfiguration->SessionTimeout = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if ( profilesPtr->AudioEncoderConfiguration->SessionTimeout)
            {
                uStrSafeCopy( profilesPtr->AudioEncoderConfiguration->SessionTimeout, ONVIF_INFO_LENGTH, "PT0S");
            }
            // profilesPtr->AudioEncoderConfiguration->Multicast = NULL;
            profilesPtr->AudioEncoderConfiguration->Multicast = (struct tt__MulticastConfiguration *)soap_malloc(soap, sizeof(struct tt__MulticastConfiguration));
            if (profilesPtr->AudioEncoderConfiguration->Multicast)
            {
                profilesPtr->AudioEncoderConfiguration->Multicast->Address = (struct tt__IPAddress *)soap_malloc(soap, sizeof(struct tt__IPAddress));
                if (profilesPtr->AudioEncoderConfiguration->Multicast->Address)
                {
                    profilesPtr->AudioEncoderConfiguration->Multicast->Address->Type = tt__IPType__IPv4;
                    profilesPtr->AudioEncoderConfiguration->Multicast->Address->IPv4Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    uStrSafeCopy(profilesPtr->AudioEncoderConfiguration->Multicast->Address->IPv4Address, ONVIF_INFO_LENGTH, "0.0.0.0");
                    profilesPtr->AudioEncoderConfiguration->Multicast->Address->IPv6Address = NULL;
                }
                profilesPtr->AudioEncoderConfiguration->Multicast->Port = 0;
                profilesPtr->AudioEncoderConfiguration->Multicast->TTL = 0;
                profilesPtr->AudioEncoderConfiguration->Multicast->AutoStart = xsd__boolean__false_;
            }
        }
        profilesPtr->VideoAnalyticsConfiguration = NULL;
        #if 0
        profilesPtr->VideoAnalyticsConfiguration = (struct tt__VideoAnalyticsConfiguration *)soap_malloc(soap, sizeof(struct tt__VideoAnalyticsConfiguration));
        if (profilesPtr->VideoAnalyticsConfiguration)
        {
            struct tt__AnalyticsEngineConfiguration *tempAnaly = NULL;
            struct tt__RuleEngineConfiguration *tempRule = NULL;
            
            profilesPtr->VideoAnalyticsConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->VideoAnalyticsConfiguration->Name, ONVIF_INFO_LENGTH, "VideoAnalyticsName");
            profilesPtr->VideoAnalyticsConfiguration->UseCount = 2;
            profilesPtr->VideoAnalyticsConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->VideoAnalyticsConfiguration->token, ONVIF_INFO_LENGTH, "VideoAnalyticsToken");

            profilesPtr->VideoAnalyticsConfiguration->AnalyticsEngineConfiguration = (struct tt__AnalyticsEngineConfiguration *)soap_malloc(soap, sizeof(struct tt__AnalyticsEngineConfiguration));
            tempAnaly = profilesPtr->VideoAnalyticsConfiguration->AnalyticsEngineConfiguration;
            if (tempAnaly)
            {
                tempAnaly->__sizeAnalyticsModule = 1;
                tempAnaly->AnalyticsModule = (struct tt__Config *)soap_malloc(soap, sizeof(struct tt__Config));
                if (tempAnaly->AnalyticsModule)
                {
                    tempAnaly->AnalyticsModule->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    uStrSafeCopy(tempAnaly->AnalyticsModule->Name, ONVIF_INFO_LENGTH, "MyCellMotion");
                    tempAnaly->AnalyticsModule->Type = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    uStrSafeCopy(tempAnaly->AnalyticsModule->Type, ONVIF_INFO_LENGTH, "tt:CellMotionEngine");
                    tempAnaly->AnalyticsModule->Parameters = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                    if (tempAnaly->AnalyticsModule->Parameters)
                    {
                        tempAnaly->AnalyticsModule->Parameters->__sizeSimpleItem = 1;
                        tempAnaly->AnalyticsModule->Parameters->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                        if (tempAnaly->AnalyticsModule->Parameters->SimpleItem)
                        {
                            tempAnaly->AnalyticsModule->Parameters->SimpleItem->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            uStrSafeCopy(tempAnaly->AnalyticsModule->Parameters->SimpleItem->Name, ONVIF_INFO_LENGTH, "Sensitivity");
                            tempAnaly->AnalyticsModule->Parameters->SimpleItem->Value = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            uStrSafeCopy(tempAnaly->AnalyticsModule->Parameters->SimpleItem->Value, ONVIF_INFO_LENGTH, "60");
                        }
                        tempAnaly->AnalyticsModule->Parameters->__sizeElementItem = 1;
                        tempAnaly->AnalyticsModule->Parameters->ElementItem = (struct _tt__ItemList_ElementItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_ElementItem));
                        if (tempAnaly->AnalyticsModule->Parameters->ElementItem)
                        {
                            tempAnaly->AnalyticsModule->Parameters->ElementItem->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            uStrSafeCopy(tempAnaly->AnalyticsModule->Parameters->ElementItem->Name, ONVIF_INFO_LENGTH, "Layout");
                        }
                        tempAnaly->AnalyticsModule->Parameters->Extension = NULL;
                    }
                }
                tempAnaly->Extension = NULL;
            }
            
            profilesPtr->VideoAnalyticsConfiguration->RuleEngineConfiguration = (struct tt__RuleEngineConfiguration *)soap_malloc(soap, sizeof(struct tt__RuleEngineConfiguration));
            tempRule = profilesPtr->VideoAnalyticsConfiguration->RuleEngineConfiguration;
            if (tempRule)
            {
                tempRule->__sizeRule = 1;
                tempRule->Rule = (struct tt__Config *)soap_malloc(soap, sizeof(struct tt__Config));
                if (tempRule->Rule)
                {
                    tempRule->Rule->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    uStrSafeCopy(tempRule->Rule->Name, ONVIF_INFO_LENGTH, "Region1");
                    tempRule->Rule->Type = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                    uStrSafeCopy(tempRule->Rule->Type, ONVIF_INFO_LENGTH, "tt:CellMotionDetector");
                    tempRule->Rule->Parameters = (struct tt__ItemList *)soap_malloc(soap, sizeof(struct tt__ItemList));
                    if (tempRule->Rule->Parameters)
                    {
                        tempRule->Rule->Parameters->__sizeSimpleItem = 1;
                        tempRule->Rule->Parameters->SimpleItem = (struct _tt__ItemList_SimpleItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_SimpleItem));
                        if (tempRule->Rule->Parameters->SimpleItem)
                        {
                            tempRule->Rule->Parameters->SimpleItem->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            uStrSafeCopy(tempRule->Rule->Parameters->SimpleItem->Name, ONVIF_INFO_LENGTH, "MinCount");
                            tempRule->Rule->Parameters->SimpleItem->Value = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            uStrSafeCopy(tempRule->Rule->Parameters->SimpleItem->Value, ONVIF_INFO_LENGTH, "4");
                        }
                        tempRule->Rule->Parameters->__sizeElementItem = 1;
                        tempRule->Rule->Parameters->ElementItem = (struct _tt__ItemList_ElementItem *)soap_malloc(soap, sizeof(struct _tt__ItemList_ElementItem));
                        if (tempRule->Rule->Parameters->ElementItem)
                        {
                            tempRule->Rule->Parameters->ElementItem->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                            uStrSafeCopy(tempRule->Rule->Parameters->ElementItem->Name, ONVIF_INFO_LENGTH, "MyTamperDetector");
                        }
                        tempRule->Rule->Parameters->Extension = NULL;
                    }
                }
                tempRule->Extension = NULL;
            }
        }
        
        profilesPtr->PTZConfiguration = NULL;
        profilesPtr->MetadataConfiguration = (struct tt__MetadataConfiguration *)soap_malloc(soap, sizeof(struct tt__MetadataConfiguration));
        if (profilesPtr->MetadataConfiguration)
        {
            profilesPtr->MetadataConfiguration->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->MetadataConfiguration->Name, ONVIF_INFO_LENGTH, profiles.videoEncoder.name);
            profilesPtr->MetadataConfiguration->UseCount = profiles.videoEncoder.useCount;
            profilesPtr->MetadataConfiguration->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(profilesPtr->MetadataConfiguration->token, ONVIF_INFO_LENGTH, profiles.videoEncoder.token);
            profilesPtr->MetadataConfiguration->PTZStatus = (struct tt__PTZFilter *)soap_malloc(soap, sizeof(struct tt__PTZFilter));
            if (profilesPtr->MetadataConfiguration->PTZStatus)
            {
                profilesPtr->MetadataConfiguration->PTZStatus->Position = xsd__boolean__false_;
                profilesPtr->MetadataConfiguration->PTZStatus->Status = xsd__boolean__false_;
            }
            profilesPtr->MetadataConfiguration->Events = NULL;
            profilesPtr->MetadataConfiguration->Analytics = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            *(profilesPtr->MetadataConfiguration->Analytics) = xsd__boolean__true_;
            profilesPtr->MetadataConfiguration->Multicast = NULL;
            profilesPtr->MetadataConfiguration->SessionTimeout = NULL;
            profilesPtr->MetadataConfiguration->AnalyticsEngineConfiguration = NULL;
            profilesPtr->MetadataConfiguration->Extension = NULL;
            profilesPtr->MetadataConfiguration->CompressionType = NULL;
            profilesPtr->MetadataConfiguration->GeoLocation = NULL;
            
        }
        #endif
        profilesPtr->PTZConfiguration = NULL;
        profilesPtr->MetadataConfiguration = NULL;
        profilesPtr->Extension = NULL;
        
        profilesPtr->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (profilesPtr->token)
        {
            uStrSafeCopy(profilesPtr->token, ONVIF_INFO_LENGTH, profiles.token);
        }
        
        profilesPtr->fixed = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
        if (profilesPtr->fixed)
        {
            *(profilesPtr->fixed) = xsd__boolean__true_;
        }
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
    onvifLog("onvifServerRemoveVideoSourceConfigurationProcess.\n");
    
    return SOAP_OK;
}

STATIC soap_status onvifServerDeleteProfileProcess(struct soap *soap, struct _trt__DeleteProfile *request, struct _trt__DeleteProfileResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetVideoSourceConfigurationsProcess(struct soap *soap, struct _trt__GetVideoSourceConfigurations *request, struct _trt__GetVideoSourceConfigurationsResponse *response)
{
    struct tt__VideoSourceConfiguration *tempPtr = NULL;
    int32_t size = 1;
    int32_t i = 1;

    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetVideoSourceConfigurationsProcess.\n");
    
    response->__sizeConfigurations = size;
    response->Configurations = (struct tt__VideoSourceConfiguration *)soap_malloc(soap, (size * sizeof(struct tt__VideoSourceConfiguration)));
    tempPtr = response->Configurations;
    if(tempPtr)
    {
        tempPtr->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Name)
        {
            uStrSafeCopy(tempPtr->Name, ONVIF_INFO_LENGTH, "VideoSourceConfig");
        }
        tempPtr->UseCount = 2;
        tempPtr->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->token)
        {
            uStrSafeCopy(tempPtr->token, ONVIF_INFO_LENGTH, "VideoSourceToken");
        }
        tempPtr->SourceToken = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->SourceToken)
        {
            snprintf(tempPtr->SourceToken, ONVIF_INFO_LENGTH, "VideoSource_%d", i);
        }
        tempPtr->Bounds = (struct tt__IntRectangle *)soap_malloc(soap, (size * sizeof(struct tt__IntRectangle)));
        if (tempPtr->Bounds)
        {
            tempPtr->Bounds->x = 0;
            tempPtr->Bounds->y = 0;
            tempPtr->Bounds->width = 1280;
            tempPtr->Bounds->height = 720;
        }

        tempPtr->Extension = NULL;
        tempPtr->ViewMode = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->ViewMode)
        {
            uStrSafeCopy(tempPtr->ViewMode, ONVIF_INFO_LENGTH, "");
        }
    }
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetVideoEncoderConfigurationsProcess(struct soap *soap, struct _trt__GetVideoEncoderConfigurations *request, struct _trt__GetVideoEncoderConfigurationsResponse *response)
{
    struct tt__VideoEncoderConfiguration *configurations = NULL;
    onvifVideoEncoderInfo_t profiles;
    int32_t size = 2;
    int32_t i = 0;

    //onvifLog("onvifServerGetVideoEncoderConfigurationsProcess.\n");

    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    // size = configGroupTotalNumberGet(CONFIG_VSOT_CAMM_MODULE, CONFIG_IM_VIDEO_STREAM_LIST);
    // if (size <= 0)
    // {
    //     return SOAP_OK;
    // }
    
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
        if (OK != onvifServerGetVideoEncoderProfile(i, &profiles))
        {
            continue;
        }

        configurations->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->Name)
        {
            uStrSafeCopy(configurations->Name, ONVIF_INFO_LENGTH, profiles.name);
        }

        configurations->UseCount = profiles.useCount;

        configurations->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->token)
        {
            uStrSafeCopy(configurations->token, ONVIF_INFO_LENGTH, profiles.token);
        }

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

        configurations->Multicast = (struct tt__MulticastConfiguration *)soap_malloc(soap, sizeof(struct tt__MulticastConfiguration));
        if (configurations->Multicast)
        {
            configurations->Multicast->Address = (struct tt__IPAddress *)soap_malloc(soap, sizeof(struct tt__IPAddress));
            if (configurations->Multicast->Address)
            {
                configurations->Multicast->Address->Type = tt__IPType__IPv4;
                configurations->Multicast->Address->IPv4Address = (char *)soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);
                if (configurations->Multicast->Address->IPv4Address)
                {
                    uStrSafeCopy(configurations->Multicast->Address->IPv4Address, sizeof(configurations->Multicast->Address->IPv4Address), "0.0.0.0");
                }
                configurations->Multicast->Address->IPv6Address = NULL;
            }
            configurations->Multicast->Port = 8860;
            configurations->Multicast->TTL = 1;
            configurations->Multicast->AutoStart = xsd__boolean__false_;
        }

        configurations->SessionTimeout = NULL;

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

STATIC soap_status onvifServerGetVideoSourceConfigurationProcess(struct soap *soap, struct _trt__GetVideoSourceConfiguration *request, struct _trt__GetVideoSourceConfigurationResponse *response)
{
    struct tt__VideoSourceConfiguration *tempPtr = NULL;
    int32_t index = 1;
    int32_t size = 1;
    
    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetVideoSourceConfigurationProcess.\n");

    response->Configuration = (struct tt__VideoSourceConfiguration *)soap_malloc(soap, sizeof(struct tt__VideoSourceConfiguration));
    tempPtr = response->Configuration;
    if (tempPtr)
    {
        tempPtr->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Name)
        {
            uStrSafeCopy(tempPtr->Name, ONVIF_INFO_LENGTH, "VideoSourceConfig");
        }
        tempPtr->UseCount = 2;
        tempPtr->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->token)
        {
            uStrSafeCopy(tempPtr->token, ONVIF_INFO_LENGTH, "VideoSourceToken");
        }
        tempPtr->SourceToken = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->SourceToken)
        {
            snprintf(tempPtr->SourceToken, ONVIF_INFO_LENGTH, "VideoSource_%d", index);
        }
        tempPtr->Bounds = (struct tt__IntRectangle *)soap_malloc(soap, (size * sizeof(struct tt__IntRectangle)));
        if (tempPtr->Bounds)
        {
            tempPtr->Bounds->x = 0;
            tempPtr->Bounds->y = 0;
            tempPtr->Bounds->width = 1280;
            tempPtr->Bounds->height = 720;
        }

        tempPtr->Extension = NULL;
        tempPtr->ViewMode = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->ViewMode)
        {
            uStrSafeCopy(tempPtr->ViewMode, ONVIF_INFO_LENGTH, "");
        }
    }
    return SOAP_OK;
}

STATIC soap_status onvifServerGetVideoEncoderConfigurationProcess(struct soap *soap, struct _trt__GetVideoEncoderConfiguration *request, struct _trt__GetVideoEncoderConfigurationResponse *response)
{
    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetVideoEncoderConfigurationProcess.\n");

    //response->Configuration = (struct tt__VideoEncoderConfiguration *)soap_malloc(soap, sizeof(struct tt__VideoEncoderConfiguration));
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetVideoSourceConfigurationOptionsProcess(struct soap *soap, struct _trt__GetVideoSourceConfigurationOptions *request, struct _trt__GetVideoSourceConfigurationOptionsResponse *response)
{
    int32_t size = 1;
    
    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetVideoSourceConfigurationOptionsProcess.\n");

    response->Options = (struct tt__VideoSourceConfigurationOptions *)soap_malloc(soap, sizeof(struct tt__VideoSourceConfigurationOptions));
    if (response->Options)
    {
        response->Options->BoundsRange = (struct tt__IntRectangleRange *)soap_malloc(soap, sizeof(struct tt__IntRectangleRange));
        if (response->Options->BoundsRange)
        {
            response->Options->BoundsRange->XRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
            if (response->Options->BoundsRange->XRange)
            {
                response->Options->BoundsRange->XRange->Min = 0;
                response->Options->BoundsRange->XRange->Max = 1280;
            }
            response->Options->BoundsRange->YRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
            if (response->Options->BoundsRange->XRange)
            {
                response->Options->BoundsRange->XRange->Min = 0;
                response->Options->BoundsRange->XRange->Max = 720;
            }
            response->Options->BoundsRange->WidthRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
            if (response->Options->BoundsRange->WidthRange)
            {
                response->Options->BoundsRange->WidthRange->Min = 0;
                response->Options->BoundsRange->WidthRange->Max = 1280;
            }
            response->Options->BoundsRange->HeightRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
            if (response->Options->BoundsRange->HeightRange)
            {
                response->Options->BoundsRange->HeightRange->Min = 0;
                response->Options->BoundsRange->HeightRange->Max = 720;
            }
        }

        size = 1;
        response->Options->__sizeVideoSourceTokensAvailable = size;
        response->Options->VideoSourceTokensAvailable = (char **)soap_malloc(soap, sizeof(char*)*size);
        if (response->Options->VideoSourceTokensAvailable)
        {
            response->Options->VideoSourceTokensAvailable[0] = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (response->Options->VideoSourceTokensAvailable[0])
            {
                uStrSafeCopy(response->Options->VideoSourceTokensAvailable[0], ONVIF_INFO_LENGTH, "VideoSourceToken");
            }
        }
        response->Options->Extension = NULL;
        response->Options->MaximumNumberOfProfiles = (int *)soap_malloc(soap, (sizeof(int)));
        if (response->Options->MaximumNumberOfProfiles)
        {
            *(response->Options->MaximumNumberOfProfiles) = 2;
        }
    }
    
    return SOAP_OK;
}

STATIC status_t onvifServerGetVideoStreamConfOptions(int32_t index, onvifVideoEncoderOptions_t *options)
{
    cameraStreamConfigOptions_t param;
    int32_t i = 0;

    if (NULL == options)
    {
        return ERROR;
    }
    
    memset(&param, 0, sizeof(cameraStreamConfigOptions_t));
    if (ERROR == onvifVideoStreamConfigOptionGet(0, index, &param))
    {
        return ERROR;
    }

    options->qualityRangeMin = param.u.h264Opt.qualityRangeMin;
    options->qualityRangeMax = param.u.h264Opt.qualityRangeMax;
    options->h264.govLengthRangeMin = param.u.h264Opt.govLengthRangeMin;
    options->h264.govLengthRangeMax = param.u.h264Opt.govLengthRangeMax;
    options->h264.frameRateRangeMin = param.u.h264Opt.frameRateRangeMin;
    options->h264.frameRateRangeMax = param.u.h264Opt.frameRateRangeMax;
    options->h264.encodingIntervalMin = param.u.h264Opt.encodingIntervalMin;
    options->h264.encodingIntervalMax = param.u.h264Opt.encodingIntervalMax;
    options->h264.sizeProfile = param.u.h264Opt.sizeProfile;
    for (i=0; i<options->h264.sizeProfile; i++)
    {
        options->h264.profiles[i] = param.u.h264Opt.profiles[i];
    }

    options->h264.sizeResolution = param.u.h264Opt.sizeResolution;
    for (i=0; i<options->h264.sizeResolution; i++)
    {
        options->h264.resolutions[i] = param.u.h264Opt.resolutions[i];
    }

    return OK;
}

STATIC soap_status onvifServerGetVideoEncoderConfigurationOptionsProcess(struct soap *soap, struct _trt__GetVideoEncoderConfigurationOptions *request, struct _trt__GetVideoEncoderConfigurationOptionsResponse *response)
{
    struct tt__VideoResolution *resolutionPtr = NULL;
    enum tt__H264Profile *profilePtr = NULL;
    onvifVideoEncoderOptions_t options;
    char *tempPtr = NULL;
    int32_t i = 0;
    int32_t size = 0;
    mmVideoSize_t vsize;

    //onvifLog("onvifServerGetVideoEncoderConfigurationOptionsProcess.\n");

    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    if (request->ProfileToken && NULL != (tempPtr=strstr(request->ProfileToken, ONVIF_STREAM_TOKEN)))
    {
        tempPtr += strlen(ONVIF_STREAM_TOKEN);
        i = atoi(tempPtr);
    }
    else if (request->ConfigurationToken && NULL != (tempPtr=strstr(request->ConfigurationToken, ONVIF_STREAM_TOKEN)))
    {
        tempPtr += strlen(ONVIF_STREAM_TOKEN);
        i = atoi(tempPtr);
    }
    else
    {
        onvifLog("onvifServerGetVideoEncoderConfigurationOptionsProcess param error.\n");
        return SOAP_OK;
    }

    response->Options = (struct tt__VideoEncoderConfigurationOptions *)soap_malloc(soap, sizeof(struct tt__VideoEncoderConfigurationOptions));
    if (response->Options)
    {
        memset(&options, 0, sizeof(onvifVideoEncoderOptions_t));
        onvifServerGetVideoStreamConfOptions(i, &options);
        
        response->Options->QualityRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
        if (response->Options->QualityRange)
        {
            response->Options->QualityRange->Min = options.qualityRangeMin;
            response->Options->QualityRange->Max = options.qualityRangeMax;
        }

        response->Options->JPEG = NULL;

        response->Options->MPEG4 = NULL;

        response->Options->H264 = (struct tt__H264Options *)soap_malloc(soap, sizeof(struct tt__H264Options));
        if (response->Options->H264)
        {
            size = options.h264.sizeResolution;
            response->Options->H264->__sizeResolutionsAvailable = size;
            response->Options->H264->ResolutionsAvailable = (struct tt__VideoResolution *)soap_malloc(soap, (size*sizeof(struct tt__VideoResolution)));
            resolutionPtr = response->Options->H264->ResolutionsAvailable;
            for (i=0; i<size; i++)
            {
                if (resolutionPtr)
                {
                    memset(&vsize, 0, sizeof(mmVideoSize_t));
                    onvifConvertResolutionToVsize(options.h264.resolutions[i], &vsize);
                    resolutionPtr->Width = vsize.width;
                    resolutionPtr->Height = vsize.height;
                }
                
                resolutionPtr++;
            }

            response->Options->H264->GovLengthRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
            if (response->Options->H264->GovLengthRange)
            {
                response->Options->H264->GovLengthRange->Min = options.h264.govLengthRangeMin;
                response->Options->H264->GovLengthRange->Max =options.h264.govLengthRangeMax;
            }

            response->Options->H264->FrameRateRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
            if (response->Options->H264->FrameRateRange)
            {
                response->Options->H264->FrameRateRange->Min = options.h264.frameRateRangeMin;
                response->Options->H264->FrameRateRange->Max = options.h264.frameRateRangeMax;
            }

            response->Options->H264->EncodingIntervalRange = (struct tt__IntRange *)soap_malloc(soap, sizeof(struct tt__IntRange));
            if (response->Options->H264->EncodingIntervalRange)
            {
                response->Options->H264->EncodingIntervalRange->Min = options.h264.encodingIntervalMin;
                response->Options->H264->EncodingIntervalRange->Max = options.h264.encodingIntervalMax;
            }

            size = options.h264.sizeProfile;
            response->Options->H264->__sizeH264ProfilesSupported = size;
            response->Options->H264->H264ProfilesSupported = (enum tt__H264Profile *)soap_malloc(soap, (size*sizeof(enum tt__H264Profile)));
            profilePtr = response->Options->H264->H264ProfilesSupported;

            for (i=0; i<size; i++)
            {
                if (profilePtr)
                {
                    *(profilePtr) = (enum tt__H264Profile)(options.h264.profiles[i]);
                }

                profilePtr++;
            }
            
        }
        
        response->Options->Extension = NULL;
    }
    
    return SOAP_OK;
}



STATIC soap_status onvifServerGetStreamUriProcess(struct soap *soap, struct _trt__GetStreamUri *request, struct _trt__GetStreamUriResponse *response)
{
    char uri[ONVIF_INFO_LENGTH];
    char *tempPtr = NULL;
    int32_t i = 0;
    
    if (NULL == soap || NULL == response || NULL == request)
    {
        return SOAP_OK;
    }
    //onvifLog("onvifServerGetStreamUriProcess .\n");
    if (request->ProfileToken && NULL != (tempPtr=strstr(request->ProfileToken, ONVIF_PROFILE_TOKEN)))
    {
        tempPtr += strlen(ONVIF_PROFILE_TOKEN);
        i = atoi(tempPtr);
    }
    else
    {
        onvifLog("onvifServerGetStreamUriProcess param error.\n");
        return SOAP_OK;
    }
    response->MediaUri = (struct tt__MediaUri *)soap_malloc(soap, sizeof(struct tt__MediaUri));
    if (response->MediaUri)
    {
        response->MediaUri->Uri = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->MediaUri->Uri)
        {
            memset(uri, 0, sizeof(uri));
            #ifdef __RTSP_SUPPORT__
            if (OK == rtspServerUrlGet(uri, ONVIF_INFO_LENGTH, i))
            {
                uStrSafeCopy(response->MediaUri->Uri, ONVIF_INFO_LENGTH, uri);
            }
            #endif
        }
        
        response->MediaUri->InvalidAfterConnect = xsd__boolean__false_;
        response->MediaUri->InvalidAfterReboot = xsd__boolean__false_;
        response->MediaUri->Timeout = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->MediaUri->Timeout)
        {
            uStrSafeCopy(response->MediaUri->Timeout, ONVIF_INFO_LENGTH, "PT10S");
        }
    }
    
    return SOAP_OK;
}

STATIC status_t imVideoSnapshotUrlGet(char *url, int32_t size)
{
    struct in_addr addr;
    char strIp[64];
    char itemName[60];
    char pwd[60];
    char usr[60];

    memset(&addr, 0, sizeof(struct in_addr));
    addr.s_addr = nmGetActiveNonVirtualIp(NULL);
    inet_ntoa_b(addr, strIp);

    memset(itemName, 0, sizeof(itemName));
    memset(usr, 0, sizeof(usr));
    snprintf(itemName, sizeof(itemName), "%s1 %s", MMI_ACCOUNT_PREFIX, MMI_ACCOUNT_NAME);
    configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, usr, sizeof(usr));

    memset(itemName, 0, sizeof(itemName));
    memset(pwd, 0, sizeof(pwd));
    snprintf(itemName, sizeof(itemName), "%s1 %s", MMI_ACCOUNT_PREFIX, MMI_ACCOUNT_PASSWORD);
    configItemValueGetWithLen(MMI_CONF_TABLE_HEAD, MMI_ACCOUNT_TABLE_HEAD, itemName, pwd, sizeof(pwd));
    
    /*http://admin:admin@172.16.5.39/cgi-bin/mjpeg*/
    snprintf(url, size, "http://%s:%s@%s/cgi-bin/snapShot?", usr, pwd, strIp);

    return OK;
    
}

STATIC soap_status onvifServerGetSnapshotUriProcess(struct soap *soap, struct _trt__GetSnapshotUri *request, struct _trt__GetSnapshotUriResponse *response)
{
    char uri[ONVIF_INFO_LENGTH];
    
    if (NULL == soap || NULL == request)
    {
        return SOAP_OK;
    }
    //onvifLog("onvifServerGetSnapshotUriProcess .\n");
    response->MediaUri = (struct tt__MediaUri *)soap_malloc(soap, sizeof(struct tt__MediaUri));
    if (response->MediaUri)
    {
        response->MediaUri->Uri = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->MediaUri->Uri)
        {
            memset(uri, 0, sizeof(uri));
            if (OK == imVideoSnapshotUrlGet(uri, sizeof(uri)))
            {
                uStrSafeCopy(response->MediaUri->Uri, ONVIF_INFO_LENGTH, uri);
            }
        }
        
        response->MediaUri->InvalidAfterConnect = xsd__boolean__false_;
        response->MediaUri->InvalidAfterReboot = xsd__boolean__false_;
        response->MediaUri->Timeout = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->MediaUri->Timeout)
        {
            uStrSafeCopy(response->MediaUri->Timeout, ONVIF_INFO_LENGTH, "PT0S");
        }
    }

    return SOAP_OK;
}

STATIC soap_status onvifServerTimgGetPresetsProcess(struct soap *soap, struct _timg__GetPresets *request, struct _timg__GetPresetsResponse *response)
{
    if (NULL == soap || NULL == request)
    {
        return SOAP_OK;
    }

    return SOAP_OK;
}


STATIC soap_status onvifServerTimgGetOptionsProcess(struct soap *soap, struct _timg__GetOptions *request, struct _timg__GetOptionsResponse *response)
{
    if (NULL == soap || NULL == request)
    {
        return SOAP_OK;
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

STATIC soap_status onvifServerGetAudioOutputConfigurationsProcess(struct soap *soap, struct _trt__GetAudioOutputConfigurations *request, struct _trt__GetAudioOutputConfigurationsResponse *response)
{
    struct tt__AudioOutputConfiguration *tempPtr = NULL;
    int32_t size = 1;
    if (NULL == soap || NULL == request || NULL == response)
    {
        return SOAP_OK;
    }

    response->__sizeConfigurations = size;
    response->Configurations = (struct tt__AudioOutputConfiguration *)soap_malloc(soap, (size * sizeof(struct tt__AudioOutputConfiguration)));
    tempPtr = response->Configurations;

    if(tempPtr)
    {
        tempPtr->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Name)
        {
            uStrSafeCopy(tempPtr->Name, ONVIF_INFO_LENGTH, "AudioOutputConfig");
        }

        tempPtr->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->token)
        {
            uStrSafeCopy(tempPtr->token, ONVIF_INFO_LENGTH, "AudioOutputConfig_Token");
        }

        tempPtr->OutputToken = NULL;
        tempPtr->SendPrimacy = NULL;

    }

    return SOAP_OK;
}

STATIC soap_status onvifServerAddAudioOutputConfigurationProcess(struct soap *s, struct _trt__AddAudioOutputConfiguration *request, struct _trt__AddAudioOutputConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerAddAudioDecoderConfigurationProcess(struct soap *s, struct _trt__AddAudioDecoderConfiguration *request, struct _trt__AddAudioDecoderConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetAudioDecoderConfigurationOptionsProcess(struct soap *s, struct _trt__GetAudioDecoderConfigurationOptions *request, struct _trt__GetAudioDecoderConfigurationOptionsResponse *response)
{
    int32_t size = 1;

    if (NULL == s || NULL == request || NULL == response)
    {
        return SOAP_OK;
    }

    response->Options = (struct tt__AudioDecoderConfigurationOptions *)soap_malloc(s, (size * sizeof(struct tt__AudioDecoderConfigurationOptions)));
    if (response->Options)
    {
        response->Options->AACDecOptions = NULL;
        response->Options->G726DecOptions = NULL;
        response->Options->Extension = NULL;
        response->Options->G711DecOptions = (struct tt__G711DecOptions *)soap_malloc(s, sizeof(struct tt__G711DecOptions));
        if (response->Options->G711DecOptions)
        {
            response->Options->G711DecOptions->Bitrate = (struct tt__IntItems *)soap_malloc(s, sizeof(struct tt__IntItems));
            if (response->Options->G711DecOptions->Bitrate)
            {
                response->Options->G711DecOptions->Bitrate->__sizeItems = 1;
                response->Options->G711DecOptions->Bitrate->Items = (int *)soap_malloc(s, sizeof(int));
                if (response->Options->G711DecOptions->Bitrate->Items)
                {
                    *(response->Options->G711DecOptions->Bitrate->Items) = 64;
                }
                
            }
            response->Options->G711DecOptions->SampleRateRange = (struct tt__IntItems *)soap_malloc(s, sizeof(struct tt__IntItems));
            if (response->Options->G711DecOptions->SampleRateRange)
            {
                response->Options->G711DecOptions->SampleRateRange->__sizeItems = 1;
                response->Options->G711DecOptions->SampleRateRange->Items = (int *)soap_malloc(s, sizeof(int));
                if (response->Options->G711DecOptions->SampleRateRange->Items)
                {
                    *(response->Options->G711DecOptions->SampleRateRange->Items) = 8;
                }
            }
        }

    }


    return SOAP_OK;
}
STATIC soap_status onvifServerGetCompatibleAudioDecoderConfigurationsProcess(struct soap *s, struct _trt__GetCompatibleAudioDecoderConfigurations *request, struct _trt__GetCompatibleAudioDecoderConfigurationsResponse *response)
{
    struct tt__AudioDecoderConfiguration *tempPtr = NULL;
    int32_t size = 1;

    if (NULL == s || NULL == request || NULL == response)
    {
        return SOAP_OK;
    }

    response->__sizeConfigurations = size;
    response->Configurations = (struct tt__AudioDecoderConfiguration *)soap_malloc(s, (size * sizeof(struct tt__AudioDecoderConfiguration)));
    tempPtr = response->Configurations;
    if (tempPtr)
    {
        tempPtr->Name = (char *)soap_malloc(s, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Name)
        {
            uStrSafeCopy(tempPtr->Name, ONVIF_INFO_LENGTH, "GetCompatibleAudioDecoderConfigurations");
        }

        tempPtr->token = (char *)soap_malloc(s, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->token)
        {
            uStrSafeCopy(tempPtr->token, ONVIF_INFO_LENGTH, "GetCompatibleAudioDecoderConfigurations");
        }
        tempPtr->UseCount = 1;

    }

    return SOAP_OK;
}

STATIC soap_status onvifServerGetAudioSourcesProcess(struct soap *soap, struct _trt__GetAudioSources *request, struct _trt__GetAudioSourcesResponse *response)
{
    struct tt__AudioSource *tempPtr = NULL;
    int32_t size = ONVIF_AUDIO_STREAM_NUM, i = 0;
    onvifAudioSourceInfo_t profiles;
    
    if (NULL == response || NULL == soap)
    {
        return SOAP_OK;
    }

    //onvifLog("onvifServerGetAudioSourcesProcess .\n");
    response->__sizeAudioSources = size;
    response->AudioSources = (struct tt__AudioSource *)soap_malloc(soap, (sizeof(struct tt__AudioSource)*size));
    tempPtr = response->AudioSources;

    for (i = 0; i < size; i++)
    {
        if (NULL == tempPtr)
        {
            break;
        }

        memset(&profiles, 0, sizeof(profiles));
        if (OK != onvifServerGetAudioSourceProfile(i, &profiles))
        {
            continue;
        }

        tempPtr->token = (char *)soap_malloc(soap, sizeof(char) *ONVIF_TOKEN_LEN);
        if (tempPtr->token)
        {
            snprintf(tempPtr->token, ONVIF_TOKEN_LEN, "%s", profiles.sourceToken);
        }
        tempPtr->Channels = 1;

        tempPtr++;
    }

    return SOAP_OK;
}

STATIC soap_status onvifServerGetAudioEncoderConfigurationsProcess(struct soap *soap, struct _trt__GetAudioEncoderConfigurations *request, struct _trt__GetAudioEncoderConfigurationsResponse *response)
{
    int size = ONVIF_AUDIO_STREAM_NUM, i = 0;
    struct tt__AudioEncoderConfiguration *configurations = NULL;
    onvifAudioEncoderInfo_t profiles;

    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }
    response->__sizeConfigurations = size;

    response->Configurations = (struct tt__AudioEncoderConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioEncoderConfiguration)*size);
    configurations = response->Configurations;
    for (i = 0; i < size; i++)
    {
        if (NULL == configurations)
        {
            break;
        }

        memset(&profiles, 0, sizeof(profiles));
        if (OK != onvifServerGetAudioEncoderProfile(i, &profiles))
        {
            continue;
        }

        configurations->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->Name)
        {
            uStrSafeCopy(configurations->Name, ONVIF_INFO_LENGTH, profiles.name);
        }

        configurations->UseCount = profiles.useCount;

        configurations->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->token)
        {
            uStrSafeCopy(configurations->token, ONVIF_INFO_LENGTH, profiles.token);
        }
        configurations->Encoding = tt__AudioEncoding__G711;
        configurations->Bitrate = profiles.Bitrate;
        configurations->SampleRate = profiles.SampleRate;
        configurations->SessionTimeout = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->SessionTimeout)
        {
            uStrSafeCopy(configurations->SessionTimeout, ONVIF_INFO_LENGTH, "PT0S");
        }
        configurations->Multicast = (struct tt__MulticastConfiguration *)soap_malloc(soap, sizeof(struct tt__MulticastConfiguration));
        if (configurations->Multicast)
        {
            configurations->Multicast->Address = (struct tt__IPAddress *)soap_malloc(soap, sizeof(struct tt__IPAddress));
            if (configurations->Multicast->Address)
            {
                configurations->Multicast->Address->Type = tt__IPType__IPv4;
                configurations->Multicast->Address->IPv4Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                uStrSafeCopy(configurations->Multicast->Address->IPv4Address, ONVIF_INFO_LENGTH, "0.0.0.0");
                configurations->Multicast->Address->IPv6Address = NULL;
            }
            configurations->Multicast->Port = 0;
            configurations->Multicast->TTL = 0;
            configurations->Multicast->AutoStart = xsd__boolean__false_;
        }
        configurations++;
    }
    return SOAP_OK;
}
STATIC soap_status onvifServerGetAudioEncoderConfigurationProcess(struct soap *soap, struct _trt__GetAudioEncoderConfiguration *request, struct _trt__GetAudioEncoderConfigurationResponse *response)
{
    int i = 0;
    struct tt__AudioEncoderConfiguration *configurations = NULL;
    onvifAudioEncoderInfo_t profiles;
    char *tempPtr = NULL;
    int32_t index = 0;

    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    response->Configuration = (struct tt__AudioEncoderConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioEncoderConfiguration));
    configurations = response->Configuration;

    tempPtr = strstr(request->ConfigurationToken, ONVIF_AUDIO_ENCODER_TOKEN);
    if (NULL == tempPtr)
    {
        return SOAP_OK;
    }

    tempPtr += strlen(ONVIF_AUDIO_ENCODER_TOKEN);
    index = atoi(tempPtr);
    if (index<=0 )
    {
        return SOAP_OK;
    }

    memset(&profiles, 0, sizeof(profiles));
    index = atoi(tempPtr);

    memset(&profiles, 0, sizeof(profiles));
    onvifServerGetAudioEncoderProfile(index-1, &profiles);

    configurations->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (configurations->Name)
    {
        uStrSafeCopy(configurations->Name, ONVIF_INFO_LENGTH, profiles.name);
    }

    configurations->UseCount = profiles.useCount;

    configurations->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (configurations->token)
    {
        uStrSafeCopy(configurations->token, ONVIF_INFO_LENGTH, profiles.token);
    }
    configurations->Encoding = tt__AudioEncoding__G711;
    configurations->Bitrate = profiles.Bitrate;
    configurations->SampleRate = profiles.SampleRate;
    configurations->SessionTimeout = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (configurations->SessionTimeout)
    {
        uStrSafeCopy(configurations->SessionTimeout, ONVIF_INFO_LENGTH, "PT0S");
    }
    configurations->Multicast = (struct tt__MulticastConfiguration *)soap_malloc(soap, sizeof(struct tt__MulticastConfiguration));
    if (configurations->Multicast)
    {
        configurations->Multicast->Address = (struct tt__IPAddress *)soap_malloc(soap, sizeof(struct tt__IPAddress));
        if (configurations->Multicast->Address)
        {
            configurations->Multicast->Address->Type = tt__IPType__IPv4;
            configurations->Multicast->Address->IPv4Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            uStrSafeCopy(configurations->Multicast->Address->IPv4Address, ONVIF_INFO_LENGTH, "0.0.0.0");
            configurations->Multicast->Address->IPv6Address = NULL;
        }
        configurations->Multicast->Port = 0;
        configurations->Multicast->TTL = 0;
        configurations->Multicast->AutoStart = xsd__boolean__false_;
    }
    return SOAP_OK;
}
STATIC soap_status onvifServerGetAudioEncoderConfigurationOptionsProcess(struct soap *soap, struct _trt__GetAudioEncoderConfigurationOptions *request, struct _trt__GetAudioEncoderConfigurationOptionsResponse *response)
{
    int32_t size = 1;
    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    response->Options = (struct tt__AudioEncoderConfigurationOptions *)soap_malloc(soap, sizeof(struct tt__AudioEncoderConfigurationOptions));
    if (response->Options)
    {
        response->Options->__sizeOptions = size;
        response->Options->Options =  (struct tt__AudioEncoderConfigurationOption *)soap_malloc(soap, sizeof(struct tt__AudioEncoderConfigurationOption));
        if (response->Options->Options)
        {
            response->Options->Options->Encoding = tt__AudioEncoding__G711;
            response->Options->Options->BitrateList = (struct tt__IntList *)soap_malloc(soap, sizeof(struct tt__IntList));
            if (response->Options->Options->BitrateList)
            {
                response->Options->Options->BitrateList->Items = (int *)soap_malloc(soap, sizeof(int));
                if (response->Options->Options->BitrateList->Items)
                {
                    *(response->Options->Options->BitrateList->Items) = 64;
                    response->Options->Options->BitrateList->__sizeItems = 1;
                }
                
            }
            response->Options->Options->SampleRateList = (struct tt__IntList *)soap_malloc(soap, sizeof(struct tt__IntList));
            if (response->Options->Options->SampleRateList)
            {
                response->Options->Options->SampleRateList->Items = (int *)soap_malloc(soap, sizeof(int));
                if (response->Options->Options->SampleRateList->Items)
                {
                    *(response->Options->Options->SampleRateList->Items) = 8;
                    response->Options->Options->SampleRateList->__sizeItems = 1;
                }
            }
            response->Options->Options->__size = 1;
            response->Options->Options->__any = NULL;
            response->Options->Options->__anyAttribute = NULL;

        }
        response->Options->__anyAttribute = NULL;
    }
    return SOAP_OK;
}

STATIC soap_status onvifServerGetAudioSourceConfigurationsProcess(struct soap *soap, struct _trt__GetAudioSourceConfigurations *request, struct _trt__GetAudioSourceConfigurationsResponse *response)
{
    int32_t size = ONVIF_AUDIO_STREAM_NUM, i = 0;
    struct tt__AudioSourceConfiguration *configurations = NULL;
    onvifAudioSourceInfo_t profiles;

    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }
    response->__sizeConfigurations = size;
    response->Configurations = (struct tt__AudioSourceConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioSourceConfiguration)*size);
    configurations = response->Configurations;
    for (i = 0; i < size; i++)
    {
        if (NULL == configurations)
        {
            break;
        }

        memset(&profiles, 0, sizeof(profiles));
        if (OK != onvifServerGetAudioSourceProfile(i, &profiles))
        {
            continue;
        }

        configurations->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->Name)
        {
            uStrSafeCopy(configurations->Name, ONVIF_INFO_LENGTH, profiles.name);
        }

        configurations->UseCount = profiles.UseCount;

        configurations->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->token)
        {
            uStrSafeCopy(configurations->token, ONVIF_INFO_LENGTH, profiles.token);
        }
        configurations->SourceToken = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->SourceToken)
        {
            uStrSafeCopy(configurations->SourceToken, ONVIF_INFO_LENGTH, profiles.sourceToken);
        }
        configurations++;
    }
    
    return SOAP_OK;
}
STATIC soap_status onvifServerGetAudioSourceConfigurationProcess(struct soap *soap, struct _trt__GetAudioSourceConfiguration *request, struct _trt__GetAudioSourceConfigurationResponse *response)
{
    int32_t i = 0;
    char *tempPtr = NULL;
    int32_t index = 0;
    struct tt__AudioSourceConfiguration *configurations = NULL;
    onvifAudioSourceInfo_t profiles;

    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }
    response->Configuration = (struct tt__AudioSourceConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioSourceConfiguration));
    configurations = response->Configuration;

    tempPtr = strstr(request->ConfigurationToken, ONVIF_AUDIO_SOURCE_TOKEN);
    if (NULL == tempPtr)
    {
        return SOAP_OK;
    }

    tempPtr += strlen(ONVIF_AUDIO_SOURCE_TOKEN);
    index = atoi(tempPtr);
    if (index<=0 )
    {
        return SOAP_OK;
    }

    memset(&profiles, 0, sizeof(profiles));
    index = atoi(tempPtr);
    onvifServerGetAudioSourceProfile(index-1, &profiles);

    configurations->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (configurations->Name)
    {
        uStrSafeCopy(configurations->Name, ONVIF_INFO_LENGTH, profiles.name);
    }

    configurations->UseCount = profiles.UseCount;

    configurations->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (configurations->token)
    {
        uStrSafeCopy(configurations->token, ONVIF_INFO_LENGTH, profiles.token);
    }
    configurations->SourceToken = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
    if (configurations->SourceToken)
    {
        uStrSafeCopy(configurations->SourceToken, ONVIF_INFO_LENGTH, profiles.sourceToken);
    }

    return SOAP_OK;
}

STATIC soap_status onvifServerGetAudioSourceConfigurationOptionsProcess(struct soap *soap, struct _trt__GetAudioSourceConfigurationOptions *request, struct _trt__GetAudioSourceConfigurationOptionsResponse *response)
{
    char *tempPtr = NULL;
    int32_t index = 0;
    struct tt__AudioSourceConfigurationOptions *options = NULL;
    onvifAudioSourceInfo_t audioSource = {0};


    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    tempPtr = strstr(request->ConfigurationToken, ONVIF_AUDIO_SOURCE_TOKEN);
    if (NULL == tempPtr)
    {
        return SOAP_OK;
    }

    tempPtr += strlen(ONVIF_AUDIO_SOURCE_TOKEN);
    index = atoi(tempPtr);
    if (index<=0 )
    {
        return SOAP_OK;
    }
    onvifServerGetAudioSourceProfile(index-1, &audioSource);

    response->Options = (struct tt__AudioSourceConfigurationOptions *)soap_malloc(soap, sizeof(struct tt__AudioSourceConfigurationOptions));
    options = response->Options;
    if (options)
    {
        options->__sizeInputTokensAvailable = 1;
        options->InputTokensAvailable = (char **)soap_malloc(soap, sizeof(char*)*ONVIF_INFO_LENGTH);
        if (options->InputTokensAvailable)
        {
            options->InputTokensAvailable[0] = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
            if (options->InputTokensAvailable[0])
            {
                uStrSafeCopy(options->InputTokensAvailable[0], ONVIF_INFO_LENGTH, audioSource.sourceToken);
            }
        }
        options->Extension = NULL;
    }
    return SOAP_OK;
}

STATIC soap_status onvifServerAddAudioSourceConfigurationProcess(struct soap *soap, struct _trt__AddAudioSourceConfiguration *request, struct _trt__AddAudioSourceConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerAddAudioEncoderConfigurationProcess(struct soap *soap, struct _trt__AddAudioEncoderConfiguration *request, struct _trt__AddAudioEncoderConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerRemoveAudioEncoderConfigurationProcess(struct soap *soap, struct _trt__RemoveAudioEncoderConfiguration *trt__RemoveAudioEncoderConfiguration, struct _trt__RemoveAudioEncoderConfigurationResponse *trt__RemoveAudioEncoderConfigurationResponse)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerRemoveAudioSourceConfigurationProcess(struct soap *soap, struct _trt__RemoveAudioSourceConfiguration *trt__RemoveAudioSourceConfiguration, struct _trt__RemoveAudioSourceConfigurationResponse *trt__RemoveAudioSourceConfigurationResponse)
{
    onvifLog("onvifServerRemoveVideoSourceConfigurationProcess.\n");
    return SOAP_OK;
}

STATIC soap_status onvifServerSetAudioSourceConfigurationProcess(struct soap *soap, struct _trt__SetAudioSourceConfiguration *request, struct _trt__SetAudioSourceConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerSetAudioEncoderConfigurationProcess(struct soap *soap, struct _trt__SetAudioEncoderConfiguration *request, struct _trt__SetAudioEncoderConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetCompatibleAudioEncoderConfigurationsProcess(struct soap *soap, struct _trt__GetCompatibleAudioEncoderConfigurations *request, struct _trt__GetCompatibleAudioEncoderConfigurationsResponse *response)
{
    int size = ONVIF_AUDIO_STREAM_NUM, i = 0;
    struct tt__AudioEncoderConfiguration *configurations = NULL;
    onvifAudioEncoderInfo_t profiles;

    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }
    response->__sizeConfigurations = size;

    response->Configurations = (struct tt__AudioEncoderConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioEncoderConfiguration)*size);
    configurations = response->Configurations;
    for (i = 0; i < size; i++)
    {
        if (NULL == configurations)
        {
            break;
        }

        memset(&profiles, 0, sizeof(profiles));
        if (OK != onvifServerGetAudioEncoderProfile(i, &profiles))
        {
            continue;
        }

        configurations->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->Name)
        {
            uStrSafeCopy(configurations->Name, ONVIF_INFO_LENGTH, profiles.name);
        }

        configurations->UseCount = profiles.useCount;

        configurations->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->token)
        {
            uStrSafeCopy(configurations->token, ONVIF_INFO_LENGTH, profiles.token);
        }
        configurations->Encoding = tt__AudioEncoding__G711;
        configurations->Bitrate = profiles.Bitrate;
        configurations->SampleRate = profiles.SampleRate;
        configurations->SessionTimeout = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->SessionTimeout)
        {
            uStrSafeCopy(configurations->SessionTimeout, ONVIF_INFO_LENGTH, "PT0S");
        }
        configurations->Multicast = (struct tt__MulticastConfiguration *)soap_malloc(soap, sizeof(struct tt__MulticastConfiguration));
        if (configurations->Multicast)
        {
            configurations->Multicast->Address = (struct tt__IPAddress *)soap_malloc(soap, sizeof(struct tt__IPAddress));
            if (configurations->Multicast->Address)
            {
                configurations->Multicast->Address->Type = tt__IPType__IPv4;
                configurations->Multicast->Address->IPv4Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                uStrSafeCopy(configurations->Multicast->Address->IPv4Address, ONVIF_INFO_LENGTH, "0.0.0.0");
                configurations->Multicast->Address->IPv6Address = NULL;
            }
            configurations->Multicast->Port = 0;
            configurations->Multicast->TTL = 0;
            configurations->Multicast->AutoStart = xsd__boolean__false_;
        }
        configurations++;
    }

    return SOAP_OK;
}

STATIC soap_status onvifServerGetMetadataConfigurationOptionsProcess(struct soap *soap, struct _trt__GetMetadataConfigurationOptions *request, struct _trt__GetMetadataConfigurationOptionsResponse *response)
{
    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }
    response->Options = (struct tt__MetadataConfigurationOptions *)soap_malloc(soap, sizeof(struct tt__MetadataConfigurationOptions));
    if (response->Options)
    {
        response->Options->PTZStatusFilterOptions = (struct tt__PTZStatusFilterOptions *)soap_malloc(soap, sizeof(struct tt__PTZStatusFilterOptions));
        if (response->Options->PTZStatusFilterOptions)
        {
            response->Options->PTZStatusFilterOptions->PanTiltStatusSupported = xsd__boolean__false_;
            response->Options->PTZStatusFilterOptions->ZoomStatusSupported = xsd__boolean__false_;
            response->Options->PTZStatusFilterOptions->PanTiltPositionSupported = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Options->PTZStatusFilterOptions->PanTiltPositionSupported)
            {
                *(response->Options->PTZStatusFilterOptions->PanTiltPositionSupported) = xsd__boolean__false_;
            }

            response->Options->PTZStatusFilterOptions->ZoomPositionSupported = (enum xsd__boolean *)soap_malloc(soap, sizeof(enum xsd__boolean));
            if (response->Options->PTZStatusFilterOptions->ZoomPositionSupported)
            {
                *(response->Options->PTZStatusFilterOptions->ZoomPositionSupported) = xsd__boolean__false_;
            }

            response->Options->PTZStatusFilterOptions->Extension = NULL;
        }

        response->Options->Extension = NULL;
        response->Options->GeoLocation = NULL;
    }
    return SOAP_OK;
}

STATIC soap_status onvifServerGetMetadataConfigurationsProcess(struct soap *soap, struct _trt__GetMetadataConfigurations *request, struct _trt__GetMetadataConfigurationsResponse *response)
{
    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }
    response->__sizeConfigurations = 1;
    response->Configurations = (struct tt__MetadataConfiguration *)soap_malloc(soap, sizeof(struct tt__MetadataConfiguration));
    if (response->Configurations)
    {
        response->Configurations->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if ( response->Configurations->Name)
        {
            uStrSafeCopy( response->Configurations->Name, ONVIF_INFO_LENGTH, "MetadataConfigurations_1");
        }

        response->Configurations->UseCount = 1;

        response->Configurations->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if ( response->Configurations->token)
        {
            uStrSafeCopy( response->Configurations->token, ONVIF_INFO_LENGTH, "MetadataConfigurationsToken_1");
        }
        response->Configurations->SessionTimeout = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if ( response->Configurations->SessionTimeout)
        {
            uStrSafeCopy( response->Configurations->SessionTimeout, ONVIF_INFO_LENGTH, "PT0S");
        }
        response->Configurations->Multicast = (struct tt__MulticastConfiguration *)soap_malloc(soap, sizeof(struct tt__MulticastConfiguration));
        if (response->Configurations->Multicast)
        {
            response->Configurations->Multicast->Address = (struct tt__IPAddress *)soap_malloc(soap, sizeof(struct tt__IPAddress));
            if (response->Configurations->Multicast->Address)
            {
                response->Configurations->Multicast->Address->Type = tt__IPType__IPv4;
                response->Configurations->Multicast->Address->IPv4Address = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
                uStrSafeCopy(response->Configurations->Multicast->Address->IPv4Address, ONVIF_INFO_LENGTH, "0.0.0.0");
                response->Configurations->Multicast->Address->IPv6Address = NULL;
            }
            response->Configurations->Multicast->Port = 0;
            response->Configurations->Multicast->TTL = 0;
            response->Configurations->Multicast->AutoStart = xsd__boolean__false_;
        }
        response->Configurations->PTZStatus = NULL;
        response->Configurations->Events = NULL;
        response->Configurations->Analytics = NULL;
        response->Configurations->AnalyticsEngineConfiguration = NULL;
        response->Configurations->Extension = NULL;
        response->Configurations->CompressionType = NULL;
        response->Configurations->GeoLocation = NULL;
    }
    return SOAP_OK;
}

STATIC soap_status onvifServerAddMetadataConfigurationProcess(struct soap *soap, struct _trt__AddMetadataConfiguration *request, struct _trt__AddMetadataConfigurationResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetAudioDecoderConfigurationsProcess(struct soap *soap, struct _trt__GetAudioDecoderConfigurations *request, struct _trt__GetAudioDecoderConfigurationsResponse *response)
{
    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    response->__sizeConfigurations = 1;
    response->Configurations = (struct tt__AudioDecoderConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioDecoderConfiguration));
    if (response->Configurations)
    {
        response->Configurations->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if ( response->Configurations->Name)
        {
            uStrSafeCopy( response->Configurations->Name, ONVIF_INFO_LENGTH, "AudioDecoderConfigurations_1");
        }

        response->Configurations->UseCount = 1;

        response->Configurations->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if ( response->Configurations->token)
        {
            uStrSafeCopy( response->Configurations->token, ONVIF_INFO_LENGTH, "AudioDecoderToken_1");
        }
    }
    return SOAP_OK;
}

STATIC soap_status onvifServerGetCompatibleAudioSourceConfigurationsProcess(struct soap *soap, struct _trt__GetCompatibleAudioSourceConfigurations *request, struct _trt__GetCompatibleAudioSourceConfigurationsResponse *response)
{
    int32_t size = ONVIF_AUDIO_STREAM_NUM, i = 0;
    struct tt__AudioSourceConfiguration *configurations = NULL;
    onvifAudioSourceInfo_t profiles;

    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }
    response->__sizeConfigurations = size;
    response->Configurations = (struct tt__AudioSourceConfiguration *)soap_malloc(soap, sizeof(struct tt__AudioSourceConfiguration)*size);
    configurations = response->Configurations;
    for (i = 0; i < size; i++)
    {
        if (NULL == configurations)
        {
            break;
        }

        memset(&profiles, 0, sizeof(profiles));
        if (OK != onvifServerGetAudioSourceProfile(i, &profiles))
        {
            continue;
        }

        configurations->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->Name)
        {
            uStrSafeCopy(configurations->Name, ONVIF_INFO_LENGTH, profiles.name);
        }

        configurations->UseCount = profiles.UseCount;

        configurations->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->token)
        {
            uStrSafeCopy(configurations->token, ONVIF_INFO_LENGTH, profiles.token);
        }
        configurations->SourceToken = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (configurations->SourceToken)
        {
            uStrSafeCopy(configurations->SourceToken, ONVIF_INFO_LENGTH, profiles.sourceToken);
        }
        configurations++;
    }
    
    return SOAP_OK;
}
STATIC soap_status onvifServerGetAudioOutputsProcess(struct soap *soap, struct _trt__GetAudioOutputs *request, struct _trt__GetAudioOutputsResponse *response)
{
    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    response->__sizeAudioOutputs = 1;
    response->AudioOutputs = (struct tt__AudioOutput *)soap_malloc(soap, sizeof(struct tt__AudioOutput));
    if (response->AudioOutputs)
    {
        response->AudioOutputs->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (response->AudioOutputs->token)
        {
            uStrSafeCopy(response->AudioOutputs->token, ONVIF_INFO_LENGTH, "AudioOutputsToken_1");
        }
    }

    return SOAP_OK;
}

STATIC soap_status onvifServerGetCompatibleAudioOutputConfigurationsProcess(struct soap *soap, struct _trt__GetCompatibleAudioOutputConfigurations *request, struct _trt__GetCompatibleAudioOutputConfigurationsResponse *response)
{
    struct tt__AudioOutputConfiguration *tempPtr = NULL;
    int32_t size = 1;
    if (NULL == soap || NULL==request || NULL == response)
    {
        return SOAP_OK;
    }

    response->__sizeConfigurations = size;
    response->Configurations = (struct tt__AudioOutputConfiguration *)soap_malloc(soap, (size * sizeof(struct tt__AudioOutputConfiguration)));
    tempPtr = response->Configurations;

    if(tempPtr)
    {
        tempPtr->Name = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->Name)
        {
            uStrSafeCopy(tempPtr->Name, ONVIF_INFO_LENGTH, "AudioOutputConfig");
        }

        tempPtr->token = (char *)soap_malloc(soap, sizeof(char)*ONVIF_INFO_LENGTH);
        if (tempPtr->token)
        {
            uStrSafeCopy(tempPtr->token, ONVIF_INFO_LENGTH, "AudioOutputConfig_Token");
        }
        tempPtr->UseCount = 1;
        tempPtr->OutputToken = NULL;
        tempPtr->SendPrimacy = NULL;
        tempPtr->OutputLevel = 50;
    }

    return SOAP_OK;
}
status_t onvifServerCbRegister()
{
    onvifSvrSetAuthInfoFuncRegister((onvifSvrSoapAuthInfoFuncPtr)onvifServerSetAuthInfo);
    onvifSvrWsddProbeFuncRegister((onvifSvrWsddProbeFuncPtr)onvifSvrWsddProbeFunc);
    onvifSvrTdsGetServicesFuncRegister((onvifSvrTdsGetServicesFuncPtr)onvifServerGetServicesProcess);
    onvifSvrTdsGetServiceCapabilitiesFuncRegister((onvifSvrTdsGetServiceCapabilitiesFuncPtr)onvifServerGetServiceCapabilitiesProcess);
    onvifSvrTdsGetDeviceInformationFuncRegister((onvifSvrTdsGetDeviceInformationFuncPtr)onvifServerGetDeviceInformationProcess);
    onvifSvrTdsSetSystemDateAndTimeFuncRegister((onvifSvrTdsSetSystemDateAndTimeFuncPtr) onvifServerSetSystemDateAndTimeProcess);
    onvifSvrTdsGetSystemDateAndTimeFuncRegister((onvifSvrTdsGetSystemDateAndTimeFuncPtr)onvifServerGetSystemDateAndTimeProcess);
    onvifSvrTdsSystemRebootFuncRegister((onvifSvrTdsSystemRebootFuncPtr)onvifServerSystemRebootProcess);
    onvifSvrTdsGetScopesFuncRegister((onvifSvrTdsGetScopesFuncPtr)onvifServerGetScopesProcess);
    onvifSvrTdsSetScopesFuncRegister((onvifSvrTdsSetScopesFuncPtr)onvifServerSetScopesProcess);
    onvifSvrTdsGetDiscoveryModeFuncRegister((onvifSvrTdsGetDiscoveryModeFuncPtr)onvifServerGetDiscoveryModeProcess);
    onvifSvrTdsGetUsersFuncRegister((onvifSvrTdsGetUsersFuncPtr)onvifServerGetUsersProcess);
    onvifSvrTdsGetCapabilitiesFuncRegister((onvifSvrTdsGetCapabilitiesFuncPtr)onvifServerGetCapabilitiesProcess);
    onvifSvrTdsGetHostnameFuncRegister((onvifSvrTdsGetHostnameFuncPtr)onvifServerGetHostnameProcess);
    onvifSvrTdsGetDNSFuncRegister((onvifSvrTdsGetDNSFuncPtr)onvifServerGetDNSProcess);
    onvifSvrTdsGetNTPFuncRegister((onvifSvrTdsGetNTPFuncPtr)onvifServerGetNTPProcess);
    onvifSvrTdsGetNetworkInterfacesFuncRegister((onvifSvrTdsGetNetworkInterfacesFuncPtr)onvifServerGetNetworkInterfacesProcess);
    onvifSvrTdsSetNetworkInterfacesFuncRegister((onvifSvrTdsSetNetworkInterfacesFuncPtr)onvifServerSetNetworkInterfacesProcess);
    onvifSvrTdsGetNetworkProtocolsFuncRegister((onvifSvrTdsGetNetworkProtocolsFuncPtr)onvifServerGetNetworkProtocolsProcess);
    onvifSvrTdsGetNetworkDefaultGatewayFuncRegister((onvifSvrTdsGetNetworkDefaultGatewayFuncPtr)onvifServerGetNetworkDefaultGatewayProcess);
    onvifSvrTdsGetCertificatesFuncRegister((onvifSvrTdsGetCertificatesFuncPtr)onvifServerGetCertificatesProcess);
    onvifSvrTdsGetCertificatesStatusFuncRegister((onvifSvrTdsGetCertificatesStatusFuncPtr)onvifServerGetCertificatesStatusProcess);
    onvifSvrTdsGetAnalyticsModulesFuncRegister((onvifSvrTdsGetAnalyticsModulesFuncPtr)onvifServerGetAnalyticsModulesProcess);
    onvifTdsGetRelayOutputsFuncRegister((onvifGetRelayOutputsFuncPtr)onvifServerGetRelayProcess);
    onvifTdsSetRelayOutputsFuncRegister((onvifSetRelayOutputsFuncPtr)onvifServerSetRelayProcess);
    onvifTdsSetRelayOutputsStatusFuncRegister((onvifSetRelayOutputsStatusFuncPtr)onvifServerSetRelayStatusProcess);
    onvifSvrTevPullMessagesFuncRegister((onvifSvrTevPullMessagesFuncPtr)onvifServerTevPullMessagesProcess);
    //onvifSvrTevSetSynchronizationPointFuncRegister((onvifSetTevSynchronizationPointFuncPtr)onvifServerSetSynchronizationPointProcess);
    onvifSvrTevGetServiceCapabilitiesFuncRegister((onvifSvrTevGetServiceCapabilitiesFuncPtr)onvifServerTevGetServiceCapabilitiesProcess);
    onvifSvrTrtGetServiceCapabilitiesFuncRegister((onvifSvrTrtGetServiceCapabilitiesFuncPtr)onvifServerTrtGetServiceCapabilitiesProcess);
    onvifSvrTevCreatePullPointSubscriptionFuncRegister((onvifSvrTevCreatePullPointSubscriptionFuncPtr)onvifServerTevCreatePullPointSubscriptionProcess);
    onvifSvrTevGetEventPropertiesFuncRegister((onvifSvrTevGetEventPropertiesFuncPtr)onvifServerTevGetEventPropertiesProcess);
    onvifSvrTevRenewFuncRegister((onvifSvrTevRenewFuncPtr)onvifServerTevRenewProcess);
    onvifSvrTevUnsubscribeFuncRegister((onvifSvrTevUnsubscribeFuncPtr)onvifServerTevUnsubscribeProcess);
    onvifSvrTevSubscribeFuncRegister((onvifSvrTevSubscribeFuncPtr)onvifServerTevSubscribeProcess);
    onvifSvrTevGetCurrentMessageFuncRegister((onvifSvrTevGetCurrentMessageFuncPtr)onvifServerTevGetCurrentMessageProcess);
    onvifSvrTevNotifyFuncRegister((onvifSvrTevNotifyFuncPtr)onvifServerTevNotifyProcess);
    onvifSvrTevGetMessagesFuncRegister((onvifSvrTevGetMessagesFuncPtr)onvifServerTevGetMessagesProcess);
    onvifSvrTrtGetVideoSourcesFuncRegister((onvifSvrTrtGetVideoSourcesFuncPtr)onvifServerGetVideoSourcesProcess);
    onvifSvrTrtCreateProfileFuncRegister((onvifSvrTrtCreateProfileFuncPtr)onvifServerCreateProfileProcess);
    onvifSvrTrtGetProfilesFuncRegister((onvifSvrTrtGetProfilesFuncPtr)onvifServerGetProfilesProcess);
    onvifSvrTrtGetProfileFuncRegister((onvifSvrTrtGetProfileFuncPtr)onvifServerGetProfileProcess);
    onvifSvrTrtAddVideoEncoderConfigurationFuncRegister((onvifSvrTrtAddVideoEncoderConfigurationFuncPtr)onvifServerAddVideoEncoderConfigurationProcess);
    onvifSvrTrtAddVideoSourceConfigurationFuncRegister((onvifSvrTrtAddVideoSourceConfigurationFuncPtr)onvifServerAddVideoSourceConfigurationProcess);
    onvifSvrTrtRemoveVideoEncoderConfigurationFuncRegister((onvifSvrTrtRemoveVideoEncoderConfigurationFuncPtr)onvifServerRemoveVideoEncoderConfigurationProcess);
    onvifSvrTrtRemoveVideoSourceConfigurationFuncRegister((onvifSvrTrtRemoveVideoSourceConfigurationFuncPtr)onvifServerRemoveVideoSourceConfigurationProcess);
    onvifSvrTrtDeleteProfileFuncRegister((onvifSvrTrtDeleteProfileFuncPtr)onvifServerDeleteProfileProcess);
    onvifSvrTrtGetVideoSourceConfigurationsFuncRegister((onvifSvrTrtGetVideoSourceConfigurationsFuncPtr)onvifServerGetVideoSourceConfigurationsProcess);
    onvifSvrTrtGetVideoEncoderConfigurationsFuncRegister((onvifSvrTrtGetVideoEncoderConfigurationsFuncPtr)onvifServerGetVideoEncoderConfigurationsProcess);
    onvifSvrTrtSetVideoSourceConfigurationFuncRegister((onvifSvrTrtSetVideoSourceConfigurationFuncPtr)onvifServerSetVideoSourceConfigurationProcess);
    onvifSvrTrtSetVideoEncoderConfigurationFuncRegister((onvifSvrTrtSetVideoEncoderConfigurationFuncPtr)onvifServerSetVideoEncoderConfigurationProcess);
    onvifSvrTrtGetVideoSourceConfigurationFuncRegister((onvifSvrTrtGetVideoSourceConfigurationFuncPtr)onvifServerGetVideoSourceConfigurationProcess);
    onvifSvrTrtGetVideoEncoderConfigurationFuncRegister((onvifSvrTrtGetVideoEncoderConfigurationFuncPtr)onvifServerGetVideoEncoderConfigurationProcess);
    onvifSvrTrtGetVideoSourceConfigurationOptionsFuncRegister((onvifSvrTrtGetVideoSourceConfigurationOptionsFuncPtr)onvifServerGetVideoSourceConfigurationOptionsProcess);
    onvifSvrTrtGetVideoEncoderConfigurationOptionsFuncRegister((onvifSvrTrtGetVideoEncoderConfigurationOptionsFuncPtr)onvifServerGetVideoEncoderConfigurationOptionsProcess);
    onvifSvrTrtGetStreamUriFuncRegister((onvifSvrTrtGetStreamUriFuncPtr)onvifServerGetStreamUriProcess);
    onvifSvrTrtSetSynchronizationPointFuncRegister((onvifSvrTrtSetSynchronizationPointFuncPtr)onvifServerSetSynchronizationPointProcess);
    onvifSvrTrtGetSnapshotUriFuncRegister((onvifSvrTrtGetSnapshotUriFuncPtr)onvifServerGetSnapshotUriProcess);
    onvifSvrTrtGetOSDsFuncRegister((onvifSvrTrtGetOSDsFuncPtr)onvifServerGetOSDsProcess);
    onvifSvrTrtGetOSDOptionsFuncRegister((onvifSvrTrtGetOSDOptionsFuncPtr)onvifServerGetOSDOptionsProcess);
    onvifSvrTrtSetOSDFuncRegister((onvifSvrTrtSetOSDFuncPtr)onvifServerSetOSDProcess);
    onvifSvrTrtCreateOSDFuncRegister((onvifSvrTrtCreateOSDFuncPtr)onvifServerCreateOSDProcess);
    onvifSvrTrtDeleteOSDFuncRegister((onvifSvrTrtDeleteOSDFuncPtr)onvifServerDeleteOSDProcess);
    onvifSvrTimgGetOptionsFuncRegister((onvifSvrTimgGetOptionsFuncPtr)onvifServerTimgGetOptionsProcess);
    onvifSvrTimgGetPresetsFuncRegister((onvifSvrTimgGetPresetsFuncPtr)onvifServerTimgGetPresetsProcess);
    onvifSvrTanGetRulesFuncRegister((onvifSvrTanGetRulesFuncPtr)onvifServerGetRulesProcess);
    onvifSvrTrtGetAudioOutputConfigurationsFuncRegister((onvifSvrTrtGetAudioOutputConfigurationsFuncPtr)onvifServerGetAudioOutputConfigurationsProcess);
    onvifSvrTrtAddAudioOutputConfigurationFuncRegister((onvifSvrTrtAddAudioOutputConfigurationFuncPtr)onvifServerAddAudioOutputConfigurationProcess);
    onvifSvrTrtGetCompatibleAudioDecoderConfigurationsFuncRegister((onvifSvrTrtGetCompatibleAudioDecoderConfigurationsFuncPtr)onvifServerGetCompatibleAudioDecoderConfigurationsProcess);
    onvifSvrTrtGetAudioDecoderConfigurationOptionsFuncRegister((onvifSvrTrtGetAudioDecoderConfigurationOptionsFuncPtr)onvifServerGetAudioDecoderConfigurationOptionsProcess);
    onvifSvrTrtAddAudioDecoderConfigurationFuncRegister((onvifSvrTrtAddAudioDecoderConfigurationFuncPtr)onvifServerAddAudioDecoderConfigurationProcess);
    onvifSvrTrtGetAudioSourcesFuncRegister((onvifSvrTrtGetAudioSourcesFuncPtr)onvifServerGetAudioSourcesProcess);
    onvifSvrTrtGetAudioEncoderConfigurationsFuncRegister((onvifSvrTrtGetAudioEncoderConfigurationsFuncPtr)onvifServerGetAudioEncoderConfigurationsProcess);
    onvifSvrTrtGetAudioEncoderConfigurationFuncRegister((onvifSvrTrtGetAudioEncoderConfigurationFuncPtr)onvifServerGetAudioEncoderConfigurationProcess);
    onvifSvrTrtGetAudioEncoderConfigurationOptionsFuncRegister((onvifSvrTrtGetAudioEncoderConfigurationOptionsFuncPtr)onvifServerGetAudioEncoderConfigurationOptionsProcess);
    onvifSvrTrtGetAudioSourceConfigurationsFuncRegister((onvifSvrTrtGetAudioSourceConfigurationsFuncPtr)onvifServerGetAudioSourceConfigurationsProcess);
    onvifSvrTrtAddAudioSourceConfigurationFuncRegister((onvifSvrTrtAddAudioSourceConfigurationFuncPtr)onvifServerAddAudioSourceConfigurationProcess);
    onvifSvrTrtAddAudioEncoderConfigurationFuncRegister((onvifSvrTrtAddAudioEncoderConfigurationFuncPtr)onvifServerAddAudioEncoderConfigurationProcess);
    onvifSvrTrtSetAudioSourceConfigurationFuncRegister((onvifSvrTrtSetAudioSourceConfigurationFuncPtr)onvifServerSetAudioSourceConfigurationProcess);
    onvifSvrTrtSetAudioEncoderConfigurationFuncRegister((onvifSvrTrtSetAudioEncoderConfigurationFuncPtr)onvifServerSetAudioEncoderConfigurationProcess);
    onvifSvrTrtGetCompatibleAudioEncoderConfigurationsFuncRegister((onvifSvrTrtGetCompatibleAudioEncoderConfigurationsFuncPtr)onvifServerGetCompatibleAudioEncoderConfigurationsProcess);
    onvifSvrTrtGetMetadataConfigurationOptionsFuncRegister((onvifSvrTrtGetMetadataConfigurationOptionsFuncPtr)onvifServerGetMetadataConfigurationOptionsProcess);
    onvifSvrTrtGetMetadataConfigurationsFuncRegister((onvifSvrTrtGetMetadataConfigurationsFuncPtr)onvifServerGetMetadataConfigurationsProcess);
    onvifSvrTrtAddMetadataConfigurationFuncRegister((onvifSvrTrtAddMetadataConfigurationFuncPtr)onvifServerAddMetadataConfigurationProcess);
    onvifSvrTrtGetAudioDecoderConfigurationsFuncRegister((onvifSvrTrtGetAudioDecoderConfigurationsFuncPtr)onvifServerGetAudioDecoderConfigurationsProcess);
    onvifSvrTrtRemoveAudioEncoderConfigurationFuncRegister((onvifSvrTrtRemoveAudioEncoderConfigurationFuncPtr)onvifServerRemoveAudioEncoderConfigurationProcess);
    onvifSvrTrtGetCompatibleAudioSourceConfigurationsFuncRegister((onvifSvrTrtGetCompatibleAudioSourceConfigurationsFuncPtr)onvifServerGetCompatibleAudioSourceConfigurationsProcess);
    onvifSvrTrtGetAudioOutputsFuncRegister((onvifSvrTrtGetAudioOutputsFuncPtr)onvifServerGetAudioOutputsProcess);
    onvifSvrTrtGetCompatibleAudioOutputConfigurationsFuncRegister((onvifSvrTrtGetCompatibleAudioOutputConfigurationsFuncPtr)onvifServerGetCompatibleAudioOutputConfigurationsProcess);
    onvifSvrTrtGetAudioSourceConfigurationFuncRegister((onvifSvrTrtGetAudioSourceConfigurationFuncPtr)onvifServerGetAudioSourceConfigurationProcess);
    onvifSvrTrtGetAudioSourceConfigurationOptionsFuncRegister((onvifSvrTrtGetAudioSourceConfigurationOptionsFuncPtr)onvifServerGetAudioSourceConfigurationOptionsProcess);
    onvifSvrTrtRemoveAudioSourceConfigurationFuncRegister((onvifSvrTrtRemoveAudioSourceConfigurationFuncPtr)onvifServerRemoveAudioSourceConfigurationProcess);
    return OK;

}

status_t onvifServerCbUnRegister()
{
    return OK;
}

status_t onvifServerRestart()
{
    if (0 == gOnvifServerState)
    {
        onvifServerTaskStart(ONVIF_SERVER_CONN_MAX, ONVIF_SERVER_PORT);
        gOnvifServerState = 1;
    }

    return OK;
}

status_t onvifServerStop()
{
    if (1 == gOnvifServerState)
    {
        onvifServerTaskStop();
        gOnvifServerState = 0;
    }

    return OK;
}

void onvifServerInitByDefault()
{
    memset(&gOnvifClientInfo, 0, sizeof(onvifClientInfo_t));
    memset(&gOnvifScopesInfo, 0, sizeof(onvifScopesInfo_t));

    gOnvifClientInfo.clientAddr = NULL;

    snprintf(gOnvifScopesInfo.name, sizeof(gOnvifScopesInfo.name), "%s", propGetDeviceModel());
    snprintf(gOnvifScopesInfo.location, sizeof(gOnvifScopesInfo.location), "%s", "country/china");

    return;
}

