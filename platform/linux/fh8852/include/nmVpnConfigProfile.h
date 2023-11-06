/**
 * @file nmApi.h
 *
 * @brief Network Manager(NM)模块提供给外界的接口
 *
 * @author Chrissie 2015-7-27
 */
#ifndef _NM_VPN_CONFIG_PROFILE_H_
#define _NM_VPN_CONFIG_PROFILE_H_

#include "networkDevice.h"
#include "nmApi.h"
#include "ulist.h"
#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#if 0
typedef struct nmVpnProfile_t{
    nmVpnType_e vpnType;
    char *key;               //???
    char *name;
    char *server;
    char *username;
    char *password;
    ulist_t *dnsServers;   //char *dnsServers[];
    ulist_t *searchDomains;//char *searchDomains[];
    ulist_t *routes;       //char *routes[];
    bool_t mppe; //???  //默认为TRUE
    char *l2tpSecret;// = "";     // 9
    char *ipsecIdentifier;// = "";// 10
    char *ipsecSecret;// = "";    // 11
    char *ipsecUserCert;// = "";  // 12
    char *ipsecCaCert;// = "";    // 13
    char *ipsecServerCert;// = "";// 14
    bool_t saveLogin;  //默认为FALSE
}nmVpnProfile_t;
#endif

/*void netVpnStart(nmVpnProfile_t *profile);
void netVpnStop();
nmVpnProfile_t *nmVpnProfileMalloc();
void nmVpnProfileFree(nmVpnProfile_t *profile);*/
nmVpnProfile_t *nmVpnCurrentProfileGet();
status_t nmVpnCfgPreModifyProcess();
status_t nmVpnCfgPostModifyProcess();
void nmVpnProfileFree(nmVpnProfile_t *profile);
#ifdef __cplusplus
}
#endif

#endif
