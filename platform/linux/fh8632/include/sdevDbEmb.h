/**
 *@file sdevDbEmb.h
 *@brief sqlite3封装头文件
 *@author diablo
 *@date 2015-09-17
 */

#ifndef _SDEV_DB_EMB_H_
#define _SDEV_DB_EMB_H_


#ifdef __cplusplus
extern "C" {
#endif

#include "coreBaseTypes.h"


#define DB_CONTACT_TABLE_NAME "contacts"
#define DB_GROUP_TABLE_NAME "groups"
#define DB_CONTACT_GROUP_TABLE_NAME "contact_group"
#define DB_BLACKLIST_TABLE_NAME "blackLists"
#define DB_CALLBARRING_TABLE_NAME "callBarrings"
#define DB_WHITELIST_TABLE_NAME "whiteLists"
#define DB_CALLLOG_TABLE_NAME "callLogs"
#define DB_MEMO_TABLE_NAME "memos"
#define DB_SMS_TABLE_NAME "smss"
#define DB_DOORACCESS_TABLE_NAME "doorAccesss"
#define DB_REMOTE_XML_TABLE_NAME "remoteXml"

/**
 *@brief 系统启动时初始化数据表
 */
void sdevDbEmbInitTable(const char *fileName);

/**
 * @brief 增加了数据库更新检查的处理
 */
void sdevDbEmbInitStart();

/**
 *@brief 把SQLite3的storageDb封装注册到storage模块
 *@return OK/ERROR
 */
status_t sdevDbEmbCreate();
/**
 *@brief 把SQLite3的storageDb封装从storage模块移除
 *@return OK/ERROR
 */
status_t sdevDbEmbDestroy();

status_t sdevDbFileCheck(char *fileName, int32_t isCfgDbOpen, void *db);

#ifdef __cplusplus
}
#endif

#endif /* _SDEV_DB_EMB_H_ */