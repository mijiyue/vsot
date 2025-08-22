 /**
 * @file avRecodeConfig.h
 * @brief AVRECODE 模块的API
 * @author Zhanglei 2025/08/20
 */
 
#ifndef _AV_RECODE_CONFIG_H_
#define _AV_RECODE_CONFIG_H_

#include "coreBaseTypes.h"
#include "avRecordMain.h"
#include "cfmApi.h"

#ifdef __cplusplus
extern "C" {
#endif

#define AV_RECORD_TRIGGER_VALUE_MAX             100
#define AV_RECORD_SNAP_USER_PWD_MAX             40

typedef enum
{
    AV_RECORD_SAVE_TYPE_INVILD = -1,
    AV_RECDRD_SAVE_TYPE_SDCARD,
    AV_RECORD_SAVE_TYPE_USB,
    AV_RECORD_SAVE_TYPE_LOCAL,
    AV_RECORD_SAVE_TYPE_SERVER,
    AV_RECORD_SAVE_TYPE_BOTH,
    AV_RECORD_SAVE_TYPE_MAX,
}avRecordSaveType_e;

typedef struct 
{
    int32_t enable;          /*是否启用AV录制*/
    avRecordSaveType_e saveType; /*保存地址类型*/
    cfmRecordType_e format; /*录制类型*/
    cfmRecordFileType_e recordFileType; /*录制文件类型*/
    char *serverUrl;         /*服务器地址*/
    char *ServerUser;       /*服务器用户名*/
    char *serverPassword;   /*服务器密码*/
    int32_t preTriggerTime; /*预录制时间，单位秒*/
    int32_t triggerTime;    /*触发录制时间，单位秒*/
    char *recordInputNo;   /*触发录制的输入口编号，多个用分号分隔*/
    char *recordOutputNo;  /*触发录制的输出口编号，多个用分号分隔*/
    int32_t recordPersonDetect; /*触发录制的智能检测*/
    char *recordKeywordNo; /*触发录制的关键词编号，多个用分号分隔*/
    char *recordCallNo;    /*触发录制的通话编号，多个用分号分隔*/
    
}avRecordConfig_t;

/**
 * 检查是否启用了AV录制并且有有效的输入口触发。
 *
 * @return bool_t 返回TRUE表示启用了AV录制并且有输入口触发；返回FALSE表示未启用或没有匹配的输入口。
 */
bool_t avRecordConfigRecordByInputEnable();

/**
 * 检查是否启用了AV录制并且有有效的输出口触发。
 *
 * @return bool_t 返回TRUE表示启用了AV录制并且有输出口触发；返回FALSE表示未启用或没有匹配的输出口。
 */
bool_t avRecordConfigRecordByOutputEnable();

/**
 * @brief 检查是否启用了通过关键词触发的AV录制功能。
 *
 * 该函数通过检查全局配置 `gAvRecordConfig` 来判断是否满足以下条件：
 * 1. AV录制功能已启用（`enable` 字段为 `AV_RECORD_ENABLE`）。
 * 2. 配置中有关键词触发（`recordKeywordNo` 字段非空且长度大于0）。
 *
 * @return bool_t 返回 `TRUE` 表示启用了关键词触发的AV录制功能；
 *               返回 `FALSE` 表示未启用或未配置关键词触发。
 */
bool_t avRecordConfigRecordByKeywordEnable();

/**
 * 检查是否启用了通过通话触发的AV录制功能。
 *
 * @return bool_t 返回TRUE表示启用了AV录制并且有通话触发；
 *                返回FALSE表示未启用AV录制或未找到匹配的通话。
 */
bool_t avRecordConfigRecordByCallEnable();

/**
 * 检查是否启用了基于人形检测的AV录制功能。
 *
 * @return bool_t 返回TRUE表示启用了AV录制并且有人形检测触发；
 *               返回FALSE表示未启用或未检测到人形。
 */
bool_t avRecordConfigRecordByPersonDetectEnable();

/**
 * @brief 检查指定的输入编号是否在音频/视频录制配置中启用。
 *
 * 该函数用于验证给定的输入编号是否被配置为允许录制。它会将输入编号转换为字符串格式，
 * 并与全局配置中的录制输入列表进行比较。
 *
 * @param inputStr 需要检查的输入编号字符串（例如 "input1"）。
 * @return bool_t 返回 TRUE 表示输入编号在配置中启用，FALSE 表示未启用或配置无效。
 *
 * @note 如果全局配置 gAvRecordConfig 为 NULL，函数会记录调试信息并返回 FALSE。
 */
bool_t avRecordConfigCheckByInput(char *inputStr);

/**
 * @brief 检查指定的输出口是否在配置中启用录制功能。
 *
 * 该函数根据传入的输出口编号，检查全局配置 `gAvRecordConfig` 中是否启用了该输出口的录制功能。
 *
 * @param outputStr 输出口编号字符串（如 "output1"）。
 * @return bool_t 返回 TRUE 表示找到匹配的输出口并启用录制，返回 FALSE 表示未找到匹配的输出口或配置为空。
 */
bool_t avRecordConfigCheckByOutput(char *outputStr);

/**
 * @brief 检查给定的关键词是否存在于录制配置的关键词黑名单中。
 *
 * 该函数用于验证传入的关键词是否被配置为禁止录制的关键词。如果关键词存在于黑名单中，
 * 则返回 `TRUE`，否则返回 `FALSE`。
 *
 * @param keywordStr 需要检查的关键词字符串。
 * @note 如果传入的 `keywordStr` 为 NULL 或长度为0，函数会记录调试信息并返回 `FALSE`。
 * @note 如果全局配置 `gAvRecordConfig.recordKeywordNo` 为 NULL，函数会记录调试信息并返回 `FALSE`。
 * 
 * @return bool_t 返回 `TRUE` 表示关键词存在于黑名单中，`FALSE` 表示不存在或配置未初始化。
 */
bool_t avRecordConfigCheckByKeyword(char *keywordStr);

/**
 * @brief 检查通话状态是否符合录制配置
 *
 * 根据传入的通话状态，检查是否在录制配置的通话列表中。
 * 如果录制配置未初始化或通话状态不匹配，返回 FALSE；否则返回 TRUE。
 *
 * @param callStateStr 通话状态字符串。
 * @return bool_t TRUE 表示通话状态匹配录制配置，FALSE 表示不匹配或配置未初始化
 */
bool_t avRecordConfigCheckByCall(char *callStateStr);

/**
 * @brief 获取音视频录制配置的启用状态
 *
 * @return int32_t 返回当前音视频录制配置的启用状态（1表示启用，0表示禁用）
 */
int32_t avRecordConfigEnableGet();

/**
 * @brief 获取音视频录制配置的保存类型。
 *
 * @return avRecordSaveType_e 返回当前配置的保存类型。
 */
avRecordSaveType_e avRecordConfigSaveTypeGet();

/**
 * 获取音视频录制配置中的服务器URL。
 *
 * @return 返回指向服务器URL字符串的指针。如果未配置，则返回NULL。
 */
char *avRecordConfigServerUrlGet();

/**
 * 获取AV录制配置中的服务器用户名。
 *
 * @return 返回指向服务器用户名字符串的指针。
 */
char *avRecordConfigServerUserGet();

/**
 * 获取服务器密码配置。
 *
 * @return 返回指向服务器密码字符串的指针。
 */
char *avRecordConfigServerPasswordGet();

/**
 * 获取音视频录制配置中的预触发时间。
 *
 * @return 返回当前设置的预触发时间（单位：毫秒或其他，需根据实际业务确认）。
 */
int32_t avRecordConfigPreTriggerTimeGet();

/**
 * 获取AV录制配置中的触发时间。
 *
 * @return 返回当前配置的触发时间值（单位未指定，需根据上下文确定）。
 */
int32_t avRecordConfigTriggerTimeGet();

/**
 * @brief 获取音视频录制格式。
 *
 * @return cfmRecordType_e 返回当前配置格式。
 */
cfmRecordType_e avRecordConfigFormatGet();

/**
 * @brief 获取音视频录制配置的文件类型。
 *
 * @return cfmRecordFileType_e 返回当前配置的文件类型。
 */
cfmRecordFileType_e avRecordConfigFileTypeGet();

/**
 * @brief 初始化音视频录制模块的配置。
 *
 * 此函数负责注册音视频录制模块的配置信息，包括模块别名、数据表、配置项表、配置组表等。
 * 如果注册失败，会记录错误日志并返回错误码。
 *
 * @return 返回操作结果：
 *         - OK：注册成功。
 *         - ERROR：注册失败。
 *
 * @note 该函数在模块初始化时调用，用于设置音视频录制模块的配置信息。
 */
status_t avRecordConfigModuleInit();

/**
 * @brief 注销音视频录制模块的配置。
 * 该函数通过调用模块配置注销接口，移除音视频录制模式的相关配置。
 *
 * @return 返回模块配置注销的结果。
 */
status_t avRecordConfigModuleUninit();

#ifdef __cplusplus
}
#endif

#endif