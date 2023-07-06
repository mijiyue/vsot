/**
 * @file uiApi.h
 * @brief UI demo 的初始化接口
 * @author  Candy 2016-03-18
 */
#ifndef _UI_API_H_
#define _UI_API_H_


#ifdef __cplusplus
extern "C"
{
#endif


/**
 * @brief UI模块的初始化，入口
 * @param void
 * @param void
 */
void uiModuleInit();

/**
 * @brief UI模块的取消初始化函数
 * @param void
 * @param void
 */
void uiModuleUnInit();


#ifdef __cplusplus
}
#endif

#endif

