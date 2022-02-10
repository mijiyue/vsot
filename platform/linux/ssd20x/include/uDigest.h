/**
 * @file  uDigest.h
 * @brief 提供一些跟digest校验有关的操作函数
 *
 */
#ifndef _U_DIGEST_H_
#define _U_DIGEST_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif


#define DIGEST_LENGTH 16
#define DIGEST_HEX_LENGTH 32
#define DIGEST_HEX_STR 40

/**
 * @brief 将16字节的二进制校验值 以十六进制形式转换成 32字节的字符串,
 * 要求len必须不小于DIGEST_HEX_STR,否则不做转换
 * @param md md5算法生成的校验值16bits
 * @param digest 存放转换后的Digest的地址
 * @param len Digest的大小
 * @return 转换成功返回TRUE 失败返回FALSE
 */
bool_t uDigestToStr(unsigned char *md, char *digest , int32_t len);

/**
 * @brief 将16字节的二进制校验值 以十六进制形式转换成 32字节的字符串,
 * 与上一个函数的区别是：不对len进行限制
 * @param hex 需要转换的数组
 * @param hexLen 数组长度
 * @param str 存放转换后的字符串
 * @param len str的大小
 * @return 转换成功返回TRUE 失败返回FALSE
 */
bool_t uHexToStr(unsigned char *hex, int32_t hexLen, char *str, int32_t len);

/**
 * @brief 将以十六进制形式存储的32字节的字符串 转为 16字节的二进制校验值
 * @param str 需要转换的字符串
 * @param hexArr 转换后的十六进制数组
 * @param len hexArr的长度
 * @return 转换成功返回TRUE 失败返回FALSE
 */
bool_t uStrToHex(char *str, unsigned char *hexArr, int32_t len);

#ifdef __cplusplus
}
#endif

#endif
