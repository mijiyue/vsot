/**
 *@file pfmMwi.h
 *@brief Mwi相关的接口，如获取MWI的数目等。
 *@author Candy  2015-12-04
 */
 
#ifndef _PFM_MWI_H_
#define _PFM_MWI_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief PFM MWI模块初始化函数
 * @param void
 * @return void
 */
void pfmMwiModuleInit();

/**
 * @brief PFM MWI模块取消初始化
 * @param void
 * @return void
 */
void pfmMwiModuleUnInit();

/**
 * @brief 根据线路获取未读和已读的MWI的数目
 * @param line 线路
 * @param newMessage 存储获取到的未读的MWI的数目
 * @param oldMessage 存储获取到的已读的MWI的数目
 * @return OK/ERROR
 */
status_t pfmGetMwiByLine(int32_t line, int32_t *newMessage, int32_t *oldMessage);


/**
 * @brief 获取各线路未读的MWI消息的总数目
 * @param 无
 * @return 返回获取到的MWI未读数目
 */
int32_t pfmMwiGetNewMessageNums();


/**
 * @brief 查看后更新MWI消息，平台内部使用，不需要UI更新
 */
void pfmMwiMessageUpdate(int32_t line, int32_t newMessage, int32_t oldMessage);

#ifdef __cplusplus
}
#endif

#endif
