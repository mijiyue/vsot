/**
 * @file ncApi.h
 * @brief nc模块对外提供api的文件
 * @author songjupo 2016-5-23
 */


#ifndef NC_API_H
#define NC_API_H

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef void *(*ncExecFuncPtr)();

/* NC定义的错误码，根据需要不断更新 */
typedef enum
{
    NC_ERR_NONE = 0,
    NC_ERR_NC_NOT_EXIST,
    NC_ERR_ELEMENT_NOT_FOUND,
    NC_ERR_NO_MORE_MEM,
    NC_ERR_INVALID_PARAM,
    NC_ERR_ELEMENT_NOT_EXECUTABLE,
    NC_ERR_LIST_NOT_INIT,
    NC_ERR_NO_SUCH_TASK_ERR,
    NC_ERR_WITHOUT_ROOT,
    NC_ERR_INVALID_ROOT,
    NC_ERR_NOT_MATCH_ROOT,
}ncErr_e;

/**
* @brief 初始化NC模块
* @param 无
* @return 无
*/
void ncInit();

/**
* @brief 销毁NC模块
* @param 无
* @return 无
*/
void ncUninit();

/**
* @brief 获取NC出现错误时的错误码
* @param 无
* @return  nc的错误码
*/
ncErr_e ncGetError();

status_t ncRegisterExecElement(char *dotName, char *declaration, ncExecFuncPtr func);

/**
* @brief 通过点分法表示方式调用指定的函数，参数通过paramArray数组传递(参数都是指针类型)
* @param dotName 调用的rpc在nc中的点分法全路径(不用带括号和参数)
* @param paramArray  具体的参数(都是指针类型，所有类型强转为指针类型)
* @param size paramArray的维数(即参数个数)
* @return 具体的函数返回值(注意: 所有的返回类型都强转为void *，需要调用者根据函数的声明强转为具体的类型)
*/
void *ncRpcCall(char *dotName, addr_t *paramArray, int32_t size);


/**
* @brief 通过点分法表示方式调用指定的函数，参数个数和类型通过fmt表示，具体参数放到可变参数列表中
* @param fmt 格式化表示的点分法函数调用和参数信息
* @param ...  具体的参数
* @return OK/ERROR
*/
void *ncExecute(char *fmt, ...);

/**
* @brief 获取点分法表示的节点的值，并存放到指定的buf中
* @param dotName 点分法表示的nc节点
* @param buf  保存节点value的buf
* @param size  buf的大小
* @return OK/ERROR
*/
status_t ncGetValue(char *dotName, char *buf, int32_t size);

/**
* @brief 设置点分法表示的节点的值
* @param dotName 点分法表示的nc节点
* @param value  要设置的参数值
* @return OK/ERROR
*/
status_t ncSetValue(char *dotName, char *value);

/**
* @brief 删除点分法表示的列表节点的值
* @param dotName 点分法表示的nc节点
* @return OK/ERROR
*/
status_t ncDelInstance(char *dotName);


#ifdef __cplusplus
}
#endif

#endif


