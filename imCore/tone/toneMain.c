/**
 * @file toneMain.c
 * @brief 负责Tone的处理
 * @author Candy 2018-12-12
 */

#include "imCall.h"
#include "cfmApi.h"
#include "coreKeyDefs.h"
#include "vSotBaseDefs.h"
#include "ulist.h"
#include "uString.h"
#include "uMem.h"
#include "osaMsg.h"
#include "osaTask.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


STATIC char *imToneLogName = "vsot.imCore.toneMain";


/**
 * @brief imTone模块的初始化，入口
 * @param void
 * @param OK/ERROR
 */
status_t imToneModuleInit()
{
    vSotDebug(imCallLogName, "imTone init finished!\n");
    
    return OK;
}

/**
 * @brief imTone模块的取消初始化函数
 * @param void
 * @param OK/ERROR
 */
status_t imToneModuleUnInit()
{
    vSotDebug(imCallLogName, "imTone Uninit finished!\n");
    
    return OK;
}
