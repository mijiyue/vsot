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

    imSerialSystemStart(1);

    /*设置串口状态*/
    type = serialConfigTypeGet();
    if (VSOT_SERIAL_TYPE_DISABLE < type && VSOT_SERIAL_TYPE_MAX > type)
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

