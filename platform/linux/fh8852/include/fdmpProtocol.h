#ifndef _INCLUDE_FDMP_PROTOCOL_H_
#define _INCLUDE_FDMP_PROTOCOL_H_

/*
* @file fdmpProtocol.h
* @brief fdmp协议字段定义头文件
*
* @author Tony 创建于2016年10月13日
*/

/*
* fdmp协议报文格式定义
*
*	协议版本(1)  消息类型(1)  信令类型(1)  设备类型(1)报文长度(2)  报文(xx)
*
*/

#include "ulist.h"

#define FDMP_PROTOCOL_VERSION 0x01

typedef enum
{
	FDMP_MSG_NONE = 0x00,
	FDMP_MSG_REQUEST = 0x01,
	FDMP_MSG_ACK = 0x02,
	FDMP_MSG_DENY = 0x03,
}fdmpMsgType_e;

typedef enum
{
	FDMD_SIG_NONE = 0x00,
	FDMP_SIG_DISCOVERY = 0x01,
	FDMP_SIG_INVITE = 0x02,
	FDMP_SIG_CLOSE = 0x03,
	FDMP_SIG_LOCATE = 0x04,
}fdmpSigType_e;

typedef enum
{
	FDMP_HOST_MASTER = 0x01,
	FDMP_HOST_SLAVE = 0x02,
	FDMP_HOST_FDMS = 0x03,
}fdmpHostType_e;

typedef enum
{
    FDMP_STAT_LISTEN = 0x00,
    FDMP_STAT_CONNECTING = 0x01,
    FDMP_STAT_CONNECTED = 0x02
}fdmpState_e;

#define	FDMP_LOCATE_CANCEL  0x00
#define	FDMP_LOCATE_RING 0x01
#define	FDMP_LOCATE_BLINK_LCD  0x02
#define	FDMP_LOCATE_BLINKD_LED  0x04

#ifndef TRUE
#define TRUE  1
#endif

#ifndef FALSE
#define FALSE 0
#endif


/*
* fdmp消息封装成LLDP消息类型,消息格式为
*
*	目的地址(6)  原地址(6)  以太网帧类型(2)  LLDP数据(xx)  校验值(4)
*
* 其中FDMP消息是被封装在LLDP的TLV数据单元值中，TLV消息格式为
*
*	TLV类型(7bits)  TLV消息长度(9bits) TLV消息体(<512)
*
* TLV消息体就是FDMP消息，需要由FDMP模块自己解析处理。
*/


#define ETHERTYPE_LLDP	0x88cc
enum {
	LLDP_TLV_END			= 0,
	LLDP_TLV_ORG			= 127
};


/*
* 包含fdmp消息的tlv报文结束后，紧跟一个空的tlv报文
*/

#define FDMP_TLV_HEADER_LEN  2
#define FDMP_HEADER_LEN 6
#define UC(b)(((int)b)&0xff)
#define MSGSIG(a, b) (((a) << 8)|(b))
typedef unsigned long u32;
typedef unsigned short u16;
typedef unsigned char u8;

typedef enum fdmpDeviceMode_e{
    FDMP_PHONE_MODE,
    FDMP_EXPANSION_BOARD_MODE,
}fdmpDeviceMode_e;

typedef struct ACK_DATA
{
    u8 masterBit:1;
    u8 videoRxBit:1;
    u8 videoTxBit:1;
    u8 screenBit:1;
    u8 reservedBit:4;
}ACK_DATA;
typedef struct FDMP_SIG_ACK_INFO
{
    u8 ackType;
    ACK_DATA ackByte;
    u8 reserved;
    u8 dsskeyNum;
    u32 localIp;
    u32 masterIp;
}FDMP_SIG_ACK_INFO;

typedef struct FDMP_SESSION
{
    u8 status;                  /*与对端设备连接的状态*/
    u8 peerMac[6];
    u32 peerIp;
    u8 attribute;
    u8 keyNum;
    char *mode;
    struct FDMP_SESSION *next;
}FDMP_SESSION, *PFDMP_SESSION;

typedef struct FDMP_MAC_LIST
{
    unsigned char mac[6];
    struct FDMP_MAC_LIST *next;
}FDMP_MAC_LIST, *PFDMP_MAC_LIST;


typedef struct {
    uint8_t devId;
    uint8_t mac[6];
    int32_t ip;
}devInfo_t;

typedef struct FDMP_DEVICE
{
    u8 device;
    u32 hostIp;
    u16 port;
    u8 attribute;
    u8 status;          /*设备当前的状态*/
    int fdmpFd;
    bool_t nedbEnable;
    bool_t expandBoardEnable;
    PFDMP_SESSION sessionList;
    PFDMP_MAC_LIST deniedList;
    int32_t slaveNum;
    ulist_t *devList;
    char upperMac[6];
}FDMP_DEVICE, *PFDMP_DEVICE;

#if 0
typedef struct  ether_header
{
    unsigned char   ether_dhost[6];
    unsigned char   ether_shost[6];
    unsigned short  ether_type;
} ETHER_PACKED;
#endif

void  fdmpStart(fdmpHostType_e type);
void fdmpModeSet(fdmpDeviceMode_e mode);
status_t fdmpGetExpandStatus(int32_t order);
#if 0
void masterFdmpDiscoveryTx();
void slaveCloseConnect();
int fdmpLocateFunSet(FUNCPTR callBack);

PFDMP_DEVICE getFdmpDeviceSession();
int addFdmpDevSession(PFDMP_SESSION pfdmpSession);
int deleteFdmpDeviceByIp(u32 peerIp);
int deleteFdmpDeviceByMac(char *mac);
int searchFdmpDeviceByMac(char *mac);
int searchFdmpDeviceByIp(u32 peerIp);

int fdmpGetConnetMasterIP();
int fdmpGetDeviceType();
int fdmpSetIpFunSet(FUNCPTR callBack);
int fdmpMasterDistributeIpFunSet(FUNCPTR callBack);
void slaveInviteAckTx();        /*在设置ip里调用如果设置到话机连接*/
void slaveInviteDenyTx();
#endif

#endif  /*end of _INCLUDE_FDMP_PROTOCOL_H_*/

