/**
 * @file nmApi.h
 *
 * @brief Network Manager(NM)模块提供给外界的接口
 *
 * @author Chrissie 2015-7-27
 */
#ifndef _NM_CONFIG_PROFILE_H_
#define _NM_CONFIG_PROFILE_H_

#include "nmConfig.h"
#include "coreBaseTypes.h"
#include "nmApi.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nmBasicAccessProfile_t{
    nmBasicAccessMode_e ethMode;

    nmIpConnectType_e netType;
    char *ipAddress;              
    char *ipMask;
    char *gateway;
    ulist_t *dnsServers;   
    ulist_t *searchDomains;
    
    bool_t useDhcpDns; 
    int32_t dhcpOption;
    int32_t dhcpOption120;
    int32_t dhcpNtp;
    int32_t useOpt100And101;
    bool_t useDhcpVendor;
    char * dhcpVendor;
    bool_t dhcpRenewAp;
    char * dhcpHostname;
    
    char *pppoeUser;
    char *pppoePassword;
    int32_t dhcpOptionAcs;
}nmBasicAccessProfile_t;


//void nmBasicAccessModeSwitchStart(nmBasicAccessProfile_t *profile);
//void netVpnStop();
nmBasicAccessProfile_t *nmBasicAccessProfileMalloc();
void nmBasicAccessProfileFree(nmBasicAccessProfile_t *profile);
status_t nmConfigCurrentProfileGet(nmBasicAccessProfile_t *profile, nmNetType_e netType);

void nmCfgPreModifyProcess();
void nmCfgPostModifyProcess(nmNetType_e netType);
void nmIpv6CfgPreModifyProcess(nmNetType_e netType);
void nmIpv6CfgPostModifyProcess();
void nmCfgIpConflictMonitor();
void nmEthernetCfgPostModifyProcess();
void nmEthernetCfgPreModifyProcess();
nmBasicAccessMode_e nmConfigEthModeMap(nmConfig_t *netConfig);
status_t nmConfigCurrentProfile6Get(nmBasicAccessProfile_t *profile, nmNetType_e netType);
nmBasicAccessMode_e nmConfigEth6ModeMap(nmWanIpv6Config_t *netConfig);
status_t nmWifiBaseCfgPostModifyProcess();
#ifdef __cplusplus
}
#endif

#endif
