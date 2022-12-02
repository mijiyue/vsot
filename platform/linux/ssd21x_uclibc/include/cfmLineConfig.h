/**
 * @file  cfmLineConfig.h
 * @brief line线路上call feature相关的配置信息，cfm通过pm查询这部分的配置.将cfm和协议线独立开来。
 *
 *
 * @author Tony 创建于 2015年12月7日11:23:59
*
*/

#ifndef _CFM_LINE_CONFIG_H_
#define _CFM_LINE_CONFIG_H_

#include "coreBaseTypes.h"
#include "cfmApi.h"


#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief 获取对应线路上是否开启dnd功能
 * @param line 线路
 * @return 1开启，0 没有开启
 */
int32_t cfmLineConfigEnableDndGet(int32_t line);

/**
 * @brief 获取对应线路上是否开启自动应答功能
 * @param line 线路
 * @return 1开启，0 没有开启
 */
int32_t cfmLineConfigEnableAutoAnswerGet(int32_t line);

/**
 * @brief 获取对应线路上自动应答超时时间
 * @param line 线路
 * @return 超时时间 >= 0 秒
 */
int32_t cfmLineConfigAutoAnswerTimeOutGet(int32_t line);

/**
 * @brief 获取对应线路上是否开启always前转
 * @param line 线路
 * @return 1开启，0 没有开启
 */
int32_t cfmLineConfigEnableAlwaysFwdGet(int32_t line);

/**
 * @brief 获取对应线路上always前转号码
 * @param line 线路
 * @param value 保存前转号码的buf
 * @return OK
 */
status_t cfmLineConfigAlwaysFwdNumGet(int32_t line, char *value);

/**
 * @brief 获取对应线路上是否开启遇忙前转
 * @param line 线路
 * @return 1开启，0 没有开启
 */
int32_t cfmLineConfigEnableBusyFwdGet(int32_t line);

/**
 * @brief 获取对应线路上遇忙前转号码
 * @param line 线路
 * @param value 保存前转号码的buf
 * @return OK
 */
status_t cfmLineConfigBusyFwdNumGet(int32_t line, char *value);

/**
 * @brief 获取对应线路上是否开启无应答前转
 * @param line 线路
 * @return 1开启，0 没有开启
 */
int32_t cfmLineConfigEnableNoAnswerFwdGet(int32_t line);

/**
 * @brief 获取对应线路上无应答前转号码
 * @param line 线路
 * @param value 保存前转号码的buf
 * @return OK
 */
status_t cfmLineConfigNoAnswerFwdNumGet(int32_t line, char *value);

/**
 * @brief 获取对应线路上无应答前转超时时间
 * @param line 线路
 * @return 超时时间 >= 0 秒
 */
int32_t cfmLineConfigNoAnswerFwdTimeOutGet(int32_t line);

/**
 * @brief 获取对应线路上是否开启热线功能
 * @param line 线路
 * @return 1开启，0 没有开启
 */
int32_t cfmLineConfigEnableHotLineGet(int32_t line);

/**
 * @brief 获取对应线路上设置的热线号码
 * @param line 线路
 * @param value 保存热线号码的buf
 * @return OK
 */
status_t cfmLineConfigHotlineNumGet(int32_t line, char *value);

/**
 * @brief 获取对应线路上热线号码超时送出时间
 * @param line 线路
 * @return 超时时间 >= 0 秒
 */
int32_t cfmLineConfigWarmLineTimeOutGet(int32_t line);

/**
 * @brief 获取对应线路上是否记录未接来电
 * @param line 线路
 * @return 1 记录，0 不记录
 */
int32_t cfmLineConfigEnableMissedCallLogGet(int32_t line);

/**
 * @brief 获取对应线路上默认来电铃声
 * @param line 线路
 * @param ringType 保存获取到的铃声名字
 * @return OK/ERROR
 */
status_t cfmLineConfigRingTypeGet(int32_t line, char *ringType);

/**
 * @brief 获取对应线路上默认来电铃号码显示来源
 * @param line 线路
 * @return 来电号码显示来源。
 */
int32_t cfmLineConfigCallerIdTypeGet(int32_t line);

/**
 * @brief 获取对应线路上设置的pick up号码
 * @param line 线路
 * @param buf 保存pick up号码的buf
 * @param size buf的存储空间大小
 * @return OK
 */
status_t cfmLineConfigPickupNumGet(int32_t line, char *buf, int32_t size);

/**
 * @brief 获取对应线路上设置的call park号码
 * @param line 线路
 * @param buf 保存call park号码的buf
 * @param size buf存储空间大小, 单位:字节
 * @return OK
 */
status_t cfmLineConfigCallParkNumGet(int32_t line, char *buf, int32_t size);

/**
 * @brief 获取对应线路上是否开启不注册呼叫
 * @param line 线路
 * @return 1 开启，0 关闭
 */
int32_t cfmLineConfigEnableUnregisterCallGet(int32_t line);

/**
 * @brief 判断线路是否属于组播协议
 * @param line 线路
 * @return 线路属于组播线返回TURE，否则返回FALSE
 */
bool_t cfmValidateMulticateProtocolByLine(int32_t line);

/**
 * @brief 获取线路对应的注册名字，对应的配置项为 "Display Name       :"，配置最大长度40
 * @param line 线路
 * @param name 存储获取到的线路的注册名字
 * @param size name存储空间的最大字节数
 * @return OK/ERROR
 */
status_t cfmLineConfigGetRegisterName(int32_t line, char *name, int32_t size);

/**
 * @brief 获取线路对应的注册号码，对应的配置项为 "Phone Number       :"，配置最大长度40
 * @param line 线路
 * @param name 存储获取到的线路的注册号码
 * @param size name存储空间的最大字节数
 * @return OK/ERROR
 */
status_t cfmLineConfigGetRegisterNumber(int32_t line, char *number, int32_t size);

/**
 * @brief 获取线路对应的注册用户名
 * @param line 线路
 * @param value 存储获取到的线路的注册用户名
 * @param size value存储空间的最大字节数
 * @return OK/ERROR
 */
status_t cfmLineConfigGetRegisterUser(int32_t line, char *value, int32_t size);

/**
 * @brief 获取线路对应的注册服务器地址
 * @param line 线路
 * @param value 存储获取到的线路的注册服务器地址
 * @param size value存储空间的最大字节数
 * @return OK/ERROR
 */
status_t cfmLineConfigGetRegisterServer(int32_t line, char *value, int32_t size);

/**
 * @brief 获取线路注册的服务器端口
 * @param line 线路
 * @param value 保存获取到的端口值
 * @param size value存储空间的最大字节数
 * @return OK/ERROR
 */
status_t cfmLineConfigGetRegisterPort(int32_t line, char *value, int32_t size);

/**
 * @brief 判断两条线路是否属于同一个服务器
 * @param line1 要比较的线路1
 * @param line1 要比较的线路2
 * @return 如果属于同一服务器返回TRUE，否则返回FASLE
 */
bool_t cfmLineConfigValidateSameServer(int32_t line1, int32_t line2);

/**
 * @brief 获取线路所属协议的协议前缀
 * @param line 线路
 * @param prefix 保存获取到的前缀
 * @param maxLen prefix 的最大长度，防止越界
 * @return OK/ERROR
 */
status_t cfmLineConfigGetProtocolPrefix(int32_t line, char *prefix, int32_t maxLen);

/**
 * @brief 获取线路对应的域名
 * @param line 线路
 * @param value 存储获取到的线路的域名
 * @param size value存储空间的最大字节数
 * @return OK/ERROR
 */
status_t cfmLineConfigGetLocalDomain(int32_t line, char *value, int32_t size);

/**
 * @brief 判断线路是否启用了预览功能
 * @param line 线路
 * @return 0/1
 */
int32_t cfmLineConfigGetPreviewEnable(int32_t line);

/**
 * @brief 获得线路预览模式
 * @param line 线路
 * @return 协议配置的预览模式
 */
int32_t cfmLineConfigGetPreviewMode(int32_t line);

/**
 * @brief 获得callWaitingCode码
 * @param line 线路
 * @param code 保存获取到的编码
 * @param type 1表示开启码，0表示关闭码
 * @return OK/ERROR
 */
status_t cfmLineConfigGetCallWaitingCode(int32_t line, char *code, int32_t type);

/**
 * @brief 获得dndCode码
 * @param line 线路
 * @param code 保存获取到的编码
 * @param type 1表示开启码，0表示关闭码
 * @return OK/ERROR
 */
status_t cfmLineConfigGetDndCode(int32_t line, char *code, int32_t type);

/**
 * @brief 获取Feature Sync配置，本地配置是否与服务器同步
 * @param line 线路
 * @return 返回获取到的配置值，1同步 0不同步
 */
int32_t cfmLineConfigGetEnableFeatureSync(int32_t line);

/**
 * @brief 获取Respond 182配置，该配置项针对enable callwaiting时且已经有至少一路通话情况下新来电回复响应码
 * @param line 线路
 * @return 0:Diable, 1:Enable
 */
int32_t cfmLineConfigGetEnableResponse182(int32_t line);

/**
 * @brief 获取线路三方通话的类型
 * @param line 线路
 * @return 返回获取到的配置值, 0:Local conference, 1: Server conference
 */
int32_t cfmLineConfigGetConferenceType(int32_t line);

/**
 * @brief 获取线路三方通话的uri
 * @param line 线路
 * @param buf 保存配置内容
 * @param size buf存储空间的最大字节数
 * @return OK/ERROR
 */
status_t cfmLineConfigGetConferenceUri(int32_t line, char *buf, int32_t size);

/**
 * @brief 获取线路语音编码配置
 * @param line 线路
 * @param buf 保存配置内容
 * @param size buf的size
 * @return OK/ERROR
 */
status_t cfmLineConfigGetAudioCodecSets(int32_t line, char *buf, int32_t size);

/**
 * @brief 获取线路视频编码配置
 * @param line 线路
 * @param buf 保存配置内容
 * @param size buf的size
 * @return OK/ERROR
 */
status_t cfmLineConfigGetVideoCodecSets(int32_t line, char *buf, int32_t size);

/**
 * @brief 判断enableSca是否开启
 * @param line 线路
 * @return 0/1
 */
int32_t cfmLineConfigGetScaEnable(int32_t line);

/**
 * @brief 判断线路是否是3CX服务器
 * @param line 线路
 * @return 0/1
 */
int32_t cfmLineConfigIs3CXServer(int32_t line);

/**
 * @brief 获取 协议线路是否启用了use vpn配置
 * @param line 查询的线路对应的外线值
 * @return TRUE/FALSE
 */
bool_t cfmLineConfigGetUseVPN(int32_t line);

/**
 * @brief 获取 协议线路是否启用了use inactive hold
 * @param line 查询的线路对应的外线值
 * @return TRUE/FALSE
 */
bool_t cfmLineConfigGetUseInactiveHold(int32_t line);

/**
 * @brief 获取对应线路上always前转备份号码
 * @param line 线路
 * @param value 保存前转号码的buf
 * @return OK
 */
status_t cfmLineConfigAlwaysFwdNumCopyGet(int32_t line, char *value, int32_t size);


#ifdef __cplusplus
}
#endif
#endif

