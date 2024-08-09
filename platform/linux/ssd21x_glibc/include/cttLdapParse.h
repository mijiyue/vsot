/**
 *@file cttLdapParse.h
 *@brief 解析连接ldap服务器并解析ldapIF文件
 *@author diablo
 *@date 2015-11-20
 */

#ifndef __CTT_LDAP_PARSE_H__
#define __CTT_LDAP_PARSE_H__

#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include "pfmContactConfig.h"
#include "storageApi.h"
#include "ulist.h"
typedef enum {
    LDAP_INVALID,
    LDAP_TITLE,
    LDAP_MEMBER,
    LDAP_MAX
}cttLdapMember_e;

/**
 *存储单个联系人信息
 */
typedef struct
{
    cttLdapMember_e type;
    union {
        char title[PHONEBOOK_ITEM_MIN_LEN];
        struct member_t{
            char name[PHONEBOOK_ITEM_MIN_LEN];   /*readable for user*/
            char number[PHONEBOOK_ITEM_MIN_LEN];  /* 显示为办公默认号码 */
            char mobile[PHONEBOOK_ITEM_MIN_LEN];   /* 手机 */
            char other[PHONEBOOK_ITEM_MIN_LEN];      /* 其它 */
            char mail[PHONEBOOK_ITEM_MIN_LEN];
            char url[URL_LEN_MAX];
            char *imageId;                          /* 头像唯一标识ID */
            char route[PHONEBOOK_ITEM_MAX_LEN];
            ulist_t *customAttrList;    /* 成员为cttCustomAttr_t * */
        }member;
    }data;
} cttLdapMember_t;


#define LDAP_DN        "dn"
enum {
    ATTRI_NAME, // 0
    ATTRI_TELE, // 1
    ATTRI_MOBI, // 2
    ATTRI_HOME, // 3
    ATTRI_MAIL, // 4
    ATTRI_IMAGE, // 5
    ATTRI_CUSTOM, // 6
    
    MAX_ATTRI   // 7  /*支持7种属性，可以解析为name, telephoneNumber, mobile, other, mail, image, custom*/
}ldapAttr_e;


#define LDAP_DEFAULT_NAME           "cn sn ou"  /*cn*/
#define LDAP_DEFAULT_TELATTR        "telephoneNumber"     /*defualt: telephoneNumber*/
#define LDAP_DEFAULT_MOBILEATTR     "mobile"  /*default: mobile*/
#define LDAP_DEFAULT_OTHERATTR      "other"   /*defualt: other*/
#define LDAP_DEFAULT_MAILATTR       "mail"   /*defualt: mail*/
#define LDAP_DEFAULT_IMAGEATTR      "thumbnailPhoto"   /*defualt: mail*/
#define LDAP_DEFAULT_SORTATTR       "cn"   /* sort the results by attribute 'attr'*/
#define LDAP_DEFAULT_DISPLAY_NAME   "cn"
#define LDAP_DEFAULT_VERSION        3
#define LDAP_DEFAULT_LIMIT          50

struct ldapFd_t;
typedef struct ldapFd_t LDAP_FD;
/**
 *@brief 回调函数类型，每解析出一个联系人，调用此函数
 *@param contact 存储单个联系人信息的结构体指针
 *return OK/ERROR
 */
typedef int32_t (*cttLdapAddMemberInfoPtr)(cttLdapMember_t *ldapMember, void *param);

struct ldapFd_t{
    char *url;
    char *auth;
    int32_t useSsl;
    char *filter;
    int32_t timeout;
    char attr[MAX_ATTRI][PHONEBOOK_ITEM_MIN_LEN];
    char sortAttr[PHONEBOOK_ITEM_MIN_LEN];
    char displayName[PHONEBOOK_ITEM_MIN_LEN];   /* name attr可以有多个，displayName attr决定了用哪个 */
    int32_t version;
    int32_t sizeLimit;
    cttLdapAddMemberInfoPtr addInfo;
    void *addInfoParam;
    ldapServerType_e serverType;
    searchScope_e searchScope; /**< 搜索范围 */
};

/*配置搜索所需要的一些属性*/
void ldapSearchAttrSet(LDAP_FD *ldapFd, char *tele, char *mobile, char *other, char *name, char *mail, char *sort, char *image, int32_t ver, char *displayAttr);
void ldapSearchAttrGet(LDAP_FD *ldapFd, char *tele, char *mobile, char *other, char *name, char *mail, char *sort, char *image, int32_t *ver, char *displayAttr);



status_t ldapInit();
status_t ldapUnInit();
int32_t  ldapFileReadLdif(LDAP_FD *ldapFd,char **result);
int32_t ldapParse(LDAP_FD *ldapFd, const char *url, char *authString, char *filter);

LDAP_FD *ldapOpen(int32_t timeout, cttLdapAddMemberInfoPtr addInfo, void *param);
void ldapClose(LDAP_FD *ldapFd);

void ldapTest();
void ldapComposeSearchCmd(LDAP_FD *ldapFd, char *cmd, int32_t cmdLen);

void ldapAuthStringParse(char *authString, ldapPhoneBook_t *ldapPhoneBook);
void ldapLoadSetting(LDAP_FD *ldapFd, ldapPhoneBook_t *ldapConf);

#endif /* __CTT_LDAP_PRASE_H__ */
