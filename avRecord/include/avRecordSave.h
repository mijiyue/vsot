 /**
 * @file avRecodeMain.h
 * @brief AVRECODE 模块的
 * @author Zhanglei 2025/11/12
 */


#ifndef _AV_RECODE_SAVE_H_
#define _AV_RECODE_SAVE_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 获取本地录制文件的存储路径
 *
 * @param info 指向录制信息结构体的指针，用于存储路径信息
 * @return status_t 返回操作状态码，成功返回0，失败返回错误码
 */
status_t avRecordLocalPathGet(avRecordInfo_t *info);

#ifdef __cplusplus
}
#endif 
#endif 