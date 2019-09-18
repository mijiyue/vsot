/**
 * @file  uParaJson.h
 *
 * @brief 声明参数添加获取的基本操作函数
 *
 * @author Carl
 */

#ifndef U_PARA_JSON_H
#define U_PARA_JSON_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "coreBaseTypes.h"
#include "cJSON.h"
#include <sys/types.h>

typedef  cJSON  uPara_t;

/**
 * @brief: 在当前的结构下添加一层新的数据结构
 *
 * @para： object          当前数据结构的指针，指针指向为NULL时动态创建一个uPara_t
 *         string          添加的数据结构名称
 *         item            新的数据结构
 *        
 * @return 添加成功返回OK，否则返回ERROR
 *
*/

status_t uParaAddObject(uPara_t **object, const char *string, uPara_t **item);

/**
 * @brief: 在当前的结构下添加Int型参数数据
 *
 * @para： object          当前数据结构的指针，指针指向为NULL时动态创建一个uPara_t
 *         paraName        参数名称
 *         paraValue       参数值
 *        
 * @return 无
 *
*/
void uParaAddInt(uPara_t **object,const char *paraName, int32_t paraValue);

/**
 * @brief: 在当前的结构下添加Long型参数数据
 *
 * @para： object          当前数据结构的指针，指针指向为NULL时动态创建一个uPara_t
 *         paraName        参数名称
 *         paraValue       参数值
 *        
 * @return 无
 *
*/
void uParaAddLong(uPara_t **object,const char *paraName,int64_t paraValue);

/**
 * @brief: 在当前的结构下添加字符串型参数数据
 *
 * @para： object          当前数据结构的指针，指针指向为NULL时动态创建一个uPara_t
 *         paraName        参数名称
 *         paraValue       参数值
 *        
 * @return 无
 *
*/
void uParaAddString(uPara_t **object,const char *paraName,const char *paraValue);

/**
 * @brief: 在当前的结构下添加Bool型参数数据
 *
 * @para： object          当前数据结构的指针，指针指向为NULL时动态创建一个uPara_t
 *         paraName        参数名称
 *         paraValue       参数值
 *        
 * @return 无
 *
*/
void uParaAddBool(uPara_t **object, const char *paraName, bool_t paraValue);

/**
 * @brief: 在当前的结构下获取Int型参数数据
 *
 * @para： object          当前数据结构
 *         des             默认返回值
 *         number          数据结构的层数
 *         paraName        当前结构名称
 *         ...             之后每一层结构名称
 *
 * @return 若成功获取则返回该值，否则返回des
 *
*/
int32_t uParaGetInt(char *str, int32_t des, int number, const char *paraName, ...);

/**
 * @brief: 在当前的结构下获取Long型参数数据
 *
 * @para： object          当前数据结构
 *         des             默认返回值
 *         number          数据结构的层数
 *         paraName        当前结构名称
 *         ...             之后每一层结构名称
 *
 * @return 若成功获取则返回该值，否则返回des
 *
*/
int64_t uParaGetLong(char *str, int64_t des, int number, const char *paraName, ...);

/**
 * @brief: 在当前的结构下获取String型参数数据
 *
 * @para： object          当前数据结构
 *         des             默认返回值
 *         number          数据结构的层数
 *         paraName        当前结构名称
 *         ...             之后每一层结构名称
 *
 * @return 若成功获取则返回该值，否则返回des
 *
*/
char* uParaGetString(char *str, char *des, int number, const char *paraName, ...);

/**
 * @brief: 在当前的结构下获取Bool型参数数据
 *
 * @para： object          当前数据结构
 *         des             默认返回值
 *         number          数据结构的层数
 *         paraName        当前结构名称
 *         ...             之后每一层结构名称
 *
 * @return 若成功获取则返回该值，否则返回des
 *
*/
bool_t uParaGetBool(char *str, bool_t des, int number, const char *paraName, ...);

/**
 * @brief: 依据根数据结构生成Json格式字符串
 *
 * @para： object      根数据结构
 *
 * @return 返回生成字符串首地址
 *
*/
char *uParaStringCreate(uPara_t *object);

/**
 * @brief: 释放当前数据结构
 *
 * @para： object   根数据结构
 *
 * @return 无
 *
*/
void uParaFree(uPara_t *para);

#ifdef __cplusplus
}
#endif

#endif