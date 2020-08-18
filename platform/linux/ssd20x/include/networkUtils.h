/**
 * @file networkUtils.h
 *
 * @brief 需要各个平台单独实现
 *
 * @author Chrissie 2015-7-27
 */
#ifndef _NETWORK_UTILS_H_
#define _NETWORK_UTILS_H_

#include "coreBaseTypes.h"
#include <arpa/inet.h>
#include "nmApi.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif


typedef struct nmDhcpResults_t{
    nmLinkProperties_t *linkProperties;

    nmInetAddress_t serverAddress;

    /**
     * Vendor specific information (from RFC 2132).
     */
    char *vendorInfo;
    char *tftp;
    char *customOpt;
    char *opt43;
    int32_t leaseDuration;
    ulist_t *ntpsrv;
    char option100[NM_TM_OPTION_MAX_LEN];
    char option101[NM_TM_OPTION_MAX_LEN];
    char option120[NM_SIPSRV_OPTION_LEN_MAX];
    uint16_t option132;
}nmDhcpResults_t;

typedef struct nmDhcpV6Results_t{
    nmLinkProperties6_t *linkProperties6;

    nmInetAddress6_t serverAddress;

    /**
     * Vendor specific information (from RFC 2132).
     */
    char *vendorInfo;
    char *tftp;
    char *customOpt;
    int32_t leaseDuration;
    ulist_t *ntpsrv;
    char option100[NM_TM_OPTION_MAX_LEN];
    char option101[NM_TM_OPTION_MAX_LEN];
    char option120[NM_SIPSRV_OPTION_LEN_MAX];
    uint16_t option132;
}nmDhcpV6Results_t;


typedef struct nmPppoeResults_t{
    nmLinkProperties_t *linkProperties;
    //char *ifaceName;
    //nmInetAddress_t address;

}nmPppoeResults_t;

typedef struct pppoeConfig_t{
    char  *user;
    char  *passwd;
    char  *deviceName;
    char  *mode;
    char  *time;
}pppoeConfig_t;

typedef struct dhcpConfig_t{
    bool_t useDns;
    int32_t useOption132;
    int32_t useOption120;
    int32_t useOpt100And101;
    int32_t option;
    bool_t useNtp;
    bool_t useVendor;
    char *vendor;
}dhcpConfig_t;

#define DHCP_OPTION_43 43
#define DHCP_OPTION_66 66

typedef void(*networkUtilsDhcpRenewInformCb)(char *);
nmInetAddress_t *networkUtilsIntToInetAddress(int32_t hostAddress);

bool_t networkUtilsStopPppoe(char *interfaceName);
char *networkUtilsPppoeResult();
bool_t networkUtilsRunPppoe(char *interfaceName, nmPppoeResults_t *results, pppoeConfig_t *pppoeConfigInfo);
char *networkUtilsGetPppoeError();

bool_t networkUtilsStopDhcp(char *interfaceName);
bool_t networkUtilsStopDhcpV6(char *interfaceName);


/*阻塞执行*/
bool_t networkUtilsGetDhcpRenewResults(char *interfaceName, nmDhcpResults_t *dhcpResults, dhcpConfig_t *dhcpCfgInfo);
bool_t networkUtilsGetDhcpV6RenewResults(char *interfaceName, nmDhcpV6Results_t *dhcpResults, dhcpConfig_t *dhcpCfgInfo);
bool_t networkUtilsRunDhcp(char *interfaceName, nmDhcpResults_t *dhcpResults, 
    dhcpConfig_t *dhcpCfgInfo, networkUtilsDhcpRenewInformCb renewCb);
bool_t networkUtilsRunDhcpV6(char *interfaceName, nmDhcpV6Results_t *dhcpResults,
    dhcpConfig_t *dhcpCfgInfo, networkUtilsDhcpRenewInformCb renewCb);


char *networkUtilsGetDhcpError();
void networkUtilsMarkSocket(int32_t socket, int32_t mark);
status_t networkUtilsConfigureInterface(char *iface, char *ipAddr, 
    char *netmask, char *gateway);
status_t networkUtilsConfigureInterface6(char *iface, char *ipAddr,
    char *prefix, char *gateway);

char* networkUtilsGetipFromLogFile(char *ip);
status_t networkUtilsEnableTelnet(bool_t enabled, uint16_t port);

void networkUtilsRunIpConflictCheck(nmIpConflictInformCb informFunc);
void networkUtilsSetFdmpSlaveNet(unsigned long slaveIp, unsigned long mask, unsigned long gateWay, unsigned long dns);
void networkUtilsFdmpSetMasterIp(char *masterIp);

void networkUtilsArpCacheTimeSet(int32_t time);
void networkUtilsMtuValueSet(int32_t mtu);
void networkUtilsSetIpv6Disable(bool_t disable);
void networkUtilsRemoveDefaultRoute(const char *ifname);
void networkUtilsRemoveDefaultRoute6(const char *ifname);


#ifdef __cplusplus
}
#endif

#endif
