/**
 * @file puiApi.h
 * @brief 平台UI，包括power led 等的处理
 * @author Candy 2016-05-30
 */
#ifndef _PUI_API_H_
#define _PUI_API_H_

#include "mtApi.h"
#include "coreBaseTypes.h"
#include "coreBaseDefs.h"
#include "ulist.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define  PUI_POWERLED_REPORT_NAME    "PUI_POWERLED_REPORT_NAME"
#define  PUI_KEYLED_REPORT_NAME      "PUI_KEYLED_REPORT_NAME"
#define PUI_XML_TITLE_LEN   32

/**
 * @brief 硬按键灯的类型
 */
typedef enum
{
    PUI_KEYLED_HANDFREE,  /*手柄灯*/
    PUI_KEYLED_HEADSET,   /*耳机灯*/
    PUI_KEYLED_MUTE,      /*mute灯*/
    PUI_KEYLED_MWI,       /*mwi灯*/
    
}puiKeyLedType_e;

typedef struct
{
    bool_t state;  /*状态有无*/
    
}puiKeyLedState_t;

/**
 * @brief 上报给UI的硬按键灯的状态
 */
typedef struct
{
    puiKeyLedType_e type;

    union
    {
        puiKeyLedState_t keyState;
    }u;
    
}puiKeyLedStateChanged_t;

/**
 * @brief 屏保xml字段类型
 */
typedef enum
{
    SCREENSAVER_TYPE_TITLE,         /**<@brief FanvilIPPhoneCustomScreenSaver字段*/
    SCREENSAVER_TYPE_SYSTEM_TIME,   /**<@brief SystemTime字段*/
    SCREENSAVER_TYPE_SYSTEM_DATE,   /**<@brief SystemDate字段*/
    SCREENSAVER_TYPE_SYSTEM_ICON,   /**<@brief SystemIcon字段*/
    SCREENSAVER_TYPE_SIP_STATUS,    /**<@brief SIPStatus字段*/
    SCREENSAVER_TYPE_LINE,          /**<@brief Line 字段*/
    SCREENSAVER_TYPE_IMAGE_LOGO,    /**<@brief ImageLogo 字段*/
    SCREENSAVER_TYPE_IMAGE_BACKGROUND,  /**<@brief ImageBackground 字段*/
}puiXmlScreensaverType_e;

/**
 * @brief 屏保xml文件line字段信息
 */
typedef struct
{
    char size[PUI_XML_TITLE_LEN];   /**<@brief 编辑文本的大小*/
    char align[PUI_XML_TITLE_LEN];  /**<@brief 编辑文本的水平显示位置*/
    char color[PUI_XML_TITLE_LEN];  /**<@brief 编辑文本的颜色*/
    char text[URL_LEN_MAX];         /**<@brief 编辑文本的内容*/
}puiScreensaverLineInfo_t;


/**
 * @brief 屏保xml文件信息
 */
typedef struct
{
    puiXmlScreensaverType_e type;       /**<@brief 屏保xml字段类型，xml解析时用到*/
    int32_t deep;                       /**<@brief xml字段的层数，xml解析时用到*/
    int32_t lineSpacing;                /**<@brief 不同行之间的垂直距离*/
    int32_t refreshTime;                /**<@brief 设置XML刷新时间*/
    char systemTime[PUI_XML_TITLE_LEN]; /**<@brief 是否显示时间*/
    char systemDate[PUI_XML_TITLE_LEN]; /**<@brief 是否显示日期*/
    char systemIcon[PUI_XML_TITLE_LEN]; /**<@brief 是否显示logo*/
    char sipStatus[PUI_XML_TITLE_LEN];  /**<@brief 是否显示SIP的注册状态*/
    char imageLogo[URL_LEN_MAX];        /**<@brief 指定屏保logo的图片*/
    char imageBackground[URL_LEN_MAX];  /**<@brief 图像源*/
    ulist_t *lineInfoList;              /**<@brief 文本行属性链表*/
}puiXmlScreensaverInfo_t;

/**
 * @brief 根据话机状态获取电源灯配置值
 * @param void
 * @return 返回电源灯的状态
 */
int32_t puiPowerLedGetValue(int32_t *color);

/**
 * @brief 设置进入屏保时的状态
 * @param state 如果进入屏保 就设为TRUE
 * @return void
 */
void puiPowerLedPowerSavingStateSet(bool_t state);

/**
 * @brief 设置DND状态
 * @param state 如果开启DND就设为TRUE
 * @return void
 */
void puiPowerLedDndStateSet(bool_t state);

/**
 * @brief 平台UI模块的初始化，入口
 * @param void
 * @return 无
 */
void puiModuleInit();

/**
 * @brief 平台UI模块的取消初始化函数
 * @param void
 * @return 无
 */
void puiModuleUnInit();

/**
 * @brief 版本升级开始时的处理
 * @param void
 * @return 无
 */
void puiPowerLedFirmwareUpgradeBegin();

/**
 * @brief 版本升级结束时的处理
 * @param void
 * @return 无
 */
void puiPowerLedFirmwareUpgradeFinish();

typedef status_t (*puiScreensaverCb)(puiXmlScreensaverInfo_t *info);

/**
 * @brief 注册屏保处理的回调
 * @param cb 屏保处理的回调
 * @return 无
 */
void puiScreensaverProcessRegister(puiScreensaverCb cb);

/**
 * @brief 下载屏保的xml文件
 * @param char *url 需要下载的xml文件url
 * @return 下载结果
 */
mtUpdateResult_e puiScreensaverXmlDownLoad(char *url);

/**
 * @brief puiXmlScreensaverInfo_t 数据类型的资源释放
 * @param info puiXmlScreensaverInfo_t的指针
 * @return 无 
 */
void puiXmlScreensaverInfoFree(puiXmlScreensaverInfo_t *info);

#ifdef __cplusplus
}
#endif

#endif

