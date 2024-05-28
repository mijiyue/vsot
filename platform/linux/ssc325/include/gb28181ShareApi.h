#ifndef H_SHARE_API_GB28181
#define H_SHARE_API_GB28181

#include "coreBaseTypes.h"
#include "ulist.h"


#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    int32_t devType;    /* 设备类型 */
    int32_t devIndex;   /* 设备索引；1~N */
    char *devName;      /* 设备名称 */
}saGb28181Device_t;

/**
 * @brief 获取当前可用的gb28181设备信息的函数指针；需要gb28181模块注册此类型函数到shareApi模块
 */
typedef ulist_t *(*saGb28181GetAllDevInfoFuncPtr)();
typedef ulist_t *(*saGb28181GetConfigurableDevInfoFuncPtr)();

typedef int32_t (*saGb28181GetMediaDevFuncPtr)(const char *gbID);

typedef void (*saGb28181GetDeviceNameFuncPtr)(int32_t devType, int32_t devIndex, char *buff, int32_t size);

/**
 * @brief 释放saGb28181Device_t指针所指向的内存空间
 * @param devInfo 要释放的空间地址
 * @return 无
 */
 
void saGb28181FreeDeviceInfo(saGb28181Device_t *devInfo);

/**
 * @brief 获取gb28181模块当前所有设备的信息
 * @return 存放当前设备信息的链表; 成员是saGb28181Device_t; 动态分配, 需要用完后释放
 */
ulist_t *saGb28181GetAllDevInfo();

/**
 * @brief 注册获取设备信息回调函数接口
 * @param cb gb28181模块注册的用于获取当前gb28181设备信息的回调函数
 * @return OK/ERROR;
 */
status_t saGb28181GetAllDevInfoCbRegsiter(saGb28181GetAllDevInfoFuncPtr cb);

/**
 * @brief 根据GB编码获取对应设备所支持的媒体设备id
 * @param gbID GB28181编码
 * @return 系统支持的媒体设备ID
 */
int32_t saGb28181GetMediaDev(const char *gbID);

/**
 * @brief 应用注册获取媒体设备id的回调函数接口
 * @param cb 应用提供的获取媒体设备id的接口
 * @return OK/ERROR
 */
status_t saGb28181GetMediaDevCbRegsiter(saGb28181GetMediaDevFuncPtr cb);

/**
 * @brief 获取gb28181模块当前可配置的设备信息
 * @return 存放设备信息的链表; 成员是saGb28181Device_t; 动态分配, 需要用完后释放
 */
ulist_t *saGb28181GetConfigurableDevInfo();

/**
 * @brief 注册获取可配置设备信息回调函数接口
 * @param cb gb28181模块注册的用于获取当前gb28181可以配置的设备信息的回调函数
 * @return OK/ERROR;
 */
status_t saGb28181GetConfigurableDevInfoCbRegsiter(saGb28181GetConfigurableDevInfoFuncPtr cb);

/**
 * @brief 获取gb28181设备名称
 * @param devType 设备类型
 * @param devIndex 索引
 * @param buff 存放name的空间
 * @param size buff大小
 */
void saGb28181GetDeviceName(int32_t devType, int32_t devIndex, char *buff, int32_t size);

/**
 * @brief 注册获取gb28181设备名称回调函数接口
 * @param cb gb28181模块注册的用于获取当前gb28181设备名称的回调函数
 * @return OK/ERROR;
 */
status_t saGb28181GetDeviceNameCbRegsiter(saGb28181GetDeviceNameFuncPtr cb);

#ifdef __cplusplus
}
#endif

#endif

