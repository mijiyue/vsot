/**
 * @file pfmLine.h
 * @brief pfm模块对外提供的线路信息获取接口
 * @author songjupo 2016-03-27
 */
 
#ifndef _PFM_LINE_H_
#define _PFM_LINE_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif
/* 获取线路信息时支持的选项 */
#define PFM_PROTO_LINE      1<<0        /* 保留协议线路，例如SIP1~N */
#define PFM_P2P_LINE        1<<1        /* 保留点到点线路，例如SIP Dialpeer、Mcast Dialpeer */
#define PFM_AUTO_LINE       1<<2        /* 保留Auto线路 */

/* 线路显示信息支持的通配符 */
#define PFM_LINE_KEY        "$line"     /* 替换为外线值，例如 -1~N */
#define PFM_INSTANCE_KEY    "$instance" /* 替换为协议线路值，例如SIP1 SIP2 */
#define PFM_PROTO_KEY       "$protocol" /* 替换为协议名，例如SIP、MCAST */
#define PFM_NAME_KEY        "$name"     /* 替换为线路的名字，根据默认优先级规则获取线路信息，server name>display name>number */


/**
 * @brief 获取Auto线路的外线值
 * @param 无
 * @return Auto线路的外线值
 */
int32_t pfmGetAutoLineValue();

/**
 * @brief 获取系统定义的非法线路外线值
 * @param 无
 * @return 非法线路的外线值
 */
int32_t pfmGetInvalidLineValue();

/**
 * @brief 获取线路显示信息，根据配置Line Display Format:格式化显示信息
 * @param line 外线参数
 * @param info 用于保存显示信息的字符串，注意此参数要足够大以保存格式化后的参数信息
 * @param size info字符串的大小，防止赋值越界
 * @return 无
 */
void pfmGetLineDisplayInfo(int32_t line, char *info, int32_t size);

/**
 * @brief 获取系统中可以在拨号时选择的线路数量
 * @param 无
 * @return 可以拨号选择的线路数量
 */
int32_t pfmGetDialableLineNum();

/**
 * @brief 根据索引参数获取系统中可以拨号选择的线路外线值，此接口需要用pfmGetDialableLineNum配合使用
 * @param index 要获取的线路在可拨号线路列表中的索引值(0~N)
 * @return 对应线路的外线值
 */
int32_t pfmGetDialableLineByIndex(int32_t index);

/**
 * @brief 获取系统中dialpeer线路的数量
 * @param 无
 * @return dialpeer线路的数量
 */
int32_t pfmGetDialPeerLineNum();

/**
 * @brief 根据索引参数获取系统中dialpeer的外线值，此接口需要用pfmGetDialPeerLineNum配合使用
 * @param index 要获取的dialpeer的索引值(0~N)
 * @return 对应索引dialpeer线路的外线值
 */
int32_t pfmGetDialpeerLineByIndex(int32_t index);

/**
 * @brief 获取系统中支持的协议数量
 * @param 无
 * @return 返回可用的协议个数
 */
int32_t pfmGetSysProtocolNum();

/**
 * @brief 根据索引参数获取系统的协议值，此接口需要用pfmGetSysProtocolNum配合使用
 * @param index 要获取的协议的索引值(0~N)
 * @return 协议值
 */
int32_t pfmGetSysProtocolByIndex(int32_t index);

/**
 * @brief 检查线路是否属于指定的模式类型
 * @param line 要检查的线路值
 * @param mode 要匹配的线路类型(支持PFM_PROTO_LINE/PFM_P2P_LINE/PFM_AUTO_LINE 可以用|运算符进行或运算)
 * @return TRUE/FALSE
 */
bool_t pfmCheckLineMode(int32_t line, int32_t mode);


/**
 * @brief 根据协议值获取系统协议的名字
 * @param protocol 要获取的协议值
 * @return 协议的名字
 */
char *pfmGetSysProtocolName(int32_t protocol);

/**
 * @brief 检查特定协议是否支持p2p(dialpeer)
 * @param protocol 要检查的协议值
 * @return TRUE:协议支持p2p，FALSE:协议不支持p2p
 */
bool_t pfmCheckProtocolSupportP2p(int32_t protocol);

/**
 * @brief 根据mode参数获取指定类型的线路数量
 * @param mode 要获取的线路类型(支持PFM_PROTO_LINE/PFM_P2P_LINE/PFM_AUTO_LINE，可以用|运算符进行或运算)
 * @return 返回线路个数
 */
int32_t pfmGetLineNum(int32_t mode);

/**
 * @brief 根据索引参数和指定mode值获取指定索引的线路外线值，此接口需要用pfmGetLineNum配合使用
 * @param mode 要获取的线路类型(支持PFM_PROTO_LINE/PFM_P2P_LINE/PFM_AUTO_LINE，可以用|运算符进行或运算)
 * @param index 要获取的协议的索引值(0~N)
 * @return index对应线路的外线值
 */
int32_t pfmGetLineByIndex(int32_t mode, int32_t index);

/**
 * @brief 根据协议值检查当前系统是否支持此协议
 * @param protocol 协议类型值
 * @return TRUE:支持; FALSE:不支持
 */
bool_t pfmCheckProtocolSupported(int32_t protocol);

/**
 * @brief 获取IAX2协议在当前系统中的类型表示数值
 * @param 无
 * @return IAX2协议类型值
 */
int32_t pfmGetIax2ProtocolVal();

/**
 * @brief 获取SIP协议在当前系统中的类型表示数值
 * @param 无
 * @return SIP协议类型值
 */
int32_t pfmGetSipProtocolVal();

/**
 * @brief 获取组播协议在当前系统中的类型表示数值
 * @param 无
 * @return 组播协议类型值
 */
int32_t pfmGetMcastProtocolVal();

/**
 * @brief 获取RTSP协议在当前系统中的类型表示数值
 * @param 无
 * @return RTSP协议类型值
 */
int32_t pfmGetRTSPProtocolVal();

/**
 * @brief 根据线路获取对应的协议
 * @param line 外线值
 * @return line对应的协议值
 */
int32_t pfmGetProtocolByLine(int32_t line);

/**
 * @brief 获取指定协议上的线路数量，根据需要获取是否包括点到点线路(通过mode参数确定)
 * @param protocol 要获取的协议类型值
 * @param mode 要获取的线路类型(支持PFM_PROTO_LINE/PFM_P2P_LINE，可以用|运算符进行或运算)
 * @return 协议上的线路数量
 */
int32_t pfmGetProtocolInstanceNum(int32_t protocol, int32_t mode);

/**
 * @brief 线路名转换成当前产品的外线值，线路名表示有:SIP2、MCAST4等
 * @param lineName 线路名
 * @return 线路名对应的外线值
 */
int32_t pfmLineNameToLine(const char *lineName);

/**
 * @brief 根据外线值获得当前产品所对应的线路名，例如: 3-->SIP2、4-->SIP3等
 * @param line 外线值
 * @param name 保存线路名的buffer
 * @param size name的存储大小
 * @return 无
 */
void pfmLineToLineName(int32_t line, char *name, int32_t size);

/**
 * @brief PFM Line模块初始化
 * @param 无
 * @return 无
 */
void pfmLineModuleInit();

/**
 * @brief PFM Line模块销毁
 * @param 无
 * @return 无
 */
void pfmLineModuleUninit();

/**
 * @brief 获取协议p2p的线路
 * @param protocol 要检查的协议类型
 * @retrun 返回线路
 */
int32_t pfmGetProtocolP2PLine(int32_t protocol);

/**
 * @brief 获取线路所支持的默认端口号
 * @param line 要检查的线路
 * @param portStr 保存查到的端口号
 * @param len portStr大小
 * @retrun 返回线路
 */
void pfmGetLineDefaultPort(int32_t line, char *portStr, int32_t len);

#ifdef __cplusplus
}
#endif

#endif

