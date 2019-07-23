/**
 * @file  pfmBwConfig.h
 * @brief broadsoft calllog 和 directory 配置对外接口
 * @author candy 2016-11-30
 */

#ifndef _PFM_BW_CONFIG_H_
#define _PFM_BW_CONFIG_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PFM_BW_VALUE_LEN TITLE_LEN_MAX
#define PFM_BW_DIR_MAX_ITEMS  6
#define PFM_BW_LOG_MAX_ITEMS  3

#define PFM_BW_DIRECTORY_NAME  "Directory"
#define PFM_BW_DIRECTORY_NAME1 "Directory1"
#define PFM_BW_DIRECTORY_NAME2 "Directory2"
#define PFM_BW_DIRECTORY_NAME3 "Directory3"
#define PFM_BW_DIRECTORY_NAME4 "Directory4"
#define PFM_BW_DIRECTORY_NAME5 "Directory5"
#define PFM_BW_DIRECTORY_NAME6 "Directory6"
#define PFM_BW_DIRECTORY_NAMEx "Directoryx"

#define PFM_BW_CALLLOGS_NAME  "BwCallLog"
#define PFM_BW_CALLLOGS_NAME1 "BwCallLog1"
#define PFM_BW_CALLLOGS_NAME2 "BwCallLog2"
#define PFM_BW_CALLLOGS_NAME3 "BwCallLog3"
#define PFM_BW_CALLLOGS_NAME4 "BwCallLog4"
#define PFM_BW_CALLLOGS_NAME5 "BwCallLog5"
#define PFM_BW_CALLLOGS_NAME6 "BwCallLog6"
#define PFM_BW_CALLLOGS_NAMEx "BwCallLogx"

/**
 * @brief BW 配置结构体
 */
typedef struct
{
    char *title;
    char *url;
    char *userName;
    char password[PASSWORD_LEN_MAX];
    int32_t line;

}pfmBwConfigData_t;

/**
 * @brief 根据name获取broadsoft callLog的配置信息
 * @param titleName callLog 的名字
 * @param info 保存获取到的配置信息
 * @return OK/ERROR
 */
status_t pfmBwCallLogConfigInfoGet(const char *titleName, pfmBwConfigData_t *info);

/**
 * @brief 根据name获取broadsoft directory的配置信息
 * @param titleName directory 的名字
 * @param info 保存获取到的配置信息
 * @return OK/ERROR
 */
status_t pfmBwDirectoryConfigInfoGet(const char *titleName, pfmBwConfigData_t *info);

void pfmBwConfigInfoFree(pfmBwConfigData_t *info);

/**
 * @brief 获得系统支持的bw directory的数量
 * @return bw directory的数量
 */
int32_t pfmBwDirectoryNumGet();


#ifdef __cplusplus
}
#endif

#endif

