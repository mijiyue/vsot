/**
 * @file propApi.h
 * @brief prop  对外提供的接口函数
 *
 * Prop 提供产品相关的属性信息，以标准配置文件的方式存储在config配置文件中。该模
 * 块下的配置全部是只读配置，外部修改的值，只针对当前生效。下次重启恢复
 * 默认值。出厂的时候，prop模块的配置参数，需要放在系统配置文件(default_sys_config.txt)。
 * 放在用户配置文件中，第一次加载后，保存配置的时候，prop模块
 * 因为只读不保存，导致模块信息丢失。default_sys_config.txt 是系统只读默认配置，
 * 只能通过升级的方式来修改默认值。
 *
 * @author Tony 创建于2015-11-30
 */
 
#ifndef _PROP_API_H_
#define _PROP_API_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RESET_ALL_TABLE    "Contact,CallLog,BlockedList,AllowedList,Sms,Memo,CallBarring,Group,HotspotExtension,HotspotGroup"
#define RESET_ALL_ETC      "ring,font,cert,permission,https,sips,openVpn,dot1x,mmiset,frameWork,language,menu,wallpaper,screensaver,logo,dssIcon"
#define PROP_INSUFFICIENT_ROM_EVENT_NAME "PROP_INSUFFICIENT_ROM_EVENT_NAME"
#define SNINFO_MAX_LEN 64
/**
 * @brief 枚举ROM的分区类型
 * ROM可以划分为系统分区和用户分区，
 * 获取ROM信息时可以指定是获取所有的信息还是某个分区的信息
 */
typedef enum
{
    SYS_ROM_DIR_DISK,  /*整个ROM相关的信息*/
    SYS_ROM_DIR_SYS,   /*ROM 下的系统分区，一般存放库文件等*/
    SYS_ROM_DIR_USER,  /*ROM 下的用户分区，一般存放用户数据*/

    SYS_ROM_DIR_MAX,   /*类型最大值，作为后面扩展*/
    
}sysRomPartition_e;

/**
 * @brief 获取RAM信息的回调函数定义
 * @param total RAM的总大小，单位字节
 * @parma free 剩余空闲的RAM大小，单位字节
 * @return OK/ERROR
 */
typedef status_t (*sysRamInfoGetCb)(unsigned long *total, unsigned long *memfree);

/**
 * @brief 获取ROM分区信息的回调函数定义
 * @param total partition 分区对应的ROM的总大小，单位字节
 * @param free  partition 分区对应的ROM的剩余空闲的大小，单位字节
 * @param partition ROM分区
 * @return OK/ERROR
 */
typedef status_t (*sysRomInfoGetCb)(unsigned long *total, unsigned long *memfree, sysRomPartition_e partition);

/**
 * @brief 获取最后运行时间信息的回调函数定义
 * @param lastUpTime 最后运行时间
 * @return OK/ERROR
 */
typedef status_t (*sysLastUpTimeInfoGetCb)(char *lastUpTime, int32_t bufLen);

/**
 * @brief 获取vlan传输速率的回调函数定义
 * @param vlanSpeed  vlan传输速率，单位Mbps
 * @return OK/ERROR
 */
typedef status_t (*sysVlanSpeedInfoGetCb)(unsigned long *vlanSpeed);

/**
 * @brief 获取sn信息的回调函数定义
 * @param snBuf sn信息
 * @param bufLen sn最大长度
 * @return OK/ERROR
 */
typedef status_t (*sysSnInfoGetCb)(char *snBuf, int32_t bufLen);

typedef struct 
{
    sysRamInfoGetCb ramCb; /*获取RAM信息的回调*/
    sysRomInfoGetCb romCb; /*获取ROM信息的回调*/
    sysLastUpTimeInfoGetCb lastUpTimeCb; /*获取最后运行时间信息的回调*/
    sysVlanSpeedInfoGetCb vlanSpeedCb; /*获取最后运行时间信息的回调*/
    sysSnInfoGetCb snInfoCb; /*获取系统sn信息的回调*/
}sysInfoGetCbRegistry_t;


/**
 * @brief 获取系统支持的最大通话数
 * @param void
 * @return 返回支持的最大通话数
 */
int32_t propGetMaxCalls();

/**
 * @brief 获取dsskey默认优先显示的line的数量
 * @param void
 * @return 返回dsskey默认显示的line的数量
 */
int32_t propGetLineKeyMaxNums();

/**
 * @brief 获取产品支持的硬按键line的数量
 * @param void
 * @return 返回硬按键line的数量
 */
int32_t propGetHardLineNum();

/**
 * @brief 获取网络联系人存储的最大限制
 * @param void
 * @return 返回允许存储的网络联系人的最大数量
 */
int32_t propGetNetContactMaxNums();

/**
 * @brief 获取联系人存储的最大限制
 * @param void
 * @return 返回允许存储的联系人的最大数量
 */
int32_t propGetContactMaxNums();

/**
 * @brief 获取黑名单存储的最大限制
 * @param void
 * @return 返回允许存储的黑名单的最大数量
 */
int32_t propGetBlacklistMaxNums();

/**
 * @brief 获取限制呼出号码存储的最大限制
 * @param void
 * @return 返回允许存储的限制呼出号码的最大数量
 */
int32_t propGetCallBarringMaxNums();

/**
 * @brief 获取白名单支持的最大数量
 * @param void 
 * @return 返回允许存储的白名单的最大数量
 */
int32_t propGetWhitelistMaxNums();

/**
 * @brief 获取通话记录的最大存储数量
 * @param void
 * @return 返回通话记录允许的最大存储数量
 */
int32_t propGetCallLogMaxNums();

/**
 * @brief 获取短消息的允许的最大存储数量
 * @param void
 * @return 返回短消息的最大存储数量
 */
int32_t propGetMessageMaxNums();

/**
 * @brief 获取联系人分组存储的最大限制
 * @param void
 * @return 返回允许存储的联系人分组的最大数量
 */
int32_t propGetContactGroupMaxNums();

/**
 * @brief 获取设备SIP线路数量，最大值为10
 * @return 如果产品未定制，返回默认值4
 */
int32_t propSipLineNumGet();

/**
 * @brief 获取设备默认铃声数目
 * @return 如果产品未定制，返回默认值10
 */
int32_t propGetDefaultRingNums();

/**
 * @brief 获取网页ROMFS的存放路径
 * @return 如果产品未定制，返回默认路径"."
 */
const char *propGetRomfsPath();

/**
 * @brief 获取网页存放的目录名称
 * @return 如果产品未定制，返回平台默认的名称"romfs"。
 */
const char *propGetRomfsName();

/**
 * @brief 获取网页支持注册外部的访问路径
 * @return 如果产品未定制，返回平台默认的名称"/etc/default/mmiset"。
 */
const char *propGetExternalPath();

/**
 * @brief 获取按键映射表
 * @return 如果产品未定制，返回默认值"./keymaps.txt"。
 */
const char *propGetKeyMapsFile();

/**
 * @brief 获取系统标准键表
 * @return 如果产品未定制，返回默认值"./syskeys.txt"。
 */
const char *propGetSysKeyFile();

/**
 * @brief 获取录音文件的存放路径
 * @return 如果产品未定制，返回默认值"./record"。
 */
const char *propGetRecordFilePath();

/**
 * @brief 获取设备显示的型号
 * @return 返回显示型号的字符串首地址
 */
const char *propGetDisplayModel();

/**
 * @brief 获取设备型号，最大长度由宏MODEL_LEN_MAX定义
 * @return 如果产品未定制型号，返回平台默认的型号名字"vCore"。
 */
const char *propGetDeviceModel();

/**
 * @brief 获取设备系列名字，最大长度由宏SERIES_LEN_MAX定义
 * @return 如果产品未定制型号，返回默认值"V"。
 */
const char *propGetDeviceSeries();

/**
 * @brief 获取设备供应商，最大长度由宏VENDOR_LEN_MAX定义
 * @return 如果产品未定制型号，返回平台默认值"Fanvil"。
 */
const char *propGetDeviceVendor();

/**
 * @brief 获取设备系统名称，最大长度由宏SYSTEM_NAME_LEN_MAX定义
 * @return 如果产品未定制型号，返回空。
 */
const char *propGetSystemName();

/**
 * @brief 获取设备版本号前缀，最大长度由宏VERSION_TITLE_LEN_MAX定义
 * @return 如果产品未定制型号，返回空。
 */
const char *propGetVersionTitle();

/**
 * @brief 获取设备描述信息，最大长度由宏SYSTEM_DESCRIPTION_LEN_MAX定义
 * @return 如果产品未定制型号，返回空。
 */
const char *propGetSystemDescription();


/**
 * @brief 获取设备功耗，最大长度由宏POWER_CONSUMPTION_LEN_MAX定义
 * @return 如果产品未定制型号，返回空。
 */
const char *propGetPowerConsumption();

/**
 * @brief 获取设备软件版本，最大长度由宏VERSION_LEN_MAX定义
 * @return 如果未读取到产品的软件版本号，返回平台的版本号
 */
const char *propGetSoftwareVersion();

/**
 * @brief 获取设备硬件版本，最大长度由宏VERSION_LEN_MAX定义
 * @return 如果未读取到产品的硬件版本号，返回空
 */
const char *propGetHardwareVersion();

/**
 * @brief 获取平台版本，最大长度由宏VERSION_LEN_MAX定义
 * @return 一定可以返回正确的值。
 */
const char *propGetPlatformVersion();

/**
 * @brief 获取vcore版本
 */
const char *propGetVcoreVersion();

/**
 * @brief 获取Linux内核的版本号，最大长度由宏VERSION_LEN_MAX定义
 * @return 如果未读取到或者不是Linux系统，返回空
 */
const char *propGetLinuxKernelVersion();

/**
 * @brief 获取Android的版本号，最大长度由宏VERSION_LEN_MAX定义
 * @return 如果未读取到或者不是Android系统，返回空
 */
const char *propGetAndroidVersion();

/**
 * @brief 获取设备构建时间，最大长度由宏BUILD_DATE_LEN_MAX定义
 * @return 如果未读取到产品的构建时间，返回平台的构建时间
 */
const char *propGetBuildDateTime();

/**
 * @brief 获取通用配置文件的文件名
 * @return 如果产品未定制，按规则生成该文件名
     * 格式(加后缀名一共15位):xxxxxxxxxxx.cfg  
     *          第一位，公司名字首字母，
     *          第二三位，终端系列名，
     *          第四到七位，终端型号 
     *          第八到十一位，预留
 */
const char *propGetCommonCfgFileName();

/**
 * @brief 获取序列号
 * @return 如果产品未定制，按规则生成该序列号
     *格式(32位):AA BBBBBB CCCC DDD E FFFFFFFFFFFFFFFF 
     *          前面16位沿用电信的定义，非电信版本，用全0代替,
     *          AA（2）:00
     *          BBBBBB（6）:000000 
     *          CCCC（4）:0000 
     *          DDD（3）:000 
     *          E（1）:0
     *          FFFFFFFFFFFFFFFF（16）:(GGGG HH IIII JJJJJJ)
     *          GGGG（4）:0000
     *          HH（2）:终端系列名
     *          IIII（4）:终端型号
     *          JJJJJJ（6）:MAC地址
     *  例如:00000000000000000000000000000000
     *       000000000000000000000D0800000000
 */
const char *propGetSerialNumber();

/**
 * @brief 获取HTTP user agent，最大长度由宏HTTP_USER_AGENT_LEN_MAX定义
 * @param value 保存userAgent信息的buffer
 * @param size 参数value的大小
 * @return 如果产品未定制，按规则生成
 */
int32_t propGetHttpUserAgent(char *value, int32_t size);

/**
 * @brief 获取SIP user agent，最大长度由宏USER_AGENT_LEN_MAX定义
 * @param value 保存userAgent信息的buffer
 * @param size 参数value的大小
 * @return 如果产品未定制，用sip默认格式
 */
int32_t propGetSipUserAgent(char *value, int32_t size);

/**
 * @brief 获取是否支持联系人头像
 * @return 0:不支持； 1:支持
 */
int32_t propGetSupportContactImage();

/**
* @brief prop模块初始化，产品相关的参数信息
*
*/
void propInit();

/**
* @brief prop模块卸载
*
*/
void propUninit();

/**
* @brief prop模块通过指定的item，返回int型值
* @param itemName 配置项名称，可以在config模块找到所有配置项的宏定义值
* @param defaultValue 调用者设置的默认值
* @return 对应的int值，如果没有查找到，返回defaultValue值
*/
int32_t propGetInteger(const char *itemName, int32_t defaultValue);

/**
* @brief prop模块通过指定的item，返回char *型值
* @param itemName 配置项名称，可以在config模块找到所有配置项的宏定义值
* @param valueBuf 保存查找到配置项的值buf
* @param bufLen 保存查找到配置项的值buf的长度
* @param defaultValueBuf 默认值buf
* @return 对应的int值，如果没有查找到，返回defaultValueBuf值
*/
/*废弃这个接口，加一个带valueBuf长度的接口propGetString2*/
void propGetString(const char *itemName, char *valueBuf, const char *defaultValueBuf);
void propGetString2(const char *itemName, char *valueBuf, int32_t bufLen, const char *defaultValueBuf);

/**
 * @brief 获取支持的单个铃声文件的大小的最大值
 * @param void
 * @return 返回系统支持的单个铃声文件的大小的最大值
 */
int32_t propGetRingFileMaxSize();

/**
 * @brief 获取支持的铃声文件个数的最大值
 * @param void
 * @return 返回系统支持的铃声文件个数的最大值
 */
int32_t propGetRingFilesMaxNums();


/**
 * @brief 获取系统的RAM信息
 * @param total 保存获取到RAM的总大小，单位KB
 * @param memfree  保存获取到的RAM剩余空闲的大小，单位KB
 * @return 获取成功返回OK，否则返回ERROR。需要检查返回值
 */
status_t propGetSystemRamInfo(unsigned long *total, unsigned long *memfree);

/**
 * @brief 根据partition获取对应的ROM信息
 * @param total 保存获取到的partition对应的ROM总大小，单位KB
 * @param memfree  保存获取到的partition对应的ROM剩余空闲的大小，单位KB
 * @param partition 表示获取哪一个分区的信息
 * @return 获取成功返回OK，否则返回ERROR。需要检查返回值
 */
status_t propGetSystemRomInfo(unsigned long *total, unsigned long *memfree, sysRomPartition_e partition);

/**
 * @brief 获取最后运行时间信息的回调函数定义
 * @param lastUpTime 最后运行时间
 * @return OK/ERROR
 */
status_t propGetLastUpTimeInfo(char *lastUpTime, int32_t bufLen);

/**
 * @brief 获取系统sn字符串的回调函数定义
 * @param snBuf 系统sn信息
 * @param bufLen sn信息最大长度
 * @return status_t OK/ERROR
 */
status_t propGetSnInfo(char *snBuf, int32_t bufLen);

/**
 * @brief 获取vlan传输速率的回调函数定义
 * @param vlanSpeed  vlan传输速率，单位Mbps
 * @return OK/ERROR
 */
status_t propGetVlanSpeedInfo(unsigned long *vlanSpeed);

/**
 * @brief 获取rom空间是否不足
 * @param reuslt 可用空间少于10%设置为TRUE
 * @return OK/ERROR
 */
status_t propRomIsInsufficient(bool_t *result);

/**
 * @brief 获取系统信息的回调注册接口
 * 系统信息比如RAM大小，由产品通过此接口注册进来，供其他模块使用
 * @param sysCbRegistry 回调函数集合
 * @return OK/ERROR
 */
status_t propSysInfoGetCbRegister(sysInfoGetCbRegistry_t *sysCbRegistry);

/**
 * @brief 获取网页清除数据库表的能力集
 * @return 如果产品未定制，返回默认全部表
 */
const char *propGetresetTableAggregate();

/**
 * @brief 获取网页清除ETC文件的能力集
 * @return 如果产品未定制，返回默认全部
 */
const char *propGetresetEtcAggregate();

/**
 * @brief 获取从mac服务器获取mac地址的数量
 * @return 
 */
int32_t propGetMacNumber();

/**
 * @brief 获取网页Dsskey按键配置输入的最大数量。
 */
int32_t propGetDsskeyInputMaxNums();

typedef status_t (*propProductInfoGetFuncPtr)(char *buf, size_t size);

typedef struct
{
    propProductInfoGetFuncPtr hwVerGetCb;
    propProductInfoGetFuncPtr ubootVerGetCb;
    propProductInfoGetFuncPtr serialNumGetCb;
}propProductInfoCbSet_t;

/**
 * @brief 获取产品版本号
 */
extern status_t propProductInfoCbSetRegister(propProductInfoCbSet_t *cbSet);

extern const char *propGetUbootVersion(void);
extern status_t propGetProductSerialNum(char *buf, size_t size);

/**
 * @brief 获取设备支持的铃声文件后缀
 * @param dstRingSuffix 存储可支持音频文件后缀；内容举例: *.wav|*.mp3
 * @param length dstRingSuffix长度
 * @return ERROR/OK
 */
status_t propGetSupportedRingFileSuffix(char *dstRingSuffixBuf, int32_t length);

/**
 * @brief 获取设备支持的铃声升级文件后缀
 * @param dstUpgradeFileSuffix 存储可支持的文件后缀; 内容举例: *.wav|*.tar.gz
 * @param length dstUpgradeFileSuffix长度
 * @return ERROR/OK
 */
status_t propGetSupportedRingUpgradeFileSuffix(char *dstUpgradeFileSuffixBuf, int32_t length);



/**
 * @brief 获取设备支持最大个呼数量
 * @return 个呼数量
 */
int32_t propIndividualCallContactMaxNumGet();

/**
 * @brief 获取设备支持最大组呼数量
 * @return 组呼数量
 */
int32_t propGroupCallContactMaxNumGet();

/**
 * @brief 获取led亮度调节范围的最大值和最小值
 */
status_t propLuminanceRangeGet(int32_t *minLuminance, int32_t *maxLuminance);

#ifdef __cplusplus
}
#endif

#endif
