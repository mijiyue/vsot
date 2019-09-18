#ifndef _MDNS_MANAGER_H_
#define _MDNS_MANAGER_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct mDnsConfig_t
{
    bool_t  mDNSEnable;
}mDnsConfig_t;
 
void mDnsManagerInit();

#ifdef __cplusplus
}
#endif

#endif

