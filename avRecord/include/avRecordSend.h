 /**
 * @file avRecodeMain.h
 * @brief AVRECODE 模块的
 * @author Zhanglei 2025/08/25
 */


#ifndef _AV_RECODE_SEND_H_
#define _AV_RECODE_SEND_H_

#include "coreBaseTypes.h"
#include "avRecordConfig.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct 
{
    char fileName[128];
    char localPath[128];
    avRecordSaveType_e saveType;

}avRecordSendContext_t;

/**
 * @brief 打开服务器文件描述符并发送文件内容到服务器。
 *
 * 该函数负责打开本地文件，并通过网络将文件内容发送到指定的服务器。
 * 如果发送成功，会根据配置决定是否删除本地文件。
 *
 * @param sendContext 指向 `avRecordSendContext_t` 结构的指针，包含发送所需的上下文信息。
 * @return 返回操作状态：
 *         - OK: 操作成功。
 *         - ERROR: 操作失败。
 * @throws 无显式抛出异常，但可能因文件操作或网络问题导致失败。
 * @note 函数内部会忽略 SIGPIPE 信号以避免网络中断导致的程序终止。
 */
status_t avRecordServerFdOpen(avRecordSendContext_t *sendContext);

#ifdef __cplusplus
}
#endif 
#endif 