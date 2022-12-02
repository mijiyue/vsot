#ifndef _IP_TECH_VIEW_API_H_
#define _IP_TECH_VIEW_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/*
* @brief ipTechView模块初始化
* @param 无
* @return OK/ERROR
*/
extern status_t ipTechViewInit(void);

/*
* @brief ipTechView模块取消初始化
* @param 无
* @return OK/ERROR
*/
extern status_t ipTechViewUninit(void);

#ifdef __cplusplus
}
#endif

#endif

