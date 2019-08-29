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

#include "logApi.h"
#include "uMap.h"
#include "uString.h"
#include "ulist.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <time.h>


STATIC char *onvifServerlogName = "onvif.server";

STATIC soap_status onvifSvrWsddProbeFunc(struct soap *soap, wsdd__ProbeType *request, wsdd__ProbeMatchesType *ProbeMatches)
{
    return SOAP_OK;    
}

STATIC soap_status onvifServerSetSystemDateAndTimeProcess(struct soap *soap, struct _tds__SetSystemDateAndTime *request, struct _tds__SetSystemDateAndTimeResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetSystemDateAndTimeProcess(struct soap *soap, struct _tds__GetSystemDateAndTime *request, struct _tds__GetSystemDateAndTimeResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerSystemRebootProcess(struct soap *soap, struct _tds__SystemReboot *request, struct _tds__SystemRebootResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetCapabilitiesProcess(struct soap *soap, struct _tds__GetCapabilities *request, struct _tds__GetCapabilitiesResponse *response)
{
    onvifLog("onvifServerGetCapabilitiesProcess OK.\n");
    
    return SOAP_OK;
}

STATIC soap_status onvifServerGetNetworkInterfacesProcess(struct soap *soap, struct _tds__GetNetworkInterfaces *request, struct _tds__GetNetworkInterfacesResponse *response)
{
    return SOAP_OK;   
}

STATIC soap_status onvifServerSetNetworkInterfacesProcess(struct soap *soap, struct _tds__SetNetworkInterfaces *request, struct _tds__SetNetworkInterfacesResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerCreateProfileProcess(struct soap *soap, struct _trt__CreateProfile *request, struct _trt__CreateProfileResponse *response)
{
    return SOAP_OK;
}

STATIC soap_status onvifServerGetProfilesProcess(struct soap *soap, struct _trt__GetProfiles *request, struct _trt__GetProfilesResponse *response)
{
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

STATIC soap_status onvifServerGetVideoEncoderConfigurationsProcess(struct soap *soap, struct _trt__GetVideoEncoderConfigurations *request, struct _trt__GetVideoEncoderConfigurationsResponse *response)
{
    onvifLog("onvifServerGetVideoEncoderConfigurationsProcess.\n");
 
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
    return SOAP_OK;
}

STATIC soap_status onvifServerGetStreamUriProcess(struct soap *soap, struct _trt__GetStreamUri *request, struct _trt__GetStreamUriResponse *response)
{    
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

