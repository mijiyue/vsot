/**
 * @file  uString.h
 * @brief 提供一些c库不支持的，或者不够安全的字符串操作函数
 *
 * @author Chrissie 2015-6-22
 */
#ifndef _U_STRING_H_
#define _U_STRING_H_

#include "coreBaseTypes.h"
#include "ulist.h"

#define ENCODE_BASE64_PREFIX "$EP^%39]"

#define IP_LIST_MAX_LEN  512
#define IP_LIST_BREAK  ','

#ifdef __cplusplus
extern "C" {
#endif

typedef enum scale 
{
    SCALE_2 = 2,
    SCALE_8 = 8,
    SCALE_10 = 10,
    SCALE_16 = 16,
    SCALE_36 = 36,
    SCALE_0 = 0,
}scale_e;

typedef enum 
{
    URL_COMPONENT_SCHEME = 1,  /*协议部分*/     
    URL_COMPONENT_AUTH,        /*认证部分*/
    URL_COMPONENT_HOST,        /*host部分*/
    URL_COMPONENT_PORT,        /*port部分*/
    URL_COMPONENT_PATH,        /*路径部分*/
    URL_COMPONENT_QUERY,       /*查询部分*/
    URL_COMPONENT_FRAGMENT,    /*片段部分*/
}urlComponent_e;

typedef struct
{
    char *scheme;
    char *user;
    char *pswd;
    char *host;
    char *port;
    char *query;
    char *path;
    char *fragment;
}uStrUrlPara_t;

typedef struct
{
    char *key;
    char *value;
}uStrKeyValue_t;

/**
 * @brief 获取一个字符串的拷贝
 *
 * @param ch 源字符串
 *
 * @return NULL 当ch为空，或者字符串长度为0;
 * @return malloc的字符串拷贝的指针。
*/
char *uStrGetCopy (const char *ch);

/**
 * @brief int类型转为字符串
 *
 * @return malloc的字符串拷贝的指针。
*/
char *uStrGetInt2StrCpy(int32_t n);

/**
 * @brief 从字符串尾部开始查找指定字符
 *
 * @param  str 需要遍历的字符串 
 * @param  c  需要查找的字符
 *
 * @return NULL 当str为空，或者长度为0，或者未找到；
 * @return 返回字符对应的地址。
 */
char  *uStrReverseChr(const char *str, char c);

/**
 * @brief 比较字符串2是否和字符串1的尾部(从尾部开始算起，
          和str2长度相同的部分)相同(不区分大小写)
 *
 * @param  str1   源字符串
 * @param  str1   需要比较的字符串
 *
 * @return -1 当str1或str2为空或者长度为0，或者str2的长度大于str1
 * @return 0 当str2和str1的尾部相同
 * @return 大于0的值 当str1的尾部大于str2时
 * @return 小于0的值 当str1的尾部小于于str2时
*/
int32_t uStrTailCaseCmp(const char *str1, const char *str2);

/**
 * @brief 比较字符串2是否和字符串1的尾部(从尾部开始算起，
          和str2长度相同的部分)相同(区分大小写)
 *
 * @param  str1   源字符串
 * @param  str1   需要比较的字符串
 *
 * @return -1 当str1或str2为空或者长度为0，或者str2的长度大于str1
 * @return 0 当str2和str1的尾部相同
 * @return 大于0的值 当str1的尾部大于str2时
 * @return 小于0的值 当str1的尾部小于于str2时
*/
int32_t uStrTailCmp(const char *str1, const char *str2);

/**
 * @brief 比较两个字符串是否相等
 * @param str1 指向要比较的字符串的指针 1
 * @param str2 指向要比较的字符串的指针 2
 * @return TRUE 相等
 * @return FALSE 不相等
 */
bool_t uStrEqual(const char *str1, const char *str2);

/**
 * @brief 将元字符串收尾的空格和制表符去掉，即设置为0
 *
 * @param  s 需要进行处理的字符串
 *
 * @return 经过处理的字符串
 *
*/
char *uStrStripSpace(char *s);

/**
 * @brief 将元字符串收尾的空格、制表符、回车、换行符去掉，即设置为0
 *
 * @param  s 需要进行处理的字符串
 *
 * @return 经过处理的字符串
 *
*/
char *uStrStripCrlf(char *s);

/**
 * @brief 去掉以""为起始和结束的字符串中的""
 *
 * @param  s 需要进行处理的字符串
 *
 * @return 经过处理的字符串
 *
*/
char *uStrStripDoubleQoute(char *str);

/**
 * @brief 去掉以[]为起始和结束的字符串中的[]，!!!此函数直接修改str内容，确保str是可以写的
 * @param  str 需要进行处理的字符串
 * @return 经过处理的字符串
 */
char *uStrStripDoubleBrackets(char *str);

/**
 * @brief 去掉src的首尾标志位，!!!此函数直接修改str内容，确保str是可以写的
 * @param  src 需要进行处理的字符串
 * @param  headSign 起始标志
 * @param  tailSign 结束标志
 * @return 去掉首尾标志位后返回OK;不是以传入的标志位为起始和结束返回ERROR;
 */
status_t uStrStripHeadAndTailSign(char *src, char headSign, char tailSign);

/**
 * @brief  去掉 UTF-8 格式字符串末尾第一个被截断的字符，此函数直接修改 str 内容，确保 str 是可以写的
 * @param  str 需要进行处理的字符串
 * @return 字符串是否被处理
 */
bool_t uStrRemoveTruncatedUTF8Char(unsigned char* str);

/**
 * @brief 将源字符串拷贝到指定长度的目的buffer中，当源字符串的长度大于等于目的
          buffer的长度时，拷贝源字符串的前destLen-1个字符，否则全部拷贝
 *
 * @param  dest 目的buffer
 * @param  src 源字符串
 * @param  destLen 目的buffer的长度
 *
 * @return 返回实际拷贝到目的buffer中的元字符串的长度
 *
*/
int32_t uStrSafeCopy(char *dest, int32_t destLen, const char *src);

/**
 * @brief 将源字符串添加到dest所指字符串的结尾处，并覆盖dest所指字符串结尾的'\0'，从而实现字符串的连接
          当源字符串的长度大于等于dest剩余长度时, 拷贝源字符串的前destLen-strlen(dest)-1个字符，否则全部拷贝
 *
 * @param  dest 目的buffer
 * @param  src 源字符串
 * @param  destLen 目的buffer的长度
 *
 * @return 返回目的buffer的地址
 *
*/
char *uStrSafeCat(char *dest, int32_t destLen, const char *src);

/**
 * @brief 将指定长度的源字符串拷贝到指定长度的目的buffer中，当copyLen大于等于目
          的buffer的长度时，拷贝源字符串的前destLen-1个字符，否则全部拷贝
 *
 * @param  dest 目的buffer
 * @param  src 源字符串
 * @param  copyLen 需要拷贝的源字符串的长度
 * @param  destLen 目的buffer的长度
 *
 * @return 返回目的buffer的地址
 *
*/
char *uStrnSafeCopy(char *dest, uint32_t destSize, const char *src, uint32_t copyLen);

/**
 * @brief 检验一个字符串是否完全由字符和数字组成
 *
 * @param  string 需要检验的源字符串
 *
 * @return TRUE 是由字母和数字组成
 * @return FALSE 除了字母和数字之外，还有其它字符，或者源字符串为空，或者长度为0
*/
bool_t uStrIsAlphaDigit(char * string);

/**
 * @brief 检验一个字符串是否完全由数字组成
 *
 * @param  string 需要检验的源字符串
 *
 * @return TRUE 是由数字组成
 * @return FALSE 除了数字之外，还有其它字符，或者源字符串为空，或者长度为0
*/
bool_t uStrIsDigit(char * string);


/**
 * @brief 查找一个字符中是否包含特定的字符串(不区分大小写)
 *
 * @param  s     需要遍历的源字符串
 * @param  find  需要查找的字符串
 *
 * @return NULL 未找到, 否则返回需要查找的字符串的在源字符串中的起始地址
 *
*/
char *uStrCaseStr(const char *s, const char *find);

/**
 * @brief 将字符串中的小写字母转换为大写字母
 * @param  word 需要转换的字符串
 * @return 无
 */
void uStrToUpper(char *word);

/**
 * @brief 将字符串中的大写字母转换为小写字母
 * @param word 需要转换的字符串
 * @param void
 */
void uStrToLower(char *word);

/**
 * @brief 根据指定分隔符，解析字符串到目的数组中
 * @param  string 需要解析的字符串
 * @param  stringList 存放解析出来的字符串的数据
 * @param  arrayNumber 数据元素数量的最大值
 * @param  length 每个数组元素的空间大小，即每个解析出来的字符串的最大长度
 * @param  splitChar 指定的分隔符
 * @return 无
 */
int32_t uStrListGet(const char *string, char *stringList, int32_t arrayNumber, int32_t length, char splitChar);

/**
 * @brief 将字符串中的对应的关键字用特定的值替换掉,关键字区分大小写
 * @param  src  存储关键字，同时也是用于存储替换后信息的字符指针
 * @param  size 参数src的存储大小
 * @param  key  要替换的关键字
 * @param  value 替换关键字的信息
 * @return 无
 */
void uStrReplaceKey(char *src, int32_t size, const char *key, const char *value);

/**
 * @brief 将字符串中的对应的关键字用特定的值替换掉,关键字不区分大小写
 * @param  src  存储关键字，同时也是用于存储替换后信息的字符指针
 * @param  size 参数src的存储大小
 * @param  key  要替换的关键字
 * @param  value 替换关键字的信息
 * @return 无
 */
void uStrCaseReplaceKey(char *src, int32_t size, const char *key, const char *value);

/**
 * @brief 查找字符串是否全部由指定字符c组成
 *
 * @param  str 需要遍历的字符串 
 * @param  c  需要查找的字符
 *
 * @return TRUE 全部由字符c组成
 */
bool_t uStrAllChr(const char *str, char c);

/**
 * @brief 将字符串转换为数字,且对其合法性进行判断。
 * @param  src     需要转换的字符串指针
 * @param  backNum 返回的数字
 * @param  scale   所要转换的进制
 * @return OK/ERROR
 */
status_t uStrTol(const char *str,long *backNum,scale_e scale);

/**
 * @brief 将字组成xml文件的buf中的特殊字符替换(&、<、"、'),当type为FALSE,只替换(&、<)
 * @param  columnValue 需要遍历的字符串 
 * @param  size 字符串大小
 * @param  type 是否需要替换xml文件规定的非法字符之外的特殊字符
 */
void uStrReplaceXml(char *columnValue, int32_t size, bool_t type);

/**
 * @brief 将带有前缀标记的加密字符串密码去掉前缀并解密
 * @param  password 带前缀的加密密码 
 * @param  dePassword 明文密码
 * @param  len dePassword的buf大小
 * @return 解密后dePassword长度
 */
 int32_t uStrPwdBase64Decode(char *password, char *dePassword, int32_t len);

/**
 * @brief 当*buf为空,将data中数据拷贝到动态内存里,然后返回动态内存地址.
 * @    若*buf不为空,则要求必须是一个动态内存地址,根据strlen(*buf)+len的大小,
 * @    去realloc一个新的动态内存,然后把data的数据追加到*buf中
 * @param  **buf 一个动态内存地址的地址 或 一个保存NULL的地址
 * @param  size 允许动态申请的最大空间
 * @param  data 源数据
 * @param  len 准备拷贝的长度
 * @return 成功返回 动态内存地址, 失败返回 NULL
 */
 char *uStrDynamicSafeNCat(char **buf, int32_t size, const char *data, int32_t len);

/**
 * @brief uStrUrlEncode 对字符串URL转义
 *
 * @param str 需要遍历的字符串
 * @param size 字符串大小
 * @param isValue 是不是对参数的替换值进行的转义
 * @return: OK/ERROR
 */
status_t uStrUrlEncode(char* str, int32_t size, bool_t isValue);

/**
 * @brief 检查元字符串是否以bom格式头开始，是则去掉bom，否则返回原字符串 (目前只支持UTF-8)
 *
 * @param  s 需要进行处理的字符串
 *
 * @return 经过处理的字符串
 *
*/
char *uStrBomCheckAndDelete(char *s);

/**
 * @brief 从源字符串中获取ip和port,源字符串ipv4的格式是点分十进制,ipv6的格式是冒分十六进制、0位压缩或者内嵌IPv4地址;
 *         有端口时表示为ipv4:port和[ipv6]:port
 * @param src 字符串源地址
 * @param destIp 获取到的ip字符串地址
 * @param destsize destIp这个buffer的最大长度
 * @param destPort 获取到的端口地址,若字符串中没有端口时认为端口为0
 * @return 成功OK，失败ERROR
 */
status_t uStrGetIpAndPort(const char *src, char *destIp, int32_t destSize, uint16_t *destPort);

/**
 * @ brief 检查字符串列表中是否包含关键字
 *   比如strList为"1,12, 45 ,3",key为"45",分隔符为','.
 *   严格匹配的情况下，虽然有相同字符串"45"，但是前后有空格，结果为FALSE；非严格匹配会忽略前后空格，结果为TRUE
 * @ param strList 字符串列表
 * @ param key 关键字
 * @ param splitChar 分隔符
 * @ param strictMatch 在strList中，需不需要对分隔符前后的空格匹配，TRUE是需要匹配空格，FALSE是忽略前后空格。
 * @ return 包含返回TRUE，不包含返回FALSE
 */
bool_t uStrListMatchKey(char *strList, char *key, char splitChar, bool_t strictMatch);

/**
 * @brief 对源字符串进行url解码;
 * @param src 源字符串
 * @return 无
 */
void uStrUrlDecode(char *str);

/**
 * @brief 分解字符串
 * @param string 待分解字符串
 * @param delim 分隔符字符串
 * @return 分解后的字符串list
 */
ulist_t *uStrSep(const char *string, const char *delim);

/**
 * @brief 分解字符串
 * @param string 待分解字符串
 * @param delim 分隔符字符串
 * @param ignoreEmpt 是否忽略NULL添加到list
 * @return 分解后的字符串list
 */
ulist_t *uStrSepIgnoreEmpty(const char *string, const char *delim, bool_t ignoreEmpt);

/**
 * @brief 检查字符串是否是合法的ip地址或者域名形式;
 * @param str 域名字符串
 * @return TRUE/FALSE
 */
bool_t uStrIsValidIPOrDomain(const char *str);

/**
 * @brief 将源字符指定长度catLen串添加到dest所指字符串的结尾处，并覆盖dest所指字符串结尾的'\0'，从而实现字符串的连接
          当catLen大于等于dest剩余长度时, 拷贝源字符串的前destLen-catLen-1个字符，否则全部拷贝
 *
 * @param  dest 目的buffer
 * @param  src 源字符串
 * @param  destLen 目的buffer的长度
 * @param  catLen 拼接长度
 *
 * @return 返回目的buffer的地址
 *
*/
char *uStrnSafeCat(char *dest, int32_t destLen, const char *src, int32_t catLen);

/**
 * @brief 解析文件的文件名和文件后缀
 * @param fullName 要解析的源字符串
 * @param fileName 存放解析好的文件名
 * @param fileNameLen 文件名的大小
 * @param fileSuffix 存放解析好的文件后缀
 * @param fileSuffixLen 文件后缀的大小
 */
void uStrParseFileName(const char *fullName, char *fileName, int32_t fileNameLen, char *fileSuffix, int32_t fileSuffixLen);

/**
 * @brief //以rfc3986标准转义url
 * 
 * @param str 源url
 * @param size 源url大小
 * @return status_t ERROR/OK
 */
status_t uStrUrlEncodeWithRfc(char* urlStr, int32_t size);

/**
 * @brief 传入url各个部分去单独转义
 * 
 * @param part url具体部分
 * @param partString 转义url内容
 * @param size 转义内容大小
 */
void uStrUrlEncodeComponent(urlComponent_e component, char *value, char *dst, int32_t size);

/**
 * @brief 将传入的urlStr解析的组成部分的结果放到urlParseRes中,需要使用时释放urlParseRes
 * 
 * @param urlStr   传入的需要解析的url
 * @param size  url大小
 * @param urlParse 缓存解析的组成部分的结果
 * @return status_t ERROR/OK
 */
status_t uStrUrlParse(char *urlStr , uStrUrlPara_t **urlParse);

/**
 * @brief 对url解析的结果进行内存释放
 * 
 * @param urlParseRes 需要释放的目标
 */
void uStrUrlParaFree(uStrUrlPara_t *urlParse);

/**
 * @brief 根据urlParseRes拼接成一个url
 * 
 * @param urlParseRes 经过uStrUrlParse得到的uStrUrlPara_t结构
 * @param url 目标url
 * @param size 目标url大小
 * @return status_t OK/ERROR
 */
status_t uStrUrlParaToStr(uStrUrlPara_t *urlParseRes, char *url, int32_t size);

/**
 * @brief 释放uStrKeyValue_t指针
 */
void uStrKeyValueFree(uStrKeyValue_t *para);

/**
 * @brief 根据分隔符分隔字符串，将分隔符左右两边的字符串返回，返回的字符串会将首尾的空格、换行、指标符去除
 * 
 * @param src 源字符串
 * @param Separator 分隔符
 * @return uStrKeyValue_t 结构体指针，动态内存自行释放
 */
uStrKeyValue_t *uStrKeyValueParse(const char *src, const char *separator);

/**
 * @brief 字符串转换浮点数
 *
 * @param src 源字符串
 * @param result 转换后浮点数结果
 * @return OK/ERROR
 */
status_t uStrToDouble(char *str, double *result);

/**
 * @brief 将 UTF-8 字符转换为Unicode编码表示
 *
 * 该函数接受一个 UTF-8 编码的字符，并将其转换为 Unicode 编码表示
 * 转换后的 Unicode 编码以字符串形式存储在输出参数 unicode 中
 *
 * @param utf8 输入的 UTF-8 编码字符
 * @param unicode 输出的 Unicode 编码字符串，格式为 "XXXX"，不包含前缀 "\u"
 * @param uniBufSize unicode 的大小，不能少于 6 个字节
 * @return bool_t 返回是否转换成功
 */
bool_t uStrUtf8ToUnicode(const unsigned char *utf8, char *unicode, size_t uniBufSize);

/**
 * @brief 计算 UTF-8 字符的字节长度
 *
 * 该函数接受一个 UTF-8 编码的字符，并返回该字符在 UTF-8 编码中的字节长度
 *
 * @param utf8 输入的 UTF-8 编码字符
 * @return int32_t 返回 UTF-8 字符的字节长度，如果出错返回 -1
 */
int32_t uStrUtf8CharLength(const unsigned char *utf8);

/**
 * @brief 将哈希值转换为十六进制字符串表示。hexStrSize 至少为 hashSize*2 + 1
 *
 * @param hash 指向包含哈希值的无符号字符数组的指针
 * @param hashSize 哈希值数组的大小
 * @param hexStr 指向用于存储十六进制字符串的字符数组的指针
 * @param hexStrSize 十六进制字符串数组的大小
 * @return OK / ERROR
 */
status_t uStrHashToHex(const unsigned char *hash, size_t hashSize, char *hexStr, size_t hexStrSize);

/**
 * @brief 将 UTF-8 编码的字符串转换为大写形式
 *
 * @param input 输入字符串，UTF-8 编码。
 * @param output 输出字符串缓冲区，用于存储转换后的字符串，UTF-8 编码
 * @param outputSize 输出字符串缓冲区的大小
 * @return OK / ERROR
 */
status_t uStrToUppercase(const char *input, char *output, size_t outputSize);

/**
 * @brief 将 UTF-8 编码的字符串转换为小写形式
 *
 * @param input 输入字符串，UTF-8 编码
 * @param output 输出字符串缓冲区，用于存储转换后的字符串，UTF-8 编码
 * @param outputSize 输出字符串缓冲区的大小
 * @return OK / ERROR
 */
status_t uStrToLowercase(const char *input, char *output, size_t outputSize);

#ifdef __cplusplus
}
#endif

#endif
