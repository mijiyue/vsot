/**
 * @file imHttpApiConfig.c
 * @brief imHttpApi模块配置相关处理
 * @author zhanglei 2022-11-8
 */

#ifndef _IMHTTPAPI_CONFIG_H_
#define _IMHTTPAPI_CONFIG_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif


/*
* @brief imCti配置模块数据结构
*/
typedef struct
{
    char *userName;
    char *passWard;
    char *verifyCode;
    
}imHttpApiConfig_t;

/*
* @brief imCtiConfig模块初始化
* @param none
* @return OK/ERROR
*/
status_t imHttpApiConfigModuleInit();

/*
* @brief 模块释放资源，取消初始化
* @param none
* @return OK/ERROR
*/
status_t imHttpApiConfigModuleUninit();


#ifdef __cplusplus
}
#endif

#endif

