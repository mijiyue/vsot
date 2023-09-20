/**
 * @file wpConfig.h
 * @author hutieshun
 * @brief  模块于配置相关的部分
 * @version 0.1
 * @date 2023-01-03
 * 
 * @copyright Copyright (c) 2023
 * 
 */
#ifndef _WP_CONFIG_H_
#define _WP_CONFIG_H_

#include "coreBaseTypes.h"

#define WP_TEST 0

#ifdef __cplusplus
extern "C"
{
#endif

#define WPNAME_MAX_LEN                  64
#define WPADDRID_MAX_LEN                64
#define WP_INFO_MAX_LEN                 64
#define WP_VALUE_MAX_LEN                  64

/* 配对状态 */
typedef enum
{	
	WIRELESS_PAIRNONE = -1,
	WIRELESS_PAIRED = 0,	            /* 已配对 */
	WIRELESS_PAIRING,		            /* 配对中 */
	WIRELESS_UNPAIRED,		            /* 已断开 */
}wpStatus_e;

/* 任务优先级 */
typedef enum
{
	WIRELESS_PAIR_PRIORITY_NORMAL = 1,  /* 普通优先级 */
	WIRELESS_PAIR_PRIORITY_URGENCY,     /* 紧急优先级 */
}wpPriority_e;


//需要定义的功能类型，拨号还是播放音乐
typedef enum
{
    WIRELESS_PAIR_FUNC_NONE = 0,	/* 初始无选择 */
    WIRELESS_PAIR_FUNC_TONE,        /* 选择按下播放音频 */
    WIRELESS_PAIR_FUNC_CALL,            /* 选择拨号 */
}wpFuncType_e;                /* 所选择的对于的功能类型 */

/**
 * @brief 保存到配置的属性内容
 * 
 */
typedef struct
{
    char *name;					/* 自定义名称 */
    char *addrId;				/* 设备唯一固定id */
    char *value;				/* 例如任务是call固定号码，value对应目标的号码 */
    char *info;     			/* 选择的拨号的线路或者是音频的内容信息 */
    wpFuncType_e type;			/* 功能类型,播放音频或者拨打电话 */
    wpPriority_e priority;    	/* 任务优先级 */
    wpStatus_e status;			/* 配对状态 */
    int32_t index;				/* 页面提交的表单项的index */
}wpInfo_t;

typedef struct 
{
    int32_t ringPlayTimes;           /* 播放模式,0表示循环播放,1代表一次 */
    int32_t durationTime;      /* 播放时长限制,不论多少次,最长播放durationTimes这么长的时长结束播放任务(单位:s) */
}wpConfigData_t;


/**
 * @brief wp 配置初始化
 * 
 * @return status_t OK/ERROR
 */
status_t wpConfigModuleInit();


/**
 * @brief wp 配置反初始化
 * 
 * @return status_t OK/ERROR
 */
status_t wpConfigModuleUninit();

/**
 * @brief 获取全部已加入配置中的设备数量
 * 
 * @return int32_t 
 */
int32_t wpInfoTotalNumberGetCb();

/**
 * @brief 重设index对应的模块配置项的配置
 * 
 * @param index 需要重设的模块配置项的index
 * @return status_t OK/ERROR
 */
status_t wpConfigReset(int32_t index);

void wpConfigModuleLockCb();
void wpConfigModuleUnlockCb();

/**
 * @brief 反馈当前ring的播放模式,0代表循环播放,非0代表次数
 * 
 * @return int32_t 
 */
int32_t wpGetRingPlayMode();

/**
 * @brief 通过index获取设备addrId
 * 
 * @param index    对应的配置index 
 * @param addr     缓存目标addrid 
 * @param size     缓存大小 
 * @return int32_t 
 */
status_t wpGetDeviceAddrId(int32_t index, char *addrId, int32_t size);


#ifdef __cplusplus
}
#endif

#endif
