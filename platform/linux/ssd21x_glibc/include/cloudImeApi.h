#ifndef _CLOUD_IME_API_H_
#define _CLOUD_IME_API_H_

#include "coreBaseTypes.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C"
{
#endif

typedef struct
{
    int32_t pageCurrent; //查询当前页数
    int32_t pageSize;    //每页数量
    char *word;          //输入的字符
}cloudImeHint_t;

/**
 * @brief 创建handle，用于与输入法服务器的通信
 * @param timeout 允许请求的最长时间，单位秒
 * @return 成功handle，失败NULL
 */
extern void *cloudImeHandleCreate(int32_t timeout);

/**
 * @brief 向输入法服务器发送请求
 * @param handle 与服务器通信的参数
 * @param hint 输入请求参数
 * @param result 服务器返回的结果
 * @return OK/ERROR
 */
extern status_t cloudImePerform(void *handle, cloudImeHint_t *hint, ulist_t **result);

/**
 * @brief 销毁handle，结束与输入法服务器的通信
 * @param handle 与服务器通信的参数
 */
extern void cloudImeHandleDelete(void *handle);

/**
 * @brief 服务器输入法模块初始化
 * @return OK/ERROR
 */
extern status_t cloudImeInit(void);

/**
 * @brief 服务器输入法模块去初始化
 * @return OK/ERROR
 */
extern status_t cloudImeUninit(void);

#ifdef __cplusplus
}
#endif

#endif

