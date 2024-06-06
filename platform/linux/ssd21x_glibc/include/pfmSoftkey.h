/**
 * @file  pfmSoftkey.h
 * @brief SOFTKEY配置对外提供的接口
 * @author Candy 2016-04-08
 */

#ifndef _PFM_SOFTKEY_H_
#define _PFM_SOFTKEY_H_

#include "coreBaseTypes.h"
#include "coreKeyDefs.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MAX_SOFTKEY_NUMBER  (30+20)  //softDsskey最大20
#define MAX_SOFTKEY_LEN 32

typedef enum
{
    EXITKEY_ON_RIGHT = 1,          /*结束显示于右边*/
    EXITKEY_ON_LEFT = 2,           /*结束显示于左边*/
}softKeyExitStyle_e;



#define SOFTKEY_TAG_ACCEPT        "accept"  /*对应是按键就是 KEY_ACCEPT, 除特殊标注外，下同*/
#define SOFTKEY_TAG_AUDIO         "audio"
#define SOFTKEY_TAG_CANCEL        "cancel"
#define SOFTKEY_TAG_CAPSET        "capse"
#define SOFTKEY_TAG_FORWARD       "forward"
#define SOFTKEY_TAG_CALLRECORD    "clogs"
#define SOFTKEY_TAG_HISTORY       "history" /*这个等同于clogs，而且最好使用clogs，对应按键 KEY_CALLRECORD*/
#define SOFTKEY_TAG_CODEC         "codec"
#define SOFTKEY_TAG_CALLCOMPLETE  "complete"
#define SOFTKEY_TAG_CONFERENCE    "conf"
#define SOFTKEY_TAG_PHONEBOOK     "contact"
#define SOFTKEY_TAG_SDTMF         "dialpad"
#define SOFTKEY_TAG_DND           "dnd"
#define SOFTKEY_TAG_END           "end"     /*与 "exit" 等同，对应按键 KEY_EXIT*/
#define SOFTKEY_TAG_EDIT          "edit"
#define SOFTKEY_TAG_EXIT          "exit"
#define SOFTKEY_TAG_HOLD          "hold"
#define SOFTKEY_TAG_JOIN          "join"
#define SOFTKEY_TAG_CALLBACK      "lor"
#define SOFTKEY_TAG_MENU          "menu"
#define SOFTKEY_TAG_MUTE          "mute"
#define SOFTKEY_TAG_MWI           "mwi"
#define SOFTKEY_TAG_NEWCALL       "new"
#define SOFTKEY_TAG_NONE          "none"
#define SOFTKEY_TAG_NOTEPAD       "note"
#define SOFTKEY_TAG_OK            "ok"
#define SOFTKEY_TAG_PICKUP        "pickup"
#define SOFTKEY_TAG_REC           "record"
#define SOFTKEY_TAG_REC_PAUSE     "recPause"
#define SOFTKEY_TAG_REDIAL        "redial"
#define SOFTKEY_TAG_REJECT        "reject"
#define SOFTKEY_TAG_REPEAT        "repeat"
#define SOFTKEY_TAG_GROUPLISTEN   "listen"
#define SOFTKEY_TAG_AUTOREDIAL    "autoRedial"
#define SOFTKEY_TAG_RESUME        "resume"  /*对应KEY_HOLD*/
#define SOFTKEY_TAG_RELEASE       "rls"
#define SOFTKEY_TAG_SELECT        "select"
#define SOFTKEY_TAG_SEND          "send"
#define SOFTKEY_TAG_SPLIT         "split"
#define SOFTKEY_TAG_VIDEO         "video"
#define SOFTKEY_TAG_B_TRANSFER    "xfer"
#define SOFTKEY_TAG_DELETE        "delete"
#define SOFTKEY_TAG_SAVE          "save"
#define SOFTKEY_TAG_STATUS        "status"
#define SOFTKEY_TAG_PREV_ACCOUNT  "paccout"
#define SOFTKEY_TAG_NEXT_ACCOUNT  "naccout"
#define SOFTKEY_TAG_PREV_LINE     "pline"
#define SOFTKEY_TAG_NEXT_LINE     "nline"
#define SOFTKEY_TAG_PREV_CALL     "pcall"
#define SOFTKEY_TAG_NEXT_CALL     "ncall"
#define SOFTKEY_TAG_VOLUME_DOWN   "voldown"
#define SOFTKEY_TAG_VOLUME_UP     "volup"
#define SOFTKEY_TAG_REBOOT        "reboot"
#define SOFTKEY_TAG_RESET        "reset"
#define SOFTKEY_TAG_SMS           "sms"
#define SOFTKEY_TAG_MEMO          "memo"
#define SOFTKEY_TAG_CLEAR         "clear"
#define SOFTKEY_TAG_HEADSET       "headset"
#define SOFTKEY_TAG_SEARCH        "search"
#define SOFTKEY_TAG_OPEN          "open"
#define SOFTKEY_TAG_XML           "xml"
#define SOFTKEY_TAG_IN            "in"
#define SOFTKEY_TAG_OUT           "out"
#define SOFTKEY_TAG_MISSED        "missed"
#define SOFTKEY_TAG_2aB           "2aB"
#define SOFTKEY_TAG_LOCK          "lock"
#define SOFTKEY_TAG_BLIST         "blist"
#define SOFTKEY_TAG_WLIST         "wlist"
#define SOFTKEY_TAG_PAUSE         "pause"  /*对应KEY_HOLD*/
#define SOFTKEY_TAG_PRI_HOLD      "prihold"
#define SOFTKEY_TAG_NEXTDSS       "nextdss"
#define SOFTKEY_TAG_PREVDSS       "predss"
#define SOFTKEY_TAG_NET           "net"
#define SOFTKEY_TAG_CFWD          "cfwd"
#define SOFTKEY_TAG_RTP           "RTP"
#define SOFTKEY_TAG_DSS1          "dss1"
#define SOFTKEY_TAG_DSS2          "dss2"
#define SOFTKEY_TAG_DSS3          "dss3"
#define SOFTKEY_TAG_DSS4          "dss4"
#define SOFTKEY_TAG_DSS5          "dss5"
#define SOFTKEY_TAG_DSS6          "dss6"
#define SOFTKEY_TAG_DSS7          "dss7"
#define SOFTKEY_TAG_DSS8          "dss8"
#define SOFTKEY_TAG_DSS9          "dss9"
#define SOFTKEY_TAG_DSS10         "dss10"
#define SOFTKEY_TAG_DSS11         "dss11"
#define SOFTKEY_TAG_DSS12         "dss12"
#define SOFTKEY_TAG_DSS13         "dss13"
#define SOFTKEY_TAG_DSS14         "dss14"
#define SOFTKEY_TAG_DSS15         "dss15"
#define SOFTKEY_TAG_DSS16         "dss16"
#define SOFTKEY_TAG_DSS17         "dss17"
#define SOFTKEY_TAG_DSS18         "dss18"
#define SOFTKEY_TAG_DSS19         "dss19"
#define SOFTKEY_TAG_DSS20         "dss20"
#define SOFTKEY_TAG_DSS21         "dss21"
#define SOFTKEY_TAG_DSS22         "dss22"
#define SOFTKEY_TAG_DSS23         "dss23"
#define SOFTKEY_TAG_DSS24         "dss24"
#define SOFTKEY_TAG_DSS25         "dss25"
#define SOFTKEY_TAG_DSS26         "dss26"
#define SOFTKEY_TAG_DSS27         "dss27"
#define SOFTKEY_TAG_DSS28         "dss28"
#define SOFTKEY_TAG_DSS29         "dss29"
#define SOFTKEY_TAG_DSS30         "dss30"
#define SOFTKEY_TAG_TAMPER        "tamper"
#define SOFTKEY_TAG_HANDSET       "handset"
#define SOFTKEY_TAG_HANDFREE      "handfree"
#define SOFTKEY_TAG_OUTPUT_RESET  "outputReset"
#define SOFTKEY_TAG_UP            "up"
#define SOFTKEY_TAG_DOWN          "down"
#define SOFTKEY_TAG_LEFT          "left"
#define SOFTKEY_TAG_RIGHT         "right"
#define SOFTKEY_TAG_CONF_MANAGE   "manage"
#define SOFTKEY_TAG_CONF_REMOVE   "remove"
#define SOFTKEY_TAG_CONF_HOLD     "farHold"
#define SOFTKEY_TAG_CONF_FAR_MUTE "farMute"
#define SOFTKEY_TAG_CONF_FAR_MUTE_ALL   "farMuteAll"
#define SOFTKEY_TAG_ACOUS_SHIELD  "acousShield"
#define SOFTKEY_TAG_NOISE_CANCELLATION  "noiseCancellation"


typedef enum
{
    SOFTKEY_STATE_INVALID               = -1,
    SOFTKEY_STATE_IDLE                  = 0,
    SOFTKEY_STATE_TALKING               = 1,
    SOFTKEY_STATE_RING                  = 2,
    SOFTKEY_STATE_ALERTING              = 3,
    SOFTKEY_STATE_XFERALERTING          = 4,
    SOFTKEY_STATE_CONFERENCE            = 5,
    SOFTKEY_STATE_WAITING               = 6,
    SOFTKEY_STATE_ENDING                = 7,
    SOFTKEY_STATE_DIALER_PRE            = 8,
    SOFTKEY_STATE_DIALER                = 9,
    SOFTKEY_STATE_DIALER_XFER           = 10,
    SOFTKEY_STATE_DIALER_CFWD           = 11,
    
    SOFTKEY_DESKTOP_CLICK               = 12,
    SOFTKEY_DIALER_CLICK                = 13,
    SOFTKEY_RING_CLICK                  = 14,
    SOFTKEY_CALL_CLICK                  = 15,
    SOFTKEY_ALERTING_CLICK              = 16,
    SOFTKEY_DESKTOP_LONG_PRESS          = 17,
    //SOFTKEY_MODE                        = 17,
    
    /*android系列特有*/
    SOFTKEY_STATE_DIALER_CONF           = 18,
    SOFTKEY_STATE_DSSKEY_IDLE           = 19,
    SOFTKEY_STATE_DSSKEY_TALKING        = 20,
    SOFTKEY_STATE_DSSKEY_RINGING        = 21,
    SOFTKEY_STATE_DSSKEY_ALERTING       = 22,
    SOFTKEY_STATE_DSSKEY_XALERTING      = 23,
    SOFTKEY_STATE_DSSKEY_CONFERENCE     = 24,
    SOFTKEY_STATE_DSSKEY_ENDING         = 25,
    SOFTKEY_STATE_DSSKEY_DIALER_PRE     = 26,
    SOFTKEY_STATE_DSSKEY_DIALER_CALL    = 27,
    SOFTKEY_STATE_DSSKEY_DIALER_CFWD    = 28,
    SOFTKEY_STATE_DSSKEY_DIALER_XFER    = 29,
    SOFTKEY_STATE_DSSKEY_SELECT         = 30,
    
    SOFTKEY_STATE_MAX,
} SOFTKEY_STATE;

typedef struct 
{
    int32_t softkeyValue;              /*softkey对应的按键值*/
    char tag[MAX_SOFTKEY_LEN];         /*对应配置中softkey按键的存储字符,标识一个按键*/
    char display[MAX_SOFTKEY_LEN];     /*对应配置中softkey按键的显示字符,不是必须,UI 可以自己定义*/
    //Softkey_Attribute softkeyAttr;   /*softkey按键属性:不显示，显示，显示置灰不可用*/
}softkey_t;

typedef struct 
{
    int32_t count;                                  /*一屏有多少个softkey*/
    softkey_t softkeyUnit[MAX_SOFTKEY_NUMBER];      /*softkey_t结构链表，存储单个softkey按键信息*/
}softkey_set;


/**
 * @brief 根据状态获取softkey的集合
 * @param state 通话状态
 * @param softkey 获取到的softkey的集合

 * @return OK/ERROR
 */
status_t getSoftkeyValueByState(SOFTKEY_STATE state, softkey_set *softkey);

/**
 * @brief 根据状态获取按键复用转义后的按键值
 * @param key 原始输入的按键值
 * @param keyState 按键状态
 * @param softState 要进行转移的soft的状态
 * @return 返回转义成功之后的按键值
 */
vCoreKey_e pfmSoftKeyGetProgramKey(vCoreKey_e key, vCoreKeyStatus_e keyState, SOFTKEY_STATE softState);

/**
 * @brief 根据softkey按键的存储字符获取对应的按键值
 * @param name softkey按键的存储字符
 * @return 返回转义成功之后的按键值
 */
vCoreKey_e pfmGetSoftkeyValueBySoftkeyName(const char *name);

#if 0
/**
 * @brief 根据状态设置softkey的集合
 * @param state 通话状态
 * @param softkey 要设置的softkey的集合

 * @return OK/ERROR
 */
status_t setSoftkeyValueByState(SOFTKEY_STATE state, softkey_set *softkey);
#endif

#ifdef __cplusplus
}
#endif

#endif
