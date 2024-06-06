/**
 * @file coreKeyDefs.h
 * @brief 定义vcore处理的所有按键
 *
 * @author 2015-5-12
 */

#ifndef _CORE_KEY_DEFS_H_
#define _CORE_KEY_DEFS_H_


#ifdef __cplusplus
extern "C" {
#endif


typedef enum
{
    TOUCH_INVALID = -1,
    TOUCH_NONE = 0,
    TOUCH_CLICK = 1,
    TOUCH_DOUBLE_CLICK = 2,
    TOUCH_LONG_PRESSED = 3,
    TOUCH_START = 4,
    TOUCH_MOVE = 5,
    TOUCH_END = 6,
    TOUCH_CANCEL = 7,
}vCoreTouchType_e;

typedef struct
{
    int x;
    int y;
    vCoreTouchType_e type;
}vCoreTouch_t;

typedef enum
{
    KEY_INVALID = -1,
    KEY_NONE = 0,
    KEY_1 = 1,
    KEY_2 = 2,
    KEY_3 = 3,
    KEY_4 = 4,
    KEY_5 = 5,
    KEY_6 = 6,
    KEY_7 = 7,
    KEY_8 = 8,
    KEY_9 = 9,
    KEY_0 = 10,
    KEY_STAR = 11,
    KEY_POUND = 12,

    KEY_ARROW_LEFT = 13,
    KEY_ARROW_RIGHT = 14,
    KEY_ARROW_UP = 15,
    KEY_ARROW_DOWN = 16,

    KEY_VOLUME_UP = 17,
    KEY_VOLUME_DOWN = 18,
    KEY_MUTE = 19,

    KEY_HANDFREE = 20,
    KEY_HANDSET = 21,
    KEY_HEADSET = 22,
    KEY_BLUETOOTH = 23,

    KEY_BACK = 24,
    KEY_OK = 25,
    KEY_MENU = 26,
    KEY_HOME = 27,
    KEY_OPTION = 28,
    KEY_DELETE = 29,
    KEY_RELEASE = 30,
    KEY_CANCEL = 31,
    KEY_EXIT = 32,

    KEY_HOLD = 33,
    KEY_CONFERENCE = 34,
    KEY_TRANSFER = 35,
    KEY_A_TRANSFER = 36,
    KEY_B_TRANSFER = 37,
    //KEY_ANSWER = 38,   /*与KEY_ACCEPT重复，去掉*/
    KEY_ACCEPT = 39,   /*ring时接听通话*/
    KEY_SPLIT = 40,
    KEY_SEND = 41,
    KEY_DIAL = 42,
    KEY_REDIAL = 43,
    KEY_REJECT = 44,
    KEY_PICKUP = 45,
    KEY_JOIN = 46,
    KEY_PARK = 47,
    KEY_CALL_BACK = 48,
    KEY_CLEAR = 49,
    KEY_CFWD = 50,    /*待机时进入前传设置界面，配置转移类型*/
    KEY_DIVERT = 51,  /*ring时将通话前传*/
    KEY_PREV_LINE = 52,
    KEY_NEXT_LINE = 53,
    KEY_NEXT_CALL = 54,
    KEY_PREV_CALL = 55,
    KEY_NEWCALL = 56,
    KEY_FLASH = 57,
    KEY_ADDCONF = 58,
    KEY_AUTOREDIAL = 59,
    KEY_UNAUTOREDIAL = 60,

    KEY_SPEEDDIAL = 61,
    KEY_MWI = 62,
    KEY_SMS = 63,
    KEY_MEMO = 64,
    //KEY_PBOOK = 65,     /*与KEY_PHONEBOOK重复，去掉*/
    KEY_SERVICE = 66,
    //KEY_CALLLOG = 67, /*与KEY_CALLRECORD重复，去掉*/

    KEY_DND = 68,
    KEY_LOCK = 69,
    KEY_DNDON = 70,
    KEY_DNDOFF = 71,
    KEY_REC = 72,    /*通话录音(开始/停止)按键*/
    KEY_POWER = 73,
    KEY_PREFIX = 75,
    KEY_SDTMF = 76,
    //KEY_HOTDESKING = 77, /*与KEY_HOT_DESK重复，去掉*/
    KEY_AGENT = 78,
    KEY_DISPOSITION = 79,
    KEY_ESCALATE = 80,
    KEY_TRACE = 81,
    KEY_PRIVATE_HOLD = 82,
    //KEY_AUTOANSWER = 83, /*与 KEY_ACCEPT 重复， 去掉*/

    KEY_REBOOT = 84,
    KEY_AUTOP = 85,

    KEY_AUDIO = 86,
    KEY_VIDEO = 87,
    KEY_SELECT = 88,
    KEY_NOTEPAD = 89,
    KEY_EDIT = 90,
    KEY_CODEC = 91,
    KEY_CAPSET = 92,
    KEY_CALLCOMPLETE = 93,

    KEY_SAVE = 94,
    KEY_STATUS = 95,
    KEY_PREV_ACCOUNT = 96,
    KEY_NEXT_ACCOUNT = 97,
    KEY_SEARCH = 98,
    KEY_XML = 99,
    KEY_IN = 100,
    KEY_OUT = 101,
    KEY_MISSED = 102,
    KEY_2aB = 103,
    KEY_BLIST = 104,
    KEY_WLIST = 105,

    KEY_CALLRECORD = 106,  /*查看通话记录*/
    KEY_HOT_DESK = 107,    /*一键清sip账号*/
    KEY_PHONEBOOK = 108,   /*查看电话本*/
    //KEY_HIDEDTMF = 109,  /*与KEY_SDTMF定义重复，所以去掉, dsskey解析需注意一下*/
    KEY_INTERCOM = 110,
    //KEY_GROUPPAGING = 111,  /*废弃*/

    KEY_OPEN = 112,   /*一键开门按键*/
    KEY_SWITCH_SCN = 113, /*x5 dss 翻页键*/
    KEY_PAGE_SCN = 114, /*x5 dss 页编辑键*/

    //KEY_DOOR_SWITCH = 115, /* 门禁的室内开关键 */ /* 室内开关键扩充 KEY_SWITCH1 = 911 */
    KEY_EARPHONE_OPEN = 116,/* EHS耳机打开 */
    KEY_EARPHONE_CLOSE = 117,/* EHS耳机关闭 */
    KEY_VOLUME_TYPE_CHANGE = 118,/* X2话机 MIC/Headset/Ring 音量调节转换键 */
    KEY_LOCALCONTACT = 119,  /*查看本地联系人*/
    KEY_XMLCONTACT = 120,    /*查看xml联系人*/
    KEY_BWCONTACT = 121,  /*查看broadsoft联系人*/
    KEY_LDAPCONTACT = 122,  /*查看ldap联系人*/
    KEY_NET = 123, /*查看网络状态*/
    KEY_DTMF_A = 124, /*dtmf A,B,C,D*/
    KEY_DTMF_B = 125,
    KEY_DTMF_C = 126,
    KEY_DTMF_D = 127,
    KEY_GROUPLISTENING = 128, /*组听键，可以同时耳机免提或者手柄免提放音*/
    KEY_REC_PAUSE = 129, /* 通话录音(暂停/恢复)按键 */
    KEY_RESET = 130, /*恢复出厂设置*/
    KEY_PAUSE = 131, /*dialing下的暂停键*/
    KEY_AUTO_HEADSET = 132, /*设置autoHeadset配置项*/
    KEY_PREV_DSS = 133,   /*dsskey向前翻页键*/
    KEY_SYSUPDATE = 134,  /*升级版本*/
    KEY_AGENT_UNREG = 135,  /*agent取消注册键*/
    KEY_BT_REDIAL = 136,  /*蓝牙耳机重拨键*/
    KEY_PEDAL = 137,  /*脚踏键*/
    KEY_RTP = 138,    /*查看VQ报告的按键*/
    KEY_ECHO_TEST = 139,
    KEY_VOLUME_CIRCLE = 140, /* 音量循环按键 */
    KEY_AUDIO_PLAY = 141, /* 音频播放按键 */
    KEY_SIMPLEX_MODE = 142, /* 单工模式按键 */
    KEY_VISUAL_PARK = 143,  /* visual park按键 */

    KEY_DSS_PAGE_1 = 145, /* dss 页编辑键*/
    KEY_DSS_PAGE_2 = 146, /* dss 页编辑键*/
    KEY_DSS_PAGE_3 = 147, /* dss 页编辑键*/

    KEY_LINE1 = 150,
    KEY_LINE2 = 151,
    KEY_LINE3 = 152,
    KEY_LINE4 = 153,
    KEY_LINE5 = 154,
    KEY_LINE6 = 155,
    KEY_LINE7 = 156,
    KEY_LINE8 = 157,
    KEY_LINE9 = 158,
    KEY_LINE10 = 159,
    KEY_LINE_MAX = KEY_LINE10,

    KEY_HEAD_DSSKEY = 160, /*副屏按键*/
    KEY_HARD_DSS_1 = 161,
    KEY_HARD_DSS_MAX = 179,

    KEY_SOFT1 = 180,
    KEY_SOFT2 = 181,
    KEY_SOFT3 = 182,
    KEY_SOFT4 = 183,
    KEY_SOFT5 = 184,
    KEY_SOFT6 = 185,
    KEY_SOFT7 = 186,
    KEY_SOFT8 = 187,
    KEY_SOFT9 = 188,
    KEY_SOFT10 = 189,

    KEY_DSS_PAGE_4 = 190, /* dss 页编辑键*/
    KEY_DSS_PAGE_5 = 191, /* dss 页编辑键*/
    KEY_DSS_PAGE_6 = 192, /* dss 页编辑键*/
    KEY_DSS_PAGE_7 = 193, /* dss 页编辑键*/
    KEY_DSS_PAGE_8 = 194, /* dss 页编辑键*/
    KEY_DSS_PAGE_9 = 195, /* dss 页编辑键*/
    KEY_DSS_PAGE_10 = 196, /* dss 页编辑键*/

    KEY_SOFTDSS_1 = 201,
    KEY_SOFTDSS_MAX = 230, /*soft dsskey 最多支持30个按键*/

    KEY_HARD_SUB_DSS_1 = 250, /*副屏按键*/
    KEY_HARD_SUB_DSS_MAX = 299,

    KEY_DSSKEY = 300,
    KEY_DSSKEY_1 = 301,
    KEY_DSSKEY_MAX = 480,  /*本地dsskey最多支持180个按键*/
    KEY_SIDEDSS_1 = 501,
    KEY_SIDEDSS_MAX = 600, /*side dsskey 最多支持100个按键*/
    KEY_EXTERN_1 = 601,
    KEY_EXTERN_MAX = 900,  /*新扩展板最多支持60个按键，最多5个扩展板*/

    KEY_INPUT1 = 901,      /* 行业输入口键值 */
    KEY_INPUT2 = 902,
    KEY_INPUT3 = 903,
    KEY_INPUT4 = 904,
    KEY_INPUT5 = 905,
    KEY_INPUT_MAX = 910,
    KEY_SWITCH1 = 911,     /* 行业开门键键值 */
    KEY_SWITCH2 = 912,
    KEY_SWITCH3 = 913,
    KEY_SWITCH4 = 914,
    KEY_SWITCH5 = 915,
    KEY_SWITCH_MAX = 920,
    KEY_TAMPER = 921,      /* 行业防拆信号键值 */
    KEY_SENSITIVE = 922,   /* 行业感光信号键值 */
    KEY_OUTPUT_RESET = 923, /* 行业重置输入口键值 */

    KEY_AGING_TEST = 924,

    KEY_BODY_SENSING = 925, /*人体感应按键 */
    KEY_DOOR_SENSOR_DETECT1 = 926, /*门磁检测按键 */
    KEY_DOOR_SENSOR_DETECT2 = 927,
    KEY_DOOR_SENSOR_DETECT3 = 928,
    KEY_DOOR_SENSOR_DETECT4 = 929,
    KEY_DOOR_SENSOR_DETECT5 = 930,
    KEY_DOOR_SENSOR_DETECT_MAX = 935,
    
    KEY_CONF_MANAGE = 936, /* 会议管理按键 */
    KEY_CONF_REMOVE = 937, /* 会议成员删除按键 */
    KEY_CONF_HOLD = 938, /* 会议成员hold按键 */
    KEY_CONF_FAR_MUTE = 939, /* 会议成员静音 */
    KEY_CONF_FAR_MUTE_ALL = 940,	/* 所有会议成员静音 */
    KEY_ACOUS_SHIELD = 942,        /* 隔音罩 */
    KEY_NOISE_CANCELLATION = 943,     /* 智能降噪 */
    KEY_WIRELESS = 1000,   /* 无线按键，当前最多支持10个 */
    KEY_WIRELESS1 = 1001,
    KEY_WIRELESS_MAX = 1010,

    MAX_KEY_NUM,
}vCoreKey_e;

typedef enum
{
    KEY_STATUS_PRESSED,
    KEY_STATUS_RELEASED,
    KEY_STATUS_LONG_CLICKED,
    KEY_STATUS_LONG_RELEASED,
    KEY_STATUS_LONGLONG_CLICKED,

}vCoreKeyStatus_e;

typedef struct vCoreKeyRaiseInfo_t
{
    vCoreKey_e key;           /*按键值*/
    vCoreKeyStatus_e keyStatus;    /*按键状态 按下/抬起*/
}vCoreKeyRaiseInfo_t;

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _CORE_KEY_DEFS_H_ */
