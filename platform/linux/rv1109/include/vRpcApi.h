/**
 * @file vRpcApi.h
 * @brief vRpc模块对外提供的接口和宏定义
 * @author Candy 2016-12-13
 */

#ifndef _VRPC_API_H_
#define _VRPC_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "osaSem.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define VRPC_SEND_MSG_NUM  100
#define VRPC_RECV_MSG_NUM  100
#define VRPC_COMM_MSG_LEN  8192
#define VRPC_COMM_MSG_SIZE 1024
#define VRPC_FUNC_DESC_LEN 512
#define VRPC_HANDLE_LEN_MAX 512
#define VRPC_MOUDLE_ID_INVALID -1

typedef void *(*vRpcCbFuncPtr)();

/*
* @brief 消息类型
*/
typedef enum
{
    VRPC_COMM_MSG_SEND  = 0,
    VRPC_COMM_MSG_RECV,
    VRPC_COMM_MSG_TIMER_EXPIRE,
}vRpcCommMsgType_e;


/*
 * @brief vRpc模块用到的数据类型定义
 */
typedef enum
{
    VRPC_DATA_TYPE_CHAR = 0,
    VRPC_DATA_TYPE_INT,  
    VRPC_DATA_TYPE_STRING,
    VRPC_DATA_TYPE_STRUCT,
    VRPC_DATA_TYPE_POINTER,
    VRPC_DATA_TYPE_CALLBACK,
    VRPC_DATA_TYPE_UNION,
    VRPC_DATA_TYPE_ARRAY,
    VRPC_DATA_TYPE_VOID,
    
}vRpcDataType_e;

/*
 * @brief vRpc模块参数流向
 */
typedef enum
{
    VRPC_PARAM_IN = 0,
    VRPC_PARAM_OUT,
    VRPC_PARAM_BOTH,
    
}vRpcParamDirection_e;

/*
 * @brief vRpc Session状态
 */
typedef enum
{
    VRPC_SESSION_STATE_IDLE = 0,     /*空闲*/
    VRPC_SESSION_STATE_REQUEST,  /*调用请求*/
    VRPC_SESSION_STATE_RESPONSE, /*对端回复*/
    VRPC_SESSION_STATE_CALLBACK, /*回调函数*/
    
}vRpcSessionState_e;

/*
 * @brief vRpc 返回状态
 */
typedef enum
{
    VRPC_RESULT_OK = 0,       /*结果正常返回*/
    VRPC_RESULT_ERROR,    /*调用没能正确处理*/
    VRPC_CONNECT_FAILED,  /*连接失败*/
    VPRC_TRANS_FAILED,    /*数据传输失败*/
    
}vRpcResultState_e;

typedef struct vRpcParam vRpcParam_t;
struct vRpcParam
{
    vRpcDataType_e type;
    bool_t isPointer; //是否是指针
    vRpcParamDirection_e dir;
    int32_t dataLen;
    uint32_t offset;
    bool_t isDynamic;    /* data是否是动态分配的空间 */

    //如果是基本类型值就是buf（包括基本类型的数组），
    //对于数据结构和回调指针，就嵌套vRpcParam_t
    union
    {
        addr_t buf; 
        ulist_t *paramList; /*vRpcParam_t*/
    }data;
    
};

/*
 * @brief vRpc回调函数信息
 */
typedef struct
{
    addr_t handle;          /* 函数的名字，一般是点分法表示 */
    vRpcCbFuncPtr cbFunc;   /* 函数地址 */
}vRpcCbFunc_t;

/*
 * @brief vRpc Session 数据结构定义，每个rpc调用创建一个
 */
typedef struct
{
    int32_t sessionId;  /* session的唯一id */
    SEM_ID syncSem;     /* 应用创建的binary semphore，由应用释放，这里只是使用 */
    uint32_t sTimer;
    char *name;     /* 调用的rpc接口名字 */
    char *timeStamp;    /* 每次会话的时间戳，唯一标识一个session */
    vRpcSessionState_e state;
    vRpcResultState_e result;
    int32_t moduleId;  /* session远端的唯一id */
    ulist_t *vBusParams; //参数从左到右依次add进来，
    vRpcParam_t *callResult;  //此次调用的返回值
    ulist_t *paramPtr;
}vRpcSession_t;

/*
* @brief msg消息数据结构
*/
typedef struct
{
    vRpcCommMsgType_e msgType;
    union
    {
        struct
        {
            int32_t id;     /* 唯一ID, 每个客户端有一个 */
            int32_t len;
            char *msgData;
        }recv;
        
        struct
        {
            vRpcSession_t *sessionInfo;
            //SEM_ID syncSem; /* 同步等待执行结果时需要创建该参数 */
        }send;

        struct
        {
            int32_t sessionId;
        }timer;
    }u;
}vRpcCommMsg_t;


/**************************** VPRC模块的API声明 ******************************/

/**
 * @brief vRpc模块的初始化函数
 * @return OK/ERROR
 */
status_t vRpcModuleInit();

/**
 * @brief vRpc模块的取消初始化函数
 * @param isServer TRUE是server端，否则是client端
 * @return OK/ERROR
 */
status_t vRpcModuleUnInit(bool_t isServer);

/**
 * @brief 临时接口，用来设置client端的通信IP和端口
 * @param ip vRpc通信IP
 * @param port 端口
 * @return OK/ERROR
 */
status_t vBusClientSetConnectIp(char *ip, uint32_t port);

/**
 * @brief 用来获取client端的通信IP
 * @param ip vRpc通信IP
 * @return OK/ERROR
 */
status_t vBusClientGetConnectIp(char *ip);

/**
 * @brief 临时接口，用来设置server端的监听IP和端口
 * @param ip vRpc通信IP
 * @param port 端口
 * @return OK/ERROR
 */
status_t vBusServerSetListenIp(char *ip, uint32_t port);

/**
 * @brief 用来获取server端的监听IP
 * @param ip vRpc通信IP
 * @return OK/ERROR
 */
status_t vBusServerGetListenIp(char *ip, int32_t size);

/**
 * @brief 接口API的存根函数调用vRpc的接口
 * @param callName 调用的接口名称，点分法表示
 * @param withBlock TRUE表示阻塞调用，FALSE表示非阻塞调用
 * @param result 返回值信息
 * @param ... 接口参数，统一用vRpcParam_t 传递; 注意！！！可变参数最后一个必须是空指针 NULL
 * @return OK/ERROR
 */
status_t vRpcCall(const char *callName, bool_t withBlock, vRpcParam_t *result, ...);

/**
 * @brief 回调函数的存根调用vRpc的接口
 * @param 回调函数的handle，一般用点分法的字符串表示，不能为空
 * @param withBlock TRUE表示阻塞调用，FALSE表示非阻塞调用
 * @param result 返回值信息
 * @param ... 接口参数，统一用vRpcParam_t 传递 
 * @return OK/ERROR
 */
status_t vRpcCallWithCbHandle(addr_t handle, bool_t withBlock, vRpcParam_t *result, ...);

/**
 * @brief 构建类型为int32_t*(int*)的类型的数据
 * @param value 要传递的参数
 * @param direction 方向，IN,OUT或者both
 * @param offset 一般为0，如果是结构体中的参数，传参数在结构体中的偏移
 * @return 返回构建的Vrpc参数数据
 */
vRpcParam_t *vRpcParamAddInt(int32_t* value, vRpcParamDirection_e direction, uint32_t offset);

/**
 * @brief 构建类型为char*的类型的数据
 * @param value 要传递的参数
 * @param direction 方向，IN,OUT或者both
 * @param size 数据长度
 * @param offset 一般为0，如果是结构体中的参数，传参数在结构体中的偏移
 * @return 返回构建的Vrpc参数数据
 */
vRpcParam_t *vRpcParamAddString(const char* value, vRpcParamDirection_e direction, uint32_t size, uint32_t offset);

/**
 * @brief 构建类型为地址的类型的数据
 * @param value 要传递的参数
 * @param direction 方向，IN
 * @param size 数据大小
 * @param offset 一般为0，如果是结构体中的参数，传参数在结构体中的偏移
 * @return 返回构建的Vrpc参数数据
 */
vRpcParam_t *vRpcParamAddAddr(const addr_t value, vRpcParamDirection_e direction, int32_t size, uint32_t offset);

/**
 * @brief 构建类型为结构体指针的类型的数据
 * @param structAddr 要传递的参数
 * @param size 结构体的大小
 * @param direction 方向，IN,OUT或者both
 * @param offset 一般为0，如果是结构体中的参数，传参数在结构体中的偏移
 * @return 返回构建的Vrpc参数数据
 */
vRpcParam_t *vRpcParamAddStruct(addr_t structAddr, int32_t size, vRpcParamDirection_e direction, uint32_t offset);

/**
 * @brief 构建类型为回调函数指针的类型的数据
 * @param cbInfo 回调函数的handle和函数地址
 * @param desc 函数描述
 * @param offset 一般为0，如果是结构体中的参数，传参数在结构体中的偏移
 * @return 返回构建的Vrpc参数数据
 */
vRpcParam_t *vRpcParamAddCallBack(vRpcCbFunc_t *cbInfo, const char *desc, uint32_t offset);

/**
 * @brief 解析callBack类型的vrpc参数数据
 * @param param vprc参数数据
 * @param id 标记参数属于哪一个session, 便于资源释放 
 * @return 返回注册到本地的回调信息(vRpcCbFunc_t*)
 */
addr_t vRpcParamParseCallBack(vRpcParam_t *param, int32_t id);

vRpcParam_t *vRpcParamAddResult(vRpcDataType_e type, const addr_t value, int32_t size);

/**
 * @brief 对端重启了，把数据清空等新的注册进来
 * @return OK/ERROR
 */
status_t vRpcFuncApiClear();

/**
 * @brief client端重启了，把注册进来的回调清空
 * @param moduleId 模块标识
 * @return OK;
 */
status_t vRpcCallBackLocalClear(int32_t moduleId);

/**
 * @brief 解析vrpc参数数据
 * 回调参数也可用vRpcParamParseCallBack接口
 * @param param vrpc参数数据
 * @param id 标记参数属于哪一个session, 便于资源释放 
 * @return 返回解析后的参数
 */
addr_t vRpcParamParse(vRpcParam_t *param, int32_t id);

/**
 * @brief 释放vrpc参数数据
 * @param paramInfo 要释放的vrpc参数数据
 * @return OK/ERROR
 */
status_t vRpcParamFree(vRpcParam_t * paramInfo);

void *vRpcFuncExec(char *funName, int32_t type, int32_t nums, addr_t *argList);

/**
 * @brief 回调函数的存根实现注册到vRpc
 * @param dotName 点分法的名字
 * @param 回调函数描述
 * @param 回调函数地址
 * @return OK/ERROR
 */
status_t vRpcRegisterCbElement(const char *dotName, char *declaration, vRpcCbFuncPtr func);

/**
 * @brief 收到对端发来的消息
 * @param buffer 接收数据
 * @param len 接收到的数据buffer的长度
 */
status_t vRpcReceiveFromVbus(int32_t id, char *buffer, int32_t len);


/**************************** VPRC模块读写文件接口 ******************************/

#define VRPC_FILE_BUF_LEN 1024

/*  
* @brief 定义FILE SESSION 数据结构
* 描述有哪些文件操作
*/
typedef struct
{
	 int32_t opt;  /* WRITE, READ  操作类型*/
	 int32_t socket;
	 int32_t connectIp;
	 int32_t connectPort;   /* 操作的客户端地址和端口 */
	 char *fileName;   /* 操作的文件 */
	 int32_t fd;          /*  文件描述符 */
	
}vFileSession_t;

/**
 * @brief Client端vRpc 用于读远端数据文件接口
 * @param fileName要获取的文件的路径名
 * @return 返回打开的fd
 */
int32_t  vRpcFileGet(char *fileName);

/**
 * @brief Client端vRpc 用于写远端数据文件接口
 * @param fileName要获取的文件的路径名
 * @return 返回打开的fd
 */
int32_t  vRpcFilePut(char *fileName);

/**
 * @brief Client端vRpc 用于关闭远端打开的文件接口
 * @param fileName要关闭的文件的路径名
 * @return OK/ERROR
 */
int32_t vRpcFileClose(int32_t fd);

/**
 * @brief Server端服务器端的RPC 处理函数响应客户端文件操作
 * @param fileName要获取的文件的路径名
 * @param opt flags标志
 * @param connectIp client端的ip
 * @param connectPort client端的端口
 * @return OK/ERROR
 */
int32_t vRpcRequestFileOpen(char *fileName, int32_t opt, int32_t connectIp, int32_t connectPort);

/**
* @brief Server端关闭打开的文件
* @param fileName要关闭的文件的路径名
* @return void
*/
void vRpcRequestFileClose(char *fileName);

/**
* @brief Client设置vRPC的文件读写的本地IP
* @param ip用于设置socket通信的IP
* @return void
*/
void vRpcFileSetLocalIp(int32_t ip);

/**
 * @brief vRpc调用远端方法接口
 * @param remoteId vbus给提供方法的远端分配的唯一ID
 * @param callName 调用的接口名称
 * @param withBlock TRUE表示阻塞调用，FALSE表示非阻塞调用
 * @param result 返回值信息
 * @param ... 调用方法的参数(可变参数)，根据接口定义传递合适的参数
 * @return OK/ERROR
 */
status_t vRpcCallRemoteMethod(int32_t remoteId, const char *callName, bool_t withBlock, vRpcParam_t *result, ...);

#ifdef __cplusplus
}
#endif

#endif
