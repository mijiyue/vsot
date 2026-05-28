    /**
 * @file sysInfoApi.h
 * @brief sysInfo模块对外提供的接口函数
 * @author Candy 2018-12-03
 */
 
#ifndef _SYSINFO_API_H_
#define _SYSINFO_API_H_

#include "coreBaseTypes.h"
#include "vcoreReboot.h"
#include "propApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SDEV_EXPORT_INFO_NAME             "/userdata"
#define SDEV_VAR_KERNEL_LOG_NAME          "/var/log" 
#define SDEV_ETC_USR_SYS_REBOOT_LOG_NAME  "/userdata/etc/user" 
#define SDEV_USR_VDSP_INFO_NAME           "/usr/bin/vdsp" 
#define WEB_KERNEL_LOG_NAME               "messages"
#define WEB_SYS_REBOOT_LOG_NAME           "sys_reboot_info.txt"
#define WEB_DEFAULT_CONFIG_NAME           "default_*_config.txt"
#define SDEV_BREAKPAD_FILE_NAME           "breakpad"
#define SDEV_WLAN_LOG_FILE_NAME           "wifi-log.txt"
#define SDEV_WLAN_LOG_FILE_PATH           "/tmp"
#define SDEV_DEMSG_LOG_FILE_NAME          "demsg_log.txt"
#define SDEV_4G_LOG_FILE_NAME             "4G_exceptions.txt"
#define SDEV_4G_LOG_FILE_PATH             "/userdata/etc/user"

#define SYSINFO_SD_DEVICE_PATH     "/dev/sdcard"       /*SD卡的设备路径*/
#define SYSINFO_SD_MOUNT_PATH      "/mnt/sd"           /*SD卡的挂载路径*/
#define CAMERA_CAPTURE_PATH        "/mnt/sd/capture"   /*SD卡中存储抓拍图片的路径*/
#define AV_RECORD_SD_PATH         "/mnt/sd/video"     /*SD卡中存储录制视频的路径*/
#define SYSINFO_USB_MOUNT_PATH     "/mnt/udisk"       /*USB设备的挂载路径*/
#define AV_RECORD_USB_PATH         "/mnt/udisk/video"  /*USB设备中存储录制视频的路径*/
#define AV_RECORD_LOCAL_PATH      "/userdata/etc/user/avRecord"     /*本地存储录制视频的路径*/

#define EXPORT_FILE_BUF_MAX_SIZE          128
#define EXPORT_FILE_MAX_FD_READ_SIZE      1024

typedef status_t (*pnpConferenceFddpConfigPreCb)();
typedef status_t (*pnpConferenceFddpConfigPostCb)();

typedef struct
{
    pnpConferenceFddpConfigPreCb onPnpConferenceFddpConfigPreHandle;
    pnpConferenceFddpConfigPostCb onPnpConferenceFddpConfigPostHandle;
}pnpConferenceFddpConfigCbRegistry_t;

typedef struct
{
    int creatTime;
    char name[128];
}capturePhotoInfo_t;

/**
 * @brief 会议信息绑定回调注册
 * @param infoHandle 回调接口
 * @return OK/ERROR
 */
status_t fcmsPnpConferenceBindHandleCbRegistry(pnpConferenceFddpConfigCbRegistry_t *infoHandle);

/**
 * @brief 获取系统支持的报警输入口的个数
 * @param void
 * @return 返回支持的输入口的个数
 */
int32_t sysInfoGetAlarmInputNums();

/**
 * @brief 获取系统支持的输入口的个数
 * @param void
 * @return 返回支持的输入口的个数
 */
int32_t sysInfoGetInputNums();

/**
 * @brief 获取系统支持的摄像头的个数
 * @param void
 * @return 返回支持的摄像头的个数
 */
int32_t sysInfoGetCameraNums();

/**
 * @brief 获取产品支持的输出口的个数
 * @param void
 * @return 返回产品支持的输出口的个数
 */
int32_t sysInfoGetOutputNums();

/**
 * @brief 判断是否支持放错
 * @param void
 * @return 返回0不支持防拆，1支持防拆
 */
int32_t sysInfoGetTamperNums();

/**
 * @brief 获取支持的读卡器的个数
 * @param void
 * @return 返回读卡器的个数
 */
int32_t sysInfoGetCardReaderNums();

/**
 * @brief 获取是否支持蓝牙
 * @param void
 * @return 返回是否支持蓝牙
 */
bool_t sysInfoGetBlueToothSupport();

/**
 * @brief 获取支持的LED的个数
 * @param void
 * @return 返回支持的LED的个数
 */
int32_t sysInfoGetLedNums();

/**
 * @brief 获取支持的门锁的个数
 * @param void
 * @return 返回支持的门锁的个数
 */
int32_t sysInfoGetDoorNums();

/**
 * @brief 获取设备所在的位置信息
 * @param buf 保存获取到的信息的buf
 * @param size buf的大小
 * @return OK/ERROR
 */
status_t sysInfoGetAddress(char *buf, int32_t size);

/**
 * @brief 获取设备所在的社区名称
 * @param buf 保存获取到的信息的buf
 * @param size buf的大小
 * @return OK/ERROR
 */
status_t sysInfoGetCommunityName(char *buf, int32_t size);

/**
 * @brief 获取设备所在的楼栋号
 * @param buf 保存获取到的信息的buf
 * @param size buf的大小
 * @return OK/ERROR
 */
status_t sysInfoGetFloorNumber(char *buf, int32_t size);

/**
 * @brief 获取设备是否支持人脸
 * @return 返回1支持，返回0不支持
 */
int32_t sysInfoGetFaceSupport();

/**
 * @brief 获取设备所在的房间号
 * @param buf 保存获取到的信息的buf
 * @param size buf的大小
 * @return OK/ERROR
 */
status_t sysInfoGetRoomNumber(char *buf, int32_t size);

/**
 * @brief 获取距离检测按键
 * @return  返回1开启，返回0关闭
 */
int32_t sysInfoGetDectionDistanceCtiButton();


/**
 * @brief 更新设备上次运行时间、重启时间和原因
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoUpdateRebootInfo(vcoreRebootType_e type);

/**
 * @brief sysInfo模块初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoModuleInit();

/**
 * @brief sysInfo模块取消初始化
 * @param void
 * @return OK/ERROR
 */
status_t sysInfoModuleUnInit();

status_t sysInfoSnGet(char* snBuf, int32_t bufLen);

typedef status_t (*sysInfoSnGetCb)(char* snBuf, int32_t bufLen);

void sysInfoSnGetCbRegister(sysInfoSnGetCb cb);

/**
 * @brief 获取设备的ROM信息
 * @param total 总内存
 * @param memfree 剩余内存
 * @param partition 指定分区类型
 * @return OK/ERROR
 */
status_t sysInfoRomInfoGet(unsigned long *total, unsigned long *memfree, sysRomPartition_e partition);

int sysGetDirOldFileProcess(char *dirPath, capturePhotoInfo_t *fileName);

status_t sysInfoConfigInit();

#ifdef __cplusplus
}
#endif

#endif
