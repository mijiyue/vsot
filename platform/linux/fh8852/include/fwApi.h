/**
 * @file firmwareCheckApi.h
 * @brief 版本检测提供的对外接口
 * @author Candy 2017-11-1
 */

#ifndef _FIRMWARE_CHECK_API_H_
#define _FIRMWARE_CHECK_API_H_

#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include <time.h>
#include "ulist.h"

#ifdef __cplusplus
extern "C" {
#endif

#define FIRMWARE_VERSION_LEN_MAX  128
#define FIRMWARE_CHECK_EVENT_NAME "FIRMWARE_CHECK_EVENT_NAME"

/**
 * @brief 调用本模块接口的来源
 */
typedef enum
{
    FIRMWARE_CHECK_FROM_TIMER,                   
    FIRMWARE_CHECK_FROM_WEB,                    
    FIRMWARE_CHECK_FROM_UI,
    FIRMWARE_CHECK_FROM_CFG,
    
}fwCheckRequestFrom_e;

/**
 * @brief 版本检测使用的服务器
 */
typedef enum
{
    FIRMWARE_CHECK_MAIN_URL, /*从主服务器下载*/
    FIRMWARE_CHECK_SUN_URL,  /*从辅服务器下载*/
    
}fwCheckServerUrl_e;

/**
 * @brief 检测结果
 */
typedef enum
{
    FIRMWARE_CHECK_RESULT_ONGOING,     /*检测中*/    
    FIRMWARE_CHECK_RESULT_SYS_ERROR,   /*系统设置错误*/
    FIRMWARE_CHECK_RESULT_TIMEOUT,     /*请求超时*/
    FIRMWARE_CHECK_RESULT_PARSE_ERROR, /*数据解析出错*/
    FIRMWARE_CHECK_RESULT_PREVIOUS,    /*使用上次的结果*/
    FIRMWARE_CHECK_RESULT_SUCCESS,     /*检测成功*/
    
}fwCheckResult_e;

/**
 * @brief 检测结果相关的信息
 */
typedef struct
{
    
    fwCheckRequestFrom_e from;   /*请求来源*/
    fwCheckResult_e result;       /*请求的结果*/
    fwCheckServerUrl_e serverUrl; /*从那个服务器检测的*/
    time_t getTime;     /*版本检测开始时间*/
    char softVersion[FIRMWARE_VERSION_LEN_MAX];   /*软件版本号*/
    //char hardVersion[FIRMWARE_VERSION_LEN_MAX];   /*硬件版本号*/
    char buildDate[FIRMWARE_VERSION_LEN_MAX];     /*版本创建日期*/
    char firmwarePath[URL_LEN_MAX];      /*版本的路径*/
    char contectType[FIRMWARE_VERSION_LEN_MAX]; /*文件格式*/
    char *contect;          /*版本描述*/
    char *fixed;            /*修复内容，后面可能会废弃*/
    char *features;         /*新增的feature，后面可能会废弃*/
    ulist_t *infoList;      /*版本描述，后面可能会废弃*/
    
}fwCheckResultInfo_t;

/**
 * @brief 获取版本检测的结果,需要调用firmwareResultInfoFree释放
 * @param void
 * @return 如果有有效的结果，返回结果地址，否则返回NULL
 */
fwCheckResultInfo_t *firmwareCheckGetResultInfo();

/**
 * @brief firmwareCheckGetResultInfo获取结果的释放接口
 * @param void
 */
void firmwareResultInfoFree(fwCheckResultInfo_t *result);

/**
 * @brief 版本检测的请求接口
 * @param from 标记一下是哪儿模块的请求
 * @return 返回请求结果，如果是 ONGOING， 需要careEvent监听异步结果上报;
 * 如果是previous，用之前的查询结果; 其他情况按出错处理
 */
fwCheckResult_e firmwareCheckRequest(fwCheckRequestFrom_e from);

/**
 * @brief 版本检测状态的获取接口
 * @return 返回firmware状态，如果是 ONGOING，需要careEvent监听异步结果上报;SUCCESS/PREVIOUS可直接调用firmwareCheckGetResultInfo获取结果
 */
fwCheckResult_e firmwareCheckStateGet();

/**
 * @brief 版本检测模块初始化
 * @param void
 * @return OK/ERROR;
 */
status_t firmwareCheckModuleInit();

/**
 * @brief 版本检测模块取消初始化
 * @param void
 * @return OK/ERROR
 */
status_t firmwareCheckModuleUninit();

#ifdef __cplusplus
}
#endif

#endif 
