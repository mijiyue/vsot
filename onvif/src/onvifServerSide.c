#include "onvifApi.h"

#define ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap) soap_receiver_fault_subcode(soap, "ter:ActionNotSupported", "The Action Not Implemented", "The requested action is not implemented by the device.")

static onvifSvrSoapAuthInfoFuncPtr                           wsddSetAuthInfo                          = NULL;
static onvifSvrWsddProbeFuncPtr                              wsddProbeCb                              = NULL;
static onvifSvrTdsGetServicesFuncPtr                         tdsGetServicesCb                         = NULL;
static onvifSvrTdsGetServiceCapabilitiesFuncPtr              tdsGetServiceCapabilitiesCb              = NULL;
static onvifSvrTdsGetDeviceInformationFuncPtr                tdsGetDeviceInformationCb                = NULL;
static onvifSvrTdsSetSystemDateAndTimeFuncPtr                tdsSetSystemDateAndTimeCb                = NULL;
static onvifSvrTdsGetSystemDateAndTimeFuncPtr                tdsGetSystemDateAndTimeCb                = NULL;
static onvifSvrTdsSystemRebootFuncPtr                        tdsSystemRebootCb                        = NULL;
static onvifSvrTdsGetScopesFuncPtr                           tdsGetScopesCb                           = NULL;
static onvifSvrTdsSetScopesFuncPtr                           tdsSetScopesCb                           = NULL;
static onvifSvrTdsGetDiscoveryModeFuncPtr                    tdsGetDiscoveryModeCb                    = NULL;
static onvifSvrTdsGetUsersFuncPtr                            tdsGetUsersCb                            = NULL;
static onvifSvrTdsGetCapabilitiesFuncPtr                     tdsGetCapabilitiesCb                     = NULL;
static onvifSvrTdsGetAnalyticsModulesFuncPtr                 tdsGetAnalyticsModulesCb                 = NULL;
static onvifSvrTdsGetHostnameFuncPtr                         tdsGetHostnameCb                         = NULL;
static onvifSvrTdsGetDNSFuncPtr                              tdsGetDNSCb                              = NULL;
static onvifSvrTdsGetNTPFuncPtr                              tdsGetNTPCb                              = NULL;
static onvifSvrTdsGetNetworkInterfacesFuncPtr                tdsGetNetworkInterfacesCb                = NULL;
static onvifSvrTdsSetNetworkInterfacesFuncPtr                tdsSetNetworkInterfacesCb                = NULL;
static onvifSvrTdsGetNetworkProtocolsFuncPtr                 tdsGetNetworkProtocolsCb                 = NULL;
static onvifSvrTdsGetNetworkDefaultGatewayFuncPtr            tdsGetNetworkDefaultGatewayCb            = NULL;
static onvifSvrTdsGetCertificatesFuncPtr                     tdsGetCertificatesCb                     = NULL;
static onvifSvrTdsGetCertificatesStatusFuncPtr               tdsGetCertificatesStatusCb               = NULL;
static onvifSvrTevPullMessagesFuncPtr                        tevPullMessagesCb                        = NULL;
static onvifSvrTevGetServiceCapabilitiesFuncPtr              tevGetServiceCapabilitiesCb              = NULL;
static onvifSetTevSynchronizationPointFuncPtr                tevSetSynchronizationPointCb             = NULL;
static onvifSvrTevCreatePullPointSubscriptionFuncPtr         tevCreatePullPointSubscriptionCb         = NULL;
static onvifSvrTevGetEventPropertiesFuncPtr                  tevGetEventPropertiesCb                  = NULL;
static onvifSvrTevRenewFuncPtr                               tevRenewCb                               = NULL;
static onvifSvrTevUnsubscribeFuncPtr                         tevUnsubscribeCb                         = NULL;
static onvifSvrTevSubscribeFuncPtr                           tevSubscribeCb                           = NULL;
static onvifSvrTevGetCurrentMessageFuncPtr                   tevGetCurrentMessageCb                   = NULL;
static onvifSvrTevNotifyFuncPtr                              tevNotifyCb                              = NULL;
static onvifSvrTevGetMessagesFuncPtr                         tevGetMessagesCb                         = NULL;
static onvifSvrTimgGetImagingSettingsFuncPtr                 timgGetImagingSettingsCb                 = NULL;
static onvifSvrTimgSetImagingSettingsFuncPtr                 timgSetImagingSettingsCb                 = NULL;
static onvifSvrTimgGetOptionsFuncPtr                         timgGetOptionsCb                         = NULL;
static onvifSvrTimgGetPresetsFuncPtr                         timgGetPresetsCb                         = NULL;
static onvifSvrTrtGetVideoSourcesFuncPtr                     trtGetVideoSourcesCb                     = NULL;
static onvifSvrTrtCreateProfileFuncPtr                       trtCreateProfileCb                       = NULL;
static onvifSvrTrtGetProfileFuncPtr                          trtGetProfileCb                          = NULL;
static onvifSvrTrtGetProfilesFuncPtr                         trtGetProfilesCb                         = NULL;
static onvifSvrTrtAddVideoEncoderConfigurationFuncPtr        trtAddVideoEncoderConfigurationCb        = NULL;
static onvifSvrTrtAddVideoSourceConfigurationFuncPtr         trtAddVideoSourceConfigurationCb         = NULL;
static onvifSvrTrtRemoveVideoEncoderConfigurationFuncPtr     trtRemoveVideoEncoderConfigurationCb     = NULL;
static onvifSvrTrtRemoveVideoSourceConfigurationFuncPtr      trtRemoveVideoSourceConfigurationCb      = NULL;
static onvifSvrTrtRemoveAudioEncoderConfigurationFuncPtr     trtRemoveAudioEncoderConfigurationCb     = NULL;
static onvifSvrTrtRemoveAudioSourceConfigurationFuncPtr      trtRemoveAudioSourceConfigurationCb      = NULL;
static onvifSvrTrtDeleteProfileFuncPtr                       trtDeleteProfileCb                       = NULL;
static onvifSvrTrtGetVideoSourceConfigurationsFuncPtr        trtGetVideoSourceConfigurationsCb        = NULL;
static onvifSvrTrtGetVideoEncoderConfigurationsFuncPtr       trtGetVideoEncoderConfigurationsCb       = NULL;
static onvifSvrTrtSetVideoSourceConfigurationFuncPtr         trtSetVideoSourceConfigurationCb         = NULL;
static onvifSvrTrtSetVideoEncoderConfigurationFuncPtr        trtSetVideoEncoderConfigurationCb        = NULL;
static onvifSvrTrtSetAudioSourceConfigurationFuncPtr         trtSetAudioSourceConfigurationCb         = NULL;
static onvifSvrTrtSetAudioEncoderConfigurationFuncPtr        trtSetAudioEncoderConfigurationCb        = NULL;
static onvifSvrTrtGetVideoSourceConfigurationFuncPtr         trtGetVideoSourceConfigurationCb         = NULL;
static onvifSvrTrtGetVideoEncoderConfigurationFuncPtr        trtGetVideoEncoderConfigurationCb        = NULL;
static onvifSvrTrtGetVideoSourceConfigurationOptionsFuncPtr  trtGetVideoSourceConfigurationOptionsCb  = NULL;
static onvifSvrTrtGetVideoEncoderConfigurationOptionsFuncPtr trtGetVideoEncoderConfigurationOptionsCb = NULL;
static onvifSvrTrtGetStreamUriFuncPtr                        trtGetStreamUriCb                        = NULL;
static onvifSvrTrtSetSynchronizationPointFuncPtr             trtSetSynchronizationPointCb             = NULL;
static onvifSvrTrtGetSnapshotUriFuncPtr                      trtGetSnapshotUriCb                      = NULL;
static onvifSvrTrtGetOSDsFuncPtr                             trtGetOSDsCb                             = NULL;
static onvifSvrTrtGetOSDOptionsFuncPtr                       trtGetOSDOptionsCb                       = NULL;
static onvifSvrTrtSetOSDFuncPtr                              trtSetOSDCb                              = NULL;
static onvifSvrTrtCreateOSDFuncPtr                           trtCreateOSDCb                           = NULL;
static onvifSvrTrtDeleteOSDFuncPtr                           trtDeleteOSDCb                           = NULL;
static onvifGetRelayOutputsFuncPtr                           tdsGetRelayOutputsCb                     = NULL;
static onvifSetRelayOutputsFuncPtr                           tdsSetRelayOutputsCb                     = NULL;
static onvifSetRelayOutputsStatusFuncPtr                     tdsSetRelayOutputsStateCb                = NULL;
static onvifSvrTanGetRulesFuncPtr                            tanGetRulesCb                            = NULL;
static onvifSvrTrtGetAudioOutputConfigurationsFuncPtr        trtGetAudioOutputConfigurationsCb        = NULL;
static onvifSvrTrtAddAudioOutputConfigurationFuncPtr         trtAddAudioOutputConfigurationCb         = NULL;
static onvifSvrTrtGetCompatibleAudioDecoderConfigurationsFuncPtr         trtGetCompatibleAudioDecoderConfigurationsCb        = NULL;
static onvifSvrTrtGetAudioDecoderConfigurationOptionsFuncPtr       trtGetAudioDecoderConfigurationOptionsCb        = NULL;
static onvifSvrTrtAddAudioDecoderConfigurationFuncPtr       trtAddAudioDecoderConfigurationCb        = NULL;
static onvifSvrTrtGetServiceCapabilitiesFuncPtr              trtGetServiceCapabilitiesCb              = NULL;
static onvifSvrTrtGetAudioSourcesFuncPtr                     trtGetAudioSourcesCb                     = NULL;
static onvifSvrTrtGetAudioEncoderConfigurationsFuncPtr       trtGetAudioEncoderConfigurationsCb       = NULL;
static onvifSvrTrtGetAudioEncoderConfigurationFuncPtr        trtGetAudioEncoderConfigurationCb       = NULL;
static onvifSvrTrtGetAudioEncoderConfigurationOptionsFuncPtr trtGetAudioEncoderConfigurationOptionsCb       = NULL;
static onvifSvrTrtGetAudioSourceConfigurationsFuncPtr        trtGetAudioSourceConfigurationsCb       = NULL;
static onvifSvrTrtAddAudioSourceConfigurationFuncPtr        trtAddAudioSourceConfigurationCb       = NULL;
static onvifSvrTrtAddAudioEncoderConfigurationFuncPtr        trtAddAudioEncoderConfigurationCb       = NULL;
static onvifSvrTrtGetCompatibleAudioEncoderConfigurationsFuncPtr        trtGetCompatibleAudioEncoderConfigurationsCb       = NULL;
static onvifSvrTrtGetMetadataConfigurationOptionsFuncPtr        trtGetMetadataConfigurationOptionsCb       = NULL;
static onvifSvrTrtGetMetadataConfigurationsFuncPtr           trtGetMetadataConfigurationsCb       = NULL;
static onvifSvrTrtAddMetadataConfigurationFuncPtr           trtAddMetadataConfigurationCb       = NULL;
static onvifSvrTrtGetAudioDecoderConfigurationsFuncPtr       trtGetAudioDecoderConfigurationsCb       = NULL;
static onvifSvrTrtGetCompatibleAudioSourceConfigurationsFuncPtr       trtGetCompatibleAudioSourceConfigurationsCb       = NULL;
static onvifSvrTrtGetAudioOutputsFuncPtr                     trtGetAudioOutputsCb       = NULL;
static onvifSvrTrtGetCompatibleAudioOutputConfigurationsFuncPtr       trtGetCompatibleAudioOutputConfigurationsCb       = NULL;
static onvifSvrTrtGetAudioSourceConfigurationFuncPtr        trtGetAudioSourceConfigurationCb       = NULL;
static onvifSvrTrtGetAudioSourceConfigurationOptionsFuncPtr trtGetAudioSourceConfigurationOptionsCb       = NULL;



void onvifSvrSetAuthInfoFuncRegister(onvifSvrSoapAuthInfoFuncPtr func)
{
    wsddSetAuthInfo = func;
}

void onvifSvrWsddProbeFuncRegister(onvifSvrWsddProbeFuncPtr func)
{
    wsddProbeCb = func;
}

void onvifSvrTdsGetServicesFuncRegister(onvifSvrTdsGetServicesFuncPtr func)
{
    tdsGetServicesCb = func;
}

void onvifSvrTdsGetServiceCapabilitiesFuncRegister(onvifSvrTdsGetServiceCapabilitiesFuncPtr func)
{
    tdsGetServiceCapabilitiesCb = func;
}

void onvifSvrTdsGetDeviceInformationFuncRegister(onvifSvrTdsGetDeviceInformationFuncPtr func)
{
    tdsGetDeviceInformationCb = func;
}

void onvifSvrTdsSetSystemDateAndTimeFuncRegister(onvifSvrTdsSetSystemDateAndTimeFuncPtr func)
{
    tdsSetSystemDateAndTimeCb = func;
}

void onvifSvrTdsGetSystemDateAndTimeFuncRegister(onvifSvrTdsGetSystemDateAndTimeFuncPtr func)
{
    tdsGetSystemDateAndTimeCb = func;
}

void onvifSvrTdsSystemRebootFuncRegister(onvifSvrTdsSystemRebootFuncPtr func)
{
    tdsSystemRebootCb = func;
}

void onvifSvrTdsGetScopesFuncRegister(onvifSvrTdsGetScopesFuncPtr func)
{
    tdsGetScopesCb = func;
}

void onvifSvrTdsSetScopesFuncRegister(onvifSvrTdsGetScopesFuncPtr func)
{
    tdsSetScopesCb = func;
}

void onvifSvrTdsGetDiscoveryModeFuncRegister(onvifSvrTdsGetDiscoveryModeFuncPtr func)
{
    tdsGetDiscoveryModeCb = func;
}

void onvifSvrTdsGetUsersFuncRegister(onvifSvrTdsGetUsersFuncPtr func)
{
    tdsGetUsersCb = func;
}

void onvifSvrTdsGetCapabilitiesFuncRegister(onvifSvrTdsGetCapabilitiesFuncPtr func)
{
    tdsGetCapabilitiesCb = func;
}

void onvifSvrTdsGetHostnameFuncRegister(onvifSvrTdsGetHostnameFuncPtr func)
{
    tdsGetHostnameCb = func;
}

void onvifSvrTdsGetDNSFuncRegister(onvifSvrTdsGetDNSFuncPtr func)
{
    tdsGetDNSCb = func;
}

void onvifSvrTdsGetNTPFuncRegister(onvifSvrTdsGetNTPFuncPtr func)
{
    tdsGetNTPCb = func;
}

void onvifSvrTdsGetNetworkInterfacesFuncRegister(onvifSvrTdsGetNetworkInterfacesFuncPtr func)
{
    tdsGetNetworkInterfacesCb = func;
}

void onvifSvrTdsSetNetworkInterfacesFuncRegister(onvifSvrTdsSetNetworkInterfacesFuncPtr func)
{
    tdsSetNetworkInterfacesCb = func;
}

void onvifSvrTdsGetNetworkProtocolsFuncRegister(onvifSvrTdsGetNetworkProtocolsFuncPtr func)
{
    tdsGetNetworkProtocolsCb = func;
}

void onvifSvrTdsGetNetworkDefaultGatewayFuncRegister(onvifSvrTdsGetNetworkDefaultGatewayFuncPtr func)
{
    tdsGetNetworkDefaultGatewayCb = func;
}

void onvifSvrTdsGetCertificatesFuncRegister(onvifSvrTdsGetCertificatesFuncPtr func)
{
    tdsGetCertificatesCb = func;
}

void onvifSvrTdsGetCertificatesStatusFuncRegister(onvifSvrTdsGetCertificatesStatusFuncPtr func)
{
    tdsGetCertificatesStatusCb = func;
}

void onvifTdsGetRelayOutputsFuncRegister(onvifGetRelayOutputsFuncPtr func)
{
    tdsGetRelayOutputsCb = func;
}

void onvifTdsSetRelayOutputsStatusFuncRegister(onvifSetRelayOutputsStatusFuncPtr func)
{
    tdsSetRelayOutputsStateCb = func;
}

void onvifTdsSetRelayOutputsFuncRegister(onvifSetRelayOutputsFuncPtr func)
{
    tdsSetRelayOutputsCb = func;
}


void onvifSvrTanGetRulesFuncRegister(onvifSvrTanGetRulesFuncPtr func)
{
    tanGetRulesCb = func;
}


void onvifSvrTdsGetAnalyticsModulesFuncRegister(onvifSvrTdsGetAnalyticsModulesFuncPtr func)
{
    tdsGetAnalyticsModulesCb = func;
}

void onvifSvrTevPullMessagesFuncRegister(onvifSvrTevPullMessagesFuncPtr func)
{
    tevPullMessagesCb = func;
}

void onvifSvrTevSetSynchronizationPointFuncRegister(onvifSetTevSynchronizationPointFuncPtr func)
{
    tevSetSynchronizationPointCb = func;
}

void onvifSvrTevGetServiceCapabilitiesFuncRegister(onvifSvrTevGetServiceCapabilitiesFuncPtr func)
{
    tevGetServiceCapabilitiesCb = func;
}
void onvifSvrTrtGetServiceCapabilitiesFuncRegister(onvifSvrTrtGetServiceCapabilitiesFuncPtr func)
{
    trtGetServiceCapabilitiesCb = func;
}
void onvifSvrTevCreatePullPointSubscriptionFuncRegister(onvifSvrTevCreatePullPointSubscriptionFuncPtr func)
{
    tevCreatePullPointSubscriptionCb = func;
}

void onvifSvrTevGetEventPropertiesFuncRegister(onvifSvrTevGetEventPropertiesFuncPtr func)
{
    tevGetEventPropertiesCb = func;
}

void onvifSvrTevRenewFuncRegister(onvifSvrTevRenewFuncPtr func)
{
    tevRenewCb = func;
}

void onvifSvrTevUnsubscribeFuncRegister(onvifSvrTevUnsubscribeFuncPtr func)
{
    tevUnsubscribeCb = func;
}

void onvifSvrTevSubscribeFuncRegister(onvifSvrTevSubscribeFuncPtr func)
{
    tevSubscribeCb = func;
}

void onvifSvrTevGetCurrentMessageFuncRegister(onvifSvrTevGetCurrentMessageFuncPtr func)
{
    tevGetCurrentMessageCb = func;
}

void onvifSvrTevNotifyFuncRegister(onvifSvrTevNotifyFuncPtr func)
{
    tevNotifyCb = func;
}

void onvifSvrTevGetMessagesFuncRegister(onvifSvrTevGetMessagesFuncPtr func)
{
    tevGetMessagesCb = func;
}

void onvifSvrTimgGetImagingSettingsFuncRegister(onvifSvrTimgGetImagingSettingsFuncPtr func)
{
    timgGetImagingSettingsCb = func;
}

void onvifSvrTimgSetImagingSettingsFuncRegister(onvifSvrTimgSetImagingSettingsFuncPtr func)
{
    timgSetImagingSettingsCb = func;
}

void onvifSvrTimgGetOptionsFuncRegister(onvifSvrTimgGetOptionsFuncPtr func)
{
    timgGetOptionsCb = func;
}

void onvifSvrTimgGetPresetsFuncRegister(onvifSvrTimgGetPresetsFuncPtr func)
{
    timgGetPresetsCb = func;
}

void onvifSvrTrtGetVideoSourcesFuncRegister(onvifSvrTrtGetVideoSourcesFuncPtr func)
{
    trtGetVideoSourcesCb = func;
}

void onvifSvrTrtCreateProfileFuncRegister(onvifSvrTrtCreateProfileFuncPtr func)
{
    trtCreateProfileCb = func;
}

void onvifSvrTrtGetProfileFuncRegister(onvifSvrTrtGetProfileFuncPtr func)
{
    trtGetProfileCb = func;
}

void onvifSvrTrtGetProfilesFuncRegister(onvifSvrTrtGetProfilesFuncPtr func)
{
    trtGetProfilesCb = func;
}

void onvifSvrTrtAddVideoEncoderConfigurationFuncRegister(onvifSvrTrtAddVideoEncoderConfigurationFuncPtr func)
{
    trtAddVideoEncoderConfigurationCb = func;
}

void onvifSvrTrtAddVideoSourceConfigurationFuncRegister(onvifSvrTrtAddVideoSourceConfigurationFuncPtr func)
{
    trtAddVideoSourceConfigurationCb = func;
}

void onvifSvrTrtRemoveVideoEncoderConfigurationFuncRegister(onvifSvrTrtRemoveVideoEncoderConfigurationFuncPtr func)
{
    trtRemoveVideoEncoderConfigurationCb = func;
}

void onvifSvrTrtRemoveVideoSourceConfigurationFuncRegister(onvifSvrTrtRemoveVideoSourceConfigurationFuncPtr func)
{
    trtRemoveVideoSourceConfigurationCb = func;
}
void onvifSvrTrtRemoveAudioEncoderConfigurationFuncRegister(onvifSvrTrtRemoveAudioEncoderConfigurationFuncPtr func)
{
    trtRemoveAudioEncoderConfigurationCb = func;
}

void onvifSvrTrtRemoveAudioSourceConfigurationFuncRegister(onvifSvrTrtRemoveAudioSourceConfigurationFuncPtr func)
{
    trtRemoveAudioSourceConfigurationCb = func;
}
void onvifSvrTrtDeleteProfileFuncRegister(onvifSvrTrtDeleteProfileFuncPtr func)
{
    trtDeleteProfileCb = func;
}

void onvifSvrTrtGetVideoSourceConfigurationsFuncRegister(onvifSvrTrtGetVideoSourceConfigurationsFuncPtr func)
{
    trtGetVideoSourceConfigurationsCb = func;
}

void onvifSvrTrtGetVideoEncoderConfigurationsFuncRegister(onvifSvrTrtGetVideoEncoderConfigurationsFuncPtr func)
{
    trtGetVideoEncoderConfigurationsCb = func;
}

void onvifSvrTrtSetVideoSourceConfigurationFuncRegister(onvifSvrTrtSetVideoSourceConfigurationFuncPtr func)
{
    trtSetVideoSourceConfigurationCb = func;
}

void onvifSvrTrtSetVideoEncoderConfigurationFuncRegister(onvifSvrTrtSetVideoEncoderConfigurationFuncPtr func)
{
    trtSetVideoEncoderConfigurationCb = func;
}

void onvifSvrTrtSetAudioSourceConfigurationFuncRegister(onvifSvrTrtSetAudioSourceConfigurationFuncPtr func)
{
    trtSetAudioSourceConfigurationCb = func;
}

void onvifSvrTrtSetAudioEncoderConfigurationFuncRegister(onvifSvrTrtSetAudioEncoderConfigurationFuncPtr func)
{
    trtSetAudioEncoderConfigurationCb = func;
}

void onvifSvrTrtGetVideoSourceConfigurationFuncRegister(onvifSvrTrtGetVideoSourceConfigurationFuncPtr func)
{
    trtGetVideoSourceConfigurationCb = func;
}

void onvifSvrTrtGetVideoEncoderConfigurationFuncRegister(onvifSvrTrtGetVideoEncoderConfigurationFuncPtr func)
{
    trtGetVideoEncoderConfigurationCb = func;
}

void onvifSvrTrtGetVideoSourceConfigurationOptionsFuncRegister(onvifSvrTrtGetVideoSourceConfigurationOptionsFuncPtr func)
{
    trtGetVideoSourceConfigurationOptionsCb = func;
}

void onvifSvrTrtGetVideoEncoderConfigurationOptionsFuncRegister(onvifSvrTrtGetVideoEncoderConfigurationOptionsFuncPtr func)
{
    trtGetVideoEncoderConfigurationOptionsCb = func;
}

void onvifSvrTrtSetSynchronizationPointFuncRegister(onvifSvrTrtGetStreamUriFuncPtr func)
{
    trtSetSynchronizationPointCb = func;
}

void onvifSvrTrtGetStreamUriFuncRegister(onvifSvrTrtGetStreamUriFuncPtr func)
{
    trtGetStreamUriCb = func;
}

void onvifSvrTrtGetSnapshotUriFuncRegister(onvifSvrTrtGetSnapshotUriFuncPtr func)
{
    trtGetSnapshotUriCb = func;
}

void onvifSvrTrtGetOSDsFuncRegister(onvifSvrTrtGetOSDsFuncPtr func)
{
    trtGetOSDsCb = func;
}

void onvifSvrTrtGetOSDOptionsFuncRegister(onvifSvrTrtGetOSDOptionsFuncPtr func)
{
    trtGetOSDOptionsCb = func;
}

void onvifSvrTrtSetOSDFuncRegister(onvifSvrTrtSetOSDFuncPtr func)
{
    trtSetOSDCb = func;
}

void onvifSvrTrtCreateOSDFuncRegister(onvifSvrTrtCreateOSDFuncPtr func)
{
    trtCreateOSDCb = func;
}

void onvifSvrTrtDeleteOSDFuncRegister(onvifSvrTrtDeleteOSDFuncPtr func)
{
    trtDeleteOSDCb = func;
}

void onvifSvrTrtGetAudioOutputConfigurationsFuncRegister(onvifSvrTrtGetAudioOutputConfigurationsFuncPtr func)
{
    trtGetAudioOutputConfigurationsCb = func;
}

void onvifSvrTrtAddAudioOutputConfigurationFuncRegister(onvifSvrTrtAddAudioOutputConfigurationFuncPtr func)
{
    trtAddAudioOutputConfigurationCb = func;
}

void onvifSvrTrtGetCompatibleAudioDecoderConfigurationsFuncRegister(onvifSvrTrtGetCompatibleAudioDecoderConfigurationsFuncPtr func)
{
    trtGetCompatibleAudioDecoderConfigurationsCb = func;
}

void onvifSvrTrtGetAudioDecoderConfigurationOptionsFuncRegister(onvifSvrTrtGetAudioDecoderConfigurationOptionsFuncPtr func)
{
    trtGetAudioDecoderConfigurationOptionsCb = func;
}

void onvifSvrTrtAddAudioDecoderConfigurationFuncRegister(onvifSvrTrtAddAudioDecoderConfigurationFuncPtr func)
{
    trtAddAudioDecoderConfigurationCb = func;
}

void onvifSvrTrtGetAudioSourcesFuncRegister(onvifSvrTrtGetAudioSourcesFuncPtr func)
{
    trtGetAudioSourcesCb = func;
}

void onvifSvrTrtGetAudioEncoderConfigurationsFuncRegister(onvifSvrTrtGetAudioEncoderConfigurationsFuncPtr func)
{
    trtGetAudioEncoderConfigurationsCb = func;
}

void onvifSvrTrtGetAudioEncoderConfigurationFuncRegister(onvifSvrTrtGetAudioEncoderConfigurationFuncPtr func)
{
    trtGetAudioEncoderConfigurationCb = func;
}

void onvifSvrTrtGetAudioEncoderConfigurationOptionsFuncRegister(onvifSvrTrtGetAudioEncoderConfigurationOptionsFuncPtr func)
{
    trtGetAudioEncoderConfigurationOptionsCb = func;
}

void onvifSvrTrtGetAudioSourceConfigurationsFuncRegister(onvifSvrTrtGetAudioSourceConfigurationsFuncPtr func)
{
    trtGetAudioSourceConfigurationsCb = func;
}

void onvifSvrTrtGetAudioSourceConfigurationFuncRegister(onvifSvrTrtGetAudioSourceConfigurationFuncPtr func)
{
    trtGetAudioSourceConfigurationCb = func;
}

void onvifSvrTrtGetAudioSourceConfigurationOptionsFuncRegister(onvifSvrTrtGetAudioSourceConfigurationOptionsFuncPtr func)
{
    trtGetAudioSourceConfigurationOptionsCb = func;
}

void onvifSvrTrtAddAudioSourceConfigurationFuncRegister(onvifSvrTrtAddAudioSourceConfigurationFuncPtr func)
{
    trtAddAudioSourceConfigurationCb = func;
}

void onvifSvrTrtAddAudioEncoderConfigurationFuncRegister(onvifSvrTrtAddAudioEncoderConfigurationFuncPtr func)
{
    trtAddAudioEncoderConfigurationCb = func;
}

void onvifSvrTrtGetCompatibleAudioEncoderConfigurationsFuncRegister(onvifSvrTrtGetCompatibleAudioEncoderConfigurationsFuncPtr func)
{
    trtGetCompatibleAudioEncoderConfigurationsCb = func;
}

void onvifSvrTrtGetMetadataConfigurationOptionsFuncRegister(onvifSvrTrtGetMetadataConfigurationOptionsFuncPtr func)
{
    trtGetMetadataConfigurationOptionsCb = func;
}

void onvifSvrTrtGetMetadataConfigurationsFuncRegister(onvifSvrTrtGetMetadataConfigurationsFuncPtr func)
{
    trtGetMetadataConfigurationsCb = func;
}

void onvifSvrTrtAddMetadataConfigurationFuncRegister(onvifSvrTrtAddMetadataConfigurationFuncPtr func)
{
    trtAddMetadataConfigurationCb = func;
}

void onvifSvrTrtGetAudioDecoderConfigurationsFuncRegister(onvifSvrTrtGetAudioDecoderConfigurationsFuncPtr func)
{
    trtGetAudioDecoderConfigurationsCb = func;
}

void onvifSvrTrtGetCompatibleAudioSourceConfigurationsFuncRegister(onvifSvrTrtGetCompatibleAudioSourceConfigurationsFuncPtr func)
{
    trtGetCompatibleAudioSourceConfigurationsCb = func;
}

void onvifSvrTrtGetAudioOutputsFuncRegister(onvifSvrTrtGetAudioOutputsFuncPtr func)
{
    trtGetAudioOutputsCb = func;
}

void onvifSvrTrtGetCompatibleAudioOutputConfigurationsFuncRegister(onvifSvrTrtGetCompatibleAudioOutputConfigurationsFuncPtr func)
{
    trtGetCompatibleAudioOutputConfigurationsCb = func;
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetSoapAuthInfo(struct soap *soap)
{
    if (NULL == wsddSetAuthInfo)
    {
        return 0;
    }

    return wsddSetAuthInfo(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 SOAP_ENV__Fault(struct soap *soap, char *faultcode, char *faultstring, char *faultactor, struct SOAP_ENV__Detail *detail, struct SOAP_ENV__Code *SOAP_ENV__Code, struct SOAP_ENV__Reason *SOAP_ENV__Reason, char *SOAP_ENV__Node, char *SOAP_ENV__Role, struct SOAP_ENV__Detail *SOAP_ENV__Detail)
{
    return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __wsdd__Hello(struct soap *soap, struct wsdd__HelloType *wsdd__Hello)
{
    return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __wsdd__Bye(struct soap *soap, struct wsdd__ByeType *wsdd__Bye)
{
    return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __wsdd__Probe(struct soap *soap, struct wsdd__ProbeType *wsdd__Probe)
{
    wsdd__ProbeMatchesType resp;

    if (NULL == wsddProbeCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    soap_default_wsdd__ProbeMatchesType(soap, &resp);

    if (SOAP_OK == wsddProbeCb(soap, wsdd__Probe, &resp))
    {
        return soap_send___wsdd__ProbeMatches(soap, "http://", NULL, &resp);
    }

    return soap->error;
}

SOAP_FMAC5 int SOAP_FMAC6 __wsdd__ProbeMatches(struct soap *soap, struct wsdd__ProbeMatchesType *wsdd__ProbeMatches)
{
    return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __wsdd__Resolve(struct soap *soap, struct wsdd__ResolveType *wsdd__Resolve)
{
    return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __wsdd__ResolveMatches(struct soap *soap, struct wsdd__ResolveMatchesType *wsdd__ResolveMatches)
{
    return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __tdn__Hello(struct soap *soap, struct wsdd__HelloType tdn__Hello, struct wsdd__ResolveType *tdn__HelloResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tdn__Bye(struct soap *soap, struct wsdd__ByeType tdn__Bye, struct wsdd__ResolveType *tdn__ByeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tdn__Probe(struct soap *soap, struct wsdd__ProbeType tdn__Probe, struct wsdd__ProbeMatchesType *tdn__ProbeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetServices(struct soap *soap, struct _tds__GetServices *tds__GetServices, struct _tds__GetServicesResponse *tds__GetServicesResponse)
{
    if (NULL == tdsGetServicesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetServicesCb(soap, tds__GetServices, tds__GetServicesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tmd__GetRelayOutputOptions(struct soap* soap, struct _tmd__GetRelayOutputOptions *tmd__GetRelayOutputOptions, struct _tmd__GetRelayOutputOptionsResponse *tmd__GetRelayOutputOptionsResponse)
{
    return SOAP_OK;
    //return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetServiceCapabilities(struct soap *soap, struct _tds__GetServiceCapabilities *tds__GetServiceCapabilities, struct _tds__GetServiceCapabilitiesResponse *tds__GetServiceCapabilitiesResponse)
{
        if (NULL == tdsGetServiceCapabilitiesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetServiceCapabilitiesCb(soap, tds__GetServiceCapabilities, tds__GetServiceCapabilitiesResponse);
}
   
SOAP_FMAC5 int SOAP_FMAC6 __tds__GetDeviceInformation(struct soap *soap, struct _tds__GetDeviceInformation *tds__GetDeviceInformation, struct _tds__GetDeviceInformationResponse *tds__GetDeviceInformationResponse)
{
    if (NULL == tdsGetDeviceInformationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetDeviceInformationCb(soap, tds__GetDeviceInformation, tds__GetDeviceInformationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetSystemDateAndTime(struct soap *soap, struct _tds__SetSystemDateAndTime *tds__SetSystemDateAndTime, struct _tds__SetSystemDateAndTimeResponse *tds__SetSystemDateAndTimeResponse)
{
    if (NULL == tdsSetSystemDateAndTimeCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsSetSystemDateAndTimeCb(soap, tds__SetSystemDateAndTime, tds__SetSystemDateAndTimeResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetSystemDateAndTime(struct soap *soap, struct _tds__GetSystemDateAndTime *tds__GetSystemDateAndTime, struct _tds__GetSystemDateAndTimeResponse *tds__GetSystemDateAndTimeResponse)
{
    if (NULL == tdsGetSystemDateAndTimeCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetSystemDateAndTimeCb(soap, tds__GetSystemDateAndTime, tds__GetSystemDateAndTimeResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetSystemFactoryDefault(struct soap *soap, struct _tds__SetSystemFactoryDefault *tds__SetSystemFactoryDefault, struct _tds__SetSystemFactoryDefaultResponse *tds__SetSystemFactoryDefaultResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}
   
SOAP_FMAC5 int SOAP_FMAC6 __tds__UpgradeSystemFirmware(struct soap *soap, struct _tds__UpgradeSystemFirmware *tds__UpgradeSystemFirmware, struct _tds__UpgradeSystemFirmwareResponse *tds__UpgradeSystemFirmwareResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SystemReboot(struct soap *soap, struct _tds__SystemReboot *tds__SystemReboot, struct _tds__SystemRebootResponse *tds__SystemRebootResponse)
{
    if (NULL == tdsSystemRebootCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsSystemRebootCb(soap, tds__SystemReboot, tds__SystemRebootResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__RestoreSystem(struct soap *soap, struct _tds__RestoreSystem *tds__RestoreSystem, struct _tds__RestoreSystemResponse *tds__RestoreSystemResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}
   
SOAP_FMAC5 int SOAP_FMAC6 __tds__GetSystemBackup(struct soap *soap, struct _tds__GetSystemBackup *tds__GetSystemBackup, struct _tds__GetSystemBackupResponse *tds__GetSystemBackupResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}
   
SOAP_FMAC5 int SOAP_FMAC6 __tds__GetSystemLog(struct soap *soap, struct _tds__GetSystemLog *tds__GetSystemLog, struct _tds__GetSystemLogResponse *tds__GetSystemLogResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}
    
SOAP_FMAC5 int SOAP_FMAC6 __tds__GetSystemSupportInformation(struct soap *soap, struct _tds__GetSystemSupportInformation *tds__GetSystemSupportInformation, struct _tds__GetSystemSupportInformationResponse *tds__GetSystemSupportInformationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetScopes(struct soap *soap, struct _tds__GetScopes *tds__GetScopes, struct _tds__GetScopesResponse *tds__GetScopesResponse)
{
    if (NULL == tdsGetScopesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetScopesCb(soap, tds__GetScopes, tds__GetScopesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetScopes(struct soap *soap, struct _tds__SetScopes *tds__SetScopes, struct _tds__SetScopesResponse *tds__SetScopesResponse)
{
    if (NULL == tdsSetScopesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsSetScopesCb(soap, tds__SetScopes, tds__SetScopesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__AddScopes(struct soap *soap, struct _tds__AddScopes *tds__AddScopes, struct _tds__AddScopesResponse *tds__AddScopesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}
   
SOAP_FMAC5 int SOAP_FMAC6 __tds__RemoveScopes(struct soap *soap, struct _tds__RemoveScopes *tds__RemoveScopes, struct _tds__RemoveScopesResponse *tds__RemoveScopesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetDiscoveryMode(struct soap *soap, struct _tds__GetDiscoveryMode *tds__GetDiscoveryMode, struct _tds__GetDiscoveryModeResponse *tds__GetDiscoveryModeResponse)
{
    if (NULL == tdsGetDiscoveryModeCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetDiscoveryModeCb(soap, tds__GetDiscoveryMode, tds__GetDiscoveryModeResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetDiscoveryMode(struct soap *soap, struct _tds__SetDiscoveryMode *tds__SetDiscoveryMode, struct _tds__SetDiscoveryModeResponse *tds__SetDiscoveryModeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetRemoteDiscoveryMode(struct soap *soap, struct _tds__GetRemoteDiscoveryMode *tds__GetRemoteDiscoveryMode, struct _tds__GetRemoteDiscoveryModeResponse *tds__GetRemoteDiscoveryModeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetRemoteDiscoveryMode(struct soap *soap, struct _tds__SetRemoteDiscoveryMode *tds__SetRemoteDiscoveryMode, struct _tds__SetRemoteDiscoveryModeResponse *tds__SetRemoteDiscoveryModeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetDPAddresses(struct soap *soap, struct _tds__GetDPAddresses *tds__GetDPAddresses, struct _tds__GetDPAddressesResponse *tds__GetDPAddressesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetEndpointReference(struct soap *soap, struct _tds__GetEndpointReference *tds__GetEndpointReference, struct _tds__GetEndpointReferenceResponse *tds__GetEndpointReferenceResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetRemoteUser(struct soap *soap, struct _tds__GetRemoteUser *tds__GetRemoteUser, struct _tds__GetRemoteUserResponse *tds__GetRemoteUserResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}
 
SOAP_FMAC5 int SOAP_FMAC6 __tds__SetRemoteUser(struct soap *soap, struct _tds__SetRemoteUser *tds__SetRemoteUser, struct _tds__SetRemoteUserResponse *tds__SetRemoteUserResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetUsers(struct soap *soap, struct _tds__GetUsers *tds__GetUsers, struct _tds__GetUsersResponse *tds__GetUsersResponse)
{
    if (NULL == tdsGetUsersCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetUsersCb(soap, tds__GetUsers, tds__GetUsersResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__CreateUsers(struct soap *soap, struct _tds__CreateUsers *tds__CreateUsers, struct _tds__CreateUsersResponse *tds__CreateUsersResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__DeleteUsers(struct soap *soap, struct _tds__DeleteUsers *tds__DeleteUsers, struct _tds__DeleteUsersResponse *tds__DeleteUsersResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetUser(struct soap *soap, struct _tds__SetUser *tds__SetUser, struct _tds__SetUserResponse *tds__SetUserResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetWsdlUrl(struct soap *soap, struct _tds__GetWsdlUrl *tds__GetWsdlUrl, struct _tds__GetWsdlUrlResponse *tds__GetWsdlUrlResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tan__GetRules(struct soap *soap, struct _tan__GetRules *tan__GetRules, struct _tan__GetRulesResponse *tan__GetRulesResponse)
{
    if (NULL == tanGetRulesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tanGetRulesCb(soap, tan__GetRules, tan__GetRulesResponse);

}

SOAP_FMAC5 int SOAP_FMAC6 __tptz__GetPresets(struct soap *soap, struct _tptz__GetPresets *tptz__GetPresets, struct _tptz__GetPresetsResponse *tptz__GetPresetsResponse)
{
    return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __tptz__GetConfigurations(struct soap *soap, struct _tptz__GetConfigurations *tptz__GetConfigurations, struct _tptz__GetConfigurationsResponse *tptz__GetConfigurationsResponse)
{
    return SOAP_OK;
}

SOAP_FMAC5 int SOAP_FMAC6 __tan__GetAnalyticsModules(struct soap *soap, struct _tan__GetAnalyticsModules *tan__GetAnalyticsModules, struct _tan__GetAnalyticsModulesResponse *tan__GetAnalyticsModulesResponse)
{
    
    if (NULL == tdsGetAnalyticsModulesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetAnalyticsModulesCb(soap, tan__GetAnalyticsModules, tan__GetAnalyticsModulesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetCapabilities(struct soap *soap, struct _tds__GetCapabilities *tds__GetCapabilities, struct _tds__GetCapabilitiesResponse *tds__GetCapabilitiesResponse)
{
    if (NULL == tdsGetCapabilitiesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetCapabilitiesCb(soap, tds__GetCapabilities, tds__GetCapabilitiesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetDPAddresses(struct soap *soap, struct _tds__SetDPAddresses *tds__SetDPAddresses, struct _tds__SetDPAddressesResponse *tds__SetDPAddressesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetHostname(struct soap *soap, struct _tds__GetHostname *tds__GetHostname, struct _tds__GetHostnameResponse *tds__GetHostnameResponse)
{
    if (NULL == tdsGetHostnameCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetHostnameCb(soap, tds__GetHostname, tds__GetHostnameResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetHostname(struct soap *soap, struct _tds__SetHostname *tds__SetHostname, struct _tds__SetHostnameResponse *tds__SetHostnameResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetHostnameFromDHCP(struct soap *soap, struct _tds__SetHostnameFromDHCP *tds__SetHostnameFromDHCP, struct _tds__SetHostnameFromDHCPResponse *tds__SetHostnameFromDHCPResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetDNS(struct soap *soap, struct _tds__GetDNS *tds__GetDNS, struct _tds__GetDNSResponse *tds__GetDNSResponse)
{
    if (NULL == tdsGetDNSCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetDNSCb(soap, tds__GetDNS, tds__GetDNSResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetDNS(struct soap* s, struct _tds__SetDNS *tds__SetDNS, struct _tds__SetDNSResponse *tds__SetDNSResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetNTP(struct soap *soap, struct _tds__GetNTP *tds__GetNTP, struct _tds__GetNTPResponse *tds__GetNTPResponse)
{
    if (NULL == tdsGetNTPCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetNTPCb(soap, tds__GetNTP, tds__GetNTPResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetNTP(struct soap *s, struct _tds__SetNTP *tds__SetNTP, struct _tds__SetNTPResponse *tds__SetNTPResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetDynamicDNS(struct soap *s, struct _tds__GetDynamicDNS *tds__GetDynamicDNS, struct _tds__GetDynamicDNSResponse *tds__GetDynamicDNSResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetDynamicDNS(struct soap *s, struct _tds__SetDynamicDNS *tds__SetDynamicDNS, struct _tds__SetDynamicDNSResponse *tds__SetDynamicDNSResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetNetworkInterfaces(struct soap *soap, struct _tds__GetNetworkInterfaces *tds__GetNetworkInterfaces, struct _tds__GetNetworkInterfacesResponse *tds__GetNetworkInterfacesResponse)
{
    if (NULL == tdsGetNetworkInterfacesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetNetworkInterfacesCb(soap, tds__GetNetworkInterfaces, tds__GetNetworkInterfacesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetNetworkInterfaces(struct soap *soap, struct _tds__SetNetworkInterfaces *tds__SetNetworkInterfaces, struct _tds__SetNetworkInterfacesResponse *tds__SetNetworkInterfacesResponse)
{
    if (NULL == tdsSetNetworkInterfacesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsSetNetworkInterfacesCb(soap, tds__SetNetworkInterfaces, tds__SetNetworkInterfacesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetNetworkProtocols(struct soap *soap, struct _tds__GetNetworkProtocols *tds__GetNetworkProtocols, struct _tds__GetNetworkProtocolsResponse *tds__GetNetworkProtocolsResponse)
{
    if (NULL == tdsGetNetworkProtocolsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetNetworkProtocolsCb(soap, tds__GetNetworkProtocols, tds__GetNetworkProtocolsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetNetworkProtocols(struct soap *s, struct _tds__SetNetworkProtocols *tds__SetNetworkProtocols, struct _tds__SetNetworkProtocolsResponse *tds__SetNetworkProtocolsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetNetworkDefaultGateway(struct soap *soap, struct _tds__GetNetworkDefaultGateway *tds__GetNetworkDefaultGateway, struct _tds__GetNetworkDefaultGatewayResponse *tds__GetNetworkDefaultGatewayResponse)
{
    if (NULL == tdsGetNetworkDefaultGatewayCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetNetworkDefaultGatewayCb(soap, tds__GetNetworkDefaultGateway, tds__GetNetworkDefaultGatewayResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetNetworkDefaultGateway(struct soap *s, struct _tds__SetNetworkDefaultGateway *tds__SetNetworkDefaultGateway, struct _tds__SetNetworkDefaultGatewayResponse *tds__SetNetworkDefaultGatewayResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetZeroConfiguration(struct soap *s, struct _tds__GetZeroConfiguration *tds__GetZeroConfiguration, struct _tds__GetZeroConfigurationResponse *tds__GetZeroConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetZeroConfiguration(struct soap* s, struct _tds__SetZeroConfiguration *tds__SetZeroConfiguration, struct _tds__SetZeroConfigurationResponse *tds__SetZeroConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetIPAddressFilter(struct soap *s, struct _tds__GetIPAddressFilter *tds__GetIPAddressFilter, struct _tds__GetIPAddressFilterResponse *tds__GetIPAddressFilterResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetIPAddressFilter(struct soap *s, struct _tds__SetIPAddressFilter *tds__SetIPAddressFilter, struct _tds__SetIPAddressFilterResponse *tds__SetIPAddressFilterResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__AddIPAddressFilter(struct soap *s, struct _tds__AddIPAddressFilter *tds__AddIPAddressFilter, struct _tds__AddIPAddressFilterResponse *tds__AddIPAddressFilterResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__RemoveIPAddressFilter(struct soap *s, struct _tds__RemoveIPAddressFilter *tds__RemoveIPAddressFilter, struct _tds__RemoveIPAddressFilterResponse *tds__RemoveIPAddressFilterResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetAccessPolicy(struct soap *s, struct _tds__GetAccessPolicy *tds__GetAccessPolicy, struct _tds__GetAccessPolicyResponse *tds__GetAccessPolicyResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetAccessPolicy(struct soap *s, struct _tds__SetAccessPolicy *tds__SetAccessPolicy, struct _tds__SetAccessPolicyResponse *tds__SetAccessPolicyResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__CreateCertificate(struct soap *s, struct _tds__CreateCertificate *tds__CreateCertificate, struct _tds__CreateCertificateResponse *tds__CreateCertificateResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetCertificates(struct soap *soap, struct _tds__GetCertificates *tds__GetCertificates, struct _tds__GetCertificatesResponse *tds__GetCertificatesResponse)
{
    if (NULL == tdsGetCertificatesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetCertificatesCb(soap, tds__GetCertificates, tds__GetCertificatesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetCertificatesStatus(struct soap *soap, struct _tds__GetCertificatesStatus *tds__GetCertificatesStatus, struct _tds__GetCertificatesStatusResponse *tds__GetCertificatesStatusResponse)
{
    if (NULL == tdsGetCertificatesStatusCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetCertificatesStatusCb(soap, tds__GetCertificatesStatus, tds__GetCertificatesStatusResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetCertificatesStatus(struct soap *s, struct _tds__SetCertificatesStatus *tds__SetCertificatesStatus, struct _tds__SetCertificatesStatusResponse *tds__SetCertificatesStatusResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__DeleteCertificates(struct soap *s, struct _tds__DeleteCertificates *tds__DeleteCertificates, struct _tds__DeleteCertificatesResponse *tds__DeleteCertificatesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetPkcs10Request(struct soap *s, struct _tds__GetPkcs10Request *tds__GetPkcs10Request, struct _tds__GetPkcs10RequestResponse *tds__GetPkcs10RequestResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__LoadCertificates(struct soap *s, struct _tds__LoadCertificates *tds__LoadCertificates, struct _tds__LoadCertificatesResponse *tds__LoadCertificatesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetClientCertificateMode(struct soap *s, struct _tds__GetClientCertificateMode *tds__GetClientCertificateMode, struct _tds__GetClientCertificateModeResponse *tds__GetClientCertificateModeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}
SOAP_FMAC5 int SOAP_FMAC6 __tds__SetClientCertificateMode(struct soap *s, struct _tds__SetClientCertificateMode *tds__SetClientCertificateMode, struct _tds__SetClientCertificateModeResponse *tds__SetClientCertificateModeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetRelayOutputs(struct soap *soap, struct _tds__GetRelayOutputs *tds__GetRelayOutputs, struct _tds__GetRelayOutputsResponse *tds__GetRelayOutputsResponse)
{
    if (NULL == tdsGetRelayOutputsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsGetRelayOutputsCb(soap, tds__GetRelayOutputs, tds__GetRelayOutputsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetRelayOutputSettings(struct soap *soap, struct _tds__SetRelayOutputSettings *tds__SetRelayOutputSettings, struct _tds__SetRelayOutputSettingsResponse *tds__SetRelayOutputSettingsResponse)
{
    if (NULL == tdsSetRelayOutputsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsSetRelayOutputsCb(soap, tds__SetRelayOutputSettings, tds__SetRelayOutputSettingsResponse);
}
SOAP_FMAC5 int SOAP_FMAC6 __tds__SetRelayOutputState(struct soap *soap, struct _tds__SetRelayOutputState *tds__SetRelayOutputState, struct _tds__SetRelayOutputStateResponse *tds__SetRelayOutputStateResponse)
{
    if (NULL == tdsSetRelayOutputsStateCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tdsSetRelayOutputsStateCb(soap, tds__SetRelayOutputState, tds__SetRelayOutputStateResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SendAuxiliaryCommand(struct soap *s, struct _tds__SendAuxiliaryCommand *tds__SendAuxiliaryCommand, struct _tds__SendAuxiliaryCommandResponse *tds__SendAuxiliaryCommandResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetCACertificates(struct soap *s, struct _tds__GetCACertificates *tds__GetCACertificates, struct _tds__GetCACertificatesResponse *tds__GetCACertificatesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__LoadCertificateWithPrivateKey(struct soap *s, struct _tds__LoadCertificateWithPrivateKey *tds__LoadCertificateWithPrivateKey, struct _tds__LoadCertificateWithPrivateKeyResponse *tds__LoadCertificateWithPrivateKeyResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetCertificateInformation(struct soap *s, struct _tds__GetCertificateInformation *tds__GetCertificateInformation, struct _tds__GetCertificateInformationResponse *tds__GetCertificateInformationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__LoadCACertificates(struct soap *s, struct _tds__LoadCACertificates *tds__LoadCACertificates, struct _tds__LoadCACertificatesResponse *tds__LoadCACertificatesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__CreateDot1XConfiguration(struct soap *s, struct _tds__CreateDot1XConfiguration *tds__CreateDot1XConfiguration, struct _tds__CreateDot1XConfigurationResponse *tds__CreateDot1XConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetDot1XConfiguration(struct soap *s, struct _tds__SetDot1XConfiguration *tds__SetDot1XConfiguration, struct _tds__SetDot1XConfigurationResponse *tds__SetDot1XConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetDot1XConfiguration(struct soap *s, struct _tds__GetDot1XConfiguration *tds__GetDot1XConfiguration, struct _tds__GetDot1XConfigurationResponse *tds__GetDot1XConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetDot1XConfigurations(struct soap *s, struct _tds__GetDot1XConfigurations *tds__GetDot1XConfigurations, struct _tds__GetDot1XConfigurationsResponse *tds__GetDot1XConfigurationsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__DeleteDot1XConfiguration(struct soap *s, struct _tds__DeleteDot1XConfiguration *tds__DeleteDot1XConfiguration, struct _tds__DeleteDot1XConfigurationResponse *tds__DeleteDot1XConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetDot11Capabilities(struct soap *s, struct _tds__GetDot11Capabilities *tds__GetDot11Capabilities, struct _tds__GetDot11CapabilitiesResponse *tds__GetDot11CapabilitiesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetDot11Status(struct soap *s, struct _tds__GetDot11Status *tds__GetDot11Status, struct _tds__GetDot11StatusResponse *tds__GetDot11StatusResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__ScanAvailableDot11Networks(struct soap *s, struct _tds__ScanAvailableDot11Networks *tds__ScanAvailableDot11Networks, struct _tds__ScanAvailableDot11NetworksResponse *tds__ScanAvailableDot11NetworksResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetSystemUris(struct soap *s, struct _tds__GetSystemUris *tds__GetSystemUris, struct _tds__GetSystemUrisResponse *tds__GetSystemUrisResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__StartFirmwareUpgrade(struct soap *s, struct _tds__StartFirmwareUpgrade *tds__StartFirmwareUpgrade, struct _tds__StartFirmwareUpgradeResponse *tds__StartFirmwareUpgradeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__StartSystemRestore(struct soap *s, struct _tds__StartSystemRestore *tds__StartSystemRestore, struct _tds__StartSystemRestoreResponse *tds__StartSystemRestoreResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetStorageConfigurations(struct soap *s, struct _tds__GetStorageConfigurations *tds__GetStorageConfigurations, struct _tds__GetStorageConfigurationsResponse *tds__GetStorageConfigurationsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__CreateStorageConfiguration(struct soap *s, struct _tds__CreateStorageConfiguration *tds__CreateStorageConfiguration, struct _tds__CreateStorageConfigurationResponse *tds__CreateStorageConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetStorageConfiguration(struct soap *s, struct _tds__GetStorageConfiguration *tds__GetStorageConfiguration, struct _tds__GetStorageConfigurationResponse *tds__GetStorageConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__SetStorageConfiguration(struct soap *s, struct _tds__SetStorageConfiguration *tds__SetStorageConfiguration, struct _tds__SetStorageConfigurationResponse *tds__SetStorageConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__DeleteStorageConfiguration(struct soap *s, struct _tds__DeleteStorageConfiguration *tds__DeleteStorageConfiguration, struct _tds__DeleteStorageConfigurationResponse *tds__DeleteStorageConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__GetGeoLocation(struct soap *s, struct _tds__GetGeoLocation *tds__GetGeoLocation, struct _tds__GetGeoLocationResponse *tds__GetGeoLocationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}
SOAP_FMAC5 int SOAP_FMAC6 __tds__SetGeoLocation(struct soap *s, struct _tds__SetGeoLocation *tds__SetGeoLocation, struct _tds__SetGeoLocationResponse *tds__SetGeoLocationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tds__DeleteGeoLocation(struct soap *s, struct _tds__DeleteGeoLocation *tds__DeleteGeoLocation, struct _tds__DeleteGeoLocationResponse *tds__DeleteGeoLocationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__PullMessages(struct soap *soap, struct _tev__PullMessages *tev__PullMessages, struct _tev__PullMessagesResponse *tev__PullMessagesResponse)
{
    if (NULL == tevPullMessagesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tevPullMessagesCb(soap, tev__PullMessages, tev__PullMessagesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__Seek(struct soap *s, struct _tev__Seek *tev__Seek, struct _tev__SeekResponse *tev__SeekResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__SetSynchronizationPoint(struct soap *soap, struct _tev__SetSynchronizationPoint *tev__SetSynchronizationPoint, struct _tev__SetSynchronizationPointResponse *tev__SetSynchronizationPointResponse)
{
    if (NULL == tevSetSynchronizationPointCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tevSetSynchronizationPointCb(soap, tev__SetSynchronizationPoint, tev__SetSynchronizationPointResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__Unsubscribe(struct soap *s, struct _wsnt__Unsubscribe *wsnt__Unsubscribe, struct _wsnt__UnsubscribeResponse *wsnt__UnsubscribeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__GetServiceCapabilities(struct soap *soap, struct _tev__GetServiceCapabilities *tev__GetServiceCapabilities, struct _tev__GetServiceCapabilitiesResponse *tev__GetServiceCapabilitiesResponse)
{
    if (NULL == tevGetServiceCapabilitiesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }
    return tevGetServiceCapabilitiesCb(soap, tev__GetServiceCapabilities, tev__GetServiceCapabilitiesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__CreatePullPointSubscription(struct soap *soap, struct _tev__CreatePullPointSubscription *tev__CreatePullPointSubscription, struct _tev__CreatePullPointSubscriptionResponse *tev__CreatePullPointSubscriptionResponse)
{
    if (NULL == tevCreatePullPointSubscriptionCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tevCreatePullPointSubscriptionCb(soap, tev__CreatePullPointSubscription, tev__CreatePullPointSubscriptionResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__GetEventProperties(struct soap *soap, struct _tev__GetEventProperties *tev__GetEventProperties, struct _tev__GetEventPropertiesResponse *tev__GetEventPropertiesResponse)
{
    if (NULL == tevGetEventPropertiesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tevGetEventPropertiesCb(soap, tev__GetEventProperties, tev__GetEventPropertiesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__Renew(struct soap *soap, struct _wsnt__Renew *wsnt__Renew, struct _wsnt__RenewResponse *wsnt__RenewResponse)
{
    if (NULL == tevRenewCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tevRenewCb(soap, wsnt__Renew, wsnt__RenewResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__Unsubscribe_(struct soap *soap, struct _wsnt__Unsubscribe *wsnt__Unsubscribe, struct _wsnt__UnsubscribeResponse *wsnt__UnsubscribeResponse)
{
    if (NULL == tevUnsubscribeCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tevUnsubscribeCb(soap, wsnt__Unsubscribe, wsnt__UnsubscribeResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__Subscribe(struct soap *soap, struct _wsnt__Subscribe *wsnt__Subscribe, struct _wsnt__SubscribeResponse *wsnt__SubscribeResponse)
{
    if (NULL == tevSubscribeCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tevSubscribeCb(soap, wsnt__Subscribe, wsnt__SubscribeResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__GetCurrentMessage(struct soap *soap, struct _wsnt__GetCurrentMessage *wsnt__GetCurrentMessage, struct _wsnt__GetCurrentMessageResponse *wsnt__GetCurrentMessageResponse)
{
    if (NULL == tevGetCurrentMessageCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tevGetCurrentMessageCb(soap, wsnt__GetCurrentMessage, wsnt__GetCurrentMessageResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__Notify(struct soap *soap, struct _wsnt__Notify *wsnt__Notify)
{
    if (NULL == tevNotifyCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tevNotifyCb(soap, wsnt__Notify);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__GetMessages(struct soap *soap, struct _wsnt__GetMessages *wsnt__GetMessages, struct _wsnt__GetMessagesResponse *wsnt__GetMessagesResponse)
{
    if (NULL == tevGetMessagesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return tevGetMessagesCb(soap, wsnt__GetMessages, wsnt__GetMessagesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__DestroyPullPoint(struct soap *s, struct _wsnt__DestroyPullPoint *wsnt__DestroyPullPoint, struct _wsnt__DestroyPullPointResponse *wsnt__DestroyPullPointResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__Notify_(struct soap *s, struct _wsnt__Notify *wsnt__Notify)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__CreatePullPoint(struct soap *s, struct _wsnt__CreatePullPoint *wsnt__CreatePullPoint, struct _wsnt__CreatePullPointResponse *wsnt__CreatePullPointResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__Renew_(struct soap *s, struct _wsnt__Renew *wsnt__Renew, struct _wsnt__RenewResponse *wsnt__RenewResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__Unsubscribe__(struct soap *s, struct _wsnt__Unsubscribe *wsnt__Unsubscribe, struct _wsnt__UnsubscribeResponse *wsnt__UnsubscribeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__PauseSubscription(struct soap *s, struct _wsnt__PauseSubscription *wsnt__PauseSubscription, struct _wsnt__PauseSubscriptionResponse *wsnt__PauseSubscriptionResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __tev__ResumeSubscription(struct soap *s, struct _wsnt__ResumeSubscription *wsnt__ResumeSubscription, struct _wsnt__ResumeSubscriptionResponse *wsnt__ResumeSubscriptionResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __timg__GetServiceCapabilities(struct soap *s, struct _timg__GetServiceCapabilities *timg__GetServiceCapabilities, struct _timg__GetServiceCapabilitiesResponse *timg__GetServiceCapabilitiesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __timg__GetImagingSettings(struct soap *soap, struct _timg__GetImagingSettings *timg__GetImagingSettings, struct _timg__GetImagingSettingsResponse *timg__GetImagingSettingsResponse)
{
    if (NULL == timgGetImagingSettingsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return timgGetImagingSettingsCb(soap, timg__GetImagingSettings, timg__GetImagingSettingsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __timg__SetImagingSettings(struct soap *soap, struct _timg__SetImagingSettings *timg__SetImagingSettings, struct _timg__SetImagingSettingsResponse *timg__SetImagingSettingsResponse)
{
    if (NULL == timgSetImagingSettingsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return timgSetImagingSettingsCb(soap, timg__SetImagingSettings, timg__SetImagingSettingsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __timg__GetOptions(struct soap *soap, struct _timg__GetOptions *timg__GetOptions, struct _timg__GetOptionsResponse *timg__GetOptionsResponse)
{
    if (NULL == timgGetOptionsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return timgGetOptionsCb(soap, timg__GetOptions, timg__GetOptionsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __timg__Move(struct soap *s, struct _timg__Move *timg__Move, struct _timg__MoveResponse *timg__MoveResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __timg__Stop(struct soap *s, struct _timg__Stop *timg__Stop, struct _timg__StopResponse *timg__StopResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __timg__GetStatus(struct soap *s, struct _timg__GetStatus *timg__GetStatus, struct _timg__GetStatusResponse *timg__GetStatusResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __timg__GetMoveOptions(struct soap *s, struct _timg__GetMoveOptions *timg__GetMoveOptions, struct _timg__GetMoveOptionsResponse *timg__GetMoveOptionsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __timg__GetPresets(struct soap *soap, struct _timg__GetPresets *timg__GetPresets, struct _timg__GetPresetsResponse *timg__GetPresetsResponse)
{
    if (NULL == timgGetPresetsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return timgGetPresetsCb(soap, timg__GetPresets, timg__GetPresetsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __tmd__GetRelayOutputs(struct soap *s, struct _tds__GetRelayOutputs *tds__GetRelayOutputs, struct _tds__GetRelayOutputsResponse *tds__GetRelayOutputsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}


SOAP_FMAC5 int SOAP_FMAC6 __timg__GetCurrentPreset(struct soap *s, struct _timg__GetCurrentPreset *timg__GetCurrentPreset, struct _timg__GetCurrentPresetResponse *timg__GetCurrentPresetResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __timg__SetCurrentPreset(struct soap *s, struct _timg__SetCurrentPreset *timg__SetCurrentPreset, struct _timg__SetCurrentPresetResponse *timg__SetCurrentPresetResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetServiceCapabilities(struct soap *s, struct _trt__GetServiceCapabilities *trt__GetServiceCapabilities, struct _trt__GetServiceCapabilitiesResponse *trt__GetServiceCapabilitiesResponse)
{
    if (NULL == trtGetServiceCapabilitiesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetServiceCapabilitiesCb(s, trt__GetServiceCapabilities, trt__GetServiceCapabilitiesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetVideoSources(struct soap *soap, struct _trt__GetVideoSources *trt__GetVideoSources, struct _trt__GetVideoSourcesResponse *trt__GetVideoSourcesResponse)
{
    if (NULL == trtGetVideoSourcesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetVideoSourcesCb(soap, trt__GetVideoSources, trt__GetVideoSourcesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioSources(struct soap *s, struct _trt__GetAudioSources *trt__GetAudioSources, struct _trt__GetAudioSourcesResponse *trt__GetAudioSourcesResponse)
{
    if (NULL == trtGetAudioSourcesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetAudioSourcesCb(s, trt__GetAudioSources, trt__GetAudioSourcesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioOutputs(struct soap *s, struct _trt__GetAudioOutputs *trt__GetAudioOutputs, struct _trt__GetAudioOutputsResponse *trt__GetAudioOutputsResponse)
{
    if (NULL == trtGetAudioOutputsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetAudioOutputsCb(s, trt__GetAudioOutputs, trt__GetAudioOutputsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__CreateProfile(struct soap *soap, struct _trt__CreateProfile *trt__CreateProfile, struct _trt__CreateProfileResponse *trt__CreateProfileResponse)
{
    if (NULL == trtCreateProfileCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtCreateProfileCb(soap, trt__CreateProfile, trt__CreateProfileResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetProfile(struct soap *soap, struct _trt__GetProfile *trt__GetProfile, struct _trt__GetProfileResponse *trt__GetProfileResponse)
{
    if (NULL == trtGetProfileCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetProfileCb(soap, trt__GetProfile, trt__GetProfileResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetProfiles(struct soap *soap, struct _trt__GetProfiles *trt__GetProfiles, struct _trt__GetProfilesResponse *trt__GetProfilesResponse)
{
    if (NULL == trtGetProfilesCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetProfilesCb(soap, trt__GetProfiles, trt__GetProfilesResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__AddVideoEncoderConfiguration(struct soap *soap, struct _trt__AddVideoEncoderConfiguration *trt__AddVideoEncoderConfiguration, struct _trt__AddVideoEncoderConfigurationResponse *trt__AddVideoEncoderConfigurationResponse)
{
    if (NULL == trtAddVideoEncoderConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtAddVideoEncoderConfigurationCb(soap, trt__AddVideoEncoderConfiguration, trt__AddVideoEncoderConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__AddVideoSourceConfiguration(struct soap *soap, struct _trt__AddVideoSourceConfiguration *trt__AddVideoSourceConfiguration, struct _trt__AddVideoSourceConfigurationResponse *trt__AddVideoSourceConfigurationResponse)
{
    if (NULL == trtAddVideoSourceConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtAddVideoSourceConfigurationCb(soap, trt__AddVideoSourceConfiguration, trt__AddVideoSourceConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__AddAudioEncoderConfiguration(struct soap *s, struct _trt__AddAudioEncoderConfiguration *trt__AddAudioEncoderConfiguration, struct _trt__AddAudioEncoderConfigurationResponse *trt__AddAudioEncoderConfigurationResponse)
{
    if (NULL == trtAddAudioEncoderConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtAddAudioEncoderConfigurationCb(s, trt__AddAudioEncoderConfiguration, trt__AddAudioEncoderConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__AddAudioSourceConfiguration(struct soap *s, struct _trt__AddAudioSourceConfiguration *trt__AddAudioSourceConfiguration, struct _trt__AddAudioSourceConfigurationResponse *trt__AddAudioSourceConfigurationResponse)
{
    if (NULL == trtAddAudioSourceConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtAddAudioSourceConfigurationCb(s, trt__AddAudioSourceConfiguration, trt__AddAudioSourceConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__AddPTZConfiguration(struct soap *s, struct _trt__AddPTZConfiguration *trt__AddPTZConfiguration, struct _trt__AddPTZConfigurationResponse *trt__AddPTZConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__AddVideoAnalyticsConfiguration(struct soap *s, struct _trt__AddVideoAnalyticsConfiguration *trt__AddVideoAnalyticsConfiguration, struct _trt__AddVideoAnalyticsConfigurationResponse *trt__AddVideoAnalyticsConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__AddMetadataConfiguration(struct soap *s, struct _trt__AddMetadataConfiguration *trt__AddMetadataConfiguration, struct _trt__AddMetadataConfigurationResponse *trt__AddMetadataConfigurationResponse)
{
    if (NULL == trtAddMetadataConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtAddMetadataConfigurationCb(s, trt__AddMetadataConfiguration, trt__AddMetadataConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__AddAudioOutputConfiguration(struct soap *s, struct _trt__AddAudioOutputConfiguration *trt__AddAudioOutputConfiguration, struct _trt__AddAudioOutputConfigurationResponse *trt__AddAudioOutputConfigurationResponse)
{
    if (NULL == trtAddAudioOutputConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    
    return trtAddAudioOutputConfigurationCb(s, trt__AddAudioOutputConfiguration, trt__AddAudioOutputConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__AddAudioDecoderConfiguration(struct soap *s, struct _trt__AddAudioDecoderConfiguration *trt__AddAudioDecoderConfiguration, struct _trt__AddAudioDecoderConfigurationResponse *trt__AddAudioDecoderConfigurationResponse)
{
    if (NULL == trtAddAudioDecoderConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtAddAudioDecoderConfigurationCb(s, trt__AddAudioDecoderConfiguration, trt__AddAudioDecoderConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__RemoveVideoEncoderConfiguration(struct soap *soap, struct _trt__RemoveVideoEncoderConfiguration *trt__RemoveVideoEncoderConfiguration, struct _trt__RemoveVideoEncoderConfigurationResponse *trt__RemoveVideoEncoderConfigurationResponse)
{
    if (NULL == trtRemoveVideoEncoderConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtRemoveVideoEncoderConfigurationCb(soap, trt__RemoveVideoEncoderConfiguration, trt__RemoveVideoEncoderConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__RemoveVideoSourceConfiguration(struct soap *soap, struct _trt__RemoveVideoSourceConfiguration *trt__RemoveVideoSourceConfiguration, struct _trt__RemoveVideoSourceConfigurationResponse *trt__RemoveVideoSourceConfigurationResponse)
{
    if (NULL == trtRemoveVideoSourceConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtRemoveVideoSourceConfigurationCb(soap, trt__RemoveVideoSourceConfiguration, trt__RemoveVideoSourceConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__RemoveAudioEncoderConfiguration(struct soap *soap, struct _trt__RemoveAudioEncoderConfiguration *trt__RemoveAudioEncoderConfiguration, struct _trt__RemoveAudioEncoderConfigurationResponse *trt__RemoveAudioEncoderConfigurationResponse)
{
    if (NULL == trtRemoveAudioEncoderConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtRemoveAudioEncoderConfigurationCb(soap, trt__RemoveAudioEncoderConfiguration, trt__RemoveAudioEncoderConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__RemoveAudioSourceConfiguration(struct soap *soap, struct _trt__RemoveAudioSourceConfiguration *trt__RemoveAudioSourceConfiguration, struct _trt__RemoveAudioSourceConfigurationResponse *trt__RemoveAudioSourceConfigurationResponse)
{
    if (NULL == trtRemoveAudioSourceConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtRemoveAudioSourceConfigurationCb(soap, trt__RemoveAudioSourceConfiguration, trt__RemoveAudioSourceConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__RemovePTZConfiguration(struct soap *s, struct _trt__RemovePTZConfiguration *trt__RemovePTZConfiguration, struct _trt__RemovePTZConfigurationResponse *trt__RemovePTZConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__RemoveVideoAnalyticsConfiguration(struct soap *s, struct _trt__RemoveVideoAnalyticsConfiguration *trt__RemoveVideoAnalyticsConfiguration, struct _trt__RemoveVideoAnalyticsConfigurationResponse *trt__RemoveVideoAnalyticsConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__RemoveMetadataConfiguration(struct soap *s, struct _trt__RemoveMetadataConfiguration *trt__RemoveMetadataConfiguration, struct _trt__RemoveMetadataConfigurationResponse *trt__RemoveMetadataConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__RemoveAudioOutputConfiguration(struct soap *s, struct _trt__RemoveAudioOutputConfiguration *trt__RemoveAudioOutputConfiguration, struct _trt__RemoveAudioOutputConfigurationResponse *trt__RemoveAudioOutputConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__RemoveAudioDecoderConfiguration(struct soap *s, struct _trt__RemoveAudioDecoderConfiguration *trt__RemoveAudioDecoderConfiguration, struct _trt__RemoveAudioDecoderConfigurationResponse *trt__RemoveAudioDecoderConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__DeleteProfile(struct soap *soap, struct _trt__DeleteProfile *trt__DeleteProfile, struct _trt__DeleteProfileResponse *trt__DeleteProfileResponse)
{
    if (NULL == trtDeleteProfileCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtDeleteProfileCb(soap, trt__DeleteProfile, trt__DeleteProfileResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetVideoSourceConfigurations(struct soap *soap, struct _trt__GetVideoSourceConfigurations *trt__GetVideoSourceConfigurations, struct _trt__GetVideoSourceConfigurationsResponse *trt__GetVideoSourceConfigurationsResponse)
{
    if (NULL == trtGetVideoSourceConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetVideoSourceConfigurationsCb(soap, trt__GetVideoSourceConfigurations, trt__GetVideoSourceConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetVideoEncoderConfigurations(struct soap *soap, struct _trt__GetVideoEncoderConfigurations *trt__GetVideoEncoderConfigurations, struct _trt__GetVideoEncoderConfigurationsResponse *trt__GetVideoEncoderConfigurationsResponse)
{
    if (NULL == trtGetVideoEncoderConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetVideoEncoderConfigurationsCb(soap, trt__GetVideoEncoderConfigurations, trt__GetVideoEncoderConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioSourceConfigurations(struct soap *s, struct _trt__GetAudioSourceConfigurations *trt__GetAudioSourceConfigurations, struct _trt__GetAudioSourceConfigurationsResponse *trt__GetAudioSourceConfigurationsResponse)
{
    if (NULL == trtGetAudioSourceConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetAudioSourceConfigurationsCb(s, trt__GetAudioSourceConfigurations, trt__GetAudioSourceConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioEncoderConfigurations(struct soap *s, struct _trt__GetAudioEncoderConfigurations *trt__GetAudioEncoderConfigurations, struct _trt__GetAudioEncoderConfigurationsResponse *trt__GetAudioEncoderConfigurationsResponse)
{
    if (NULL == trtGetAudioEncoderConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }

    return trtGetAudioEncoderConfigurationsCb(s, trt__GetAudioEncoderConfigurations, trt__GetAudioEncoderConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetVideoAnalyticsConfigurations(struct soap *s, struct _trt__GetVideoAnalyticsConfigurations *trt__GetVideoAnalyticsConfigurations, struct _trt__GetVideoAnalyticsConfigurationsResponse *trt__GetVideoAnalyticsConfigurationsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetMetadataConfigurations(struct soap *s, struct _trt__GetMetadataConfigurations *trt__GetMetadataConfigurations, struct _trt__GetMetadataConfigurationsResponse *trt__GetMetadataConfigurationsResponse)
{
    if (NULL == trtGetMetadataConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetMetadataConfigurationsCb(s, trt__GetMetadataConfigurations, trt__GetMetadataConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioOutputConfigurations(struct soap *s, struct _trt__GetAudioOutputConfigurations *trt__GetAudioOutputConfigurations, struct _trt__GetAudioOutputConfigurationsResponse *trt__GetAudioOutputConfigurationsResponse)
{
    if (NULL == trtGetAudioOutputConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetAudioOutputConfigurationsCb(s, trt__GetAudioOutputConfigurations, trt__GetAudioOutputConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioDecoderConfigurations(struct soap *s, struct _trt__GetAudioDecoderConfigurations *trt__GetAudioDecoderConfigurations, struct _trt__GetAudioDecoderConfigurationsResponse *trt__GetAudioDecoderConfigurationsResponse)
{
    if (NULL == trtGetAudioDecoderConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetAudioDecoderConfigurationsCb(s, trt__GetAudioDecoderConfigurations, trt__GetAudioDecoderConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetVideoSourceConfiguration(struct soap *soap, struct _trt__GetVideoSourceConfiguration *trt__GetVideoSourceConfiguration, struct _trt__GetVideoSourceConfigurationResponse *trt__GetVideoSourceConfigurationResponse)
{
    if (NULL == trtGetVideoSourceConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetVideoSourceConfigurationCb(soap, trt__GetVideoSourceConfiguration, trt__GetVideoSourceConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetVideoEncoderConfiguration(struct soap *soap, struct _trt__GetVideoEncoderConfiguration *trt__GetVideoEncoderConfiguration, struct _trt__GetVideoEncoderConfigurationResponse *trt__GetVideoEncoderConfigurationResponse)
{
    if (NULL == trtGetVideoEncoderConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetVideoEncoderConfigurationCb(soap, trt__GetVideoEncoderConfiguration, trt__GetVideoEncoderConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioSourceConfiguration(struct soap *s, struct _trt__GetAudioSourceConfiguration *trt__GetAudioSourceConfiguration, struct _trt__GetAudioSourceConfigurationResponse *trt__GetAudioSourceConfigurationResponse)
{
    if (NULL == trtGetAudioSourceConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetAudioSourceConfigurationCb(s, trt__GetAudioSourceConfiguration, trt__GetAudioSourceConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioEncoderConfiguration(struct soap *s, struct _trt__GetAudioEncoderConfiguration *trt__GetAudioEncoderConfiguration, struct _trt__GetAudioEncoderConfigurationResponse *trt__GetAudioEncoderConfigurationResponse)
{
    if (NULL == trtGetAudioEncoderConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetAudioEncoderConfigurationCb(s, trt__GetAudioEncoderConfiguration, trt__GetAudioEncoderConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetVideoAnalyticsConfiguration(struct soap* s, struct _trt__GetVideoAnalyticsConfiguration *trt__GetVideoAnalyticsConfiguration, struct _trt__GetVideoAnalyticsConfigurationResponse *trt__GetVideoAnalyticsConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetMetadataConfiguration(struct soap* s, struct _trt__GetMetadataConfiguration *trt__GetMetadataConfiguration, struct _trt__GetMetadataConfigurationResponse *trt__GetMetadataConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioOutputConfiguration(struct soap* s, struct _trt__GetAudioOutputConfiguration *trt__GetAudioOutputConfiguration, struct _trt__GetAudioOutputConfigurationResponse *trt__GetAudioOutputConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioDecoderConfiguration(struct soap* s, struct _trt__GetAudioDecoderConfiguration *trt__GetAudioDecoderConfiguration, struct _trt__GetAudioDecoderConfigurationResponse *trt__GetAudioDecoderConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetCompatibleVideoEncoderConfigurations(struct soap* s, struct _trt__GetCompatibleVideoEncoderConfigurations *trt__GetCompatibleVideoEncoderConfigurations, struct _trt__GetCompatibleVideoEncoderConfigurationsResponse *trt__GetCompatibleVideoEncoderConfigurationsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetCompatibleVideoSourceConfigurations(struct soap* s, struct _trt__GetCompatibleVideoSourceConfigurations *trt__GetCompatibleVideoSourceConfigurations, struct _trt__GetCompatibleVideoSourceConfigurationsResponse *trt__GetCompatibleVideoSourceConfigurationsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetCompatibleAudioEncoderConfigurations(struct soap* s, struct _trt__GetCompatibleAudioEncoderConfigurations *trt__GetCompatibleAudioEncoderConfigurations, struct _trt__GetCompatibleAudioEncoderConfigurationsResponse *trt__GetCompatibleAudioEncoderConfigurationsResponse)
{
    if (NULL == trtGetCompatibleAudioEncoderConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetCompatibleAudioEncoderConfigurationsCb(s, trt__GetCompatibleAudioEncoderConfigurations, trt__GetCompatibleAudioEncoderConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetCompatibleAudioSourceConfigurations(struct soap* s, struct _trt__GetCompatibleAudioSourceConfigurations *trt__GetCompatibleAudioSourceConfigurations, struct _trt__GetCompatibleAudioSourceConfigurationsResponse *trt__GetCompatibleAudioSourceConfigurationsResponse)
{
    if (NULL == trtGetCompatibleAudioSourceConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetCompatibleAudioSourceConfigurationsCb(s, trt__GetCompatibleAudioSourceConfigurations, trt__GetCompatibleAudioSourceConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetCompatibleVideoAnalyticsConfigurations(struct soap* s, struct _trt__GetCompatibleVideoAnalyticsConfigurations *trt__GetCompatibleVideoAnalyticsConfigurations, struct _trt__GetCompatibleVideoAnalyticsConfigurationsResponse *trt__GetCompatibleVideoAnalyticsConfigurationsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetCompatibleMetadataConfigurations(struct soap* s, struct _trt__GetCompatibleMetadataConfigurations *trt__GetCompatibleMetadataConfigurations, struct _trt__GetCompatibleMetadataConfigurationsResponse *trt__GetCompatibleMetadataConfigurationsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetCompatibleAudioOutputConfigurations(struct soap *s, struct _trt__GetCompatibleAudioOutputConfigurations *trt__GetCompatibleAudioOutputConfigurations, struct _trt__GetCompatibleAudioOutputConfigurationsResponse *trt__GetCompatibleAudioOutputConfigurationsResponse)
{
    if (NULL == trtGetCompatibleAudioOutputConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetCompatibleAudioOutputConfigurationsCb(s, trt__GetCompatibleAudioOutputConfigurations, trt__GetCompatibleAudioOutputConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetCompatibleAudioDecoderConfigurations(struct soap *s, struct _trt__GetCompatibleAudioDecoderConfigurations *trt__GetCompatibleAudioDecoderConfigurations, struct _trt__GetCompatibleAudioDecoderConfigurationsResponse *trt__GetCompatibleAudioDecoderConfigurationsResponse)
{
    if (NULL == trtGetCompatibleAudioDecoderConfigurationsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    
    return trtGetCompatibleAudioDecoderConfigurationsCb(s, trt__GetCompatibleAudioDecoderConfigurations, trt__GetCompatibleAudioDecoderConfigurationsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetVideoSourceConfiguration(struct soap *soap, struct _trt__SetVideoSourceConfiguration *trt__SetVideoSourceConfiguration, struct _trt__SetVideoSourceConfigurationResponse *trt__SetVideoSourceConfigurationResponse)
{
    if (NULL == trtSetVideoSourceConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtSetVideoSourceConfigurationCb(soap, trt__SetVideoSourceConfiguration, trt__SetVideoSourceConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetVideoEncoderConfiguration(struct soap *soap, struct _trt__SetVideoEncoderConfiguration *trt__SetVideoEncoderConfiguration, struct _trt__SetVideoEncoderConfigurationResponse *trt__SetVideoEncoderConfigurationResponse)
{
    if (NULL == trtSetVideoEncoderConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtSetVideoEncoderConfigurationCb(soap, trt__SetVideoEncoderConfiguration, trt__SetVideoEncoderConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetAudioSourceConfiguration(struct soap *soap, struct _trt__SetAudioSourceConfiguration *trt__SetAudioSourceConfiguration, struct _trt__SetAudioSourceConfigurationResponse *trt__SetAudioSourceConfigurationResponse)
{
    if (NULL == trtSetAudioSourceConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtSetAudioSourceConfigurationCb(soap, trt__SetAudioSourceConfiguration, trt__SetAudioSourceConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetAudioEncoderConfiguration(struct soap *soap, struct _trt__SetAudioEncoderConfiguration *trt__SetAudioEncoderConfiguration, struct _trt__SetAudioEncoderConfigurationResponse *trt__SetAudioEncoderConfigurationResponse)
{
    if (NULL == trtSetAudioEncoderConfigurationCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtSetAudioEncoderConfigurationCb(soap, trt__SetAudioEncoderConfiguration, trt__SetAudioEncoderConfigurationResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetVideoAnalyticsConfiguration(struct soap *s, struct _trt__SetVideoAnalyticsConfiguration *trt__SetVideoAnalyticsConfiguration, struct _trt__SetVideoAnalyticsConfigurationResponse *trt__SetVideoAnalyticsConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetMetadataConfiguration(struct soap *s, struct _trt__SetMetadataConfiguration *trt__SetMetadataConfiguration, struct _trt__SetMetadataConfigurationResponse *trt__SetMetadataConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetAudioOutputConfiguration(struct soap *s, struct _trt__SetAudioOutputConfiguration *trt__SetAudioOutputConfiguration, struct _trt__SetAudioOutputConfigurationResponse *trt__SetAudioOutputConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetAudioDecoderConfiguration(struct soap *s, struct _trt__SetAudioDecoderConfiguration *trt__SetAudioDecoderConfiguration, struct _trt__SetAudioDecoderConfigurationResponse *trt__SetAudioDecoderConfigurationResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetVideoSourceConfigurationOptions(struct soap *soap, struct _trt__GetVideoSourceConfigurationOptions *trt__GetVideoSourceConfigurationOptions, struct _trt__GetVideoSourceConfigurationOptionsResponse *trt__GetVideoSourceConfigurationOptionsResponse)
{
    if (NULL == trtGetVideoSourceConfigurationOptionsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetVideoSourceConfigurationOptionsCb(soap, trt__GetVideoSourceConfigurationOptions, trt__GetVideoSourceConfigurationOptionsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetVideoEncoderConfigurationOptions(struct soap *soap, struct _trt__GetVideoEncoderConfigurationOptions *trt__GetVideoEncoderConfigurationOptions, struct _trt__GetVideoEncoderConfigurationOptionsResponse *trt__GetVideoEncoderConfigurationOptionsResponse)
{
    if (NULL == trtGetVideoEncoderConfigurationOptionsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetVideoEncoderConfigurationOptionsCb(soap, trt__GetVideoEncoderConfigurationOptions, trt__GetVideoEncoderConfigurationOptionsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioSourceConfigurationOptions(struct soap *s, struct _trt__GetAudioSourceConfigurationOptions *trt__GetAudioSourceConfigurationOptions, struct _trt__GetAudioSourceConfigurationOptionsResponse *trt__GetAudioSourceConfigurationOptionsResponse)
{
    if (NULL == trtGetAudioSourceConfigurationOptionsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s); 
    }
    return trtGetAudioSourceConfigurationOptionsCb(s, trt__GetAudioSourceConfigurationOptions,trt__GetAudioSourceConfigurationOptionsResponse );
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioEncoderConfigurationOptions(struct soap *s, struct _trt__GetAudioEncoderConfigurationOptions *trt__GetAudioEncoderConfigurationOptions, struct _trt__GetAudioEncoderConfigurationOptionsResponse *trt__GetAudioEncoderConfigurationOptionsResponse)
{
    if (NULL == trtGetAudioEncoderConfigurationOptionsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetAudioEncoderConfigurationOptionsCb(s, trt__GetAudioEncoderConfigurationOptions, trt__GetAudioEncoderConfigurationOptionsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetMetadataConfigurationOptions(struct soap *s, struct _trt__GetMetadataConfigurationOptions *trt__GetMetadataConfigurationOptions, struct _trt__GetMetadataConfigurationOptionsResponse *trt__GetMetadataConfigurationOptionsResponse)
{
    if (NULL == trtGetMetadataConfigurationOptionsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    return trtGetMetadataConfigurationOptionsCb(s, trt__GetMetadataConfigurationOptions, trt__GetMetadataConfigurationOptionsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioOutputConfigurationOptions(struct soap *s, struct _trt__GetAudioOutputConfigurationOptions *trt__GetAudioOutputConfigurationOptions, struct _trt__GetAudioOutputConfigurationOptionsResponse *trt__GetAudioOutputConfigurationOptionsResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetAudioDecoderConfigurationOptions(struct soap *s, struct _trt__GetAudioDecoderConfigurationOptions *trt__GetAudioDecoderConfigurationOptions, struct _trt__GetAudioDecoderConfigurationOptionsResponse *trt__GetAudioDecoderConfigurationOptionsResponse)
{
    if (NULL == trtGetAudioDecoderConfigurationOptionsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
    }
    
    return trtGetAudioDecoderConfigurationOptionsCb(s, trt__GetAudioDecoderConfigurationOptions, trt__GetAudioDecoderConfigurationOptionsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetGuaranteedNumberOfVideoEncoderInstances(struct soap *s, struct _trt__GetGuaranteedNumberOfVideoEncoderInstances *trt__GetGuaranteedNumberOfVideoEncoderInstances, struct _trt__GetGuaranteedNumberOfVideoEncoderInstancesResponse *trt__GetGuaranteedNumberOfVideoEncoderInstancesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetStreamUri(struct soap *soap, struct _trt__GetStreamUri *trt__GetStreamUri, struct _trt__GetStreamUriResponse *trt__GetStreamUriResponse)
{
    if (NULL == trtGetStreamUriCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetStreamUriCb(soap, trt__GetStreamUri, trt__GetStreamUriResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__StartMulticastStreaming(struct soap *s, struct _trt__StartMulticastStreaming *trt__StartMulticastStreaming, struct _trt__StartMulticastStreamingResponse *trt__StartMulticastStreamingResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__StopMulticastStreaming(struct soap *s, struct _trt__StopMulticastStreaming *trt__StopMulticastStreaming, struct _trt__StopMulticastStreamingResponse *trt__StopMulticastStreamingResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetSynchronizationPoint(struct soap *soap, struct _trt__SetSynchronizationPoint *trt__SetSynchronizationPoint, struct _trt__SetSynchronizationPointResponse *trt__SetSynchronizationPointResponse)
{
    if (NULL == trtSetSynchronizationPointCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtSetSynchronizationPointCb(soap, trt__SetSynchronizationPoint, trt__SetSynchronizationPointResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetSnapshotUri(struct soap *soap, struct _trt__GetSnapshotUri *trt__GetSnapshotUri, struct _trt__GetSnapshotUriResponse *trt__GetSnapshotUriResponse)
{
    if (NULL == trtGetSnapshotUriCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetSnapshotUriCb(soap, trt__GetSnapshotUri, trt__GetSnapshotUriResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetVideoSourceModes(struct soap *s, struct _trt__GetVideoSourceModes *trt__GetVideoSourceModes, struct _trt__GetVideoSourceModesResponse *trt__GetVideoSourceModesResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetVideoSourceMode(struct soap *s, struct _trt__SetVideoSourceMode *trt__SetVideoSourceMode, struct _trt__SetVideoSourceModeResponse *trt__SetVideoSourceModeResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetOSDs(struct soap *soap, struct _trt__GetOSDs *trt__GetOSDs, struct _trt__GetOSDsResponse *trt__GetOSDsResponse)
{
    if (NULL == trtGetOSDsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetOSDsCb(soap, trt__GetOSDs, trt__GetOSDsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetOSDOptions(struct soap *soap, struct _trt__GetOSDOptions *trt__GetOSDOptions, struct _trt__GetOSDOptionsResponse *trt__GetOSDOptionsResponse)
{
    if (NULL == trtGetOSDOptionsCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtGetOSDOptionsCb(soap, trt__GetOSDOptions, trt__GetOSDOptionsResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__GetOSD(struct soap *s, struct _trt__GetOSD *trt__GetOSD, struct _trt__GetOSDResponse *trt__GetOSDResponse)
{
    return ONVIF_ACTION_NOT_SUPPORTED_FUNC(s);
}    

SOAP_FMAC5 int SOAP_FMAC6 __trt__SetOSD(struct soap *soap, struct _trt__SetOSD *trt__SetOSD, struct _trt__SetOSDResponse *trt__SetOSDResponse)
{
    if (NULL == trtSetOSDCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtSetOSDCb(soap, trt__SetOSD, trt__SetOSDResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__CreateOSD(struct soap *soap, struct _trt__CreateOSD *trt__CreateOSD, struct _trt__CreateOSDResponse *trt__CreateOSDResponse)
{
    if (NULL == trtCreateOSDCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtCreateOSDCb(soap, trt__CreateOSD, trt__CreateOSDResponse);
}

SOAP_FMAC5 int SOAP_FMAC6 __trt__DeleteOSD(struct soap *soap, struct _trt__DeleteOSD *trt__DeleteOSD, struct _trt__DeleteOSDResponse *trt__DeleteOSDResponse)
{
    if (NULL == trtDeleteOSDCb)
    {
        return ONVIF_ACTION_NOT_SUPPORTED_FUNC(soap);
    }

    return trtDeleteOSDCb(soap, trt__DeleteOSD, trt__DeleteOSDResponse);
}

