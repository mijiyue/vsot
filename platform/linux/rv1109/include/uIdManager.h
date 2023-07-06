/**
 *@file  uIdManager.h
 *
 *@brief 资源Id管理模块的数据定义和接口声明
 *
 *@author songjupo 2015-7-13
 */

#ifndef _U_ID_MANAGER_H_
#define _U_ID_MANAGER_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif


/**
 * @brief 注册到管理模块，以便于获取可用的ID
 * @param moduleName 要注册的名字，该名字要唯一
 * @param startId ID的起始值
 * @param idNum ID的数量
 * @return void
 */
void uIdRegisterUniqueIdModule(const char *moduleName, int32_t startId, int32_t idNum);

/**
 * @brief 取消注册，取消后将不能根据名字获取到改名字对应的ID
 * @param moduleName 资源名
 * @param void
 */
void uIdUnregisterUniqueIdModule(const char *moduleName);

/**
 * @brief 根据名字获取该名字资源池中可用的ID
 * @param ID资源所属的名字
 * @return 返回获取到的ID
 */
int32_t uIdGetModuleAvailableUniqueId(const char *moduleName);

/**
 * @brief 释放产生的ID资源
 * @param moduleName ID所属的注册名
 * @param uniqueId 要释放的ID
 * @return void
 */
void uIdReleaseModuleUniqueId(const char *moduleName, int32_t uniqueId);


#ifdef __cplusplus
}
#endif

#endif

