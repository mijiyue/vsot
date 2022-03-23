/**
 * @file imCtiMain.c
 * @brief vSot的CTI模块，提供初始化函数
 * @author Shawn 2019-01-16
 */

#include "imCtiApi.h"
#include "vSotBaseDefs.h"
#include "imCtiActiveUri.h"
#include "imCtiConfig.h"
#include "imCtiEventListener.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

STATIC char *imCtiLogName = "vsot.imCti.main";

status_t imCtiInit()
{
    imCtiConfigModuleInit();
    imCtiEventListenerInit();
    imCtiActiveUriInit();
    imCtiActionUrlInit();
    
    vSotDebug(imCtiLogName, "imCti init finished!\n");

    return OK;
}

status_t imCtiUninit()
{
    imCtiConfigModuleUninit();
    imCtiEventListenerUninit();
    imCtiActionUrlUninit();
    
    return OK;
}

