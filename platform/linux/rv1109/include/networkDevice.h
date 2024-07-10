/**
 * @file nmApi.h
 *
 * @brief Network Manager(NM)?????????????
 *
 * @author Chrissie 2015-7-27
 */
#ifndef _NETWORK_DEVICE_H_
#define _NETWORK_DEVICE_H_

#include "nmApi.h"
#include "ulist.h"
#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct networkDeviceInfo_t
{   
    bool_t routerModeSupported;
    //bool_t staticSuppoted;
    //bool_t dhcpSuppoted;
    //bool_t pppoeSuppoted;
    
    bool_t l2tpSuppoted;
    bool_t pptpSuppoted;
    bool_t openVpnSuppoted;

    bool_t lldpSuppoted;
    bool_t vlanSuppoted;
    bool_t dot1xSuppoted;

    bool_t supportLanPort;  /* 是否支持lan口 */
}networkDeviceInfo_t;

typedef struct nmQosProfile_t{
    bool_t  vlanEnabled;        /* eanbled WAN port VLAN */
    int32_t vlanId;             /* vlan ID*/

    int32_t lanPortVlanType;       /*lan vlan policy*/
    int32_t lanPortVlanEnabled;    /* eanble LAN Port VLAN */
    int32_t lanPortVlanId;         /* LAN port vlan ID*/
    
    int32_t voice8021pValue;    /* voice priority (0 - 7)*/
    int32_t data8021pValue;     /* signalling priority */
    int32_t video8021pValue;    /* video priority */
    int32_t lan8021pValue;

    int32_t dscpEnabled;        /* enable dscp */
    int32_t voiceDscp;          /* voice dscp */
    int32_t dataDscp;           /* signalling dscp */
    int32_t videoDscp;          /* video dscp */

    //int32_t lldpTxEnabled;
    //int32_t lldpRxEnabled ;
    //int32_t lldpTimerDuration;

}nmQosProfile_t;

typedef struct nmDot1xProfile_t{
    nmDot1xMode_e dot1xMode;  /* 802.1x认证方式 */
    char *identity;           /* 802.1x认证用到的账号 */
    char *password;           /* 802.1x认证用到的密码 */
    nmNetType_e networkType;  /* 那种网络类型进行802.1x认证 */
    char *networkInterface;   /* 要进行认证的网口名 */ 
}nmDot1xProfile_t;

typedef struct nmVpnProfile_t{
    nmVpnType_e vpnType;
    nmOpenvpnType_e openvpnType;
    int32_t  enableNat;
    char *key;               //???
    char *name;
    char *server;
    char *username;
    char *password;
    ulist_t *dnsServers;   //char *dnsServers[];
    ulist_t *searchDomains;//char *searchDomains[];
    ulist_t *routes;       //char *routes[];
    bool_t mppe; //???  //默认为TRUE
    char *l2tpSecret;// = "";     // 9
    int32_t l2tpNegotiateDNS;
    char *ipsecIdentifier;// = "";// 10
    char *ipsecSecret;// = "";    // 11
    char *ipsecUserCert;// = "";  // 12
    char *ipsecCaCert;// = "";    // 13
    char *ipsecServerCert;// = "";// 14
    bool_t saveLogin;  //默认为FALSE
    bool_t enableUserAuth;  /* 是否使用用户名密码认证 */
}nmVpnProfile_t;

typedef struct nmVpnResults_t{
    nmLinkProperties_t *linkProperties;

    //nmInetAddress_t serverAddress;

    /**
     * Vendor specific information (from RFC 2132).
     */
    //char *vendorInfo;
    //char *tftp;
    //char *customOpt;
    //int32_t leaseDuration;
}nmVpnResults_t;

/*nmQosProfile_t *nmQosProfileMalloc();
void nmQosProfileFree(nmQosProfile_t *profile);
status_t nmQosCurrentProfileGet(nmQosProfile_t *profile);
nmDot1xProfile_t *nmDot1xProfileMalloc();
void nmDot1xProfileFree(nmDot1xProfile_t *profile);
status_t nmDot1xCurrentProfileGet(nmDot1xProfile_t *profile);*/


char *nmDevNicFullNameGet();
char *nmDevWifiNicFullNameGet();
char *nmDevMobileNicFullNameGet();
void nmDevLowLevelInit();
void nmDevMiddleLevelInit();

status_t nmDevVlanInit();
status_t nmDevVlanUninit();
status_t nmDevVlanStart(const nmQosProfile_t *profile);
int16_t nmDevVlanIdGet();
status_t nmDevVlanSop();

status_t nmDevLldpInit(char *ifaceName);
status_t nmDevLldpPacketSend(char *dataBuf, int32_t dataLen);
status_t nmDevLldpPacketRecvCbRegister(nmLldpRxCb cb);
void nmDevLldpPacketRecvTaskHandle();

status_t nmDevDot1xInit();
status_t nmDevDot1xUninit();
void nmDevDot1xStart(const nmDot1xProfile_t *profile);
void nmDevDot1xStop(const char *networkInterface);
status_t nmDevGetDot1xCertName(nmNetType_e netType, nmDot1xCertType_e type, bool_t oldFileSuffixComplete, char* caCert, int32_t size);

void nmDevHighLevelInit();
void nmDevRouterModeInit();
void nmDevBridgeInit();

status_t nmDevMacAddrGet(char *mac);
status_t nmDevMacGet(const char *ifaceName, char *buf, int32_t size);
status_t nmDevBTMacAddrGet(char *mac, int len, nmMacAddrFormat_e type);
status_t nmDevMacCheckCodeGet(char *buf);
status_t nmDevMacAddrObtain();
status_t nmDevMacAddrSave(char *macBuf);
status_t nmDevMacCheckCodeSave(char *buf);
status_t nmDevMacTimeInfoSave(char *time);

uint32_t nmDevProductIdGet();
uint32_t nmDevCapabilitiesGet(networkDeviceInfo_t *cap);

void nmDevVpnNatEnable(uint32_t ip, uint32_t mask, nmVpnProfile_t *profile);
void nmDevVpnNatDisable();
void nmDevVpnCmdsGet(ulist_t *cmd, nmVpnProfile_t *profile, nmLinkProperties_t *egress);
void nmDevVpnCmdsExecute(ulist_t *cmds, ulist_t *deamons);
void nmDevVpnClearState();
status_t nmDevVpnGetState();
status_t nmDevVpnParametersGet(nmVpnResults_t *result);

bool_t nmDevCdpInit(char *iface);
status_t nmDevCdpPackageSend(char *buffer, int32_t len);
int32_t nmDevCdpPackageRecv(char *buffer, int32_t len);


void nmDevMobileConnect();
void nmDevMobileDisconnect();

/**
 * @brief 获取设备当前是否具备wifi能力
 * @return TRUE/FALSE
 */
bool_t nmDevHasWifiCapability();
status_t nmDevVlanStop();
#if 0
void  pppoeConnect();
bool_t  pppoeSessionStatus();
void  pppoeDisConnect();
uint32_t gwGetActiveIp(uint32_t *netmask);
#endif

/**
* @brief 获取l2tp网络接口名字
* @param buf 存放名称的缓冲区，动态内存
* @return OK/ERROR
*/
status_t nmDevVpnGetL2tpIfaceName(char **buf);
void nmDevSetFdmpSlaveNet(unsigned long slaveIp, unsigned long mask, unsigned long gateWay, unsigned long dns);
void nmDevSetFdmpMasterIp(char *masterIp);
void nmDevClearFdmpMasterIp();
#ifdef __cplusplus
}
#endif

#endif
