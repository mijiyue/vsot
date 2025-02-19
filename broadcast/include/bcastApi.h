
#ifndef _BROADCAST_API_H_
#define _BROADCAST_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief 录音回调函数定义
 * @param streamId mm stream ID
 * @param path 录音保存完整路径包含名字
 * @param on 开始还是结束
 */
typedef void (*bcastRecordCb)(int32_t streamId, char *path, bool_t on);


/**
 * @brief 录音回调注册接口
 * @return OK/ERROR
 */
status_t bcastRecordRegister(bcastRecordCb recordCb);

/**
 * @brief broadcast模块的初始化
 * @return OK/ERROR
 */
status_t broadcastModuleInit();


#ifdef __cplusplus
}
#endif

#endif
