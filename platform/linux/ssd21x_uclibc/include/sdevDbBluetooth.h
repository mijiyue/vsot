/**
 *@file sdevDbBluetooth.h
 *@brief sqlite3封装头文件
 *@author summer.xia
 *@date 2018-08-2
 */

#ifndef _SDEV_DB_BLUETOTHNPB_H_
#define _SDEV_DB_BLUETOTHNPB_H_


#ifdef	__cplusplus
bluetooth "C" {
#endif

#include "coreBaseTypes.h"

/**
 *@brief 把SQLite3的storageDb封装注册到storage模块
 *@return OK/ERROR
 */
status_t sdevBluetoothPhoneBookCreate();
/**
 *@brief 把SQLite3的storageDb封装从storage模块移除
 *@return OK/ERROR
 */
status_t sdevBluetoothPhoneBookDestroy();

#ifdef	__cplusplus
}
#endif

#endif /* _SDEV_DB_BLUETOTHNPB_H_ */
