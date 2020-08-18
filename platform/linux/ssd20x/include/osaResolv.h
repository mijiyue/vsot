#ifndef OSA_RESOLV_H
#define OSA_RESOLV_H

#include "coreBaseTypes.h"
#include "osaSocket.h"
#include "ulist.h"
#include <netdb.h> 

#ifdef __cplusplus
extern "C" {
#endif

struct hostent *resolv(char *name, uint16_t *port, int32_t portNumber);
uint32_t osaGetIpFromName(char *name);

typedef enum
{
    QUERY_ADDRESS = 0, 
    QUERY_SRV, 
    QUERY_NAPTR, 
}queryType_e;

typedef struct
{
    bool_t resIpv4;
    bool_t resIpv6;
    bool_t useAdditional;
    bool_t fullResolv;
}resHints_t;

typedef struct addrInfo
{
    int32_t ttl;
    sockIpAddr_t ipAddr;
    struct addrInfo *next;
}addrInfo_t;

typedef struct srvInfo
{
    int32_t ttl;
    int16_t priority;
    int16_t weight;
    int16_t port;
    char *target;
    addrInfo_t *targetAddrInfo;
    struct srvInfo *next;
}srvInfo_t;

typedef struct naptrInfo
{
    int32_t ttl;
    int16_t order;
    int16_t preference;
    char *flags;
    char *service;
    char *regex;
    char *replacement;
    union
    {
        srvInfo_t *srvInfo;
        addrInfo_t *addrInfo;
    }info;
    struct naptrInfo *next;
}naptrInfo_t;

typedef struct resolvInfo
{
    queryType_e type;
    union
    {
        addrInfo_t *addrInfo;
        srvInfo_t *srvInfo;
        naptrInfo_t *naptrInfo;
    }info;
}resolvInfo_t;

resolvInfo_t *osaResolvDomain(const char *domain, queryType_e type, resHints_t *hints);
void osaResolvInfoFree(resolvInfo_t *resolvInfo);

typedef enum
{
    SERV_NONE = 0, 
    SERV_SIP, 
}serviceName_e;

typedef struct
{
    int32_t ttl;
    uint16_t port;
    sockIpAddr_t ipAddr;
}hostInfo_t;

ulist_t *osaGetHostByName(const char *domain, queryType_e queryType, serviceName_e serviceName);
void osaFreeHostInfoList(ulist_t *hostInfoList);

#ifdef __cplusplus
}
#endif

#endif

