/**
 * @file appApi.h
 * @brief APP 用于给网页提供一些小的应用接口，这些应用的功能需要产品来实现
 * @author Chrissie 2016-4-16
 */
 
#ifndef _APP_API_H_
#define _APP_API_H_

#include "coreBaseTypes.h"
#include "uEvent.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WEB_PACKETS_CAPTURE "/cgi-bin/WebCapture"
#define WEB_HCI_CAPTURE     "/cgi-bin/WebHciCapture"
#define WEB_SCREEN_SHOT     "/cgi-bin/scnShot"
#define WEB_SCREEN_RECORD     "/cgi-bin/ScreenRecord"
#define MAX_ACCESS_LIST_ENTRIES     10  /* max # of input or output list entries */

typedef enum {
    APP_WATCH_DOG,
    APP_SCREEN_SHOT,
    APP_PACKET_CAPTURE,
    APP_PACKET_HCICAPTURE,
    APP_SCREEN_RECORD,
    APP_ACCESS_LIST,
    APP_NET_PING,
}appType_e;

typedef enum {
    APP_SCREEN_SHOT_MAIN,
    APP_SCREEN_SHOT_SUB,
}appScreenShotType_e;

typedef enum {
    ACCESS_LIST_DIR_INPUT = 0,
    ACCESS_LIST_DIR_OUTPUT,
}appAccessListDirType_e;

typedef struct {
    appType_e type;
    void *param;
}appNode_t;

typedef status_t (*watchDogCtrlCb)(bool_t enabled);

typedef struct {
    watchDogCtrlCb cb;
}appWatchDogParam_t;

typedef status_t (*screentShotIPv6CompatibleCb)(int32_t sock, const char *peerIp, appScreenShotType_e type);
typedef status_t (*screentShotCb)(int32_t sock, int32_t peerIp, appScreenShotType_e type);

typedef struct {
    screentShotCb cb;
    screentShotIPv6CompatibleCb compatibleCb;
}appScreenShotParam_t;

typedef struct{
  char  decision[8];    /* permit or deny */
  char  proto[8];
  char srcAddr[20];
  char srcMask[20];
  char destAddr[20];
  char destMask[20];
  uint32_t srcPortFrom;
  uint32_t srcPortTo;
  uint32_t destPortFrom;
  uint32_t destPortTo;
} accessListConfigData_t;

typedef void (*startWebCaptureIPv6CompatibleStartCb)(int32_t sock, const char *peerIp);
typedef void (*startWebCapturePacketCb)(int32_t sock, int32_t peerIp);
typedef void (*stopWebCapturePacketCb)();
typedef status_t (*accessListFilterStartCb)(appAccessListDirType_e dir, accessListConfigData_t *data, int32_t listNum);
typedef status_t (*accessListFilterstopCb)(appAccessListDirType_e dir);
typedef int32_t (*stateWebCapturePacketCb)();

typedef void (*pingMsgSendFunCb)(int32_t socket, char *buf, int32_t bufLen);
typedef void (*startNetPingCb)(const char *ipStr, int32_t socket, pingMsgSendFunCb pingMsgSendFun);
typedef void (*stopNetPingCb)();
typedef int32_t (*stateNetPingCb)();

typedef struct {
    startWebCapturePacketCb startCb;
    stopWebCapturePacketCb stopCb;
    stateWebCapturePacketCb stateCb;
    startWebCaptureIPv6CompatibleStartCb compatibleStartCb;
}appPacketCaptureParam_t;

typedef struct {
    accessListFilterStartCb  accessListFilterStartCb;
    accessListFilterstopCb   accessListFilterStopCb;
}appAccessListParam_t;

typedef struct {
    startNetPingCb startCb;
    stopNetPingCb stopCb;
    stateNetPingCb stateGetCb;
}appNetPingParam_t;

status_t appWatchDogStart();
status_t appWatchDogStop();
int32_t appWebCaptureStateGet(appType_e type);

status_t appNetPingStart(const char *ipStr, int32_t socket, pingMsgSendFunCb pingMsgSendFun);
status_t appNetPingStop();
int32_t appNetPingStateGet();

status_t appRegisterAccessList(appAccessListParam_t *param);
status_t appRegisterWatchDog(appWatchDogParam_t *param);
status_t appRegisterScreenShot(appScreenShotParam_t *param);
status_t appRegisterPacketCapture(appPacketCaptureParam_t *param);
status_t appRegisterHciCapture(appPacketCaptureParam_t *param);
status_t appRegisterScreenRecord(appPacketCaptureParam_t *param);
status_t appRegisterNetPing(appNetPingParam_t *param);

bool_t appIsRegistered(appType_e app);

/**
 * @brief 将获取到的数据发送到网页
 * @param sock
 * @param data 要发送的数据
 * @param len 要发送的长度
 * @return OK/ERROR
 */
status_t appSendHttpBodyData(int32_t sock, char *data, int32_t len);

/**
 * @brief 将消息头发送到web client
 * @pram sock
 * @param pResponseLine
 * @param pContentType content信息
 * @param pContentLength content的长度
 * @param pExtra 额外信息
 * @return OK/ERROR
 */
status_t appSendHttpHeaderData(int32_t sock, char *pResponseLine, char *pContentType, char *pContentLength, char *pExtra);

/**
 * @brief 关闭socket
 * @param sock
 * @return void
 */
void appRequestCloseSocket(int32_t sock);

/**
 * @brief APP初始化函数
 * @param 无
 * @return 成功返回OK，失败返回ERROR
 */
status_t appModuleInit();

/**
 * @brief APP模块取消初始化
 * @param void
 * @return 成功返回OK，失败返回ERROR
 */
status_t appModuleUnInit();

#ifdef __cplusplus
}
#endif

#endif
