/**
 *@file cttParseApi.h
 *@brief 提供XML,CSV,VCF等contact的各种文件格式的解析和生成
 *@author diablo
 *@date 2015-10-22
 */

#ifndef __CTT_PARSE_API_H__
#define __CTT_PARSE_API_H__

#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "mtHttp.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif


#define CSV_PBOOK_GROUPS_SPLIT ';'
#define XML_CTT_GROUPS_SPLIT   ';'

typedef enum {
    CTT_DATA_CSV,
    CTT_DATA_VCF,
    CTT_DATA_XML
}cttDataType_e;

/**
 *@brief 通话名单类型
 */
typedef enum {
    CTT_BLACKLIST,
    CTT_WHITELIST,
    CTT_CALLBARRING,
    CTT_CALL_LIST_INVALID,
}cttCallListType_e;

/**
 *@brief 通话名单添加数据库结果
 */
typedef enum
{
    CALLLIST_ADD_SUCCESS = 0,
    CALLLIST_ADD_ERROR = -1,
    CALLLIST_FULL = -2,
}cttCallListAddResult_e;

typedef enum {
    CTT_INVALID,
    CTT_TITLE,
    CTT_PROMPT,
    CTT_MENUITEM,
    CTT_DIRECTORYENTRY,
    CTT_XMLHEADINFO,
    CTT_MAX
}cttXmlMember_e;

/**
 *@brief 存储字段名和对应字段值
 */
typedef struct
{
    char *name; /**< 字段名 */
    char *value; /**< 字段值 */
}cttCustomAttr_t;

/**
 *存储单个联系人信息
 */
typedef struct
{
    cttXmlMember_e type;
    
    union {
        char *title;
        char *prompt;
        struct menuItem_t {
            char *name;
            char *url;
            char *imageId;                /* 头像唯一标识ID */
            ulist_t *customAttrList;    /* 成员为cttCustomAttr_t * */
        }menuItem;
        
        struct directoryEntry_t {
            char *innerName; /*readable for program, use for searching phonebook. if the name string is assic code, innerName == name; else it is a kind of abstraction of name string*/
            char *name;   /*readable for user*/
            char *number;  /* 显示为办公默认号码 */
            char *numberLine;
            char *mobile;   /* 手机 */
            char *mobileLine;
            char *other;      /* 其它 */
            char *otherLine;
            char *groups;     /* 属于某个组,用; 来隔离 最多属于10  个组; 80  不够用，改成200 。2011-12-10 */
            char *ring;
            char *imageId;                /* 头像唯一标识ID */
            ulist_t *customAttrList;    /* 成员为cttCustomAttr_t * */
        }directoryEntry;

        struct xmlHeadInfo_t {
            char *retcode;
            char *retcontext;
            char *total;
            char *sum;
        }xmlHeadInfo;
    }data;
    
} cttXmlMember_t;

/**
 *存储单个vcf联系人信息
 */
typedef struct{
        char *name;   /*readable for user*/
        char *number;  /* 显示为办公默认号码 */
        char *cell;
        char *home;
        char *mobile;   /* 手机 */
        char *other;      /* 其它 */
        char *tel1;
        char *tel2;
        char *tel3;
        char *groups;     /* 属于某个组,用; 来隔离 最多属于10  个组; 80  不够用，改成200 。2011-12-10 */
        char *ring;
}cttVcfInfo_t;

/**
 *存储单个csv联系人信息
 */
typedef struct{
        char *name;   /*readable for user*/
        char *number;  /* 显示为办公默认号码 */
        char *mobile;   /* 手机 */
        char *other;      /* 其它 */
        char *groups;     /* 属于某个组,用; 来隔离 最多属于10  个组; 80  不够用，改成200 。2011-12-10 */
        char *ring;
}cttCsvInfo_t;

/**
 *存储华为通讯录鉴权信息
 */
typedef struct
{
    char *appid;   /* 服务id(鉴权时返回) */
    char *tag;     /* 第三方服务鉴权密码(鉴权时返回) */
    char *user;     /* 有效(户名) */
    char *passwd;     /* 有效密码 */
}cttHwUserAuthInfo_t;

typedef struct
{
    bool_t exactSearch;     /* 是否精确查询 */
    char *value;            /* 查询时匹配的条件值 */
    int32_t limit;          /* 查询返回的结果最大数量 */
    int32_t offset;         /* 查询结果的起始偏移 */
}cttHwXmlSearchInfo_t;

/**
 *存储单个通话名单信息
 */
typedef struct
{
    cttCallListType_e type;
    
    char *number;
    char *line;
    char *whiteListType;
    
} cttCallListInfo_t;

/**
 *@brief 回调函数类型，每解析出一个联系人，调用此函数
 *@isAutoPro 标识此联系人是否是通过autoprovision下发的
 *@param contact 存储单个联系人信息的结构体指针
 *@param handle 应用需要处理的数据
 *return OK/ERROR
 */
typedef int (*cttXmlAddFullInfoPtr)(int32_t isAutoPro, cttXmlMember_t *contact, void *handle);

/**
 *@brief 从fd读取数据到buf
 *@param fd 文件描述符
 *@param buf 从fd中读出的数据放到此处
 *@param len 要读数据的大小
 *@return 读出的数据的大小，读取失败返回-1
 */
typedef int (*cttXmlReadPtr)(int fd, char *buf, int len);

typedef int (*cttCsvReadPtr)(int fd, char *buf, int len);

typedef int (*cttVcfReadPtr)(int fd, char *buf, int len);

/**
 *@brief 回调函数类型，每解析出一个联系人，调用此函数
 */
typedef int (*cttVcfAddFullInfoPtr)(int32_t isAutoPro, cttVcfInfo_t *contact, void *handle);

/**
 *@brief 回调函数类型，每解析出一个联系人，调用此函数
 */
typedef int (*cttCsvAddFullInfoPtr)(int32_t isAutoPro, cttCsvInfo_t *info);

/**
 * @brief 华为xml电话本数据转发回到函数，负责将指定长度的数据通过指定socket转发出去
 */
typedef void (*cttHwXmlDataRelayFuncPtr)(int32_t relaySocket, const char *data, int32_t len);

/**
 *@brief 回调函数类型，每解析出一个通话名单，调用此函数
 *@isAutoPro 是否是通过autoprovision下发的
 *@param callListInfo 存储单个通话名单信息的结构体指针
 *@param handle 应用需要处理的数据
 *return OK/ERROR
 */
typedef cttCallListAddResult_e (*cttCallListAddFullInfoPtr)(int32_t isAutoPro, cttCallListInfo_t *callListInfo);

/**
 *@brief 使用此函数从fd解析xml电话本内容
 *@param fd 文件描述符，此参数只由readData函数指针指向的函数调用
 *@param fileSize fd中数据长度
 *@param maxCttNums 最大联系人条数
 *@param isAutoPro 是否是autoProvision 升级的
 *@param digest 校验值
 *@param boundary xml数据可能存在特定数据标记
 *@param appHandle 应用自己的数据在addInfo时可能需要
 *@param readData 从fd中读数据的函数指针
 *@param addInfo 回调函数，每解析出一个联系人调用此函数
 *@param delContactCb 删除联系人回调
 *@return OK/ERROR
 */
status_t cttXmlParseFromFdWithDigest(int32_t *fd, int32_t fileSize, int32_t maxCttNums, int32_t isAutoPro, char *digest, char *boundary, void *appHandle, cttXmlReadPtr readData, cttXmlAddFullInfoPtr addInfo, FUNCPTR delContactCb);

/**
 *@brief 使用此函数从fd解析xml电话本内容
 *@param fd 文件描述符，此参数只由readData函数指针指向的函数调用
 *@param isAutoPro 是否是autoProvision 升级的
 *@param readData 从fd中读数据的函数指针
 *@param addInfo 回调函数，每解析出一个联系人调用此函数
 *@param appHandle 应用自己的数据在addInfo时可能需要
 *@param customAttrList xml电话本联系人自定义属性集合; 每个成员是一个char*数据，表示属性名称
 *@return OK/ERROR
 */
status_t cttXmlParse(int fd, char *boundary, cttXmlReadPtr readData, int32_t isAutoPro, 
    cttXmlAddFullInfoPtr addInfo, void *appHandle, ulist_t *customAttrList);
status_t cttXmlExactSearch(int fd, char *boundary, cttXmlReadPtr readData, int32_t isAutoPro, cttXmlAddFullInfoPtr addInfo, void *appHandle, char *number);

/**
 * @brief 解析内存中xml格式的数据
 * @param buf 保存要解析的数据
 * @param readLen buf中数据的长度
 * @param boundary web升级时boundary数据
 * @param isAutoPro 是否是autoProvision 升级的
 * @param addInfo 回调函数，每解析出一个联系人调用此函数
 * @param appHandle 应用自己的数据在addInfo时可能需要
 * @return 解析结果，OK/ERROR/CONTACT_FULL
 */
status_t cttXmlParseFromBuf(char *buf, int32_t readLen, char *boundary, int32_t isAutoPro, cttXmlAddFullInfoPtr addInfo, void *appHandle);

/**
 *@brief 从url解析xml文件
 *@param url 文件url
 *@param user 登录名，可为NULL
 *@param passwd 密码，可为NULL
 *@param addInfo 回调函数，每解析出一个联系人调用此函数
 *@param appHandle 应用自己的数据在addInfo时可能需要
 *@param customAttrList xml电话本联系人自定义属性集合; 每个成员是一个char*数据，表示属性名称
 *@return OK/ERROR
 */
status_t cttXmlParseFromUrl(const char *url, const char *user, const char *passwd, 
    cttXmlAddFullInfoPtr addInfo, void *appHandle, ulist_t *customAttrList);
status_t cttHwXmlParseFromUrl(const char *url, const char *user, const char *passwd, 
    cttXmlAddFullInfoPtr addInfo, void *appHandle, ulist_t *customAttrList, cttHwXmlSearchInfo_t *searchInfo, cttHwUserAuthInfo_t *authInfo);
status_t cttXmlPhoneBookSearch(const char *url, const char *user, const char *passwd, cttXmlAddFullInfoPtr seachResultCb, void *appHandle, char *number);

/**
 *@brief 使用此函数从fd解析Vcf电话本内容
 *@param fd 文件描述符
 *@param fileSize fd中数据长度
 *@param maxCttNums 最大联系人条数
 *@param isAutoPro 是否是autoProvision 升级的
 *@param digest 校验值
 *@param boundary 数据可能存在特定数据标记
 *@param appHandle 应用自己的数据在addInfo时可能需要
 *@param readData 从fd中读数据的函数指针
 *@param addInfo 回调函数，每解析出一个联系人调用此函数
 *@param delContactCb 删除联系人回调
 *@return OK/ERROR
 */
status_t cttVcfParseFromFdWithDigest(int32_t *fd, int32_t fileSize, int32_t maxCttNums, int32_t isAutoPro, char *digest, char *boundary, void *appHandle, cttVcfReadPtr readData, cttVcfAddFullInfoPtr addInfo, FUNCPTR delContactCb);

/**
 *@brief 使用此函数从fd解析Vcf电话本内容
 *@param fd 文件描述符
 *@param isAutoPro 是否是autoProvision 升级的
 *@param addInfo 回调函数，每解析出一个联系人调用此函数
 *@param appHandle 应用自己的数据在addInfo时可能需要
 *@return OK/ERROR
 */
status_t cttVcfParseFromFd(int32_t fd, int32_t isAutoPro, cttVcfAddFullInfoPtr addInfo, void *appHandle);

/**
 * @brief 解析内存中Vcf格式电话本内容
 * @param buf 要解析的数据
 * @param bufLen buf中数据的长度
 * @param isAutoPro 是否是autoProvision 升级的
 * @param addInfo 回调函数，每解析出一个联系人调用此函数
 * @return 解析结果，OK/ERROR/CONTACT_FULL
 */
status_t cttCsvParseFromBuf(char *buf, int32_t bufLen, int32_t isAutoPro, cttCsvAddFullInfoPtr addInfo);

/**
 *@brief 使用此函数从fd解析Csv电话本内容
 *@param fd 文件描述符
 *@param fileSize fd中数据长度
 *@param maxCttNums 最大联系人条数
 *@param isAutoPro 是否是autoProvision 升级的
 *@param digest 校验值
 *@param boundary 数据可能存在特定数据标记
 *@param readData 从fd中读数据的函数指针
 *@param addInfo 回调函数，每解析出一个联系人调用此函数
 *@param delContactCb 删除联系人回调
 *@return OK/ERROR
 */
status_t cttCsvParseFromFdWithDigest(int32_t *fd, int32_t fileSize, int32_t maxCttNums, int32_t isAutoPro, char *digest, char *boundary, cttCsvReadPtr readData, cttCsvAddFullInfoPtr addInfo, FUNCPTR delContactCb);

/**
 *@brief 使用此函数从fd解析Csv电话本内容
 *@param fd 文件描述符
 *@param isAutoPro 是否是autoProvision 升级的
 *@param addInfo 回调函数，每解析出一个联系人调用此函数
 *@return OK/ERROR
 */
status_t cttCsvParseFromFd(int fd, int32_t isAutoPro, cttCsvAddFullInfoPtr addInfo);

/**
 * @brief 使用此函数内存中解析Csv电话本内容
 * @param buf 数据源
 * @param bufLen buf中要解析的数据长度
 * @param isAutoPro 是否是autoProvision 升级的
 * @param addInfo 回调函数，每解析出一个联系人调用此函数
 * @return 解析结果，OK/ERROR/CONTACT_FULL
 */
status_t cttCsvParseFromBuf(char *buf, int32_t bufLen, int32_t isAutoPro, cttCsvAddFullInfoPtr addInfo);

/**
 * @brief 按行读取数据
 * @param buf 数据源
 * @param readLine 读到的一行数据
 * @param maxSize readLine的大小，防止越界
 * @return 返回读取到的数据总长度，-1表示读取失败
 */
int32_t cttParseReadLineFromBuf(char *buf, char *readLine, int32_t maxsize);

/**
 *@brief 生成ctt CSV、VCF、XML格式的数据
 *@param data 数据写入地址
 *@param len 数据最大长度
 *@param fileType 生成数据的格式
 *@return 生成的数据的长度
 */
int32_t cttGetDataByType(int32_t sock, mtSendDataRequestCb cttSendDataCb, char *data, int32_t len, cttDataType_e type);

/**
 *@brief 自定义字段数据结构cttCustomAttr_t的释放接口
 */
void cttXmlCustomAttrDestroy(cttCustomAttr_t *customAttr);

/**
 *@brief 
 *@param url 文件url
 *@param user 登录名，可为NULL
 *@param passwd 密码，可为NULL
 *@param body 查询信息
 *@param avatar 存放头像信息
 *@return OK/ERROR
 */
status_t cttHwXmlAvatarParseFromUrl(const char *url, const char *user, const char *passwd, char *matchNumber,
    cttHwUserAuthInfo_t *authInfo, char **avatar);

#if 0
/**
 *@brief 判断字段attr是否已经存在于联系人的自定义字段customAttrList中
 */
bool_t isAttrInDirectoryCustomAttrList(char *attr, ulist_t *customAttrList);
#endif

/**
 *@brief 设置华为电话本请求服务器返回联系人的默认最大数量
 *@param max 服务器返回联系人的最大数量值
 *@return 无
 */
void cttHwXmlSetContactNumMax(int32_t max);

/**
 * @brief 从url获取xml电话本数据并直接转发
 * @param url xml电话本访问url
 * @param user 登录名，可为NULL
 * @param passwd 密码，可为NULL
 * @param searchInfo 查询联系人的过滤条件
 * @param authInfo 访问xml电话本url需携带的认证信息
 * @param relaySocket 转发xml数据的socket
 * @param relayCb 对数据进行转发的用户自定义回调函数
 * @return OK/ERROR
 */
status_t cttHwXmlRawDataRelay(const char *url, const char *user, const char *passwd, 
    cttHwXmlSearchInfo_t *searchInfo, cttHwUserAuthInfo_t *authInfo, int32_t relaySocket, cttHwXmlDataRelayFuncPtr relayCb);

/**
 *@brief 使用此函数从fd解析xml格式通话名单内容
 *@param fd 文件描述符，此参数只由readData函数指针指向的函数调用
 *@param fileSize fd中数据长度
 *@param maxCttNums 最大联系人条数
 *@param isAutoPro 是否是autoProvision 升级的
 *@param digest 校验值
 *@param boundary xml数据可能存在特定数据标记
 *@param appHandle 应用自己的数据在addInfo时可能需要
 *@param readData 从fd中读数据的函数指针
 *@param addInfo 回调函数，每解析出一个童话名单调用此函数
 *@param type 名单类型
 *@param delCallListCb 删除通话名单回调
 *@return OK/ERROR
 */
status_t cttXmlCallListParseFromFdWithDigest(int32_t *fd, int32_t fileSize, int32_t maxNums, int32_t isAutoPro, char *digest, 
    char *boundary, cttXmlReadPtr readData, cttCallListAddFullInfoPtr addInfo, cttCallListType_e type, FUNCPTR delCallListCb);

/**
 *@brief 使用此函数从fd解析csv格式通话名单内容
 *@param fd 文件描述符，此参数只由readData函数指针指向的函数调用
 *@param fileSize fd中数据长度
 *@param maxCttNums 最大联系人条数
 *@param isAutoPro 是否是autoProvision 升级的
 *@param digest 校验值
 *@param boundary xml数据可能存在特定数据标记
 *@param readData 从fd中读数据的函数指针
 *@param addInfo 回调函数，每解析出一个童话名单调用此函数
 *@param type 名单类型
 *@param delCallListCb 删除通话名单回调
 *@return OK/ERROR
 */
status_t cttCsvCallListParseFromFdWithDigest(int32_t *fd, int32_t fileSize, int32_t maxCttNums, int32_t isAutoPro, char *digest,
    char *boundary, cttCsvReadPtr readData, cttCallListAddFullInfoPtr addInfo, cttCallListType_e type, FUNCPTR delCallListCb);

/**
 *@brief 通话名单数据结构释放接口
 *@param callListInfo 通话名单信息数据结构
 *@return OK/ERROR
 */
status_t cttCallListFreeNode(cttCallListInfo_t *callListInfo);

/**
 *解析空格分隔的属性集合，保存成list形式;   例如: mobile telephone line > [0]mobile [1]telephone [2]line
 */
ulist_t *sdevNetPhoneBookAttrSetToAttrList(char *attrSet);

#ifdef __cplusplus
}
#endif


#endif /* __CTT_PARSE_API_H__ */
