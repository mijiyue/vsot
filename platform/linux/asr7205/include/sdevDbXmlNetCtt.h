/**
 *@file sdevDbXmlNetCtt.h
 *@brief sqlite3封装头文件
 *@author diablo
 *@date 2015-09-17
 */

#ifndef _SDEV_DB_XMLNPB_H_
#define _SDEV_DB_XMLNPB_H_


#ifdef __cplusplus
extern "C" {
#endif

#include "coreBaseTypes.h"
#include "pfmContactConfig.h"


/**
 *@brief 根据title获得netPhoneBook信息
 *@param phoneBookName 网络电话本名字
 *@param info 用来存储网络电话本信息的结构体的地址
 *@return OK/ERROR
 */
typedef status_t (*netPhoneBookGetInfoPtr)(const char *phoneBookName, netPhoneBook_t *info);


/**
 *@brief 把SQLite3的storageDb封装注册到storage模块
 *@return OK/ERROR
 */
status_t sdevNetPhoneBookCreate(netPhoneBookGetInfoPtr getInfoFunc);
/**
 *@brief 把SQLite3的storageDb封装从storage模块移除
 *@return OK/ERROR
 */
status_t sdevNetPhoneBookDestroy();

#ifdef	__cplusplus
}
#endif

#endif /* _SDEV_DB_XMLNPB_H_ */
