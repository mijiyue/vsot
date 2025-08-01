/**
 * @file vSotBaseDefs.h
 * @brief 定义vSot公共的宏
 * @author Candy 2018-12-03 
 */

#ifndef _VSOT_BASE_DEFS_H_
#define _VSOT_BASE_DEFS_H_

#include "logApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef vSOT_DEBUG
#define vSotDebug(tag, fmt, ...)  logDebug(tag, "%s[%d]: "fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define vSotInfo(tag, fmt, ...)   logInfo(tag, "%s[%d]: "fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define vSotWarn(tag, fmt, ...)   logWarn(tag, "%s[%d]: "fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#define vSotError(tag, fmt, ...)  logError(tag, "%s[%d]: "fmt, __FUNCTION__, __LINE__, ##__VA_ARGS__)
#else
#define vSotDebug(tag, fmt, ...)
#define vSotInfo(tag, fmt, ...)
#define vSotWarn(tag, fmt, ...)
#define vSotError(tag, fmt, ...)
#endif

#define VSOT_ITEM_NAME_MAX_LEN 64
#define VSOT_VALUE_MAX_LEN 32
#define RANDOM_MAC "00:00:00"
#define SDEV_USB_DEVICE_PATH "/sys/class/scsi_device/"
#define SDEV_USB_MOUNT_PATH "/mnt/udisk"

bool_t imVerifyPathHasFile(char *path);


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _VSOT_BASE_DEFS_H_ */
