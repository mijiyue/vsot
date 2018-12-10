/**
 *@file vSotConfigItem.h
 *@brief 所有vSot支持的配置模块，子模块，配置项，配置项组前缀等的定义。
 *@author Candy
 *@date 2018-12-04
 */
#ifndef _VSOT_CONFIG_ITEM_DEFS_H_
#define _VSOT_CONFIG_ITEM_DEFS_H_

#ifdef __cplusplus
extern "C" {
#endif

/*sysInfo*/
#define VSOT_SYSINFO_MODULE_ALIAS         "sysInfo"
#define CONFIG_VSOT_MODULE_SYSINFO        "<PRODUCT CONFIG MODULE>"
#define CONFIG_VSOT_SYSINFO_INPUT_NUMS    "Input Nums        :"
#define CONFIG_VSOT_SYSINFO_OUTPUT_NUMS   "Output Nums       :"
#define CONFIG_VSOT_SYSINFO_TAMPER        "Support Tamper    :"
#define CONFIG_VSOT_SYSINFO_CARDREADER    "CardReader Nums   :"
#define CONFIG_VSOT_SYSINFO_DOOR_NUMS     "Door Nums         :"

#define CONFIG_VSOT_SYSINFO_DESCRIPTION   "Description        :"

/*security globle*/
#define CONFIG_VSOT_SECURITY_MODULE        "<SECURITY CONFIG MODULE>"
#define CONFIG_VSOT_SECURITY_ALIAS         "vsecurity"
#define CONFIG_VSOT_SECURITY_ALARM_SERVER  "Alarm Server Addr  :"
#define CONFIG_VSOT_SECURITY_RING_DURATION "Ring Duration      :"

/*security input*/
#define CONFIG_VSOT_INPUT_ALIAS           "vinput"
#define CONFIG_VSOT_INPUT_LIST            "--Input List--    :"
#define CONFIG_VSOT_INPUT_PREFIX          "Input"
#define CONFIG_VSOT_INPUT_ENABLE          "Enable            :"
#define CONFIG_VSOT_INPUT_MODE            "Default State     :"
#define CONFIG_VSOT_INPUT_MSG             "Trigger Action    :"
#define CONFIG_VSOT_INPUT_KEY             "In1 Multiplex     :" /*输入口1复用dsskey2按键，废弃*/

/*security output*/
#define CONFIG_VSOT_OUTPUT_ALIAS          "voutput"
#define CONFIG_VSOT_OUTPUT_LIST           "--Output List--    :"
#define CONFIG_VSOT_OUTPUT_PREFIX         "Output"
#define CONFIG_VSOT_OUTPUT_ENABLE         "Enable            :"
#define CONFIG_VSOT_OUTPUT_STATE          "Default State     :"
#define CONFIG_VSOT_OUTPUT_DURATION       "Trigger Duration  :"

#define CONFIG_VSOT_OUTPUT_DTMF_ENABLE    "Trigger By DTMF    :"
#define CONFIG_VSOT_OUTPUT_DTMF_TRIGGER   "DTMF Trigger Code  :"
#define CONFIG_VSOT_OUTPUT_DTMF_RING      "DTMF Trigger Ring  :"
#define CONFIG_VSOT_OUTPUT_DTMF_RESET     "DTMF Reset Code    :"
#define CONFIG_VSOT_OUTPUT_DTMF_MODE      "DTMF Reset By      :"

#define CONFIG_VSOT_OUTPUT_URI_ENABLE     "Trigger By URI    :"
#define CONFIG_VSOT_OUTPUT_URI_TRIGGER    "URI Trigger Code  :"
#define CONFIG_VSOT_OUTPUT_URI_RING       "URI Trigger Ring  :"
#define CONFIG_VSOT_OUTPUT_URI_RESET      "URI Reset Code    :"

#define CONFIG_VSOT_OUTPUT_SMS_ENABLE     "Trigger By SMS     :"
#define CONFIG_VSOT_OUTPUT_SMS_TRIGGER    "SMS Trigger Code  :"
#define CONFIG_VSOT_OUTPUT_SMS_RING       "SMS Trigger Ring  :"
#define CONFIG_VSOT_OUTPUT_SMS_RESET      "SMS Reset Code    :"

#define CONFIG_VSOT_OUTPUT_CALL_ENABLE    "Trigger By Call   :"
#define CONFIG_VSOT_OUTPUT_CALL_STATE     "Trigger Call State:"

#define CONFIG_VSOT_OUTPUT_IN_ENABLE      "Trigger By Input  :"
#define CONFIG_VSOT_OUTPUT_IN_RING        "Trigger Input Ring:"

/*security tamper*/
#define CONFIG_VSOT_TAMPER_ALIAS          "vtamper"
#define CONFIG_VSOT_TAMPER_LIST           "--Tamper Config-- :"
#define CONFIG_VSOT_TAMPER_ENABLE         "Tamper Enable     :"
#define CONFIG_VSOT_TAMPER_ALARM          "Tamper Alarm Code :"
#define CONFIG_VSOT_TAMPER_RING           "Tamper Alarm Ring :"
#define CONFIG_VSOT_TAMPER_RESET          "Tamper Reset Code :"


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
