/**
 * @file ipcameraConfig.h
 * @brief 
 */
#ifndef H_IP_CAMERA_CONFIG
#define H_IP_CAMERA_CONFIG

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 通过配置的name获取该name对应的几个url 列表
 * 
 * @param name 列表名称
 * @return ulist_t* 返回携带了全部url信息的list
 */
ulist_t *ipcameraListGetConfigByName(char *name);

status_t ipcameraConfigInit();
status_t ipcameraConfigUninit();

#ifdef __cplusplus
}
#endif

#endif
