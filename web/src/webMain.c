/**
 * @file webMain.c
 * @brief vSot 网页相关处理
 * @author Candy 2018-12-04
 */

#include "webInput.h"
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
    
    DB_CreateEntry("VSOT_Input_Nums_RW", NULL, kDTinteger, kReadAccess, 0, 0, NULL, webInputNumsRead, NULL, NULL, 0);
    
    vSotDebug(imWebLogName, "web module init finished!\n");
    
    return OK;
}


