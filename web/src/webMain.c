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
    
    DB_CreateEntry("VSOT_InputModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputModeRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webInputModeWrite, NULL, 0);
    
    DB_CreateEntry("VSOT_InputSendSMS_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputSendSmsRead, webInputSendSmsWrite, NULL, 0);
    DB_CreateEntry("InputDssKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyInit, NULL, NULL, 0);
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

    DB_CreateEntry("VSOT_AlermRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webTamperRingSelectWrite, NULL, 0);
    DB_CreateEntry("AlermRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webTamperRingSelectRead, NULL, NULL, 0);

    DB_CreateEntry("VSOT_RingDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webRingDurationRead, webRingDurationWrite, NULL, 0);
    DB_CreateEntry("VSOT_ServerAddr_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webServerAddrRead, webServerAddrWrite, NULL, 0);
    DB_CreateEntry("VOST_Messaage_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webSecurityMassageRead, NULL, NULL, 0);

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
    DB_CreateEntry("VSOT_OutputCallState_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webOutputCallStateRead, webOutputCallStateWrite, NULL, 0);
    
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

    vSotDebug(imWebLogName, "web module init finished!");
    
    return OK;
}


