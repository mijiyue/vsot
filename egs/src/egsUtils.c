#include "egsDbApi.h"
#include "egsApi.h"
#include "egsMain.h"
#include "uString.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


void egsTimetoStr(char *pOutputBuf, time_t date, int size)
{
    struct tm *tm;
    
    tm = localtime(&date);

    strftime(pOutputBuf, size, "%Y/%m/%d %X", tm);
}

const char *egsOpenTypeStrGet(relayOpenType_e type)
{
    switch(type)
    {
        case RELAY_OPEN_TYPE_LOCALPWD:      return "Local";
        case RELAY_OPEN_TYPE_REMOTEPWD:     return "Remote";
        case RELAY_OPEN_TYPE_CARD:          return "Card";
        case RELAY_OPEN_TYPE_ACTIVE_URI:    return "Active URI";
        case RELAY_OPEN_TYPE_TR069:         return "TR069";
        case RELAY_OPEN_TYPE_WEB:           return "Web";
        case RELAY_OPEN_TYPE_INDOOR:        return "Indoor";
        case RELAY_OPEN_TYPE_TIMEOUT:       return "Timeout";
        case RELAY_OPEN_TYPE_FACE:          return "Face";
        default:                           return "Open Type Unknown";
    }    
}

const char *egsOpenResultStrGet(relayOpenResult_e result)
{
    if (RELAY_OPEN_FAILED == result)
    {
        return "Fail";
    }
    else 
    {
        return "Success";
    }
}

const char *egsProfileTypeStrGet(egsProfileRepeatType_e type)
{
    switch(type)
    {
        case EGS_PROFILE_REPAT_NONE:       return "None";
        case EGS_PROFILE_REPAT_DAILY:      return "Daily";
        case EGS_PROFILE_REPAT_WEEKLY:     return "Weekly";
        case EGS_PROFILE_REPAT_MONTHLY:    return "Monthly";
        default:                           return "Repeat Type Unknown";
    }    
}

const char *egsPwdTypeStrGet(egsPwdType_e type)
{
    switch(type)
    {
        case EGS_PWD_NONE:                return "None";
        case EGS_PWD_LOCAL:               return "Local";
        case EGS_PWD_REMOTE:              return "Remote";
        case EGS_PWD_LOCAL_AND_REMOTE:    return "Local & Remote";
        default:                          return "Passowrd Type Unknown";
    }    
}

const char *egsCardTypeStrGet(egsCardType_e type)
{
    switch(type)
    {
        case EGS_CARD_NORMAL:           return "Normal";
        case EGS_CARD_ADD:              return "Add";
        case EGS_CARD_DEL:              return "Del";
        default:                        return "Card Type Unknown";
    }    
}


const char *egsTableStatusStrGet(egsTableStatus_e status)
{
    switch(status)
    {
        case EGS_TABLE_DISABLE:             return "Disable";
        case EGS_TABLE_ENABLE:               return "Enable";
        case EGS_TABLE_PERIOD:        return "Period";
        default:                            return "Status Unknown";
    }    
}


const char *egsEventToString(egsEventType_e event)
{    
    switch(event)
    {
        case EGS_EVENT_TIMER:        return "timer";
        case EGS_EVENT_DTMF_RECV:    return "dtmf";
        case EGS_EVENT_KEYPAD_INPUT: return "keypad input";
        case EGS_EVENT_CALL_CHANGED: return "call change";
        case EGS_EVENT_CARD_RECV:    return "card";
        case EGS_EVENT_URI_RECV:     return "uri recv";
        case EGS_EVENT_RELAY_OPEN:   return "relay open";
        case EGS_EVENT_RELAY_CLOSE:  return "relay close";
        case EGS_EVENT_FACE_RECV:    return "face";
        case EGS_EVENT_STATUS_UPDATE: return "status update";
        default:  return "invalid event";
    }
}

const char *egsReportToString(egsReportType_e type)
{    
    switch(type)
    {
        case EGS_REPORT_STATUS_UPDATE:        return "status update";
        case EGS_REPORT_KEYPAD_INPUT:         return "keypad input";
        case EGS_REPORT_RELAY_OPEN:           return "relay open";
        case EGS_REPORT_RELAY_CLOSE:          return "relay close";
        case EGS_REPORT_CARD_ADD:             return "card add";
        case EGS_REPORT_CARD_DEL:             return "card del";
        case EGS_REPORT_FACE_ADD:             return "face add";
        case EGS_REPORT_FACE_DEL:             return "face del";
        default:                              return "invalid report";
    }
}

const char *egsStatusToString(egsStatus_e status)
{    
    switch(status)
    {
        case EGS_STATUS_NORMAL:               return "normal";
        case EGS_STATUS_KEYPAD_INPUT:         return "keypad input";
        case EGS_STATUS_REMOTE_INPUT:         return "remote input";
        case EGS_STATUS_CARD_ADD:             return "card add";
        case EGS_STATUS_CARD_DEL:             return "card del";
        case EGS_STATUS_FACE_ADD:             return "face add";
        case EGS_STATUS_FACE_DEL:             return "face del";
        default:                              return "invalid status";
    }
}

const char *egsTimerTypeToString(egsTimerType_e type)
{    
    switch(type)
    {
        case EGS_TIMER_DTMF_LOCAL:            return "dtmf local";
        case EGS_TIMER_DTMF_REMOTE:           return "dtmf remote";
        case EGS_TIMER_RELAY_OPEN1:           return "relay open1";
        case EGS_TIMER_RELAY_OPEN2:           return "relay open2";
        case EGS_TIMER_DOOR_SENSOR1:          return "door sensor1";
        case EGS_TIMER_DOOR_SENSOR2:          return "door sensor2";
        case EGS_TIMER_CRAD:                  return "card";
        default:                              return "invalid type";
    }
}


