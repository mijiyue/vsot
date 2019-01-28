/**
 *@file sdevDbldapPhoneBook.c
 *@brief 网络电话本封装，tableName传URL。
 *@author diablo
 *@date 2015-09-17
 */

#ifndef SDEV_DB_LDAP_H
#define SDEV_DB_LDAP_H
 
#include "coreBaseTypes.h"
#include "pfmContactConfig.h"
#include "cttLdapParse.h"


#ifdef __cplusplus
extern "C"
{
#endif

/**
 *@brief 根据title获得netPhoneBook信息
 *@param phoneBookName 网络电话本名字
 *@param info 用来存储网络电话本信息的结构体的地址
 *@return OK/ERROR
 */
typedef status_t (*ldapPhoneBookGetInfoPtr)(const char *phoneBookName, ldapPhoneBook_t *info);
/**
 *@brief 把SQLite3的storageldapPhoneBook封装注册到storage模块
 *@return OK/ERROR
 */
status_t sdevldapPhoneBookCreate(ldapPhoneBookGetInfoPtr getInfoFunc);

/**
 *@brief 把SQLite3的storageldapPhoneBook封装从storage模块移除
 *@return OK/ERROR
 */
status_t sdevldapPhoneBookDestroy();

void ldapAuthStringParse(char *authString, ldapPhoneBook_t *ldapPhoneBook);
void ldapLoadSetting(LDAP_FD *ldapFd, ldapPhoneBook_t *ldapConf);

#ifdef __cplusplus
}
#endif

#endif
