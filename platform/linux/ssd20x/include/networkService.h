/**
 * @file networkService.h
 *
 * @brief 需要各个平台单独实现
 *
 * @author Chrissie 2015-7-27
 */
#ifndef _NETWORK_SERVICE_H_
#define _NETWORK_SERVICE_H_

#include "coreBaseTypes.h"
//#include <arpa/inet.h>
#include "nmApi.h"
//#include "ulist.h"
//#include "nmConnectivityManager.h"

#ifdef __cplusplus
extern "C" {
#endif

void networkServiceClearInterfaceAddresses(char *iface);
void networkServiceClearInterfaceIpv6Addresses(char *iface);

void netdAddRoute(char *iface, nmRouteInfo_t *route); 

void netdRemoveRoute(char *iface, nmRouteInfo_t *route); 

void netdAddSecondaryRoute(char *iface, nmRouteInfo_t *route);

void netdRemoveSecondaryRoute(char *iface, nmRouteInfo_t *route); 

void netdModifyRoute(char *iface, char *action, nmRouteInfo_t *route, char *type);


void netdSetHostExemption(nmLinkAddress_t *host); 

void netdClearHostExemption(nmLinkAddress_t *host); 


void netdFlushInterfaceDnsCache(char *iface);

void netdSetMarkedForwarding(char *iface); 

void netdClearMarkedForwarding(char *iface);

int netdGetMarkForProtect();

void netdSetMarkedForwardingRoute(char *iface, nmRouteInfo_t *route);

void netdClearMarkedForwardingRoute(char *iface, nmRouteInfo_t *route);
void netdSetDnsServersForInterface(char *iface, ulist_t *servers, ulist_t *domains);



void netdSetInterfaceUp();
void netdSetInterfaceDown();

void getInterfaceConfig();

bool_t netdGetInterfaceIsUp(char *iface);


#ifdef __cplusplus
}
#endif

#endif
