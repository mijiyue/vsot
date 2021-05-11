#include "egsDbApi.h"
#include "egsApi.h"
#include "uString.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>


void egsTimetoStr(char *pOutputBuf, time_t date, int size)
{
    struct tm *tm;
    if (0 == date)
    {
        return;
    }
    tm = localtime(&date);

    strftime(pOutputBuf, size, "%Y/%m/%d %X", tm);
}

const char *egsOpenTypeStrGet(doorOpenType_e type)
{
    switch(type)
    {
        case DOOR_OPEN_TYPE_LOCALPWD:      return "Local";
        case DOOR_OPEN_TYPE_REMOTEPWD:     return "Remote";
        case DOOR_OPEN_TYPE_CARD:          return "Card";
        case DOOR_OPEN_TYPE_ACTIVE_URI:    return "Active URI";
        case DOOR_OPEN_TYPE_TR069:         return "TR069";
        case DOOR_OPEN_TYPE_WEB:           return "Web";
        case DOOR_OPEN_TYPE_INDOOR:        return "Indoor";
        
        default:                           return "Open Type Unknown";
    }    
}

const char *egsOpenResultStrGet(doorOpenResult_e result)
{
    if (DOOR_OPEN_FAILED == result)
    {
        return "Fail";
    }
    else 
    {
        return "Success";
    }
}

