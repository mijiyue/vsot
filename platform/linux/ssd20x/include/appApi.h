/**
 * @file appApi.h
 * @brief APP 用于给网页提供一些小的应用接口，这些应用的功能需要产品来实现
 * @author Chrissie 2016-4-16
 */
 
#ifndef _APP_API_H_
#define _APP_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include <arpa/inet.h>
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WEB_PACKETS_CAPTURE "/cgi-bin/WebCapture"
#define WEB_HCI_CAPTURE     "/cgi-bin/WebHciCapture"
#define WEB_WIFI_CAPTURE     "/cgi-bin/WebWifiCapture"
#define WEB_SOUND_CAPTURE     "/cgi-bin/WebSoundCapture"
#define WEB_SCREEN_SHOT     "/cgi-bin/scnShot"
#define WEB_SCREEN_RECORD     "/cgi-bin/ScreenRecord"
#define MAX_ACCESS_LIST_ENTRIES     10  /* max # of input or output list entries */
#define WEB_EXPORT_FILE    "/cgi-bin/exportFile"
#define WEB_SNAP_SHOT      "/cgi-bin/snapShot"
#define WEB_AUDIO_PLAY     "/cgi-bin/audio_play"
#define WEB_VIDEO_PLAY     "/cgi-bin/video"
#define WEB_APP_DIAGNOSTICS_CLOSE_MSG     "WEB_APP_DIAGNOSTICS_CLOSE_MSG"

typedef enum {
    APP_WATCH_DOG,
    APP_SCREEN_SHOT,
    APP_PACKET_CAPTURE,
    APP_PACKET_HCICAPTURE,
    APP_PACKET_WIFICAPTURE,
    APP_SCREEN_RECORD,
    APP_ACCESS_LIST,
    APP_NET_PING,
    APP_EXPORT_FILE,
    APP_SNAP_SHOT,
    APP_AUDIO_PLAY,
    APP_TRACEROUTE,
    APP_VIDEO_PLAY,
    APP_PACKET_SOUND,
    APP_PURE_PACKET_CAPTURE,
    APP_PURE_NET_PING,
    APP_PURE_TRACEROUTE,
    APP_PURE_SCREEN_SHOT,
    APP_APK_PROCESS,
    APP_TYPE_END,
}appType_e;

typedef enum {
    APP_SCREEN_SHOT_TYPE_INVALID = -1,
    APP_SCREEN_SHOT_MAIN,
    APP_SCREEN_SHOT_SUB,
}appScreenShotType_e;

typedef enum {
    APP_SCREEN_SHOT_MODE_INVALID = -1,
    APP_SCREEN_SHOT_DOWNLOAD,
    APP_SCREEN_SHOT_DISPLAY,
}appScreenShotMode_e;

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

typedef status_t (*screentShotIPv6CompatibleCb)(int32_t sock, const char *peerIp, appScreenShotType_e type, appScreenShotMode_e mode);
typedef status_t (*screentShotCb)(int32_t sock, int32_t peerIp, appScreenShotType_e type, appScreenShotMode_e mode);
typedef status_t (*screenshotGetNameCb)(appScreenShotType_e type, char *buf, size_t size);

typedef struct {
    screentShotCb cb;
    screentShotIPv6CompatibleCb compatibleCb;
    screenshotGetNameCb getNameCb;
}appScreenShotParam_t;

typedef enum {
    APP_EXPORT_WLAN_LOG,           //wifilog导出
    APP_EXPORT_DEBUGINFO,   //一键导出调试信息
    APP_EXPORT_SBC_LOG,     //SBC Log信息导出，最大20mb
}appExportFileType_e;

typedef status_t (*fileExportCb)(int32_t sock, appExportFileType_e fileType);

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

typedef enum
{
    eIpcOk = 0,
    eIpcAuth,
    eIpcError,
}ipcStatus_e;

typedef struct
{
    char *user;
    char *pswd;
    char *deviceMngmtUrl;
    ipcStatus_e status;
    ulist_t *streamUriList;
}ipcInfo_t;

typedef enum
{
    SOUND_CHANNEL_HANDFREE = 0,
    SOUND_CHANNEL_HANDSET,
    SOUND_CHANNEL_HEADSET,
    SOUND_CHANNEL_BLUETOOTH,
    SOUND_CHANNEL_USB_HEADSET,
}soundChannel_e;

/**
 *存储数据抓包使用参数的数据结构
 */
typedef struct
{
    appType_e type;
    
    union
    {
        struct soundCapture_t 
        {
            soundChannel_e channel;
        }soundCapture;
        
    }data;

} appDataCaptureInfo_t;

typedef status_t (*appIpcInfoListGetCb)(ulist_t *ipcList);
typedef status_t (*appIpcStreamUriGetCb)(ipcInfo_t *ipcInfo);

/**
* @brief webReg模块注册给mmi的onvif相关回调接口函数数据结构
*/
typedef struct 
{
    appIpcInfoListGetCb appIpcInfoListGet;
    appIpcStreamUriGetCb appIpcStreamUriGet;

}appOnvifCbRegistry_t;

typedef struct
{
    char *srcHost; /**<源主机*/
    char *dstHost; /**<目的主机*/
    uint16_t srcPort; /**<源端口*/
    uint16_t dstPort; /**<目的端口*/
}appPcapFilter_t;

typedef struct
{
    char *interface; /**<网络接口*/
    ulist_t *filterList; /**<appPcapFilter_t链表*/
}appPcapParam_t;

typedef status_t (*startWebCaptureIPv6CompatibleStartCb)(int32_t sock, const char *peerIp);
typedef status_t (*startWebCapturePacketCb)(int32_t sock, int32_t peerIp);
typedef void (*stopWebCapturePacketCb)();
typedef status_t (*accessListFilterStartCb)(appAccessListDirType_e dir, accessListConfigData_t *data, int32_t listNum);
typedef status_t (*accessListFilterstopCb)(appAccessListDirType_e dir);
typedef int32_t (*stateWebCapturePacketCb)();
typedef status_t (*getCapturePacketNameCb)(char *buf, size_t size);
typedef status_t (*startPcapCb)(int32_t sock, appPcapParam_t *param);

typedef void (*pingMsgSendFunCb)(int32_t socket, char *buf, int32_t bufLen);
typedef void (*startNetPingCb)(const char *ipStr, int32_t socket, pingMsgSendFunCb pingMsgSendFun, int32_t count);
typedef void (*stopNetPingCb)();
typedef int32_t (*stateNetPingCb)();

typedef status_t (*startDataCapturePacketCb)(int32_t sock, const char *peerIp, appDataCaptureInfo_t *info);
typedef void (*stopDataCapturePacketCb)(appDataCaptureInfo_t *info);
typedef int32_t (*stateDataCapturePacketCb)(appType_e type);

//获取可卸载应用总数
typedef int32_t (*apkNumberGetCb)();
//根据索引将应用描述回填到name
typedef status_t (*apkNameGetByIndexCb)(int32_t index, char *name, int32_t length);
//卸载
typedef status_t (*apkUninstallCb)(char *name);


typedef struct {
    startWebCapturePacketCb startCb;
    stopWebCapturePacketCb stopCb;
    stateWebCapturePacketCb stateCb;
    startWebCaptureIPv6CompatibleStartCb compatibleStartCb;
    getCapturePacketNameCb getNameCb;
    startPcapCb start2Cb; /**<开始抓包，包含一些产品需要过滤的参数*/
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

typedef struct {
    startNetPingCb startCb;
    stopNetPingCb stopCb;
    stateNetPingCb stateGetCb;
}appNetTracerouteParam_t;

typedef struct {
    startDataCapturePacketCb startCb;
    stopDataCapturePacketCb stopCb;
    stateDataCapturePacketCb stateCb;
}appDataCaptureParam_t;

typedef struct {
    apkNumberGetCb getNumCb;
    apkNameGetByIndexCb getNameCb;
    apkUninstallCb uninstallCb;
}appApkParam_t;

/* 扩展板应用数据类型定义 */
typedef status_t (*appGetExpandVersionFuncPtr)(int32_t expandId, char *version, int32_t size);
typedef int32_t (*appGetExpandConnectStateFuncPtr)(int32_t expandId);

/**
* @brief 扩展板模块注册给app的相关回调接口函数数据结构
*/
typedef struct 
{
    appGetExpandVersionFuncPtr getVersionFunc;
    appGetExpandConnectStateFuncPtr getConnectStateFunc;
}appExpandBoardCb_t;

typedef int32_t (*appSnapShotCb)(int32_t socket, const char *clientIp, char *query);

typedef int32_t (*appAudioPlayCb)(int32_t socket, char *query);
typedef int32_t (*appVideoPlayCb)(int32_t socket, const char *clientIp, char *query);


status_t appWatchDogStart();
status_t appWatchDogStop();
int32_t appWebCaptureStateGet(appType_e type);

status_t appNetPingStart(const char *ipStr, int32_t socket, pingMsgSendFunCb pingMsgSendFun);
status_t appNetPingStop();
int32_t appNetPingStateGet();

status_t appTracerouteStart(const char *ipStr, int32_t socket, pingMsgSendFunCb pingMsgSendFun);
status_t appTracerouteStop();
int32_t appTracerouteStateGet();

int32_t appGetApkNums();
status_t appGetApkNameByIndex(int32_t index, char *name, int32_t length);
status_t appApkUninstall(char *name);

status_t appRegisterAccessList(appAccessListParam_t *param);
status_t appRegisterWatchDog(appWatchDogParam_t *param);
status_t appRegisterScreenShot(appScreenShotParam_t *param);
status_t appRegisterPacketCapture(appPacketCaptureParam_t *param);
status_t appRegisterHciCapture(appPacketCaptureParam_t *param);
status_t appRegisterWifiCapture(appPacketCaptureParam_t *param);
status_t appRegisterScreenRecord(appPacketCaptureParam_t *param);
status_t appRegisterNetPing(appNetPingParam_t *param);
status_t appRegisterTraceroute(appNetTracerouteParam_t *param);
status_t appRegisterExportFile(fileExportCb cgiProcessFunc);
status_t appRegisterDataCapture(appDataCaptureParam_t *param);
status_t appRegisterPurePacketCapture(appPacketCaptureParam_t *param);
status_t appRegisterPureNetPing(appNetPingParam_t *param);
status_t appRegisterPureTraceroute(appNetTracerouteParam_t *param);
status_t appRegisterPureScreenShot(appScreenShotParam_t *param);
status_t appRegisterApkInstall(appApkParam_t *param);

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
 * @brief 删除ipcInfolist中的所有节点，free节点内容
 * @param ipcInfoList 需要要free的list
 */
void appIpcInfoListFreeAllNode(ulist_t *ipcInfoList);

/**
 * @brief 删除streamUriList中的所有节点，free节点内容
 * @param streamUriList 需要要free的list
 */
void appIpcStreamUriListFreeAllNode(ulist_t *streamUriList);

/**
* @brief 获取ipcameraInfo的list，ipcList需要创建好
* @param ipcList 
* @return OK/ERROR
*/
status_t appIpCameraInfoListGet(ulist_t *ipcList);

/**
* @brief 获取ipcamera的StreamUri，结果回填到ipcInfo_t的streamUriList中
* @param ipcInfo 存放ipcamera信息的结构体
* @return OK/ERROR
*/
status_t appIpCameraStreamUriGet(ipcInfo_t *ipcInfo);

/**
* @brief 提供给外部的注册接口，用来获取onvif稍描到的ipcamera信息
* @param ipcCbRegistry 回调函数的结构体
* @return OK/ERROR
*/
status_t appOnvifCbRegister(appOnvifCbRegistry_t *ipcCbRegistry);

/**
* @brief 提供给扩展板应用的回调注册接口，需要扩展板提供相关接口实现
* @param cbRegistry 回调函数的结构体
* @return OK/ERROR
*/
status_t appExpandBoardCbRegister(appExpandBoardCb_t *cbRegistry);

/**
* @brief 根据扩展板id获取其版本号
* @param expandId 扩展板id
* @param version 用于保存version信息的存储空间
* @param size version存储空间的大小
* @return OK/ERROR
*/
status_t appGetExpandVersion(int32_t expandId, char *version, int32_t size);

/**
* @brief 根据扩展板id获取其连接状态
* @param expandId 扩展板id
* @return TRUE/FALSE
*/
bool_t appGetExpandConnectState(int32_t expandId);

/**
 * @brief app处理socket被关闭情况
 * @param sock
 * @return void
 */
status_t appProcessSocketBeClosed(int32_t sock);

/**
* @brief 提供给外部的注册接口，用来处理http抓图
* @param snapShotFunc 回调函数
* @return TRUE/FALSE
*/
status_t appRegisterSnapShot(appSnapShotCb snapShotFunc);

/**
* @brief 提供给外部的注册接口，用来处理http音频播放
* @param audioPlayFunc 回调函数
* @return TRUE/FALSE
*/
status_t appRegisteraAudioPlay(appAudioPlayCb audioPlayFunc);

/**
* @brief 提供给外部的注册接口，用来处理http视频播放
* @param videoPlayFunc 回调函数
* @return TRUE/FALSE
*/
status_t appRegisterVideoPlay(appVideoPlayCb videoPlayFunc);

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

status_t appUploadPurePacketCaptureStart(int32_t sockFd, appPcapParam_t *pcapParam);
status_t appUploadPurePacketCaptureStop(void);

/**
 * @brief 获取抓包文件名
 * @param buf 保存文件名缓冲区
 * @param size 缓冲区大小
 * @return OK/ERROR
 */
status_t appPurePacketCaptureGetName(char *buf, size_t size);

status_t appUploadPureNetPingStart(int32_t sockFd, const char *destHost, int32_t count);
status_t appUploadPureNetPingStop(void);

status_t appUploadPureTracerouteStart(int32_t sockFd, const char *destHost, int32_t count);
status_t appUploadPureTracerouteStop(void);

status_t appUploadPureScreenshot(int32_t sockFd, const char *peerIp, appScreenShotType_e type, appScreenShotMode_e mode);

/**
 * @brief 获取截图文件名
 * @param type 截屏类型
 * @param buf 保存文件名缓冲区
 * @param size 缓冲区大小
 * @return OK/ERROR
 */
status_t appPureScreenshotGetName(appScreenShotType_e type, char *buf, size_t size);

#ifdef __cplusplus
}
#endif

#endif
