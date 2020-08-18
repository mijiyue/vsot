/**
 *@file sdevFsApi.h
 *@brief 文件系统类型的存储管理头文件。最初由Chrissie实现，Diablo维护。
 *@author diablo
 *date 2015-09-02
 */
#ifndef _SDEV_FS_API_H_
#define _SDEV_FS_API_H_

#include "coreBaseTypes.h"

/**
 *@brief storage模块以此sdevName打开的文件在本地目录的存储路径注册为defaultPath
 *@param sdevName 要关联的设备名
 *@param defaultPath 本地目录路径
 *@return 无
 */
void sdevFsRegister(const char *sdevName, const char *defaultPath);

/**
 *@brief 取消sdevName对应的fs目录和ioctl注册，并释放相关资源
 *@param sdevName 要解除关联的设备名
 *@return 无
 */
void sdevFsUnregister(const char *sdevName);

/**
 *@brief 设置storage模块以此sdevName打开的文件中，以fileSuffix为后缀的文件存储在本地路径path中，可以设置多种对应关系
 *@param sdevName 要关联的设备名
 *@param fileSuffix 文件后缀，格式类似".mmiset"、".z"
 *@param path 要设置的本地路径
 *@return OK/ERROR
 */
status_t sdevFsFilePathSet(const char *sdevName, const char *fileSuffix, const char *path);

/**
 *@brief 注册系统命令的回调，供平台调用系统命令
 */
status_t sdevCmdRegister();

#endif /* _SDEV_FS_API_H_ */
