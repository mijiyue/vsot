#ifndef _SOCKLIB_H_
#define _SOCKLIB_H_

#include "netinet/in.h"


#ifdef __cplusplus
extern "C" {
#endif

extern void inet_ntoa_b(struct in_addr inetAddress, char *pString);

#ifdef __cplusplus
}
#endif

#endif
