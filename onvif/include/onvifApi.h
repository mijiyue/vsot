#ifndef __ONVIF_API__
#define __ONVIF_API__

#ifdef __cplusplus
extern "C" {
#endif

#include "coreBaseTypes.h"
#include "ulist.h"
#include "stdsoap2.h"
#include "soapStub.h"

/******************************************************************************
                                使用说明
 struct soap是环境变量，可重复使用。使用soap_malloc()动态分配内存，由soap自动管
 理内存，调用onvifSoapDestroy()可以释放。struct soap不再使用时需调用
 onvifSoapFree()。struct soap相关操作和soap_status在stdsoap2.h中定义，onvif请求
 、响应消息结构在soapStub.h中定义。
 ******************************************************************************/

/**
 * @brief 生成Message ID
 * @param soap 环境变量
 * @return uuid地址
 */
extern const char *onvifRandUuid(struct soap *soap);

/**
 * @brief 定义并初始化环境变量
 * @param timeout 超时时间
 * @return 环境变量地址
 */
extern struct soap *onvifSoapNew(int32_t timeout);

/**
 * @brief 释放所有动态分配的内存、临时数据和反序列化数据
 * @param soap 环境变量
 */
extern void onvifSoapDestroy(struct soap *soap);

/**
 * @brief 分离并释放soap结构
 * @param soap 环境变量
 */
extern void onvifSoapFree(struct soap *soap);

/******************************************************************************
 *                                                                            *
 * Server-Side Operations                                                     *
 *                                                                            *
 ******************************************************************************/

/**
 * @brief 设置认证的回调定义
 * @return 0/1
 */
typedef int (*onvifSvrSoapAuthInfoFuncPtr)(struct soap *soap);


/**
 * @brief 服务端Probe回掉函数定义
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrWsddProbeFuncPtr)(struct soap *soap, wsdd__ProbeType *request, wsdd__ProbeMatchesType *response);

/**
 * @brief 服务端getServices回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetServicesFuncPtr)(struct soap *soap, struct _tds__GetServices *requset, struct _tds__GetServicesResponse *response);

/**
 * @brief 服务端GetServiceCapabilities回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetServiceCapabilitiesFuncPtr)(struct soap *soap, struct _tds__GetServiceCapabilities *request, struct _tds__GetServiceCapabilitiesResponse *response);

/**
 * @brief 服务端GetDeviceInformation回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetDeviceInformationFuncPtr)(struct soap *soap, struct _tds__GetDeviceInformation *request, struct _tds__GetDeviceInformationResponse *response);


/**
 * @brief 服务端SetSystemDateAndTime回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsSetSystemDateAndTimeFuncPtr)(struct soap *soap, struct _tds__SetSystemDateAndTime *request, struct _tds__SetSystemDateAndTimeResponse *response);

/**
 * @brief 服务端GetSystemDateAndTime回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetSystemDateAndTimeFuncPtr)(struct soap *soap, struct _tds__GetSystemDateAndTime *request, struct _tds__GetSystemDateAndTimeResponse *response);

/**
 * @brief 服务端SystemReboot回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsSystemRebootFuncPtr)(struct soap *soap, struct _tds__SystemReboot *request, struct _tds__SystemRebootResponse *response);

/**
 * @brief 服务端GetScopes回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetScopesFuncPtr)(struct soap *soap, struct _tds__GetScopes *request, struct _tds__GetScopesResponse *response);

/**
 * @brief 服务端SetScopes回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsSetScopesFuncPtr)(struct soap *soap, struct _tds__SetScopes *request, struct _tds__SetScopesResponse *response);

/**
 * @brief 服务端DiscoveryMode回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetDiscoveryModeFuncPtr)(struct soap *soap, struct _tds__GetDiscoveryMode *request, struct _tds__GetDiscoveryModeResponse *response);

/**
 * @brief 服务端GetUsers回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetUsersFuncPtr)(struct soap *soap, struct _tds__GetUsers *request, struct _tds__GetUsersResponse *response);

/**
 * @brief 服务端GetCapabilities回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetCapabilitiesFuncPtr)(struct soap *soap, struct _tds__GetCapabilities *request, struct _tds__GetCapabilitiesResponse *response);

/**
 * @brief 服务端GetHostname回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetHostnameFuncPtr)(struct soap *soap, struct _tds__GetCapabilities *request, struct _tds__GetCapabilitiesResponse *response);

/**
 * @brief 服务端GetDNS回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetDNSFuncPtr)(struct soap *soap, struct _tds__GetDNS *request, struct _tds__GetDNSResponse *response);

/**
 * @brief 服务端GetNTP回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetNTPFuncPtr)(struct soap *soap, struct _tds__GetNTP *request, struct _tds__GetNTPResponse *response);

/**
 * @brief 服务端GetNetworkInterfaces回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetNetworkInterfacesFuncPtr)(struct soap *soap, struct _tds__GetNetworkInterfaces *request, struct _tds__GetNetworkInterfacesResponse *response);

/**
 * @brief 服务端SetNetworkInterfaces回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsSetNetworkInterfacesFuncPtr)(struct soap *soap, struct _tds__SetNetworkInterfaces *request, struct _tds__SetNetworkInterfacesResponse *response);

/**
 * @brief 服务端GetNetworkProtocols回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetNetworkProtocolsFuncPtr)(struct soap *soap, struct _tds__GetNetworkProtocols *request, struct _tds__GetNetworkProtocolsResponse *response);

/**
 * @brief 服务端GetNetworkDefaultGateway回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetNetworkDefaultGatewayFuncPtr)(struct soap *soap, struct _tds__GetNetworkDefaultGateway *request, struct _tds__GetNetworkDefaultGatewayResponse *response);

/**
 * @brief 服务端GetCertificates回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetCertificatesFuncPtr)(struct soap *soap, struct _tds__GetCertificates *request, struct _tds__GetCertificatesResponse *response);

/**
 * @brief 服务端GetCertificatesStatus回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetCertificatesStatusFuncPtr)(struct soap *soap, struct _tds__GetCertificatesStatus *request, struct _tds__GetCertificatesStatusResponse *response);

/**
 * @brief 服务端GetRules回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTanGetRulesFuncPtr)(struct soap *soap, struct _tan__GetRules *request, struct _tan__GetRulesResponse *response);

/**
 * @brief 服务端GetAnalyticsModules回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTdsGetAnalyticsModulesFuncPtr)(struct soap *soap, struct _tan__GetAnalyticsModules *request, struct _tan__GetAnalyticsModulesResponse *response);

/**
 * @brief 服务端SetSynchronizationPoint回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSetTevSynchronizationPointFuncPtr)(struct soap *soap, struct _tev__SetSynchronizationPoint *request, struct _tev__SetSynchronizationPointResponse *response);

/**
 * @brief 服务端GetRelayOutputs回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifGetRelayOutputsFuncPtr)(struct soap *soap, struct _tds__GetRelayOutputs *request, struct _tds__GetRelayOutputsResponse *response);

/**
 * @brief 服务端SetRelayOutputs回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSetRelayOutputsFuncPtr)(struct soap *soap, struct _tds__SetRelayOutputSettings *request, struct _tds__SetRelayOutputSettingsResponse *response);

/**
 * @brief 服务端SetRelayOutputsStatus回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSetRelayOutputsStatusFuncPtr)(struct soap *soap, struct _tds__SetRelayOutputState *request, struct _tds__SetRelayOutputStateResponse *response);

/**
 * @brief 服务端SvrTevPullMessages回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTevPullMessagesFuncPtr)(struct soap *soap, struct _tev__PullMessages *request, struct _tev__PullMessagesResponse *response);

/**
 * @brief 服务端GetServiceCapabilities回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTevGetServiceCapabilitiesFuncPtr)(struct soap *soap, struct _tev__GetServiceCapabilities *request, struct _tev__GetServiceCapabilitiesResponse *response);

/**
 * @brief 服务端CreatePullPointSubscription回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTevCreatePullPointSubscriptionFuncPtr)(struct soap *soap, struct _tev__CreatePullPointSubscription *request, struct _tev__CreatePullPointSubscriptionResponse *response);

/**
 * @brief 服务端GetEventProperties回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTevGetEventPropertiesFuncPtr)(struct soap *soap, struct _tev__GetEventProperties *request, struct _tev__GetEventPropertiesResponse *response);

/**
 * @brief 服务端SvrTevRenew回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTevRenewFuncPtr)(struct soap *soap, struct _wsnt__Renew *wsnt__Renew, struct _wsnt__RenewResponse *response);

/**
 * @brief 服务端SvrTevUnsubscribe回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTevUnsubscribeFuncPtr)(struct soap *soap, struct _wsnt__Unsubscribe *wsnt__Unsubscribe, struct _wsnt__UnsubscribeResponse *response);

/**
 * @brief 服务端SvrTevSubscribe回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTevSubscribeFuncPtr)(struct soap *soap, struct _wsnt__Subscribe *wsnt__Subscribe, struct _wsnt__SubscribeResponse *response);

/**
 * @brief 服务端SvrTevGetCurrentMessage回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTevGetCurrentMessageFuncPtr)(struct soap *soap, struct _wsnt__GetCurrentMessage *wsnt__GetCurrentMessage, struct _wsnt__GetCurrentMessageResponse *response);

/**
 * @brief 服务端SvrTevNotify回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTevNotifyFuncPtr)(struct soap *soap, struct _wsnt__Notify *wsnt__Notify);

/**
 * @brief 服务端SvrTevGetMessages回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTevGetMessagesFuncPtr)(struct soap *soap, struct _wsnt__GetMessages *wsnt__GetMessages, struct _wsnt__GetMessagesResponse *response);


/**
 * @brief 服务端GetImagingSettings回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTimgGetImagingSettingsFuncPtr)(struct soap *soap, struct _timg__GetImagingSettings *request, struct _timg__GetImagingSettingsResponse *response);

/**
 * @brief 服务端SetImagingSettings回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTimgSetImagingSettingsFuncPtr)(struct soap *soap, struct _timg__SetImagingSettings *request, struct _timg__SetImagingSettingsResponse *response);

/**
 * @brief 服务端GetOptions回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTimgGetOptionsFuncPtr)(struct soap *soap, struct _timg__GetOptions *request, struct _timg__GetOptionsResponse *response);

/**
 * @brief 服务端GetPresets回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTimgGetPresetsFuncPtr)(struct soap *soap, struct _timg__GetPresets *request, struct _timg__GetPresetsResponse *response);

/**
 * @brief 服务端GetVideoSources回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetVideoSourcesFuncPtr)(struct soap *soap, struct _trt__GetVideoSources *request, struct _trt__GetVideoSourcesResponse *response);

/**
 * @brief 服务端CreateProfile回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtCreateProfileFuncPtr)(struct soap *soap, struct _trt__CreateProfile *request, struct _trt__CreateProfileResponse *response);

/**
 * @brief 服务端GetProfile回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetProfileFuncPtr)(struct soap *soap, struct _trt__GetProfile *request, struct _trt__GetProfileResponse *response);


/**
 * @brief 服务端GetProfiles回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetProfilesFuncPtr)(struct soap *soap, struct _trt__GetProfiles *request, struct _trt__GetProfilesResponse *response);

/**
 * @brief 服务端AddVideoEncoderConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtAddVideoEncoderConfigurationFuncPtr)(struct soap *soap, struct _trt__AddVideoEncoderConfiguration *request, struct _trt__AddVideoEncoderConfigurationResponse *response);

/**
 * @brief 服务端AddVideoSourceConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtAddVideoSourceConfigurationFuncPtr)(struct soap *soap, struct _trt__AddVideoSourceConfiguration *request, struct _trt__AddVideoSourceConfigurationResponse *response);

/**
 * @brief 服务端AddAudioEncoderConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtAddAudioEncoderConfigurationFuncPtr)(struct soap* soap, struct _trt__AddAudioEncoderConfiguration *trt__AddAudioEncoderConfiguration, struct _trt__AddAudioEncoderConfigurationResponse *trt__AddAudioEncoderConfigurationResponse);
/**
 * @brief 服务端AddAudioSourceConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtAddAudioSourceConfigurationFuncPtr)(struct soap* soap, struct _trt__AddAudioSourceConfiguration *trt__AddAudioSourceConfiguration, struct _trt__AddAudioSourceConfigurationResponse *trt__AddAudioSourceConfigurationResponse);

/**
 * @brief 服务端RemoveVideoEncoderConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtRemoveVideoEncoderConfigurationFuncPtr)(struct soap *soap, struct _trt__RemoveVideoEncoderConfiguration *request, struct _trt__RemoveVideoEncoderConfigurationResponse *response);

/**
 * @brief 服务端RemoveVideoSourceConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtRemoveVideoSourceConfigurationFuncPtr)(struct soap *soap, struct _trt__RemoveVideoSourceConfiguration *request, struct _trt__RemoveVideoSourceConfigurationResponse *response);
/**
 * @brief 服务端RemoveAudioEncoderConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtRemoveAudioEncoderConfigurationFuncPtr)(struct soap *soap, struct _trt__RemoveAudioEncoderConfiguration *trt__RemoveAudioEncoderConfiguration, struct _trt__RemoveAudioEncoderConfigurationResponse *trt__RemoveAudioEncoderConfigurationResponse);

/**
 * @brief 服务端RemoveAudioSourceConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtRemoveAudioSourceConfigurationFuncPtr)(struct soap *soap, struct _trt__RemoveAudioSourceConfiguration *trt__RemoveAudioSourceConfiguration, struct _trt__RemoveAudioSourceConfigurationResponse *trt__RemoveAudioSourceConfigurationResponse);


/**
 * @brief 服务端DeleteProfile回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtDeleteProfileFuncPtr)(struct soap *soap, struct _trt__DeleteProfile *request, struct _trt__DeleteProfileResponse *response);

/**
 * @brief 服务端GetVideoSourceConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetVideoSourceConfigurationsFuncPtr)(struct soap *soap, struct _trt__GetVideoSourceConfigurations *request, struct _trt__GetVideoSourceConfigurationsResponse *response);

/**
 * @brief 服务端GetVideoEncoderConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetVideoEncoderConfigurationsFuncPtr)(struct soap *soap, struct _trt__GetVideoEncoderConfigurations *request, struct _trt__GetVideoEncoderConfigurationsResponse *response);

/**
 * @brief 服务端SetVideoSourceConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtSetVideoSourceConfigurationFuncPtr)(struct soap *soap, struct _trt__SetVideoSourceConfiguration *request, struct _trt__SetVideoSourceConfigurationResponse *response);

/**
 * @brief 服务端SetVideoEncoderConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtSetVideoEncoderConfigurationFuncPtr)(struct soap *soap, struct _trt__SetVideoEncoderConfiguration *request, struct _trt__SetVideoEncoderConfigurationResponse *response);

/**
 * @brief 服务端GetVideoSourceConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetVideoSourceConfigurationFuncPtr)(struct soap *soap, struct _trt__GetVideoSourceConfiguration *request, struct _trt__GetVideoSourceConfigurationResponse *response);

/**
 * @brief 服务端GetVideoEncoderConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetVideoEncoderConfigurationFuncPtr)(struct soap *soap, struct _trt__GetVideoEncoderConfiguration *request, struct _trt__GetVideoEncoderConfigurationResponse *response);

/**
 * @brief 服务端GetVideoSourceConfigurationOptions回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetVideoSourceConfigurationOptionsFuncPtr)(struct soap *soap, struct _trt__GetVideoSourceConfigurationOptions *request, struct _trt__GetVideoSourceConfigurationOptionsResponse *response);

/**
 * @brief 服务端GetVideoEncoderConfigurationOptions回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetVideoEncoderConfigurationOptionsFuncPtr)(struct soap *soap, struct _trt__GetVideoEncoderConfigurationOptions *request, struct _trt__GetVideoEncoderConfigurationOptionsResponse *response);

/**
 * @brief 服务端GetStreamUri回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetStreamUriFuncPtr)(struct soap *soap, struct _trt__GetStreamUri *request, struct _trt__GetStreamUriResponse *response);

/**
 * @brief 服务端SetSynchronizationPoint回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtSetSynchronizationPointFuncPtr)(struct soap *soap, struct _trt__SetSynchronizationPoint *request, struct _trt__SetSynchronizationPointResponse *response);

/**
 * @brief 服务端GetSnapshotUri回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetSnapshotUriFuncPtr)(struct soap *soap, struct _trt__GetSnapshotUri *request, struct _trt__GetSnapshotUriResponse *response);


/**
 * @brief 服务端GetOSDs回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetOSDsFuncPtr)(struct soap *soap, struct _trt__GetOSDs *request, struct _trt__GetOSDsResponse *response);

/**
 * @brief 服务端GetOSDOptions回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetOSDOptionsFuncPtr)(struct soap *soap, struct _trt__GetOSDOptions *request, struct _trt__GetOSDOptionsResponse *response);

/**
 * @brief 服务端SetOSD回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtSetOSDFuncPtr)(struct soap *soap, struct _trt__SetOSD *request, struct _trt__SetOSDResponse *response);

/**
 * @brief 服务端CreateOSD回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtCreateOSDFuncPtr)(struct soap *soap, struct _trt__CreateOSD *request, struct _trt__CreateOSDResponse *response);

/**
 * @brief 服务端DeleteOSD回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtDeleteOSDFuncPtr)(struct soap *soap, struct _trt__DeleteOSD *request, struct _trt__DeleteOSDResponse *response);

void onvifSvrSetAuthInfoFuncRegister(onvifSvrSoapAuthInfoFuncPtr func);

/**
 * @brief 服务端Probe回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrWsddProbeFuncRegister(onvifSvrWsddProbeFuncPtr func);

void onvifSvrTdsGetServicesFuncRegister(onvifSvrTdsGetServicesFuncPtr func);

void onvifSvrTdsGetServiceCapabilitiesFuncRegister(onvifSvrTdsGetServiceCapabilitiesFuncPtr func);

void onvifSvrTdsGetDeviceInformationFuncRegister(onvifSvrTdsGetDeviceInformationFuncPtr func);

/**
 * @brief 服务端SetSystemDateAndTime回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTdsSetSystemDateAndTimeFuncRegister(onvifSvrTdsSetSystemDateAndTimeFuncPtr func);

/**
 * @brief 服务端GetSystemDateAndTime回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTdsGetSystemDateAndTimeFuncRegister(onvifSvrTdsGetSystemDateAndTimeFuncPtr func);

/**
 * @brief 服务端SystemReboot回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTdsSystemRebootFuncRegister(onvifSvrTdsSystemRebootFuncPtr func);

void onvifSvrTdsGetScopesFuncRegister(onvifSvrTdsGetScopesFuncPtr func);

void onvifSvrTdsGetDiscoveryModeFuncRegister(onvifSvrTdsGetDiscoveryModeFuncPtr func);

void onvifSvrTdsGetUsersFuncRegister(onvifSvrTdsGetUsersFuncPtr func);

/**
 * @brief 服务端GetCapabilities回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTdsGetCapabilitiesFuncRegister(onvifSvrTdsGetCapabilitiesFuncPtr func);

void onvifSvrTdsGetHostnameFuncRegister(onvifSvrTdsGetHostnameFuncPtr func);

void onvifSvrTdsGetDNSFuncRegister(onvifSvrTdsGetDNSFuncPtr func);

void onvifSvrTdsGetNTPFuncRegister(onvifSvrTdsGetNTPFuncPtr func);

/**
 * @brief 服务端GetNetworkInterfaces回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTdsGetNetworkInterfacesFuncRegister(onvifSvrTdsGetNetworkInterfacesFuncPtr func);

/**
 * @brief 服务端SetNetworkInterfaces回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTdsSetNetworkInterfacesFuncRegister(onvifSvrTdsSetNetworkInterfacesFuncPtr func);

/**
 * @brief 服务端ServerGetRelayProcess回掉函数注册
 * @param func 回掉函数
 */
extern void onvifTdsGetRelayOutputsFuncRegister(onvifGetRelayOutputsFuncPtr func);

void onvifSvrTdsGetNetworkProtocolsFuncRegister(onvifSvrTdsGetNetworkProtocolsFuncPtr func);
void onvifSvrTdsGetNetworkDefaultGatewayFuncRegister(onvifSvrTdsGetNetworkDefaultGatewayFuncPtr func);
void onvifSvrTdsGetCertificatesFuncRegister(onvifSvrTdsGetCertificatesFuncPtr func);
void onvifSvrTdsGetCertificatesStatusFuncRegister(onvifSvrTdsGetCertificatesStatusFuncPtr func);
void onvifSvrTevPullMessagesFuncRegister(onvifSvrTevPullMessagesFuncPtr func);
void onvifSvrTevGetServiceCapabilitiesFuncRegister(onvifSvrTevGetServiceCapabilitiesFuncPtr func);
void onvifSvrTevCreatePullPointSubscriptionFuncRegister(onvifSvrTevCreatePullPointSubscriptionFuncPtr func);
void onvifSvrTevGetEventPropertiesFuncRegister(onvifSvrTevGetEventPropertiesFuncPtr func);
void onvifSvrTevRenewFuncRegister(onvifSvrTevRenewFuncPtr func);
void onvifSvrTevUnsubscribeFuncRegister(onvifSvrTevUnsubscribeFuncPtr func);
void onvifSvrTevSubscribeFuncRegister(onvifSvrTevSubscribeFuncPtr func);
void onvifSvrTevGetCurrentMessageFuncRegister(onvifSvrTevGetCurrentMessageFuncPtr func);
void onvifSvrTevNotifyFuncRegister(onvifSvrTevNotifyFuncPtr func);
void onvifSvrTevGetMessagesFuncRegister(onvifSvrTevGetMessagesFuncPtr func);

/**
 * @brief 服务端GetImagingSettings回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTimgGetImagingSettingsFuncRegister(onvifSvrTimgGetImagingSettingsFuncPtr func);

/**
 * @brief 服务端SetImagingSettings回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTimgSetImagingSettingsFuncRegister(onvifSvrTimgSetImagingSettingsFuncPtr func);

/**
 * @brief 服务端GetOptions回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTimgGetOptionsFuncRegister(onvifSvrTimgGetOptionsFuncPtr func);

/**
 * @brief 服务端GetPresets回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTimgGetPresetsFuncRegister(onvifSvrTimgGetPresetsFuncPtr func);

/**
 * @brief 服务端GetVideoSources回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtGetVideoSourcesFuncRegister(onvifSvrTrtGetVideoSourcesFuncPtr func);
/**
 * @brief 服务端CreateProfile回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtCreateProfileFuncRegister(onvifSvrTrtCreateProfileFuncPtr func);

/**
 * @brief 服务端GetProfiles回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtGetProfilesFuncRegister(onvifSvrTrtGetProfilesFuncPtr func);

/**
 * @brief 服务端GetProfile回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtGetProfileFuncRegister(onvifSvrTrtGetProfileFuncPtr func);

/**
 * @brief 服务端AddVideoEncoderConfiguration回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtAddVideoEncoderConfigurationFuncRegister(onvifSvrTrtAddVideoEncoderConfigurationFuncPtr func);

/**
 * @brief 服务端AddVideoSourceConfiguration回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtAddVideoSourceConfigurationFuncRegister(onvifSvrTrtAddVideoSourceConfigurationFuncPtr func);

/**
 * @brief 服务端RemoveVideoEncoderConfiguration回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtRemoveVideoEncoderConfigurationFuncRegister(onvifSvrTrtRemoveVideoEncoderConfigurationFuncPtr func);

/**
 * @brief 服务端RemoveVideoSourceConfiguration回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtRemoveVideoSourceConfigurationFuncRegister(onvifSvrTrtRemoveVideoSourceConfigurationFuncPtr func);

/**
 * @brief 服务端DeleteProfile回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtDeleteProfileFuncRegister(onvifSvrTrtDeleteProfileFuncPtr func);

/**
 * @brief 服务端GetVideoSourceConfigurations回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtGetVideoSourceConfigurationsFuncRegister(onvifSvrTrtGetVideoSourceConfigurationsFuncPtr func);

/**
 * @brief 服务端GetVideoEncoderConfigurations回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtGetVideoEncoderConfigurationsFuncRegister(onvifSvrTrtGetVideoEncoderConfigurationsFuncPtr func);

/**
 * @brief 服务端SetVideoSourceConfiguration回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtSetVideoSourceConfigurationFuncRegister(onvifSvrTrtSetVideoSourceConfigurationFuncPtr func);

/**
 * @brief 服务端SetVideoEncoderConfiguration回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtSetVideoEncoderConfigurationFuncRegister(onvifSvrTrtSetVideoEncoderConfigurationFuncPtr func);

void onvifSvrTrtGetVideoSourceConfigurationFuncRegister(onvifSvrTrtGetVideoSourceConfigurationFuncPtr func);

void onvifSvrTrtGetVideoEncoderConfigurationFuncRegister(onvifSvrTrtGetVideoEncoderConfigurationFuncPtr func);

/**
 * @brief 服务端GetVideoSourceConfigurationOptions回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtGetVideoSourceConfigurationOptionsFuncRegister(onvifSvrTrtGetVideoSourceConfigurationOptionsFuncPtr func);

/**
 * @brief 服务端GetVideoEncoderConfigurationOptions回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtGetVideoEncoderConfigurationOptionsFuncRegister(onvifSvrTrtGetVideoEncoderConfigurationOptionsFuncPtr func);

/**
 * @brief 服务端GetStreamUri回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtGetStreamUriFuncRegister(onvifSvrTrtGetStreamUriFuncPtr func);

/**
 * @brief 服务端GetSnapshotUri回掉函数注册
 * @param func 回掉函数
 */
void onvifSvrTrtGetSnapshotUriFuncRegister(onvifSvrTrtGetSnapshotUriFuncPtr func);

/**
 * @brief 服务端GetOSDs回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtGetOSDsFuncRegister(onvifSvrTrtGetOSDsFuncPtr func);

/**
 * @brief 服务端GetOSDOptions回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtGetOSDOptionsFuncRegister(onvifSvrTrtGetOSDOptionsFuncPtr func);

/**
 * @brief 服务端SetOSD回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtSetOSDFuncRegister(onvifSvrTrtSetOSDFuncPtr func);

/**
 * @brief 服务端CreateOSD回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtCreateOSDFuncRegister(onvifSvrTrtCreateOSDFuncPtr func);

/**
 * @brief 服务端DeleteOSD回掉函数注册
 * @param func 回掉函数
 */
extern void onvifSvrTrtDeleteOSDFuncRegister(onvifSvrTrtDeleteOSDFuncPtr func);

/**
 * @brief 服务端启动
 * @param backlog 连接请求队列最大长度
 * @param listenPort TCP端口
 */
extern void onvifServerTaskStart(int32_t backlog, int32_t listenPort);

/**
 * @brief 服务端停止
 */
extern void onvifServerTaskStop(void);

/******************************************************************************
 *                                                                            *
 * Client-Side Call Stubs                                                     *
 *                                                                            *
 ******************************************************************************/

/**
 * @brief 客户端Probe
 * @param soap 环境变量
 * @param request 请求消息
 * @return list保存数据类型为wsdd__ProbeMatchesType，出错返回NULL
 */
extern ulist_t *onvifClientWsddProbe(struct soap *soap, wsdd__ProbeType *request);

/**
 * @brief 客户端wsdd__ProbeMatchesType list释放
 * @param matchesList wsdd__ProbeMatchesType list
 */
extern void onvifClientMatchesListFree(ulist_t *matchesList);

/**
 * @brief 客户端SetSystemDateAndTime
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return SetSystemDateAndTime响应消息，出错返回NULL
 */
extern struct _tds__SetSystemDateAndTimeResponse *onvifClientTdsSetSystemDateAndTime(struct soap *soap, const char *endpoint, struct _tds__SetSystemDateAndTime *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetSystemDateAndTime
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @return GetSystemDateAndTime响应消息，出错返回NULL
 */
extern struct _tds__GetSystemDateAndTimeResponse *onvifClientTdsGetSystemDateAndTime(struct soap *soap, const char *endpoint);

/**
 * @brief 客户端SystemReboot
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param user 用户名
 * @param pswd 密码
 * @return SystemReboot响应消息，出错返回NULL
 */
extern struct _tds__SystemRebootResponse *onvifClientTdsSystemReboot(struct soap *soap, const char *endpoint, const char *user, const char *pswd);

/**
 * @brief 客户端GetCapabilities
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @return GetCapabilities响应消息，出错返回NULL
 */
extern struct _tds__GetCapabilitiesResponse *onvifClientTdsGetCapabilities(struct soap *soap, const char *endpoint, struct _tds__GetCapabilities *request);

/**
 * @brief 客户端GetNetworkInterfaces
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param user 用户名
 * @param pswd 密码
 * @return GetNetworkInterfaces响应消息，出错返回NULL
 */
extern struct _tds__GetNetworkInterfacesResponse *onvifClientTdsGetNetworkInterfaces(struct soap *soap, const char *endpoint, const char *user, const char *pswd);

/**
 * @brief 客户端SetNetworkInterfaces
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return SetNetworkInterfaces响应消息，出错返回NULL
 */
extern struct _tds__SetNetworkInterfacesResponse *onvifClientTdsSetNetworkInterfaces(struct soap *soap, const char *endpoint, struct _tds__SetNetworkInterfaces *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetImagingSettings
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return GetImagingSettings响应消息，出错返回NULL
 */
extern struct _timg__GetImagingSettingsResponse *onvifClientTimgGetImagingSettings(struct soap *soap, const char *endpoint, struct _timg__GetImagingSettings *request, const char *user, const char *pswd);

/**
 * @brief 客户端SetImagingSettings
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return SetImagingSettings响应消息，出错返回NULL
 */
extern struct _timg__SetImagingSettingsResponse *onvifClientTimgSetImagingSettings(struct soap *soap, const char *endpoint, struct _timg__SetImagingSettings *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetOptions
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return GetOptions响应消息，出错返回NULL
 */
extern struct _timg__GetOptionsResponse *onvifClientTimgGetOptions(struct soap *soap, const char *endpoint, struct _timg__GetOptions *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetPresets
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return GetPresets响应消息，出错返回NULL
 */
extern struct _timg__GetPresetsResponse *onvifClientTimgGetPresets(struct soap *soap, const char *endpoint, struct _timg__GetPresets *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetVideoSources
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param user 用户名
 * @param pswd 密码
 * @return GetVideoSources响应消息，出错返回NULL
 */
extern struct _trt__GetVideoSourcesResponse *onvifClientTrtGetVideoSources(struct soap *soap, const char *endpoint, const char *user, const char *pswd);
/**
 * @brief 客户端CreateProfile
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return CreateProfile响应消息，出错返回NULL
 */
extern struct _trt__CreateProfileResponse *onvifClientTrtCreateProfile(struct soap *soap, const char *endpoint, struct _trt__CreateProfile *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetProfiles
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param user 用户名
 * @param pswd 密码
 * @return GetProfiles响应消息，出错返回NULL
 */
extern struct _trt__GetProfilesResponse *onvifClientTrtGetProfiles(struct soap *soap, const char *endpoint, const char *user, const char *pswd);

/**
 * @brief 客户端AddVideoEncoderConfiguration
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return AddVideoEncoderConfiguration响应消息，出错返回NULL
 */
extern struct _trt__AddVideoEncoderConfigurationResponse *onvifClientTrtAddVideoEncoderConfiguration(struct soap *soap, const char *endpoint, struct _trt__AddVideoEncoderConfiguration *request, const char *user, const char *pswd);

/**
 * @brief 客户端AddVideoSourceConfiguration
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return AddVideoSourceConfiguration响应消息，出错返回NULL
 */
extern struct _trt__AddVideoSourceConfigurationResponse *onvifClientTrtAddVideoSourceConfiguration(struct soap *soap, const char *endpoint, struct _trt__AddVideoSourceConfiguration *request, const char *user, const char *pswd);

/**
 * @brief 客户端RemoveVideoEncoderConfiguration
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return RemoveVideoEncoderConfiguration响应消息，出错返回NULL
 */
extern struct _trt__RemoveVideoEncoderConfigurationResponse *onvifClientTrtRemoveVideoEncoderConfiguration(struct soap *soap, const char *endpoint, struct _trt__RemoveVideoEncoderConfiguration *request, const char *user, const char *pswd);

/**
 * @brief 客户端RemoveVideoSourceConfiguration
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return RemoveVideoSourceConfiguration响应消息，出错返回NULL
 */
extern struct _trt__RemoveVideoSourceConfigurationResponse *onvifClientTrtRemoveVideoSourceConfiguration(struct soap *soap, const char *endpoint, struct _trt__RemoveVideoSourceConfiguration *request, const char *user, const char *pswd);

/**
 * @brief 客户端DeleteProfile
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return DeleteProfile响应消息，出错返回NULL
 */
extern struct _trt__DeleteProfileResponse *onvifClientTrtDeleteProfile(struct soap *soap, const char *endpoint, struct _trt__DeleteProfile *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetVideoSourceConfigurations
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param user 用户名
 * @param pswd 密码
 * @return GetVideoSourceConfigurations响应消息，出错返回NULL
 */
extern struct _trt__GetVideoSourceConfigurationsResponse *onvifClientTrtGetVideoSourceConfigurations(struct soap *soap, const char *endpoint, const char *user, const char *pswd);

/**
 * @brief 客户端GetVideoEncoderConfigurations
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param user 用户名
 * @param pswd 密码
 * @return GetVideoEncoderConfigurations响应消息，出错返回NULL
 */
extern struct _trt__GetVideoEncoderConfigurationsResponse *onvifClientTrtGetVideoEncoderConfigurations(struct soap *soap, const char *endpoint, const char *user, const char *pswd);

/**
 * @brief 客户端SetVideoSourceConfiguration
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return SetVideoSourceConfiguration响应消息，出错返回NULL
 */
extern struct _trt__SetVideoSourceConfigurationResponse *onvifClientSetTrtVideoSourceConfiguration(struct soap *soap, const char *endpoint, struct _trt__SetVideoSourceConfiguration *request, const char *user, const char *pswd);

/**
 * @brief 客户端SetVideoEncoderConfiguration
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return SetVideoEncoderConfiguration响应消息，出错返回NULL
 */
extern struct _trt__SetVideoEncoderConfigurationResponse *onvifClientTrtSetVideoEncoderConfiguration(struct soap *soap, const char *endpoint, struct _trt__SetVideoEncoderConfiguration *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetVideoSourceConfigurationOptions
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return GetVideoSourceConfigurationOptions响应消息，出错返回NULL
 */
extern struct _trt__GetVideoSourceConfigurationOptionsResponse *onvifClientTrtGetVideoSourceConfigurationOptions(struct soap *soap, const char *endpoint, struct _trt__GetVideoSourceConfigurationOptions *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetVideoEncoderConfigurationOptions
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return GetVideoEncoderConfigurationOptions响应消息，出错返回NULL
 */
extern struct _trt__GetVideoEncoderConfigurationOptionsResponse *onvifClientTrtGetVideoEncoderConfigurationOptions(struct soap *soap, const char *endpoint, struct _trt__GetVideoEncoderConfigurationOptions *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetStreamUri
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return GetStreamUri响应消息，出错返回NULL
 */
extern struct _trt__GetStreamUriResponse *onvifClientTrtGetStreamUri(struct soap *soap, const char *endpoint, struct _trt__GetStreamUri *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetOSDs
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return GetOSDs响应消息，出错返回NULL
 */
extern struct _trt__GetOSDsResponse *onvifClientTrtGetOSDs(struct soap *soap, const char *endpoint, struct _trt__GetOSDs *request, const char *user, const char *pswd);

/**
 * @brief 客户端GetOSD
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return GetOSD响应消息，出错返回NULL
 */
extern struct _trt__GetOSDOptionsResponse *onvifClientTrtGetOSDOptions(struct soap *soap, const char *endpoint, struct _trt__GetOSDOptions *request, const char *user, const char *pswd);

/**
 * @brief 客户端SetOSD
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return SetOSD响应消息，出错返回NULL
 */
extern struct _trt__SetOSDResponse *onvifClientTrtSetOSD(struct soap *soap, const char *endpoint, struct _trt__SetOSD *request, const char *user, const char *pswd);

/**
 * @brief 客户端CreateOSD
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return CreateOSD响应消息，出错返回NULL
 */
extern struct _trt__CreateOSDResponse *onvifClientTrtCreateOSD(struct soap *soap, const char *endpoint, struct _trt__CreateOSD *request, const char *user, const char *pswd);

/**
 * @brief 客户端DeleteOSD
 * @param soap 环境变量
 * @param endpoint 服务端地址
 * @param request 请求消息
 * @param user 用户名
 * @param pswd 密码
 * @return DeleteOSD响应消息，出错返回NULL
 */
extern struct _trt__DeleteOSDResponse *onvifClientTrtDeleteOSD(struct soap *soap, const char *endpoint, struct _trt__DeleteOSD *request, const char *user, const char *pswd);

/**
 * @brief 服务端GetAudioOutputConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioOutputConfigurationsFuncPtr)(struct soap *s, struct _trt__GetAudioOutputConfigurations *request, struct _trt__GetAudioOutputConfigurationsResponse *response);

/**
 * @brief 服务端addAudioOutputConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtAddAudioOutputConfigurationFuncPtr)(struct soap *s, struct _trt__AddAudioOutputConfiguration *request, struct _trt__AddAudioOutputConfigurationResponse *response);

/**
 * @brief 服务端GetCompatibleAudioDecoderConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetCompatibleAudioDecoderConfigurationsFuncPtr)(struct soap *s, struct _trt__GetCompatibleAudioDecoderConfigurations *request, struct _trt__GetCompatibleAudioDecoderConfigurationsResponse *response);

/**
 * @brief GetAudioDecoderConfigurationOptions
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioDecoderConfigurationOptionsFuncPtr)(struct soap *s, struct _trt__GetAudioDecoderConfigurationOptions *request, struct _trt__GetAudioDecoderConfigurationOptionsResponse *response);

/**
 * @brief 服务端AddAudioDecoderConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtAddAudioDecoderConfigurationFuncPtr)(struct soap *s, struct _trt__AddAudioDecoderConfiguration *request, struct _trt__AddAudioDecoderConfigurationResponse *response);

/**
 * @brief 服务端GetServiceCapabilities回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetServiceCapabilitiesFuncPtr)(struct soap *soap, struct _trt__GetServiceCapabilities *request, struct _trt__GetServiceCapabilitiesResponse *response);

/**
 * @brief 服务端GetAudioSources回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioSourcesFuncPtr)(struct soap *soap, struct _trt__GetAudioSources *request, struct _trt__GetAudioSourcesResponse *response);

/**
 * @brief 服务端GetAudioSourceConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioSourceConfigurationsFuncPtr)(struct soap *soap, struct _trt__GetAudioSourceConfigurations *request, struct _trt__GetAudioSourceConfigurationsResponse *response);

/**
 * @brief 服务端GetAudioSourceConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioSourceConfigurationFuncPtr)(struct soap *soap, struct _trt__GetAudioSourceConfiguration *request, struct _trt__GetAudioSourceConfigurationResponse *response);

/**
 * @brief 服务端GetAudioSourceConfigurationOptions回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioSourceConfigurationOptionsFuncPtr)(struct soap *soap, struct _trt__GetAudioSourceConfigurationOptions *request, struct _trt__GetAudioSourceConfigurationOptionsResponse *response);

/**
 * @brief 服务端GetAudioEncoderConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioEncoderConfigurationsFuncPtr)(struct soap *soap, struct _trt__GetAudioEncoderConfigurations *request, struct _trt__GetAudioEncoderConfigurationsResponse *response);
/**
 * @brief 服务端GetAudioEncoderConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioEncoderConfigurationFuncPtr)(struct soap *soap, struct _trt__GetAudioEncoderConfiguration *request, struct _trt__GetAudioEncoderConfigurationResponse *response);

/**
 * @brief 服务端GetAudioEncoderConfigurationOptions回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioEncoderConfigurationOptionsFuncPtr)(struct soap *soap, struct _trt__GetAudioEncoderConfigurationOptions *request, struct _trt__GetAudioEncoderConfigurationOptionsResponse *response);

/**
 * @brief 服务端GetAudioSourceConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioSourceConfigurationsFuncPtr)(struct soap *soap, struct _trt__GetAudioSourceConfigurations *request, struct _trt__GetAudioSourceConfigurationsResponse *response);

/**
 * @brief 服务端AddAudioSourceConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtAddAudioSourceConfigurationFuncPtr)(struct soap *soap, struct _trt__AddAudioSourceConfiguration *request, struct _trt__AddAudioSourceConfigurationResponse *response);
/**
 * @brief 服务端AddAudioEncoderConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtAddAudioEncoderConfigurationFuncPtr)(struct soap *soap, struct _trt__AddAudioEncoderConfiguration *request, struct _trt__AddAudioEncoderConfigurationResponse *response);

/**
 * @brief 服务端SetAudioSourceConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtSetAudioSourceConfigurationFuncPtr)(struct soap *soap, struct _trt__SetAudioSourceConfiguration *request, struct _trt__SetAudioSourceConfigurationResponse *response);

/**
 * @brief 服务端SetAudioEncoderConfiguration回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtSetAudioEncoderConfigurationFuncPtr)(struct soap *soap, struct _trt__SetAudioEncoderConfiguration *request, struct _trt__SetAudioEncoderConfigurationResponse *response);

/**
 * @brief 服务端GetCompatibleAudioEncoderConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetCompatibleAudioEncoderConfigurationsFuncPtr)(struct soap *soap, struct _trt__GetCompatibleAudioEncoderConfigurations *request, struct _trt__GetCompatibleAudioEncoderConfigurationsResponse *response);

/**
 * @brief 服务端GetCompatibleAudioEncoderConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetMetadataConfigurationOptionsFuncPtr)(struct soap *soap, struct _trt__GetMetadataConfigurationOptions *request, struct _trt__GetMetadataConfigurationOptionsResponse *response);

/**
 * @brief 服务端GetMetadataConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetMetadataConfigurationsFuncPtr)(struct soap *soap, struct _trt__GetMetadataConfigurations *request, struct _trt__GetMetadataConfigurationsResponse *response);

/**
 * @brief 服务端GetMetadataConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtAddMetadataConfigurationFuncPtr)(struct soap *soap, struct _trt__AddMetadataConfiguration *request, struct _trt__AddMetadataConfigurationResponse *response);

/**
 * @brief 服务端GetAudioDecoderConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioDecoderConfigurationsFuncPtr)(struct soap *soap, struct _trt__GetAudioDecoderConfigurations *request, struct _trt__GetAudioDecoderConfigurationsResponse *response);

/**
 * @brief 服务端GetCompatibleAudioSourceConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetCompatibleAudioSourceConfigurationsFuncPtr)(struct soap *soap, struct _trt__GetCompatibleAudioSourceConfigurations *request, struct _trt__GetCompatibleAudioSourceConfigurationsResponse *response);

/**
 * @brief 服务端GetAudioOutputs回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetAudioOutputsFuncPtr)(struct soap *soap, struct _trt__GetAudioOutputs *request, struct _trt__GetAudioOutputsResponse *response);

/**
 * @brief 服务端GetCompatibleAudioOutputConfigurations回掉函数定义
 * @param soap 环境变量
 * @param request 请求消息
 * @param response 响应消息
 * @return soap_status
 */
typedef soap_status (*onvifSvrTrtGetCompatibleAudioOutputConfigurationsFuncPtr)(struct soap *soap, struct _trt__GetCompatibleAudioOutputConfigurations *request, struct _trt__GetCompatibleAudioOutputConfigurationsResponse *response);

#ifdef __cplusplus
}
#endif

#endif

