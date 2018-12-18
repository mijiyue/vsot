/**
 * @file webMain.c
 * @brief vSot 网页相关处理
 * @author Candy 2018-12-04
 */

#include "webInput.h"
#include "webTamper.h"
#include "webSecurity.h"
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
    int32_t res = 0;
    
    if (TRUE == gWebInitialized)
    {
        vSotInfo(imWebLogName, "vsot web already init!\n");
        return OK;
    }
    
    res = DB_CreateEntry("VSOT_INPUT_NUMS_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("InputIndexInit_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputIndexInit, NULL, NULL, 0);
    DB_CreateEntry("InputLen", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputNumsRead, NULL, NULL, 0);
    DB_CreateEntry("InputNum_Index_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputNumIndexRead, NULL, NULL, 0);
    DB_CreateEntry("InputNum_IndexPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputIndexPlusRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputEnable_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputEnableRead, webInputEnableWrite, NULL, 0);
    
    DB_CreateEntry("VSOT_InputModeSelect_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webInputModeRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputMode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, NULL, webInputModeWrite, NULL, 0);
    
    DB_CreateEntry("VSOT_InputSendSMS_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webInputSendSMSRead, webInputSendSMSWrite, NULL, 0);
    DB_CreateEntry("InputDssKeyInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyInit, NULL, NULL, 0);
    DB_CreateEntry("InputDssKeyNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webDssKeyNumberRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputDsskeySelect_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputDssKey_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyIndexRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_InputDssKey_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webInputDssKeyWrite, NULL, 0);
    DB_CreateEntry("InputDssKeyPlusPlus", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputDssKeyPlusPlusRead, NULL, NULL, 0);
    
    DB_CreateEntry("VSOT_InputRing_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, NULL, webInputRingSelectWrite, NULL, 0);
    DB_CreateEntry("InputRingInit", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webRingTypeTabInit, NULL, NULL, 0);
    DB_CreateEntry("InputRingNum_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webRingTypeNumberRead, NULL, NULL, 0);
    DB_CreateEntry("InputRing_Select_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webRingTypeSelectRead, NULL, NULL, 0);    
    DB_CreateEntry("VSOT_InputRingType_R", NULL, kDTchar, kReadAccess, 0, 0, NULL, webRingTypeProtocol, NULL, NULL, 0);
    DB_CreateEntry("InputRingIndexPlusPlus", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webTypeTabIndexPlusRead, NULL, NULL, 0);
    
    DB_CreateEntry("VSOT_ALARM_SUP_R", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webTamperNumsRead, NULL, NULL, 0);
    DB_CreateEntry("VSOT_TamperAlarm_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webTamperEnableRead, webTamperEnableWrite, NULL, 0);
    DB_CreateEntry("VSOT_TamperCode_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webTamperCodeRead, webTamperCodeWrite, NULL, 0);
    DB_CreateEntry("VSOT_TamperReset_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webTamperResetRead, webTamperResetWrite, NULL, 0);
    DB_CreateEntry("VSOT_AlermRing_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webTamperRingRead, webTamperRingWrite, NULL, 0);

    DB_CreateEntry("VSOT_RingDur_RW", NULL, kDTinteger, kReadWriteAccess, 0, 0, NULL, webRingDurationRead, webRingDurationWrite, NULL, 0);
    DB_CreateEntry("VSOT_ServerAddr_RW", NULL, kDTchar, kReadWriteAccess, 0, 0, NULL, webServerAddrRead, webServerAddrWrite, NULL, 0);
    
    vSotWarn(imWebLogName, "web module init finished!., res=[%d]\n", res);
    
    return OK;
}


