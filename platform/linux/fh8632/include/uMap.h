/**
 * @file  uMap.h
 * @brief 根据对应表(一般为数组)，在数值，或者数字和字符串等之间进行匹配转换
 *  对于在枚举值和对应的字符串名称等有对应关系的值之间进行转换非常方便。
 *  注意:申请的结构体数组一定要将id等于ERROR的放在最后一个
 * @author Chrissie 2015-9-8
 */
#ifndef _U_MAP_H_
#define _U_MAP_H_

#include "coreBaseTypes.h"


#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
   int32_t id;
   char *string;
}uMapString_t;

typedef struct
{
   int32_t id;
   addr_t addr;
}uMapAddr_t;

typedef struct
{
   int32_t id;
   int32_t value;
}uMapValue_t;

typedef struct
{
   int32_t id;
   char value;
}uMapChar_t;

/**
 * @brief 该函数用于在id和地址之间进行转换
 * @param map 转换对应表
 * @param id 转换表中的对应的id，不能重复
 * @return 返回id对应的地址
 */
addr_t uMapAddrById(const uMapAddr_t *map, int32_t id);
/**
 * @brief 该函数用于在id和地址之间进行转换
 * @param map 转换对应表
 * @param addr 每个id对应的数据结构的地址，如果不唯一，不能使用该函数进行转换
 * @return 返回地址对应的id
 */
int32_t uMapIdByAddr(const uMapAddr_t *map, addr_t addr);

/**
 * @brief 该函数用于在id和整型值之间进行转换
 * @param map 转换对应表
 * @param id 转换表中的对应的id，不能重复
 * @return 返回id对应的整型值
 */
int32_t uMapValueById(const uMapValue_t *map, int32_t id);
/**
 * @brief 该函数用于在id和整型值之间进行转换
 * @param map 转换对应表
 * @param value 每个id对应的整型值，如果不唯一，不能使用该函数进行转换
 * @return 返回整型值对应的id
 */
int32_t uMapIdByValue(const uMapValue_t *map, int32_t value);

/**
 * @brief 该函数用于更新指定id的值
 * @param map 转换对应表
 * @param id 唯一的id值
 * @param newValue 对应id新的整数值
 * @return 返回OK/ERROR
 */
status_t uMapValueSetById(uMapValue_t *map, int32_t id, int32_t newValue);

/**
 * @brief 该函数用于在id和字符串之间进行转换
 * @param map 转换对应表
 * @param id 转换表中的对应的id，不能重复
 * @return 返回id对应的字符串
 */
char *uMapStringById(const uMapString_t *map, int32_t id);
/**
 * @brief 该函数用于在id和字符串之间进行转换
 * @param map 转换对应表
 * @param addr 每个id对应的数据结构的字符串，如果不唯一，不能使用该函数进行转换
 * @return 返回字符串对应的id
 */
int32_t uMapIdByString(const uMapString_t* map, const char *txt);

/**
 * @brief 该函数用于在id和字符型值之间进行转换
 * @param map 转换对应表
 * @param id 转换表中的对应的id，不能重复
 * @return 返回id对应的字符型值
 */
char uMapCharById(const uMapChar_t *map, int32_t id);

/**
 * @brief 该函数用于在id和字符型值之间进行转换
 * @param map 转换对应表
 * @param addr 每个id对应的整型值，如果不唯一，不能使用该函数进行转换
 * @return 返回字符型值对应的id
 */
int32_t uMapIdByChar(const uMapChar_t *map, char value);

#ifdef __cplusplus
}
#endif

#endif
