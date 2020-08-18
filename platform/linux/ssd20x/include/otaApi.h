/**
 * @file otaApi.h
 *
 * @brief ota模块提供给外界的接口
 *
 * @author chenying 2016-1-8
 */
#ifndef _OTA_API_H_
#define _OTA_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

//#define FIRMWARE_VERSION_DATA_EVENT_NAME       "firmwareVersion"
#define OTA_FIRMWARE_VERSION_EVENT  "OTA_FIRMWARE_VERSION_EVENT"
#define OTA_FDPS_STATUS_EVENT       "OTA_FDPS_STATUS_EVENT"



/**
 * @brief 用于指定firmware的更新方式
 */
typedef enum firmwareUpdateMode
{    
    FIRMWARE_UPDATE_AUTO,     /*自动处理*/
    FIRMWARE_UPDATE_REMIND,   /*提醒用户进行更新*/
}firmwareUpdateMode_e;

/**
* @brief 接受外界升级firmware请求
* @param url:服务器地址包括服务器类型(tftp,ftp...)
* @param fileName:文件名字
* @param user:登陆服务器用户名
* @param password:登陆服务器密码
* @return OK or ERROR
*/
status_t otaRequest(char *url, char *fileName, char *user, char *password);
status_t otaModuleInit();
status_t otaModuleUninit();

/**
 * @brief 设置下载失败时尝试下载的次数
 * @param times 要设置的次数
 * @return OK/ERROR
 */
status_t otaDownFailCheckTimesSet(int32_t times);

#ifdef __cplusplus
}
#endif

#endif 
