#ifndef _ONVIF_CLIENT_H_
#define _ONVIF_CLIENT_H_

#include "osaWd.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ONVIF_MCAST_DISCOVER_ADDR      "239.255.255.250"
#define ONVIF_DISCOVER_PORT            3702

#define ONVIF_HASHLEN                  16
#define ONVIF_HASHHEXLEN               32
#define ONVIF_UUID_BUFF_LEN            37
#define ONVIF_IP_BUFF_LEN              20
#define ONVIF_IPC_USER_LEN             50
#define ONVIF_URI_BUFF_LEN             64
#define ONVIF_PROFILE_BUFF_LEN         32
#define ONVIF_AUTH_PARA_BUFF_LEN       64
#define ONVIF_STREAM_URL_BUFF_LEN      512
#define ONVIF_DIGEST_BUFF_LEN          256
#define ONVIF_ACTION_BUFF_LEN          512
#define ONVIF_SEND_BUFF_LEN            (4  * 1024)
#define ONVIF_RECV_BUFF_LEN            (17 * 1024)

#define ONVIF_UUID_SIGN_START          "uuid:"
#define ONVIF_SERVICE_ADDR_SIGN_START  ":XAddrs>"
#define ONVIF_MEDIA_URL_SIGN_START     ":Media>"
#define ONVIF_CATEGORY_ADDR_SIGN_START ":XAddr>"
#define ONVIF_PROFILE_SIGN_START       "<trt:Profiles"
#define ONVIF_PROFILE_VALUE_START      "token=\""
#define ONVIF_STREAM_URL_SIGN_START    ":Uri>"

#define ONVIF_ERROR                   -1
#define ONVIF_OK                       0
#define ONVIF_DIGEST_AUTH              1

typedef struct
{
    char    uri[ONVIF_URI_BUFF_LEN];
    char    ip[ONVIF_IP_BUFF_LEN];
    int32_t port;
}capabilityInfo_t;

typedef struct
{
    char mainStreamUrl[ONVIF_STREAM_URL_BUFF_LEN];
    char subStreamUrl[ONVIF_STREAM_URL_BUFF_LEN];
    char user[ONVIF_IPC_USER_LEN];
    char passwd[ONVIF_IPC_USER_LEN];
    capabilityInfo_t serviceInfo;
}ipCameraInfo_t;

typedef struct
{
    ulist_t *ipcInfoList;
    char    *sendBuff;
    char    *recvBuff;
    WDOG_ID  ipcProbeTimerId;
    int32_t  probeStatus;
}ipCameraCtx_t;

extern void uuidGenerate(char *newUuid, bool_t isLine);

/***********************************************************
* Func Name: onvifClientProbeIpCamera
*  Function: 发现IpCamera，获取ip、port、uri
*     Input: int32_t probeTime 搜索时间(秒)
*    Output: None
*    Return: ipCameraCtx_t * 成功
*            NULL            失败
*   Caution: None
***********************************************************/
extern ipCameraCtx_t *onvifClientProbeIpCamera(int32_t probeTime);

/***********************************************************
* Func Name: onvifClientDestroyIpCameraCtx
*  Function: 释放ipcCtx中ulist_t记录的所有节点，释放ulist_t，释放buffer
*     Input: ipCameraCtx_t *ipcCtx
*    Output: None
*    Return: None
*   Caution: None
***********************************************************/
extern void onvifClientDestroyIpCameraCtx(ipCameraCtx_t *ipcCtx);

/***********************************************************
* Func Name: onvifClientGetIpCameraStreamUrl
*  Function: 获取指定IpCamera的stream url
*     Input: ipCameraCtx_t  *ipcCtx
*            ipCameraInfo_t *ipcInfo
*    Output: ipCameraInfo_t *ipcInfo->streamUrl
*    Return: ONVIF_ERROR                 失败
*            ONVIF_OK                    成功
*            ONVIF_DIGEST_AUTH digest    鉴权
*   Caution: None
***********************************************************/
extern int32_t onvifClientGetIpCameraStreamUrl(ipCameraCtx_t *ipcCtx, ipCameraInfo_t *ipcInfo);

#ifdef __cplusplus
}
#endif

#endif

