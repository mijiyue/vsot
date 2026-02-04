#include "avRecordMain.h"
#include "avRecordApi.h"
#include "avRecordConfig.h"
#include "vSotBaseDefs.h"
#include "avRecordUtils.h"
#include "cfmApi.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *avRecordUtilsLogName = "vsot.avRecord.utils";

char *avRecordKeywordAlertTypeToString(avRecordKeywordAlertType_e keyword)
{
    switch(keyword)
    {
        case AV_RECORD_KEYWORD_ALERT_REPORT: return "report";
        case AV_RECORD_KEYWORD_ALERT_HELP: return "help";
        case AV_RECORD_KEYWORD_ALERT_FIRE: return "fire";
        case AV_RECORD_KEYWORD_ALERT_DONT_HIT_ME: return "dontHitMe";
        case AV_RECORD_KEYWORD_ALERT_FIGHT: return "fight";
        case AV_RECORD_KEYWORD_ALERT_ATTACK: return "attack";
        case AV_RECORD_KEYWORD_ALERT_ROBBERY: return "robbery";
        case AV_RECORD_KEYWORD_ALERT_NONE: return "none";

        default: return "invalid keyword";
    }
}

char *avRecordCallInfoToString(cfmCallState_e state)
{
    switch(state)
    {
        case CALL_STATE_IDLE: return "idle";
        case CALL_STATE_INCOMING: return "incoming";
        case CALL_STATE_PREDIAL: return "predial";
        case CALL_STATE_DIALING: return "dialing";
        case CALL_STATE_TRYING: return "trying";
        case CALL_STATE_ALERTING: return "alerting";
        case CALL_STATE_RECEIVED: return "received";
        case CALL_STATE_RING: return "ringing";
        case CALL_STATE_TALKING: return "talking";
        case CALL_STATE_HOLDING: return "holding";
        case CALL_STATE_TRANSFERRING: return "transferring";
        case CALL_STATE_ENDING: return "ending";
        default: return "unknown state";
    }
}

char *avRecordOutputInfoToString(avRecordOutputMode_e mode)
{
    switch(mode)
    {
        case AV_RECORD_OUTPUT_MODE_SMS: return "sms";
        case AV_RECORD_OUTPUT_MODE_DTMF: return "dtmf";
        case AV_RECORD_OUTPUT_MODE_URI: return "uri";
        case AV_RECORD_OUTPUT_MODE_INPUT: return "input";
        case AV_RECORD_OUTPUT_MODE_CALL: return "call";
        case AV_RECORD_OUTPUT_MODE_ATE: return "ate";
        case AV_RECORD_OUTPUT_MODE_DSSKEY: return "dsskey";
        case AV_RECORD_OUTPUT_MODE_EGS: return "egs";
        case AV_RECORD_OUTPUT_MODE_ONVIF: return "onvif";
        case AV_RECORD_OUTPUT_MODE_AI_DETECT: return "aiDetect";
        case AV_RECORD_OUTPUT_MODE_KEYWORD: return "keyword";
        case AV_RECORD_OUTPUT_MODE_SIP_LINE: return "sipLine";
        case AV_RECORD_OUTPUT_MODE_NONE: return "none";
        default: return "unknown mode";
    }
}

char *avRecordFormatInfoToString(cfmRecordType_e format)
{
    switch(format)
    {
        case RECORD_AUDIO_AND_VIDEO: return "audioAndVideo";
        case RECORD_AUDIO: return "audio";
        case RECORD_VIDEO: return "video";
        default: return "unknown format";
    }
}

char *avRecordFileTypeInfoToString(cfmRecordFileType_e recordFileType)
{
    switch(recordFileType)
    {
        case RECORD_FILE_MKV: return "mkv";
        case RECORD_FILE_WAV: return "wav";
        default: return "unknown file type";
    }
}

status_t avRecordUtilsInit()
{
    vSotInfo(avRecordUtilsLogName, "avRecordUtils initialized.");
    return OK;
}