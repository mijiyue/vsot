/**
 * @file  imCtiConfig.h
 * @brief imCti 配置提供的API
 * @author Shawn 2019-01-16
 */

#ifndef _IMCTI_CONFIG_H_
#define _IMCTI_CONFIG_H_

#include "coreBaseTypes.h"
#include "imCtiActionUrl.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_SERVER_ADDR_LEN    64
#define MAX_IMCTI_URL_LEN      256 /*action url输入长度增加到256.task:T4843*/ 
#define IMCTI_INPUT_NUMS_MAX   3   /* 目前最多支持两个input url、两个output url */
#define IMCTI_OUTPUT_NUMS_MAX  2

/*
* @brief imCti配置模块数据结构
*/
typedef struct
{
    char *input[IMCTI_INPUT_NUMS_MAX];
    char *rstInput[IMCTI_INPUT_NUMS_MAX];
    char *output[IMCTI_OUTPUT_NUMS_MAX];
    char *rstOutput[IMCTI_OUTPUT_NUMS_MAX];
    char *tamper;
    char *rstTamper;
    char *uart;
    char *dsskey;
    char *noise;
    char *vmd;
    char *personDetect;
    char *keyword;
}imCtiConfig_t;

/*
* @brief imCtiConfig模块初始化
* @param none
* @return OK/ERROR
*/
status_t imCtiConfigModuleInit();

/*
* @brief 模块释放资源，取消初始化
* @param none
* @return OK/ERROR
*/
status_t imCtiConfigModuleUninit();

/*
* @brief 根据类型获取url对应配置项的值
* @param type 传入的action url的类型
* @param url 保存url的buf
* @param maxLen buf的大小
* @return OK/ERROR
*/
status_t imCtiConfigActionUrlGet(imCtiActionUrlType_e type, char *url, int32_t maxLen);

#ifdef __cplusplus
}
#endif

#endif

