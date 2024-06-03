/**
 *@file storageReset.h
 *@brief 基于storage功能实现的清配置的接口
 *@author Chrissie 2016-5-26
 */
 
#ifndef _STORAGE_RESET_H_
#define _STORAGE_RESET_H_

#include "coreBaseTypes.h"

#ifdef __cplusplus
extern "C"
{
#endif

#define STORAGE_RESET_EVENT_NAME "STORAGE_RESET_EVENT_NAME"

typedef enum {
    /*factory reset*/
    STORAGE_RESET_ALL,       /**< 恢复出厂*/
    STORAGE_RESET_ALL_BUT_SAVE_CONF_RESERVE,    /**< @brief 恢复出厂但保存需要备份的配置*/

    /*config*/    
    STORAGE_RESET_CONFIG,    /**< 清配置文件*/  

    /*ctt*/
    STORAGE_RESET_ALLLIST,   /**< 清所有数据库文件*/
    STORAGE_RESET_CONTACT,   /**< 清电话本*/
    STORAGE_RESET_CALLLOG,   /**< 清通话记录*/
    STORAGE_RESET_BLACKLIST, /**< 清黑名单*/
    STORAGE_RESET_WHITELIST, /**< 清白名单*/
    STORAGE_RESET_MEMO,      /**< 清备忘录*/
    STORAGE_RESET_SMS,       /**< 清短信息*/
    STORAGE_RESET_DOORACCESS,/**< 清一键开门的设置*/
    STORAGE_RESET_CALLBARRING,      /**< 清限制呼出名单*/
    STORAGE_RESET_GROUP,     /**< 清群组*/
    STORAGE_RESET_HSMEXTENSION, /**< 清热点分机*/
    STORAGE_RESET_HSMGROUP, /**< 清热点分组*/

    /*etc*/
    STORAGE_RESET_RING,      /**< 清铃声*/
    STORAGE_RESET_FONT,      /**< 清字体*/
    
    STORAGE_RESET_CERT,      /**< 清证书*/
    STORAGE_RESET_CERT_PERMISSION,
    STORAGE_RESET_CERT_HTTPS,
    STORAGE_RESET_CERT_SIPS,
    STORAGE_RESET_CERT_OPENVPN,
    STORAGE_RESET_CERT_DOT1X,
    
    STORAGE_RESET_MMISET,
    STORAGE_RESET_MMISET_FRAMEWORK,
    STORAGE_RESET_MMISET_LANGUAGE,
    STORAGE_RESET_MMISET_MENU,
    STORAGE_RESET_MMISET_WALLPAPER,
    STORAGE_RESET_MMISET_SCREENSAVER,
    STORAGE_RESET_MMISET_LOGO,
    STORAGE_RESET_ICON_DSSICON,
    
    STORAGE_RESET_UNKNOWN,
}storageResetType_e;

/**
 * @brief 恢复出厂设置回调接口
 */
typedef status_t (*storageFactoryResetCb)();

/**
 * @brief 清数据库的回调接口
 */
typedef status_t (*storageDataBaseResetCb)(storageResetType_e type);

/**
 * @brief 清目录的回调接口
 */
typedef status_t (*storageEtcResetCb)(storageResetType_e type);

/**
 * @brief 清配置的回调接口
 */
typedef status_t (*storageConfigResetCb)();

/**
 * @brief 产品注册给storage的回调接口数据结构
 */
typedef struct 
{
    storageConfigResetCb clearCfg;
    storageEtcResetCb clearEtc;
    storageDataBaseResetCb clearDb;
    storageFactoryResetCb factoryReset;

}storageResetCbRegistry_t;

status_t storageResetCbRegister(storageResetCbRegistry_t *registry);

/**
 * @brief 恢复出厂设置及清配置文件等的统一接口
 * @param type 要清除的类型，包括恢复出厂，清配置文件，清数据库，清ETC目录等
 * @return OK/ERROR
 */
status_t storageReset(storageResetType_e type);

status_t storageResetAll(void);

#ifdef __cplusplus
}
#endif

#endif
