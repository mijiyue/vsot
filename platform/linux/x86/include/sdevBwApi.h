/**
 * @file sdevBwApi.h
 * @brief sdevBwCallLog 和 sdevBwDirectory相关接口
 * @author Candy 2016-11-10
 */

#ifndef _SDEV_BW_CALLLOGS_H_
#define _SDEV_BW_CALLLOGS_H_

#include "coreBaseTypes.h"
#include "pfmBwConfig.h"

#ifdef __cplusplus
extern "C" {
#endif


/**
 *@brief 根据name获得BW Config信息
 *@param name BW name
 *@param info 用来存储获取到的配置信息的结构体的地址
 *@return OK/ERROR
 */
typedef status_t (*sdevBwConfInfoGetPtr)(const char *name, pfmBwConfigData_t *info);


/**
 * @brief broadsoft calllog 封装的接口注册到storage模块
 * @param void
 * @return OK/ERROR
 */
status_t sdevBwCallLogCreate(sdevBwConfInfoGetPtr getInfoFunc);

/**
 * @brief broadsoft calllog 封装的接口从storage模块移除
 * @param void
 * @return OK/ERROR
 */
status_t sdevBwCallLogDestroy();


/**
 * @brief broadsoft directory 封装的接口注册到storage模块
 * @param void
 * @return OK/ERROR
 */
status_t sdevBwDirectoryCreate(sdevBwConfInfoGetPtr getInfoFunc);

/**
 * @brief broadsoft directory 封装的接口从storage模块移除
 * @param void
 * @return OK/ERROR
 */
status_t sdevBwDirectoryDestroy();

#ifdef __cplusplus
}
#endif

#endif