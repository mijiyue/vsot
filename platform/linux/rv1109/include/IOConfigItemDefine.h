#ifndef __IO_CONFIG_ITEM_DEFINE_H__
#define __IO_CONFIG_ITEM_DEFINE_H__

#ifdef __cplusplus
extern "C"
{
#endif

#define CONFIG_IO_DEVICE_MODULE             "<IO DEVICE CONFIG MODULE>"
#define CONFIG_IO_DEVICE_ALIAS              "IO"
#define CONFIG_IO_DEVICE_ALARM_SERVER       "Alarm Server Addr  :"
#define CONFIG_IO_DEVICE_RING_DURATION      "Ringtone Duration  :"
#define CONFIG_OUTPUT_DEVICE_DTMF_RING      "DTMF Trigger Ring  :"
#define CONFIG_OUTPUT_DEVICE_SMS_RING       "SMS Trigger Ring   :"
#define CONFIG_OUTPUT_DEVICE_URI_RING       "URI Trigger Ring   :"
#define CONFIG_OUTPUT_DEVICE_DSSKEY_RING    "Dsskey Trigger Ring:"
#define CONFIG_IO_DEVICE_ALARM_INFO         "Alarm Info Message :"
#define CONFIG_IO_DEVICE_SAFETY_PASSWD      "Safety Password    :"

#define CONFIG_IO_PROP_INPUT_NUMS           "Input Nums         :"
#define CONFIG_IO_PROP_SECURITY_INPUT_NUMS  "Security Input Nums:"
#define CONFIG_IO_PROP_OUTPUT_NUMS          "Output Nums        :"
#define CONFIG_IO_PROP_TAMPER               "Support Tamper     :"
#define CONFIG_IO_PROP_NOISE_ALARM          "Support Noise Alarm:"
#define CONFIG_IO_PROP_DESCRIPTION          "Description        :"

#define CONFIG_INPUT_DEVICE_ALIAS           "Input"
#define CONFIG_INPUT_DEVICE_LIST            "--Input List--     :"
#define CONFIG_INPUT_DEVICE_PREFIX          "Input"
#define CONFIG_INPUT_DEVICE_ENABLE          "Enabled            :"
#define CONFIG_INPUT_DEVICE_NAME            "Name               :"
#define CONFIG_INPUT_DEVICE_RESET_CODE      "Reset Code         :"
#define CONFIG_INPUT_DEVICE_MODE            "Trigger By         :"
#define CONFIG_INPUT_DEVICE_ACTION          "Trigger Action     :"
#define CONFIG_INPUT_DEVICE_RING            "Trigger Ringtone   :"
#define CONFIG_INPUT_DEVICE_ALARM           "Alarm              :" 
#define CONFIG_INPUT_DEVICE_ALARM_DELAY     "Alarm Delay        :" 
#define CONFIG_INPUT_DEVICE_ALARM_MODE      "Alarm Mode         :" 

#define CONFIG_OUTPUT_DEVICE_ALIAS          "Output"
#define CONFIG_OUTPUT_DEVICE_LIST           "--Output List--    :"
#define CONFIG_OUTPUT_DEVICE_PREFIX         "Output"
#define CONFIG_OUTPUT_DEVICE_ENABLE         "Enabled            :"
#define CONFIG_OUTPUT_DEVICE_STATE          "Normal Status      :"
#define CONFIG_OUTPUT_DEVICE_DURATION       "Trigger Duration   :"

#define CONFIG_OUTPUT_DEVICE_DTMF_ENABLE    "Trigger By DTMF    :"
#define CONFIG_OUTPUT_DEVICE_DTMF_TRIGGER   "DTMF Trigger Code  :"
#define CONFIG_OUTPUT_DEVICE_DTMF_RESET     "DTMF Reset Code    :"
#define CONFIG_OUTPUT_DEVICE_DTMF_MODE      "DTMF Reset By      :"

#define CONFIG_OUTPUT_DEVICE_URI_ENABLE     "Trigger By URI     :"
#define CONFIG_OUTPUT_DEVICE_URI_TRIGGER    "URI Trigger Code   :"
#define CONFIG_OUTPUT_DEVICE_URI_RESET      "URI Reset Code     :"

#define CONFIG_OUTPUT_DEVICE_SMS_ENABLE     "Trigger By SMS     :"
#define CONFIG_OUTPUT_DEVICE_SMS_TRIGGER    "SMS Trigger Code   :"
#define CONFIG_OUTPUT_DEVICE_SMS_RESET      "SMS Reset Code     :"

#define CONFIG_OUTPUT_DEVICE_CALL_STATE     "Trigger By Call State:"
#define CONFIG_OUTPUT_DEVICE_IN_ENABLE      "Trigger By Input   :"
#define CONFIG_OUTPUT_DEVICE_DSSKEY_ENABLE  "Trigger By DssKey  :"

#define CONFIG_IO_DEVICE_TAMPER_ALIAS       "Tamper"
#define CONFIG_IO_DEVICE_TAMPER_LIST        "--Tamper Config--  :"
#define CONFIG_IO_DEVICE_TAMPER_ENABLE      "Tamper Enabled     :"
#define CONFIG_IO_DEVICE_TAMPER_ALARM       "Tamper Alarm Code  :"
#define CONFIG_IO_DEVICE_TAMPER_RING        "Tamper Alarm Ring  :"
#define CONFIG_IO_DEVICE_TAMPER_RESET       "Tamper Reset Code  :"

#define CONFIG_NOISE_DEVICE_ALIAS           "Noise"
#define CONFIG_NOISE_DEVICE_LIST            "--Noise Config--   :"
#define CONFIG_NOISE_DEVICE_PREFIX          "Noise"
#define CONFIG_NOISE_ALARM_ENABLE           "Noise Alarm Enable :"
#define CONFIG_NOISE_ALARM_DECIBEL          "Noise Alarm Decibel:"
#define CONFIG_NOISE_DETECTION_DUR          "Noise Detection Dur:"
#define CONFIG_NOISE_ALARM_INTERVAL         "Noise Alarm Interval:"
#define CONFIG_NOISE_ALARM_RING             "Noise Alarm Ring   :"
#define CONFIG_NOISE_ALARM_ACTION           "Noise Alarm Action :"
#ifdef __cplusplus
}
#endif

#endif