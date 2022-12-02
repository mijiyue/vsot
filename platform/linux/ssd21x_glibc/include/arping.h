#ifndef __ARPING_H__
#define __ARPING_H__

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 检查是否有ip冲突
 * @param iface 用来发送ARP REQUEST包的网络设备的名称
 * @param ipaddr 本机ip地址
 * @param conflictMacAddr 冲突ip的Mac地址
 * @param macAddrLen 冲突ip的Mac地址的长度
 * @return 1:冲突,0:不冲突
 */
int arping(char *iface, char *ipaddr, char *conflictMacAddr, int *macAddrLen);

#ifdef __cplusplus
}
#endif
#endif