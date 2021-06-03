#ifndef H_GB28181_API
#define H_GB28181_API

#include "coreBaseDefs.h"
#include "mmDefs.h"
#include "gb28181Defs.h"

#ifdef __cplusplus
extern "C" {
#endif



typedef struct
{
    char deviceName[VENDOR_LEN_MAX];    /* 设备名称 */
    char manufacturer[VENDOR_LEN_MAX];  /* 生产厂商信息 */
    char model[MODEL_LEN_MAX];          /* 设备型号 */
    char owner[VENDOR_LEN_MAX];         /* 设备所有者 */
    char firmware[VERSION_LEN_MAX];     /* 设备软件版本号 */
    bool_t supportEncode;               /* 设备是否具有编码能力 */
    bool_t supportRecord;               /* 设备是否支持记录语音、记录视频本地存储，以便回放查看等 */
    
    mmDevId_t devId;    /* 如果该设备支持媒体处理，则关联指定的媒体设备 */
}gb28181DevInfo_t;


/**
 * @brief GB28181模块初始化接口；要求: 在sip初始化之后
 */
void gb28181Init();

/**
 * @brief GB28181模块卸载接口
 */
void gb28181Uninit();

/**
 * @brief 支持28181的设备注册到28181模块的接口，允许gb28181对其进行管理和控制
 * @param devType gb28181模块定义的唯一设备类型
 * @param devIndex 相同gb28181设备类型有多个时，每个类型的索引; 1~N
 * @param devInfo 28181需要的设备相关信息集合
 * @return OK/ERROR
 */
status_t gb28181DeviceRegister(gb28181DevType_e devType, int32_t devIndex, gb28181DevInfo_t *devInfo);

/**
 * @brief 支持28181的设备取消28181模块的注册，不再接受gb28181的管理和控制
 * @param devType gb28181模块定义的唯一设备类型
 * @param devIndex 相同gb28181设备类型有多个时，每个类型的索引; 1~N
 * @return OK/ERROR
 */
status_t gb28181DeviceUnregister(gb28181DevType_e devType, int32_t devIndex);

#ifdef __cplusplus
}
#endif

#endif

