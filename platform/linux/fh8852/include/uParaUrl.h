/**
 * @file  uParaUrl.h
 *
 * @brief 定义URL规范下参数添加获取的基本操作函数
 *
 * @author Carl
 */

#ifndef  _U_PARA_H
#define  _U_PARA_H

#include "coreBaseTypes.h"
#include "ulist.h"


#ifdef __cplusplus
extern "C" {
#endif  

typedef struct{
    char *urlScheme;    /* protocol: http/ftp/tftp/https */
    char *urlHost;      /* ip address/domain */
    char *urlAddress;   /* path: file path, for example http://ip:port/urlAddress */
    char *urlUserName; 
    char *urlUserpasswd;
    char *urlExtra;
    int  urlPort;       /* port: 0 if not exist */
}urlPara_t;

typedef struct{
    char *name;
    char *value;
}urlParaQuery_t;


/**
 * @brief: 初始化函数
 *        
 * @return 返回初始化链表地址
 *
*/
ulist_t*  uParaUrlInit();


/**
 * @brief: 获取URL规范下生成的字符串
 *
 * @para： list  封装数据的地址
 *        
 * @return 返回生成的字符串首地址
 *
*/    
char *uParaUrlStringPtrCreate(ulist_t *list);


/**
 * @brief: 获取URL规范下生成的带有制定分隔符的字符串
 *
 * @para： list  封装数据的地址
 *         ch    分隔符
 *        
 * @return 返回生成的字符串首地址
 *
*/   
char* uParaUrlStringPtrCreateUnencoded(ulist_t *list, char ch);


/**
 * @brief: 解析字符串获取参数的Int值
 *
 * @para：src   源字符串
 *        name  参数名称
 *        des   缺省返回值
 *
 * @return 解析成功则返回正确的值，否则返回des
 *
*/
int32_t uParaUrlGetInt(const char *src, const char *name, int32_t des);

/**
 * @brief: 解析字符串获取参数的Long值
 *
 * @para：src   源字符串
 *        name  参数名称
 *        des   缺省返回值
 *
 * @return 解析成功则返回正确的值，否则返回des
 *
*/
int64_t uParaUrlGetLong(const char *src, const char *name, int64_t des);

/**
 * @brief: 解析字符串获取参数的String值
 *
 * @para：src   源字符串
 *        name  参数名称
 *        des   缺省返回值
 *
 * @return 解析成功则返回正确的值，否则返回des
 *
*/
char* uParaUrlGetString(const char *src, const char *name, const char* des);

/**
 * @brief: 解析字符串获取参数的Bool值
 *
 * @para：src   源字符串
 *        name  参数名称
 *        des   缺省返回值
 *
 * @return 解析成功则返回正确的值，否则返回des
 *
*/
bool_t uParaUrlGetBool(const char *src, const char *name, bool_t des);

/**
 * @brief: 添加bool型参数
 *
 * @para：  list  	   待添加的链表
 *			paraName   参数名称
 *          paraValue  参数值
 *
 * @return 添加成功返回OK，否则返回ERROR
 *
*/
status_t uParaUrlAddBool(ulist_t *list,const char *paraName, bool_t paraValue);

/**
 * @brief: 解析未编码字符串获取参数的Int值
 *
 * @para：src   源字符串
 *        name  参数名称
 *        des   缺省返回值
 *        ch    分隔符
 * @return 解析成功则返回正确的值，否则返回des
 *
*/

int32_t uParaUrlGetIntUnencoded(const char *src, const char *name, int32_t des, char ch);

/**
 * @brief: 解析未编码字符串获取参数的Long值
 *
 * @para：src   源字符串
 *        name  参数名称
 *        des   缺省返回值
 *        ch    分隔符
 * @return 解析成功则返回正确的值，否则返回des
 *
*/
int64_t uParaUrlGetLongUnencoded(const char *src, const char *name, int64_t des, char ch);

/**
 * @brief: 解析未编码字符串获取参数的String值
 *
 * @para：src   源字符串
 *        name  参数名称
 *        des   缺省返回值
 *        ch    分隔符
 * @return 解析成功则返回正确的值，否则返回des
 *
*/
char* uParaUrlGetStringUnencoded(const char *src, const char *name, const char* des, char ch);

/**
 * @brief: 解析字符串获取参数的Bool值
 *
 * @para：src   源字符串
 *        name  参数名称
 *        des   缺省返回值
 *        ch    分隔符
 * @return 解析成功则返回正确的值，否则返回des
 *
*/
bool_t uParaUrlGetBoolUnencoded(const char *src, const char *name, bool_t des, char ch);

/**
 * @brief: 添加Int型参数
 *
 * @para：  list  	   待添加的链表
 *			paraName   参数名称
 *          paraValue  参数值
 *
 * @return 添加成功返回OK，否则返回ERROR
 *
*/
status_t uParaUrlAddInt(ulist_t *list, const char *paraName, int32_t paraValue);

/**
 * @brief: 添加字符串型参数
 *
 * @para：  list  	   待添加的链表
 *			paraName   参数名称
 *          paraValue  参数值
 *
 * @return 添加成功返回OK，否则返回ERROR
 *
*/
status_t uParaUrlAddString(ulist_t *list, const char *paraName,const char *paraValue);

/**
 * @brief: 添加long型参数
 *
 * @para：  list  	   待添加的链表
 *			paraName   参数名称
 *          paraValue  参数值
 *
 * @return 添加成功返回OK，否则返回ERROR
 *
*/
status_t uParaUrlAddLong(ulist_t *list, const char *paraName,int64_t paraValue);

/**
 * @brief: 添加无需编码bool型参数
 *
 * @para：  list  	   待添加的链表
 *			paraName   参数名称
 *          paraValue  参数值
 *
 * @return 添加成功返回OK，否则返回ERROR
 *
*/
status_t uParaUrlAddBoolUnencoded(ulist_t *list,const char *paraName,bool_t paraValue);

/**
 * @brief: 添加无需编码Int型参数
 *
 * @para：  list  	   待添加的链表
 *			paraName   参数名称
 *          paraValue  参数值
 *
 * @return 添加成功返回OK，否则返回ERROR
 *
*/
status_t uParaUrlAddIntUnencoded(ulist_t *list, const char *paraName, int32_t paraValue);

/**
 * @brief: 添加无需编码字符串型参数
 *
 * @para：  list  	   待添加的链表
 *			paraName   参数名称
 *          paraValue  参数值
 *
 * @return 添加成功返回OK，否则返回ERROR
 *
*/
status_t uParaUrlAddStringUnencoded(ulist_t *list, const char *paraName, const char *paraValue);

/**
 * @brief: 添加无需编码long型参数
 *
 * @para：  list  	   待添加的链表
 *			paraName   参数名称
 *          paraValue  参数值
 *
 * @return 添加成功返回OK，否则返回ERROR
 *
*/
status_t uParaUrlAddLongUnencoded(ulist_t *list, const char *paraName,int64_t paraValue);

/**
 * @brief: 释放当前数据结构
 *
 * @para： urlPara URL参数指针
 *
 * @return 无
 *
*/
void uParaUrlFree(urlPara_t *urlPara);

/**
 * @brief:  url路径合法性检测
 *
 * @para：  url  待检测的URL字符串
 *
 * @return  路径合法返回TRUE，否则返回FALSE
 *
*/
bool_t uParaUrlCheck(const char *url);

/**
 * @brief:  url解析函数
 *
 * @para：  url  待解析的URL字符串
 *          urlPara 存放URL参数的指针
 * @return  解析成功则返回TRUE，否则返回FALSE
 *
*/
bool_t uParaUrlParse(const char *url, urlPara_t **urlPara);

/**
 * @brief:  url拼接
 *
 * @para：  urlPara  待拼接的URL参数的指针
 *          url 存放由urlPara拼接后的字符串
 *          urlLen url的大小 
 * @return  拼接成功则返回TRUE，否则返回FALSE
 *
*/
status_t uParaUrlCompose(urlPara_t *urlPara, char *url, int32_t urlLen);


/**
 * @brief:  url查询语句解析
 *
 * @para：  src 待解析的查询语句
 *
 * @return  解析出来的链表
 *
*/
ulist_t *uParaUrlQuery(const char *src);

/**
 * @brief:  销毁解析出的查询语句链表
 *
 * @para：  queryList 需要销毁的链表
 *
 * @return  无
 *
*/
void uParaUrlQueryListDestroy(ulist_t *queryList);

/**
 * @brief:  从uParaUrlQuery解析出的链表中提取指定name对应的参数值
 *
 * @para：  queryList 存放query参数的链表
 *          name 参数名
 *          value 存放参数值的buff
 *          length value大小
 *
 * @return  OK/ERROR
 *
*/
status_t uParaQueryValueGet(ulist_t *queryList, const char *name, char *value, int32_t length);

void uParaUrlUnInit(ulist_t *list);

void uParaUrlDelete(ulist_t *list);

/**
 * @brief 检查字符串是否为一个合法的域名
 * 
 * @param host 匹配内容
 * @return bool_t 
 */
bool_t uParaUrlDomainCheck(const char *host);

#ifdef __cplusplus
}
#endif

#endif
