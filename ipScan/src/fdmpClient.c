#include "fdmpProtocol.h"
#include "coreBaseDefs.h"
#include "nmApi.h"
#include "configApi.h"
#include "nmApi.h"
#include "uMem.h"
#include "uString.h"
#include "logApi.h"

#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/time.h>
#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FDMP_MSG_LEN_MAX       2048
#define ETHERTYPE_FDMP	       0xF2F2

typedef struct  ether_header
{
    unsigned char   ether_dhost[6];
    unsigned char   ether_shost[6];
    unsigned short  ether_type;
} ETHER_PACKED;


STATIC char *fdmpClientLogName = "vsot.fdmpClient";

STATIC const unsigned char gTlvFdmpType = 0x7f;
STATIC int32_t gFdmpDeviceType = FDMP_HOST_MASTER;

STATIC int32_t fdmpMsgSend(int32_t fdmpFd, char *data, int32_t size)
{
    
    struct sockaddr_ll tSockAddr;
    uint8_t wanMacAddr[6];
    int32_t sendLen;

    nmGetMacAddress(wanMacAddr, NM_MAC_ADDR_HEX);
    memset(&tSockAddr, 0, sizeof(struct sockaddr_ll));
	tSockAddr.sll_family = AF_PACKET;
	tSockAddr.sll_ifindex = if_nametoindex(nmDevNicFullNameGet());
	memcpy(tSockAddr.sll_addr, wanMacAddr, 6);
	tSockAddr.sll_halen = htons(6);

	return sendto(fdmpFd, data, size, 0, (struct sockaddr *)&tSockAddr, sizeof(struct sockaddr_ll));
    #if 0
    return nmLldpUtilsPacketSend(data, size);
    #endif
}

STATIC int32_t addTlvToFrame(char *frame, int32_t type, int32_t len,char *value)
{
    uint16_t  typeAndLen;

    if(NULL == frame)
    {
        return 0;
    }

    typeAndLen= (type<<9) | len;

    typeAndLen = htons(typeAndLen);

    memcpy(frame, &typeAndLen, FDMP_TLV_HEADER_LEN);
    if (len)
    {
       memcpy(frame+FDMP_TLV_HEADER_LEN, value, len);
    }

    return (len+FDMP_TLV_HEADER_LEN);
}


/*将对应的version type len 和value添加到frame的buffer中，type和version各占一个字节，len占两个字节后跟value的数据内容*/
STATIC int32_t addFdmpDataToFrame(char *frame, int32_t fdmpVersion, int32_t type, int32_t len, char *value)
{
    uint32_t versionAndType;
    uint16_t sigLen;
    uint8_t device;

    if(NULL == frame)
    {
        return 0;
    }

    device = gFdmpDeviceType;

    /*version 1 个字节，type 是2个字节，device type 1个字节*/
    versionAndType = (fdmpVersion<<24) | (type << 8) | device;

    versionAndType = htonl(versionAndType);

    memcpy(frame, &versionAndType, 4);
    sigLen = len;
    sigLen = htons(sigLen);
    memcpy(frame+4, &sigLen, 2);

    if(len && (NULL != value))
    {
        memcpy(frame+FDMP_HEADER_LEN, value, len);
    }

    return (len+FDMP_HEADER_LEN);
}

STATIC int32_t  fdmpInviteAckEncodeFrame(char *buffer, ETHER_PACKED *rx_hdr)
{
    int32_t type;
    unsigned char wanMacAddr[6];
    char  tlvValue[100];
    char fdmpValue[100];
    int frame_offset = 0;
    int value_offset = 0;
    uint32_t Ip = 0;
    uint32_t netmask = 0;
    uint32_t gateway = 0;
    uint32_t dns = 0;
    char dnsStr[32];

    logDebug(fdmpClientLogName, "%s:encode invite ack packet", __func__);
    
    nmGetMacAddress(wanMacAddr, NM_MAC_ADDR_HEX);

    memcpy(buffer, rx_hdr->ether_shost, 6);
    frame_offset = 6;
    memcpy(buffer+frame_offset, wanMacAddr, 6);
    frame_offset += 6;
    memset(buffer+frame_offset, 0xf2, 6);
    frame_offset += 2;
    
    memset(tlvValue,0,100);
    memset(fdmpValue, 0, 100);
    
    fdmpValue[value_offset++] = gFdmpDeviceType;

    Ip = nmGetActiveIp(&netmask);
    gateway = nmGetCurrentDefaultGateway();
    nmGetGetPrimerDns(dnsStr, sizeof(dnsStr));
    if (strlen(dnsStr))
    {
        dns = inet_addr(dnsStr);
    }
    
    /*其它位暂设为0*/
    /*fdmpValue[1] reserved*/
    value_offset++;
    fdmpValue[value_offset++] = dsskeySoftDsskeyGetNums();
    memcpy(fdmpValue+value_offset, &Ip, 4);
    value_offset +=4;
    memcpy(fdmpValue+value_offset, &netmask, 4);
    value_offset +=4;
    memcpy(fdmpValue+value_offset, &gateway, 4);
    value_offset +=4;
    memcpy(fdmpValue+value_offset, &dns, 4);
    value_offset +=4;
    
    value_offset +=4; /*slave :master ip; master :none;*/

    value_offset+=sprintf(fdmpValue+value_offset, "%s ", propGetDeviceModel());
    value_offset+=sprintf(fdmpValue+value_offset, "%s", propGetSoftwareVersion());
    
    type = MSGSIG(FDMP_MSG_ACK,FDMP_SIG_DISCOVERY);

    value_offset = addFdmpDataToFrame(tlvValue, FDMP_PROTOCOL_VERSION, type, value_offset, fdmpValue);

    frame_offset += addTlvToFrame(buffer+frame_offset,gTlvFdmpType,value_offset,tlvValue);

    frame_offset += addTlvToFrame(buffer+frame_offset,LLDP_TLV_END,0,tlvValue);

    if (frame_offset<64)
    {
        frame_offset=64;
    }
    
    logDebug(fdmpClientLogName, "%s:encode invite ack packet %d ", __func__, frame_offset);
    return frame_offset;
}


STATIC status_t fdmpInviteAckTx(int32_t fdmpFd, ETHER_PACKED *rx_hdr)
{
    char buf[FDMP_MSG_LEN_MAX];
    int32_t len;

    len = fdmpInviteAckEncodeFrame(buf, rx_hdr);
    if (len > 0)
    {
        fdmpMsgSend(fdmpFd, buf, len);
    }
}

STATIC status_t  fdmpInviteDecodeFrame(int32_t fdmpFd, ETHER_PACKED *rx_hdr, char *data, int size)
{
    unsigned char wanMacAddr[6];
    struct in_addr tNetAddr = { 0 };
	uint32_t addr;
    char addrStr[20];
    int32_t offset = 0;
    int32_t isDhcp = 0;

    logDebug(fdmpClientLogName, "%s:decode invite packet", __func__);
    
    nmGetMacAddress(wanMacAddr, NM_MAC_ADDR_HEX);

	if(memcmp(rx_hdr->ether_dhost, wanMacAddr, 6))
	{
		logError(fdmpClientLogName, "%s mac not match, dst [%02x %02x %02x %02x %02x %02x], local [%02x %02x %02x %02x %02x %02x] \n", __func__,
			rx_hdr->ether_dhost[0], rx_hdr->ether_dhost[1],
			rx_hdr->ether_dhost[2], rx_hdr->ether_dhost[3], 
			rx_hdr->ether_dhost[4], rx_hdr->ether_dhost[5],
			wanMacAddr[0], wanMacAddr[1],
			wanMacAddr[2], wanMacAddr[3], 
			wanMacAddr[4], wanMacAddr[5]);
		return ERROR;		
	}

    /*source ip*/
    memcpy(&addr, data+offset, 4);
    offset += 4;
    tNetAddr.s_addr = addr;
    memset(addrStr, 0, sizeof(addrStr));
    sprintf(addrStr, "%s", inet_ntoa(tNetAddr));
    logInfo(fdmpClientLogName, "%s source ip %s\n", __func__, addrStr);

    /*ip*/
    memcpy(&addr, data+offset, 4);
    offset += 4;
    if (addr == 0)
    {
        isDhcp = 1;
        configItemValueSet(NET_MODULE_HEAD, "", NET_DHCP_ENABLED, "1");
    }
    else
    {
        tNetAddr.s_addr = addr;
        memset(addrStr, 0, sizeof(addrStr));
        sprintf(addrStr, "%s", inet_ntoa(tNetAddr));
        logInfo(fdmpClientLogName, "%s set ip %s\n", __func__, addrStr);
        configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_IP, addrStr);
        configItemValueSet(NET_MODULE_HEAD, "", NET_DHCP_ENABLED, "0");
        configItemValueSet(NET_MODULE_HEAD, "", NET_PPPOE_ENABLE, "0");
    }

    /*netmask*/
    memcpy(&addr, data+offset, 4);
    offset += 4;
    if (addr != 0)
    {
        tNetAddr.s_addr = addr;
        memset(addrStr, 0, sizeof(addrStr));
        sprintf(addrStr, "%s", inet_ntoa(tNetAddr));
        logInfo(fdmpClientLogName, "%s set netmask %s\n", __func__, addrStr);
        configItemValueSet(NET_MODULE_HEAD, "", NET_SUBNET_MASK, addrStr);
    }
    

    /*gateway*/
    memcpy(&addr, data+offset, 4);
    offset += 4;
    if (addr != 0)
    {
        tNetAddr.s_addr = addr;
        memset(addrStr, 0, sizeof(addrStr));
        sprintf(addrStr, "%s", inet_ntoa(tNetAddr));
        logInfo(fdmpClientLogName, "%s set gateway %s\n", __func__, addrStr);
        configItemValueSet(NET_MODULE_HEAD, "", NET_WAN_GATEWAY, addrStr);
    }

    /*dns*/
    memcpy(&addr, data+offset, 4);
    offset += 4;
    if (addr != 0)
    {
        tNetAddr.s_addr = addr;
        memset(addrStr, 0, sizeof(addrStr));
        sprintf(addrStr, "%s", inet_ntoa(tNetAddr));
        logInfo(fdmpClientLogName, "%s set dns %s\n", __func__, addrStr);
        configItemValueSet(NET_MODULE_HEAD, "", NET_PRIMARY_DNS, addrStr);
    }

    configApply();

    fdmpInviteAckTx(fdmpFd, rx_hdr);
    
    return OK;

}

STATIC int32_t fdmpDiscoveryAckEncodeFrame(char *buffer, ETHER_PACKED *rx_hdr)
{
    int32_t type;
    unsigned char wanMacAddr[6];
    char  tlvValue[100];
    char fdmpValue[100];
    int frame_offset = 0;
    int value_offset = 0;
    uint32_t Ip = 0;
    uint32_t netmask = 0;
    uint32_t gateway = 0;
    uint32_t dns = 0;
    char dnsStr[32];

    logDebug(fdmpClientLogName, "%s:encode discovery ack packet", __func__);
    
    nmGetMacAddress(wanMacAddr, NM_MAC_ADDR_HEX);

    memcpy(buffer, rx_hdr->ether_shost, 6);
    frame_offset = 6;
    memcpy(buffer+frame_offset, wanMacAddr, 6);
    frame_offset += 6;
    memset(buffer+frame_offset, 0xf2, 6);
    frame_offset += 2;
    
    memset(tlvValue,0,100);
    memset(fdmpValue, 0, 100);
    
    fdmpValue[value_offset++] = gFdmpDeviceType;

    Ip = nmGetActiveIp(&netmask);
    gateway = nmGetCurrentDefaultGateway();
    nmGetGetPrimerDns(dnsStr, sizeof(dnsStr));
    if (strlen(dnsStr))
    {
        dns = inet_addr(dnsStr);
    }
    
    /*其它位暂设为0*/
    /*fdmpValue[1] reserved*/
    value_offset++;
    fdmpValue[value_offset++] = dsskeySoftDsskeyGetNums();
    memcpy(fdmpValue+value_offset, &Ip, 4);
    value_offset +=4;
    memcpy(fdmpValue+value_offset, &netmask, 4);
    value_offset +=4;
    memcpy(fdmpValue+value_offset, &gateway, 4);
    value_offset +=4;
    memcpy(fdmpValue+value_offset, &dns, 4);
    value_offset +=4;
    
    value_offset +=4; /*slave :master ip; master :none;*/

    value_offset+=sprintf(fdmpValue+value_offset, "%s ", propGetDeviceModel());
    value_offset+=sprintf(fdmpValue+value_offset, "%s", propGetSoftwareVersion());
    
    type = MSGSIG(FDMP_MSG_ACK,FDMP_SIG_DISCOVERY);

    value_offset = addFdmpDataToFrame(tlvValue, FDMP_PROTOCOL_VERSION, type, value_offset, fdmpValue);

    frame_offset += addTlvToFrame(buffer+frame_offset,gTlvFdmpType,value_offset,tlvValue);

    frame_offset += addTlvToFrame(buffer+frame_offset,LLDP_TLV_END,0,tlvValue);

    if (frame_offset<64)
    {
        frame_offset=64;
    }
    
    logDebug(fdmpClientLogName, "%s:encode discovery ack packet %d ", __func__, frame_offset);
    return frame_offset;
}

STATIC status_t fdmpDiscoveryAckTx(int32_t fdmpFd, ETHER_PACKED *rx_hdr)
{
    char buf[FDMP_MSG_LEN_MAX];
    int32_t len;

    len = fdmpDiscoveryAckEncodeFrame(buf, rx_hdr);
    if (len > 0)
    {
        fdmpMsgSend(fdmpFd, buf, len);
    }
}

STATIC status_t  fdmpDiscoveryDecodeFrame(int32_t fdmpFd, ETHER_PACKED *rx_hdr, char *data, int size)
{
    uint8_t bcastMac[8] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};

    if (memcmp(rx_hdr->ether_dhost, bcastMac, 6))
    {
        logError(fdmpClientLogName, "%s mac not match, dst [%02x %02x %02x %02x %02x %02x] \n", __func__,
			rx_hdr->ether_dhost[0], rx_hdr->ether_dhost[1],
			rx_hdr->ether_dhost[2], rx_hdr->ether_dhost[3], 
			rx_hdr->ether_dhost[4], rx_hdr->ether_dhost[5]);
        return ERROR;
    }
    
    return fdmpDiscoveryAckTx(fdmpFd, rx_hdr);
}

STATIC status_t fdmpFrameRx(int32_t fdmpFd, char *buffer, int32_t len)
{
    ETHER_PACKED rx_hdr;
    int32_t  offset;
    uint8_t versionType;
    uint16_t msgSigType;
    uint8_t deviceType;
    uint16_t tlvTypeLength;
    int32_t version;
    int32_t type;
    int32_t length;
    char *value;

    memcpy(rx_hdr.ether_dhost, buffer, 6);
    memcpy(rx_hdr.ether_shost, buffer+6, 6);
    memcpy(&rx_hdr.ether_type, buffer+12, 2);
    if (rx_hdr.ether_type == htons(ETHERTYPE_FDMP))
    {
        offset = 14;
    }
    else
    {
        return ERROR;
    }
    memcpy(&tlvTypeLength, buffer+offset, 2);
    tlvTypeLength = ntohs(tlvTypeLength);
    type = tlvTypeLength >> 9;
    length = tlvTypeLength & 0x01ff;
    value = buffer+offset+2;
    if (len-16 < length)
    {
        logError(fdmpClientLogName, "%s: read len %d-16 < length %d \n", __FUNCTION__, len, length);
        return ERROR;
    }

    if (type == gTlvFdmpType)
    {
        memcpy(&versionType, value, 1);
        version = versionType;

        memcpy(&msgSigType, value+1, 2);
        msgSigType = ntohs(msgSigType);
        type = msgSigType;

        memcpy(&deviceType, value+3, 1);

        memcpy(&tlvTypeLength, value+4, 2);

        length = ntohs(tlvTypeLength);

        if(FDMP_PROTOCOL_VERSION == version)
        {
            /*type 高四位为msg的类型，低四位为fdmp 类型*/
            switch (type)
            {
                case MSGSIG(FDMP_MSG_REQUEST, FDMP_SIG_DISCOVERY):
                {
                    logInfo(fdmpClientLogName, "%s:recieved discovery packet", __func__);
                    if (ERROR == fdmpDiscoveryDecodeFrame(fdmpFd, &rx_hdr, value+FDMP_HEADER_LEN, length))
                    {
                        logError(fdmpClientLogName, "%s: discovery Frame failed", __func__);
                    }
                    break;
                }
                case MSGSIG(FDMP_MSG_REQUEST, FDMP_SIG_INVITE):
                {
                    logInfo(fdmpClientLogName, "%s:recieved invite packet", __func__);
                    if (ERROR == fdmpInviteDecodeFrame(fdmpFd, &rx_hdr, value+FDMP_HEADER_LEN, length))
                    {
                        logError(fdmpClientLogName, "%s: invite Frame failed", __func__);
                    }
                    break;
                }
                case MSGSIG(FDMP_MSG_REQUEST, FDMP_SIG_LOCATE):
                {
                    logInfo(fdmpClientLogName, "%s:recieved locate packet", __func__);
                    break;
                }
                default :
                {
                    logInfo(fdmpClientLogName, "%s: type:%x do nothing", __func__, type);
                    break;
                }
            }
        }
        else
        {
            logWarn(fdmpClientLogName, "%s: version %d failed \n", __FUNCTION__, version);
        }
    }
    else
    {
        logWarn(fdmpClientLogName, "%s: type %d failed \n", __FUNCTION__, type);
    }
    return OK;
}

STATIC int32_t fdmpSocketGet()
{
    int32_t pfSocket;

    pfSocket = socket(PF_PACKET, SOCK_RAW, htons(ETH_P_ALL));
    if (-1 == pfSocket)
    {
        logError(fdmpClientLogName, "%s create raw socket failed.\n", __func__);
        return -1;
    }
    
    logInfo(fdmpClientLogName, "create raw socket success.\n");
    return pfSocket;
}

STATIC void fdmpClientTaskCenter()
{
    uint8_t recvMsgBuf[FDMP_MSG_LEN_MAX];
    int fdmpFd = -1;
    int recvBytes;

    logInfo(fdmpClientLogName, "%s start!\n", __func__);
    fdmpFd = fdmpSocketGet();
    if (fdmpFd < 0)
    {
        logError(fdmpClientLogName, "%s sockFd get error!\n", __func__);
        return ;
    }
    
    while (1)
    {
        recvBytes = recvfrom(fdmpFd, recvMsgBuf, FDMP_MSG_LEN_MAX, 0, NULL, NULL);
        if(recvBytes > 16)
        {    
            fdmpFrameRx(fdmpFd, recvMsgBuf, recvBytes);    
        }
    }   
}

void fdmpClientStart()
{
    taskSpawn("tFdmpClient", 90, 0, 20*1024, (FUNCPTR)fdmpClientTaskCenter, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
}

