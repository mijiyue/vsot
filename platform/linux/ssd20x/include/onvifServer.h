#ifndef _ONVIF_SERVER_H_
#define _ONVIF_SERVER_H_

#ifdef __cplusplus
extern "C" {
#endif

#define ONVIF_SERVER_SEND_BUFF_LEN (4 * 1024)
#define ONVIF_SERVER_RECV_BUFF_LEN (4 * 1024)
#define ONVIF_SERVER_HTTP_HEAD_LEN  200

#define ONVIF_SERVER_HTTP_PORT     8080
#define ONVIF_SERVER_HTTP_URI      "/onvif/device_service"

#define ONVIF_SERVER_GET_CATEGORY  "Category>"
#define ONVIF_SERVER_PROFILE_TOKEN "<ProfileToken>"
#define ONVIF_SERVER_PROFILE_MAIN  "MainStream"
#define ONVIF_SERVER_PROFILE_SUB   "SubStream"
#define ONVIF_SERVER_SOURCE_CFG    "VideoSourceMain"
#define ONVIF_SERVER_ENCODER_MAIN  "VideoMain"
#define ONVIF_SERVER_ENCODER_SUB   "VideoSub"

typedef struct
{
    FUNCPTR callbackGetMainCodec;
    FUNCPTR callbackGetSubCodec;
    FUNCPTR callbackGetMainResolution;
    FUNCPTR callbackGetSubResolution;
    FUNCPTR callbackGetMainBitrate;
    FUNCPTR callbackGetSubBitrate;
    FUNCPTR callbackGetMainFramerate;
    FUNCPTR callbackGetSubFramerate;
    FUNCPTR callbackGetIp;
    char    mac[20];
    char    mainStream[512];
    char    subStream[512];
    char   *sendBuff;
    char   *recvBuff;
    int32_t sockUdp;
    int32_t sockTcp;
    int32_t taskStatus;
}onvifServerCtx_t;

/***********************************************************
* Func Name: onvifServerCtxDestroy
*  Function: 开始onvif server
*     Input: onvifServerCtx_t *ctx
*    Output: None
*    Return: OK    成功
*            ERROR 失败
*   Caution: None
***********************************************************/
extern int32_t onvifServerStart(onvifServerCtx_t *ctx);

/***********************************************************
* Func Name: onvifServerCtxCreate
*  Function: 创建onvif server context
*     Input: None
*    Output: None
*    Return: onvifServerCtx_t * 成功
*            NULL               失败
*   Caution: 返回的结构体需要填充server需要的数据
***********************************************************/
extern onvifServerCtx_t *onvifServerCtxCreate(void);

/***********************************************************
* Func Name: onvifServerCtxDestroy
*  Function: 销毁onvif server context，退出任务
*     Input: onvifServerCtx_t *ctx
*    Output: None
*    Return: None
*   Caution: None
***********************************************************/
extern void onvifServerCtxDestroy(onvifServerCtx_t *ctx);

#ifdef __cplusplus
}
#endif

#endif

