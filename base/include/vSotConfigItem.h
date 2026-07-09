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
#define CONFIG_VSOT_SYSINFO_INPUT_ALARM_NUMS    "Input Alarm Nums  :"
#define CONFIG_VSOT_SYSINFO_OUTPUT_NUMS   "Output Nums       :"
#define CONFIG_VSOT_SYSINFO_TAMPER        "Support Tamper    :"
#define CONFIG_VSOT_SYSINFO_VMD           "Support VMD       :"
#define CONFIG_VSOT_SYSINFO_BODY          "Support Body      :"
#define CONFIG_VSOT_SYSINFO_WIEGAND_OUT   "Support WG Out    :"
#define CONFIG_VSOT_SYSINFO_FACE          "Support Face      :"
#define CONFIG_VSOT_SYSINFO_SCREEN        "Support Screen    :"
#define CONFIG_VSOT_SYSINFO_LCD           "Support LCD       :"
#define CONFIG_VSOT_SYSINFO_BLUETOOTH     "Support BlueTooth :"
#define CONFIG_VSOT_SYSINFO_AVRECORD      "Support AvRecord  :"

#define CONFIG_VSOT_SYSINFO_CARDREADER    "CardReader Nums   :"
#define CONFIG_VSOT_SYSINFO_DOOR_NUMS     "Door Nums         :"
#define CONFIG_VSOT_SYSINFO_LED_NUMS      "Led Nums          :"
#define CONFIG_VSOT_SYSINFO_CAMERA_NUMS   "Camera Nums       :"
#define CONFIG_VSOT_SYSINFO_SPK_TYPE      "SPK Type          :"
#define CONFIG_VSOT_SYSINFO_AUDIO_TYPE    "Audio Type        :"
#define CONFIG_VSOT_SYSINFO_LINE_IN       "Line In           :"
#define CONFIG_VSOT_SYSINFO_LINE_OUT      "Support Line Out  :"
#define CONFIG_VSOT_SYSINFO_SKIP_BOOTTONE "Skip Boottone     :"
#define CONFIG_VSOT_SYSINFO_TEMPER_SUPPORT "Support Temper    :"
#define CONFIG_VSOT_SYSINFO_KEYWORD_SUPPORT "Support Keyword   :"
#define CONFIG_VSOT_SYSINFO_KEYWORD_FIELD     "Keyword Field    :"
#define CONFIG_VSOT_SYSINFO_DETECTION_DISTANCE     "Detection Distance Ctl Button :"
#define CONFIG_VSOT_SYSINFO_ADDRESS           "Address           :" //楼栋;单元;楼层;房间
#define CONFIG_VSOT_SYSINFO_CARD_NUMS         "Card Nums         :"
#define CONFIG_VSOT_SYSINFO_PASSWORD_NUMS     "Password Nums     :"
#define CONFIG_VSOT_SYSINFO_PROFILE_NUMS      "Profile Nums      :"
#define CONFIG_VSOT_SYSINFO_PERSON_NUMS       "Person Nums       :"
#define CONFIG_VSOT_SYSINFO_QRCODE_NUMS       "QrCode Nums       :"
#define CONFIG_VSOT_SYSINFO_FACE_NUMS         "Face Nums         :"
#define CONFIG_VSOT_SYSINFO_SUMMARY_NUMS      "Summary Nums      :"
#define CONFIG_VSOT_SYSINFO_RELAY_LOGS_NUMS   "Relaylogs Nums    :"
#define CONFIG_VSOT_SYSINFO_FACE_RELAY_LOGS_NUMS   "FaceRelaylogs Nums    :"
#define CONFIG_VSOT_SYSINFO_INPUT_LOGS_NUMS   "Inputlogs Nums    :"
#define CONFIG_VSOT_SYSINFO_TAMPER_LOGS_NUMS   "Tamperlogs Nums    :"
#define CONFIG_VSOT_SYSINFO_AI_DETECT_LOGS_NUMS   "aiDetectlogs Nums    :"
#define CONFIG_VSOT_SYSINFO_AV_RECORD_LOGS_NUMS   "avRecordlogs Nums    :"
#define CONFIG_VSOT_SYSINFO_KEYWORD_LOGS_NUMS  "Keywordlogs Nums    :"
#define CONFIG_VSOT_SYSINFO_ID_CARD_MODULE    "IdCard Module     :"
#define CONFIG_VSOT_SYSINFO_LOW_FREQUENCY_SUPPORT    "Support Low Frequency Card :"
#define CONFIG_VSOT_SYSINFO_KEYBOARD_ENABLE   "KeyBoard Enable   :"

#define CONFIG_VSOT_SYSINFO_MQTT_LOGS_NUMS    "Mqtt logs Nums    :"

#define CONFIG_VSOT_SYSINFO_DESCRIPTION   "Description        :"

#define CONFIG_VSOT_SYSINFO_COMMUNITY_NAME "Community Name     :"
#define CONFIG_VSOT_SYSINFO_FLOOR_NUM      "Floor Number       :"
#define CONFIG_VSOT_SYSINFO_ROOM_NUM       "Room Number        :"

#define CONFIG_VSOT_SYSINFO_HARD_VERSION   "HardwareVersion   :"
#define CONFIG_VSOT_SYSINFO_DEVICE_MAC     "Device Mac        :"
#define CONFIG_VSOT_SYSINFO_DEVICE_NIC_MAC "Device Nic Mac    :"
#define CONFIG_VSOT_SYSINFO_PRODUCT_ID     "ProductId         :"
#define CONFIG_VSOT_SYSINFO_GROUP_ID       "GroupId           :"

#define CONFIG_VSOT_SYSINFO_ROM_SIZE       "RomSize           :"
#define CONFIG_VSOT_SYSINFO_POWER_TYPE     "Power Type        :"

#define CONFIG_VSOT_SYSINFO_WIDE_DYNAMIC   "Wide Dynamic      :"
#define CONFIG_VSOT_SYSINFO_VLAN_SPEED     "Vlan Speed        :"
#define CONFIG_VSOT_SYSINFO_IP_SCANNER     "Other IP Scanner  :"

#define CONFIG_VSOT_SYSINFO_CONFERENCE_ENABLE "Conference Enable  :"


/*feature*/
#define CONFIG_VSOT_MODULE_FEATURE        "<VSOT FEATURE MODULE>"
#define CONFIG_VSOT_FEATURE_ALIAS         "feature"
/*onvif config module*/
#define CONFIG_VSOT_ONVIF_MODULE             "<ONVIF CONFIG MODULE>"
#define CONFIG_VSOT_ONVIF_ALIAS              "vonvif"
#define CONFIG_VSOT_ENABLE_ONVIF                "Enable Onvif       :"
#define CONFIG_VSOT_ENABLE_ONVIF_AUTH           "Enable Onvif Auth  :"
#define CONFIG_VSOT_ENABLE_ONVIF_ROTAION        "Enable Onvif Rotaion:"
#define CONFIG_VSOT_ENABLE_ONVIF_SET_TIME       "Enable Onvif SetTime:"
#define CONFIG_VSOT_ONVIF_SERVER_USER           "Onvif Server User  :"
#define CONFIG_VSOT_ONVIF_SERVER_PASSWD         "Onvif Server Passwd:"


/*rtsp config module*/
#define CONFIG_VSOT_RTSP_SERVER_MODULE        "<RTSP SERVER CONFIG MODULE>"               
#define CONFIG_VSOT_RTSP_ALIAS                "vrtsp"
#define CONFIG_VSOT_ENABLE_RTSP_AUDIO         "Enable RTSP Audio   :"
#define CONFIG_VSOT_RTSP_AUTH                 "Enable RTSP Auth  :"
#define CONFIG_VSOT_ENABLE_RTSP               "Enable RTSP        :"
#define CONFIG_VSOT_RTSP_SERVER_USER          "RTSP Server User   :"
#define CONFIG_VSOT_RTSP_SERVER_PASSWD        "RTSP Server Passwd :"
#define CONFIG_VSOT_RTSP_SESSION_TIMEOUT      "RTSP Session Timeout:"


/*camera config module*/
#define CONFIG_VSOT_CAMM_MODULE             "<CAMERA CONFIG MODULE>"
#define CONFIG_VSOT_CAMM_ALIAS              "vcamera"

/*camera*/
#define CONFIG_VSOT_CAMERA_LIST                 "--CAMERA CONFIG-- :"
#define CONFIG_VSOT_CAMERA_PREFIX               "Camera"
#define CONFIG_VSOT_CAMERA_ALIAS                "cameraList"
#define CONFIG_VSOT_CAMERA_WHITE_BALANCE        "White Balance      :"
#define CONFIG_VSOT_CAMERA_AUTO_EXPOSURE        "Auto Exposure      :"
#define CONFIG_VSOT_CAMERA_EXPOSURE_TIME        "Exposure Time      :"
#define CONFIG_VSOT_CAMERA_EXPOSURE_GAIN        "Exposure Gain      :"
#define CONFIG_VSOT_CAMERA_WIDE_DYNAMIC         "Wide Dynamic       :"
#define CONFIG_VSOT_CAMERA_WIDE_RANGE           "Wide Range         :"
#define CONFIG_VSOT_CAMERA_BRIGHTNESS_MODE      "Brightness Mode    :"
#define CONFIG_VSOT_CAMERA_BRIGHTNESS           "Brightness Value   :"
#define CONFIG_VSOT_CAMERA_HDR_ENABLE           "HDR Enable         :"
#define CONFIG_VSOT_CAMERA_LDC_ENABLE           "LDC Enable         :"
#define CONFIG_VSOT_CAMERA_CONTRAST_MODE        "Contrast Mode      :"
#define CONFIG_VSOT_CAMERA_CONTRAST             "Contrast Value     :"
#define CONFIG_VSOT_CAMERA_SATURATION_MODE      "Saturation Mode    :"
#define CONFIG_VSOT_CAMERA_SATURATION           "Saturation Value   :"
#define CONFIG_VSOT_CAMERA_SHARPNESS_MODE       "Sharpness Mode     :"
#define CONFIG_VSOT_CAMERA_SHARPNESS            "Sharpness Value    :"
#define CONFIG_VSOT_CAMERA_ENABLE_MIRROR        "Enable Mirror      :"
#define CONFIG_VSOT_CAMERA_ROTATE               "Rotate             :"
#define CONFIG_VSOT_CAMERA_OSD_COLOR            "Osd Color          :"
#define CONFIG_VSOT_CAMERA_OSD_ALPHA            "Osd Alpha Mode     :"
#define CONFIG_VSOT_CAMERA_OSD_TIME             "Osd Time Enable    :"
#define CONFIG_VSOT_CAMERA_OSD_TEXT             "Osd Text Enable    :"
#define CONFIG_VSOT_CAMERA_OSD_TIME_POSITION    "Osd Time Position  :"
#define CONFIG_VSOT_CAMERA_OSD_TEXT_POSITION    "Osd Text Position  :"
#define CONFIG_VSOT_CAMERA_OSD_TIME_FORMAT      "Osd Time Format    :"
#define CONFIG_VSOT_CAMERA_OSD_TIME_NORM        "Osd Time Norm      :"
#define CONFIG_VSOT_CAMERA_OSD_WEEK_DISPALY     "Week Dispaly Enable:"
#define CONFIG_VSOT_CAMERA_OSD_TEXT_INFO        "Osd Text Info      :"
#define CONFIG_VSOT_CAMERA_OSD_TEXT_FONT        "Osd Text Font      :"
#define CONFIG_VSOT_CAMERA_IRCUT_MODE           "Ircut Mode         :"
#define CONFIG_VSOT_CAMERA_IR_SWAP              "IR Swap            :"
#define CONFIG_VSOT_CAMERA_TYPE                 "Camera Type        :"
#define CONFIG_VSOT_CAMERA_DAYNIGHT_MODE        "Daynight Mode      :"
#define CONFIG_VSOT_CAMERA_FILL_LIGHT           "Fill Light Mode    :"


#define CONFIG_VSOT_ENABLE_RTSP_AUTH            "Enable Rtsp Auth   :"
#define CONFIG_VSOT_CAMERA_CALL_STREAM          "Call Stream        :"
#define CONFIG_VSOT_CAMERA_MODE                 "Camera Mode        :"
#define CONFIG_VSOT_ENABLE_HTTP_PREVIEW_FETAURE "Enable Http Preview:"
#define CONFIG_VSOT_HTTP_PREVIEW_RESOLUTION     "HTTP Preview Resolution:"
#define CONFIG_VSOT_HTTP_PREVIEW_NAME           "Http Preview Name  :"
#define CONFIG_VSOT_HTTP_PREVIEW_PASSWORD       "Http Preview Pwd   :"

#define CONFIG_VSOT_CAMERA_RELAY_ENABLE         "Snapshot By relay  :"
#define CONFIG_VSOT_CAMERA_INPUT_ENABLE         "Snapshot By Input  :"
#define CONFIG_VSOT_CAMERA_CALL_STATE           "Snapshot By State  :"
#define CONFIG_VSOT_CAMERA_KEYWORD_ENABLE       "Snapshot By Keyword:"
#define CONFIG_VSOT_CAMERA_HUMANOID_ENABLE      "Snapshot By Humanoid:"
#define CONFIG_VSOT_CAMERA_SERVER_URL           "Snapshot Server Url:"
#define CONFIG_VSOT_CAMERA_USER_NAME            "Snapshot Username  :"
#define CONFIG_VSOT_CAMERA_PASSWORD             "Snapshot Password  :"
#define CONFIG_VSOT_CAMERA_SNAP_VMD             "Snapshot By VMD    :"
#define CONFIG_VSOT_CAMERA_SNAP_SAVE            "Snapshot Save Mode :"
#define CONFIG_VSOT_CAMERA_SERVER_TYPE          "Snapshot Server Type:"
#define CONFIG_VSOT_CAMERA_LIGHT_SENSOR_TIME    "Light Sensor Time  :"


/*video stream*/
#define CONFIG_IM_VIDEO_STREAM_LIST             "--Video Stream-- :"
#define CONFIG_IM_VIDEO_STREAM_PREFIX           "video"
#define CONFIG_IM_VIDEO_STREAM_ALIAS            "videoStream"
#define CONFIG_IM_VIDEO_STREAM_CODEC_TYPE       "VideoCodec       :"
#define CONFIG_IM_VIDEO_STREAM_FRAME_RATE       "FrameRate        :"
#define CONFIG_IM_VIDEO_STREAM_BIT_RATE         "BitRate          :"
#define CONFIG_IM_VIDEO_STREAM_RESOLUTION       "Resolution       :"
#define CONFIG_IM_VIDEO_STREAM_PROFILE          "Profile          :"
#define CONFIG_IM_VIDEO_STREAM_INTERVAL         "I Frame Interval :"
#define CONFIG_IM_VIDEO_STREAM_BITRATE_CONTROL  "Bitrate Control  :"


/*call*/
#define CONFIG_VSOT_IMCALL_LIST                    "--CALL IM CONFIG-- :"
#define CONFIG_VSOT_IMCALL_ALIAS                   "vimCall"
#define CONFIG_VSOT_CALL_TALKING_HANGUP            "Talking Auto HangUp:"  /*通话超时自动挂断*/
#define CONFIG_VSOT_CALL_TAKING_DURATION           "Talking Duration   :"
#define CONFIG_VSOT_CALL_CALLING_HANGUP            "Calling Auto HangUp:"
#define CONFIG_VSOT_CALL_CALLING_DURATION          "Calling Duration   :"  /*呼叫超时自动挂断*/
#define CONFIG_VSOT_CALL_VOICE_PLAY                "Dialing Voice Play :"  /*拨号时报号码*/
#define CONFIG_VSOT_CALL_ENABLE_TAMPER_ALARM       "Enable Tamper Alarm:"  /*防拆检测和手柄检测开关*/
#define CONFIG_VSOT_CALL_ENABLE_LINEIN             "Enable Linein      :"  /*外接mic收音的使能开关*/
#define CONFIG_VSOT_CALL_ENABLE_LINEOUT            "Enable Lineout     :"  /*内置和外接喇叭放音的使能开关*/
#define CONFIG_VSOT_CALL_LINEOUT_TRIGGER_STATE_SET "Lineout State      :"  /*lineout触发状态设置*/
#define CONFIG_VSOT_CALL_AEC_DISABLE               "Disable AEC        :"  /*AEC使能开关*/
#define CONFIG_VSOT_CALL_ENABLE_INTERSPK                "Enable Internal Speaker:"  /*3W喇叭放音的使能开关*/
#define CONFIG_VSOT_CALL_INTERSPK_TRIGGER_STATE_SET     "Internal Speaker State :"  /*3W喇叭触发状态设置*/


/*app*/
#define CONFIG_VSOT_APP_ENABLE_READIP       "Enable Read IP     :"


/*led*/
#define CONFIG_VSOT_LED_ENABLE_SAVE_POWER   "Save Power         :"
#define CONFIG_VSOT_LED_ENABLE_CARD_LED     "Enable Card LED    :"
#define CONFIG_VSOT_LED_BACKLIGHT_SENSE_DIS "Backlight Sense Dist:"
#define CONFIG_VSOT_LED_ALIAS          "vSotLed"
#define CONFIG_VSOT_LED_PREFIX         "Led"
#define CONFIG_VSOT_LED_MODULE         "-- Led List--      :"
#define CONFIG_VSOT_LED_IDLE_CTL       "Idle Ctl           :"
#define CONFIG_VSOT_LED_IDLE_COLOR     "Idle Color         :"
#define CONFIG_VSOT_LED_MSG_CTL        "New Message Ctl    :"
#define CONFIG_VSOT_LED_MSG_COLOR      "New Message Color  :"
#define CONFIG_VSOT_LED_USING_CTL      "Call Ctl           :"
#define CONFIG_VSOT_LED_USING_COLOR    "Call Color         :"
#define CONFIG_VSOT_LED_DND_CTL        "DND Ctl            :"
#define CONFIG_VSOT_LED_DND_COLOR      "DND Color          :"
#define CONFIG_VSOT_LED_RING_CTL       "Ring Ctl           :"
#define CONFIG_VSOT_LED_RING_COLOR     "Ring Color         :"
#define CONFIG_VSOT_LED_HOLD_CTL       "Hold Ctl           :"
#define CONFIG_VSOT_LED_HOLD_COLOR     "Hold Color         :"
#define CONFIG_VSOT_LED_MUTE_CTL       "Call Mute Ctl      :"
#define CONFIG_VSOT_LED_MUTE_COLOR     "Call Mute Color    :"
#define CONFIG_VSOT_LED_MISSED_CTL     "Missed Call Ctl    :"
#define CONFIG_VSOT_LED_MISSED_COLOR   "Missed Call Color  :"
#define CONFIG_VSOT_LED_NET_CTL        "Net Error Ctl      :"
#define CONFIG_VSOT_LED_NET_COLOR      "Net Error Color    :"
#define CONFIG_VSOT_LED_REG_CTL        "Reg Failed Ctl     :"
#define CONFIG_VSOT_LED_REG_COLOR      "Reg Failed Color   :"
#define CONFIG_VSOT_LED_DEF_CTL        "Def Ctl            :"
#define CONFIG_VSOT_LED_DEF_COLOR      "Def Color          :"
#define CONFIG_VSOT_LED_RST_CTL        "Rst Ctl            :"
#define CONFIG_VSOT_LED_RST_COLOR      "Rst Color          :"
#define CONFIG_VSOT_LED_BOOT_CTL       "Boot Ctl           :"
#define CONFIG_VSOT_LED_BOOT_COLOR     "Boot Color         :"
#define CONFIG_VSOT_LED_OUTPUT_CTL     "Output Ctl         :"
#define CONFIG_VSOT_LED_OUTPUT_COLOR   "Output Color       :"
#define CONFIG_VSOT_LED_CLEAN_CTL      "Clean Mode Ctl     :"
#define CONFIG_VSOT_LED_CLEAN_COLOR    "Clean Mode Color   :"
#define CONFIG_VSOT_LED_PRESENCE_CTL   "Presence Ctl       :"
#define CONFIG_VSOT_LED_PRESENCE_COLOR "Presence Color     :"
#define CONFIG_VSOT_LED_TRYING_CTL     "Trying Ctl       :"
#define CONFIG_VSOT_LED_TRYING_COLOR   "Trying Color     :"


/*security globle*/
#define CONFIG_VSOT_SECURITY_MODULE        "<SECURITY CONFIG MODULE>"
#define CONFIG_VSOT_SECURITY_ALIAS         "vsecurity"
#define CONFIG_VSOT_SECURITY_ENABLE_LOGS   "Enable Logs        :"
#define CONFIG_VSOT_LOGS_SERVER_TYPE       "Logs Server Type   :"
#define CONFIG_VSOT_LOGS_SERVER_ADDR       "Logs Server Addr   :"
#define CONFIG_VSOT_LOGS_SERVER_FORMAT     "Logs Format        :"

#define CONFIG_VSOT_SECURITY_ENABLE_VMD    "Enable VMD Alarm   :"
#define CONFIG_VSOT_SECURITY_VMD_ACTION    "VMD Trigger Action :"
#define CONFIG_VSOT_SECURITY_VMD_RING      "VMD Trigger Ring   :"
#define CONFIG_VSOT_SECURITY_VMD_DURATION  "VMD Duration       :"
#define CONFIG_VSOT_SECURITY_ALARM_SERVER  "Alarm Server Addr  :"
#define CONFIG_VSOT_SECURITY_RING_DURATION "Ringtone Duration  :"
#define CONFIG_VSOT_SECURITY_ALARM_MESSAGE "Alarm Info Message :"
#define CONFIG_VSOT_OUTPUT_DTMF_RING       "DTMF Trigger Ring  :"
#define CONFIG_VSOT_OUTPUT_SMS_RING        "SMS Trigger Ring   :"
#define CONFIG_VSOT_OUTPUT_URI_RING        "URI Trigger Ring   :"
#define CONFIG_VSOT_OUTPUT_DSSKEY_RING     "Dsskey Trigger Ring:"
#define CONFIG_VSOT_RELAY_SERVER_PORT       "Relay Log Server Port  :"
#define CONFIG_VSOT_RELAY_SERVER_ADDR       "Relay Log Server Addr  :"
#define CONFIG_VSOT_RELAY_SERVER_TYPE       "Relay Log Server Type  :"
#define CONFIG_VSOT_RELAY_INFO              "Relay Log Info         :"
#define CONFIG_VSOT_RELAY_LOG_EXPORT_ENABLE "Relay Log Export Enable:"
#define CONFIG_VSOT_RELAY_LOG_SNAPSHOT_ENABLE "Relay Log Include Snapshot:"
#define CONFIG_VSOT_INPUT_ENABLE_INPUT_LOGS "Input Logs Enable :"
#define CONFIG_VSOT_SECURITY_PASSWD         "Security Password :"
#define CONFIG_VSOT_SECURITY_INPUT_ALARM_RINGTONE "Input Ringtone Duration :"
#define CONFIG_VSOT_INPUT_ALARM_MODE      "Alarm Mode         :"

/*lift control*/
#define CONFIG_LC_MODULE                "<LIFT CONTROL CONFIG MODULE>"
#define CONFIG_LC_ALIAS                 "liftcontrol"
#define CONFIG_LC_ITEM                  "Lift"
#define CONFIG_LC_PREFIX                "--Door Phone Lift--:"
#define CONFIG_LC_LIST_PREFIX           "doorphone"
#define CONFIG_LC_SERVER1_IP            "Lift1 Ip        :"
#define CONFIG_LC_SERVER1_PORT          "Lift1 Port      :"
#define CONFIG_LC_LIFT1_ENABLE          "Lift1 Enable    :"
#define CONFIG_LC_LIFT1_USERNAME        "Lift1 Username  :"
#define CONFIG_LC_LIFT1_PASSWD          "Lift1 Password  :"
#define CONFIG_LC_SERVER2_IP            "Lift2 Ip        :"
#define CONFIG_LC_SERVER2_PORT          "Lift2 Port      :"
#define CONFIG_LC_LIFT2_ENABLE          "Lift2 Enable    :"
#define CONFIG_LC_LIFT2_USERNAME        "Lift2 Username  :"
#define CONFIG_LC_LIFT2_PASSWD          "Lift2 Password  :"

#define CONFIG_LC_IP                 "Ip        :"
#define CONFIG_LC_PORT               "Port      :"
#define CONFIG_LC_ENABLE             "Enable    :"
#define CONFIG_LC_USERNAME           "Username  :"
#define CONFIG_LC_PASSWD             "Password  :"

#define CONFIG_LC_FLOOR_NO_PARAMETER             "Floor No Parameter           :"
#define CONFIG_LC_URL_TO_TRIGER_SPECIFIC_FLOOR   "Url To Triger Specific Floor :"
#define CONFIG_LC_URL_TO_TRIGER_ALL_FLOORS       "Url To Triger All Floors     :"
#define CONFIG_LC_URL_TO_CLOSE_ALL_FLOORS        "Url To Close All Floors      :"
#define CONFIG_LC_BEGIN_FLOOR           "Begin Floor     :"
#define CONFIG_LC_DEVICE_LOCATION       "Device Location :"
#define CONFIG_LC_OPEN_TIME             "Open Time       :"
#define CONFIG_LC_LIFT_POSITION         "Lift Position   :"

#define CONFIG_LC_INDOOR_ALIAS          "liftcontrol"
#define CONFIG_LC_INDOOR_PREFIX         "--Indoor Lift--:"
#define CONFIG_LC_INDOOR_LIST_PREFIX    "indoor"
#define CONFIG_LC_INDOOR_LIFT_ENABLE    "Enable   :"
#define CONFIG_LC_INDOOR_LIFT_ICON      "Icon     :"
#define CONFIG_LC_INDOOR_LIFT_LABLE     "Lable    :"
#define CONFIG_LC_INDOOR_LIFT_HTTP_URL  "Cmd Url  :"

#define LIFT_CONTROL_PREFIX             "Lift"


/*security input*/
#define CONFIG_VSOT_INPUT_ALIAS           "vinput"
#define CONFIG_VSOT_INPUT_LIST            "--Input List--    :"
#define CONFIG_VSOT_INPUT_PREFIX          "Input"
#define CONFIG_VSOT_INPUT_ENABLE          "Enabled           :"
#define CONFIG_VSOT_INPUT_MODE            "Trigger By        :"
#define CONFIG_VSOT_INPUT_ACTION          "Trigger Action    :"
#define CONFIG_VSOT_INPUT_RING            "Trigger Ringtone  :"
#define CONFIG_VSOT_INPUT_DURATION        "Input Duration    :" 
#define CONFIG_VSOT_INPUT_DEVICE_NAME     "Name              :"
#define CONFIG_VSOT_INPUT_DEVICE_RES_CODE "Reset Code         :"
#define CONFIG_VSOT_INPUT_DEVICE_ALARM       "Alarm              :"
#define CONFIG_VSOT_INPUT_DEVICE_ZONE        "Zone Type          :"

/*security input module*/
#define CONFIG_VSOT_INPUTMODULE_ALIAS     "vinputModule"
#define CONFIG_VSOT_INPUTMODULE_LIST      "--InputModule List"
#define CONFIG_VSOT_INPUTMODULE_LIST_END  "--:"
#define CONFIG_VSOT_INPUTMODULE_PREFIX    "InputModule"
#define CONFIG_VSOT_INPUTMODULE_ENABLE    "Enabled            :"
#define CONFIG_VSOT_INPUTMODULE_DEVICE_ALARM_DELAY "Alarm Delay      :"
#define CONFIG_VSOT_INPUTMODULE_DEVICE_ARMED_DELAY "Armed Delay      :"

/*security output*/
#define CONFIG_VSOT_OUTPUT_ALIAS          "voutput"
#define CONFIG_VSOT_OUTPUT_LIST           "--Output List--    :"
#define CONFIG_VSOT_OUTPUT_PREFIX         "Output"
#define CONFIG_VSOT_OUTPUT_ENABLE         "Enabled           :"
#define CONFIG_VSOT_OUTPUT_STATE          "Normal Status     :"
#define CONFIG_VSOT_OUTPUT_DURATION       "Trigger Duration  :"
#define CONFIG_VSOT_OUTPUT_POWER_MODE     "Power Mode        :"

#define CONFIG_VSOT_OUTPUT_HANGUP_ENABLE  "Trigger Hangup    :"
#define CONFIG_VSOT_OUTPUT_HANGUP_DELAY   "Hangup Delay      :"

#define CONFIG_VSOT_OUTPUT_DTMF_ENABLE    "Trigger By DTMF    :"
#define CONFIG_VSOT_OUTPUT_DTMF_TRIGGER   "DTMF Trigger Code  :"
#define CONFIG_VSOT_OUTPUT_DTMF_RESET     "DTMF Reset Code    :"
#define CONFIG_VSOT_OUTPUT_DTMF_MODE      "DTMF Reset By      :"

#define CONFIG_VSOT_OUTPUT_URI_ENABLE     "Trigger By URI    :"
#define CONFIG_VSOT_OUTPUT_URI_TRIGGER    "URI Trigger Code  :"
#define CONFIG_VSOT_OUTPUT_URI_RESET      "URI Reset Code    :"

#define CONFIG_VSOT_OUTPUT_SMS_ENABLE     "Trigger By SMS    :"
#define CONFIG_VSOT_OUTPUT_SMS_TRIGGER    "SMS Trigger Code  :"
#define CONFIG_VSOT_OUTPUT_SMS_RESET      "SMS Reset Code    :"
#define CONFIG_VSOT_OUTPUT_CALL_ENABLE    "Call Trigger Enable:"

#define CONFIG_VSOT_OUTPUT_SIP_REGISTER_FAIL "Sip Reister Fail:"
#define CONFIG_VSOT_OUTPUT_LINES          "Sip Line           :"
#define CONFIG_VSOT_OUTPUT_WAITING_TIME   "Waiting Time       :"
#define CONFIG_VSOT_OUTPUT_RESET_MODE     "Sip Reset Code     :"

#define CONFIG_VSOT_OUTPUT_CALL_STATE     "Trigger By Call State:"
#define CONFIG_VSOT_OUTPUT_IN_ENABLE      "Trigger By Input  :"
#define CONFIG_VSOT_OUTPUT_DSSKEY_ENABLE  "Trigger By DssKey :"
#define CONFIG_VSOT_OUTPUT_DSSKEY_CONDITION "Dsskey Trigger term:"
#define CONFIG_VSOT_OUTPUT_HUMANOID_ENABLE  "Trigger By Humanoid:"
#define CONFIG_VSOT_OUTPUT_KEYWORD_ENABLE "Trigger By Keyword:"
#define CONFIG_VSOT_OUTPUT_ENABLE_INTERLOCK "Enable Interlock  :"
#define CONFIG_VSOT_OUTPUT_SMART_HOME_ENABLE "Smart Home Enable :"
#define CONFIG_VSOT_OUTPUT_SMART_HOME_NAME "Smart Home Name :"
#define CONFIG_VSOT_OUTPUT_SMART_HOME_TYPE "Smart Home Type :"
#define CONFIG_VSOT_OUTPUT_SMART_CUSTOM_NAME "Smart Custom Name :"

/*security tamper*/
#define CONFIG_VSOT_TAMPER_ALIAS          "vtamper"
#define CONFIG_VSOT_TAMPER_LIST           "--Tamper Config-- :"
#define CONFIG_VSOT_TAMPER_ENABLE         "Tamper Enabled    :"
#define CONFIG_VSOT_TAMPER_ALARM          "Tamper Alarm Code :"
#define CONFIG_VSOT_TAMPER_RING           "Tamper Alarm Ring :"
#define CONFIG_VSOT_TAMPER_RESET          "Tamper Reset Code :"
#define CONFIG_VSOT_TAMPER_VALUE          "Tamper Value      :"

/*security noiser*/
#define CONFIG_VSOT_NOISE_ALIAS             "vnoise"
#define CONFIG_VSOT_NOISE_LIST              "--Noise Config--   :"
#define CONFIG_VSOT_NOISE_PREFIX            "Noise"
#define CONFIG_VSOT_NOISE_ALARM_ENABLE      "Noise Alarm Enable :"
#define CONFIG_VSOT_NOISE_ALARM_DECIBEL     "Noise Alarm Decibel:"
#define CONFIG_VSOT_NOISE_DETECTION_DUR     "Noise Detection Dur:"
#define CONFIG_VSOT_NOISE_ALARM_INTERVAL    "Noise Alarm Interval:"
#define CONFIG_VSOT_NOISE_ALARM_RING        "Noise Alarm Ring   :"
#define CONFIG_VSOT_NOISE_ALARM_MESSAGE     "Noise Alarm Message:"
#define CONFIG_VSOT_NOISE_ALARM_DSSKEY      "Noise Alarm Dsskey :"

/*security person detect*/
#define CONFIG_VSOT_PERSON_DETECT_ALIAS                         "vpersonDetect"
#define CONFIG_VSOT_PERSON_DETECT_LIST                          "--PersonDetect Config--   :"
#define CONFIG_VSOT_PERSON_DETECT_ENABLE                        "Person Detetct Enable     :"
#define CONFIG_VSOT_PERSON_DETECT_DURATION                      "Person Detetct Duration   :"
#define CONFIG_VSOT_PERSON_DETECT_RING                          "Person Detetct Ring       :"
#define CONFIG_VSOT_PERSON_DETECT_RING_DURATION                 "Person Detetct Ring Duration:"
#define CONFIG_VSOT_DETECT_TRIGGER_INTERVAL                     "Trigger Interval          :"
#define CONFIG_VSOT_DETECT_TRIGGER_DURATION                     "Trigger Duration          :"
#define CONFIG_VSOT_DETECT_TRIGGER_BY_SMS                       "Trigger By SMS            :"
#define CONFIG_VSOT_DETECT_TRIGGER_BY_DSSKEY                    "Trigger By Dsskey         :"

/*security keyword*/
#define CONFIG_VSOT_KEYWORD_ALIAS           "vkeyword"
#define CONFIG_VSOT_KEYWORD_LIST            "--Keyword Config-- :"
#define CONFIG_VSOT_KEYWORD_PREFIX          "Keyword"
#define CONFIG_VSOT_KEYWORD_ENABLE          "Keyword Enable     :"
#define CONFIG_VSOT_KEYWORD_INTERVAL        "Keyword Interval   :"
#define CONFIG_VSOT_KEYWORD_LEVEL           "Keyword Level      :"

#define CONFIG_VSOT_KEYWORD_TRIGGER_ALIAS   "vkeywordTrigger"
#define CONFIG_VSOT_KEYWORD_TRIGGER_LIST    "--Keyword Trigger List--:"
#define CONFIG_VSOT_KEYWORD_TRIGGER_PREFIX  "KeywordTrigger"
#define CONFIG_VSOT_KEYWORD_TRIGGER_TYPE    "Type               :"
#define CONFIG_VSOT_KEYWORD_TRIGGER_ACTION  "Action             :"

/*security duress alarm*/
#define CONFIG_VSOT_DURESS_ALIAS             "vduress"
#define CONFIG_VSOT_DURESS_LIST              "--Duress Config--   :"
#define CONFIG_VSOT_DURESS_PREFIX            "Duress"
#define CONFIG_VSOT_DURESS_ALARM_PWD         "Duress Alarm pwd    :"
#define CONFIG_VSOT_DURESS_ALARM_MESSAGE     "Duress Alarm Message:"
#define CONFIG_VSOT_DURESS_ALARM_DSSKEY      "Duress Alarm Dsskey :"

/* intelligent volume */
#define CONFIG_VSOT_INTELLIGENT_VOLUME_MODULE    "<INTELLIGENT VOL CONFIG MODULE>"
#define CONFIG_VSOT_INTELLIGENT_VOLUME_ALIAS     "vintvol"
#define CONFIG_VSOT_INTELLIGENT_VOLUME_ENABLE    "Intelligent Volume Enable:"
#define CONFIG_VSOT_INTELLIGENT_VOLUME_THRESHOLD "Noise Threshold         :"
#define CONFIG_VSOT_INTELLIGENT_VOLUME_TARGET    "Target Volume Level     :"
#define CONFIG_VSOT_INTELLIGENT_VOLUME_DETECT_SEC "Detection Duration      :"

/*imCti globle*/
#define CONFIG_VSOT_IMCTI_LIST            "--CTI IM CONFIG--  :"
#define CONFIG_VSOT_IMCTI_ALIAS           "vimCti"
#define CONFIG_VSOT_URL_TEXT              "Url"
#define CONFIG_VSOT_INPUT1_URL            "Input1 Url         :"
#define CONFIG_VSOT_INPUT2_URL            "Input2 Url         :"
#define CONFIG_VSOT_INPUT3_URL            "Input3 Url         :"
#define CONFIG_VSOT_INPUT1_RST_URL            "Input1 RstUrl         :"
#define CONFIG_VSOT_INPUT2_RST_URL            "Input2 RstUrl         :"
#define CONFIG_VSOT_INPUT3_RST_URL            "Input3 RstUrl         :"
#define CONFIG_VSOT_OUTPUT1_URL           "Output1 Url        :"
#define CONFIG_VSOT_OUTPUT2_URL           "Output2 Url        :"
#define CONFIG_VSOT_OUTPUT1_RST_URL       "Output1 RstUrl     :"
#define CONFIG_VSOT_OUTPUT2_RST_URL       "Output2 RstUrl     :"
#define CONFIG_VSOT_TAMPER_URL            "Tamper  Url        :"
#define CONFIG_VSOT_UART_URL              "Uart  Url          :"
#define CONFIG_VSOT_DSSKEY_URL            "Dsskey  Url        :"
#define CONFIG_VSOT_NOISE_URL             "Noise Alarm Url    :"
#define CONFIG_VSOT_VMD_URL               "VMD Url            :"
#define CONFIG_VSOT_PERSON_DETECT_URL     "PersonDetect Url   :"
#define CONFIG_VSOT_KEYWORD_URL           "Keyword Url        :"

/*phone globle*/
#define CONFIG_VSOT_HTTPAPI_LIST          "--HTTP API CONFIG--:"
#define CONFIG_VSOT_HTTPAPI_ALIAS         "vhttpApi"
#define CONFIG_VOST_HTTPAPI_USERNAME      "HttpApi UserName   :"
#define CONFIG_VOST_HTTPAPI_PASSWORD	  "HttpApi PassWord   :"
#define CONFIG_VOST_HTTPAPI_VERIFYCODE    "Device Verify Code :"

/*egs globle*/
#define CONFIG_EGS_MODULE        "<EGS CONFIG MODULE>"
#define CONFIG_EGS_ALIAS         "egsConf"

#define CONFIG_EGS_RELAY_OPEN_MODE        "Relay Open Mode    :" /*废弃，进行拆分*/
#define CONFIG_EGS_RELAY1_OPEN_MODE        "Relay1 Open Mode   :"
#define CONFIG_EGS_RELAY2_OPEN_MODE        "Relay2 Open Mode   :"
#define CONFIG_EGS_RELAY1_SWITCH_MODE     "Relay1 Switch Mode :"
#define CONFIG_EGS_RELAY2_SWITCH_MODE     "Relay2 Switch Mode :"
#define CONFIG_EGS_RELAY2_FOLLOW          "Relay2 Follow Mode :"
#define CONFIG_EGS_RELAY2_DELAY           "Relay2 Delay Time  :"
#define CONFIG_EGS_RFID_FORMAT            "Rfid Format        :"
#define CONFIG_EGS_WIEGAND_FORMAT         "Wiegand Format     :"
#define CONFIG_EGS_WIEGAND_MODE           "Wiegand Mode       :"
#define CONFIG_EGS_WIEGAND_BITS           "Wiegand Bits       :"
#define CONFIG_EGS_WIEGAND_PARITY_CHECK   "Wiegand Parity Check:"
#define CONFIG_EGS_WIEGAND_PWD_OUTPUT     "Wiegand Password Output:"
#define CONFIG_EGS_WIEGAND_PWD_ESCAPE     "Wiegand Password Escape:"
#define CONFIG_EGS_PHANTOM_PWD            "Phantom Passowrd   :"
#define CONFIG_EGS_ENABLE_SENSOR1         "Enable Door Sensor1:"
#define CONFIG_EGS_ENABLE_SENSOR2         "Enable Door Sensor2:"
#define CONFIG_EGS_SENSOR1_DELAY          "Door Sensor1 Delay :"
#define CONFIG_EGS_SENSOR2_DELAY          "Door Sensor2 Delay :"
#define CONFIG_EGS_REVOKE_CARD_PROMPTING  "Revoke Sucess Prompting   :"
#define CONFIG_EGS_CLOSE_DOOR_PROMPTING   "Close Door Prompting   :"
#define CONFIG_EGS_OPEN_SUCCESS_PROMPTING       "Open Success Prompting :"
#define CONFIG_EGS_OPEN_FAILED_PROMPTING        "Open Failed  Prompting :"
#define CONFIG_EGS_ISSUING_SUCCESS_PROMPTING    "Issuing Success Prompting :"
#define CONFIG_EGS_ISSUING_FAILED_PROMPTING     "Issuing Failed Prompting  :"
#define CONFIG_EGS_DOOR_SENSOR_PROMPTING        "Door Sensor Prompting  :"
#define CONFIG_EGS_REVOKE_CARD_FAILED_PROMPTING   "Revoke Failed Prompting   :"
#define CONFIG_EGS_TEMP_ANOMALY_PROMPTING       "Temp Anomaly Prompting    :"
#define CONFIG_EGS_HEALTH_ANOMALY_PROMPTING     "Health Anomaly Prompting  :"
#define CONFIG_EGS_MASK_ANOMALY_PROMPTING       "Mask Anomaly Prompting    :"
#define CONFIG_EGS_NUCLEIC_ACID_PROMPTING       "Nucleic Acid Anomaly Prompting    :"
#define CONFIG_EGS_VERIFICATION_ANOMALY_PROMPTING       "Verification Anomaly Prompting    :"
#define CONFIG_EGS_CARD_READ_ORDER              "Card Read Order    :"
#define CONFIG_EGS_RELAY1_UNLOCK_METHOD         "Relay1 Interlock Unlock Method:"
#define CONFIG_EGS_RELAY2_UNLOCK_METHOD         "Relay2 Interlock Unlock Method:"
#define CONFIG_EGS_REPORT_SIP_INFO_ENABLE       "Report SIP Info Enable    :"  //收到DTMF后是否上报sip信息
#define CONFIG_EGS_CARD_IGNORE_FCNUMBER         "Card Ignore FC Number :"
#define CONFIG_EGS_WIEGAND_CARD_IGNORE_FCNUMBER         "Wiegand Card Ignore FC Number :"

#define CONFIG_EGS_RULE_LIST              "--EGS RULE LIST--   :"
#define CONFIG_EGS_RULE_ALIAS             "egsRule"
#define CONFIG_EGS_RULE_PREFIX            "Rule"
#define CONFIG_EGS_RULE_NAME              "Name          :"
#define CONFIG_EGS_RULE_STATUS            "Status        :"
#define CONFIG_EGS_RULE_VALUE             "Value         :"

#define CONFIG_EGS_KEYPAD_DIAL_MODE       "Keypad Dial Mode   :"
#define CONFIG_EGS_FACE_TEMP_RANGE        "Face Temp Range    :"
#define CONFIG_EGS_NUCLEIC_ACID_TIMEOUT             "Nucleic Acid Timeout:"
#define CONFIG_EGS_ASTERISK_TOGGLES_KEYPAD_MODE     "Asterisk Toggles Keypad Mode :"

/*doorPhone提示语模块*/
#define CONFIG_UI_MODULE                            "<UI CONFIG MODULE>"
#define CONFIG_UI_MODULE_ALIAS                      "ui"
#define CONFIG_UI_IDENTIFY_SUCCESSFUL_TITLES        "Identify Successful Title :"//识别成功标题
#define CONFIG_UI_IDENTIFY_SUCCESSFUL_STATUS        "Identify Successful Status:"//识别成功状态提示
#define CONFIG_UI_IDENTIFY_SUCCESSFUL_PROMPT        "Identify Successful Prompt:"//识别成功提示语
#define CONFIG_UI_IDENTIFY_FAILURE_TITLES           "Identify Failure  Titles  :"//识别失败标题
#define CONFIG_UI_IDENTIFY_FAILURE_STATUS           "Identify Failure Status   :"//识别失败状态提示
#define CONFIG_UI_IDENTIFY_FAILURE_PROMPT           "Identify Failure Prompt   :"//识别失败提示语
#define CONFIG_UI_OPEN_SUCCESSFUL_STATUS            "Open Successful Status    :"//开门成功状态提示
#define CONFIG_UI_OPEN_FAILURE_STATUS               "Open Failure Status       :"//开门失败状态提示
#define CONFIG_UI_UNSET_TIME_FAILURE_PROMPT         "Unset Time Failure Prompt :"//非时间段失败提示语
#define CONFIG_UI_ANOMALY_TEMPERATURE_PROMPT        "Anomaly Temper Prompt     :"//温度异常提示语
/*屏幕设置*/
#define CONFIG_UI_TIMEOUT_TO_SCREENSAVER            "Timeout To Screensaver    :"//屏保超时时间
#define CONFIG_UI_SCREENSAVER_SCROLL_INTERVAL       "Screensaver Scroll Interval:"//屏保轮换间隔
#define CONFIG_UI_SPEEDDIAL_VISIBLE                 "Speeddial Visible         :" //速拨按钮是否可见

#define CONFIG_UI_DEFAULT_STANDBY_MODE              "Default Standby Mode:"   //默认界面选项值      
#define CONFIG_UI_DEFAULT_THEME                     "Default Theme:"   //默认界面选项值     
#define CONFIG_UI_BUTTONS_DISPLAY                   "Buttons Display:"    //设置按键是否可见
#define CONFIG_UI_FILL_LIGHT_COUNT                  "Fill Light Count:"   //补光灯次数
#define CONFIG_UI_FILL_LIGHT_MODE                   "Fill Light Mode :"   //白色补光灯策略
#define CONFIG_UI_FILL_LIGHT_TIME                   "Fill Light Time :"   //补光灯时间
#define CONFIG_UI_FACE_MAX_SIMILARITY               "Max Similarity  :"   //人脸识别最大相似度
#define CONFIG_UI_INFRARED_LIGHT_MODE               "Infrared Light Mode  :"   //红外补光灯模式
#define CONFIG_UI_WHITE_LIGHT_MODE                  "White Light Mode :"   //白色补光灯模式
#define CONFIG_UI_LIGHT_BRIGHTNESS_MODE             "Light Brightness Mode :"   //补光灯亮度模式

#define CONFIG_UI_FACE_TO_SCREEN_TEXT               "Face To Screen  :"   //正对屏幕
#define CONFIG_UI_BAN_OUTGOING_PROMPT               "Ban Outgoing Prompt:" //禁止呼叫提示语
#define CONFIG_UI_HEALTHCODE_DISPLAY_RESULT         "HealthCode Display Result:" //健康码结果显示时间
#define CONFIG_UI_DISPLAY_IP                        "Display IP:"   //设置IP是否可见
#define CONFIG_UI_Wake_Mode                         "Wake Mode:"    //设置解锁模式
#define CONFIG_UI_DIAL_DISPLAY_INTERFACE            "Dial Display Interface:"    //dial窗口显示模式，0是默认的拨号+快捷列表，1是优先显示快捷列表
#define CONFIG_UI_CONTACT_DISPLAY_MODE              "Contact Display Mode:"      //联系人显示模式
#define CONFIG_UI_CONTACT_SORT_MODE                 "Contact Sort Mode:"         //联系人排序
#define CONFIG_UI_CONTACT_ROW_CALL_ENABLE           "Contact Row Call Enable:"   //联系人整行可呼叫
#define CONFIG_UI_CONTACT_SEARCHBOX_VISIBLE         "Contact Searchbox Visible:" //联系人列表搜索框显示
#define CONFIG_UI_CALL_VOLUME_ADJUST_DISPLAY_LCD    "Call Volume Adjust Display LCD:"    //设置振铃和通话音量调节是否显示在LCD

//fcms套装设置
#define CONFIG_UI_KIT_MODE                          "Kit Mode:"    //设置解锁模式

/*人脸设置*/
#define CONFIG_VSOT_FACE_SETTING               "--FACE SETTING CONFIG--:"
#define CONFIG_VSOT_FACE_SETTING_ALIAS         "faceSetting"
#define CONFIG_VSOT_FACE_MOTION_DETECTION      "Motion Detection    :"//活体检测级别
#define CONFIG_VSOT_FACE_COMPARE               "Face Compare        :"//人脸对比
#define CONFIG_VSOT_FACE_MAX_RECOGNITION_ANGLE "Max Recognition Angle:"//最大人脸识别角度
#define CONFIG_VSOT_FACE_MIN_IDENTIFIED_WIDTH  "Min Identified Width:"//最小识别宽度
#define CONFIG_VSOT_FACE_MAX_IDENTIFIED_WIDTH  "Max Identified Width:"//最大识别宽度
#define CONFIG_VSOT_FACE_CAPTURE_AREA          "Capture Area        :"//捕获区域设置
#define CONFIG_VSOT_FACE_TRACKING              "Face Tracking       :"//人脸跟踪
#define CONFIG_VSOT_FACE_DISPLAY_RESULTS       "Display Results     :"//结果显示
#define CONFIG_VSOT_FACE_IDENTIFIED_INTERVAL   "Identified Interval :"//重复识别间隔
#define CONFIG_VSOT_FACE_FAILED_REPEATS_TIMES  "Failed Repeats Times:"//失败识别间隔
#define CONFIG_VSOT_FACE_PASSES_TIMES          "Passes Times        :"//对比通过次数
#define CONFIG_VSOT_FACE_FAILURE_TIMES         "Failure Times       :"//对比失败次数
#define CONFIG_VSOT_FACE_IDENTIFIED_MODE       "Identified Mode     :"//识别模式
#define CONFIG_VSOT_FACE_WITNESS_CHECK         "Witness Check       :"//人证核验
#define CONFIG_VSOT_FACE_SCENE_PICTURE_QUALITY            "Scene Picture Quality:" //场景图质量
#define CONFIG_VSOT_FACE_CAPTURE_PICTURE_QUALITY          "Capture Picture Quality:" //抓拍图质量
#define CONFIG_VSOT_FACE_PICTURE_DISPLAY_MODE             "Face Picture Display Mode:" //人脸图片显示模式

/*mqtt globle*/
#define CONFIG_MQTT_MODULE        "<MQTT CONFIG MODULE>"
#define CONFIG_MQTT_ALIAS         "mqtt"

#define CONFIG_MQTT_ENABLE        "MQTT Enable        :"
#define CONFIG_MQTT_TYPE          "MQTT Server Type   :"
#define CONFIG_MQTT_SERVER        "MQTT Server Address:"
#define CONFIG_MQTT_PORT          "MQTT Server Port   :"
#define CONFIG_MQTT_USER          "MQTT Server User   :"
#define CONFIG_MQTT_PWD           "MQTT Server Password:"
#define CONFIG_MQTT_INTERVAL      "MQTT Interval       :"
#define CONFIG_MQTT_ALARM_RING    "MQTT Alarm Ring    :"
#define CONFIG_MQTT_LOGS_ENABLE   "MQTT Logs Enable   :"
#define CONFIG_MQTT_BOOTSTRAP     "MQTT Boot Strap    :"

#define CONFIG_MQTT_TOPIC_LIST              "--MQTT TOPIC LIST--:"
#define CONFIG_MQTT_TOPIC_ALIAS             "topic"
#define CONFIG_MQTT_TOPIC_PREFIX            "Topic"
#define CONFIG_MQTT_TOPIC_NAME              "Name          :"
#define CONFIG_MQTT_TOPIC_QOS               "QOS           :"
#define CONFIG_MQTT_TOPIC_FILTER            "Filter        :"
#define CONFIG_MQTT_TOPIC_ALARM_MSG         "Alarm Message :"
#define CONFIG_MQTT_TOPIC_RESET_MSG         "Reset Message :"

/*broadcast globle*/
#define CONFIG_BCAST_MODULE          "<BROADCAST CONFIG MODULE>"
#define CONFIG_BCAST_ALIAS           "bcastConf"
#define CONFIG_BCAST_SIPLIST_ENABLE  "Enable Bcast SIP List :"
#define CONFIG_BCAST_LINEIN_MODE     "Bcast Linein Mode   :"
#define CONFIG_BCAST_COMMAND_LIST_ENABLE  "Enable Command List   :"
#define CONFIG_BCAST_TP_LIST_ENABLE  "Enable Time Plan List :"
#define CONFIG_BCAST_TPPAUSE_LIST_ENABLE  "Enable Time Plan Pause List :"
#define CONFIG_BCAST_LINEIN_DIRECTION "Bcast Linein Direction :"
#define CONFIG_BCAST_LINEIN_DEST     "Bcast Linein Dest     :"
#define CONFIG_BCAST_LINEIN_PLAYTYPE "Bcast Linein Ring Name:"

#define CONFIG_BCAST_DEST_LIST        "--BCAST DEST LIST--:"
#define CONFIG_BCAST_DEST_ALIAS       "bcastDest"
#define CONFIG_BCAST_DEST_PREFIX      "bDest"
#define CONFIG_BCAST_DEST_NAME        "Name:"
#define CONFIG_BCAST_DEST_ADDR        "Addr:"
#define CONFIG_BCAST_DEST_PORT        "Port:"
#define CONFIG_BCAST_DEST_CODEC       "Codec:"

#define CONFIG_BCAST_RULE_LIST        "--BCAST RULE LIST--:"
#define CONFIG_BCAST_RULE_ALIAS       "bcastRule"
#define CONFIG_BCAST_RULE_PREFIX      "bRule"
#define CONFIG_BCAST_RULE_NAME        "Name        :"
#define CONFIG_BCAST_RULE_RINGNAME    "Ring Name   :"

#define CONFIG_BCAST_SIP_LIST         "--BCAST SIP LIST--:"
#define CONFIG_BCAST_SIP_ALIAS        "bcastSip"
#define CONFIG_BCAST_SIP_PREFIX       "bSip"
#define CONFIG_BCAST_SIP_ENABLE       "Enable  :"
#define CONFIG_BCAST_SIP_NUMBER       "Number  :"
#define CONFIG_BCAST_SIP_DTMF         "DTMF    :"
#define CONFIG_BCAST_SIP_DEST         "Dest    :"
#define CONFIG_BCAST_SIP_PATTERN      "Pattern :"
#define CONFIG_BCAST_SIP_ACTION       "Action  :"
#define CONFIG_BCAST_SIP_DIRECTION    "Direction:"
#define CONFIG_BCAST_SIP_PLAYTYPE     "Ring Name:"
#define CONFIG_BCAST_SIP_REPEATMODE   "Repeat Mode :"
#define CONFIG_BCAST_SIP_REMODEVALUE  "Repeat Mode Value :"

#define CONFIG_BCAST_TIMEPLAN_LIST        "--BCAST TimePlan List--:"
#define CONFIG_BCAST_TIMEPLAN_ALIAS       "bcastTimePlan"
#define CONFIG_BCAST_TIMEPLAN_PREFIX      "bTimePlan"
#define CONFIG_BCAST_TIMEPLAN_ENABLE      "Enable  :"
#define CONFIG_BCAST_TIMEPLAN_NAME        "Name    :"
#define CONFIG_BCAST_TIMEPLAN_COLOR       "Color:"
#define CONFIG_BCAST_TIMEPLAN_REPEAT      "Repeat  :"
#define CONFIG_BCAST_TIMEPLAN_REPEATDATE  "Repeat Date:"
#define CONFIG_BCAST_TIMEPLAN_STARTTIME   "Start Time :"
#define CONFIG_BCAST_TIMEPLAN_ENDTIME     "End Time:"
#define CONFIG_BCAST_TIMEPLAN_DEST        "Dest    :"
#define CONFIG_BCAST_TIMEPLAN_PATTERN     "Pattern :"
#define CONFIG_BCAST_TIMEPLAN_RING        "Ring Name:"
#define CONFIG_BCAST_TIMEPLAN_DIRECTION   "Direction:"
#define CONFIG_BCAST_TIMEPLAN_PAUSEDATE   "Pause Date:"
#define CONFIG_BCAST_TIMEPLAN_REPEATMODE  "Repeat Mode :"
#define CONFIG_BCAST_TIMEPLAN_REMODEVAL   "ReMode Value :"

#define CONFIG_BCAST_TIMEPLAN_PAUSE_LIST     "--BCAST TimePlan Pause List--:"
#define CONFIG_BCAST_TIMEPLAN_PAUSE_ALIAS    "bcastTimePlanPause"
#define CONFIG_BCAST_TIMEPLAN_PAUSE_PREFIX   "bcTimePlanPause"
#define CONFIG_BCAST_TIMEPLAN_PAUSE_NAME     "Name           :"
#define CONFIG_BCAST_TIMEPLAN_PAUSE_STARTTIME "Start Time     :"
#define CONFIG_BCAST_TIMEPLAN_PAUSE_ENDTIME  "End Time       :"

#define CONFIG_BCAST_COMMAND_LIST         "--BCAST COMMAND LIST--:"
#define CONFIG_BCAST_COMMAND_ALIAS        "bcastCommand"
#define CONFIG_BCAST_COMMAND_PREFIX       "bCommand"
#define CONFIG_BCAST_COMMAND_ENABLE       "Enable  :"
#define CONFIG_BCAST_COMMAND_NAME         "Name    :"
#define CONFIG_BCAST_COMMAND_URL          "Url     :"
#define CONFIG_BCAST_COMMAND_DEST         "Dest    :"
#define CONFIG_BCAST_COMMAND_PATTERN      "Pattern :"
#define CONFIG_BCAST_COMMAND_ACTION       "Action  :"
#define CONFIG_BCAST_COMMAND_DIRECTION    "Direction:"
#define CONFIG_BCAST_COMMAND_PLAYTYPE     "Ring Name:"
#define CONFIG_BCAST_COMMAND_REPEATMODE   "Repeat Mode :"
#define CONFIG_BCAST_COMMAND_REMODEVALUE  "Repeat Mode Value :"

#define CONFIG_BCAST_KEY_LIST          "--BCAST KEY LIST--:"
#define CONFIG_BCAST_KEY_ALIAS         "bcastKey"
#define CONFIG_BCAST_KEY_PREFIX        "bKey"
#define CONFIG_BCAST_KEY_SELECT        "Key  :"
#define CONFIG_BCAST_KEY_TRIGGERMODE   "Trigger Mode  :"
#define CONFIG_BCAST_KEY_PLAYMODE      "Play Mode     :"
#define CONFIG_BCAST_KEY_REMODEVALUE   "Repeat Mode Value:"
#define CONFIG_BCAST_KEY_DIRECTION     "Direction  :"
#define CONFIG_BCAST_KEY_DEST          "Dest  :"
#define CONFIG_BCAST_KEY_PATTERN       "Pattern  :"
#define CONFIG_BCAST_KEY_PROMPTTONE    "Prompt Tone  :"

/* 两线网络分组配置模块 (two-line PLC products) */
#define CONFIG_NETWORK_GROUP_MODULE        "<NET GROUP CONFIG MODULE>"
#define CONFIG_NETWORK_GROUP_ALIAS         "networkGroup"
#define CONFIG_NETWORK_GROUP_KEY_ITEM      "Network Group Key      :"

/*serial globle*/
#define CONFIG_SERIAL_MODE           "<SERIAL CONFIG MODULE>"
#define CONFIG_SERIAL_ALIAS          "serialConf"
#define CONFIG_SERIAL_TYPE_MODE      "Peripheral Type   :"
#define CONFIG_SERIAL_BAUD_RATE      "Baud Rate         :"
#define CONFIG_SERIAL_INTERVAL       "Command Interval  :"
#define CONFIG_SERVER_TO_SERIAL_ENABLE "Server To Serial Enable :"
#define CONFIG_SERVER_TO_SERIAL_PORT   "Server To Serial Port:"
#define CONFIG_SERVER_TO_SERIAL_PROTOCOL "Server To Serial Protocol:"

/*autoMated globle*/
#define CONFIG_AUTOMATED_MODE        "<AUTOMATED CONFIG MODULE>"
#define CONFIG_AUTOMATED_ALIAS       "automatedConf"
#define CONFIG_AUTOMATED_ENABLE      "Automated Enable  :"
/*AV Record globle*/
#define CONFIG_AV_RECORD_MODE      "<AV RECORD CONFIG MODULE>"
#define CONFIG_AV_RECORD_ALIAS       "avRecord"
#define CONFIG_AV_RECORD_ENABLE      "Enable AV Record  :"
#define CONFIG_AV_RECORD_SAVE_TYPE   "AV Record Save Type:"
#define CONFIG_AV_RECORD_FORMAT      "AV Record Format  :"
#define CONFIG_AV_RECORD_FILE_TYPE   "AV Record File Type:"
#define CONFIG_AV_RECORD_SERVER_URL  "AV Record URL    :"
#define CONFIG_AV_RECORD_SERVER_USER "AV Record User   :"
#define CONFIG_AV_RECORD_SERVER_PASSWORD  "AV Record Password:"
#define CONFIG_AV_RECORD_INPUT_NO    "AV Record By Input:"
#define CONFIG_AV_RECORD_OUTPUT_NO   "AV Record By Output:"
#define CONFIG_AV_RECORD_CALL_NO     "AV Record By Call:"
#define CONFIG_AV_RECORD_KEYWORD_NO  "AV Record By Keyword:"
#define CONFIG_AV_RECORD_PERSON_DETECT "AV Record By Humanoid:"
#define CONFIG_AV_RECORD_PRE_TRIGGER_TIME    "AV Record Pre Time:"
#define CONFIG_AV_RECORD_TRIGGER_TIME        "AV Record Time   :"

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif
