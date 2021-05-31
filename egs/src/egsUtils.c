#include "egsDbApi.h"
#include "egsApi.h"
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

