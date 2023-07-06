/**
 *@file  pushXmlMoudle.h
 *
 *@brief pushXmlMoudle对外接口声明文件
 *
 */

#ifndef _PUSH_XML_MANAGER_H_
#define _PUSH_XML_MANAGER_H_

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief pushXmlManager模块初始化
 * @param 无 
 * @return 无
 */
void pushXmlManagerInit();

/**
 * @brief pushXmlManager模块取消初始化，重启或卸载时使用
 * @param 无 
 * @return 无
 */
void pushXmlManagerUninit();

/**
 * @brief 提供产品播放beep音
 * @param 无
 * @return 无
 */
void pushXmlPlayBeepTone();

#ifdef __cplusplus
}
#endif

#endif

