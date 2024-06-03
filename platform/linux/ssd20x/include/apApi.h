/**
 * @file configApi.h
 *
 * @brief ap模块提供给外界的接口
 *
 * @author chenying 2016-1-4
 */
#ifndef _AP_API_H_
#define _AP_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define AP_REQUEST_EVENT_NAME       "AP_REQUEST_EVENT_NAME"
#define AP_CFG_NAME_EVENT           "AP_CFG_NAME_EVENT"
#define AP_LOGIN_DENIED_EVENT       "AP_LOGIN_DENIED_EVENT"
#define AP_FILENAME_INPUT_EVENT     "AP_FILENAME_INPUT_EVENT"
#define AP_LOGINAUTH_INPUT_EVENT    "AP_LOGINAUTH_INPUT_EVENT"
#define AP_LOGINAUTH_TIMEOUT_EVENT  "AP_LOGINAUTH_TIMEOUT_EVENT"

/**
 * @brief 用于指定ap请求的源
 */
typedef enum apSourceType
{
    AP_SOURCE_NONE,
    AP_SOURCE_FLASH,
    AP_SOURCE_SIP_PNP,
    AP_SOURCE_DHCP,
    AP_SOURCE_FDMS,
    AP_SOURCE_MDNS,
    AP_SOURCE_RPS,
    AP_SOURCE_MAX,
}apSourceType_e;

/**
 * @brief 用于指定ap状态
 */
typedef enum apDownloadResultType
{    
    AP_DL_NO_RESULT,
    AP_DL_OK,
    AP_DL_ERROR,
    AP_DL_BYPASS,
}apDownloadResultType_e;

/**
 * @brief 用于指定ap 协议 类型
 */
typedef enum apProtocol
{
    AP_PROTOCOL_NONE = 0,
    AP_PROTOCOL_FTP = 1,
    AP_PROTOCOL_TFTP = 2,
    AP_PROTOCOL_INVAILD = 3,
    AP_PROTOCOL_HTTP = 4,
    AP_PROTOCOL_HTTPS = 5,
    AP_RPOTOCOL_MAX,
}apProtocol_e;

/**
 * @brief 用于存放用户输入的用户名和密码
 */
typedef struct 
{
    char user[USERNAME_LEN_MAX];
    char password[PASSWORD_LEN_MAX];
}apLoginAuthInputInfo_t;


/**
 * @brief 用于存放用户输入的用户名和密码
 */
typedef struct 
{
    char fileName[FILE_NAME_LEN_MAX];
}apFileNameInputInfo_t;

/**
 * @brief 用于存放ap请求信息
 */
typedef struct 
{
    apSourceType_e sourceType;
    char url[URL_LEN_MAX];
    char fileName[FILE_NAME_LEN_MAX];
}apRequestInfo_t;

status_t apModuleInit();
status_t apModuleUninit();

status_t apCfgLoginAuthInputTimerRefresh();

/**
 * @brief 设置下载失败重复下载的次数
 * @param times 要设置的次数
 * @return OK/ERROR
 */
status_t apCheckDonwloadFailTimesSet(int32_t times);

#ifdef PLATFORM_UNIT_TEST_VERSION

void apTestMtUpdateResultSet(int32_t value);

void apAutoProvisionNow();


#endif

#ifdef __cplusplus
}
#endif

#endif 

