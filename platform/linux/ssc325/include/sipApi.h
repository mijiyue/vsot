/**
 * @file sipConfig.h
 * @brief SIP配置模块相关参数

 *
 * @author Tony 创建于 2015年4月27日14:28:37
 */

#ifndef _SIP_API_H
#define _SIP_API_H

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif


typedef enum
{
    SIP_NUM_ALIAS_NORMAL = 0,
    SIP_NUM_ALIAS_GB28181,
    
}sipNumAliasType_e;
typedef enum
{
    SIP_DMCAST_ACTION_SET = 0,
    SIP_DMCAST_ACTION_CLEAR,
}sipDynamicMcastAction_e;

typedef enum
{
    SIP_DMCAST_TYPE_CALL = 0,
    SIP_DMCAST_TYPE_STREAM,
}sipDynamicMcastType_e;
    
typedef struct
{
    sipDynamicMcastAction_e action; /* 组播请求类型，设置/清除 */
    sipDynamicMcastType_e type;     /* 动态组播的作用类型，建立通话/创建stream附属于通话 */

    char *mcastAddr;    /* 组播监听的地址 */
    uint16_t mcastPort; /* 组播监听的端口 */
    uint16_t priority;  /* 组播优先级 */
    int32_t volume;     /* 组播通话播放的音量大小 */
    
    char *codecName;    /* 组播发送的rtp编码名字，例如: PCMU */
    char *fmtp;         /* 组播发送语音/视频编码所对应的fmtp参数 */
    int32_t payload;    /* 组播发送语音/视频编码对应的payload */

    char *caller;       /* type为stream时附属的通话所对应的主叫号码 */
    char *callee;       /* type为stream时附属的通话所对应的被叫号码 */
}sipDynamicMcast_t;


status_t sipModuleInit();
void sipModuleUninit();

/**
* @brief sip模块提供应用针对某条线路进行别名设置接口.
* @param line  注册配置发生变化的线路 [0~N], 注意!!!  0表示dialpeer, 1表示线路1, 以此类推.
* @param type  别名的类型
* @param alias  线路的别名（号码）
* @return 无. 
*/
void sipLineRequestAddNumAlias(int32_t line, sipNumAliasType_e type, char *number);

/**
* @brief sip模块提供应用针对某条线路删除别名设置接口.
* @param line  注册配置发生变化的线路 [0~N], 注意!!!  0表示dialpeer, 1表示线路1, 以此类推.
* @param type  别名的类型
* @param alias  线路的别名（号码）
* @return 无. 
*/
void sipLineRequestDelNumAlias(int32_t line, sipNumAliasType_e type, char *number);


char *sipGenerateDynamicMcastXml(sipDynamicMcast_t *dynamicMcast);

void sipDynamicMcastFree(sipDynamicMcast_t *dMcast);


void sipSetConfigurableLineNum(int32_t num);

/**
 * @brief 立即刷新正在重试的invite请求;
 * @param line invite所用线路值 1~N:线路值; -1:ip直拨
 * @param remoteNumber invite呼叫的远端号码
 * @return 无;
 */
void sipRefreshInvite(int32_t line, char *remoteNumber);

#ifdef __cplusplus
}
#endif

#endif
 
