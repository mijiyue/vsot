/**
 *@file pfmContactConfig.h
 *@brief pfm Contact 子模块配置相关的处理
 *@author diablo
 *@date 2015-11-20
 */

#ifndef __PFM_CONTACT_CONFIG_H__
#define __PFM_CONTACT_CONFIG_H__

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"

#ifdef	__cplusplus
extern "C" {
#endif

#define NET_PHONEBOOK_NUMBER_MAX            10 /* 网络电话本最大数量 */
#define NET_PHONEBOOK_NUMBER_DEFAULT        4

typedef enum
{
    XML_PHONEBOOK_TYPE_FIRST = 0,
    XML_PHONEBOOK_TYPE_NORMAL = XML_PHONEBOOK_TYPE_FIRST,  /* 标准xml格式电话本 */
    XML_PHONEBOOK_TYPE_HW,       /* 华为企业通讯录；xml格式（有独特的url格式和联系人属性字段） */

    XML_PHONEBOOK_TYPE_LAST = XML_PHONEBOOK_TYPE_HW, 
}xmlPhonebookType_e;

typedef struct{
    char *phoneBookName;
    char *url;
    char *userName;
    char passwd[PHONEBOOK_ITEM_MIN_LEN];
    int32_t sipLine;        /**<the line used to call,1,2,3...*/
    int32_t bindLine;       /*查询线路。如果该配置线路未查询到将匹配所有设置为AUTO的线路*/
    xmlPhonebookType_e type;           /*电话本类型。0---标准XML电话本，默认值; 1---华为企业通讯录    */
    char *displayAttr;  /* 用户自定义的显示联系人信息的属性集合；空格分隔，例如: name mobile address */
}netPhoneBook_t;

#define XML_NET_PHONEBOOK_NAME  "xmlPBook"
#define XML_NET_PHONEBOOK_NAME1 "xmlPBook1"
#define XML_NET_PHONEBOOK_NAME2 "xmlPBook2"
#define XML_NET_PHONEBOOK_NAME3 "xmlPBook3"
#define XML_NET_PHONEBOOK_NAME4 "xmlPBook4"
#define XML_NET_PHONEBOOK_NAME5 "xmlPBook5"
#define XML_NET_PHONEBOOK_NAME6 "xmlPBook6"
#define XML_NET_PHONEBOOK_NAME7 "xmlPBook7"
#define XML_NET_PHONEBOOK_NAME8 "xmlPBook8"
#define XML_NET_PHONEBOOK_NAME9 "xmlPBook9"
#define XML_NET_PHONEBOOK_NAMEx "xmlPBookx"

#define LDAP_NET_PHONEBOOK_NAME  "ldapPBook"
#define LDAP_NET_PHONEBOOK_NAME1 "ldapPBook1"
#define LDAP_NET_PHONEBOOK_NAME2 "ldapPBook2"
#define LDAP_NET_PHONEBOOK_NAME3 "ldapPBook3"
#define LDAP_NET_PHONEBOOK_NAME4 "ldapPBook4"
#define LDAP_NET_PHONEBOOK_NAME5 "ldapPBook5"
#define LDAP_NET_PHONEBOOK_NAME6 "ldapPBook6"
#define LDAP_NET_PHONEBOOK_NAME7 "ldapPBook7"
#define LDAP_NET_PHONEBOOK_NAME8 "ldapPBook8"
#define LDAP_NET_PHONEBOOK_NAME9 "ldapPBook9"
#define LDAP_NET_PHONEBOOK_NAMEx "ldapPBookx"

#define LDAP_NET_PHONEBOOK_SEARCH_NAME1 LDAP_NET_PHONEBOOK_NAME1"Search"
#define LDAP_NET_PHONEBOOK_SEARCH_NAME2 LDAP_NET_PHONEBOOK_NAME2"Search"
#define LDAP_NET_PHONEBOOK_SEARCH_NAME3 LDAP_NET_PHONEBOOK_NAME3"Search"
#define LDAP_NET_PHONEBOOK_SEARCH_NAME4 LDAP_NET_PHONEBOOK_NAME4"Search"
#define LDAP_NET_PHONEBOOK_SEARCH_NAME5 LDAP_NET_PHONEBOOK_NAME5"Search"
#define LDAP_NET_PHONEBOOK_SEARCH_NAME6 LDAP_NET_PHONEBOOK_NAME6"Search"
#define LDAP_NET_PHONEBOOK_SEARCH_NAME7 LDAP_NET_PHONEBOOK_NAME7"Search"
#define LDAP_NET_PHONEBOOK_SEARCH_NAME8 LDAP_NET_PHONEBOOK_NAME8"Search"
#define LDAP_NET_PHONEBOOK_SEARCH_NAME9 LDAP_NET_PHONEBOOK_NAME9"Search"
#define LDAP_NET_PHONEBOOK_SEARCH_NAMEx LDAP_NET_PHONEBOOK_NAMEx"Search"

#define BLUETOOTH_NET_PHONEBOOK_NAME "blueToothPBook.vcf"

typedef enum {
    LDAP_AUTH_NONE,         /* anonymouse */
    LDAP_AUTH_DIGEST_MD5,   /* digest */
    LDAP_AUTH_CRAM_MD5,     /* cram */
    LDAP_AUTH_SIMPLE,       /* simple*/
    LDAP_AUTH_MAX
}ldapAuthenticate_e;

typedef enum {
    LDAP_DISPLAY_TYPE_SEARCH,
    LDAP_DISPLAY_TYPE_LIST,

    LDAP_DISPLAY_TYPE_MAX
}ldapDisplayType_e;

typedef enum {
    LDAP_SERVER_TYPE_DEFAULT,
    LDAP_SERVER_TYPE_S9000EMU,

    LDAP_SERVER_TYPE_MAX
}ldapServerType_e;

typedef enum {
    LDAP_SEARCH_TYPE_GLOBAL,            //在name和number的域中搜索
    LDAP_SEARCH_TYPE_INTELLIGENT,       //智能搜索,输入数字时，只在number过滤条件中搜索；输入字母时，只在name过滤条件中搜索

    LDAP_SEARCH_TYPE_MAX
}ldapSearchType_e;

/* ldap default */
#ifndef LDAP_DEFAULT_PORT
#define LDAP_DEFAULT_PORT               (389)
#endif
#define LDAP_DEFAULT_VER                (3)
#define LDAP_DEFAULT_NAME               "cn sn ou" /* cn */
#define LDAP_DEFAULT_TEL_ATTR           "telephoneNumber"
#define LDAP_DEFAULT_MOBILE_ATTR        "mobile"
#define LDAP_DEFAULT_OTHER_ATTR         "other"
#define LDAP_DEFAULT_SORT_ATTR          "cn"
#define LDAP_DEFAULT_DISPLAY_NAME       "cn"
#define LDAP_DEFAULT_IMAGE_ATTR         "thumbnailPhoto"

typedef struct
{
    /*----General config----*/

    char *title;
    char *server;
    int32_t  port;
    char *base;
    int32_t  useSSL;            /* 0:not use, 1:ldaps, 2:start tls */
    int32_t  Anonymous;         /* discarded, because it is same as attribute authenticate(LDAP_AUTH_NONE) */
    ldapAuthenticate_e  authenticate; /**< ldapAuthenticate_e */
    char *username;
    char password[PHONEBOOK_ITEM_MIN_LEN];  
    ldapDisplayType_e displayType;           /*0:search,1:list*/
    ldapServerType_e serverType;           /*0:common,1:S9000EMU*/
    ldapSearchType_e searchType;           /*0:在name和number的域中搜索        1:智能搜索,输入数字时，只在number过滤条件中搜索；输入字母时，只在name过滤条件中搜索*/
    
    /*configuration of C-serials，not used in D-serials*/
    int32_t version;           /*D-serials: default is version3*/
    int32_t callLine;          /*D-serials: can be selected when calling*/
    int32_t bindLine;          /*查询线路。如果该配置线路未查询到将匹配所有设置为AUTO的线路*/
    int32_t enableSerch;       /*D-serials: default is enabled, incoming call search*/
    int32_t enableOutgoingSearch;   /* outgoing call search */
    int32_t sizeLimit;      /* the number limit of search result */
    
    /*----search config----*/    
    char *telAttr;
    char *mobileAttr;
    char *otherAttr;
    char *nameAttr;
    char *displayname;
    char *sortAttr;
    char *imageAttr;
    char *displayAttr;

    /* search filter */
    char *numberFilter;
    char *nameFilter;
}ldapPhoneBook_t;


status_t setXmlNetPhoneBookNum(int32_t num);
int32_t getXmlNetPhoneBookNum();

status_t setLdapPhoneBookNum(int32_t num);
int32_t getLdapNetPhoneBookNum();

status_t getXmlNetPhoneBookInfo(const char *netPhoneBookName, netPhoneBook_t *info);
void xmlNetPhoneBookInfoFree(netPhoneBook_t *info);
status_t getLdapPhoneBookInfo(const char *netPhoneBookName, ldapPhoneBook_t *info);
void ldapPhoneBookInfoFree(ldapPhoneBook_t *info);

status_t contactRegistryToConfigModule();
status_t contactUnregistryFromConfigModule();

/* 获取蓝牙电话本名称 */
status_t getBlueboothPhoneBookName(char *pBookName, int32_t bufLen);

/* 注册蓝牙电话本名称 */
status_t blueboothPhoneBookRegistry(char *pBookName);

/**
 * @brief 判断启用ldap查询的配置项是否开启
 * @param void
 * @return TRUE/FALSE
 */
bool_t pfmContactConfigGetLdapIncomingSearchEnable();

/**
 * @brief 判断是否有允许去电查询的ldap
 * @param void
 * @return TRUE/FALSE
 */
bool_t pfmContactConfigGetLdapOutgoingSearchEnable();

/**
 * @brief 获取网络联系人支持的最大条数
 * @param void
 * @return 最大条数
 */
int32_t netContactNumsSupportGet();

void pfmContactModuleSemInit(void);
void pfmContactModuleSemUninit(void);

#ifdef	__cplusplus
}
#endif

#endif /* __CONTACT_CONFIG_H__ */
