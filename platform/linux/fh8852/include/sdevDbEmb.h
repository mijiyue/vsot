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

status_t sdevDbFileCheck(char *fileName, char *cmd);


status_t sdevDbEmbHsRegister();

status_t sdevDbEmbHsUnregister();

#ifdef __cplusplus
}
#endif

#endif /* _SDEV_DB_EMB_H_ */
