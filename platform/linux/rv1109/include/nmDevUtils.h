/**
 * @file nmDevUtils.h
 *
 * @brief Network Manager(NM)?????????????
 *
 * @author Chrissie 2015-7-27
 */
#ifndef _NM_DEV_UTILS_H_
#define _NM_DEV_UTILS_H_
#include "networkDevice.h"
#include "nmApi.h"
#include "ulist.h"
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define NM_DEV_EVENT_DHCP_RENEW "NM_DEV_EVENT_DHCP_RENEW"

#define NM_DEV_DOT1X_PEM_CA          "pem-DOT1X_CA-"
#define NM_DEV_DOT1X_PEM_CLIENT      "pem-DOT1X_CLIENT-"
#define NM_DEV_DOT1X_PEM             "pem"
#define NM_DEV_DOT1X_CRT             "crt"

typedef enum
{
    /*未启动DHCP，或者从DHCP切换到其它模式*/
    DHCP_STATUS_DISCONNECT,

    /* initial state: (re)start DHCP negotiation */
    DHCP_STATUS_CONNECTING,

    /* select/renew was sent, DHCPACK reply received */
    DHCP_STATUS_BOUND,

    /* release, possibly manually requested (SIGUSR2) */
    DHCP_STATUS_RELEASED,
}nmDevUtilsDhcpStatus_e;

typedef enum
{
    PPPOE_RESULT_NONE,
    PPPOE_RESULT_CONNECTED_OK,
    PPPOE_RESULT_ACCESS_DENIED,
    //PPPOE_RESULT_TIMEOUT,
    PPPOE_RESULT_AUTH_FAILED,
    PPPOE_RESULT_MODEM_HANGUP,
    //PPPOE_RESULT_AUTH_SUCCEEDED,
}nmDevUtilsPppoeResult_e;

typedef enum
{
    PPPOE_STATUS_DISCONNECT,
    PPPOE_STATUS_CONNECTING,
    PPPOE_STATUS_AUTH_SUCCEEDED,
    PPPOE_STATUS_CONNECTED,
    PPPOE_STATUS_TERMINATED,
}nmDevUtilsPppoeStatus_e;

typedef struct nmDevUtilDot1xInfo_t
{
    char *ctrlFileWithPath;
    char *configFileWithPath[NM_NET_TYPE_MAX];   /* 0-ethernet/1-wifi/2-mobile */
    bool_t eapMd5Supported;
    char *eapMd5ConfigFileWithPath;
    bool_t eapTlsSupported;
    char *eapTlsConfigFileWithPath;
    bool_t peapMschapv2Suppoted;
    char *peapMschapv2ConfigFileWithPath;
    char *eapTlsPemPath;
}nmDevUtilDot1xInfo_t;

typedef struct nmDevDhcpV6Result_t{
    char *iface;
    int32_t prefixLength;
    char *ipv6addr;
    ulist_t *dnsServer;
    char    *domain;
    ulist_t *ntpServer;
}nmDevDhcpV6Result_t;

int nmLinuxDevUtilsGetDefaultGateway(char *gatewayip, int32_t size, char *ifName);
int nmDevVpnGetInterfaceGateway(char *ifName, char *gatewayip, int32_t size);
int nmLinuxDevUtilsGetInterfaceGateway(char *ifName, char *gatewayip, int32_t size);
int nmLinuxDevUtilsGetDefaultIpv6Gateway(char *gatewayip, int32_t size, char *ifName);

status_t nmLinuxDevUtilsGetMacAddress(char *macStr);

status_t nmDevUtilsSetDnsServersForInterface(char *iface, ulist_t *servers, ulist_t *domains);

status_t nmDevUtilsStartIpConflictCheckTask(char *fifo, nmIpConflictInformCb cb);


void nmDevUtilsGetPppUsingInterface(const char *ifName, char *buf, int32_t size);
nmDevUtilsPppoeStatus_e nmDevUtilsGetPppStatus(const char *ifaceName);
nmDevUtilsPppoeResult_e nmDevUtilsGetPppResult(const char *ifaceName);
void nmDevUtilsSetPppResult(const char *ifaceName, nmDevUtilsPppoeResult_e result);
status_t nmDevUtilsStartPppCheckTask(const char *ifaceName, char *fifo);

/* 以下接口返回动态分配空间，如果不为NULL，需要调用者释放 */
char *nmDevUtilsGetPrimerDns(char *ifaceName);
char *nmDevUtilsGetSecondaryDns(char *ifaceName);
char * nmDevUtilsGetDomains(char *ifaceName);
void nmDevUtilsPppGetPrimaryDns(const char *ifaceName, char *buf, int32_t size);
void nmDevUtilsPppGetSecondaryDns(const char *ifaceName, char *buf, int32_t size);


status_t nmDevUtilsGetDhcpRouter(char *ifaceName, char *buf, int32_t size);


void nmDevUtilsDhcpVlanOptSet(uint16_t opt);
const char *nmDevUtilsGetDhcpCustomOpt(char *ifaceName, char *opt);
const char *nmDevUtilsGetDhcpAcsOpt(const char *ifaceName, char *buf, size_t size);
const char *nmDevUtilsGetDhcpOpt43(char *ifaceName, char *opt, int32_t len);
const char *nmDevUtilsGetDhcp100Option(char *ifaceName, char *opt, int32_t len);
const char *nmDevUtilsGetDhcp101Option(char *ifaceName, char *opt, int32_t len);
const char *nmDevUtilsGetDhcp120Option(char *ifaceName, char *opt, int32_t len);
const uint16_t nmDevUtilsGetDhcp132Option(char *ifaceName, uint16_t *opt);
const char *nmDevUtilsGetDhcpNtpSrv(char *ifaceName, char *ntpSrv);
const char *nmDevUtilsGetDhcpNtpSrvSecond(char *ifaceName, char *ntpSrv);
const char *nmDevUtilsGetDhcpTftp(char *ifaceName, char *tftp);
void nmDevDeclareDhcpv6WorkDir(const char *ifaceName, char *path);
nmDevDhcpV6Result_t * nmDevDhcpV6ResultGet(char *iface);
void nmDevUtilsSetDhcpv6Status(const char *ifaceName, nmDevUtilsDhcpStatus_e status);

void nmDevUtilsGetDhcpUsingInterface(char *ifName);
nmDevUtilsDhcpStatus_e nmDevUtilsGetDhcpStatus(char *ifaceName);
status_t nmDevUtilsStartDhcpCheckTask(char *ifaceName, char *fifo);
status_t nmDevUtilsStartWifiDhcpCheckTask(char *ifaceName, char *fifo);

void nmDevVpnUtilsCmdsGet();


void nmDevVpnUtilsCmdsExecute(ulist_t *cmds, ulist_t *deamons);


void nmDevVpnUtilsClearState();

status_t nmDevVpnUtilsGetState();


status_t nmDevVpnUtilsParametersGet(nmVpnResults_t *result);


#define XSUP_MAX_USERNAME_LENGTH 256
#define XSUP_MAX_PASSWORD_LENGTH 256


#define DEFAULT_USERNAME "admin"
#define DEFAULT_PASSWORD "admin"



status_t nmDevUtilsDot1xInit(const nmDevUtilDot1xInfo_t *info);
status_t nmDevUtilsDot1xUnInit();

/**
 * @brief 开始进行802.1x认证
 * @param profile 相关认证信息
 * @return void
 */
void nmDevUtilsDot1xStart(const nmDot1xProfile_t *profile);

/**
 * @brief 结束指定网口的802.1x认证
 * @param networkInterFace 要结束认证的网口名
 * @return void
 */
void nmDevUtilsDot1xStop(const char *networkInterface);

status_t nmDevLldpUtilsInit(char *ifaceName);
status_t nmDevLldpUtilsPacketSend(char *dataBuf, int32_t dataLen);
status_t nmDevLldpUtilsPacketRecvCbRegister(nmLldpRxCb cb);
void nmDevLldpUtilsPacketRecvTaskHandle();

/**
 * @brief 获取指定网络类型、文件类型的认证文件
 * @param netType 获取那种网络类型的证书
 * @param type 获取证书类型
 * @param oldFileSuffixComplete 获取到的旧文件名是否裁剪(TRUE:不做裁剪|FALSE:裁剪.pem-DOT1X_CA-=>.pem)
 * @param caCert 存放获取到的认证文件名
 * @param size caCert的大小
 * @return 获取成功返回Ok,失败返回ERROR
 */
status_t nmDevUtilsGetDot1xCertName(nmNetType_e netType, nmDot1xCertType_e type, bool_t oldFileSuffixComplete, char* caCert, int32_t size);

bool_t nmDevCdpUtilsInit(char *iface);
status_t nmDevCdpUtilsPackageSend(char *buffer, int32_t len);
int32_t nmDevCdpUtilsPackageRecv(char *buffer, int32_t len);

status_t nmDevIpConflictMonitorStart(char *device, char *ipAddr);
status_t nmDevIpConflictMonitorStop(char *device);

typedef struct
{
    char *server;
    char *username;
    char *password;
}nmDevUtilsL2tpArg_t;

typedef status_t (*pNmDevUtilsGetL2tpCmd_f)(nmDevUtilsL2tpArg_t *l2tpArg, ulist_t *cmdList);
typedef status_t (*pNmDevUtilsGetL2tpIfaceName_f)(char **buf);
typedef status_t (*pNmDevUtilsGetL2tpProcessName_f)(ulist_t *processNameList);

typedef struct
{
    pNmDevUtilsGetL2tpCmd_f pGetL2tpCmdFunc; /**<获取l2tp执行命令*/
    pNmDevUtilsGetL2tpIfaceName_f pGetL2tpIfaceNameFunc; /**<获取l2tp网络接口名字*/
    pNmDevUtilsGetL2tpProcessName_f pGetL2tpProcessNameFunc; /**<获取l2tp进程名字*/
}nmDevUtilsGetL2tpInfoFunc_t;

/**
* @brief 获取l2tp信息函数注册
* @param func 回调函数集合
* @return OK/ERROR
*/
status_t nmDevVpnUtilsGetL2tpInfoFuncRegister(nmDevUtilsGetL2tpInfoFunc_t *func);

/**
* @brief 获取l2tp网络接口名字
* @param buf 存放名称的缓冲区，动态内存
* @return OK/ERROR
*/
status_t nmDevVpnUtilsGetL2tpIfaceName(char **buf);

#ifdef __cplusplus
}
#endif

#endif
