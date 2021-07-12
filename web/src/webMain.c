/**
 * @file webMain.c
 * @brief vSot 网页相关处理
 * @author Candy 2018-12-04
 */

#include "webInput.h"
#include "webOutput.h"
#include "webTamper.h"
#include "webSecurity.h"
#include "webActionUrl.h"
#include "webFdms.h"
#include "webFunckey.h"
#include "webCallConfig.h"
#include "webCameraConfig.h"
#include "webLed.h"
#include "webApi.h"
#include "vSotBaseDefs.h"
#include "rc_database.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *imWebLogName = "vsot.web.main";
STATIC bool_t gWebInitialized = FALSE;

/**
 * @brief vSot web 模块的初始化
 * @param void
 * @param OK/ERROR
 */
status_t webModuleInit()
{
    if (TRUE == gWebInitialized)
    {
        vSotInfo(imWebLogName, "vsot web already init!\n");
        return OK;
    }
    
    DB_CreateEntry("VSOT_INPUT_NUMS_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("InputIndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputIndexInit, NULL, NULL, 0);
    DB_CreateEntry("InputLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("InputNum_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("InputNum_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputEnable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputEnableRead, webInputEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_InputDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputDurationRead, webInputDurationWrite, NULL, 0);    
    DB_CreateEntry("Description_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webDescriptionRead, webDescriptionWrite, NULL, 0);
    DB_CreateEntry("Camera_InputIndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraInputIndexInit, NULL, NULL, 0);
    DB_CreateEntry("CameraInputLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraInputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("CameraInputNum_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraInputNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CameraInputNum_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraInputIndexPlusRead, NULL, NULL, 0);
    
    DB_CreateEntry("VSOT_InputModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputModeRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webInputModeWrite, NULL, 0);
    
    DB_CreateEntry("VSOT_InputSendSMS_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputSendSmsRead, webInputSendSmsWrite, NULL, 0);
    DB_CreateEntry("InputDssKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyInit, NULL, NULL, 0);
    DB_CreateEntry("InputSwitchKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputSwitchKeyInit, NULL, NULL, 0);
    DB_CreateEntry("InputSensorKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputSensorKeyInit, NULL, NULL, 0);
    DB_CreateEntry("VSOT_DssKeyNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webDssKeyNumberRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputDsskeySelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputDssKey_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyIndexRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputDssKey_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webInputDssKeyWrite, NULL, 0);
    DB_CreateEntry("InputDssKeyPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyPlusRead, NULL, NULL, 0);
    
    DB_CreateEntry("VSOT_InputRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webInputRingSelectWrite, NULL, 0);
    DB_CreateEntry("InputRingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webRingTypeTabInit, NULL, NULL, 0);
    DB_CreateEntry("InputRingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webRingTypeNumberRead, NULL, NULL, 0);
    DB_CreateEntry("InputRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webRingTypeSelectRead, NULL, NULL, 0);    
    DB_CreateEntry("VSOT_InputRingType_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputRingNameGet, NULL, NULL, 0);
    DB_CreateEntry("InputRingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webTypeTabIndexPlusRead, NULL, NULL, 0);
    
    DB_CreateEntry("VSOT_ALARM_SUP_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webTamperSupportRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_TamperAlarm_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webTamperEnableRead, webTamperEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_TamperCode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webTamperCodeRead, webTamperCodeWrite, NULL, 0);
    DB_CreateEntry("VSOT_TamperReset_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webTamperResetRead, webTamperResetWrite, NULL, 0);
    DB_CreateEntry("VSOT_TamperStatusReset_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webTamperStatusResetRead, webTamperStatusResetWrite, NULL, 0);

    DB_CreateEntry("VSOT_AlermRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webTamperRingSelectWrite, NULL, 0);
    DB_CreateEntry("AlermRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webTamperRingSelectRead, NULL, NULL, 0);

    DB_CreateEntry("VSOT_RingDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webRingDurationRead, webRingDurationWrite, NULL, 0);
    DB_CreateEntry("VSOT_ServerAddr_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webServerAddrRead, webServerAddrWrite, NULL, 0);
    DB_CreateEntry("VSOT_Messaage_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webSecurityMassageRead, webSecurityMassageWrite, NULL, 0);

    DB_CreateEntry("VSOT_Input_Name_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputNameRead, webInputNameWrite, NULL, 0);
    DB_CreateEntry("VSOT_RestCode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputRestCodeRead, webInputRestCodeWrite, NULL, 0);

    DB_CreateEntry("VSOT_DOOR_NUMS_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webDoorNumsRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_Output_Nums_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("OutputIndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputIndexInit, NULL, NULL, 0);
    DB_CreateEntry("OutputLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("OutputNum_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("OutputNum_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_OutputEnable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputEnableRead, webOutputEnableWrite, NULL, 0);

    DB_CreateEntry("VSOT_Outputlevel_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webOutputStateRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_OutputState_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webOutputStateWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputDurationRead, webOutputDurationWrite, NULL, 0);

    DB_CreateEntry("VSOT_OutputTrigByDTMF_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputDtmfEnableRead, webOutputDtmfEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDTMFCode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputDtmfCodeRead, webOutputDtmfCodeWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDTMFReset_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputDtmfResetRead, webOutputDtmfResetWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDTMFControl_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webDtmfResetByWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDTMFSelect_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webDtmfResetByRead, NULL, NULL, 0);

    DB_CreateEntry("VSOT_OutputTrigByUri_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputUriEnableRead, webOutputUriEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputTrigByUriCode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputUriValueRead, webOutputUriValueWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputTrigByUriReset_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputUriResetRead, webOutputUriResetWrite, NULL, 0);

    DB_CreateEntry("VSOT_OutputTrigBySMS_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputSmsEnableRead, webOutputSmsEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputSMSCode_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputSmsCodeRead, webOutputSmsCodeWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputSMSReset_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputSmsResetRead, webOutputSmsResetWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputTrigByCallState_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputCallEnableRead, webOutputCallEnableWrite, NULL, 0);

    DB_CreateEntry("VSOT_DTMFRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webDtmfRingSelectWrite, NULL, 0);
    DB_CreateEntry("outputRingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputRingTabInit, NULL, NULL, 0);
    DB_CreateEntry("outputRingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputRingNumberRead, NULL, NULL, 0);
    DB_CreateEntry("DTMFRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webDtmfRingSelectRead, NULL, NULL, 0);    
    DB_CreateEntry("VSOT_outputRingType_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webOutputRingNameGet, NULL, NULL, 0);
    DB_CreateEntry("OutputRingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputRingIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_URIRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webUriRingSelectWrite, NULL, 0);
    DB_CreateEntry("URIRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webUriRingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_SMSRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webSmsRingSelectWrite, NULL, 0);
    DB_CreateEntry("SMSRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webSmsRingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_DsskeyRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webDsskeyRingSelectWrite, NULL, 0);
    DB_CreateEntry("DsskeyRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webDsskeyRingSelectRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_CallingTriggerStateSets_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webOutputConfigCallStateRead, webOutputConfigCallStateWrite, NULL, 0);

    DB_CreateEntry("VSOT_OutputByInput_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webOutputByInputRead, webOutputByInputWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDsskey_RW", NULL, kDTinteger, kWriteAccess, 0, 0, NULL, NULL, webOutputByDsskeyWrite, NULL, 0);
    DB_CreateEntry("VSOT_OutputDsskeySelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputByDsskeyRead, NULL, NULL, 0);
    DB_CreateEntry("OutputDssKey_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputDssKeyIndexRead, NULL, NULL, 0);
    DB_CreateEntry("OutputDssKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputDssKeyInit, NULL, NULL, 0);
    DB_CreateEntry("OutputDssKeyPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webOutputDssKeyPlusRead, NULL, NULL, 0);

    DB_CreateEntry("AURL_IndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webActionUrlIndexInit, NULL, NULL, 0);
    DB_CreateEntry("AURL_InputLen_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webActionUrlInputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("AURL_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webActionUrlIndexRead, NULL, NULL, 0);
    DB_CreateEntry("AURL_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webActionUrlIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("AURL_Input_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlInputRead, webActionUrlInputWrite, NULL, 0);
    DB_CreateEntry("AURL_OutputLen_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webActionUrlOutputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("AURL_Output_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlOutputRead, webActionUrlOutputWrite, NULL, 0);
    DB_CreateEntry("AURL_OutputRst_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlOutputRstRead, webActionUrlOutputRstWrite, NULL, 0);
    DB_CreateEntry("AURL_Tamper_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webActionUrlTamperRead, webActionUrlTamperWrite, NULL, 0);

    DB_CreateEntry("FDMS_CommunityName_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCommunityNameRead, NULL, NULL, 0);
    DB_CreateEntry("FDMS_FloorNumber_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webFloorNumberRead, NULL, NULL, 0);
    DB_CreateEntry("FDMS_RoomNumber_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webRoomNumberRead, webFdmsInfoWrite, NULL, 0);

    DB_CreateEntry("VSOT_FunMultiKeyConfig_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webMultiKeyConfigRead, webMultiKeyConfigWrite, NULL, 0);

    DB_CreateEntry("CSG_LimitTalk_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCallConfigLimitTalkRead, webCallConfigLimitTalkWrite, NULL, 0);
    DB_CreateEntry("CSG_TalkDuration_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCallConfigTalkDurationRead, webCallConfigTalkDurationWrite, NULL, 0);
    DB_CreateEntry("CSG_EnableTamperAlarmSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigEnableTamperAlarmRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_EnableTamperAlarm_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigEnableTamperAlarmWrite, NULL, 0);
    DB_CreateEntry("CSG_EnableLineinSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigEnableLineinRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_EnableLinein_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigEnableLineinWrite, NULL, 0);
    DB_CreateEntry("CSG_EnableLineoutSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigEnableLineoutRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_EnableLineout_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigEnableLineoutWrite, NULL, 0);
    DB_CreateEntry("CSG_LineoutTriggerStateSets_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCallConfigLineoutTriggerStateRead, webCallConfigLineoutTriggerStateWrite, NULL, 0);

    DB_CreateEntry("CSG_SPKSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigSpeakerSelectModeRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_SPK_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigSpeakerSelectModeWrite, NULL, 0);
    DB_CreateEntry("CSG_EXT_SPK_POWERSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigSpeakerPowerValueRead, NULL, NULL, 0);
    DB_CreateEntry("CSG_EXT_SPK_POWER_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigSpeakerPowerValueWrite, NULL, 0);
    DB_CreateEntry("CSG_3wSpakerTriggerStateSets_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, webCallConfig3wSpakerTriggerStateRead, webCallConfig3wSpakerTriggerStateWrite, NULL, 0);
    DB_CreateEntry("CSG_Enable3wSpaker_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCallConfigEnable3wSpakerWrite, NULL, 0);
    DB_CreateEntry("CSG_Enable3wSpakerSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCallConfigEnable3wSpakerRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_NumIndex_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Snapshot_NumIndex_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraSnapshotNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_IndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraNumIndexInit, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Snapshot_IndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraSnapshotNumIndexInit, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Len", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraNumsRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Num_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraNumsRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Num_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Snapshot_Num_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraSnapshotIndexPlusRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_Video_Stream_NumIndex_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Video_Stream_Num_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamNumRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Video_Stream_IndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamNumIndexInit, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Stream_Len", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamNumsRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Stream_Num_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Video_Stream_Code_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webCameraVideoStreamCodeRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_WhiteBalanceSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigWhiteBalanceModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_ExposureSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigExposureModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_WideDynamiSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigWideDynamiModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableRotateSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigEnableRotateRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableMirrorSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigEnableMirrorRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_ContrastModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigContrastModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_SaturationModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigSaturationModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_SharpnessModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigSharpnessModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdColorSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdColorRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOsdTimeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigEnableOsdTimeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOsdTextSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigEnableOsdTextRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTimePositionSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdTimePositionRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTextPositionSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdTextPositionRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOsdWeekDisplaySelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdWeekDisplayRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTimeNormSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdTimeNormRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTextFontSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdTextFontRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTimeFormatSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigOsdTimeFormatRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_IRCutModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigIRCutModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_IRSwapSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigIRSwapModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_DaynightModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigDaynightModeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOnvif_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraEnableOnvifRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOnvifAuth_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraEnableOnvifAuthRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_EnableRtspAuth_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraEnableRtspAuthRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_CallStreamSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraCallStreamRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_FillLightSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraConfigFillLightRead, NULL, NULL, 0);

    DB_CreateEntry("CAMERA_MainVideoCodeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainVideoCodeRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncodeProfileSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainEncodeProfileRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncFRateSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainEncFRateRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncBitRateSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainEncBitRateRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncResolutionSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainEncResolutionRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncBitrateControlSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoConfigMainEncBitrateControlRead, NULL, NULL, 0);

    DB_CreateEntry("LED_In_Using_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInUsingRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Ring_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInRingRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Net_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInNetErrorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Fail_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigSipFailRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Sus_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigSipSuccessRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Def_Cfg_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedDefaultRead, NULL, NULL, 0);

    DB_CreateEntry("LED_In_Ring_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedInRingColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Network_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInNetworkColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Using_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInUsingColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Fail_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedConfigInSipFailColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Sus_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedInSipSusColorRead, NULL, NULL, 0);
    DB_CreateEntry("LED_In_Def_Cfg_Color_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webLedDefaultColorRead, NULL, NULL, 0);

    DB_CreateEntry("LED_In_Ring_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInRingColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Network_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedConfigInNetworkColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Using_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedConfigInUsingColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Fail_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedConfigInSipFailColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Sus_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInSipSusColorWrite, NULL, 0);
    DB_CreateEntry("LED_In_Def_Cfg_Color_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedDefaultColorWrite, NULL, 0);

    DB_CreateEntry("EGS_LEDNum_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLedNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LED_Index_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLedIndexRead, egsLedIndexWrite, NULL, 0);

    DB_CreateEntry("CAMERA_ContrastMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraContrastModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_SaturationMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraSaturationModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_SharpnessMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraSharpnessModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_WhiteBalanceMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraWhiteBalanceModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_ExposureModeMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraExposureModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_WideDynamic_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraWideDynamicModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EnableRotate_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableRotateWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EnableMirror_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableMirrorWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OsdColorMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdColorModeModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOsdTime_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableOsdTimeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EnableOsdText_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableOsdTextWrite, NULL, 0);
    DB_CreateEntry("CAMERA_TimePositionMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTimePositionModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_TextPositionMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTextPositionModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_TimeWeekDisplay_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTimeWeekDisplayWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTimeNorm_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTimeNormWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTextFont_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTextFontWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OsdTimeFormatMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraOsdTimeFormatModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_IRCut_Mode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraIRCutModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_IR_Swap_Mode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraIRswapModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_DaynightMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraDaynightModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OnvifEnable_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableOnvifWrite, NULL, 0);
    DB_CreateEntry("CAMERA_OnvifEnableAuth_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableOnvifAuthWrite, NULL, 0);
    DB_CreateEntry("CAMERA_RtspEnableAuth_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraEnableRtspAuthWrite, NULL, 0);
    DB_CreateEntry("CAMERA_CallStream_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraCallStreamWrite, NULL, 0);
    DB_CreateEntry("CAMERA_FillLight_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraFillLightWrite, NULL, 0);
    
    DB_CreateEntry("LED_In_Ring_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInRingModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Using_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInUsingModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Network_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInNetErrorModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Fail_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInSipFailModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Sip_Sus_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedInSipSuccessModeWrite, NULL, 0);
    DB_CreateEntry("LED_In_Def_Cfg_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webLedDefaultModeWrite, NULL, 0);

    DB_CreateEntry("CAMERA_MainVideoCodeMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainVideoCodeModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncodeProfileMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainEncodeProfileModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncFRateMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainEncFrameRateModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncBitRateMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainEncBitRateModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncResolutionMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainEncResolutionModeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_MainEncBitrateControlMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webVideoMainEncBitrateControlModeWrite, NULL, 0);


    DB_CreateEntry("CAMERA_ExposureTime_I10V_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraExposureTimeRead, webCameraExposureTimeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_ExposureGain_I10V_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraExposureGainRead, webCameraExposureGainWrite, NULL, 0);
    DB_CreateEntry("CAMERA_ExposureTime_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraExposureTimeRead, webCameraExposureTimeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_ExposureGain_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraExposureGainRead, webCameraExposureGainWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Brightness_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraBrightnessRead, webCameraBrightnessWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Contrst_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraContrstRead, webCameraContrstWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Saturation_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSaturationRead, webCameraSaturationWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Sharpness_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSharpnessRead, webCameraSharpnessWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Sharpness_I10V_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSharpnessRead, webCameraSharpnessWrite, NULL, 0);
    DB_CreateEntry("CAMERA_WDR_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraWDRRead, webCameraWDRWrite, NULL, 0);
    DB_CreateEntry("CAMERA_TextInfo_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraTextInfoRead, webCameraTextInfoWrite, NULL, 0);
    DB_CreateEntry("CAMERA_EncInitIFrameInterval_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webVideoEncInitIFrameIntervalRead, webCameraEncInitIFrameIntervalWrite, NULL, 0);

    DB_CreateEntry("VSOT_RTSP_H264_MAIN_URL_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webRtspMainStreamUrlRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_RTSP_H264_SUB_URL_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webRtspSubStreamUrlRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_RTSP_H265_MAIN_URL_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webRtspH265MainStreamUrlRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_RTSP_H265_SUB_URL_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, webRtspH265SubStreamUrlRead, NULL, NULL, 0);    
    DB_CreateEntry("CAMERA_OsdAlphaValue_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraOsdAlphaValueRead, webCameraOsdAlphaValueWrite, NULL, 0);

    DB_CreateEntry("CameraResolutionInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webVideoResolutionInit, NULL, NULL, 0);
    DB_CreateEntry("CameraResolutionNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webVideoResolutionNumRead, NULL, NULL, 0);
    DB_CreateEntry("CameraResolution_Value_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webVideoResolutionIndexRead, NULL, NULL, 0);
    DB_CreateEntry("CameraResolutionIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webVideoResolutionIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_ResolutionName_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webVideoResolutionNameRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotByInput_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotByInputRead, webCameraSnapshotByInputWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotCallState_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotCallStateRead, webCameraSnapshotCallStateWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotServerUrl_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotServerUrlRead, webCameraSnapshotServerUrlWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotUserName_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotUserNameRead, webCameraSnapshotUserNameWrite, NULL, 0);
    DB_CreateEntry("VSOT_SnapshotPassword_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraSnapshotPasswordRead, webCameraSnapshotPasswordWrite, NULL, 0);

    DB_CreateEntry("CAMERA_ConnectSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webCameraTypeRead, NULL, NULL, 0);
    DB_CreateEntry("IpCamera_Connect_Mode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webCameraTypeWrite, NULL, 0);
    DB_CreateEntry("CAMERA_Status_R", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webCameraStatusRead, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Type_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, ReadCameraType, NULL, NULL, 0);
    DB_CreateEntry("CAMERA_Mode_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, ReadCameraMode, NULL, NULL, 0);
    DB_CreateEntry("Native_Camera_Connect_Mode_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webNativeCameraModeRead, NULL, NULL, 0);
    DB_CreateEntry("Native_Camera_Connect_Mode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webNativeCameraModeWrite, NULL, 0);
    DB_CreateEntry("DSP_DisableAEC_RW", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, ReadAECState, WriteAECState, NULL, 0);

#if 0
    /*EGS*/
    DB_CreateEntry("EgsDefaultLoad", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsDefaultLoadWrite, NULL, 0);
    DB_CreateEntry("EgsDefaultAdd", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsDefaultAddWrite, NULL, 0);
    DB_CreateEntry("EgsDefaultDelete", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsDefaultDeleteWrite, NULL, 0);
    DB_CreateEntry("EgsDefaultDeleteAll", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsDefaultDeleteAllWrite, NULL, 0);
    DB_CreateEntry("EgsDefaultModify", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsDefaultModifyWrite, NULL, 0);
    /*log*/
    DB_CreateEntry("EGS_LogCount_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLogTotalNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogPageNum_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLogPageNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogPageIndex", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsLogPageIndexRead, egsLogPageIndexWrite, NULL, 0);
    DB_CreateEntry("EGS_LogTabLen_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogTabLen, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogRelay_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogRelayRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogResult_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogResultRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogTimeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogNameRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogExtra_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogExtraRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_LogType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsLogTypeRead, NULL, NULL, 0);
    /*time profile*/
    DB_CreateEntry("EGS_ProfileTabLen_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileTabLen, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileId_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileIdRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileNameRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileTypeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileDate_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileDateRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileEffTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileTimeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileIssTime_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileIssTimeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_ProfileAllName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsProfileAllNameRead, NULL, NULL, 0);
    /*pwd*/
    DB_CreateEntry("EGS_PwdCount_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsPwdTotalNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdPageNum_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsPwdPageNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdPageIndex", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsPwdPageIndexRead, egsPwdPageIndexWrite, NULL, 0);
    DB_CreateEntry("EGS_PwdTabLen_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdTabLen, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdId_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdIdRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdTypeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdRelay_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdRelayRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdMode_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdModeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdTimes_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdTimesRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdNameRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdPwd_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdPwdRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdNumber_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdNumberRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdPeriod_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdProfileRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_PwdIssuing_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsPwdIssTimeRead, NULL, NULL, 0);
    /*Card*/
    DB_CreateEntry("EGS_CardCount_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsCardTotalNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardPageNum_R", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsCardPageNumRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardPageIndex", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsCardPageIndexRead, egsCardPageIndexWrite, NULL, 0);
    DB_CreateEntry("EGS_CardTabLen_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardTabLen, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardId_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardIdRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardType_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardTypeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardRelay_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardRelayRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardMode_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardModeRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardTimes_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardTimesRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardName_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardNameRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardNumber_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardNumberRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardPeriod_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardProfileRead, NULL, NULL, 0);
    DB_CreateEntry("EGS_CardIssuing_R", NULL, kDTstring, kReadAccess, 0, 0, NULL, egsCardIssTimeRead, NULL, NULL, 0);

    /*Feature*/
    DB_CreateEntry("EgsRelay1Mode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay1ModeRead, egsRelay1ModeWrite, NULL, 0);
    DB_CreateEntry("EgsRelay2Mode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay2ModeRead, egsRelay2ModeWrite, NULL, 0);
    DB_CreateEntry("EgsRelay1Duration", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay1DutationRead, egsRelay1DutationWrite, NULL, 0);
    DB_CreateEntry("EgsRelay2Duration", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay2DutationRead, egsRelay2DutationWrite, NULL, 0);
    DB_CreateEntry("EgsRelay2FollowMode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay2FollowRead, egsRelay2FollowWrite, NULL, 0);
    DB_CreateEntry("EgsRelay2DelayTime", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay2DelayRead, egsRelay2DelayWrite, NULL, 0);
    DB_CreateEntry("EgsRfidFormat", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRfidFormatRead, egsRfidFormatWrite, NULL, 0);   
    DB_CreateEntry("EgsWiegandFormat", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsWiegandFormatRead, egsWiegandFormatWrite, NULL, 0);
    DB_CreateEntry("EgsOpenHangup", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsOpenHangupRead, egsOpenHangupWrite, NULL, 0);
    DB_CreateEntry("EgsHangupWaitTime", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsHangupDelayRead, egsHangupDelayWrite, NULL, 0);
    DB_CreateEntry("EgsWiegandMode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsWiegandModeRead, egsWiegandModeWrite, NULL, 0);
    DB_CreateEntry("EgsPhantomPwd", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsPhantomPwdRead, egsPhantomPwdWrite, NULL, 0);

    DB_CreateEntry("EgsDoorSensor1Enable", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsEnableDoorSensor1Read, egsEnableDoorSensor1Write, NULL, 0);
    DB_CreateEntry("EgsDoorSensor2Enable", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsEnableDoorSensor2Read, egsEnableDoorSensor2Write, NULL, 0);
    DB_CreateEntry("EgsDoorSensor1Mode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsDoorSensor1ModeRead, egsDoorSensor1ModeWrite, NULL, 0);
    DB_CreateEntry("EgsDoorSensor2Mode", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsDoorSensor2ModeRead, egsDoorSensor2ModeWrite, NULL, 0);
    DB_CreateEntry("EgsDoorSensor1Delay", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsDoorSensor1DelayRead, egsDoorSensor1DelayWrite, NULL, 0);
    DB_CreateEntry("EgsDoorSensor2Delay", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsDoorSensor2DelayRead, egsDoorSensor2DelayWrite, NULL, 0);

    DB_CreateEntry("EgsRelay1Status", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay1StatusRead, NULL, NULL, 0);
    DB_CreateEntry("EgsRelay2Status", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsRelay2StatusRead, NULL, NULL, 0);
    DB_CreateEntry("EgsDoorSensor1Status", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsDoorSensor1StatusRead, NULL, NULL, 0);
    DB_CreateEntry("EgsDoorSensor2Status", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, egsDoorSensor2StatusRead, NULL, NULL, 0);
    DB_CreateEntry("EgsRelaySelect", NULL, kDTstring, kReadWriteAccess, 0, 0, NULL, NULL, egsRelayCtrlWrite, NULL, 0);
#endif
    vSotDebug(imWebLogName, "web module init finished!");
    
    return OK;
}


