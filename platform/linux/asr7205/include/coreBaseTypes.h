/**
 * @file coreBaseTypes.h
 * @brief 定义一些通用的数据类型
 *
 * @author Chrissie 2015-5-12 
 */
#ifndef _CORE_BASE_TYPES_H_
#define _CORE_BASE_TYPES_H_

/**
 * @brief 获取两个数中较小值的宏
 */
#ifndef MIN
#define MIN(a, b)  (((a)>(b))?(b):(a))
#endif

/**
 * @brief 获取两个数中较大值的宏
 */
#ifndef MAX
#define MAX(a, b)  (((a)>(b))?(a):(b))
#endif

#ifdef __VXWORKS_OS__

#include "vxworks.h"


#ifndef _TYPE_status_t
#define _TYPE_status_t
typedef int status_t;

#ifndef OK
#define OK 0
#endif

#ifndef ERROR
#define ERROR  -1
#endif

#endif  /*end of _TYPE_status_t*/

#ifndef _TYPE_bool_t
#define _TYPE_bool_t
typedef int32_t bool_t;

#ifndef TRUE
#define TRUE  1
#endif

#ifndef FALSE
#define FALSE 0
#endif

#endif  /*end of _TYPE_bool_t*/

/**
 * @brief 定义 static别名为STATIC，代码中要全部用STATIC,
 * 在开发版本中，可以避免一些内部函数被错误调用;
 * 在release版本中，可以将STATIC定义为空，方便后续做热补丁;
 * 在单元测试版本中，也方便测试一些局部函数。
 */
#if defined(PLATFORM_RELEASE_VERSION) || defined(PLATFORM_UNIT_TEST_VERSION)
#ifndef STATIC
#define STATIC
#endif
#else
#ifndef STATIC
#define STATIC  static 
#endif
#endif

typedef int socklen_t;

#else  /*else of __VXWORKS_OS__*/


#ifdef __ANDROID__
#include "stdint.h"
#else
#include "sys/types.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif




/**
 * @brief 定义unsigned char为uint8_t，代码中统一用uint8_t。
 */
typedef unsigned char uint8_t;

#ifndef __int8_t_defined
#define __int8_t_defined
/**
 * @brief 定义char为int8_t，代码中统一用int8_t，主要针对是数值类型。
 *  如果变量明确为字符串或者字符串指针,还是用char和char*。
 */
#if !defined __ANDROID__ && !defined __VXWORKS_OS__
//typedef char int8_t;
#include <sys/types.h>

#endif
#endif  /*end of __int8_t_defined*/

/**
 * @brief 定义unsigned short别名为uint16_t，代码中统一用uint16_t。
 */
typedef unsigned short uint16_t;

/**
 * @brief 定义short别名为int16_t，代码中统一用int16_t。
 */
typedef short int16_t;

/**
 * @brief 定义unsigned int别名为uint32_t，代码中统一用uint32_t。
 */
typedef unsigned int uint32_t;

/**
 * @brief 定义int别名为int32_t，代码中统一用int32_t。
 */
typedef int int32_t;

#if 0
/**
 * @brief 定义 unsigned long 别名为uint64_t，代码中统一用uint64_t，
 * 在Ubuntu 64位操作系统，用GCC编译，long和long long都是8个字节。
 */
#ifndef _TYPE_uint64_t
#define _TYPE_uint64_t
typedef unsigned long uint64_t;
#endif

/**
 * @brief 定义 long 别名为int64_t，代码中统一用int64_t，
 * 在Ubuntu 64位操作系统，用GCC编译，long和long long都是8个字节。
 */
#ifndef _TYPE_int64_t
#define _TYPE_int64_t	
typedef long int64_t;
#endif
#endif

/**
 * @brief 定义 int 别名为status_t，用于返回值为状态OK,或者ERROR的函数定义。
 *  后续可以考虑用其它负值定义更为丰富的通用的错误状态。
 */
typedef int status_t;
#ifndef OK
#define OK 0
#endif
#ifndef ERROR
#define ERROR  -1
#endif

/**
 * @brief 定义 char 别名为bool_t，用于返回值为真(TRUE)假(FALSE)的函数定义。
 */
#ifndef _BOOL_T_
#define _BOOL_T_
typedef int32_t bool_t;
#endif
#ifndef TRUE
#define TRUE  1
#endif
#ifndef FALSE
#define FALSE 0
#endif

/**
 * @brief 定义 char *别名为addr_t，凡是传地址的都用addr_t，
 * 这样可以避免不同系统地址变量的字节空间占用不同的情况。
 */
typedef char *addr_t;               

/**
 * @brief 定义 static别名为STATIC，代码中要全部用STATIC,
 * 在开发版本中，可以避免一些内部函数被错误调用;
 * 在release版本中，可以将STATIC定义为空，方便后续做热补丁;
 * 在单元测试版本中，也方便测试一些局部函数。
 */
#if defined(PLATFORM_RELEASE_VERSION) || defined(PLATFORM_UNIT_TEST_VERSION)
#ifndef STATIC
#define STATIC
#endif
#else
#ifndef STATIC
#define STATIC  static 
#endif
#endif

#ifndef NULL
#ifdef __cplusplus
/**
 * @brief C++中，定义 0 为 NULL，代码中统一用NULL表示空指针。
 */
#define NULL  0
#else 
/**
 * @brief C语言中，定义((void*)0)为 NULL，代码中统一用NULL表示空指针。
 */
#define NULL ((void*)0)
#endif
#endif  /*end of NULL*/



#ifdef __cplusplus
typedef int         (*FUNCPTR) (...);     /* ptr to function returning int */
typedef void        (*VOIDFUNCPTR) (...); /* ptr to function returning void */
typedef double      (*DBLFUNCPTR) (...);  /* ptr to function returning double*/
typedef float       (*FLTFUNCPTR) (...);  /* ptr to function returning float */
#else
typedef int         (*FUNCPTR) ();     /* ptr to function returning int */
typedef void        (*VOIDFUNCPTR) (); /* ptr to function returning void */
typedef double      (*DBLFUNCPTR) ();  /* ptr to function returning double*/
typedef float       (*FLTFUNCPTR) ();  /* ptr to function returning float */
#endif          /* __cplusplus */


#ifdef __cplusplus
}
#endif

#endif  /*end of __vxworks_os__*/

#endif
