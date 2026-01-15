#include "serialApi.h"
#include "serialConfig.h"
#include "imCtiApi.h"
#include "uEvent.h"
#include "vSotBaseDefs.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>


STATIC char *imSerialEventLogName = "vsot.serial.event";

STATIC int32_t imSerialSysStartProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{   
    vSotSerialType_e type = VSOT_SERIAL_TYPE_INVILD;
    bool_t serverToSerialEnable = FALSE;

    imSerialSystemStart(1);

    /*设置串口状态*/
    type = serialConfigTypeGet();
    serverToSerialEnable = serialConfigServerToSerialEnableGet();
    if (TRUE == serverToSerialEnable && VSOT_SERIAL_TYPE_DISABLE == type)
    {
        type = VSOT_SERIAL_TYPE_REVERSE_TRANSPARENT;
    }
    else if (TRUE == serverToSerialEnable && VSOT_SERIAL_TYPE_TRANSPARENT == type)
    {
        type = VSOT_SERIAL_TYPE_REVERSE_TRAN_AND_TRAN;
    }
    else if (FALSE == serverToSerialEnable && VSOT_SERIAL_TYPE_TRANSPARENT == type)
    {
        type = VSOT_SERIAL_TYPE_TRANSPARENT;
    }

    if (VSOT_SERIAL_TYPE_INVILD != type)
    {
        serialEnableSet(type);
    }
    
    vSotDebug(imSerialEventLogName, "phone start");
    return 0;
}

STATIC int32_t imSerialUrlChangeEventProcess(char * eventName, void * handle, int32_t * eventParam, size_t paramSize)
{   
    imSerialMsg_t msg;

    memset(&msg, 0, sizeof(imSerialMsg_t));
    msg.event = IM_SERIAL_EVENT_CONFIG_CHANGE;
    msg.u.configChange.configMode = IM_SERIAL_URL_CHANGER;

    imSerialMsgSend(&msg);  
    return 0;
}


status_t serialEventListerInit()
{
    uEventCare("VCORE_START_EVENT", (EVENTPROCESS)imSerialSysStartProcess, NULL);
    uEventCare("IM_EVENT_UART_URL_CHANGE_EVENT", (EVENTPROCESS)imSerialUrlChangeEventProcess, NULL);
    return OK;
}

status_t serialEventListerUnInit()
{
    uEventClear("VCORE_START_EVENT", (EVENTPROCESS)imSerialSysStartProcess, NULL);
    uEventClear("IM_EVENT_UART_URL_CHANGE_EVENT", (EVENTPROCESS)imSerialUrlChangeEventProcess, NULL);
    return OK;
}

