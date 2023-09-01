/**
 * @file vBusApi.h
 * @brief vBus模块对外提供的接口和宏定义
 * @author Candy 2016-12-17
 */

#ifndef _VBUS_API_H_
#define _VBUS_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define VBUS_IP_MAX_LEN 32
#define VBUS_CLIENT_RECONN_TIMER 5
#define VBUS_SERVER_LINSTEN_TIMER 2
#define VBUS_MAX_SOCKET 20
#define VBUS_IDENTITY_LEN_MAX  64

#define VBUS_REMOTE_CONNECTED_EVENT     "VBUS_REMOTE_CONNECTED"
#define VBUS_REMOTE_DISCONNECTED_EVENT  "VBUS_REMOTE_DISCONNECTED"

typedef enum
{
    VBUS_FILE_OPT_READ = 0,
    VBUS_FILE_OPT_WRITE,
}vBusFileOpt_e;

typedef enum
{
    VBUS_METHOD_TYPE_SOCKET = 0,
    VBUS_METHOD_TYPE_USB,

    VBUS_METHOD_TYPE_MAX,
}vBusMethodType_e;

typedef int32_t (*vBusSendFuncPtr)(int32_t uniqueId, char *data, int32_t len);
typedef void (*vBusGetLocalIdentityFuncPtr)(char *buf, int32_t size);
typedef struct
{
    vBusSendFuncPtr sendCb;
    vBusGetLocalIdentityFuncPtr identityGetCb;  /* 获取当前进程的vbus节点身份信息，要求全局唯一; */
}vBusMethod_t;

typedef struct
{
    int32_t remoteId;   /* vbus分配给远端的唯一ID */
    char identity[VBUS_IDENTITY_LEN_MAX];  /* vbus远端的唯一身份信息，要求全局唯一; */
}vBusRemoteConnectInfo_t;

/**
 * @brief vbus向指定远端节点发送数据
 * @param uniqueId 远端节点所使用的vbus唯一ID
 * @param data 发送的数据存储空间首地址
 * @param len data存储的数据字节数
 * @return OK/ERROR
 */
int32_t vBusSendData(int32_t uniqueId, char *data, int32_t len);


/**
 * @brief 收到特定远端节点发来的数据，交给vbus处理
 * @param uniqueId 远端节点所使用的vbus唯一ID
 * @param data 接收的数据存储空间首地址
 * @param len data存储的数据字节数
 * @return OK/ERROR
 */
status_t vBusRecvData(int32_t uniqueId, char *data, int32_t len);


/**
 * @brief 有新的远端节点连接到vbus，添加节点信息
 * @param uniqueId 连接的远端节点所使用的vbus唯一ID
 * @param type 远端节点支持的通信方式
 * @param remoteIdentity 如果已经知道了远端节点的identity信息，则可以提供，否则传NULL
 * @return OK/ERROR
 */
status_t vBusAddRemote(int32_t uniqueId, vBusMethodType_e type, char *remoteIdentity);

/**
 * @brief 远端节点断开了和vbus的通信，则删除指定远端节点
 * @param uniqueId 断开连接的远端节点所分配的vbus唯一ID
 * @return OK/ERROR
 */
status_t vBusDelRemote(int32_t uniqueId);


/**
 * @brief 特定通信方式(socket/usb等)注册相关数据处理回调到vbus，以便vbus可以正确收发数据
 * @param type 注册的方法类型
 * @param method 提供的回调方法
 * @return OK/ERROR
 */
status_t vBusRegisterNewMethod(vBusMethodType_e type, vBusMethod_t *method);

/**
 * @brief 生成一个vbus维护的唯一的ID信息给特定的远端
 * @return vbus维护的唯一id
 */
int32_t vBusGenerateRemoteId();

/**
 * @brief 检查vbus的唯一id是否合法和有效(即远端还在线可以访问)
 * @param vBusRemoteId vbus给每个远端节点分配的唯一id
 * @return TRUE/FALSE
 */
bool_t vBusCheckRemoteIdValidation(int32_t vBusRemoteId);

/**
 * @brief 外部应用根据自己收到的远端节点身份信息，检索出远端节点在vbus分配的唯一id
 * @param identity 远端节点的身份信息
 * @return vbus给远端节点分配的唯一Id
 */
int32_t vBusGetRemoteIdByIdentity(char *identity);

/**
 * @brief 外部应用vbus当前ipc节点的唯一身份信息
 * @param buf 存储ipc节点的身份信息的空间首地址
 * @param size buf的存储空间大小，bytes;
 * @return OK/ERROR
 */
status_t vBusGetLocalIdentity(char *buf, int32_t size);

/**
 * @brief 用来获取server端的监听IP
 * @param ip vRpc通信IP
 * @return OK/ERROR
 */
status_t vBusIPCSocketServerGetListenIp(char *ip, int32_t size);


/**
 * @brief vbus模块初始化
 * @return 无
 */
void vBusInit();

/**
 * @brief vbus模块销毁
 * @return 无
 */
void vBusUninit();

#ifdef __cplusplus
}
#endif

#endif
