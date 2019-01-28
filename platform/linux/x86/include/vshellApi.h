/**
 * @file ncApi.h
 * @brief nc模块对外提供api的文件
 * @author songjupo 2016-6-23
 */


#ifndef VSHELL_API_H
#define VSHELL_API_H


#ifdef __cplusplus
extern "C"
{
#endif

/**
* @brief 初始化vShell模块
* @param 无
* @return 无
*/
void vShellInit();

/**
* @brief 销毁vShell模块
* @param 无
* @return 无
*/
void vShellUninit();

#ifdef __cplusplus
}
#endif

#endif
