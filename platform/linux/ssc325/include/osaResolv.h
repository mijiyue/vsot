#ifndef OSA_RESOLV_H
#define OSA_RESOLV_H

#include "coreBaseTypes.h"
#include "ulist.h"
#include "osaSocket.h"

#include <netdb.h> 

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    QUERY_ADDRESS = 0, 
    QUERY_SRV, 
    QUERY_NAPTR, 
}queryType_e;

typedef enum
{
    SERV_NONE = 0, 
    SERV_SIP, 
}serviceName_e;

typedef enum
{
    PROTO_UNSPEC = 0, 
    PROTO_TCP, 
    PROTO_UDP,
}protoType_e;

typedef struct
{
    int32_t ttl;
    protoType_e type;
    uint16_t port;
    sockIpAddr_t ipAddr;
}hostInfo_t;

struct hostent *resolv(char *name, uint16_t *port, int32_t portNumber);
uint32_t osaGetIpFromName(char *name);

ulist_t *osaGetHostByName(const char *domainName, queryType_e queryType, serviceName_e serviceName);
void osaFreeHostInfoList(ulist_t *hostInfoList);

#ifdef __cplusplus
}
#endif

#endif

