/**
 * @file nmApi.h
 *
 * @brief Network Manager(NM)模块提供给外界的接口
 *
 * @author Chrissie 2015-7-27
 */
#ifndef _NM_API_H_
#define _NM_API_H_

#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "osaSocket.h"
#include "configApi.h"
#include <netinet/in.h>
#include <arpa/inet.h>
#include <ulist.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NM_EVENT_SIGNAL_DSCP_CHANGED  "NM_EVENT_SIGNAL_DSCP_CHANGED"
#define NM_EVENT_IS_NET_AVAILABLE     "NM_EVENT_IS_NET_AVAILABLE"
#define NM_EVENT_NET_CONNECTED        "NM_EVENT_NET_CONNECTED"
#define NM_EVENT_NET_DISCONNECTED     "NM_EVENT_NET_DISCONNECTED"
#define NM_EVENT_SERVER_CFG_FAILED    "NM_EVENT_SERVER_CFG_FAILED"
#define NM_EVENT_NET_IPV6_CONNECTED   "NM_EVENT_NET_IPV6_CONNECTED"
#define NM_EVENT_NET_IPV6_DISCONNECTED "NM_EVENT_NET_IPV6_DISCONNECTED"
#define NM_EVENT_PPPOE_CONNECTED      "NM_EVENT_PPPOE_CONNECTED"
#define NM_EVENT_PPPOE_DISCONNECTED   "NM_EVENT_PPPOE_DISCONNECTED"
#define NM_EVENT_VPN_CONNECTED        "NM_EVENT_VPN_CONNECTED"
#define NM_EVENT_VPN_DISCONNECTED     "NM_EVENT_VPN_DISCONNECTED"
#define NM_EVENT_DHCP_AUTOPROVISION   "NM_EVENT_DHCP_AUTOPROVISION"
#define NM_EVENT_DHCP_NTP_SERVER      "NM_EVENT_DHCP_NTP_SERVER"
#define NM_EVENT_DHCP_OPTION_100      "NM_EVENT_DHCP_OPTION_100"
#define NM_EVENT_DHCP_OPTION_101      "NM_EVENT_DHCP_OPTION_101"
#define NM_EVENT_DHCP_OPTION_120      "NM_EVENT_DHCP_OPTION_120"
#define NM_EVENT_IP_CONFLICT          "NM_EVENT_IP_CONFLICT"
#define NM_EVENT_MAC_CHECK_RESULT     "NM_EVENT_MAC_CHECK_RESULT"
#define NM_EVENT_DHCP_OPTION          "NM_EVENT_DHCP_OPTION"
#define NM_EVENT_VLAN_ID              "NM_EVENT_VLAN_ID"
#define NM_EVENT_NET_STORM_LEVEL      "NM_EVENT_NET_STORM_LEVEL"
#define NM_EVENT_NET_DETAIL           "NM_EVENT_NET_DETAIL"
#define NM_EVENT_DHCP_OPTION_ACS      "NM_EVENT_DHCP_OPTION_ACS"


#define NM_NET_INTERFACE_LEN 32       /* 网口名长度 */
#define NETWORK_TYPE_NAME_LEN_MAX 32
#define NM_IPV6_ADDR_LEN_MAX IP_ADDRESS_LEN_MAX
#define NM_TM_OPTION_MAX_LEN   64
#define NM_SIPSRV_OPTION_LEN_MAX 64
#define NM_VLAN_ID_MAX 4095

//#define NM_IFACE_NAME_LEN_MAX 32
//#define NM_DOMAINS_LEN_MAX 40

typedef enum nmMacCheckResult_e{
    MAC_CHECK_RESULT_INVALID = -1,
    MAC_CHECK_RESULT_OK = 0,
    MAC_CHECK_RESULT_DEFAULT = 1,
    MAC_CHECK_RESULT_GOT_FROM_SERVER = 2,
}nmMacCheckResult_e;

typedef enum nmMacAddrFormat_e{
    NM_MAC_ADDR_CHAR_WITH_COLON,      //XX:XX:XX:XX:XX:XX
    NM_MAC_ADDR_CHAR_WITHOUT_COLON,   //XXXXXXXXXXXX
    NM_MAC_ADDR_HEX,                  //XXXXXX
    NM_MAC_ADDR_CHAR_WITH_HYTHON,     //XX-XX-XX-XX-XX-XX
}nmMacAddrFormat_e;

typedef enum nmBasicAccessMode_e{
    NM_BASIC_ACCESS_MODE_NONE = -1,
    NM_BASIC_ACCESS_MODE_STATIC,
    NM_BASIC_ACCESS_MODE_DHCP,
    NM_BASIC_ACCESS_MODE_PPPOE,
    NM_BASIC_ACCESS_MODE_MAX = NM_BASIC_ACCESS_MODE_PPPOE,
} nmBasicAccessMode_e;

typedef enum nmNetType_e{
    NM_NET_TYPE_NONE = -1,
    NM_NET_TYPE_ETHERNET,
    NM_NET_TYPE_WIFI,
    NM_NET_TYPE_MOBILE,
    NM_NET_TYPE_MAX,    // = NM_NET_TYPE_MOBILE,
}nmNetType_e;

typedef  enum nmNetworkState_e{
    NM_STATE_CONNECTING,
    NM_STATE_CONNECTED,
    NM_STATE_SUSPENDED,
    NM_STATE_DISCONNECTING,
    NM_STATE_DISCONNECTED,
    NM_STATE_UNKNOWN,
} nmNetworkState_e;

typedef enum nmNetworkDetailedState_e{
    NM_DETAILED_STATE_IDLE,
    NM_DETAILED_STATE_SCANNING,
    NM_DETAILED_STATE_CONNECTING,
    NM_DETAILED_STATE_AUTHENTICATING,
    NM_DETAILED_STATE_OBTAINING_IPADDR,
    NM_DETAILED_STATE_VERIFYING_POOR_LINK,
    NM_DETAILED_STATE_CAPTIVE_PORTAL_CHECK,
    NM_DETAILED_STATE_CONNECTED,
    NM_DETAILED_STATE_SUSPENDED,
    NM_DETAILED_STATE_DISCONNECTING,
    NM_DETAILED_STATE_DISCONNECTED,
    NM_DETAILED_STATE_FAILED,
    NM_DETAILED_STATE_BLOCKED,
} nmNetworkDetailedState_e;

typedef enum nmOpenvpnType_e{
    NM_OPENVPN_TYPE_TUN = 0,
    NM_OPENVPN_TYPE_TAP,
}nmOpenvpnType_e;

typedef enum nmVpnType_e{
    NM_VPN_TYPE_NONE = -1,
    NM_VPN_TYPE_PPTP,
    NM_VPN_TYPE_L2TP,
    NM_VPN_TYPE_OPENVPN,
    NM_VPN_TYPE_SSTP,
    NM_VPN_TYPE_MAX = NM_VPN_TYPE_SSTP,
} nmVpnType_e;


typedef enum nmDot1xMode_e{
    NM_DOT1X_DISABLED,
    NM_DOT1X_EAP_MD5,
    NM_DOT1X_EAP_TLS,
    NM_DOT1X_PEAP_MSCHAPV2,
}nmDot1xMode_e;

typedef enum nmDot1xCertType_e{
    NM_DOT1X_CERT_CA = 0,
    NM_DOT1X_CERT_CLIENT,
}nmDot1xCertType_e;

typedef enum nmIpConnectType_e{
    NM_IPV4_ONLY = 0,
    NM_IPV6_ONLY,
    NM_IPV4_AND_IPV6,
    NM_IP_TYPE_NONE,
}nmIpConnectType_e;


typedef enum nmNetMode_e{
    NM_NET_MODE_IPV4 = 0,
    NM_NET_MODE_IPV6,
}nmNetMode_e;


typedef struct nmInetAddress_t{
    struct in_addr addr;    //就是存放IP地址，到底用什么形式的，还要再考虑
}nmInetAddress_t;

typedef struct nmInetAddress6_t{
    sockInAddr_t addr;    //就是存放IP地址，到底用什么形式的，还要再考虑
}nmInetAddress6_t;

//#define nmInetAddress_t struct in_addr

typedef struct nmLinkAddress_t{
    nmInetAddress_t address;
    nmInetAddress_t mask;
    int32_t prefixLength; //类似子网掩码
}nmLinkAddress_t;

typedef struct nmLinkAddress6_t{
    nmInetAddress6_t address;
    int32_t prefixLength; //ipv6前缀
}nmLinkAddress6_t;


typedef struct nmRouteInfo_t{
    /**
     * The IP destination address for this route.
     */
    nmLinkAddress_t *mDestination;

    /**
     * The gateway address for this route.
     */
    nmInetAddress_t *mGateway;

    /**
     * The interface for this route.
     */
    char *mInterface;

    bool_t mIsDefault;
    bool_t mIsHost;
    bool_t mHasGateway;
}nmRouteInfo_t;

/*typedef struct nmRouteInfo_t{
    nmLinkAddress_t destination;
    nmInetAddress_t gateway;
    char interface[NM_IFACE_NAME_LEN_MAX];
    bool_t isDefault;
    bool_t isHost;
    bool_t hasGateway;
}nmRouteInfo_t;*/

typedef struct nmLinkProperties_t{
    char *mIfaceName;//char ifaceName[NM_IFACE_NAME_LEN_MAX];
    nmLinkAddress_t mLinkAddress;//ulist_t *mLinkAddresses;//nmLinkAddress_t linkAddresses;//list,数组？多个
    //nmInetAddress_t dns1;
    //nmInetAddress_t dns2;
    nmInetAddress_t gateway;
    ulist_t *mDnses; //nmInetAddress_t dnses; //list,数组？多个
    char *mDomains; //char domains[NM_DOMAINS_LEN_MAX];
    ulist_t *mRoutes;//nmRouteInfo_t routes;
    //nmProxyProperties_t httpProxy;  //不清楚是否需要用到
    int32_t mMtu;
    //bool_t mIsAvailable;
    //nmNetworkDetailedState_e mDetailedState;
}nmLinkProperties_t;

typedef struct nmLinkProperties6_t{
    char *mIfaceName;//char ifaceName[NM_IFACE_NAME_LEN_MAX];
    nmLinkAddress6_t mLinkAddress6;//ulist_t *mLinkAddresses;//nmLinkAddress_t linkAddresses;//list,数组？多个
    //nmInetAddress_t dns1;
    //nmInetAddress_t dns2;
    nmLinkAddress6_t gateway;
    ulist_t *mDnses; //nmInetAddress_t dnses; //list,数组？多个
    char *mDomains; //char domains[NM_DOMAINS_LEN_MAX];
    ulist_t *mRoutes;//nmRouteInfo_t routes;
    //nmProxyProperties_t httpProxy;  //不清楚是否需要用到
    int32_t mMtu;
    //bool_t mIsAvailable;
    //nmNetworkDetailedState_e mDetailedState;
}nmLinkProperties6_t;



typedef struct nmNetworkInfo_t{
    nmNetType_e networkType;
    //nmNetType_e networkSubType; /*对于mobile网络，需要再细分具体类型*/
    char typeName[NETWORK_TYPE_NAME_LEN_MAX];
    //bool_t (*isConnected)();
    //char subTypeName[NETWORK_TYPE_NAME_LEN_MAX];
    nmNetworkState_e mState;
    nmNetworkDetailedState_e mDetailedState;
    //char extraInfo[];
    bool_t mIsAvailable;
}nmNetworkInfo_t;


typedef struct nmNetworkEventInfo_t{
    nmNetType_e networkType;
    nmNetMode_e networkMode;
    nmNetworkDetailedState_e mState;
    bool_t isNetAvailable;
}nmNetworkEventInfo_t;

typedef struct nmOptionApInfo_t
{
    bool_t upgradeNow;
    char *url;
}nmOptionApInfo_t;

typedef void (*nmIpConflictInformCb)(const char *conflictIp);
typedef void (*nmWifiStartConnectCb)();
typedef void (*nmWifiStopConnectCb)();
typedef status_t (*nmWifiStatusGetCb)();
typedef char * (*nmWifiSsidGetCb)();
typedef char * (*nmWifiPasswordGetCb)();

typedef struct {
    nmWifiStartConnectCb startCb;
    nmWifiStopConnectCb  stopCb;
    nmWifiStatusGetCb    statusGetCb;
    nmWifiSsidGetCb      ssidGetCb;
    nmWifiPasswordGetCb  passwordGetCb;
}nmWifiConnectCbParam_t;

status_t nmWifiConnectCbParamRegister(nmWifiConnectCbParam_t *param);

status_t nmModuleInit();
status_t nmModuleUnInit();

nmNetworkInfo_t *nmGetActiveNetworkInfo();
nmNetworkInfo_t *nmGetNetworkInfo(nmNetType_e type);
nmLinkProperties_t *nmGetActiveLinkProperties();
nmLinkProperties_t *nmGetLinkProperties(nmNetType_e type);
nmLinkProperties6_t *nmGetActiveLinkProperties6();
nmLinkProperties6_t *nmGetLinkProperties6(nmNetType_e type);
void nmGetGetPrimerDns(nmNetType_e netType, char * dnsStr, int len);
void nmGetSecondaryDns(nmNetType_e netType, char * dnsStr, int len);
bool_t nmRequestRouteToHost(nmNetType_e type, int32_t hostAddress);
bool_t nmIsNetworkAvailable();

void nmGetGetPrimerIpv6Dns(char * dnsStr, int len);
void nmGetSecondaryIpv6Dns(char * dnsStr, int len);
void nmGetIpv6Domain(char * domain, int len);
sockInAddr_t * nmGetActiveNonVirtualIpv6(int32_t *prefixLen);
nmNetworkState_e nmGetActiveIpv6NetworkState();
sockInAddr_t * nmGetCurrentDefaultIpv6Gateway();

/*如果是PPPOE，返回PPPOE的IP和name*/
nmNetType_e nmGetActiveNetworkType();

/**
 * @brief 获取当前使用的ipv6网络类型
 * @param void
 * @return ipv6网络类型
 */
nmNetType_e nmGetActiveV6NetworkType();
uint32_t nmGetActiveIp(uint32_t *mask);
const char *nmGetActiveInterfaceName();
uint32_t nmGetCurrentDefaultGateway();
sockInAddr_t * nmGetCurrentDefaultIpv6Gateway();
uint32_t nmGetActiveVpnIp(uint32_t *mask);
uint32_t nmGetActiveNonVirtualIp(uint32_t *mask);
sockInAddr_t * nmGetActiveNonVirtualIpv6(int32_t *prefixLen);
uint32_t nmGetActiveNonVirtualGateway();
nmNetworkState_e nmGetActiveNetworkState();

status_t nmGetMacAddress(char *macStr, nmMacAddrFormat_e type);

/**
 * @brief 检查是否是默认mac
 * @param void
 * @return 如果是默认mac返回TRUE, 否则返回FALSE
 */
bool_t nmDefaultMacCheck();
status_t nmGetNetMacAddress(nmNetType_e netType, char *macStr, nmMacAddrFormat_e type);
bool_t nmGetDscpIsEnabled();
int32_t nmGetSignalDscpValue();
int32_t nmGetVoiceDscpValue();
int32_t nmGetVideoDscpValue();
status_t nmEnableTelnet(bool_t enabled, uint16_t port);

/**
 * @brief 获取指定网络类型的指定证书名
 * @param netType 获取那种网略类型的证书
 * @param type 获取证书类型
 * @param oldFileSuffixComplete 获取到的旧文件名是否裁剪(TRUE:不做裁剪|FALSE:裁剪.pem-DOT1X_CA-=>.pem)
 * @param caCert 获取到的证书名
 * @param size 证书名大小
 * @return OK/ERROR
 */
status_t nmGetDot1xCertName(nmNetType_e netType, nmDot1xCertType_e type, bool_t oldFileSuffixComplete, char* caCert, int32_t size);

int16_t nmActiveVlanIdGet();

status_t nmLldpInit();
status_t nmLldpRxStart();
typedef void (*nmLldpRxCb)(char *buffer, int32_t len);
status_t nmLldpUtilsPacketRecvCbRegister(nmLldpRxCb cb);
status_t nmLldpUtilsPacketSend(char *dataBuf, int32_t dataLen);

void nmFdmpSetSlaveNet(unsigned long slaveIp, unsigned long mask, unsigned long gateWay, unsigned long dns);
void nmFdmpSetMasterIp(char *masterIp);
void nmFdmpClearMasterIp();
status_t nmWifiConnectStatus();

configErrNo_e subnetMaskErrorCheckCB(const char * subnetmask);
configErrNo_e ipv6PrefixErrorCheckCB(const char * subnetmask);
bool_t gatewayErrorCheckCB(uint32_t ip, uint32_t mask, uint32_t gateway);//传入的参数皆为网络字节序

/**
 * @brief 网络风暴的上报接口
 * @param netStormLv 网络风暴级别
 */
void nmEthernetStormLevelReport(int32_t netStormLv);

/**
 * @brief 根据网络类型，获取配置项的值
 * @param itemName 配置项名字
 * @return 配置项的值
 */
int32_t nmConfigGetInteger(nmNetType_e netType, const char *itemName);

/**
 * @brief 获取实质的网络连接信息
 * @networkType 网络类型
 * @return 获取到的连接信息
 */
nmLinkProperties_t *nmGetNonVirtualLinkProperties(nmNetType_e networkType);

/**
 * @brief 获取网络连接信息
 * @networkType 网络类型
 * @linkProperties 值结果参数，获取到的信息
 * @return OK/ERROR
 */
nmLinkProperties_t *nmLinkPropertiesGet(nmNetType_e networkType);

/**
 * @brief 获取ipv4网络连接状态
 * @networkType 网络类型
 * @return 网络连接状态
 */
nmNetworkState_e nmGetNetworkState(nmNetType_e networkType);

/**
 * @brief 获取ipv6网络连接状态
 * @networkType 网络类型
 * @return 网络连接状态
 */
nmNetworkState_e nmGetNetworkState6(nmNetType_e networkType);

/**
 * @brief 停止网络服务
 * @networkType 网络类型
 * @return OK/ERROR
 */
status_t nmStopNetworkService(nmNetType_e networkType);

/**
 * @brief 获取指定网络类型的控制接口名字
 * @param netType 获取接口名的网络类型
 * @param nameBuf 存放获取到的控制接口名
 * @param nameBufSize nameBuf的大小
 * @return void
 */
void nmNicFullNameGet(nmNetType_e netType, char *nameBuf, int32_t nameBufSizes);


/**
 * @brief 获取系统网络是否支持lan口
 * @return TRUE/FALSE
 */
bool_t nmGetLanPortSupported();

#ifdef __cplusplus
}
#endif

#endif
