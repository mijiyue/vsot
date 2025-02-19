#ifndef _BROADCAST_LINEIN_H_
#define _BROADCAST_LINEIN_H_

#include "bcastMain.h"


#ifdef __cplusplus
extern "C"
{
#endif

status_t bcastLineinCallChangeProcess(bcastCallEvent_t *eventInfo);

status_t bcastLineinEnableChange();

status_t bcastLineinDestChange();

status_t bcastLineinInit();

#ifdef __cplusplus
}
#endif

#endif

