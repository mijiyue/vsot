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
    QUERY_IP_A = 0, /* 只发起ipv4域名解析 */
    QUERY_IP_AAAA,  /* 只发起ipv6域名解析 */
    QUERY_IP_BOTH,  /* 会发起ipv4和ipv6域名解析，优先ipv4 */
}queryIPMode_e;

typedef enum
{
    QUERY_ADDRESS = 0,  /* 域名地址查询 */
    QUERY_SRV,          /* DNS SRV查询 */
    QUERY_NAPTR,        /* DNS NAPTR查询 */
    
    QUERY_TYPE_END,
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

/* SRV查询服务类型 */
/*typedef enum
{
    SERV_NONE = 0, 
    SERV_SIP, 
    SERV_LDAP,
}serviceName_e;*/

    
/* 域名解析结果 */
typedef struct
{
    int32_t ttl;
    uint16_t port;
    char service[16];      /* NAPTR answer service，用于标识域名的引用类型和传输协议，例如:SIP+D2T */
    sockIpAddr_t ipAddr;
}hostInfo_t;

resolvInfo_t *osaResolvDomain(const char *domain, queryType_e type, resHints_t *hints);
void osaResolvInfoFree(resolvInfo_t *resolvInfo);

ulist_t *hostInfoListGet(const char *domain, resolvInfo_t *resolvInfo);

/* 返回域名解析获得的所有ip信息，按优先级排序存储 */
ulist_t *osaGetHostByName(const char *domain, queryType_e queryType);
void osaFreeHostInfoList(ulist_t *hostInfoList);

#ifdef __cplusplus
}
#endif

#endif

