#include "bcastLinein.h"
#include "logApi.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

STATIC char *bcastLininLogName = "bcast.linein";

STATIC int32_t gCurLineinMode = BC_LINEIN_DISABLE;

status_t bcastLineinConfChange()
{
    int32_t lineinEnable = bcastConfigLineinEnableGet();

    logInfo(bcastLininLogName, "%s \n", __FUNCTION__);

    if (gCurLineinMode != lineinEnable)
    {
        if (lineinEnable == BC_LINEIN_DISABLE)
        {
            bcastMediaAction(BCAST_SOURCE_LINEIN, BCAST_SOURCE_LINEIN, 0, 0, NULL);
            gCurLineinMode = BC_LINEIN_DISABLE;
        }
        else if (lineinEnable == BC_LINEIN_AUTO)
        {
            bcastMediaAction(BCAST_SOURCE_LINEIN, BCAST_SOURCE_LINEIN, 1, 0, NULL);
            gCurLineinMode = BC_LINEIN_AUTO;
        }
        else
        {
            bcastMediaAction(BCAST_SOURCE_LINEIN, BCAST_SOURCE_LINEIN, 0, 0, NULL);
            gCurLineinMode = BC_LINEIN_DISABLE;
        }
    }
    else if (lineinEnable == BC_LINEIN_AUTO)
    {
        bcastMediaAction(BCAST_SOURCE_LINEIN, BCAST_SOURCE_LINEIN, 1, 0, NULL);
    }
}

status_t bcastLineinCtrl(bool_t start, bcastSourceType_e source, int32_t listIndex)
{
    int32_t lineinEnable = bcastConfigLineinEnableGet();

    logInfo(bcastLininLogName, "%s start=%d \n", __FUNCTION__, start);
    
    if (lineinEnable != BC_LINEIN_MANUAL)
    {
        logInfo(bcastLininLogName, "%s current mode %d, do nothing\n", __FUNCTION__, lineinEnable);
        return ERROR;
    }

    if (start)
    {
        bcastMediaAction(BCAST_SOURCE_LINEIN, source, 1, listIndex, NULL);
        gCurLineinMode = BC_LINEIN_MANUAL;
    }
    else
    {
        bcastMediaAction(BCAST_SOURCE_LINEIN, source, 0, listIndex, NULL);
        gCurLineinMode = BC_LINEIN_DISABLE;
    }
    return OK;
}

status_t bcastLineinInit()
{
    logInfo(bcastLininLogName, "%s \n", __FUNCTION__);
    if (bcastConfigLineinEnableGet() == BC_LINEIN_AUTO)/*auto*/
    {
        bcastMediaAction(BCAST_SOURCE_LINEIN, BCAST_SOURCE_LINEIN, 1, 0, NULL);
        gCurLineinMode = BC_LINEIN_AUTO;
    }
    return OK;
}

