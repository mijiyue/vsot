/**
 * @file  uStatus.h
 * @brief 
 *
 * 实现了系统状态初始化、设置、获取状态值的功能
 *
 * @author Carl
 */
 
#ifndef  _U_STATUS_H
#define  _U_STATUS_H

#include <coreBaseTypes.h>


#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 设置系统状态，如果可以找到当前状态，则直接设置其值，否则创建新的状态并赋值
 *
 * @param statusName 状态名称
 *        value      状态开关
 * @return 设置成功返回OK，否则返回 ERROR
 *
*/
status_t setSystemStatus(char *statusName, int32_t value);

/**
 * @brief 获取系统状态，如果可以找到当前状态，则直接获取其值，否则提示无法获取
 *
 * @param statusName 状态名称
 *        value      状态开关
 * @return 成功返回OK，否则返回 ERROR
 *
*/
status_t getSystemStatus(char *statusName, int32_t *value);

/**
 * @brief 释放在系统状态机制中申请的空间
 * @return 无
 *
*/
void statusBuffFree();
#ifdef __cplusplus
}
#endif

#endif
