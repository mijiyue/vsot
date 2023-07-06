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
 * @brief 将16进制形式的字符串转为16进制数值
 * @param src 需要转换的字符串
 * @param dst 存储转换结果缓冲区
 * @param dstSize 缓冲区大小
 * @return 转换长度
 */
uint32_t uStrToHex(const char *src, unsigned char *dst, size_t dstSize);

/**
 * @brief 计算sha256 digest
 * @param input 输入字符串
 * @param inLen 输入字符串长度
 * @param output 输出缓冲区
 * @param outLen 输出缓冲区大小
 * @return OK/ERROR
 */
status_t uDigestSha256it(const unsigned char *input, uint32_t inLen, unsigned char *output, uint32_t outSize);

/**
 * @brief 计算内存中信息的Digest
 * @param data 要计算Digest的内容地址
 * @param len 要计算Digest的内容长度
 * @param digest 存放Digest的地址
 * @param size 存放Digest的buffer的长度
 * @return OK/ERROR
 */
status_t uDigestCalculateHex(char *data, int32_t len, char *digest, int32_t size);

#ifdef __cplusplus
}
#endif

#endif
