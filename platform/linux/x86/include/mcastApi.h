#ifndef __MCAST_API_H__
#define __MCAST_API_H__


#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 组播初始化接口
 * @return 无
 */
void mcastInit();

/**
 * @brief 获取支持的最大组播数量
 * @return 组播个数
 */
int mcastGetMaxNum();


int32_t mcastChannelNumsGet();

#ifdef __cplusplus
}
#endif

#endif

