#ifndef _RTSP_SERVER_API_H_
#define _RTSP_SERVER_API_H_

#include "coreBaseTypes.h"
#include "osaSem.h"
#include "ulist.h"
#include "mmRtpRelay.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SERVER_NAME_LEN 64
#define SERVER_IP_LEN   16
#define RTSP_BUFFERSIZE 2048
#define RTSP_URL_LEN    128


/**
 * @brief session状态
 */
typedef enum 
{
    RTSP_STATE_INIT,
    RTSP_STATE_PRE_READY,
    RTSP_STATE_READY,
    RTSP_STATE_PRE_PLAY,
    RTSP_STATE_PLAY,
    RTSP_STATE_PRE_TEARDOWN,
    RTSP_STATE_TEARDOWN,
}rtspSessionState_e;

/**
 * @brief rtsp 会话更新类型
 */
typedef enum 
{
    RTSP_UPDATE_NONE,
    RTSP_UPDATE_SESSION_NEW,
    RTSP_UPDATE_SESSION_STATE_UPDATE,
    RTSP_UPDATE_SESSION_STREAM_CHECK,
    RTSP_UPDATE_SESSION_DESTROY,
}rtspServerUpdateType_e;


#define RTSP_METHOD_STR_DESCRIBE "DESCRIBE"
#define RTSP_METHOD_STR_ANNOUNCE "ANNOUNCE"
#define RTSP_METHOD_STR_GET_PARAMETER "GET_PARAMETER"
#define RTSP_METHOD_STR_OPTIONS "OPTIONS"
#define RTSP_METHOD_STR_PAUSE "PAUSE"
#define RTSP_METHOD_STR_PLAY "PLAY"
#define RTSP_METHOD_STR_RECORD "RECORD"
#define RTSP_METHOD_STR_REDIRECT "REDIRECT"
#define RTSP_METHOD_STR_SETUP "SETUP"
#define RTSP_METHOD_STR_SET_PARAMETER "SET_PARAMETER"
#define RTSP_METHOD_STR_TEARDOWN "TEARDOWN"

#define RTSP_REPLY_STR_200 "200"

/**
 * @brief rtsp客户端调用的方法
 */
typedef enum 
{
    RTSP_ERROR,
    RTSP_METHOD_DESCRIBE,
    RTSP_METHOD_ANNOUNCE,
    RTSP_METHOD_GET_PARAMETERS,
    RTSP_METHOD_OPTIONS,
    RTSP_METHOD_PAUSE,
    
    RTSP_METHOD_PLAY,
    RTSP_METHOD_RECORD,
    RTSP_METHOD_REDIRECT,
    RTSP_METHOD_SETUP,
    RTSP_METHOD_SET_PARAMETER,
    
    RTSP_METHOD_TEARDOWN,
    RTSP_REPLY_200,
    /*
    后续可以扩展
    */
    RTSP_REPLY_OTHER,

    RTSP_CODE_MAX,
}rtspCode_e;

/**
 * @brief rtsp服务器类型
 */
typedef enum 
{
    SERVER_TYPE_LOCAL,
    SERVER_TYPE_EX_IPCAMERA,
}rtspServerType_e;

/**
 * @brief rtsp read消息类型
 */
typedef enum 
{
    READ_MSG_CLIENT,
    READ_MSG_IPCAMERA,
}rtspReadMsgType_e;


/**
 * @brief rtsp服务器状态
 */
typedef enum 
{
    RTSP_SERVER_STATE_IDLE,
    RTSP_SERVER_STATE_RUNNING,
}rtspServerState_e;


/**
 * @brief 一个rtsp server所有相关参数描述
 */
typedef struct
{
    int32_t valid;              /**< @brief 服务器标记是否可用*/
    char name[SERVER_NAME_LEN]; /**< @brief 用于标识该服务器的名称，不能为空 */
    rtspServerState_e state;    /**< @brief 服务器状态*/
    int32_t maxSessionNum;      /**< @brief 能同时支持的会话数量，不能为0 */  
    char serverIp[SERVER_IP_LEN];       /**< @brief 服务器 ip地址 点分格式*/
    uint16_t serverPort;                /**< @brief 服务器端口 */      
    char serverUser[USERNAME_LEN_MAX];  /**< @brief 服务器 用户名*/
    char serverPwd[PASSWORD_LEN_MAX];   /**< @brief 服务器 密码*/
    char serverMUrl[RTSP_URL_LEN];
    char serverMBaseUrl[RTSP_URL_LEN];
    char serverSUrl[RTSP_URL_LEN];
    char serverSBaseUrl[RTSP_URL_LEN];
    int32_t listenSocket;               /**< @brief 监听套接字 */
    rtspServerType_e serverType;        /**< @brief 服务器类型 */ 
    char exIpCameraIp[SERVER_IP_LEN];   /**< @brief ipCamera ip地址 点分格式*/
    uint16_t exIpCameraPort;            /**< @brief ipCamera 端口*/
    char exIpCameraMUrl[RTSP_URL_LEN];
    char exIpCameraMBaseUrl[RTSP_URL_LEN];
    char exIpCameraSUrl[RTSP_URL_LEN];
    char exIpCameraSBaseUrl[RTSP_URL_LEN];
    ulist_t *sessionList;               /**< @brief 接受的所有会话列表*/
}rtspServerContext_t;

/**
 * @brief 一个rtsp server创建的会话参数定义
 */
typedef struct
{
    int32_t valid;                        /**< @brief 标记是否可用*/
    int32_t sameRtspUrl;                  /**< @brief 摄像头与主机的rtsp url 是否相同  */ 
    uint32_t sessionId;                    /**< @brief 会话标记*/
    rtspSessionState_e curState;          /**< @brief 当前状态*/
    int32_t rtpOverRtsp;                  /**< @brief tcp rtp*/
    int32_t clientSocket;                 /**< @brief 客户端的连接套接字*/      
    char clientIp[SERVER_IP_LEN];         /**< @brief 客户端ip 点分格式*/
    uint16_t clientRtpPort;               /**< @brief 客户端rtp端口*/
    uint16_t ipcRtpPort;                  /**< @brief ipcamera rtp使用的端口*/    
    char *outBuffer;                      /**< @brief 发给客户端的数据*/
    int32_t outSize;                      /**< @brief 发给客户端的数据大小*/

    int32_t exSocket;                     /**< @brief 连接外部ipcamera的套接字*/
    uint16_t sendtoClientUsingPort;       /**< @brief 发给客户端 本地使用的端口*/
    uint16_t sendtoIpcUsingPort;          /**< @brief 发给ipcamera 本地使用的端口*/
    char *exOutBuffer;                    /**< @brief 发给外部ipcamera的数据*/
    int32_t exOutSize;                    /**< @brief 发给外部ipcamera数据大小*/

    mmRtpRelay_t *relay;
}rtspSessionInfo_t;

/**
* @brief 创建一个rtsp server
* @param name 服务器名，不能为空
* @param serverIP 服务器ip地址 点分格式
* @param serverPort 服务器端口
* @param user 服务器的用户名 用于认证
* @param password 服务器的密码 用于认证
* @param serverType 服务器类型，本地或外部ipcamera
* @param exIpCameraIp 外部ipcameraip地址 点分格式
* @param exIpCameraPort 外部ipcamera端口
* @return  rtsp server指针 or NULL
*/
rtspServerContext_t *rtspServerContextNew(char *name, char *serverIp, uint32_t serverPort, char *user, char *password, rtspServerType_e serverType, char *exIpCameraIp, uint16_t exIpCameraPort);

/**
* @brief 开始执行一个rtsp server
* @param serverContext 服务器索引
* @return  OK or ERROR
*/
status_t rtspServerExecute(rtspServerContext_t *serverContext);

/**
* @brief 销毁一个rtsp server
* @param serverContext 服务器索引
* @return  OK or ERROR
*/
status_t rtspServerDestroy(rtspServerContext_t *serverContext);

#ifdef __cplusplus
}
#endif

#endif

