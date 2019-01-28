/**
 * @file  uMem.h
 * @brief 声明封装malloc等堆内存操作函数接口。
 *
 * 后续可以在封装函数内添加内存泄露检查的相关功能。
 *
 * @author Chrissie 2015-5-8
 */
#ifndef _U_MEM_H_
#define _U_MEM_H_

#include "coreBaseTypes.h"


#ifdef __cplusplus
extern "C" {
#endif

/**
 * 内存分配函数
 * @param num_bytes 要分的内存的大小
 * @return 分配成功，返回对应内存块的地址，否者返回空。
 */
extern void *uMalloc(uint32_t num_bytes);

/**
 * 内存释放函数
 * @param ptr 指向需要释放的内存块的地址
 * @return 无
 */
extern void uFree(void *ptr);


#ifdef __cplusplus
}
#endif

#endif
