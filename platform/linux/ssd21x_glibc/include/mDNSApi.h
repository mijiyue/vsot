#ifndef __MDNS_API_H_
#define __MDNS_API_H_


#ifdef	__cplusplus
	extern "C" {
#endif
void mDnsClientStart();
void mDnsClientStop();
void mDnsApRequestCbRegister(FUNCPTR cb);
void mDnsActiveIpGetCbRegister(FUNCPTR cb);
#ifdef	__cplusplus
	}
#endif

#endif // __DNSCOMMON_H_

