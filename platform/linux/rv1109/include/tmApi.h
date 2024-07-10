/**
 * @file  tmApi.h
 *
 * @brief  Time Manager API
 *
 * 提供时间管理的接口，时间管理，包括手动设置时间，利用SNTP获取时间，以及通过SIP
 * 获取时间等，目前的策略是，无论何种情况下，手动设置时间都可以即时生效，但是如
 * 果没有关闭SNTP或者通过SIP同步时间，那么SNTP或者SIP下一次同步的时间，会将手动
 * 设置的时间覆盖掉。如果开启了SIP同步时间，并且成功通过SIP同步了时间，那么即使
 * 开启了SNTP同步时间功能,SNTP也不会去同步时间，即SIP的优先级高于SNTP。
 * timeZone  时区值 -44~+56 (-11~+14, 每15分钟调整一次)
 */

#ifndef _TM_API_H_
#define _TM_API_H_

#include "coreBaseDefs.h"
#include "coreBaseTypes.h"
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

#define VCORE_TMSET_EVENT      "VCORE_TMSET_EVENT"
#define VCORE_TIME_ZONE_SET_EVENT "VCORE_TIME_ZONE_SET_EVENT"
#define IS_LEAP_YEAR(year) ((year % 4 == 0) && (year % 100 != 0)) || (year % 400 == 0)

/**
 * @brief 设置夏令时获取的方式
 */
typedef enum
{
    DST_DISABLED,  /**< @brief 关闭夏令时功能 */ 
    DST_AUTO,      /**< @brief 自动调整夏令时 */ 
    DST_MANUALLY,  /**< @brief 手动设置夏令时 */ 
    
}dstType_e;

/**
 * @brief 设置夏令时计算的方式
 */
typedef enum
{
    DST_NOT_USE = 0,  /**< @brief 不需要设置夏令时计算规则 */ 
    DST_BY_DAY,       /**< @brief 按照日期计算夏令时的起止时间 */ 
    DST_BY_WEEK       /**< @brief 按照周计算夏令时的起止时间 */ 
}dstRuleMode_e;

/**
 * @brief 设置时间的来源
 */
typedef enum
{
    TIME_SOURCE_SIP,   
    TIME_SOURCE_SNTP,   
    TIME_SOURCE_DHCP,   
    TIME_SOURCE_MANUAL,  
    TIME_SOURCE_VERSION,   
    TIME_SOURCE_SYS,  
    TIME_SOURCE_RTC,
}tmSourceType_e;

/**
* @brief 时间比较结果类型
*/
typedef enum
{
    TIME_EARLIER,
    TIME_SAME,
    TIME_LATTER,
}tmCompareType_e;

/**
 * @brief 同步SIP的时间，如果解析成功，就会进行设置(正常来说，解析部分不应该
 放在本模块，但因为历史原因及为了处理简单，将解析也放置在本模块了)。本模块因为
 要处理SNTP及SIP同步时间的优先级，所以不能让SIP模块直接解析完，通过OSA的接口进
 行设置，而是需要通过本接口进行设置。
 * @return 正常释放返回OK, 否则返回ERROR
 */
status_t tmParseSipDate(char *value);

/**
 * @brief 用日期格式的时间设置系统时间
 * @return 正常释放返回OK, 否则返回ERROR
 */
status_t tmSetTimeByVersionDate(char *date, int32_t tzSecOffset);

/**
 * @brief SIP模块已经关闭了时间同步，重新启用sntp的策略
 * @return 无
 */
void tmStopSipDate();

/**
 * @brief 获取总的时区数量(合并时区相同的location后的数量)
 * @return 正常释放返回OK, 否则返回ERROR
 */
int32_t tmTzTotalNumGet();

/**
 * @brief 加载所有时区及地区的夏令时表
 * @param langTag 加载对应语言的地区表
 * @return 成功返回OK, 失败返回ERROR
 */
status_t tmTzLocationTblLoad(char *langTag);

/**
 * @brief 返回某一个时区在table里的索引值
 */
int32_t tmTzIndexGetTzValue(int32_t tz);

/**
 * @brief 返回tzMap里的时区值(timeZone), index从0到tmTzTotalNumGet()
 */
int32_t tmTzValueGetTzIndex(int32_t index);

/**
 * @brief 根据timezone获取这个时区上有多少location
 * @param timeZone  时区值 -44~+56 (-11~+14, 每15分钟调整一次)
 * @return 返回在timezone内的location数量或者0
 */
int32_t tmTzLocTotalNumGet(int8_t timeZone);

/**
 * @brief 获取对应时区及地区的索引获取国家或者城市的文字描述
 * @param tzInd 时区的索引值(-44~+56)
 * @param locInd 地区的索引值,及在某一个时区上的第几个地区，从1开始
 * @param city 用于存放国家描述的buffer
 * @param citySize 用于存放国家描述的buffer的长度
 * @param country 用于存放城市描述的buffer
 * @param cntySize 用于存放城市描述的buffer的长度
 * @return 正常释放返回OK, 否则返回ERROR
 */
status_t tmTzLocDescGet(int8_t tzInd, uint8_t locInd, 
    char *city, int32_t citySize, char *country, int32_t cntySize);

/**
 * @brief 获取当前时区的文字描述
 * @param tz 时区的索引值
 * @param tzStr 用于存放时区描述的buffer
 * @param size 用于存放时区描述的buffer的长度
 * @return 无
 */
void tmTzDescGet(int tz, char *tzStr, int size);

/**
 * @brief 获取设置系统环境所需时区的文字描述
 * @param tz 时区的索引值
 * @param tzStr 用于存放时区描述的buffer
 * @param size 用于存放时区描述的buffer的长度
 * @return 无
 */
void tmTzPathGet(int tz, char *tzStr, int size);

/**
 * @brief 获取当前所选的时区的值
 * @return 返回当前所选的时区的值
 */
int32_t tmCfgTzValueGet();

/**
 * @brief 获取当前所选的地区的值
 * @return 返回当前所选的地区的值
 */
int32_t tmCfgDstLocationGet();

/**
 * @brief 获取当前所选的夏令时的模式
 * @return 返回当前所选的夏令时的模式
 */
dstType_e tmCfgDstTypeGet();

/**
 * @brief 根据当前所选的时区和地区获取夏令时规则
 * @param mode 获取当前夏令时的模式
 * @param offset 需要释放的port值
 * @param sMonth 获取当前夏令时的起始月
 * @param sWeek 获取当前夏令时的起始周(只对于按周计算夏令时的模式有效)
 * @param sWeekDay 获取当前夏令时的起始日(按日模式)或者星期几(按照模式)
 * @param sHour 获取当前夏令时的起始小时
 * @param eMonth 获取当前夏令时的结束月
 * @param eWeek 获取当前夏令时的结束周(只对于按周计算夏令时的模式有效)
 * @param eWeekDay 获取当前夏令时的结束日(按日模式)或者星期几(按照模式)
 * @param eHour 获取当前夏令时的结束小时
 * @return 正常释放返回OK, 否则返回ERROR
 */
status_t tmTzLocDstRuleGet(dstRuleMode_e *mode, int8_t *offset,
    uint8_t *sMonth, int8_t *sWeek, uint8_t *sWeekDay, uint8_t *sHour,
    uint8_t *eMonth, int8_t *eWeek, uint8_t *eWeekDay, uint8_t *eHour);

/**
 * @brief 获取sntp客户端状态
 */
bool_t tmSntpClientStatusGet();

/**
 * @brief 设置sntp客户端状态
 */
void tmSntpClientStatusSet(bool_t status);

/**
 * @brief tm内部设置时间的接口
 */
status_t tmSettingTime(struct timespec *sntpTime);

/**
 * @brief 手动设置时间接口
 */
status_t tmSettingTimeManual(int32_t year, int32_t mon, int32_t day, int32_t hour, int32_t min, int32_t sec, int32_t secOffset);

/**
 * @brief 设置时区的接口
 */
status_t tmSettingTimeZone(char *tzString);

/**
 * @brief 获取sntp服务器的接口
 */
status_t tmGetSntpServer(const char *pServerAddr, int32_t timeout, struct timespec *sntpTime);

/**
 * @brief 初始化Time Manager模块
 * @return 成功返回OK, 失败返回ERROR
 */
status_t tmModuleInit();

/**
 * @brief 注销Time Manager模块
 * @return 成功返回OK, 失败返回ERROR
 */
status_t tmModuleUnInit();


/****************** 产品注册相关接口 *************************/


/**
 * @brief 设置时间的回调定义
 */
typedef status_t (*tmTimeSettingCb)(struct timespec *sntpTime, int32_t dstOffsetSec);

/**
 * @brief 设置时间的回调定义
 * @param secOffset 时区
 */
typedef status_t (*tmTimeSettingManualCb)(int32_t year, int32_t mon, int32_t day, int32_t hour, int32_t min, int32_t sec, int32_t secOffset);

/**
 * @brief 设置时区的回调定义
 */
typedef status_t (*tmTimeZoneSettingCb)(char *tzString);

/**
 * @brief 获取sntp服务器的回调定义
 */
typedef status_t (*tmTimeSntpServerGetCb)(const char *pServerAddr, int32_t timeout, struct timespec *sntpTime);


/**
 * @brief 外部注册给tm的回调接口函数数据结构
 */
typedef struct 
{
    tmTimeSettingCb tmTimeSetting;
    tmTimeSettingManualCb tmTimeManualSetting;
    tmTimeZoneSettingCb tmZoneSetting;
    tmTimeSntpServerGetCb tmSntpServerGet;
}tmCbRegistry_t;


/**
 * @brief tm模块的回调注册接口
 * @param cbRegistry 存储注册的回调信息
 * @return OK/ERROR
 */
status_t tmTimeCbRegister(tmCbRegistry_t *cbRegistry);

/* 获取时间来源接口 */
tmSourceType_e tmSettingSourceGet();

/* 设置时间来源接口 */
void tmSettingSourceSet(tmSourceType_e source);

typedef status_t (*tmSyncRtcTimePtr)(void);

typedef struct
{
    tmSyncRtcTimePtr tmSyncRtcToSysTimeCb;
    tmSyncRtcTimePtr tmSyncSysTimeToRtcCb;
}tmSyncRtcTime_t;

status_t tmSyncRtcTimeRegister(tmSyncRtcTime_t *reg);
void tmSyncRtcTimeUnregister(void);

/**
 * @brief 获取当前系统的时区描述信息
 * 
 * @param buf 存储信息的空间
 * @param size buf大小
 * @return status_t 
 */
status_t tmTzVariableGet(char *buf, size_t size);

/**
 * @brief 获取当前的夏令时相对于当前话机系统时间的偏移秒数
 * @param time 用于计算time时刻的时间的时间偏移值
 * 
 * @return int32_t 返回偏移的秒数
 */
int32_t tmGetDSTOffsetSec(uint32_t time);

/**
 * @brief 解析获取时区、夏令时起始结束事件
 * @param src 待解析TZ字符串
 * @param tzId 转换后的tzId
 * @return OK/ERROR
 */
status_t tmDhcpTimeOptionRultGet(char *src, int32_t *tzId, int32_t *sMonth, int32_t *sWeek, int32_t *sWeekDay, 
    int32_t *sHour, int32_t *eMonth, int32_t *eWeek, int32_t *eWeekDay, int32_t *eHour);

#ifdef __cplusplus
}
#endif

#endif
