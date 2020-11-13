/**
 *@file configItemDefine.h
 *@brief 所有平台支持的配置模块，子模块，配置项，配置项组前缀等的定义。
 *@author Tony，anjc
 *@date 2015-12-4
 */
#ifndef _CONFIG_ITEM_DEFS_H_
#define _CONFIG_ITEM_DEFS_H_


/**
 *@brief 定义各个模块的序列号，要调整各个模块的在保存配置文件时的相对顺序，
 *       可以修改该枚举中各个值的相对顺序
 */
typedef enum configModuleSerialNumber_e{
    CONFIG_NM_MODULE_SN,
    CONFIG_NM_LAN_SUBMODULE_SN,
    CONFIG_NM_WIFI_SUBMODULE_SN,
    CONFIG_NM_MOBILE_SN,
    CONFIG_NM_GLOBAL_SN,
    
    CONFIG_MM_MODULE_SN,
    CONFIG_MM_PHONE_MODULE_SN,
    
    CONFIG_SIP_MODULE_SN,
    CONFIG_SIP_LINE_SUBMODULE_SN,
    CONFIG_SIP_P2P_SUBMODULE_SN,
    
    CONFIG_CFM_MODULE_SN,
    CONFIG_CFM_PORT_SN,
    CONFIG_CFM_BASIC_DIALPLAN_SN,
    CONFIG_CFM_DIGITAL_LIST_SN,
    CONFIG_CFM_DIALPLAN_LIST_SN,
    CONFIG_CFM_ACTIONPLAN_LIST_SN,
    CONFIG_CFM_MDPLAN_LIST_SN,
    CONFIG_CFM_CALLFIREWALL_SN,
    CONFIG_CFM_ALERTINFORING_SN,

    CONFIG_PFM_MODULE_SN,
    CONFIG_PFM_DISPLAY_INPUT_SN,
    CONFIG_PFM_POWER_LED_SN,
    CONFIG_PFM_LINE_LED_SN,
    CONFIG_PFM_BLF_LED_SN,
    CONFIG_PFM_VOICE_SN,
    CONFIG_PFM_TIME_SN,
    CONFIG_PFM_TIME_DISPLAY_SN,
    CONFIG_PFM_SCREENSAVER_SN,
    CONFIG_PFM_SOFTKEY_SN,
    CONFIG_PFM_BWF_AGEN_SN,
    CONFIG_PFM_BW_DIRECTORY_SN,
    CONFIG_PFM_BW_CALLLOG_SN,
    CONFIG_PFM_LDAP_SN,
    CONFIG_PFM_XML_CONTACT_SN,
    CONFIG_PFM_TIME_PLAN_SN,

    CONFIG_DM_MODULE_SN,

    CONFIG_VQM_MODULE_SN,   /* 30 */

    CONFIG_CTI_MODULE_SN,
    CONFIG_CTI_AT_SN,

    CONFIG_ATE_MODULE_SN,

    CONFIG_MCAST_MODULE_SN,
    CONFIG_MCAST_ADDR_MODULE_SN,
    CONFIG_MCAST_DYNAMIC_SN,

    CONFIG_DSSKEY_MODULE_SN,

    CONFIG_MMI_MODULE_SN,
    CONFIG_MMI_ACCOUNT_MODULE_SN,
    CONFIG_MMI_FILTER_MODULE_SN,

    CONFIG_LOG_MODULE_SN,

    CONFIG_TR069_MODULE_SN,

    CONFIG_HS_MODULE_SN,
    CONFIG_HS_LINE_MODULE_SN,

    CONFIG_VPN_MODULE_SN,
    CONFIG_MT_MODULE_SN,
    CONFIG_AP_MODULE_SN,
    CONFIG_SIP_PNP_SN,
    CONFIG_NM_OPTION_SN,
    CONFIG_OTA_MODULE_SN,
    CONFIG_RPS_MODULE_SN,
    CONFIG_DIGIUM_MODULE_SN,
    CONFIG_FIRMWARE_CHECK_SN,
    
    CONFIG_QOS_MODULE_SN,

    CONFIG_DOTX_MODULE_SN,

    CONFIG_IPCAMERA_MODULE_SN,

    CONFIG_MODULE_SN_MAX
}configModuleSerialNumber_e;

#define CONFIG_TITLE_VERSION            "Version"

/*NetWork Config Module*/
#define CONFIG_NM_MODULE_SERIAL_NUMBER  CONFIG_NM_MODULE_SN
#if 0/*统一使用NM模块定义的配置项*/
#define CONFIG_NM_MODULE                "<NET CONFIG MODULE>"
#define CONFIG_NM_WAN_MODE              "WAN Mode           :"
#define CONFIG_NM_WAN_IP                "WAN IP             :"
#define CONFIG_NM_WAN_SUBNET_MASK       "WAN Subnet Mask    :"
#define CONFIG_NM_WAN_GATEWAY           "WAN Gateway        :"
#define CONFIG_NM_PRIMAY_DNS            "Primary DNS        :"
#define CONFIG_NM_SECONDARY_DNS         "Secondary DNS      :"
#define CONFIG_NM_DHCP_ENABLE           "Enable DHCP        :"
#define CONFIG_NM_UES_VENDOR_CLASS_ID   "Use Vendor Class ID:"
#define CONFIG_NM_VENDOR_CLASS_ID       "Vendor Class ID    :"
#define CONFIG_NM_DHCP_AUTO_DNS         "DHCP Auto DNS      :"
#define CONFIG_NM_DOMAIN_NAME           "Domain Name        :"
#define CONFIG_NM_HOST_NAME             "Host Name          :"
#define CONFIG_NM_PPPOE_ENABLE          "Enable PPPoE       :"
#endif
#define NET_MODULE_HEAD                 "<NET CONFIG MODULE>"
#define NET_WAN_TYPE                    "WAN TYPE           :"
#define NET_WAN_MODE                    "WAN Mode           :"
#define NET_WAN_IP                      "WAN IP             :"
#define NET_SUBNET_MASK                 "WAN Subnet Mask    :"
#define NET_WAN_GATEWAY                 "WAN Gateway        :"
#define NET_DOMAIN_NAME                 "Domain Name        :"
#define NET_PRIMARY_DNS                 "Primary DNS        :"
#define NET_SECONDARY_DNS               "Secondary DNS      :"
#define NET_DHCP_ENABLED                "Enable DHCP        :"
#define NET_DHCP_AUTO_DNS               "DHCP Auto DNS      :"
#define NET_DHCP_AUTO_TIME              "DHCP Auto Time     :"
#define NET_DHCP_OPT_100_101            "DHCP Option 100-101:"
#define NET_USE_VENDOR_CLID             "Use Vendor Class ID:"
#define NET_VENDOR_CALID                "Vendor Class ID    :"
#define NET_PPPOE_ENABLE                "Enable PPPoE       :"
#define NET_PPPOE_USER                  "PPPoE User         :"
#define NET_PPPOE_PASSWORD              "PPPoE Password     :"

#define NET_ARP_CACHE_LIFE              "ARP Cache Life     :"
#define NET_MTU_VALUE                   "MTU                :"
#define NET_IPV6_HEAD                   ""

#define NET_IPV6_WAN_MODE               "WAN6 Mode           :"
#define NET_IPV6_WAN_IP                 "WAN6 IP             :"
#define NET_IPV6_PREFIX                 "WAN6 IP PREFIX      :"
#define NET_IPV6_WAN_GATEWAY            "WAN6 Gateway        :"
#define NET_IPV6_DOMAIN_NAME            "Domain6 Name        :"
#define NET_IPV6_PRIMARY_DNS            "Primary DNS6        :"
#define NET_IPV6_SECONDARY_DNS          "Secondary DNS6      :"
#define NET_IPV6_DHCP_ENABLED           "Enable DHCP6        :"
#define NET_IPV6_DHCP_AUTO_DNS          "DHCP6 Auto DNS      :"
#define NET_IPV6_DHCP_AUTO_TIME         "DHCP6 Auto Time     :"
#define NET_IPV6_USE_VENDOR_CLID        "Use Vendor6 Class ID:"
#define NET_IPV6_VENDOR_CALID           "Vendor6 Class ID    :"

#define NET_OPTION_HEAD                 "--Net Option--     :"
#define NET_DHCP_OPTION                 "DHCP Option        :"
#define NET_DHCPV6_OPTION               "DHCPv6 Option      :"
#define NET_OPTION_120                  "Dhcp Option 120    :"
#define NET_SAVE_DHCP_OPTION            "Save DHCP Opion    :"

#define NET_GLOBAL_HEAD                 "--Net Global--     :"
#define NET_NETWORK_PRIORITY            "Net Priority       :"

#define CONFIG_NM_LAN_SERIAL_NUMBER     CONFIG_NM_LAN_SUBMODULE_SN
#define NET_LAN_SUBMODULE_HEAD          "--Lan Config--     :"
#define NET_LAN_IP                      "LAN IP             :"
#define NET_LAN_SUBNET_MASK             "LAN Subnet Mask    :"
#define NET_LAN_DHCPS_ENABLE            "Enable DHCP Service:"
#define NET_LAN_NAT_ENABLE              "Enable NAT         :"
#define NET_LAN_PORT_MIRROR             "Enable Port Mirror :"
#define NET_LAN_BRIDGE_MODE             "Enable Bridge Mode :"

#define CONFIG_NM_WIFI_SERIAL_NUMBER    CONFIG_NM_WIFI_SUBMODULE_SN
#define NET_WIFI_SUBMODULE_HEAD         "--WIFI Config--    :"
#define NET_WIFI_CLIENT_SUBMODULE_HEAD  "--WIFI Client--    :"
#define NET_WIFI_ENABLE                 "WIFI Enable        :"
#define NET_WIFI_LOG_ENABLE             "WIFI Log Enable    :"

#define NET_WIFI_LIST_SUBMODULE_HEAD    "--WIFI List--      :"
#define NM_WIFI_PREFIX                  "Item"
#define NET_WIFI_NAME                   "WIFI Name          :"
#define NET_WIFI_SSID                   "WIFI SSID          :"
#define NET_WIFI_SECURE_MODE            "Secure Mode        :"
#define NET_WIFI_ENCRYPTION             "WIFI Encryption    :"
#define NET_WIFI_USERNAME               "WIFI User Name     :"
#define NET_WIFI_PASSWORD               "WIFI Password      :"

#define NET_MOBILE_CONFIG_HEAD          "--Mobile Config--  :"
#define NET_MOBILE_ENABLE               "Mobile Enable      :"

#define MDNS_SUBMODULE_HEAD             "--MDNS Config--    :"
#define CONFIG_AP_MDNS_ENABLE           "MDNS enable        :"


/*qos config module*/
#define CONFIG_QOS_MODULE_SERIAL_NUMBER  CONFIG_QOS_MODULE_SN
#define CONFIG_QOS_MODULE               "<QOS CONFIG MODULE>"
#define CONFIG_QOS_VLAN_ENABLE          "Enable VLAN        :"
#define CONFIG_QOS_VLAN_ID              "VLAN ID            :"
#define CONFIG_QOS_VLAN_RECV_CHECK      "VLAN Recv Check    :"
#define CONFIG_QOS_PVID_ENABLE          "Enable PVID        :"
#define CONFIG_QOS_DATA_VLAN_ID         "Data VLAN ID       :"
#define CONFIG_QOS_PVID_VALUE           "PVID Value         :"

#define CONFIG_QOS_DATA_8021P_VALUE     "Data 802.1P Value  :"
#define CONFIG_QOS_SIGNAL_PRIORITY      "Signalling Priority:"
#define CONFIG_QOS_8021P_VALUE          "802.1P Value       :"
#define CONFIG_QOS_VOICE_PRIORITY       "Voice Priority     :"
#define CONFIG_QOS_VIDEO_PRIORITY       "Video Priority     :"
#define CONFIG_QOS_LAN_8021P_VALUE      "LAN Port Priority  :"

#define CONFIG_QOS_DIFFSERV_ENABLE      "Enable diffServ    :"
#define CONFIG_QOS_SIGNAL_DSCP          "Singalling DSCP    :"
#define CONFIG_QOS_DIFFSERV_VALUE       "DiffServ Value     :"
#define CONFIG_QOS_VOICE_DSCP           "Voice DSCP         :"
#define CONFIG_QOS_VIDEO_DSCP           "Video DSCP         :"

#define CONFIG_QOS_LLDP_TRANSMIT          "LLDP Transmit      :"
#define CONFIG_QOS_LLDP_REFRESH_TIME      "LLDP Refresh Time  :"
#define CONFIG_QOS_LLDP_LERAN_POLICY      "LLDP Learn Policy  :"
#define CONFIG_QOS_LLDP_SAVE_LEARNED_DATA "LLDP Save Learn Data:"

#define CONFIG_QOS_CDP_ENABLE             "CDP Enable         :"
#define CONFIG_QOS_CDP_REFRESH_TIME       "CDP Refresh Time   :"

#define CONFIG_QOS_DHCP_OPTION_VLAN       "DHCP Option Vlan   :"

#define CONFIG_DOTX_MODULE_SERIAL_NUMBER CONFIG_DOTX_MODULE_SN
#define CONFIG_DOTX_MODULE              "<DOT1X CONFIG MODULE>"
#define CONFIG_DOTX_ENABLE_MODE         "Xsup Enable        :"
#define CONFIG_DOTX_MODE                "Xsup Mode          :"
#define CONFIG_DOTX_USER                "Xsup User          :"
#define CONFIG_DOTX_PASSWORD            "Xsup Password      :"

#define CONFIG_SSL_MODULE               "--SSL Mode--       :"
#define CONFIG_SSL_PERMISSION_CTF       "Permission CTF     :"
#define CONFIG_SSL_COMMON_NAME          "Common Name        :"
#define CONFIG_SSL_CTF_MODE             "CTF mode           :"
#define CONFIG_SSL_DEVICE_CERT_MODE     "Device Cert Mode   :"

/*call feature config module*/
#define CONFIG_CFM_MODULE_SERIAL_NUMBER  CONFIG_CFM_MODULE_SN
#define CONFIG_CFM_MODULE               "<CALL FEATURE MODULE>"
#define CONFIG_CFM_PORT_SERIAL_NUMBER   CONFIG_CFM_PORT_SN
#define CONFIG_CFM_PORT_MODULE          "--Port Config--    :"
#define PORT_PREFIX                     "P"
#define CONFIG_CFM_XFERDIALPLAN_ENABLE  "Enable XferDPlan   :"
#define CONFIG_CFM_FWDDIALPLAN_ENABLE   "Enable FwdDPlan    :"
#define CONFIG_CFM_PREDIALPLAN_ENABLE   "Enable Pre DPlan   :"
#define CONFIG_CFM_IP_DIAL_PREFIX       "IP Dial Prefix     :"
#define CONFIG_CFM_DND_ENABLE           "Enable DND         :"  /*配置默认开启，需要产品自定义*/
#define CONFIG_CFM_DND_MODE             "DND Mode           :"
#define CONFIG_CFM_SPACE_DND_ENABLE     "Enable Space DND   :"
#define CONFIG_CFM_DND_START_TIME       "DND Start Time     :"
#define CONFIG_CFM_DND_END_TIME         "DND End Time       :"
#define CONFIG_CFM_DND_WLIST_EMABLE     "Enable DND WList   :" /*废弃，与Enable White List重复*/
#define CONFIG_CFM_WHITELIST_ENABLE     "Enable White List  :"
#define CONFIG_CFM_BLACKLIST_ENABLE     "Enable Black List  :"
#define CONFIG_CFM_CALL_BAR_ENABLE      "Enable CallBar     :"
#define CONFIG_CFM_MUTE_RINGING         "Mute Ringing       :"
#define CONFIG_CFM_BAN_DIAL_OUT         "Ban Dial Out       :"
#define CONFIG_CFM_BAN_EMPTY_CID        "Ban Empty CID      :"
//#define CONFIG_CFM_DIALPLAN_ACCEPTANYCALL "Accept Any Call    :" /*废弃 T14263*/
#define CONFIG_CFM_CLIP_ENABLE          "Enable CLIP        :"
#define CONFIG_CFM_CALL_WAITING         "CallWaiting        :"
#define CONFIG_CFM_CALL_TRANSFER        "CallTransfer       :"
#define CONFIG_CFM_CALL_SEMIXFER        "CallSemiXfer       :"
#define CONFIG_CFM_CALL_CONFERENCE      "CallConference     :"
#define CONFIG_CFM_AUTO_PICKUPNEXT      "Auto PickupNext    :"
#define CONFIG_CFM_BUSY_NO_LINE         "Busy No Line       :"
#define CONFIG_CFM_AUTO_ONHOOK          "Auto Onhook        :"
#define CONFIG_CFM_AUTO_ONHOOK_TIME     "Auto Onhook Time   :"
#define CONFIG_CFM_INTERCOM_ENABLE      "Enable Intercom    :"
#define CONFIG_CFM_INTERCOM_MUTE        "Intercom Mute      :"
#define CONFIG_CFM_INTERCOM_TONE        "Intercom Tone      :"
#define CONFIG_CFM_INTERCOM_BAEGE       "Intercom Barge     :"
#define CONFIG_CFM_USE_AUTO_REDIAL      "Use Auto Redial    :"
#define CONFIG_CFM_AUTOREDIAL_DELAY     "AutoRedial Delay   :"
#define CONFIG_CFM_AUTOREDIAL_TIMES     "AutoRedial Times   :"
#define CONFIG_CFM_REDIAL_ENTER_CLOG    "Redial EnterCallLog:"
#define CONFIG_CFM_CALL_COMPLETE        "Call Complete      :"
#define CONFIG_CFM_CALL_HOLDING_TONE    "CHolding Tone      :"
#define CONFIG_CFM_CALL_WAITING_TONE    "CWaiting Tone      :"
#define CONFIG_CFM_CALL_WAITING_CODE    "CWaiting Code      :"
#define CONFIG_CFM_HIDE_DTMF_TYPE       "Hide DTMF Type     :"
#define CONFIG_CFM_TALK_DTMF_TONE       "Talk DTMF Tone     :"
#define CONFIG_CFM_DIAL_DTMF_TONE       "Dial DTMF Tone     :"
#define CONFIG_CFM_PSW_DIAL_MODE        "Psw Dial Mode      :"
#define CONFIG_CFM_PSW_DIAL_LENGTH      "Psw Dial Length    :"
#define CONFIG_CFM_PSW_DIAL_PREFIX      "Psw Dial Prefix    :"
#define CONFIG_CFM_MULTILINE_ENABLE     "Enable MultiLine   :"
#define CONFIG_CFM_ALLOW_IP_CALL        "Allow IP Call      :"
#define CONFIG_CFM_CALLER_NAME_TYPE     "Caller Name Type   :"
#define CONFIG_CFM_MUTE_FOR_RING        "Mute For Ring      :"
#define CONFIG_CFM_DEFAULT_ANS_MODE     "Default Ans Mode   :"
#define CONFIG_CFM_DEFAULT_DIAL_MODE    "Default Dial Mode  :"
#define CONFIG_CFM_HOLD_TO_TRANSFER     "Hold To Transfer   :"
#define CONFIG_CFM_PREDIAL_ENABLE       "Enable PreDial     :"
#define CONFIG_CFM_DEFAULT_EXTLINE      "Default Ext Line   :"
#define CONFIG_CFM_DEFAULT_LINE_ENABLE  "Enable Def Line    :"
#define CONFIG_CFM_AUTO_SELLINE_ENABLE  "Enable SelLine     :"
#define CONFIG_CFM_RING_IN_HEADSET      "Ring in Headset    :"
#define CONFIG_CFM_AUTO_HEADSET_ENABLE  "Auto Headset       :"
#define CONFIG_CFM_DND_RETURN_CODE      "DND Return Code    :" /*暂时放CFM，后期讨论*/
#define CONFIG_CFM_BUSY_RETURN_CODE     "Busy Return Code   :"
#define CONFIG_CFM_REJECT_RETURN_CODE   "Reject Return Code :"
#define CONFIG_CFM_AUTO_HANDLE_VIDEO    "Auto Handle Video  :"
#define CONFIG_CFM_CONTACT_TYPE         "Contact Type       :"

#define CONFIG_CFM_COUNTRY_CODE_ENABLE  "Enable Country Code:"
#define CONFIG_CFM_COUNTRY_CODE         "Country Code       :"
#define CONFIG_CFM_AREA_CODE            "Call Area Code     :"
#define CONFIG_CFM_NUMBER_PRIVACY       "Number Privacy     :"
#define CONFIG_CFM_PRIVACY_RULE         "Privacy Rule       :"
#define CONFIG_CFM_HOLD_DTMF            "Hold DTMF Code     :"
#define CONFIG_CFM_XFER_DTMF            "Transf DTMF Code   :"
#define CONFIG_CFM_CONF_DTMF            "Conf DTMF Code     :"
#define CONFIG_CFM_DIAL_SEARCH_DISABLE  "Disable Dial Search:"
#define CONFIG_CFM_CALL_NUMBER_FILTER   "Call Number Filter :"
#define CONFIG_CFM_AUTO_RESUME_CURRENT  "Auto Resume Current:"
#define CONFIG_CFM_OUTGOING_ALERTING_TIME  "Auto Hangup Timeout:"
#define CONFIG_CFM_ALERT_TIMEOUT        "Call Timeout       :"
#define CONFIG_CFM_RING_TIMEOUT         "Ring Timeout       :"
#define CONFIG_CFM_RING_PRIORITY        "Ring Priority      :"

/*call feature config subModule dialplan basic*/
#define CONFIG_CFM_BASIC_DIALPLAN_SERIAL_NUMBER  CONFIG_CFM_BASIC_DIALPLAN_SN
#define CONFIG_CFM_DIALPLAN_BASIC               "--Basic DialPlan-- :"
#define CONFIG_CFM_DIALPLAN_DIALBYPOUND         "Dial by Pound      :"
#define CONFIG_CFM_DIALPLAN_BTRANSFERBYPOUND    "BTransfer by Pound :"
#define CONFIG_CFM_DIALPLAN_ONHOOK_TO_BXFER     "Onhook to BXfer    :"
#define CONFIG_CFM_DIALPLAN_ONHOOK_TO_AXFER     "Onhook to AXfer    :"
#define CONFIG_CFM_DIALPLAN_CONFONHOOKTOXFER    "Conf Onhook to Xfer:"
#define CONFIG_CFM_DIALPLAN_DIALFIXEDLENGTH     "Dial Fixed Length  :"
#define CONFIG_CFM_DIALPLAN_FIXEDLENGTHNUMS     "Fixed Length Nums  :"
#define CONFIG_CFM_DIALPLAN_DIALBYTIMEOUT       "Dial by Timeout    :"
#define CONFIG_CFM_DIALPLAN_DIALTIMEOUT         "Dial Timeout value :"
//#define CONFIG_CFM_DIALPLAN_E164                "Enable E.OneSixFour:"
#define CONFIG_CFM_DIALPLAN_E164                "Enable E OneSixFour:"

#define DIALPLAN_PREFIX                 "Item"
/*call feature config subModule digital*/
#define CONFIG_CFM_DIGITAL_LIST_SERIAL_NUMBER  CONFIG_CFM_DIGITAL_LIST_SN

#define CONFIG_CFM_DIGITAL_LIST         "--Digital List--   :"
#define CONFIG_CFM_DIGITAL_RULE         "Rule               :"

/*call feature config subModule advance dialplan*/
#define CONFIG_CFM_DIALPLAN_LIST_SERIAL_NUMBER  CONFIG_CFM_DIALPLAN_LIST_SN
#define CONFIG_CFM_DIALPLAN_LIST        "--Dial Plan List-- :"
#define CONFIG_CFM_DIALPLAN_NUMBER      "Number             :"
#define CONFIG_CFM_DIALPLAN_APPLYTOCALL "ApplyToCall        :"
#define CONFIG_CFM_DIALPLAN_MATCHTOSEND "MatchToSend        :"
#define CONFIG_CFM_DIALPLAN_MEDIA       "Media              :"
#define CONFIG_CFM_DIALPLAN_LINE        "Line               :"
#define CONFIG_CFM_DIALPLAN_ADDRESS     "Address            :"
#define CONFIG_CFM_DIALPLAN_PORT        "Port               :"
#define CONFIG_CFM_DIALPLAN_ALIAS       "Alias              :"
#define CONFIG_CFM_DIALPLAN_DELLEN      "DelLen             :"
#define CONFIG_CFM_DIALPLAN_SUFFIX      "Suffix             :"

/*call feature config subModule advance dialplan*/
#define CONFIG_CFM_MDPLAN_LIST_SERIAL_NUMBER  CONFIG_CFM_MD_LIST_SN
#define CONFIG_CFM_MDPLAN_LIST          "--MD Plan List--   :"
#define CONFIG_CFM_MDPLAN_NUMBER        "Number             :"
#define CONFIG_CFM_MDPLAN_DIRECTION     "Direction          :"
#define CONFIG_CFM_MDPLAN_LINE          "Line               :"
#define CONFIG_CFM_MDPLAN_EARLY_A_MD    "Early Audio MD     :"
#define CONFIG_CFM_MDPLAN_EARLY_V_MD    "Early Video MD     :"
#define CONFIG_CFM_MDPLAN_CONN_A_MD     "Connected Audio Md :"
#define CONFIG_CFM_MDPLAN_CONN_V_MD     "Connected Video Md :"

/*call feature config subModule call firewall*/
#define CONFIG_CFM_CALLFIREWALL_SERIAL_NUMBER  CONFIG_CFM_CALLFIREWALL_SN
#define CONFIG_CFM_CALLFIREWALL_LIST    "--FireWall List--  :"
#define CONFIG_CFM_CALLFIREWALL_NUMBER  "Number             :"
#define CONFIG_CFM_CALLFIREWALL_TYPE    "Type               :"
#define CONFIG_CFM_CALLFIREWALL_LINE    "Line               :"

/*call feature config subModule alert for ringing*/
#define CONFIG_CFM_ALERT_INFO_PREFIX      "Alert"
#define CONFIG_CFM_ALERTINFORING_SERIAL_NUMBER  CONFIG_CFM_ALERTINFORING_SN
#define CONFIG_CFM_ALERTINFORING        "--Alert Info Ring--:"
#define CONFIG_CFM_TEXT                 "Text               :"
#define CONFIG_CFM_RING_TYPE            "Ring Type          :"
#define CONFIG_CFM_ALERTINFO_LINE       "Line               :"

/*action plan 配置相关*/
#define CONFIG_CFM_ACTIONPLAN_PREFIX      "Action"
#define CONFIG_CFM_ACTIONPLAN_LIST        "--Action Plan List--:"
#define CONFIG_CFM_ACTIONPLAN_NUMBER      "Number       :"
#define CONFIG_CFM_ACTIONPLAN_TYPE        "Type         :"
#define CONFIG_CFM_ACTIONPLAN_DIRECTION   "Direction    :"
#define CONFIG_CFM_ACTIONPLAN_LINE        "Line         :"
#define CONFIG_CFM_ACTIONPLAN_DEVICE      "Device       :"
#define CONFIG_CFM_ACTIONPLAN_USERNAME    "Username     :"
#define CONFIG_CFM_ACTIONPLAN_PASSWORD    "Password     :"
#define CONFIG_CFM_ACTIONPLAN_URL         "Url          :"
#define CONFIG_CFM_ACTIONPLAN_USERAGENT   "UserAgent    :"
#define CONFIG_CFM_ACTIONPLAN_ACT         "Act          :"

/*call feature config subModule line feature*/
#define CONFIG_CFM_LINE_FEATURE_LIST    "--Line FeatureList--:"
#define CONFIG_CFM_LINE_ALWAYS_FWD      "Always FWD         :"
#define CONFIG_CFM_LINE_BUSY_FWD        "Busy FWD           :"
#define CONFIG_CFM_LINE_NOANS_FWD       "No Answer FWD      :"
#define CONFIG_CFM_LINE_ALWAYS_FWD_NUM  "Always FWD Num     :"
#define CONFIG_CFM_LINE_BUSY_FWD_NUM    "Busy FWD Num       :"
#define CONFIG_CFM_LINE_NOANS_FWD_NUM   "NoAnswer FWD N     :"
#define CONFIG_CFM_LINE_FWD_TIMER       "FWD Timer          :"
#define CONFIG_CFM_LINE_RING_TYPE       "Ring Type          :"
#define CONFIG_CFM_LINE_HOTLINE_NUM     "Hotline Num        :"
#define CONFIG_CFM_LINE_HOTLINE_ENABLE  "Enable Hotline     :"
#define CONFIG_CFM_LINE_WARMLINE_TIME   "WarmLine Time      :"
#define CONFIG_CFM_LINE_CALLPARK_NUM    "CallPark Num       :"
#define CONFIG_CFM_LINE_AUTO_ANSWER     "Auto Answer        :"
#define CONFIG_CFM_LINE_NOANSWERTIME    "NoAnswerTime       :"
#define CONFIG_CFM_LINE_MISSED_CALLLOG  "MissedCallLog      :"
#define CONFIG_CFM_LINE_DND_ENABLE      "Enable DND         :"
#define CONFIG_CFM_LINE_CALLER_ID_TYPE  "Caller Id Type     :"

/*call feature config subModule code plan*/
#define CONFIG_CFM_CODEPLAN_LIST        "--Code Plan List-- :"
#define CONFIG_CFM_CODEPLAN_RULE        "code rule      :"


/*dsskey config module*/
#define CONFIG_DSSKEY_MODULE_SERIAL_NUMBER  CONFIG_DSSKEY_MODULE_SN
#define CONFIG_DSSKEY_MODULE            "<DSSKEY CONFIG MODULE>"
#define CONFIG_DSS_MEMORYKEY_TO_BXFER   "Memory Key to BXfer:"
#define CONFIG_DSS_SELECT_ACTION        "Select DsskeyAction:"
#define CONFIG_DSS_PAGE_NUM             "FuncKey Page Num   :"
#define EXPANDING_BOARD_ENABLE          "Expand Board Enable:"
#define CONFIG_DSS_DEFAULT_PAGE         "DSS Home Page      :"
#define CONFIG_SIDE_DSS_PAGE_NUM        "SideKey Page Num   :"
#define CONFIG_DISPLAY_PARKED_INFO      "Display Parked Info:"
#define CONFIG_DSS_DIAL_SWITCH_MODE     "DSS DIAL Switch Mode :"
#define CONFIG_DSS_CALL_WAIT_TIME       "First Call Wait Time :"
#define CONFIG_DSS_NUM1_START_TIME      "First Num Start Time :"
#define CONFIG_DSS_NUM1_END_TIME        "First Num End Time   :"
#define CONFIG_DSS_LONG_PRESS_ACTION    "DSS Long Press Action:"

#define CONFIG_DSS_PAGE_EXTERN1         "Extern1 Page Belong :"
#define CONFIG_DSS_PAGE_EXTERN2         "Extern2 Page Belong :"
#define CONFIG_DSS_PAGE_EXTERN3         "Extern3 Page Belong :"
#define CONFIG_DSS_PAGE_EXTERN4         "Extern4 Page Belong :"
#define CONFIG_DSS_PAGE_EXTERN5         "Extern5 Page Belong :"

#define CONFIG_DSS_EXTEND1_MAC          "DSS Extend1 MAC     :"
#define CONFIG_DSS_EXTEND1_IP           "DSS Extend1 IP      :"
#define CONFIG_DSS_EXTEND2_MAC          "DSS Extend2 MAC     :"
#define CONFIG_DSS_EXTEND2_IP           "DSS Extend2 IP      :"
#define CONFIG_DSS_EXTEND3_MAC          "DSS Extend3 MAC     :"
#define CONFIG_DSS_EXTEND3_IP           "DSS Extend3 IP      :"
#define CONFIG_DSS_EXTEND4_MAC          "DSS Extend4 MAC     :"
#define CONFIG_DSS_EXTEND4_IP           "DSS Extend4 IP      :"
#define CONFIG_DSS_EXTEND5_MAC          "DSS Extend5 MAC     :"
#define CONFIG_DSS_EXTEND5_IP           "DSS Extend5 IP      :"

/*dsskey config soft dsskey*/
#define DSSKEY_SOFT_PREFIX              "Fkey"
#define CONFIG_DSS_SOFT_KEY_HEADER      "--SoftDss Config-- :"

/*dsskey config side dsskey*/
#define CONFIG_DSS_SIDE_KEY_HEADER      "--Sidekey Config"

/* dsskey config line dsskey */
#define CONFIG_DSS_HARD_LINE_HEADER     "--Line Key Config--:"

/*dsskey config submodule function key*/
#define DSSKEY_PREFIX                   "Fkey"
#define CONFIG_DSS_KEY_LIST_HEADER      "--Dsskey Config"
#define CONFIG_DSS_KEY_LIST_END         "--:"
#define CONFIG_DSS_KEY_TYPE             "Type               :"
#define CONFIG_DSS_KEY_VALUE            "Value              :"
#define CONFIG_DSS_KEY_TITLE            "Title              :"
#define CONFIG_DSS_KEY_ICON             "ICON               :"
/*dsskey config submodule extern key*/
#define EXKEY_PREFIX                    "exKey"
#define CONFIG_DSS_EXTERN_CONSOLE_HEADER  "--Extern Console"
#define CONFIG_DSS_EXTERN_CONSOLE_END   "--:"
#define CONFIG_DSS_EXTERN_TYPE          "Type               :"
#define CONFIG_DSS_EXTERN_VAL           "Val                :"
#define CONFIG_DSS_EXTERN_NAME          "Name               :"

/*phone feature config module*/
#define CONFIG_PFM_MODULE_SERIAL_NUMBER  CONFIG_PFM_MODULE_SN
#define CONFIG_PFM_MODULE               "<PHONE FEATURE MODULE>"
#define CONFIG_PFM_PUSH_XML_IP          "Push XML IP        :"
#define CONFIG_PFM_CALLLOG_ENABLE       "Enable Call History:"
#define CONFIG_PFM_RECV_SMS_ENABLE      "Enable Recv SMS    :"
#define CONFIG_PFM_CALLER_DISPLAY_TYPE  "Caller Display T   :"
#define CONFIG_PFM_LDAP_SEARCH          "LDAP Search        :"
#define CONFIG_PFM_SEARCH_PATh          "Search Path        :"
#define CONFIG_PFM_CALLLOG_DISPLAY_TYPE "CallLog DisplayType:" /*原来的Call Record Type*/
#define CONFIG_PFM_SIP_NUM_PLAN         "SIP Number Plan    :"
#define CONFIG_PFM_MENU_PASSWORD        "Menu Password      :"
#define CONFIG_PFM_KEYLOCK_CODE         "KeyLock Password   :"
#define CONFIG_PFM_FAST_KEYLOCK_CODE    "Fast Keylock Code  :"
#define CONFIG_PFM_KEYLOCK_ENABLE       "Enable KeyLock     :"
#define CONFIG_KB_KEYLOCK_STATUS        "KeyLock Status     :"
#define CONFIG_KB_KEYLOCK_TIMEOUT       "KeyLock Timeout    :"
#define CONFIG_PFM_EMERGENCY_CALL       "Emergency Call     :"
#define CONFIG_PFM_LINE_DISPLAY_FORMAT  "Line Display Format:"
#define CONFIG_PFM_ENABLE_MWI_TONE      "Enable MWI Tone    :"
#define CONFIG_PFM_HIDE_PASSWORD        "Hide Password      :" /*配置文件导出时是否显示密码*/
#define CONFIG_PFM_ALL_PSWD_ENCRYPTION  "All Pswd Encryption:" /*兼容Hide Password*/
#define CONFIG_PFM_LONG_PRESS_RESET     "Long Press To Reset:" /*长按OK键6秒做恢复出厂设置*/
#define CONFIG_PFM_XML_SIP_NOTIFY       "SIP Notify XML     :" /*启用之后，当话机收到含有相关notify内容时，将会显示相应信息*/
#define CONFIG_PFM_BLOCK_XML_WHEN_CALL  "Block XML When Call:" /*通话中禁止XML推送*/
#define CONFIG_PFM_XML_UPDATE_INTERVAL  "XML Update Interval:" /*XML网络电话本更新周期*/
#define CONFIG_PFM_VQM_DISPLAY_ORDER    "Vqm Display Order  :" /*可以通过设定排列顺序，进行话机上的显示查看结果*/
#define CONFIG_PFM_ENABLE_PUSH_XML_AUTH "Enable Push XML Auth:" /*使能推送xml时身份验证*/
#define CONFIG_PFM_PICKUP_VISUAL_ALERT  "Pickup Visual Alert:"  /* 显示抢接提示窗口 */
#define CONFIG_PFM_PICKUP_VUDIO_ALERT   "Pickup Audio Alert :"  /* 播放抢接提示音 */
#define CONFIG_PFM_PICKUP_TONETYPE      "Pickup Ring Type   :"  /* 抢接铃声类型 */

/*phone feature config subModule display&Input*/
#define CONFIG_PFM_DISPLAY_INPUT_SERIAL_NUMBER  CONFIG_PFM_DISPLAY_INPUT_SN
#define CONFIG_PFM_DISPLAYINPUT         "--Display Input--  :"
#define CONFIG_PFM_DEFAULTLLANGUAGE     "Default Language   :"
#define CONFIG_PFM_PHONE_MODEL          "Phone Model        :"
#define CONFIG_PFM_HOST_NAME            "Host Name          :"
#define CONFIG_PFM_GREETINGS_ENABLE     "Enable Greetings   :"
#define CONFIG_PFM_LCD_TITLE            "LCD Title          :"
#define CONFIG_PFM_LCD_CONSTRAST        "LCD Constrast      :"
#define CONFIG_PFM_LCD_LUMINANCE        "LCD Luminance      :"  /*配置已改名为Enable Energysaving*/
#define CONFIG_PFM_ENABLE_ENERGY_SAVING "Enable Energysaving:"  /*和LCD Luminance是同一个配置*/
#define CONFIG_PFM_LCD_LUMINANCE_LEVEL  "LCD Luminance Level:"  /*为X6增加的配置，表示屏幕亮度*/
#define CONFIG_PFM_BACKLIGHTOFFTIME     "Backlight Off Time :"
//#define CONFIG_PFM_POWERLED_ENABLE      "Enable Power LED   :"  /*移到 power led 子模块*/
//#define CONFIG_PFM_MISSEDCALL_LED       "Missed Call LED    :"  /*移到 power led 子模块*/
#define CONFIG_PFM_CHN_IME_DISANLED     "Disable CHN IME    :"

/*phone feature config subModule power led */
#define CONFIG_PFM_POWER_LED_SERIAL_NUMBER CONFIG_PFM_POWER_LED_SN
#define CONFIG_PFM_POWER_LED            "--Power LED--      :"
#define CONFIG_PFM_POWER_DEFAULT        "Power              :"
#define CONFIG_PFM_POWER_MWI_SMS        "MWI Or SMS         :"
#define CONFIG_PFM_POWER_IN_USING       "In Using           :"
#define CONFIG_PFM_POWER_RING           "Ring               :"
#define CONFIG_PFM_POWER_HOLD           "Hold               :"
#define CONFIG_PFM_POWER_MUTE           "Mute               :"
#define CONFIG_PFM_POWER_MISSED_CALL    "Missed Call        :"

#define CONFIG_PFM_LINE_LED             "--Line LED--       :"
#define CONFIG_PFM_LINE_IDLE_LED_COLOR  "Line Idle Color    :"
#define CONFIG_PFM_LINE_IDLE_LED_CTL    "Line Idle Ctl      :"

#define CONFIG_PFM_BLF_LED              "--BLF LED--        :"
#define CONFIG_PFM_BLF_IDLE_LED_COLOR   "BLF Idle Color     :"
#define CONFIG_PFM_BLF_IDLE_LED_CTL     "BLF Idle Ctl       :"
#define CONFIG_PFM_BLF_IDLE_TEXT        "BLF Idle Text      :"
#define CONFIG_PFM_BLF_RING_LED_COLOR   "BLF Ring Color     :"
#define CONFIG_PFM_BLF_RING_LED_CTL     "BLF Ring Ctl       :"
#define CONFIG_PFM_BLF_RING_TEXT        "BLF Ring Text      :"
#define CONFIG_PFM_BLF_DIALING_LED_COLOR "BLF Dialing Color  :"
#define CONFIG_PFM_BLF_DIALING_LED_CTL   "BLF Dialing Ctl    :"
#define CONFIG_PFM_BLF_DIALING_TEXT      "BLF Dialing Text   :"
#define CONFIG_PFM_BLF_TALKING_LED_COLOR "BLF Talking Color  :"
#define CONFIG_PFM_BLF_TALKING_LED_CTL   "BLF Talking Ctl    :"
#define CONFIG_PFM_BLF_TALKING_TEXT      "BLF Talking Text   :"
#define CONFIG_PFM_BLF_HOLD_LED_COLOR   "BLF Hold Color     :"
#define CONFIG_PFM_BLF_HOLD_LED_CTL     "BLF Hold Ctl       :"
#define CONFIG_PFM_BLF_HOLD_TEXT        "BLF Hold Text      :"
#define CONFIG_PFM_BLF_FAILED_LED_COLOR "BLF Failed Color   :"
#define CONFIG_PFM_BLF_FAILED_LED_CTL   "BLF Failed Ctl     :"
#define CONFIG_PFM_BLF_FAILED_TEXT      "BLF Failed Text    :"
#define CONFIG_PFM_BLF_PARKED_LED_COLOR "BLF Parked Color   :"
#define CONFIG_PFM_BLF_PARKED_LED_CTL   "BLF Parked Ctl     :"
#define CONFIG_PFM_BLF_PARKED_TEXT      "BLF Parked Text    :"

/*phone feature config subModule voice*/
#define CONFIG_PFM_VOICE_SERIAL_NUMBER  CONFIG_PFM_VOICE_SN
#define CONFIG_PFM_VOICE                "--Voice Volume--   :"
#define CONFIG_PFM_RING_TYPE            "Ring Type          :"
#define CONFIG_PFM_GENERAL_SPKVOL       "General Spk Vol    :"
#define CONFIG_PFM_GENERAL_MICVOL       "General Mic Vol    :"
#define CONFIG_PFM_HANDSET_VOL          "Handset Vol        :"
#define CONFIG_PFM_HANDSET_MIC_VOL      "Handset Mic Vol    :"
#define CONFIG_PFM_HANDSET_TONE_VOL     "Handset Tone Vol   :"
#define CONFIG_PFM_HEADSET_VOL          "Headset Vol        :"
#define CONFIG_PFM_HEADSET_MIC_VOL      "Headset Mic Vol    :"
#define CONFIG_PFM_HEADSET_RINGVOL      "Headset Ring Vol   :"
#define CONFIG_PFM_HEADSET_TONE_VOL     "Headset Tone Vol   :"
#define CONFIG_PFM_HANDFREE_VOL         "HandFree Vol       :"
#define CONFIG_PFM_HANDFREE_MIC_VOL     "HandFree Mic Vol   :"
#define CONFIG_PFM_HANDFREE_RING_VOL    "HandFree Ring Vol  :"
#define CONFIG_PFM_HANDFREE_TONE_VOL    "HandFree Tone Vol  :"

/*phone feature config subModule date time*/
#define CONFIG_PFM_TIME_SERIAL_NUMBER  CONFIG_PFM_TIME_SN
#define CONFIG_PFM_DATE_TIME            "--DateTime Config--:"
#define CONFIG_PFM_SNTP_SERVER          "SNTP Server        :"
#define CONFIG_PFM_SECOND_SNTP_SERVER   "Second SNTP Server :"
#define CONFIG_PFM_SNTP_ENABLE          "Enable SNTP        :"
#define CONFIG_PFM_TIME_ZONE            "Time Zone          :"
#define CONFIG_PFM_TIME_ZONE_NAME       "Time Zone Name     :"
#define CONFIG_PFM_DHCP_AUTO_TIME       "DHCP Auto Time     :"  /*废弃,移到网络模块*/
#define CONFIG_PFM_SNTP_TIMEOUT         "SNTP Timeout       :"
//#define CONFIG_PFM_MANUALLY_SET_DATE    "Manually Set Date  :"
//#define CONFIG_PFM_MANUALLY_SET_TIME    "Manually Set Time  :"
#define CONFIG_PFM_DST_ENABLE           "Enable DST         :"
#define CONFIG_PFM_DST_TYPE             "DST Type           :"
#define CONFIG_PFM_DST_LOCATION         "Location           :"
#define CONFIG_PFM_DST_LOCATION_2       "DST Location       :"
#define CONFIG_PFM_DST_LOCATION_3       "DSTLocation        :"
#define CONFIG_PFM_DST_FIXED_TYPE       "DST Fixed Type     :"
#define CONFIG_PFM_DST_RULE_MODE        "DST Rule Mode      :"
#define CONFIG_PFM_DST_MIN_OFFSET       "DST Min Offset     :"
#define CONFIG_PFM_DST_START_MON        "DST Start Mon      :"
#define CONFIG_PFM_DST_START_WEEK       "DST Start Week     :"
#define CONFIG_PFM_DST_START_WDAY       "DST Start Wday     :"
#define CONFIG_PFM_DST_START_HOUR       "DST Start Hour     :"
//#define CONFIG_PFM_DST_START_MIN        "DST Start Min      :"
#define CONFIG_PFM_DST_END_MON          "DST End Mon        :"
#define CONFIG_PFM_DST_END_WEEK         "DST End Week       :"
#define CONFIG_PFM_DST_END_WDAY         "DST End Wday       :"
#define CONFIG_PFM_DST_END_HOUR         "DST End Hour       :"
//#define CONFIG_PFM_DST_END_MIN          "DST End Min        :"

#define CONFIG_PFM_DATE_TIME_DISPLAY    "--DateTime Display--:"
#define CONFIG_PFM_TIME_DISPLAY_ENABLE  "Enable TimeDisplay :"
#define CONFIG_PFM_TIME_DISPLAY_STYLE   "Time Display Style :"
#define CONFIG_PFM_DATE_DISPLAY_STYLE   "Date Display Style :"
#define CONFIG_PFM_DATE_SEPARATOR       "Date Separator     :"


/*phone feature config subModule screenSaver*/
#define CONFIG_PFM_SCREENSAVER_SERIAL_NUMBER  CONFIG_PFM_SCREENSAVER_SN
#define CONFIG_PFM_SCREENSAVER          "--ScreenSaver Config-- :"
#define CONFIG_PFM_SCREENSAVER_TYPE     "Screen Saver Type  :"
#define CONFIG_PFM_SCREEN_TIMEOUT       "Screen Timeout     :"
#define CONFIG_PFM_ACTIVEPERIOD_ENABLE  "Enable ActivePeriod:"
#define CONFIG_PFM_PEROID_ONE_START     "Period One Start   :"
#define CONFIG_PFM_PREOID_ONE_END_TIME  "Period One End Time:"
#define CONFIG_PFM_PEROID_TWO_START     "Period Two Start   :"
#define CONFIG_PFM_PREOID_TWO_END_TIME  "Period Two End Time:"
#define CONFIG_PFM_SCREENSAVER_APP      "Screen Saver App   :"
#define CONFIG_PFM_SLEEP_AFTER_ACTIVE   "Sleep After Active :"
#define CONFIG_PFM_SLEEP_TIMEOUT        "Sleep Timeout      :"

/*phone feature config subModule softkey*/
#define CONFIG_PFM_SOFTKEY_SERIAL_NUMBER  CONFIG_PFM_SOFTKEY_SN
#define CONFIG_PFM_SOFTKEY              "--Softkey Config-- :"
#define CONFIG_PFM_DESKTOP_SOFTKEY      "Desktop Softkey    :"
#define CONFIG_PFM_TALKING_SOFTKEY      "Talking Softkey    :"
#define CONFIG_PFM_RINGING_SOFTKEY      "Ringing Softkey    :"
#define CONFIG_PFM_ALERTING_SOFTKEY     "Alerting Softkey   :"
#define CONFIG_PFM_XALERTING_SOFTKEY    "XAlerting Softkey  :"
#define CONFIG_PFM_CONFERENCE_SOFTKEY   "Conference Softkey :"
#define CONFIG_PFM_WAITING_SOFTKEY      "Waiting Softkey    :"
#define CONFIG_PFM_ENDING_SOFTKEY       "Ending Softkey     :"
#define CONFIG_PFM_DIALERPRE_SOFTKEY    "DialerPre Softkey  :"
#define CONFIG_PFM_DIALERCALL_SOFTKEY   "DialerCall Softkey :"
#define CONFIG_PFM_DIALERXFER_SOFTKEY   "DialerXfer Softkey :"
#define CONFIG_PFM_DIALERCFWD_SOFTKEY   "DialerCfwd Softkey :"
#define CONFIG_PFM_DESKTOP_CLICK        "Desktop Click      :"
#define CONFIG_PFM_DIALER_CLICK         "Dailer  Click      :"
#define CONFIG_PFM_CALL_CLICK           "Call    Click      :"
#define CONFIG_PFM_DESKTOP_LONGPRESS    "Desktop Long Press :"
#define CONFIG_PFM_RINGING_CLICK        "Ringing Click      :"
#define CONFIG_PFM_SOFTKEY_MODE         "Softkey Mode       :"
#define CONFIG_PFM_SOFTKEY_EXIT_STYLE   "SoftKey Exit Style :"

/*phone feature config subModule broadsoft agent*/
#define CONFIG_PFM_BWF_AGEN_SERIAL_NUMBER  CONFIG_PFM_BWF_AGEN_SN
#define CONFIG_PFM_BWF_AGENT            "-- Agent Config--  :"
#define CONFIG_PFM_AGENT_USERNAME       "Agent Username     :"
#define CONFIG_PFM_AGENT_PASSWORD       "Agent Password     :"
#define CONFIG_PFM_AGENT_NUMBER         "Agent Number       :"
#define CONFIG_PFM_AGENT_SIPLINE        "Agent Sipline      :"
#define CONFIG_PFM_AGENT_STATUS         "Agent Status       :"
#define CONFIG_PFM_AGENT_STATUS_REASON  "Agent Status Reason:"
#define CONFIG_PFM_AGENT_TYPE           "Agent Type         :"
#define CONFIG_PFM_AGNET_INFORMAT       "Agent State        :"
#define CONFIG_PFM_AGENT_CLEAR_CALLLOG  "Agent Clear CallLog:"      /* Agent Logoff时是否清除通话记录 */

/*phone feature config subModule BW calllogs 和directory公用配置项名称*/
#define CONFIG_PFM_BW_DIRECTORY_SERIAL_NUMBER  CONFIG_PFM_BW_DIRECTORY_SN
#define BW_CALLOSG_PREFIX               "BWCLog"
#define BW_DIR_PREFIX                   "BWDir"
#define CONFIG_PFM_BW_CALLLOGS          "--BW Calllogs--    :"
#define CONFIG_PFM_BW_DIRECTORY         "--BW Directory--   :"
#define CONFIG_PFM_BW_TITLE             "Title              :"
#define CONFIG_PFM_BW_URL               "URL                :"
#define CONFIG_PFM_BW_USERNAME          "Username           :"
#define CONFIG_PFM_BW_PASSWORD          "Password           :"
#define CONFIG_PFM_BW_SIPLINE           "SipLine            :"

/*phone feature config subModule LDAP*/
#define CONFIG_PFM_LDAPSERIAL_NUMBER  CONFIG_PFM_LDAP_SN
#define CONFIG_PFM_LDAP                 "--LDAP Config--    :"
#define CONFIG_PFM_LDAP_PERFIX          "LDAP"
#define CONFIG_PFM_LDAP_TITLE           "Title              :"
#define CONFIG_PFM_LDAP_SERVER          "Server             :"
#define CONFIG_PFM_LDAP_PORT            "port               :"
#define CONFIG_PFM_LDAP_BASE            "Base               :"
#define CONFIG_PFM_LDAP_USE_SSL         "Use SSL            :"
#define CONFIG_PFM_LDAP_VERSION         "Version            :"
#define CONFIG_PFM_LDAP_CALLING_LINE    "Calling Line       :"
#define CONFIG_PFM_LDAP_BIND_LINE       "Bind Line          :"
#define CONFIG_PFM_LDAP_SEARCH_ENABLE   "Enable Search      :"
#define CONFIG_PFM_LDAP_ANONYMOUS       "Anonymous          :"
#define CONFIG_PFM_LDAP_AUTHENTICATE    "Authenticate       :"
#define CONFIG_PFM_LDAP_USERNAME        "Username           :"
#define CONFIG_PFM_LDAP_PASSWORD        "Password           :"
#define CONFIG_PFM_LDAP_TEL_ATTR        "Tel Attr           :"
#define CONFIG_PFM_LDAP_MOBILE_ATTR     "Mobile Attr        :"
#define CONFIG_PFM_LDAP_OTHER_ATTR      "Other Attr         :"
#define CONFIG_PFM_LDAP_NAME_ATTR       "Name Attr          :"
#define CONFIG_PFM_LDAP_SORT_ATTR       "Sort Attr          :"
#define CONFIG_PFM_LDAP_DISPLAYNAME     "Displayname        :"
#define CONFIG_PFM_LDAP_NUM_FILTER      "Number Filter      :"
#define CONFIG_PFM_LDAP_NAME_FILTER     "Name Filter        :"
#define CONFIG_PFM_LDAP_OUTGOING_SEARCH "Out Call Search    :"
#define CONFIG_PFM_LDAP_INCOMING_SEARCH "In Call Search     :"

#define CONFIG_PFM_LDAP_MAX_HITS        "Max Hits           :"

/*phone feature config subModule xml phonebook*/
#define CONFIG_PFM_XML_CONTACT_NUMBER  CONFIG_PFM_XML_CONTACT_SN
#define CONFIG_PFM_XML                  "--Xml PhoneBook--  :"
#define CONFIG_PFM_XML_PERFIX           "XML-PBook"
#define CONFIG_PFM_XML_NAME             "Name               :"
#define CONFIG_PFM_XML_ADDR             "Addr               :"
#define CONFIG_PFM_XML_USERNAME         "UserName           :"
#define CONFIG_PFM_XML_PASSWD           "PassWd             :"
#define CONFIG_PFM_XML_SIPLINE          "Sipline            :"
#define CONFIG_PFM_XML_BINDLINE         "BindLine           :"
#define CONFIG_PFM_XML_POLICY           "Policy             :"
#define CONFIG_PFM_XML_AUTH             "Auth               :"
#define CONFIG_PFM_XML_PHONEBOOK_GROUPS "Phonebook Groups   :"

#define CONFIG_PFM_TIMEPLAN             "--Time Plan List--  :"
#define CONFIG_PFM_TIMEPLAN_PREFIX      "TimePlan"
#define CONFIG_PFM_TIMEPLAN_TYPE        "Type                :"
#define CONFIG_PFM_TIMEPLAN_REPEAT      "Repeat              :"
#define CONFIG_PFM_TIMEPLAN_REPEATDATE  "Repeat Date         :"
#define CONFIG_PFM_TIMEPLAN_STARTTIME   "Start Time          :"
#define CONFIG_PFM_TIMEPLAN_ENDTIME     "End Time            :"
#define CONFIG_PFM_TIMEPLAN_EXTRA       "Extra               :"
#define CONFIG_PFM_TIMEPLAN_START_INTIME "Start Now In Time   :"
#define CONFIG_PFM_TIMEPLAN_STATE       "Status              :"

#define CONFIG_ANDROID_MODULE               "<ANDROID CONFIG MODULE>"
#define CONFIG_ANDROID_DIALERCONF_SOFTKEY   "DialerConf Softkey :"
#define CONFIG_ANDROID_DIDLE_SOFTKEY        "DIdle Softkey      :"
#define CONFIG_ANDROID_DTALKING_SOFTKEY     "DTalking Softkey   :"
#define CONFIG_ANDROID_DRING_SOFTKEY        "DRing Softkey      :"
#define CONFIG_ANDROID_DALERTING_SOFTKEY    "DAlerting Softkey  :"
#define CONFIG_ANDROID_DXALERTING_SOFTKEY   "DXAlerting Softkey :"
#define CONFIG_ANDROID_DCONFERENCE_SOFTKEY  "DConference Softkey:"
#define CONFIG_ANDROID_DENDING_SOFTKEY      "DEnding Softkey    :"
#define CONFIG_ANDROID_DPREDIAL_SOFTKEY     "DPredial Softkey   :"
#define CONFIG_ANDROID_DDIALING_SOFTKEY     "DDialing Softkey   :"
#define CONFIG_ANDROID_DDIALERCFWD_SOFTKEY  "DDialerCfwd Softkey:"
#define CONFIG_ANDROID_DDIALERXFER_SOFTKEY  "DDialerXfer Softkey:"
#define CONFIG_ANDROID_DSELECTION_SOFTKEY   "DSlection Softkey  :"

#define CONFIG_DISPLAY_LIST                 "--Display Config-- :"
#define CONFIG_OPERATOR_MODE                "Operator Mode      :"
#define CONFIG_ENABLE_SHORTCUTS             "Enable Shortcuts   :"
#define CONFIG_ENABLE_LCD_PASSWORD          "Enable LCD Password:"

#define CONFIG_DSP_LIST                     "--Dsp Config--     :"
#define CONFIG_MOSAIC_ENABLE                "Video DisplayMosaic:"

#define CONFIG_TELE_LIST                    "--Tele Config--    :"
#define CONFIG_ENABLE_RECORD                "Enable Record      :"
#define CONFIG_ENABLE_IM_APP                "Enable IM App      :"
#define CONFIG_OFFHOOK_OPEN_APP             "Offhook to Open App:"
#define CONFIG_IM_APP_PACKAGE_INFO          "IM App Package Info:"
#define CONFIG_SUPPORTED_IM_SET             "Supported IM Set   :"
#define CONFIG_HIDE_LOCAL_CODE              "Hide Local Code    :"
#define CONFIG_COUNTRY_CODE                 "Country Code       :"
#define CONFIG_UPDATE_DIAL_CALL             "Update Dial Call   :"

/*dm config module*/
#define CONFIG_DM_MODULE                "<DEVICE MANAGER MODULE>"
#define CONFIG_DM_ONHOOK_TIME           "Onhook Time        :"
#define CONFIG_DM_ENABLE_HOOKFLASH      "Enable Hookflash   :"
#define CONFIG_DM_KEY_LONG_PRESS_TIME   "Key Long Press Time:"
#define CONFIG_DM_KEY_LONG_LONG_PRESS_TIME "Key Long Long Press Time:"

#define CONFIG_MM_MODULE_SERIAL_NUMBER  CONFIG_MM_MODULE_SN
#define MM_CONF_TABLE_HEAD   "<MM CONFIG MODULE>"
#define MM_PHONE_CONF_TABLE_HEAD   "--PHONE CONFIG--   :"
#define CONFIG_MM_AUDIO_CODEC_SETS      "Audio Codec Sets   :"
#define CONFIG_MM_G723_BIT_RATE         "G723 Bit Rate      :"
#define CONFIG_MM_ILBC_PAYLOAD_TYPE     "ILBC Payload Type  :"
#define CONFIG_MM_ILBC_PAYLOAD_LEN      "ILBC Payload Len   :"
#define CONFIG_MM_AMR_PAYLOAD_TYPE      "AMR Payload Type   :"
#define CONFIG_MM_AMRWB_PAYLOAD_TYPE    "AMRWB Payload Type :"
#define CONFIG_MM_G726_16_PAYLOAD_TYPE  "G726-16 Payload Type:"
#define CONFIG_MM_G726_24_PAYLOAD_TYPE  "G726-24 Payload Type:"
#define CONFIG_MM_G726_32_PAYLOAD_TYPE  "G726-32 Payload Type:"
#define CONFIG_MM_G726_40_PAYLOAD_TYPE  "G726-40 Payload Type:"
#define CONFIG_MM_VAD                   "VAD                :"
#define CONFIG_MM_GROUP_RING            "Enable Group Ring  :"
#define CONFIG_MM_DTMF_PAYLOAD_TYPE     "Dtmf Payload Type  :"
#define CONFIG_MM_OPUS_PAYLOAD_TYPE     "Opus Payload Type  :"
#define CONFIG_MM_OPUS_SAMPLE_RATE      "Opus Sample  Rate  :"
#define CONFIG_MM_VIDEO_CODEC_SETS      "Video Codec Sets   :"
#define CONFIG_MM_VIDEO_FRAME_RATE      "Video Frame Rate   :"
#define CONFIG_MM_VIDEO_BIT_RATE        "Video Bit Rate     :"
#define CONFIG_MM_VIDEO_RESOLUTION      "Video Resolution   :"
#define CONFIG_MM_VIDEO_DIRECTION       "Video Negotiate Dir:"

//#define CONFIG_MM_VIDEO_DISPLAYMOSAIC   "Video DisplayMosaic:"
#define CONFIG_MM_H264_PAYLOAD_TYPE     "H264 Payload Type  :"
#define CONFIG_MM_RESV_AUDIO_BAND       "Resv Audio Band    :"
#define CONFIG_MM_H265_PAYLOAD_TYPE     "H265 Payload Type  :"
#define CONFIG_MM_MPA_ROBUST_PAYLOAD_TYPE  "Mpa-robust Payload Type:"

#define CONFIG_MM_HTL_START_PORT        "HTL Start Port     :"
#define CONFIG_MM_TRP_INITIAL_PORT      "RTP Initial Port   :"
#define CONFIG_MM_HTL_PORT_NUMBER       "HTL Port Number    :"
#define CONFIG_RTP_PORT_QUANTITY        "RTP Port Quantity  :"
#define CONFIG_RTP_KEEP_ALIVE           "RTP Keep Alive     :"
#define CONFIG_RTP_RELAY                "RTP Relay          :"
#define CONFIG_MM_RTCP_CNAME_USER       "RTCP CNAME User    :"
#define CONFIG_MM_RTCP_CNAME_HOST       "RTCP CNAME Host    :"
#define CONFIG_MM_SELECT_YOURTONE       "Select Your Tone   :"
#define CONFIG_MM_SIGNAL_STANDARD       "Signal Standard    :"
#define CONFIG_MM_SIDE_TONE_GAIN        "Sidetone GAIN      :"
#define CONFIG_MM_REMOTR_PLAY_DTMF      "Play Egress DTMF   :"

#define CONFIG_MM_SIGNAL_DIAL_TONE      "Dial Tone          :"
#define CONFIG_MM_SIGNAL_RINGBACK_TONE  "Ringback Tone      :"
#define CONFIG_MM_SIGNAL_BUSY_TONE      "Busy Tone          :"
#define CONFIG_MM_SIGNAL_CONGEST_TONE   "Congestion Tone    :"
#define CONFIG_MM_SIGNAL_CALLWAIT_TONE  "Call waiting Tone  :"
#define CONFIG_MM_SIGNAL_HOLDING_TONE   "Holding Tone       :"
#define CONFIG_MM_SIGNAL_ERROR_TONE     "Error Tone         :"
#define CONFIG_MM_SIGNAL_STUTTER_TONE   "Stutter Tone       :"
#define CONFIG_MM_SIGNAL_INFORMAT_TONE  "Information Tone   :"
#define CONFIG_MM_SIGNAL_DIALRECALL_TONE "Dial Recall Tone   :"
#define CONFIG_MM_SIGNAL_MESSAGE_TONE   "Message Tone       :"
#define CONFIG_MM_SIGNAL_HOWLER_TONE    "Howler Tone        :"
#define CONFIG_MM_SIGNAL_NUMUNOBTIANBLE_TONE "Number Unobtainable:"
#define CONFIG_MM_SIGNAL_WAR_TONE       "Warning Tone       :"
#define CONFIG_MM_SIGNAL_RECORD_TONE    "Record Tone        :"
#define CONFIG_MM_SIGNAL_AUTOANSWER_TONE    "Auto Answer Tone   :"

#define CONFIG_VQM_MODULE_SERIAL_NUMBER  CONFIG_VQM_MODULE_SN 
#define CONFIG_VQM_MODULE               "<VQM CONFIG MODULE>"
#define CONFIG_VQM_SESSIONREPORT        "Session Report     :"
#define CONFIG_VQM_INTERVALREPORT       "Interval Report    :"
#define CONFIG_VQM_INTERVALPERIOD       "Interval Period    :"
#define CONFIG_VQM_MOSLQWARNING         "MOS-LQ Warning     :"
#define CONFIG_VQM_MOSLQCRITICAL        "MOS-LQ Critical    :"
#define CONFIG_VQM_DELAYWARNING         "Delay Warning      :"
#define CONFIG_VQM_DELAYCRITICAL        "Delay Critical     :"
#define CONFIG_VQM_PHONEREPORT          "Phone Report       :"
#define CONFIG_VQM_WEBREPORT            "WEB Report         :"

#define DSP_CONF_TABLE_HEAD   "<DSP CONFIG MODULE>"
#define CONFIG_DSP_RHS_TYPE              "EHS Type           :"


#define CONFIG_CTI_MODULE_SERIAL_NUMBER  CONFIG_CTI_MODULE_SN
#define CONFIG_MODULE_CTI   "<CTI CONFIG MODULE>"
#define CONFIG_CTI_ENABLED_ACTIVE_URI           "Enabled Active Uri :"
#define CONFIG_CTI_ENABLED_ACTION_URL           "Enabled Action Url :"
#define CONFIG_CTI_ACTION_URL_REPORT_TYPE       "Action Url Type    :"
#define CONFIG_CTI_ACTION_EVENT_LEVEL           "Action Event Level :"
#define CONFIG_CTI_ACTIVE_URI_IP                "Active Uri IP      :"
#define CONFIG_CTI_START_REBOOT_URL             "Start Reboot Url   :"
#define CONFIG_CTI_BOOT_COMPLETE_URL            "Boot Completed Url :"
#define CONFIG_CTI_IP_CHANGED_URL               "IP Change Url      :"
#define CONFIG_CTI_NEW_CONFIG_URL               "New Config Url     :"
#define CONFIG_CTI_UPGRADING_URL                "Update Cfg Url     :"
#define CONFIG_CTI_NEW_FIRMWARE_URL             "New Firmware Url   :"
#define CONFIG_CTI_UPGRADING_FIRMWARE_URL       "Update Firmware Url:"
#define CONFIG_CTI_LINE_REGTER_OK_URL           "Reg On Url         :"
#define CONFIG_CTI_LINE_UNREGISTER_URL          "Reg Off Url        :"
#define CONFIG_CTI_LINE_REGISTER_FAILED_URL     "Reg Failed Url     :"
#define CONFIG_CTI_OFF_HOOK_URL                 "Offhook Url        :"
#define CONFIG_CTI_ON_HOOK_URL                  "Onhook Uri         :"
#define CONFIG_CTI_PHONE_STATE_IDLE_URL         "PhoneState Idle Url:"
#define CONFIG_CTI_PHONE_STATE_TALKING_URL      "PhoneState Talking :"
#define CONFIG_CTI_PHONE_STATE_RINGING_URL      "PhoneState Ringing :"
#define CONFIG_CTI_AUDIO_DEV_MODE_CHANGED_URL   "Audio Dev Changed  :"
#define CONFIG_CTI_DND_ON_URL                   "DND On Url         :"
#define CONFIG_CTI_DND_OFF_URL                  "DND Off Url        :"
#define CONFIG_CTI_ALWAYS_FWD_ON_URL            "Always FWD On Url  :"
#define CONFIG_CTI_ALWAYS_FWD_OFF_URL           "Always FWD Off Url :"
#define CONFIG_CTI_BUSY_FWD_ON_URL              "Busy FWD On Url    :"
#define CONFIG_CTI_BUSY_FWD_OFF_URL             "Busy FWD Off Url   :"
#define CONFIG_CTI_NO_ANSWER_FWD_ON_URL         "No Ans FWD On Url  :"
#define CONFIG_CTI_NO_ANSWER_FWD_OFF_URL        "No Ans FWD Off Url :"
#define CONFIG_CTI_MUTE_ON_URL                  "Mute On Url        :"
#define CONFIG_CTI_MUTE_OFF_URL                 "Mute Off Url       :"
#define CONFIG_CTI_CALL_INCMOING_URL            "Incmoing Call Url  :"
#define CONFIG_CTI_CALL_INCOMING_URL            "Incoming Call Url  :"
#define CONFIG_CTI_CALL_OUTGOING_URL            "Outgoing Call Url  :"
#define CONFIG_CTI_CALL_TALKING_URL             "Call Active Url    :"
#define CONFIG_CTI_CALL_END_URL                 "Call Stop Url      :"
#define CONFIG_CTI_CALL_TRANSFER_URL            "Transfer Url       :"
#define CONFIG_CTI_CALL_BTRANSFER_URL           "B Transfer Url     :"
#define CONFIG_CTI_CALL_ATRANSFER_URL           "A Transfer Url     :"
#define CONFIG_CTI_CALL_HOLD_ON_URL             "Hold On Url        :"
#define CONFIG_CTI_CALL_HOLD_OFF_URL            "Hold Off Url       :"
#define CONFIG_CTI_CALL_HELD_ON_URL             "Held On Url        :"
#define CONFIG_CTI_CALL_HELD_OFF_URL            "Held Off Url       :"
#define CONFIG_CTI_CALL_MUTE_ON_URL             "Mute On Call Url   :"
#define CONFIG_CTI_CALL_MUTE_OFF_URL            "Mute Off Call Url  :"
#define CONFIG_CTI_CALL_RECORD_ON_URL           "Record On Call Url :"
#define CONFIG_CTI_CALL_RECORD_OFF_URL          "Record Off Call Url:"
#define CONFIG_CTI_IDLE_TO_BUSY                 "Idle to Busy Url   :"
#define CONFIG_CTI_BUSY_TO_IDLE                 "Busy to Idle Url   :"
#define CONFIG_CTI_NEW_MISSED_CALL_URL          "New Missed call Url:"
#define CONFIG_CTI_NEW_MWI_URL                  "New MWI Url        :"
#define CONFIG_CTI_NEW_SMS_URL                  "New SMS Url        :"
#define CONFIG_CTI_WEB_AUTH_CHANGED             "Web Auth Changed Url:"
#define CONFIG_CTI_ECHO_TEST_URL                "Echo Test Url      :"

/*CTI模块下自动化测试子模块*/
#define CONFIG_CTI_AT_NUMBER  CONFIG_CTI_AT_SN
#define CONFIG_CTI_AT_MODULE                   "--CTI AT Config--  :"
#define CONFIG_CTI_AT_ENABLED                  "At Enabled         :"
#define CONFIG_CTI_AT_SERVER                   "At Server          :"

#define CONFIG_ATE_MODULE       "<ATE CONFIG MODULE>"
#define CONFIG_ATE_ID           "ATE Id            :"

#define CONFIG_MODULE_PROP   "<PROP CONFIG MODULE>"
//#define CONFIG_PROP_SUPPORT_MAX_PORT     "Max Ports         :"
#define CONFIG_PROP_SUPPORT_MAX_CALLS    "Max Calls         :"
#define CONFIG_PROP_SUPPORT_MAX_SIP_LINE "Max sip Lines     :"
#define CONFIG_PROP_SUPPORT_VIDEO        "Support Video     :"
#define CONFIG_PROP_SUPPORT_ROUTE_MODE   "Support Route Mode:"
#define CONFIG_PROP_SUPPORT_WIFI         "Support Wifi      :"
#define CONFIG_PROP_SUPPORT_MOBILE       "Support Mobile    :"
#define CONFIG_PROP_SUPPORT_MDNS         "Support Mdns      :"
#define CONFIG_PROP_SUPPORT_DB           "Support DB        :"
#define CONFIG_PROP_SUPPORT_NEDB         "Support NEDB      :"
#define CONFIG_PROP_VENDOR_INFO          "Vendor Info       :"
#define CONFIG_PROP_MODEL_INFO           "Model Info        :"
#define CONFIG_PROP_SERIES_INFO          "Series Info       :"
#define CONFIG_PROP_SYS_VERSION_FILE     "Sys Version Info  :"
#define CONFIG_PROP_KEY_MAPS_FILE        "Key Maps File     :"
#define CONFIG_PROP_SYS_KEY_FILE         "Sys Key File      :"
#define CONFIG_PROP_RECORD_FILE_PATH     "Default Rec Path  :"
#define CONFIG_PROP_FUNCKEY_NUMS         "Funckey Nums      :"
#define CONFIG_PROP_FUNCKEY_BLOCKS       "Funckey Blocks    :"
#define CONFIG_PROP_SIDEKEY_NUMS         "Sidekey Nums      :"
#define CONFIG_PROP_SIDEKEY_BLOCKS       "Sidekey Blocks    :"
#define CONFIG_PROP_EXTERNKEY_NUMS       "Externkey Nums    :"
#define CONFIG_PROP_EXTERNKEY_BLOCKS     "Externkey Blocks  :"
#define CONFIG_PROP_SOFTDSSKEY_NUMS      "Soft Dsskey Nums  :"
#define CONFIG_PROP_LINEKEY_NUMS         "LineKey  Nums     :"
#define CONFIG_PROP_HARD_LINE_NUMS       "Hard Line Nums    :"

#define CONFIG_PROP_ROMFS_PATH           "ROM FS Path       :"
#define CONFIG_PROP_ROMFS_NAME           "ROM Name          :"
#define CONFIG_PROP_LDAP_NUMS            "Ldap Nums         :"  /*ldap服务器的数目*/
#define CONFIG_PROP_NET_PHONEBOOK_NUMS   "Net Phonebook Nums:"  /*xml服务器的数目*/
#define CONFIG_PROP_NET_CONTACT_NUMS     "Net Contact Nums  :"  /*网络电话本联系人的数目*/
#define CONFIG_PROP_CONTACT_NUMS         "Contact Nums      :"
#define CONFIG_PROP_BLACKLIST_NUMS       "Blacklist Nums    :"
#define CONFIG_PROP_CALLBARRING_NUMS     "CallBarring Nums  :"
#define CONFIG_PROP_WHITELIST_NUMS       "Whitelist Nums    :"
#define CONFIG_PROP_CALL_LOG_NUMS        "Call Log Nums     :"
#define CONFIG_PROP_MESSAGE_NUMS         "Message Nums      :"
#define CONFIG_PROP_RINGS_NUMS           "Rings Nums        :"
#define CONFIG_PROP_RINGS_SIZE           "Rings Size        :"
#define CONFIG_PROP_REMOTE_IPCAMERA_NUMS "RemoteIPCameraNums:"
#define CONFIG_PROP_ACTION_PLAN_NUMS     "Action Plan Nums  :"
#define CONFIG_PROP_DIAL_PLAN_NUMS       "Dial Plan Nums    :"
#define CONFIG_PROP_CONTACT_GROUP_NUMS   "Contact Group Nums:"
#define CONFIG_PROP_POWER_CONSUMPTION    "Power Consumption :"
#define CONFIG_PROP_SYSTEM_NAME          "System Name       :"
#define CONFIG_PROP_VERSION_TITLE        "Version Title     :"
#define CONFIG_PROP_COMMON_CONFIG_NAME   "Common Config Name:"
#define CONFIG_PROP_SERIAL_NUMBER        "Serial Number     :"
#define CONFIG_PROP_HTTP_USER_AGENT      "HTTP User Agent   :"
#define CONFIG_PROP_SIP_USER_AGENT       "SIP User Agent    :"
#define CONFIG_PROP_HOST_NAME            "Host Name         :"
#define CONFIG_PROP_VENDOR_MAC_RANGE     "Vendor MAC Range  :"
#define CONFIG_PROP_RESET_TABLE_AGGR     "Reset Table AGGR  :"
#define CONFIG_PROP_RESET_ETC_AGGR       "Reset ETC AGGR    :"
#define CONFIG_PROP_DEFAULT_RING_NUMS    "Default Ring Nums :"

#define CONFIG_PROP_HS_EXT_DEVICE_NUMS   "Hotspot Ext Nums  :"
#define CONFIG_PROP_HS_GROUP_NUMS        "Hotspot Group Nums:"

#define CONFIG_PROP_LED_BLINK_NORMAL     "Led Blink Normal  :"
#define CONFIG_PROP_LED_BLINK_FAST       "Led Blink Fast    :"
#define CONFIG_PROP_LED_BLINK_SLOW       "Led Blink Slow    :" /*3000/3000 表示亮灭时间，单位毫秒*/
#define CONFIG_PROP_ACCOUNT_ADMIN_NUM    "Admin Account Nums:"
#define CONFIG_PROP_GET_MAC_NUMBER       "Get Mac Number    :"
#define CONFIG_PROP_WIFI_NUMS            "Wifi Nums         :"
#define CONFIG_PROP_NET_PRIORITY         "Net Priority      :"

#define CONFIG_MT_MODULE_SERIAL_NUMBER  CONFIG_MT_MODULE_SN
#define CONFIG_MODULE_MT   "<MAINTENANCE CONFIG MODULE>"
#define CONFIG_MT_CONTACT_UPDATE_MODE     "Contact Update Mode:"
#define CONFIG_MT_ENABLE_SERVER_DIGEST    "Auto Server Digest :"

#define CONFIG_AP_MODULE_SERIAL_NUMBER  CONFIG_AP_MODULE_SN
#define CONFIG_MODULE_AP   "<AUTOUPDATE CONFIG MODULE>"
#define CONFIG_AP_DEFAULT_USERNAME      "Default Username   :"
#define CONFIG_AP_DEFAULT_PASSWORD      "Default Password   :"
#define CONFIG_AP_INPUT_CFG_FILE_NAME   "Input Cfg File Name:"
#define CONFIG_AP_DEVICE_CFG_FILE_KEY   "Device Cfg File Key:"
#define CONFIG_AP_COMMON_CFG_FILE_KEY   "Common Cfg File Key:"
#define CONFIG_AP_COMMON_CFG_ENABLE     "Download CommonConf:"
#define CONFIG_AP_SAVE_PROVISION_INFO   "Save Provision Info:"
#define CONFIG_AP_CHECK_FAILTIMES       "Check FailTimes    :"
#define CONFIG_AP_FLASH_SERVER_IP       "Flash Server IP    :"
#define CONFIG_AP_FLASH_FILE_NAME       "Flash File Name    :"
#define CONFIG_AP_FLASH_PROTOCOL        "Flash Protocol     :"
#define CONFIG_AP_FLASH_MODE            "Flash Mode         :"
#define CONFIG_AP_FLASH_INTERVAL        "Flash Interval     :"
#define CONFIG_AP_AUTO_ETC_URL          "Auto Etc Url       :"
#define CONFIG_AP_AUTO_ETC_USER         "Auto Etc User      :"
#define CONFIG_AP_AUTO_ETC_PASSWORD     "Auto Etc Password  :"
#define CONFIG_AP_AUTO_CTT_URL          "Auto Pbook Url     :"
#define CONFIG_AP_AUTO_CTT_USER         "Auto Pbook User    :"
#define CONFIG_AP_AUTO_CTT_PASSWORD     "Auto Pbook Password:"
#define CONFIG_AP_AUTO_DEF_CFG_URL      "Auto Def CFG Url   :"
#define CONFIG_AP_AUTO_DEF_CFG_USER     "Auto Def CFG User  :"
#define CONFIG_AP_AUTO_DEF_CFG_PASSWORD "Auto Def CFG Password:"
#define CONFIG_AP_COMMON_CFG_DIGEST     "Common Cfg Digest  :"
#define CONFIG_AP_DEVICE_CFG_DIGEST     "Device Cfg Digest  :"
#define CONFIG_AP_PSWD_ENCRYPTION       "AP Pswd Encryption :"

#define CONFIG_AP_FLASH_COMMON_CFG_DIGEST       "Flash Common Digest:"
#define CONFIG_AP_FLASH_DEVICE_CFG_DIGEST       "Flash Device Digest:"
#define CONFIG_AP_PNP_COMMON_CFG_DIGEST         "PNP Common Digest  :"
#define CONFIG_AP_PNP_DEVICE_CFG_DIGEST         "PNP Device Digest  :"
#define CONFIG_AP_DHCP_COMMON_CFG_DIGEST        "DHCP Common Digest :"
#define CONFIG_AP_DHCP_DEVICE_CFG_DIGEST        "DHCP Device Digest :"
#define CONFIG_AP_FDMS_COMMON_CFG_DIGEST        "FDMS Common Digest :"
#define CONFIG_AP_FDMS_DEVICE_CFG_DIGEST        "FDMS Device Digest :"
#define CONFIG_AP_ETC_DIGEST                    "Etc Digest         :"
#define CONFIG_AP_CONTACT_DIGEST                "Contact Digest     :"
#define CONFIG_AP_DEF_CFG_DIGEST                "Default cfg Digest :"
#define CONFIG_AP_CONTACT_INTERVAL              "update PB Interval :"
#define CONFIG_AP_MDNS_COMMON_CFG_DIGEST       "MDNS Common Digest:"
#define CONFIG_AP_MDNS_DEVICE_CFG_DIGEST       "MDNS Device Digest:"
#define CONFIG_AP_RPS_DEVICE_CFG_DIGEST         "RPS Device Digest  :"

#define CONFIG_OTA_MODULE_SERIAL_NUMBER  CONFIG_OTA_MODULE_SN
#define CONFIG_MODULE_OTA               "<OTA CONFIG MODULE>"
#define CONFIG_OTA_FDPS_ENABLED         "FDPS Enable        :"
#define CONFIG_OTA_FDPS_SERVER          "FDPS Server        :"
#define CONFIG_OTA_FDPS_USER            "FDPS User          :"
#define CONFIG_OTA_FDPS_PASSWORD        "FDPS Password      :"
#define CONFIG_OTA_FDPS_DIGEST        	"FDPS digest        :"
#define CONFIG_OTA_ENABLED_CLOUD        "Enabled Cloud      :"
#define CONFIG_OTA_CLOUD_SERVER         "Cloud Server       :"
#define CONFIG_OTA_CLOUD_USER           "cloud User         :"
#define CONFIG_OTA_CLOUD_PASSWORD       "cloud Password     :"
#define CONFIG_OTA_FIRMWARE_UPDATE_MODE "Firmware Updae Mode:"
#define CONFIG_OTA_FIRMWARE_URL         "Firmware Url       :"
#define CONFIG_OTA_FIRMWARE_USER        "Firmware User      :"
#define CONFIG_OTA_FIRMWARE_PASSWORD    "Firmware password  :"
#define CONFIG_OTA_FW_VER_CHECK         "Enable FW Version Check:"
#define CONFIG_OTA_FIRMWARE_DIGIEST     "Firmware Digest    :"

#define CONFIG_MODULE_RPS        "<RPS CONFIG MODULE>"
#define CONFIG_RPS_NAME          "Rps Name           :"

#define CONFIG_MODULE_DIGIUM     "<DIGIUM CONFIG MODULE>"
#define CONFIG_DIGIUM_ENABLE     "Digium Enable      :"
#define CONFIG_DIGIUM_LOCKDOWN   "Lockdown Status    :"
#define CONFIG_DIGIUM_URL        "Digium Url         :"
#define CONFIG_DIGIUM_PBX_AGENT  "Pbx User Agent     :"

#define CONFIG_MODULE_KCT        "<KCT CONFIG MODULE>"
#define CONFIG_KCT_ENABLE        "Kct Enable         :"
#define CONFIG_KCT_DOWNTYPE      "Kct DownType       :"
#define CONFIG_KCT_FWERRCODE     "Kct fwerrcode      :"
#define CONFIG_KCT_URL           "Kct Url            :"

#define CONFIG_MODULE_ALE "<ALE CONFIG MODULE>"
#define CONFIG_ALE_ENABLE "Ale Enable         :"
#define CONFIG_ALE_URL    "Ale Url            :"

#define CONFIG_MODULE_FIRMWARE_CHECK    "<FIRMWARE CHECK MODULE>"
#define CONFIG_FW_CHECK_ENABLE          "Enable Auto Upgrade:"
#define CONFIG_FW_CHECK_MAINURL         "Upgrade Server 1   :"
#define CONFIG_FW_CHECK_SUBURL          "Upgrade Server 2   :"
#define CONFIG_FW_CHECK_INTERVAL        "Auto Upgrade Interval:"

#define CONFIG_TR069_MODULE_SERIAL_NUMBER  CONFIG_TR069_MODULE_SN 
#define TR069_CONF_TABLE_HEAD      "<TR069 CONFIG MODULE>"
#define TR069_ACS_SERVER_TYPE      "ACS Server Type    :"
#define TR069_ACS_URL              "ACS URL            :"
#define TR069_ACS_USERNAME         "ACS UserName       :"
#define TR069_ACS_PASSWORD         "ACS Password       :"
#define TR069_ACS_BACKUP_URL       "ACS Backup URL     :"
#define TR069_ACS_BACKUP_USERNAME  "ACS BackupUserName :"
#define TR069_ACS_BACKUP_PASSWORD  "ACS BackupPassword :"
#define TR069_CPE_USERNAME         "CPE UserName       :"
#define TR069_CPE_PASSWORD         "CPE Password       :"
#define TR069_CPE_SERIALNUMBER     "CPE SerialNumber   :"
#define TR069_PARAMETER_KEY        "ParameterKey       :"
#define TR069_REBOOR_COMMAND_KEY   "RebootCommandKey   :"
#define TR069_PROVISION_KEY        "ProvisioningCode   :"
#define TR069_DOWNLOAD_COMMAND_KEY "DownloadCommandKey :"
#define TR069_DOWNLOAD_STATUS      "Download status    :"
#define TR069_DOWNLOAD_START_TIME  "Download Start Time:"
#define TR069_DOWNLOAD_END_TIME    "Download End Time  :"
#define TR069_UPLOAD_COMMAND_KEY   "UploadCommandKey   :"
#define TR069_UPLOAD_START_TIME    "Upload Start Time  :"
#define TR069_UPLOAD_END_TIME      "Upload End Time    :"
#define TR069_CONFIG_FILE_DIGEST   "Config File Digest :"
#define TR069_ACS_CONTACT_STATE    "ACS Contact State  :"
#define TR069_AUTO_LOGON           "TR069 Auto Logon   :"
#define TR069_AUTO_LOGIN           "TR069 Auto Login   :"
#define TR069_TONE                 "TR069 Tone         :"
#define TR069_ENABLE_TR069         "Enable TR069       :"
#define TR069_PERIODIX_INTERVAL    "Periodix Interval  :"
#define TR069_TLS_VERSION          "TLS Version        :"
#define TR069_AREA_CODE            "Area Code          :"
#define TR069_STUN_ENABLE          "STUN Enable        :"
#define TR069_STUN_SERVER_ADDR     "STUN Server Addr   :"
#define TR069_STUN_SERVER_PORT     "STUN Server Port   :"
#define TR069_STUN_LOCAL_PORT      "STUN Local Port    :"
#define TR069_HEARTBEAT_INTERVAL   "Heartbeat Interval :"
#define TR069_HEARTBEAT_RESP_TIMEOUT "Heart Resp Timeout :"
#define TR069_STATUS_MSG_SIZE      "Status Msg Size    :"

#define CONFIG_SIP_MODULE_SERIAL_NUMBER  CONFIG_SIP_MODULE_SN
#define SIP_CONF_TABLE_HEAD         "<SIP CONFIG MODULE>"
#define SIP_SIP_PORT                "SIP  Port          :"
#define SIP_STUN_ADDRESS            "Stun Address       :"
#define SIP_STUN_SERVER             "STUN Server        :"
#define SIP_STUN_PORT               "Stun Port          :"
#define SIP_STUNPORT                "STUN Port          :"
#define SIP_STUN_EFFECT_TIME        "Stun Effect Time   :"
#define SIP_STUN_REFRESH_TIME       "STUN Refresh Time  :"
#define SIP_SIP_WAIT_STUN_TIME      "SIP Wait Stun Time :"
#define SIP_SIP_DIFFERV             "SIP  Differv       :"
#define SIP_EXTERN_ADDRESS          "Extern Address     :"
#define SIP_EXTERN_NAT_ADDRS        "Extern NAT Addrs   :"
#define SIP_REG_RETRY_TIME          "Reg Retry Time     :"
#define SIP_REG_FAIL_INTERVAL       "Reg Fail Interval  :"
#define SIP_SIP_PSWD_ENCRYPTION     "SIP Pswd Encryption:"
#define SIP_STRICT_BRANCHPREFIX     "Strict BranchPrefix:"
#define SIP_VIDEO_MUTE_ATTR         "Video Mute Attr    :"
#define SIP_ENABLE_GROUP_BACKUP     "Enable Group Backup:"
#define SIP_ENABLE_RFC4475          "Enable RFC4475     :"
#define SIP_STRICY_UA_MATCH         "Strict UA Match    :"
#define SIP_ENABLE_UACSTA           "CSTA Enable        :"
#define SIP_NOTIFY_REBOOT           "Notify Reboot      :"
#define SIP_KAREL_HARD_CODE_PSWD    "Karel HardCodePaswd:"
#define SIP_ENABLE_MSG_DUMP         "Enable Message Dump:"


#define SIP_P2P_TABLE_HEAD          "--SIP P2P Config-- :"
#define SIP_P2P_ENABLE_AUTO_ANSWER  "SIP P2P Enable Auto Answer:"
#define SIP_P2P_AUTO_ANSWER_DELAY   "SIP P2P Auto Answer Delay :"
#define SIP_P2P_DTMF_MODE           "SIP P2P Dtmf Mode         :"
#define SIP_P2P_SIP_INFO_DTMF_MODE  "SIP P2P Sip Info Dtmf Mode:"
#define SIP_P2P_MISSED_CALL_LOG     "SIP P2P Missed Call Log   :"
#define SIP_P2P_ENABLE_DND          "SIP P2P Enable DND        :"
#define SIP_P2P_ENABLE_PREVIEW      "SIP P2P Enable Preview    :"
#define SIP_P2P_PREVIEW_MODE        "SIP P2P Preview Mode      :"
#define SIP_P2P_ENABLE_AUTH_REMOTE  "SIP P2P Enable Auth UAC   :"
#define SIP_P2P_AUTH_REALM          "SIP P2P Auth Realm        :"
#define SIP_P2P_AUTH_USER           "SIP P2P Auth User         :"
#define SIP_P2P_AUTH_PWD            "SIP P2P Auth Password     :"
#define SIP_P2P_USE_VPN             "SIP P2P Use VPN           :"
#define SIP_P2P_CALL_ID_FORMAT      "SIP P2P Call-ID Format    :"


#define SIP_PNP_TABLE_HEAD          "--Sip Pnp List--   :"
#define SIP_PNP_ENABLE              "PNP Enable         :"
#define SIP_PNP_IP                  "PNP IP             :"
#define SIP_PNP_PORT                "PNP Port           :"
#define SIP_PNP_TRANSPORT           "PNP Transport      :"
#define SIP_PNP_INTERVAL            "PNP Interval       :"
#define SIP_PNP_AP_URL              "PNP Provision Url  :"

#define MDNS_SUBMODULE_HEAD         "--MDNS Config--    :"
#define CONFIG_AP_MDNS_ENABLE       "MDNS enable        :"


#define CONFIG_SIP_LINE_SUBMODULE_SERIAL_NUMBER  CONFIG_SIP_LINE_SUBMODULE_SN
#define SIP_LINE_TABLE_HEAD         "--SIP Line List--  :"
#define SIP_LINE_PREFIX             "SIP"

#define SIP_PHONE_NUMBER            "Phone Number       :"
#define SIP_DISPLAY_NAME            "Display Name       :"
#define SIP_SIP_NAME                "Sip Name           :"
#define SIP_REGISTER_ADDR           "Register Addr      :"
#define SIP_REGISTER_PORT           "Register Port      :"
#define SIP_REGISTER_USER           "Register User      :"
#define SIP_REGISTER_PWD            "Register Pwd       :"
#define SIP_REGISTER_PSWD           "Register Pswd      :"
#define SIP_REGISTER_TTL            "Register TTL       :"
#define SIP_NEED_REGISTER_ON        "Need Reg On        :"
#define SIP_ENABLE_REG              "Enable Reg         :"
#define SIP_BACKUP_ADDR             "Backup Addr        :"
#define SIP_BACKUP_PORT             "Backup Port        :"
#define SIP_BACKUP_TRANSPORT        "Backup Transport   :"
#define SIP_BACKUP_TTL              "Backup TTL         :"
#define SIP_BACKUP_MODE             "Backup Mode        :"
#define SIP_BACKUP_NEED_REGISTER_ON "Backup Need Reg On :"
#define SIP_PROXY_ADDR              "Proxy Addr         :"
#define SIP_PROXY_PORT              "Proxy Port         :"
#define SIP_PROXY_USER              "Proxy User         :"
#define SIP_PROXY_PWD               "Proxy Pwd          :"
#define SIP_PROXY_PSWD              "Proxy Pswd         :"
#define SIP_PROXY_NEED_REGISTER_ON  "Proxy Need Reg On  :"
#define SIP_BAKPROXY_ADDR           "BakProxy Addr      :"
#define SIP_BAKPROXY_PORT           "BakProxy Port      :"
#define SIP_BAKPROXY_NEED_REGISTER_ON  "BakProxy Need Reg On:"
#define SIP_ENABLE_FAILBCK          "Enable Failback    :"
#define SIP_FAILBACK_INTERVAL       "Failback Interval  :"
#define SIP_SIGNAL_FAILBACK         "Signal Failback    :"
#define SIP_SIGNAL_RETRY_COUNTS     "Signal Retry Counts:"
#define SIP_FIRST_PROXY_IP_ONLY     "First Proxy IP Only:"
#define SIP_SIGNAL_ENC              "Signal Enc         :"
//#define SIP_SIGNAL_CRYPTO           "Signal Crypto      :"  T20780已废弃
#define SIP_SIGNAL_KEY              "Signal Key         :"
#define SIP_SIGCRYPTO_KEY           "SigCrypto Key      :"
#define SIP_MEDIA_ENC               "Media Enc          :"
#define SIP_MEDIA_CRYPTO            "Media Crypto       :"
#define SIP_MEDIA_KEY               "Media Key          :"
#define SIP_MEDCRYPTO_KEY           "MedCrypto Key      :"
#define SIP_SRTP_AUTH_TAG           "SRTP Auth-Tag      :"
#define SIP_ENABLE_RFC5939          "Enable RFC5939     :"
#define SIP_LOCAL_DOMAIN            "Local Domain       :"
#define SIP_FWD_SERVICE             "Fwd Service        :"
#define SIP_FWD_TYPE                "FWD Type           :"
#define SIP_ALWAYS_FWD              "Always FWD         :"
#define SIP_BUSY_FWD                "Busy FWD           :"
#define SIP_NO_ANSWER_FWD           "No Answer FWD      :"
#define SIP_FWD_NUM                 "Fwd Number         :"
#define SIP_FWD_NUMBER              "FWD Number         :"
#define SIP_ALWAYS_FWD_NUM          "Always FWD Num     :"
#define SIP_ALWAYS_FWD_NUM_COPY     "Always FWD Num Copy:"
#define SIP_BUSY_FWD_NUM            "Busy FWD Num       :"
#define SIP_NOANSWER_FWD_NUM        "NoAnswer FWD Num   :"
#define SIP_FWD_DELAY               "Fwd Delay          :"
#define SIP_FWD_TIMER               "FWD Timer          :"
#define SIP_HOTLINE                 "Hotline            :"
#define SIP_HOTLINE_NUM             "Hotline Num        :"
#define SIP_ENABLE_HOTLINE          "Enable Hotline     :"
#define SIP_WARMLINE_TIME           "WarmLine Time      :"
#define SIP_PICKUP_NUM              "Pickup Num         :"
#define SIP_JOIN_NUM                "Join Num           :"
#define SIP_INTERCOM_NUM            "Intercom Num       :"
#define SIP_RING_TYPE               "Ring Type          :"
#define SIP_DETECT_MODE             "Detect Mode        :"
#define SIP_NAT_UDPUPDATE           "NAT UDPUpdate      :"
#define SIP_DETECT_TTL              "Detect TTL         :"
#define SIP_UDPUPDATE_TTL           "UDPUpdate TTL      :"
#define SIP_SERVER_TYPE             "Server Type        :"
#define SIP_USER_AGENT              "User Agent         :"
#define SIP_PRACK                   "PRACK              :"
#define SIP_KEEP_AUTH               "Keep AUTH          :"
#define SIP_SESSION_TIMER           "Session Timer      :"
#define SIP_SESSION_TIMOUT          "Session Timout     :"
#define SIP_S_TIMER_EXPRIRES        "S Timer Expires    :"
#define SIP_GRUU                    "Gruu               :"
#define SIP_ENABLE_GRUU             "Enable GRUU        :"
#define SIP_DTMF_MODE               "DTMF Mode          :"
#define SIP_DTMF_INFOMODE           "DTMF Info Mode     :"
#define SIP_USE_STUN                "Use Stun           :"
#define SIP_NAT_TYPE                "NAT Type           :"
#define SIP_VIA_PORT                "Via Port           :"
#define SIP_ENABLE_RPORT            "Enable Rport       :"
#define SIP_SUBSCRIBE               "Subscribe          :"
#define SIP_SUB_EXPIRE              "Sub Expire         :"
#define SIP_SINGLE_CODEC            "Single Codec       :"
#define SIP_CLIR                    "CLIR               :"
#define SIP_STRICT_PROXY            "Strict Proxy       :"
#define SIP_DIRECT_CONTACT          "Direct Contact     :"
#define SIP_HISTORY_INFO            "History Info       :"
#define SIP_DNS_SRV                 "DNS SRV            :"
#define SIP_DNS_MODE                "DNS Mode           :"
#define SIP_XFER_EXPIRE             "XFER Expire        :"
#define SIP_BAN_ANONYMOUS           "Ban Anonymous      :"
#define SIP_DIAL_LINE_OFF           "Dial Line Off      :"
#define SIP_DIAL_OFF_LINE           "Dial Off Line      :"
#define SIP_NAME_QUOTE              "Name Quote         :"
#define SIP_QUOTE_NAME              "Quota Name         :"
#define SIP_PRESENCE_MODE           "Presence Mode      :"
#define SIP_RFC_VER                 "RFC Ver            :"
#define SIP_SIGNAL_PORT             "Signal Port        :"
#define SIP_TRANSPORT               "Transport          :"
#define SIP_USE_MIXER               "Use Mixer          :"
#define SIP_USE_SRV_MIXER           "Use SRV Mixer      :"
#define SIP_MIXER_URI               "Mixer Uri          :"
#define SIP_SRV_MIXER_URI           "SRV Mixer Uri      :"
#define SIP_LONG_CONTACT            "Long Contact       :"
#define SIP_AUTO_TCP                "Auto TCP           :"
#define SIP_URL_CONVERT             "Url Convert        :"
#define SIP_URI_ESCAPED             "Uri Escaped        :"
#define SIP_CLICK_TO_TALK           "Click to Talk      :"
#define SIP_MWI_NO                  "Mwi No.            :"
#define SIP_MWI_NUM                 "MWI Num            :"
#define SIP_PARK_NO                 "Park No.           :"
#define SIP_CALLPARK_NUM            "CallPark Num       :"
#define SIP_RETRIEVE_NUM            "Retrieve Num       :"
#define SIP_HELP_NO                 "Help No.           :"
#define SIP_MSRPHELP_NUM            "MSRPHelp Num       :"
#define SIP_USE_USER_PHONE          "Use user=phone     :"
#define SIP_USER_IS_PHONE           "User Is Phone      :"
#define SIP_AUTO_ANSWER             "Auto Answer        :"
#define SIP_ANSWER_AFTER            "Answer After       :"
#define SIP_NO_ANSWER_TIME          "NoAnswerTime       :"
#define SIP_MISSED_CALL_LOG         "Missed Call Log    :"
#define SIP_MISSEDCALLLOG           "MissedCallLog      :"
#define SIP_PARK_MODE               "Park Mode          :"
#define SIP_SC_MODE                 "SC Mode            :"
#define SIP_SVCCODE_MODE            "SvcCode Mode       :"
#define SIP_DND_ENABLE_SC           "DND Enable SC      :"
#define SIP_DNDON_SVCCODE           "DNDOn SvcCode      :"
#define SIP_DND_DISABLE_SC          "DND Disable SC     :"
#define SIP_DNDOFF_SVCCODE          "DNDOff SvcCode     :"
#define SIP_CFU_ENABLE_SC           "CFU Enable SC      :"
#define SIP_CFUON_SVCCODE           "CFUOn SvcCode      :"
#define SIP_CFU_DISABLE_SC          "CFU Disable SC     :"
#define SIP_CFUOFF_SVCCODE          "CFUOff SvcCode     :"
#define SIP_CFB_ENABLE_SC           "CFB Enable SC      :"
#define SIP_CFBON_SVCCODE           "CFBOn SvcCode      :"
#define SIP_CFB_DISABLE_SC          "CFB Disable SC     :"
#define SIP_CFBOFF_SVCCODE          "CFBOff SvcCode     :"
#define SIP_CFN_ENABLE_SC           "CFN Enable SC      :"
#define SIP_CFNON_SVCCODE           "CFNOn SvcCode      :"
#define SIP_CFN_DISABLE_SC          "CFN Disable SC     :"
#define SIP_CFNOFF_SVCCODE          "CFNOff SvcCode     :"
#define SIP_ANC_ANABLE_SC           "ANC Enable SC      :"
#define SIP_ANCON_SVCCODE           "ANCOn SvcCode      :"
#define SIP_ANC_DISABLE_SC          "ANC Disable SC     :"
#define SIP_ANCOFF_SVCCODE          "ANCOff SvcCode     :"
#define SIP_SEND_ANON_CODE          "Send ANOn Code     :"
#define SIP_SEND_ANOFF_CODE         "Send ANOffCode     :"
#define SIP_CW_ON_CODE              "CW On Code         :"
#define SIP_CW_OFF_CODE             "CW Off Code        :"
#define SIP_CODEC_SETS              "Codec Sets         :"
#define SIP_VOICE_CODEC_MAP         "VoiceCodecMap      :"
#define SIP_VIDEO_CODEC_MAP         "VideoCodecMap      :"
#define SIP_BLFLIST_URI             "BLFList Uri        :"
#define SIP_BLF_SERVER              "BLF Server         :"
#define SIP_RESPOND                 "Respond 182        :"
#define SIP_ENABLE_BLFLIST          "Enable BLFList     :"
#define SIP_CALLER_ID_TYPE          "Caller Id Type     :"
#define SIP_SYN_CLOCK_TIME          "Syn Clock Time     :"
#define SIP_MOH_SERVER              "Moh Server         :"
#define SIP_USE_VPN                 "Use VPN            :"
#define SIP_ENABLE_DND              "Enable DND         :"
#define SIP_USE_INACTIVE_HOLD       "Inactive Hold      :"
#define SIP_STRICT_RFC3311          "Strict RFC3311     :"
#define SIP_UPDATE_REG_EXPIRE       "Update Reg Expire  :"
#define SIP_ENABLE_SCA              "Enable SCA         :"
#define SIP_SUB_CALLPARK            "Sub CallPark       :"
//#define SIP_HOTELING_EVENT          "Hoteling Event     :" /*此配置项废弃，默认服务器类型为broadsoft，此配置就是开启的*/
#define SIP_SUB_CC_STATUS           "Sub CC Status      :"
#define SIP_FEATURE_SYNC            "Feature Sync       :"
#define SIP_ENABLE_XFERBACK         "Enable XferBack    :"
#define SIP_XFERBACK_TIME           "XferBack Time      :"
#define SIP_USE_TEL_CALL            "Use Tel Call       :"
#define SIP_ENBALE_PREVIEW          "Enable Preview     :"
#define SIP_PREVIEW_MODE            "Preview Mode       :"
#define SIP_TLS_VERSION             "TLS Version        :"
#define SIP_CSTA_NUMBER             "CSTA Number        :"
#define SIP_AUTO_CHANGE_PORT        "Enable ChgPort     :"
#define SIP_VQ_NAME                 "VQ Name            :"
#define SIP_VQ_SERVER               "VQ Server          :"
#define SIP_VQ_SERVER_PORT          "VQ Server Port     :"
#define SIP_VQ_HTTP_SERVER          "VQ HTTP Server     :"
#define SIP_FLASH_MODE              "Flash Mode         :"
#define SIP_FLASH_CONTENT_TYPE      "Content Type       :"
#define SIP_FLASH_CONTENT_BODY      "Content Body       :"
#define SIP_UNREGESTER_ON_BOOT      "Unregister On Boot :"
#define SIP_ENABLE_MAC_HEADER       "Enable MAC Header  :"
#define SIP_ENABLE_REG_MAC_HEADER   "Enable Register MAC:"
#define SIP_CONF_RECORD_ON          "Record Start       :"
#define SIP_CONF_RECORD_OFF         "Record Stop        :"
#define SIP_ENABLE_MULTI_DIALOG     "BLF Dialog Match   :"
#define SIP_SDP_PACKET_TIME         "Ptime              :"
#define SIP_DEAL_WITH_180           "Enable Deal 180    :"
#define SIP_REQUIRE_CHECK           "Require Check      :"
#define SIP_KEEP_SINGLE_CONTACT     "Keep Single Contact:"
#define SIP_TRANSACTION_TIMER_T1    "Session Timer T1   :"
#define SIP_TRANSACTION_TIMER_T2    "Session Timer T2   :"
#define SIP_TRANSACTION_TIMER_T4    "Session Timer T4   :"
#define SIP_ENABLE_DNS_TTL          "Enable DNS TTL     :"
#define SIP_UNAVAILABLE_MODE        "Unavailable Mode   :"
#define SIP_TCP_USE_RETRY_TIMER     "TCP Use Retry Timer:"
#define SIP_ENABLE_AUTH_REMOTE      "Enable Auth UAC    :"
#define SIP_DNS_USE_ADDITIONAL      "DNS Use Additional :"
#define SIP_CALL_ID_FORMAT          "Call-ID Format     :"

#define CONFIG_MMI_MODULE_SERIAL_NUMBER  CONFIG_MMI_MODULE_SN
#define MMI_CONF_TABLE_HEAD   "<MMI CONFIG MODULE>"
#define MMI_TELNET_PORT       "Telnet Port        :"
#define MMI_WEB_PORT          "Web Port           :"
#define MMI_WEB_SERVER_TYPE   "Web Server Type    :"
#define MMI_HTTPS_WEB_PORT    "Https Web Port     :"
#define MMI_REMOTE_CONTROL    "Remote Control     :"
#define MMI_ENABLE_FILTER     "Enable MMI Filter  :"
#define MMI_ENABLE_TELNET     "Enable Telnet      :"
#define MMI_TELNET_PROMPT     "Telnet Prompt      :"
#define MMI_LOGON_TIMEOUT     "Logon Timeout      :"
#define MMI_LOGON_RETRY_TIMES_MAX "Maximum Retry Times:"
#define MMI_LOGON_LOCK_TIMEOUT    "Lockdown Timeout   :"

#define CONFIG_LOG_MODULE_SERIAL_NUMBER  CONFIG_LOG_MODULE_SN
#define LOG_CONF_TABLE_HEAD    "<LOG CONFIG MODULE>"
#define LOG_CONF_LEVEL         "Level              :"
#define LOG_CONF_STYLE         "Style              :"
#define LOG_CONF_OUTPUT_DEVICE "Output Device      :"
#define LOG_CONF_FILE_NAME     "File Name          :"
#define LOG_CONF_FILE_SIZE     "File Size          :"
#define LOG_SYSLOG_TAG         "Syslog Tag         :"
#define LOG_SYSLOG_SERVER      "Syslog Server      :"
#define LOG_SYSLOG_PORT        "Syslog Server Port :"


#define CONFIG_MMI_ACCOUNT_SERIAL_NUMBER  CONFIG_MMI_ACCOUNT_MODULE_SN
#define MMI_ACCOUNT_TABLE_HEAD "--MMI Account--    :"
#define MMI_ACCOUNT_PREFIX      "Account"
#define MMI_ACCOUNT_NAME        "Name               :"
#define MMI_ACCOUNT_PASSWORD    "Password           :"
#define MMI_ACCOUNT_PASS        "Pass               :"
#define MMI_ACCOUNT_LEVEL       "Level              :"

#define CONFIG_MMI_FILTER_SERIAL_NUMBER  CONFIG_MMI_FILTER_MODULE_SN
#define MMI_FILTER_TABLE_HEAD "--MMI Filter--     :"
#define MMI_FILTER_PREFIX     "Item"
#define MMI_FILTER_FIRST_IP   "First IP           :"
#define MMI_FILTER_END_IP     "End IP             :"


#define CONFIG_MCAST_MODULE_SERIAL_NUMBER  CONFIG_MCAST_MODULE_SN
#define MCAST_CONF_TABLE_HEAD   "<MCAST CFG MODULE>"
#define MCAST_CONF_PRIORITY     "Priority           :"
#define MCAST_CONF_PRIORITY_ENABLE  "Enable Priority    :"
#define MCAST_CONF_PRIO_CHAN_ENABLE "Enable Prio Chan   :"
#define MCAST_CONF_EMER_CHAN_ENABLE "Enable Emer Chan   :"
#define MCAST_CONF_MULTICAST_TONE   "Multicast Tone     :"
#define CONFIG_MCAST_ADDR_SERIAL_NUMBER  CONFIG_MCAST_ADDR_MODULE_SN
#define MCAST_ADDR_TABLE_HEAD   "--Mcast Addr--     :"
#define MCAST_PREFIX            "MCAST"
#define MCAST_ADDR_CONF_PORT    "Port               :"
#define MCAST_ADDR_CONF_NAME    "Name               :"
#define MCAST_ADDR_CONF_HOST    "Host               :"
#define MCAST_ADDR_CONF_CHANNEL "Channel            :"

#define MCAST_DYNAMIC_TABLE_HEAD    "--Mcast Dynamic--  :"
#define MCAST_DYNAMIC_IDLE_EXPIRES  "Auto Exit Expires  :"


#define CONFIG_HS_MODULE_SERIAL_NUMBER  CONFIG_HS_MODULE_SN
#define HS_CONF_TABLE_HEAD      "<SIP Hotspot MODULE>"
#define HS_CONF_HOTSPOT_ENABLE  "Enable Hotspot     :"
#define HS_CONF_HOTSPOT_MODE    "Mode               :"
#define HS_CONF_HOTSPOT_LISTEN_TYPE "Listen Type        :"
#define HS_CONF_HOTSPOT_LISTEN_IP   "Listen IP          :"
#define HS_CONF_HOTSPOT_LISTEN_PORT "Listen Port        :"
#define HS_CONF_HOTSPOT_OWN_NAME    "Own Name           :"
#define HS_CONF_HOTSPOT_CONNECT_MODE    "Connect Mode       :"
#define HS_CONF_HOTSPOT_RING_MODE   "Ring Mode          :"
#define HS_CONF_HOTSPOT_MAX_EXT     "Max Ext Num        :"
#define HS_CONF_HOTSPOT_MANAGE_MODE "Enable Manage Mode :"
#define HS_CONF_HOTSPOT_CONFIG_MODE "Enable Config Mode :"

#define CONFIG_HS_LINE_SERIAL_NUMBER  CONFIG_HS_LINE_MODULE_SN
#define HS_LINE_TABLE_HEAD      "--Line Conf List-- :"
#define HS_PREFIX               "HS"
#define HS_LINE_CONF_ENABLE     "Enable             :"
#define HS_LINE_EXT_PREFIX      "Ext Prefix         :"


#define CONFIG_VPN_MODULE_SERIAL_NUMBER  CONFIG_VPN_MODULE_SN
#define VPN_CONF_TABLE_HEAD     "<VPN CONFIG MODULE>"
#define VPN_CONF_VPN_MODE       "VPN mode           :"
#define VPN_CONF_VPN_ENABLE     "Enable VPN         :"
#define VPN_CONF_NAT_ENABLE     "Enable Nat         :"
#define VPN_CONF_OPENVPN_MODE   "Openvpn mode       :"
#define VPN_CONF_VPN_TUNNEL_ENABLE  "Enable VPN Tunnel  :"

#define VPN_CONF_L2TP_LNS_IP    "L2TP LNS IP        :"
#define VPN_CONF_L2TP_SERVER_ADDR   "L2TP Server Address:"
#define VPN_CONF_L2TP_USER_NAME     "L2TP User Name     :"
#define VPN_CONF_L2TP_PASSWORD      "L2TP Password      :"
#define VPN_CONF_L2TP_NEGOTIATE_DNS "L2TP Negotiate DNS :"

#define VPN_CONF_PPTP_LNS_IP        "PPTP LNS IP        :"
#define VPN_CONF_PPTP_SERVER_ADDR   "PPTP Server Address:"
#define VPN_CONF_PPTP_USER_NAME     "PPTP User Name     :"
#define VPN_CONF_PPTP_PASSWORD      "PPTP Password      :"

#define IPCAMERA_LOCAL_CONF_TABLE_HEAD    "<IPCAMERA LOCAL CONFIG MODULE>"

#define CONFIG_IPCAMERA_SERIAL_NUMBER  CONFIG_IPCAMERA_MODULE_SN
#define IPCAMERA_CONF_TABLE_HEAD    "<IPCAMERA CONFIG MODULE>"
#define IPCAMERA_CONF_NAME          "Name               :"
#define IPCAMERA_CONF_USERNAME      "Username           :"
#define IPCAMERA_CONF_PASSWORD      "Password           :"
#define IPCAMERA_CONF_USERAGENT     "User Agent         :"
#define IPCAMERA_CONF_STREAM_NUM    "Concurrent streams :"
#define IPCAMERA_CONF_URL1          "URL1               :"
#define IPCAMERA_CONF_URL2          "URL2               :"
#define IPCAMERA_CONF_URL3          "URL3               :"
#define IPCAMERA_CONF_URL4          "URL4               :"



#define APP_CONF_TABLE_HEAD   "<APP CONFIG MODULE>"
#define ACCESS_LIST_PREFIX    "Item"
#define APP_CONF_WATCH_DOG_ENABLED    "Watch Dog Enabled  :"
#define APP_CONF_IN_ACCESS_ENABLED    "Enable In Access   :"
#define APP_CONF_OUT_ACCESS_ENABLED   "Enable Out Access   :"
#define APP_CONFIG_IN_ACCESSLIST_TABLE_HEAD    "--In Access--      :"
#define APP_CONFIG_OUT_ACCESSLIST_TABLE_HEAD   "--Out Access--     :"
#define APP_CONFIG_ACCESSLIST_DECISION         "Decision           :"
#define APP_CONFIG_ACCESSLIST_PROTOCOL         "Protocol           :"
#define APP_CONFIG_ACCESSLIST_SRC_ADDR         "SrcAddr            :"
#define APP_CONFIG_ACCESSLIST_SRC_MASK         "SrcMask            :"
#define APP_CONFIG_ACCESSLIST_DEST_ADDR        "DestAddr            :"
#define APP_CONFIG_ACCESSLIST_DEST_MASK        "DestMask            :"
#define APP_CONFIG_ACCESSLIST_PORT_CMP         "PortCmp            :"
#define APP_CONFIG_ACCESSLIST_SRC_PORT_FROM    "Source Port From   :"
#define APP_CONFIG_ACCESSLIST_SRC_PORT_TO      "Source Port To     :"
#define APP_CONFIG_ACCESSLIST_DEST_PORT_FROM   "Dest Port From     :"
#define APP_CONFIG_ACCESSLIST_DEST_PORT_TO     "Dest Port To       :"

#define RECORD_CONF_TABLE_HEAD      "<RECORD CONFIG MODULE>"
#define RECORD_CONF_ENABLE          "Enabled            :"
#define RECORD_CONF_VOICE_CODEC     "Voice Codec        :"
#define RECORD_CONF_RECORD_TYPE     "Record Type        :"
#define RECORD_CONF_SIZE_LIMIT      "File Size Limit    :"
#define RECORD_CONF_SERVER_ADDR     "Server Addr        :"
#define RECORD_CONF_SERVER_PORT     "Server Port        :"

#define CONFIG_UI_MAINTAIN_MODULE      "<UI MAINTAIN CONFIG MODULE>"
#define CONFIG_TIMEOUT_TO_SCREENSAVER  "Timeout To Screensaver :"
#define CONFIG_USER_CHANGE_BG          "User Change Background :"
#define CONFIG_USER_CHANGE_SUB_BG      "User Change Sub Background :"
#define CONFIG_HEADSET_EHS             "EHS Headset type :"
#define CONFIG_POPUP_MISSED_CALL       "Missed Call Popup      :"
#define CONFIG_POPUP_MWI               "MWI Popup              :"
#define CONFIG_POPUP_DEVICE_CONNECT    "Device Connect Popup   :"
#define CONFIG_POPUP_SMS               "SMS Popup              :"
#define CONFIG_POPUP_OTHER             "Other Popup            :"
#define CONFIG_PORT_MIRROR_ENABLED     "Enable Port Mirror     :"
#define CONFIG_AUTO_CLOSE_LED_ENABLED  "Auto Close Led         :"
#define CONFIG_IDLE_TIME_FONT_COLOR    "Idle Time Font Color   :"
#define CONFIG_COMMON_TITLE_FONT_COLOR "Common Title Font Color:"
#define CONFIG_SOFTKEY_FONT_COLOR      "Softkey Font Color     :"
#define CONFIG_MENU_LIST_FONT_COLOR    "Menu List Font Color   :"
#define CONFIG_SCROLL_BAR_COLOR        "Scroll Bar Color       :"
#define CONFIG_WARN_THEME_COLOR        "Warn Theme Color       :"
#define CONFIG_INFORM_THEME_COLOR      "Inform Theme Color     :"
#define CONFIG_FUNKEY_LIST_FONT_COLOR  "Funkey List Font Color :"
#define CONFIG_TALKING_FONT_COLOR      "Talking Font Color     :"
#define CONFIG_DESKTOP_TIME_DISPLAY    "Desktop Time Display   :"
#define CONFIG_PLAY_BOOTUP_TONE        "Play Boot Up Tone      :"
#define CONFIG_APP_ICON_DISPLAY        "App Icon Display       :"
#define CONFIG_SIDEKEY_LABEL_LENTH     "Sidekey Label Length   :"
#define CONFIG_DISPLAY_PROVISION_PROMPT  "Display Provision prompt :"

#define CONFIG_UI_DEFINED_MAIN_MODULE    "<UI DEFINED CONFIG MODULE>"
#define CONFIG_BT_ENABLED                "Bluetooth Enabled:"
#define CONFIG_BLUETOOTH_ADAPTER_NAME    "Bluetooth Adapter Name:"
#define CONFIG_BT_LAST_CONNECTED_ADDR    "BT Last Connected Addr:"
#define CONFIG_BT_AUDIO_CODEC            "BT Audio Codec:"
#define CONFIG_BLUETOOTH_RING_MODE       "Bluetooth Ring Mode:"
#define CONFIG_CONTACT_EDIT_IME          "Contact Edit Ime:"

#define FDMS_CONF_TABLE_HEAD             "<FDMS CONFIG MODULE>"
#define FDMS_CONF_COMMUNITY_NAME         "Community Name     :"
#define FDMS_CONF_FLOOR_NUMBER           "Floor Number       :"
#define FDMS_CONF_ROOM_NUMBER            "Room Number        :"

#define SIP_MODULE_ALIAS            "sip"
#define SIP_LINE__ALIAS             "line"
#define SIP_P2P_ALIAS               "p2p"
#define SIP_PNP_ALIAS               "pnp"
#define AP_MODULE_ALIAS             "ap"
#define APP_MODULE_ALIAS            "pubApp"
#define CFM_MODULE_ALIAS            "call"
#define CFM_PORT_ALIAS              "port"
#define CFM_DIALPLAN_BASIC_ALIAS    "basic"
#define CFM_DIALPLAN_LIST_ALIAS     "dialplan"
#define CFM_FIREWALL_ALIAS          "fireWall"
#define CFM_ALERTING_INFO_ALIAS     "alertInfo"
#define CFM_ACTIONPLAN_ALIAS        "actionPlan"
#define CFM_MDPLAN_ALIAS            "mdPlan"
#define CFM_CODEPLAN_ALIAS          "codePlan"
#define CTI_MODULE_ALIAS            "cti"
#define CTI_AT_ALIAS                "at"
#define DSSKEY_MODULE_ALIAS         "dsskey"
#define DSSKEY_INTERNAL_ALIAS       "internal"
#define DSSKEY_EXTERNAL_ALIAS       "external"
#define DSSKEY_SOFT_ALIAS           "dssSoft"
#define DSSKEY_HARD_LINE_ALIAS      "hardLine"
#define DSSKEY_SIDE_ALIAS           "dssSide"

#define IPCAMERA_LOCAL_MODULE_ALIAS "locaIpCamera"
#define IPCAMERA_MODULE_ALIAS       "ipCamera"
#define LOG_MODULE_ALIAS            "log"
#define MCAST_MODULE_ALIAS          "mcast"
#define MCAST_ADDR_ALIAS            "addr"
#define MCAST_DYNAMIC_ALIAS         "dynamic"
#define MM_MODULE_ALIAS             "mm"
#define MM_AUDIO_IVR_ALIAS          "audioIvr"
#define MM_VIDEO_IVR_ALIAS          "videoIvr"
#define MM_FXS_ALIAS                "fxs"
#define MM_PHONE_ALIAS              "capability"

#define MMI_MODULE_ALIAS            "web"
#define MMI_ACCOUNT_ALIAS           "account"
#define MMI_FILTER_ALIAS            "filter"

#define MT_MODULE_ALIAS             "mt"
#define MULTI_USER_MODULE_ALIAS     "user"
#define MUTLI_USER_LIST_ALIAS       "list"
#define NET_MODULE_ALIAS            "net"
#define NET_OPTION_ALIAS            "opt"
#define NET_LAN_ALIAS               "lan"
#define NET_WIFI_ALIAS              "wifi"
#define NET_WIFI_LIST               "wifiList"
#define NET_MOBILE_ALIAS            "mobile"
#define DOT1X_MODULE_ALIAS          "dot1x"
#define DOT1X_SSL_ALIAS             "sslMode"
#define QOS_MODULE_ALIAS            "qos"
#define VPN_MODULE_ALIAS            "vpn"
#define OTA_MODULE_ALIAS            "ota"
#define FIRMWARE_CHECK_ALISA        "fwCheck"
#define VAM_MODULE_ALIAS            "vqm"
#define PROP_MODULE_ALIAS           "prop"
#define HOTSPOT_MODULE_ALIAS        "hotspot"
#define HOTSPOT_LINE_ALIAS          "hs"
#define RPS_MODULE_ALIAS            "rps"
#define DIGIUM_MODULE_ALIAS         "digium"
#define KCT_MODULE_ALIAS            "kct"
#define ALE_MODULE_ALIAS            "ale"

#define PFM_MODULE_ALIAS            "phone"
#define PFM_DATE_TIME_ALIAS         "date"
#define PFM_BWF_AGENT_ALIAS         "agent"
#define PFM_BWF_CALLLOG_ALIAS       "bwCallLog"
#define PFM_BWF_DIRECTORY_ALIAS     "bwDir"
#define PFM_XML_ALIAS               "xmlContact"
#define PFM_LDAP_ALIAS              "ldap"
#define PFM_DATETIME_DISPLAY_ALIAS  "timeDisplay"
#define PFM_DISPLAY_INPUT_ALIAS     "display"
#define PFM_POWER_LED_ALIAS         "powerLed"
#define PFM_LINE_LED_ALIAS          "lineLed"
#define PFM_BLF_LED_ALIAS           "blfLed"
#define PFM_SCREEN_SAVER_ALIAS      "screenSaver"
#define PFM_SOFTKEY_ALIAS           "softkey"
#define PFM_VOLUME_ALIAS            "volume"
#define PFM_TIMEPLAN_ALIAS          "timePlan"

#define TR069_MODULE_ALIAS          "tr069"
#define DM_MODULE_ALIAS             "dm"
#define ATE_MODULE_ALIAS            "ate"
#define RECORD_MODULE_ALIAS         "record"

#endif
