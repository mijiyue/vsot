/**
 * @file logApi.h
 *
 * @brief 声明通用的log接口
 *
 * @author Chrissie
 */
#ifndef _LOG_API_H_
#define _LOG_API_H_

#include "coreBaseTypes.h"

#ifdef ANDROID
#include "fvlLog.h"
#endif

#ifdef __cplusplus
extern "C" {
#endif

/*#define NDEBUG*/


#define LOG_FILE_NAME_MAX_LEN 64
#define PLATFORM_LOG_FILE  "platform.log"
#define PLATFORM_LOG_SYSLOG_TAG  "platform"
#define PLATFORM_LOG_FILE_SIZE_MAX  512*1024
#define LOG_SYSLOG_TAG_LEN_MAX 16
#define LOG_SYSLOG_SERVER_ADDR_LEN_MAX 40

typedef enum logLevel_e{
    LOG_LEVEL_DEBUG = 0,
    LOG_LEVEL_INFO = 1,
    LOG_LEVEL_WARN = 2,
    LOG_LEVEL_ERROR = 3,

    LOG_LEVEL_NOLOG,
}logLevel_e;

/**
 * 打印调试级别的调试消息
 *@param modulename 所在模块的标识
 *@param message 需要打印的消息
 *@return 无
 */
#ifndef logDebug
#ifdef NDEBUG
#define logDebug(...)   ((void)0)
#else

int32_t vcorePrintDebugLog(const char *tag, char *format,...);
#ifdef ANDROID
#define logDebug(TAG, fmt, args...)  __vdroid_log_print(FVL_LOG_DEBUG, TAG, fmt, ##args)
#else
#define logDebug(...) ((void)vcorePrintDebugLog(__VA_ARGS__))
#endif

#endif
#endif

/**
 * 打印信息级别的调试消息
 *@param modulename 所在模块的标识
 *@param message 需要打印的消息
 *@return 无
 */
#ifndef logInfo
#ifdef NDEBUG
#define logInfo(...)   ((void)0)
#else

int32_t vcorePrintInfoLog(const char *tag, char *format,...);
#ifdef ANDROID
#define logInfo(TAG, fmt, args...)  __vdroid_log_print(FVL_LOG_INFO, TAG, fmt, ##args)
#else
#define logInfo(...) ((void)vcorePrintInfoLog(__VA_ARGS__))
#endif

#endif
#endif


/**
 * 打印警告级别的调试消息
 *@param modulename 所在模块的标识
 *@param message 需要打印的消息
 *@return 无
 */
#ifndef logWarn
#ifdef NDEBUG
#define logWarn(...)   ((void)0)
#else

int32_t vcorePrintWarnLog(const char *tag, char *format,...);
#ifdef ANDROID
#define logWarn(TAG, fmt, args...)  __vdroid_log_print(FVL_LOG_WARN, TAG, fmt, ##args)
#else
#define logWarn(...) ((void)vcorePrintWarnLog(__VA_ARGS__))
#endif

#endif
#endif

/**
 * 打印错误级别的调试消息
 *@param modulename 所在模块的标识
 *@param message 需要打印的消息
 *@return 无
 */
#ifndef logError
#ifdef NDEBUG
#define logError(...)   ((void)0)
#else

int32_t vcorePrintErrorLog(const char *tag, char *format,...);
#ifdef ANDROID
#define  logError(TAG, fmt, args...)  __vdroid_log_print(FVL_LOG_ERROR, TAG, fmt, ##args)
#else
#define logError(...) ((void)vcorePrintErrorLog(__VA_ARGS__))
#endif

#endif
#endif

void logOutputDataWrite(char *data, int32_t dataLen, logLevel_e log_level);

/* 获取系统内存使用情况,导出log时会一块导出内存信息 */
status_t logGetMemeryInfo(char *buf, int32_t bufLen);

void enableLog();

void logModuleInit();

void logModuleUnInit();

/**
 *@brief 获取带log路径和log文件名
 *@param logPath 获取带log的路径(不带文件名)
 *@param logFileName 获取log文件名
 *@param logPathsize path大小
 *@param logFileNameSize logFileName大小
 *@return OK/ERROR
 */
void logFilePathAndNameGet(char *logPath, int32_t logPathSize, char *logFileName, int32_t logFileNameSize);

#ifdef __cplusplus
}
#endif
#endif
