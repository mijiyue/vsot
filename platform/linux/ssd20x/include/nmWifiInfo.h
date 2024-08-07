#ifndef _NM_WIFI_INFO_H_
#define _NM_WIFI_INFO_H_

#include "nmApi.h"
#include "coreBaseTypes.h"
#include "ulist.h"
#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int cell;
    char mac[18];
    char ip[20];
    char signal[10];
    char noise[10];
    int inactive;
    char rxRate[14];
    char txRate[14];
}nmWifiAssociateInfo_t;

typedef struct {
    int cell;
    char mac[18];
    char mode[8];
    char channel[8];
    char signal[10];
    char quality[8];
    char qualityMax[8];
	char *ssid;
    char *encryption;
}nmWifiScanInfo_t;

ulist_t *nmWifiScanInfoGet();
ulist_t *nmWifiAssociateInfoGet();
void nmWifiModuleInit();

#ifdef __cplusplus
}
#endif

#endif
