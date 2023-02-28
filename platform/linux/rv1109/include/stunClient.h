#ifndef stun_client_h
#define stun_client_h


#ifdef __cplusplus
extern "C"
{
#endif

#include "coreBaseTypes.h"


typedef enum
{
    STUN_DETECT_UNUSEABLE = 0,  /* 探测到不在nat下，或者在nat下但是不适用于stun机制 */
    STUN_DETECT_NAT,            /* 探测到nat，可以使用stun */
    STUN_DETECT_TIMEOUT,        /* 探测超时 */
}stunNatDetectResult_e;

stunNatDetectResult_e  stunClientNatDetect(unsigned int ip, unsigned short port ,int verbose);
status_t stunClientGetMapByPort(unsigned short internalPort, unsigned int ip, 
                                       unsigned short port, int *ipAddress, 
                                       unsigned short *externalPort, int waitMicroSeconds);
status_t stunClientGetMapByFd(int fd, unsigned int ip, 
                            unsigned short port, int *ipAddress,
                            unsigned short *externalPort);
void stunClientSendRequestByFd(int fd, unsigned int ip, unsigned short port);
status_t stunClientSendSpecialByFd(int fd, int ipAddress, unsigned short port, char *user, char *psw, char *url, int bindingChange);

int parseStunMessage(char *msg,int msgLen,int *ipAddress,unsigned short *port);

#ifdef __cplusplus
}
#endif
#endif

