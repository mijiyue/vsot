/**
 * @file cfmActionUrlVar.h 
 * @brief 处理cti action url中变量
 * @author Tony 创建于 2015年10月19日12:05:12
 */

#ifndef _CFM_ACTION_URL_VAR_H_
#define _CFM_ACTION_URL_VAR_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CTI_MAX_VAR_NAME_LEN   64
#define CTI_MAX_VAR_VALUE_LEN  128

typedef struct _ctiVar_t
{
    char varName[CTI_MAX_VAR_NAME_LEN];
    FUNCPTR varValueGet;
}ctiVar_t;

/*
* @brief 根据url中指定的变量名称，查找变量表，找到之后用实际值替换变量
*
*/
status_t cfmActionUrlVarParseUrl(char *url, char *newUrl, int32_t maxLen, int32_t chan, int32_t line, char *value, bool_t encode);

/*
* @brief 从用户配置的url中查找变量，用实际值替换 (可以指定分隔符)
* @param url  需要替换变量的url
* @param splitChar 分割符
* @param newUrl 替换变量后的url
* @param maxLen newUrl的大小
* @param chan 通道
* @param line 线路
* @param value 默认值
* @param encode 是否对url参数进行转义处理；如果是http url，则需要转义；
*/
status_t cfmActionUrlVarReplace(char *url, char splitChar, char *newUrl, int32_t maxLen, int32_t chan,
    int32_t line, char *value, bool_t encode);

void ctiVariableRegister(ctiVar_t *table, size_t size);
void ctiVariableUnregister(ctiVar_t *table, size_t size);

#ifdef __cplusplus
}
#endif

#endif

